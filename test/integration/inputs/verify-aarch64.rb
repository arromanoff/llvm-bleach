require "yaml"
require "fileutils"

config, harness, directory = ARGV
FileUtils.mkdir_p(directory)
modules = YAML.load_file(config)["instructions"].filter_map do |entry|
  name, instruction = entry.first
  next unless instruction["func"]

  source = File.join(directory, "#{name}.ll")
  bitcode = File.join(directory, "#{name}.bc")
  File.write(source, instruction["func"])
  abort "Invalid IR for #{name}" unless system("llvm-as", source, "-o", bitcode)
  bitcode
end
linked = File.join(directory, "semantics.bc")
abort "Link failed" unless system("llvm-link", *modules, harness, "-o", linked)
abort "Verification failed" unless system("opt", "-passes=verify", "-disable-output", linked)
abort "Semantics failed" unless system("lli", linked)
