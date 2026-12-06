// clang-format off
// REQUIRES: tms320, ti-c6000
// RUN: %ti-cl6x --silicon_version=6740 --abi=eabi --opt_level=1 \
// RUN:   --no_compress --disable_software_pipeline \
// RUN:   --compile_only %s --output_file=%t.o
// RUN: %llvm/llvm-readobj --file-headers %t.o | FileCheck %s --check-prefix=ELF
// RUN: %bin/mctomir --mcpu=c674x %t.o -o %t.mir
// RUN: %llvm/llc -run-pass=none -verify-machineinstrs %t.mir -o %t.rt.mir
// RUN: %llvm/llc -run-pass=none -verify-machineinstrs %t.rt.mir -o - | FileCheck %s
// clang-format on

// No globals or runtime helpers: the fixture needs no code relocations.
unsigned increment(volatile unsigned *p) {
  unsigned value = *p + 1;
  *p = value;
  return value;
}

// ELF: Arch: c6000
// ELF: Class: 32-bit
// ELF: DataEncoding: LittleEndian
// ELF: Machine: EM_TI_C6000

// CHECK-LABEL: name: increment
// CHECK: tracksRegLiveness: false
// CHECK: C6_PACKET
// CHECK-DAG: LDW_
// CHECK-DAG: STW_
// CHECK-DAG: C6_ISSUE
// CHECK: C6_EXIT
