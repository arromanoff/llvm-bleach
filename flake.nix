{
  description = "llvm-bleach";

  inputs = {
    nixpkgs.url = "github:nixos/nixpkgs/nixos-unstable";
    flake-parts.url = "github:hercules-ci/flake-parts";
    treefmt-nix = {
      url = "github:numtide/treefmt-nix";
      inputs.nixpkgs.follows = "nixpkgs";
    };
    snippy = {
      url = "github:LLVM-Snippy/llvm-snippy";
      flake = false;
    };
    llvm-project = {
      url = "github:arromanoff/llvm-project/tms320";
      flake = false;
    };
  };

  outputs =
    inputs@{ flake-parts, treefmt-nix, ... }:
    let
      mkScope =
        pkgs:
        import ./nix/scope.nix {
          inherit pkgs;
          llvmSource = inputs.llvm-project;
          snippySource = inputs.snippy;
        };
      scopeOverlays = import ./nix/scope-overlays.nix;
    in
    flake-parts.lib.mkFlake { inherit inputs; } {
      imports = [ treefmt-nix.flakeModule ];
      systems = [
        "x86_64-linux"
        "aarch64-linux"
      ];

      flake.overlays.default = final: _: {
        bleachPackages = mkScope final;
      };
      flake.lib.scopeOverlays = scopeOverlays;

      perSystem =
        { pkgs, ... }:
        let
          bleach = mkScope pkgs;
          tms320 = bleach.overrideScope scopeOverlays.tms320;
          static = bleach.overrideScope scopeOverlays.static;
          tms320Static = tms320.overrideScope scopeOverlays.static;
        in
        {
          imports = [ ./nix/treefmt.nix ];
          legacyPackages = {
            inherit
              bleach
              tms320
              static
              tms320Static
              ;
          };

          packages = {
            default = bleach.llvm-bleach;
            llvm-bleach = bleach.llvm-bleach;
            llvm-bleach-tms320 = tms320.llvm-bleach;
            llvm-bleach-static = static.llvm-bleach;
            llvm-bleach-tms320-static = tms320Static.llvm-bleach;
            llvmSnippy = bleach.llvmSnippy;
          }
          // pkgs.lib.optionalAttrs pkgs.stdenv.hostPlatform.isx86_64 {
            ti-cgt-c6000 = bleach.ti-cgt-c6000;
          };

          checks = {
            llvm-bleach = bleach.llvm-bleach;
            llvm-bleach-tms320 = tms320.llvm-bleach;
          };

          devShells = {
            default = bleach.devShell;
            tms320 = tms320.devShell;
          };
        };
    };
}
