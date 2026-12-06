// clang-format off
// REQUIRES: tms320, ti-c6000
// RUN: %ti-cl6x --silicon_version=6740 --abi=eabi --opt_level=1 \
// RUN:   --no_compress --disable_software_pipeline \
// RUN:   --compile_only %s --output_file=%t.o
// RUN: %llvm/llvm-readobj --file-headers --symbols %t.o | FileCheck %s --check-prefix=ELF
// RUN: %bin/mctomir --mcpu=c674x %t.o -o %t.mir
// RUN: %llvm/llc -run-pass=none -verify-machineinstrs %t.mir -o %t.rt.mir
// RUN: %llvm/llc -run-pass=none -verify-machineinstrs %t.rt.mir -o - | FileCheck %s
// clang-format on

// CGT 8.x, restricted to non-header 32-bit packets and no software loops.
// Check the compiled instructions, not fixed encodings or compiler scheduling.
int add_ints(int a, int b) { return a + b; }

float add_floats(float a, float b) { return a + b; }

// ELF: Arch: c6000
// ELF: Class: 32-bit
// ELF: DataEncoding: LittleEndian
// ELF: Machine: EM_TI_C6000
// ELF-DAG: Name: add_ints
// ELF-DAG: Name: add_floats

// CHECK: "target-cpu"="c674x"

// CHECK-LABEL: name: add_ints
// CHECK: tracksRegLiveness: false
// CHECK: C6_PACKET
// CHECK-DAG: ADD_{{[LSD][12]}}
// CHECK-DAG: C6_ISSUE
// CHECK: C6_EXIT
// CHECK-LABEL: name: add_floats
// CHECK: tracksRegLiveness: false
// CHECK: C6_PACKET
// CHECK-DAG: ADDSP_{{[LS][12]}}
// CHECK-DAG: C6_ISSUE
// CHECK: C6_EXIT
