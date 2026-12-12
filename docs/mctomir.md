% MCTOMIR(1) bleach mctomir user manual | Version 0.1.0 % Alexander Romanov % July 19, 2025

Machine code to LLVM MIR lifter tool.

# SYNOPSIS

```sh
mctomir ELF_FILE [OPTIONS]
```

# DESCRIPTION

mctomir is a simple tool to lift LLVM MIR code from target ELF file. Lifted MIR code can be used as input file of
llvm-bleach.

# Input formats

Input is an ELF object, executable or shared library with defined `STT_FUNC`
symbols in executable sections. Only symbol-covered code is lifted. A
zero-size symbol extends to the next function in the same section or the
section end. Aliases, overlapping ranges, duplicate names, invalid words
and truncation are errors. C67x+ requires little-endian ELF32 with
`EM_TI_C6000`; raw words and TI COFF are not CLI input. In particular the
installed TI CGT 8.3.15 `asm6x -mv6700` reference `.obj` is not ELF. Use
checked encoding bytes in an ELF fixture; CGT 8.3.15 is not an independent
validator for C67x+-only instructions.

## Architecture testing

The default LLVM 23.1.0 development shell has been tested with the following
freestanding ELF object probes. These results concern mctomir, not llvm-bleach's
instruction semantics configurations.

| Target | CPU / mode | Result |
| --- | --- | --- |
| AArch64 little-endian | Cortex-A53 (`-O0`, `-O2`), Cortex-A72, Neoverse-N1 (`-O2`) | Lifted MIR passes parsing and machine verification with the test adapter below |
| x86-64 | Default (`-O0`), x86-64 and Haswell (`-O2`) | Same |
| ARMv5TE / ARMv7-A | ARM926EJ-S / Cortex-A9 | Rejected before decoding |
| Thumb ARMv6-M / ARMv7-M / ARMv7E-M | Cortex-M0 / M3 / M4 | Rejected before decoding |
| AArch64 big-endian | Cortex-A53 | Rejected before decoding |
| x86-32 | i386 | Rejected before decoding |
| PowerPC32 big-endian / PowerPC64 little-endian | Default | Rejected before decoding |
| MIPS32 little-endian | Default | Rejected before decoding |

The rejection is an explicit architecture allowlist in
`elf_disassembler::get_disasm_features` (`lib/mctomir/elf-loader.cpp`), not
evidence that the LLVM backend lacks a disassembler. Enabling these targets
will require further verification, especially Thumb mode selection and
architectures with delay slots.

The reproducible tests are in `test/tools/mctomir/architectures-*.test` and
`architecture-branch-targets.test`. Compiler probes cover integer arithmetic,
loads/stores, returns, and conditional loops, including stack accesses at
`-O0`. Assembly fixtures separately check exact forward/backward branch
destinations and CFG successors on AArch64 and x86-64. CPU selections do not
imply coverage of every extension supported by those CPUs. SIMD, floating
point, calls/relocations, linked executables and shared libraries are not
covered by this new architecture matrix.

**Verification caveat:** the generic lifter currently emits IR declarations
alongside machine bodies. `llc` skips machine verification for declarations.
The test pipelines replace these with minimal `unreachable` IR definitions,
leave all machine instructions intact, and run
`llc -run-pass=none -verify-machineinstrs`. FileCheck checks that all three
machine bodies survive the round trip. Passing is a structural MIR check,
not an execution-equivalence proof or an assertion that unmodified output
works with every downstream MIR consumer.

Run the matrix and existing mctomir tests in the default shell:

```sh
nix develop . --command cmake --build build
nix develop . --command ctest --test-dir build -R mctomir-tool-test --output-on-failure
```

The unsupported-target tests explicitly expect the current loader diagnostic;
their passing status does **not** mean those architectures can be lifted.
RISC-V retains its existing tests. The optional TMS320 tests are separate.

## C67x+ structural MIR contract

