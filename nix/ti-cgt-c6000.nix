{
  lib,
  stdenvNoCC,
  requireFile,
  autoPatchelfHook,
  pkgsi686Linux,
}:
stdenvNoCC.mkDerivation (finalAttrs: {
  pname = "ti-cgt-c6000";
  version = "7.4.24";

  src = requireFile {
    name = "ti_cgt_c6000_${finalAttrs.version}_linux_installer_x86.bin";
    # Published on TI's 7.4.24 download page.
    sha256 = "017de487c3441bb6df428559e4e036a7ea49448e690500525dedfe2b2967f278";
    url = "https://www.ti.com/tool/download/C6000-CGT/${finalAttrs.version}";
  };

  nativeBuildInputs = [ autoPatchelfHook ];
  buildInputs = [
    pkgsi686Linux.glibc
    pkgsi686Linux.stdenv.cc.cc.lib
  ];

  unpackPhase = ''
    runHook preUnpack
    cp "$src" installer
    chmod u+wx installer
    autoPatchelf installer
    runHook postUnpack
  '';
  dontConfigure = true;
  dontBuild = true;

  installPhase = ''
    runHook preInstall
    export HOME="$TMPDIR/home"
    mkdir -p "$HOME"
    ./installer --mode unattended --unattendedmodeui none --prefix "$TMPDIR/ti"

    mapfile -t compilers < <(find "$TMPDIR/ti" -type f -path '*/bin/cl6x')
    test "''${#compilers[@]}" -eq 1
    root=$(dirname "$(dirname "''${compilers[0]}")")
    mkdir -p "$out"
    cp -a "$root"/. "$out"/
    autoPatchelf "$out/bin"
    runHook postInstall
  '';

  # Only host executables should be patched; lib/ contains DSP runtime objects.
  dontAutoPatchelf = true;
  dontStrip = true;

  doInstallCheck = true;
  installCheckPhase = ''
    runHook preInstallCheck
    mkdir -p "$TMPDIR/smoke"
    cd "$TMPDIR/smoke"
    echo 'int add(int a, int b) { return a + b; }' > smoke.c
    "$out/bin/cl6x" --silicon_version=67p --abi=coffabi \
      --compile_only --output_file=smoke.obj smoke.c
    test -s smoke.obj
    "$out/bin/dis6x" smoke.obj
    runHook postInstallCheck
  '';

  meta = {
    description = "TI C6000 compiler, assembler and linker with C67x+ support";
    homepage = "https://www.ti.com/tool/C6000-CGT";
    license = lib.licenses.unfree;
    sourceProvenance = [ lib.sourceTypes.binaryNativeCode ];
    platforms = [ "x86_64-linux" ];
    mainProgram = "cl6x";
  };
})
