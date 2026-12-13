// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <bit>
#include <cstdint>

namespace idroid::isa_compat {

// FlagM/FlagM2: pre-v8.4 cores can trap on an app's inlined flag operations.
// Called only on SIGILL. Match the complete encoding, leave other traps to iOS.
// Take a pointer since the Linux context can use a different 64-bit typedef.
template<class Word>
inline bool emulate_flags(uint32_t insn, const Word* regs, Word& pstate) {
  static_assert(sizeof(Word) == 8);
  uint32_t f = (pstate >> 28) & 15;
  const unsigned rn = (insn >> 5) & 31;
  if (insn == 0xd500401f) {  // CFINV
    f ^= 2;
  } else if (insn == 0xd500405f) {  // AXFLAG: Arm to alternative FP flags
    f = (f & 1) ? 4 : (f & 6);
  } else if (insn == 0xd500403f) {  // XAFLAG: Z,C encode LT,GT,unordered,EQ
    constexpr uint32_t arm[] = {8, 2, 3, 6};
    f = arm[(f >> 1) & 3];
  } else if ((insn & 0xffe07c10u) == 0xba000400u) {  // RMIF
    const auto bits = std::rotr(static_cast<uint64_t>(rn == 31 ? 0 : regs[rn]), (insn >> 15) & 63);
    const unsigned mask = insn & 15;
    f = (f & ~mask) | (bits & mask);
  } else if ((insn & 0xffffbc1fu) == 0x3a00080du) {  // SETF8, SETF16
    const unsigned width = (insn & 0x4000) ? 16 : 8;
    const uint32_t x = rn == 31 ? 0 : regs[rn];
    const unsigned n = (x >> (width - 1)) & 1;
    const unsigned z = (x & ((1u << width) - 1)) == 0;
    const unsigned v = n ^ ((x >> width) & 1);
    f = (n << 3) | (z << 2) | (f & 2) | v;
  } else {
    return false;
  }
  pstate = (pstate & ~0xf0000000ull) | (static_cast<uint64_t>(f) << 28);
  return true;
}

}  // namespace idroid::isa_compat
