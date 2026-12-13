// SPDX-License-Identifier: GPL-3.0-or-later
// Portable checks; on arm64, -march=armv8.6-a -DTEST_FLAGM2 compares the
// fallback to real instruction results (or qemu-aarch64 -cpu max).
#include "../../kernel/arm_flags.h"
#include <cassert>
#include <initializer_list>
#include <cstdio>

using idroid::isa_compat::emulate_flags;

static uint64_t run(uint32_t instruction, uint64_t x5, uint64_t nzcv) {
  uint64_t regs[31] = {};
  regs[5] = x5;
  constexpr uint64_t preserved = 0x1000003c0ull;
  uint64_t ps = (nzcv << 28) | preserved;
  assert(emulate_flags(instruction, regs, ps));
  assert((ps & ~0xf0000000ull) == preserved);
  return ps >> 28 & 15;
}

int main() {
  uint64_t regs[31] = {}, ps = 123;
  for (uint32_t op : {0xd503201fu, 0xba000410u, 0x3a00080cu, 0xd500407fu}) {
    assert(!emulate_flags(op, regs, ps));
    assert(ps == 123);
  }
  assert(run(0xd500401f, 0, 3) == 1);
  assert(run(0xd500405f, 0, 3) == 4);
  assert(run(0xd500403f, 0, 4) == 3);
  assert(run(0xba0204ad, 0xd0, 2) == 15);
  assert(run(0xba1f87ef, 0, 15) == 0);
  assert(run(0x3a0008ad, 128, 2) == 11);
  assert(run(0x3a0048ad, 65536, 2) == 7);
  assert(run(0x3a004bed, 123, 0) == 4);
#if defined(__aarch64__) && defined(TEST_FLAGM2)
  for (uint64_t f = 0; f < 16; ++f) for (uint64_t x = 0; x < 131072; ++x) {
    uint64_t out;
#define COMPARE(word, instruction) do { \
    asm volatile("msr nzcv,%1; " instruction "; mrs %0,nzcv" : "=r"(out) : "r"(f << 28), "r"(x) : "cc"); \
    assert(run(word, x, f) == (out >> 28)); \
  } while (0)
    COMPARE(0x3a0008ad, "setf8 %w2");
    COMPARE(0x3a0048ad, "setf16 %w2");
    COMPARE(0xba0204ad, "rmif %2,#4,#13");
    COMPARE(0xd500401f, "cfinv");
    COMPARE(0xd500405f, "axflag");
    COMPARE(0xd500403f, "xaflag");
#undef COMPARE
  }
  puts("FlagM differential checks passed");
#endif
  puts("armflagstest passed");
}
