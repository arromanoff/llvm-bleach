{
  lib,
  stdenv,
  cmake,
  which,
  ninja,
  clangCompiler,
  yaml-cpp,
  lit,
  filecheck,
  yq,
  jq,
  ruby,
  gtest,
  pandoc,
  qemu,
  llvmPackages,
  buildLlvmPackages,
  llvmSnippy,
  riscvClang,
  riscvBintools,
  aarch64Clang,
  runTests ? true,
  enableTMS320 ? false,
  enableTICompilerTests ? false,
  ti-cgt-c6000 ? null,
}:
assert lib.assertMsg (
  !enableTICompilerTests || (enableTMS320 && ti-cgt-c6000 != null)
) "TI compiler tests require TMS320 and the ti-cgt-c6000 package";
let
  fs = lib.fileset;
  versionJson = builtins.fromJSON (builtins.readFile ./version.json);
in
stdenv.mkDerivation {
  pname = "llvm-bleach";
  version = versionJson.version;
  src = fs.toSource {
    root = ./.;
    fileset = fs.unions [
      ./CMakeLists.txt
      ./lib
      ./tools
      ./cmake
      ./include
      ./test
      ./docs
      ./version.json
    ];
  };
  nativeBuildInputs = [
    cmake
    ninja
    clangCompiler
    pandoc
    ruby
  ];
  buildInputs = [
    llvmPackages.llvm
    llvmPackages.mlir
    yaml-cpp
  ];
  strictDeps = true;
  postPatch = ''
    patchShebangs --build tools
  '';
  cmakeFlags = [
    (lib.cmakeBool "MCTOMIR_ENABLE_TMS320" enableTMS320)
    (lib.cmakeBool "MCTOMIR_ENABLE_TI_TESTS" enableTICompilerTests)
  ]
  ++ lib.optionals enableTICompilerTests [
    (lib.cmakeFeature "MCTOMIR_TI_CL6X" "${ti-cgt-c6000}/bin/cl6x")
  ];
  nativeCheckInputs = [
    lit
    filecheck
    qemu
    llvmSnippy
    buildLlvmPackages.bintools
    which
    yq
    jq
    riscvClang
    riscvBintools
    aarch64Clang
  ]
  ++ lib.optional enableTICompilerTests ti-cgt-c6000;
  preCheck = ''
    patchShebangs --build ../test
  '';
  checkInputs = [ gtest ];
  doCheck = runTests;
  meta = {
    description = "LLVM MIR and machine-code lifter";
    homepage = "https://github.com/arromanoff/llvm-bleach";
    license = lib.licenses.mit;
    mainProgram = "llvm-bleach";
    platforms = lib.platforms.linux;
  };
}
