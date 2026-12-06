{
  pkgs,
  llvmSource,
  snippySource,
}:
pkgs.lib.makeScope pkgs.newScope (self: {
  targetPackages = pkgs;
  enableTMS320 = false;

  buildLlvmPackages =
    if self.enableTMS320 then
      import ./llvm-tms320.nix {
        pkgs = pkgs.buildPackages;
        source = llvmSource;
        inherit (self) buildLlvmPackages;
      }
    else
      pkgs.buildPackages.llvmPackages_23;

  llvmPackages =
    if self.enableTMS320 then
      import ./llvm-tms320.nix {
        pkgs = self.targetPackages;
        source = llvmSource;
        inherit (self) buildLlvmPackages;
      }
    else
      self.targetPackages.llvmPackages_23;

  llvmSnippy = import ./snippy.nix {
    pkgs = pkgs.buildPackages;
    snippy = snippySource;
  };

  ti-cgt-c6000 = self.callPackage ./ti-cgt-c6000.nix { };

  llvm-bleach = self.callPackage ../default.nix {
    stdenv = self.targetPackages.gcc16Stdenv;
    inherit (self.targetPackages) yaml-cpp gtest;
    clangCompiler = pkgs.buildPackages.llvmPackages_23.clang;
    riscvClang = pkgs.pkgsCross.riscv64.buildPackages.clang;
    riscvBintools = pkgs.pkgsCross.riscv64.buildPackages.llvmPackages_23.bintools;
    aarch64Clang = pkgs.pkgsCross.aarch64-multiplatform.buildPackages.llvmPackages_23.clang;
  };

  devShell = (pkgs.mkShell.override { inherit (self.llvm-bleach) stdenv; }) {
    inputsFrom = [ self.llvm-bleach ];
    inherit (self.llvm-bleach) cmakeFlags;
    packages = with pkgs; [
      doxygen
      clang-tools
      act
      lldb
      gdb
      valgrind
      just
    ];
  };
})
