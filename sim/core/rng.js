// ============================================================================
// sim/core/rng.js — Deterministic 32-bit xorshift32 PRNG
// Produces IDENTICAL sequences in JS and C++ uint32_t so CoreS3 & Cardputer
// Adv stay 100% synchronized by sharing only a single 32-bit seed over ESP-NOW.
// ============================================================================
(function (root) {
  'use strict';

  const BombSim = (root.BombSim = root.BombSim || {});

  function createRng(seed) {
    let state = (seed >>> 0) || 0x13579bdf;

    function nextU32() {
      let x = state;
      x ^= (x << 13) >>> 0;
      x ^= (x >>> 17) >>> 0;
      x ^= (x << 5) >>> 0;
      state = x >>> 0;
      return state;
    }

    function range(minInclusive, maxExclusive) {
      const span = (maxExclusive - minInclusive) >>> 0;
      return minInclusive + (nextU32() % span);
    }

    function pick(arr) {
      return arr[range(0, arr.length)];
    }

    return { nextU32, range, pick, getState: () => state };
  }

  BombSim.createRng = createRng;

  if (typeof module !== 'undefined' && module.exports) {
    module.exports = BombSim;
  }
})(typeof window !== 'undefined' ? window : globalThis);
