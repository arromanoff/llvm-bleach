#include <assert.h>
#include <stddef.h>
#include <stdint.h>

uint64_t NZCV;

extern void bleached_signed_greater(struct register_state *);
extern void bleached_zero(struct register_state *);
extern void bleached_nonzero(struct register_state *);
extern void bleached_bit_clear(struct register_state *);
extern void bleached_bit_set(struct register_state *);
extern void bleached_memory(struct register_state *);

// The GPR64 state follows LLVM register order: FP, LR, SP, XZR, X0..X28.
enum { X0 = 4, X1, X2, X3, X4 };

static void check_branch(void (*function)(struct register_state *), int64_t lhs,
                         int64_t rhs, int64_t expected) {
  struct register_state state = {0};
  state.GPR64[X0] = lhs;
  state.GPR64[X1] = rhs;
  state.FLAGS[0] = 0x12345678;
  state.stack[0] = INT64_C(0x123456789abcdef);
  function(&state);
  assert(state.GPR64[X0] == expected);
  assert(state.GPR64[X1] == rhs);
  // An implicit NZCV def must not receive the i64 arithmetic result.
  assert(state.FLAGS[0] == 0x12345678);
  assert(state.stack[0] == INT64_C(0x123456789abcdef));
}

int main(void) {
  const int64_t values[] = {INT64_MIN, -1, 0, 1, INT64_MAX};
  for (size_t i = 0; i < sizeof(values) / sizeof(values[0]); ++i) {
    int64_t lhs = values[i];
    check_branch(bleached_zero, lhs, 0, lhs == 0);
    check_branch(bleached_nonzero, lhs, 0, lhs != 0);
    check_branch(bleached_bit_clear, lhs, 0, lhs >= 0);
    check_branch(bleached_bit_set, lhs, 0, lhs < 0);
    for (size_t j = 0; j < sizeof(values) / sizeof(values[0]); ++j)
      check_branch(bleached_signed_greater, lhs, values[j], lhs > values[j]);
  }

  uint64_t memory[] = {11, 22, 33, 44};
  struct register_state state = {0};
  state.GPR64[X0] = (intptr_t)memory;
  state.GPR64[X1] = INT64_C(0x123456789abcdef);
  bleached_memory(&state);
  assert(memory[0] == 11 && memory[1] == 22 && memory[3] == 44);
  assert(memory[2] == UINT64_C(0x123456789abcd10));
  assert(state.GPR64[X0] == INT64_C(0x123456789abcd10));
  assert(state.GPR64[X2] == INT64_C(0x123456789abcdef));
  return 0;
}
