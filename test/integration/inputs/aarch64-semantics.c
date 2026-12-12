#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

uint64_t NZCV;
static uint64_t memory[4];

void *bleach_try_get_real_addr(uint64_t address) {
  if (address >= 0x1000 && address < 0x1020)
    return (char *)memory + address - 0x1000;
  return 0;
}

#define BINARY(name) extern uint64_t name(uint64_t, uint64_t)
#define TERNARY(name) extern uint64_t name(uint64_t, uint64_t, uint64_t)
#define UNARY(name) extern uint64_t name(uint64_t)
TERNARY(ADDXri);
TERNARY(SUBXri);
TERNARY(ADDXrs);
TERNARY(SUBXrs);
TERNARY(ORRXrs);
TERNARY(ANDXrs);
TERNARY(EORXrs);
TERNARY(BICXrs);
TERNARY(ORNXrs);
TERNARY(EONXrs);
TERNARY(SUBSXri);
TERNARY(SUBSXrs);
TERNARY(MOVKXi);
TERNARY(MADDXrrr);
TERNARY(MSUBXrrr);
TERNARY(EXTRXrri);
BINARY(MOVZXi);
BINARY(MOVNXi);
BINARY(ANDXri);
BINARY(ORRXri);
BINARY(EORXri);
BINARY(LSLVXr);
BINARY(LSRVXr);
BINARY(ASRVXr);
BINARY(RORVXr);
BINARY(SDIVXr);
BINARY(UDIVXr);
BINARY(SMULHrr);
BINARY(UMULHrr);
BINARY(LDRXui);
BINARY(LDURXi);
UNARY(CLZXr);
UNARY(CLSXr);
UNARY(REVXr);
UNARY(RBITXr);
extern void STRXui(uint64_t, uint64_t, uint64_t);
extern void STURXi(uint64_t, uint64_t, uint64_t);
extern bool CBZX(uint64_t);
extern bool CBNZX(uint64_t);
extern bool TBZX(uint64_t, uint64_t);
extern bool TBNZX(uint64_t, uint64_t);
extern bool Bcc(uint64_t, uint32_t);

int main(void) {
  assert(ADDXri(1, 2, 12) == 8193);
  assert(SUBXri(8193, 2, 12) == 1);
  assert(ADDXrs(1, 3, 4) == 49);
  assert(SUBXrs(10, 32, 64 + 3) == 6);
  assert(SUBXrs(10, -16, 128 + 2) == 14);
  assert(ORRXrs(0, 1, 192 + 1) == (UINT64_C(1) << 63));
  assert(ORRXrs(0, 42, 192) == 42);
  assert(ANDXrs(0xff, 3, 4) == 0x30);
  assert(EORXrs(0xff, 3, 4) == 0xcf);
  assert(BICXrs(0xff, 3, 4) == 0xcf);
  assert(ORNXrs(0, 3, 4) == ~UINT64_C(0x30));
  assert(EONXrs(0xff, 3, 4) == ~UINT64_C(0xcf));
  assert(MOVZXi(0x1234, 48) == UINT64_C(0x1234000000000000));
  assert(MOVNXi(0x1234, 16) == ~UINT64_C(0x12340000));
  assert(MOVKXi(UINT64_MAX, 0x1234, 32) == UINT64_C(0xffff1234ffffffff));
  assert(MADDXrrr(7, 9, 2) == 65);
  assert(MSUBXrrr(7, 9, 2) == (uint64_t)-61);
  assert(SMULHrr(-2, 3) == UINT64_MAX);
  assert(UMULHrr(UINT64_MAX, 2) == 1);
  assert(SDIVXr(-17, 3) == (uint64_t)-5);
  assert(SDIVXr(INT64_MIN, -1) == (uint64_t)INT64_MIN);
  assert(SDIVXr(42, 0) == 0);
  assert(UDIVXr(42, 0) == 0);
  assert(UDIVXr(UINT64_MAX, 2) == INT64_MAX);
  assert(LSLVXr(1, 65) == 2);
  assert(LSRVXr(UINT64_MAX, 127) == 1);
  assert(ASRVXr(INT64_MIN, 63) == UINT64_MAX);
  assert(RORVXr(1, 64) == 1);
  assert(RORVXr(1, 65) == (UINT64_C(1) << 63));
  assert(EXTRXrri(0x12, 0x34, 0) == 0x34);
  assert(EXTRXrri(0x12, 0x34, 8) == UINT64_C(0x1200000000000000));
  assert(CLZXr(0) == 64 && CLZXr(1) == 63);
  assert(CLSXr(0) == 63 && CLSXr(UINT64_MAX) == 63);
  assert(CLSXr(INT64_MIN) == 0);
  assert(REVXr(UINT64_C(0x0123456789abcdef)) == UINT64_C(0xefcdab8967452301));
  assert(RBITXr(1) == (UINT64_C(1) << 63));

  // Exhaust every valid 64-bit logical immediate encoding against a bitwise
  // construction of the architectural repeated, rotated element.
  for (unsigned size = 2; size <= 64; size *= 2) {
    for (unsigned ones = 1; ones < size; ++ones) {
      for (unsigned rotation = 0; rotation < 64; ++rotation) {
        unsigned imms = ((-2 * size) | (ones - 1)) & 63;
        unsigned encoding = ((size == 64) << 12) | (rotation << 6) | imms;
        uint64_t expected = 0;
        for (unsigned bit = 0; bit < 64; ++bit)
          if ((bit + rotation) % size < ones)
            expected |= UINT64_C(1) << bit;
        assert(ANDXri(UINT64_MAX, encoding) == expected);
        assert(ORRXri(0, encoding) == expected);
        assert(EORXri(UINT64_MAX, encoding) == ~expected);
      }
    }
  }

  assert(SUBSXri(1, 1, 0) == 0 && NZCV == UINT64_C(0x60000000));
  assert(SUBSXri(0, 1, 0) == UINT64_MAX && NZCV == UINT64_C(0x80000000));
  assert(SUBSXrs(INT64_MIN, 1, 0) == INT64_MAX && NZCV == UINT64_C(0x30000000));
  for (unsigned flags = 0; flags < 16; ++flags) {
    NZCV = (uint64_t)flags << 28;
    bool n = flags & 8, z = flags & 4, c = flags & 2, v = flags & 1;
    bool expected[] = {
        z,    !z,      c,       !c,     n,      !n,           v,
        !v,   c && !z, !c || z, n == v, n != v, !z && n == v, z || n != v,
        true, true};
    for (unsigned cond = 0; cond < 16; ++cond) {
      if (Bcc(cond, 0) != expected[cond])
        fprintf(stderr, "flags=%u cond=%u actual=%d expected=%d\n", flags, cond,
                Bcc(cond, 0), expected[cond]);
      assert(Bcc(cond, 0) == expected[cond]);
    }
  }
  assert(CBZX(0) && !CBZX(1) && !CBNZX(0) && CBNZX(1));
  assert(TBZX(1, 63) && !TBNZX(1, 63));
  assert(!TBZX(INT64_MIN, 63) && TBNZX(INT64_MIN, 63));
  STRXui(42, 0x1000, 2);
  assert(memory[2] == 42 && LDRXui(0x1000, 2) == 42);
  STURXi(17, 0x1018, -8);
  assert(memory[2] == 17 && LDURXi(0x1018, -8) == 17);
  uint64_t fallback = 0;
  STRXui(99, (uintptr_t)&fallback, 0);
  assert(fallback == 99 && LDRXui((uintptr_t)&fallback, 0) == 99);
  return 0;
}
