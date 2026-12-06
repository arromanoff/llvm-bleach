{
  pkgs,
  source,
  buildLlvmPackages,
}:
(pkgs.llvmPackages_23.override {
  version = "24.0.0";
  # Nixpkgs copies passthru when splitting the monorepo into subprojects.
  monorepoSrc = source // {
    passthru = { };
  };
}).overrideScope
  (
    _: prev: {
      libllvm =
        (prev.libllvm.override {
          inherit buildLlvmPackages;
        }).overrideAttrs
          (old: {
            doCheck = false;
            patches = map (
              patch:
              if pkgs.lib.hasSuffix "llvm-lit-cfg-add-libs-to-dylib-path.patch" (toString patch) then
                # LLVM 24 added z/OS setup after the old end-of-file hunk.
                builtins.toFile "llvm-lit-cfg-add-libs-to-dylib-path.patch" (
                  builtins.replaceStrings
                    [
                      "propogate."
                      "@@ -55,3 +56,26 @@"
                      "diff --git a/test/lit.cfg.py"
                    ]
                    [
                      "propagate."
                      "@@ -55,5 +56,28 @@"
                      " \n # The unit tests on z/OS need auto-conversion turned on.\ndiff --git a/test/lit.cfg.py"
                    ]
                    (builtins.readFile patch)
                )
              else
                patch
            ) old.patches;
            postPatch = (old.postPatch or "") + ''
              # The PPC test uses ld.bfd, not gold; don't take its
              # emulation support from the gold probe.
              substituteInPlace test/lit.cfg.py \
                --replace-fail 'if "elf32ppc" in emulations:' \
                  'if name == "GNU ld" and "elf32ppc" in emulations:'
            '';
          });

      mlir =
        (prev.mlir.override {
          inherit buildLlvmPackages;
        }).overrideAttrs
          (old: {
            # Already upstream in LLVM 24.
            patches = builtins.filter (
              patch: !(pkgs.lib.hasSuffix "mlir-tablegen-imported-target.patch" (toString patch))
            ) old.patches;
          });

      lld = prev.lld.override {
        inherit buildLlvmPackages;
      };
    }
  )
