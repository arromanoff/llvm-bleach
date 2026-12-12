# llvm-bleach

llvm-bleach is a tool for lifting LLVM MIR files to LLVM IR. The main feature
of bleach is that it has no backends inside the tool itself. It only uses
platform-independent LLVM MC library information and input configuration files
(that can be modified by user). Currently bleach ships with configuration
files for a subset of RISC-V instructions (rv32/64 with M extension). To add
any other architecture to llvm-bleach one only needs to write a configuration
file describing target platform instructions. No source modification required.

## Build

Build with [Nix](https://nixos.org/download/) on x86_64 or aarch64 Linux:

```sh
nix build .
```

The default package uses Nixpkgs LLVM. For a static musl build, use
`nix build .#llvm-bleach-static`. Both install into `result/`.

Run:

```sh
# Generate config file (optional)
result/bin/bleach-config-gen --march rv64imdf --template-dir result/share/templates -o newconfig.yaml
# Run bleach with generated config file
result/bin/llvm-bleach path/to/program.mir --instructions=newconfig.yaml
```

## Developer build

Enter the development shell:

```sh
nix develop .
```

Configure, build, and test using the shell's CMake flags:

```sh
cmake -S . -B build $cmakeFlags
cmake --build build
ctest --test-dir build --output-on-failure
```

Optional C674x compiler-to-MIR tests use the packaged TI CGT 8.5 compiler:

```sh
NIXPKGS_ALLOW_UNFREE=1 nix build --impure .#ti-cgt-c6000 --out-link result-ti
nix develop .#tms320
cmake -S . -B build-ti $cmakeFlags -DMCTOMIR_ENABLE_TI_TESTS=ON \
  -DMCTOMIR_TI_CL6X="$PWD/result-ti/bin/cl6x"
cmake --build build-ti
ctest --test-dir build-ti -R mctomir-tool-test --output-on-failure
```

The optional TMS320 fork is available as the `tms320` shell and
`llvm-bleach-tms320` package (also `llvm-bleach-tms320-static`);
use a separate build directory when switching shells.

Run `nix flake check` for package tests and formatting, or `nix fmt` to format.

### Guides

llvm-bleach currently comes with documentation for all of 3 distributed tools:

- [llvm-bleach](./docs/bleach.md) - LLVM MIR to LLVM IR lifter
- [mctomir](./docs/mctomir.md) - machine code to MIR lifter
- [bleach-config-gen](./docs/bleach-config-gen.md) - helper tool to generate
  architecture configs for llvm-bleach from available templates.

### Platform Support

#### AArch64

Generate the scalar AArch64 configuration with:

```sh
result/bin/bleach-config-gen --march aarch64 --template-dir result/share/templates -o aarch64.yaml
```

The template covers a subset of 64-bit integer operations: add/subtract,
shifted-register and immediate logic, wide moves, variable shifts and rotates,
multiply/add/subtract, high multiplication, division, bit counting/reversal,
scaled and unscaled 64-bit loads/stores, and conditional/indirect branches.
Logical immediates and shifts use LLVM's encoded operands. Subtract-with-flags
and conditional branches use the external `i64 NZCV` global, which must be
provided by the caller when executing lifted code.

32-bit W-register operations, floating-point/SIMD, and pre/post-indexed or
paired memory operations are not yet covered by this template.

#### RISC-V

Currently llvm-bleach supports rv64/rv32 basic instruction sets for I configurations.
Supported extensions include:

- M - Integer multiplication and division
- F - Single-precision floating-point operations
- D - Double-precision floating-point operations

> [!NOTE]
> mctomir uses LLVM's target information, but the default loader currently
> enables only RISC-V, little-endian AArch64, and x86-64. Arithmetic, memory,
> and branch probes are tested for several AArch64 and x86-64 CPUs; ARM32,
> Thumb, x86-32, and other tested targets are currently rejected by the loader.
> See the [architecture test results](./docs/mctomir.md#architecture-testing)
> for coverage and limitations.
