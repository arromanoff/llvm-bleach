// Reuse exactly the C input from the RISC-V single-mul-func test.
// O0 emits 64-bit moves; optimized builds currently need W-register support.
// Disable compiler-wrapper hardening that adds paired frame saves/restores.
// RUN: aarch64-unknown-linux-gnu-clang -c -O0 -fomit-frame-pointer \
// RUN:   -fzero-call-used-regs=skip %S/inputs/single-mul-func.c -o %t.o
// RUN: %bin/mctomir %t.o -o %t.mir
// RUN: %config-gen-path/config-gen.rb --march aarch64 \
// RUN:   -d %config-gen-path/templates -o %t.yaml
// RUN: %bin/llvm-bleach %t.mir --instructions %t.yaml --noinline-instr \
// RUN:   --state-struct-file=%t.state.h > %t.ll
// RUN: opt -passes=verify -disable-output %t.ll
// RUN: clang -O2 -Dfoo=reference_foo -c %S/inputs/single-mul-func.c \
// RUN:   -o %t.reference.o
// RUN: clang -O1 -Wno-override-module -include %t.state.h %s %t.ll \
// RUN:   %t.reference.o -o %t.out
// RUN: %t.out
// Also exercise the ELF-input path and instruction inlining.
// RUN: %bin/llvm-bleach %t.o --instructions %t.yaml -o %t.inline.ll
// RUN: opt -passes=verify -disable-output %t.inline.ll
// RUN: clang -O2 -Wno-override-module -include %t.state.h %s %t.inline.ll \
// RUN:   %t.reference.o -o %t.inline.out
// RUN: %t.inline.out

#include <assert.h>
#include <limits.h>
#include <stddef.h>

extern long long reference_foo(long long);
extern void bleached_foo(struct register_state *);

static void check(long long input) {
  struct register_state state = {0};
  // LLVM's GPR64 order starts FP, LR, SP, XZR, X0.
  state.GPR64[4] = input;
  bleached_foo(&state);
  assert(state.GPR64[4] == reference_foo(input));
  assert(state.GPR64[2] == 0); // Stack pointer restored on return.
}

int main(void) {
  // Keep the source's signed multiplication within its defined range.
  const long long inputs[] = {
      LLONG_MIN / 42, -65537, -3, -1, 0, 1, 3, 65537, LLONG_MAX / 42,
  };
  for (size_t i = 0; i < sizeof(inputs) / sizeof(inputs[0]); ++i)
    check(inputs[i]);
  for (long long input = -1000; input <= 1000; ++input)
    check(input);
  return 0;
}
