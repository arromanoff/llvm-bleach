{
  lib,
  stdenvNoCC,
  fetchurl,
  autoPatchelfHook,
  glibc,
  stdenv,
}:
stdenvNoCC.mkDerivation (finalAttrs: {
  pname = "ti-cgt-c6000";
  version = "8.5.0.LTS";

  src = fetchurl {
    url = "https://dr-download.ti.com/software-development/ide-configuration-compiler-or-debugger/MD-vqU2jj6ibH/${finalAttrs.version}/ti_cgt_c6000_${finalAttrs.version}_linux-x64_installer.bin";
    hash = "sha256-dyURqpLcNr0yYiqtdUwIeXzv2Jc7/Wx7wc7reElVs3w=";
  };

  nativeBuildInputs = [ autoPatchelfHook ];
  buildInputs = [
    glibc
    stdenv.cc.cc.lib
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
    "$out/bin/cl6x" --silicon_version=6740 --abi=eabi --no_compress \
      --compile_only --output_file=smoke.obj smoke.c
    test -s smoke.obj
    "$out/bin/dis6x" smoke.obj
    runHook postInstallCheck
  '';

  meta = {
    description = "TI C6000 compiler, assembler and linker with C674x support";
    homepage = "https://www.ti.com/tool/C6000-CGT";
    license = lib.licenses.unfree;
    sourceProvenance = [ lib.sourceTypes.binaryNativeCode ];
    platforms = [ "x86_64-linux" ];
    mainProgram = "cl6x";
  };
})