For little-endian C6000 ELF, `C6_PACKET section-index, address, words, cycles`
introduces an execute packet. Its next `words` source instructions correspond
to consecutive 4-byte words. SPRU733A §2.1 and ch. 4 distinguish p-bit-linked
execute packets (up to eight words) from aligned 32-byte fetch packets. C67x+
execute packets may span fetch packets. The lifter checks packet length and
duplicate functional units (§3.7.1); it is not a general schedule verifier.
Zero cycles marks IDLE's indeterminate time until wake-up.

`C6_ISSUE raw-word, ...` retains the complete encoding and original decoded
branch operands (including predicate, displacement/register and delay). It
samples its inputs at issue. A commit refers to the issue by its address;
it does not read those registers again. `C6_COMMIT[_COND] issue-address, %bb`
transfers locally; `C6_EXIT[_COND] issue-address` represents an external or
indirect destination. Conditional commits also fall through. The five delay
cycles count execute packets, with a serial NOP consuming its count
(SPRU733A ch. 3, B and NOP). The current lifter rejects a transfer inside a
multicycle NOP, multicycle parallel NOPs, overlapping delayed branches,
entries into the middle of a packet or a delay window, a conditional commit
without an in-function continuation, and relocations against code. A direct
branch outside its function keeps its signed word displacement and original
PC (`PCE1 = PC & ~31`); it does not acquire an inter-function CFG edge.

These records support MIR printing, parsing and verification. They are not
inputs to optimization, scheduling or executable lowering. Parallel operations
read packet-start registers; conflicting writes, repeated reads and delayed
results require architectural timing. False predicates preserve destinations,
including load results and base writeback. The opcode distinguishes 40-bit
integers from 64-bit register pairs. AMR circular addressing, saturation,
floating-point and interrupt state have incomplete dependencies; see the
backend's `BackendOverview.md` and SPRU733A instruction pipeline tables.

For example, Table 4-2 gives these **result delay slots**, distinct from the
per-packet issue time recorded here: single-cycle and stores 0; 16×16
multiply, two-cycle DP and DP compare 1; four-cycle operations 3; loads and
INTDP 4; ADDDP/SUBDP 6; MPYI 8; MPYID/MPYDP 9; MPYSPDP 6; MPYSP2DP 4.
MPYI/MPYID read operands through E4; MPYDP reads different halves through
E4, and MPYSPDP rereads its scalar input in E2. These are opcode semantics,
not additional synthetic reads/writes emitted by mctomir.

# OPTIONS

**--mcpu=\<CPU>**, **--mattr=\<FEATURES>**

Select the CPU and comma-separated LLVM target features. C674x input requires
`--mcpu=c674x` (or `c6740`). The current subset accepts non-header 32-bit code;
compile TI fixtures with `--no_compress --disable_software_pipeline`.
Fetch-packet headers are inspected using section bytes, including bytes beyond
function boundaries. If the enclosing header is unavailable, `+no-compact`
may be used only when non-header input has been independently established.

C674x BNOP counts 0–5 retain their inserted NOP cycles in `C6_PACKET` timing.
A count of 5 commits in the issue packet; a count of 3 leaves two further
delay cycles. The raw BNOP operands remain in `C6_ISSUE`. Counts above five,
compact packets and software-loop instructions are not supported.

**--help**

```
Display available options.
```

**-o \<PATH>**

```
Output file for LLVM MIR.
```

**-symtab-file=\<PATH>**

```
File to save YAML-serialized symbol table to. This file can be used later by
llvm-bleach for lifting indirect branches.
```

# EXAMPLES

1. Lift ELF code from ./myfunc.elf and print lifted LLVM MIR on stdout.

```sh
mctomir ./myfunc.elf -o -
```

1. Lift ELF code from ./riscv-foo.elf file, print lifted LLVM MIR to ./riscv-foo.mir.

```sh
mctomir ./riscv-foo.elf -o ./riscv-foo.mir
```

1. Lift ELF code from ./riscv-foo.elf file, print lifted LLVM MIR to ./riscv-foo.mir. Save symbol table to symtab.yaml

```sh
mctomir ./riscv-foo.elf -o ./riscv-foo.mir -symtab-file=symtab.yaml
```
