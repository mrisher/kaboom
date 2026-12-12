// ============================================================================
// firmware/cores3/src/core/rng.h — Bit-exact 32-bit xorshift32 PRNG
// Produces 100% IDENTICAL sequences to sim/core/rng.js and Cardputer Adv!
// ============================================================================
#pragma once

#include <cstdint>

namespace bomb {

struct XorShift32 {
  uint32_t state;

  explicit XorShift32(uint32_t seed) : state(seed ? seed : 0x13579bdfu) {}

  uint32_t nextU32() {
    uint32_t x = state;
    x ^= (x << 13);
    x ^= (x >> 17);
    x ^= (x << 5);
    state = x;
    return state;
  }

  uint32_t range(uint32_t minInc, uint32_t maxExc) {
    uint32_t span = maxExc - minInc;
    return minInc + (nextU32() % span);
  }
};

} // namespace bomb
