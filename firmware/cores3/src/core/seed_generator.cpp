// ============================================================================
// firmware/cores3/src/core/seed_generator.cpp
// Bit-for-bit identical RNG draw order to sim/core/seed_generator.js!
// ============================================================================
#include "seed_generator.h"
#include "rng.h"
#include <cstdio>

namespace bomb {

namespace {
template <typename T>
void shuffleArray(T* arr, uint32_t count, XorShift32& rng) {
  for (uint32_t i = count - 1; i > 0; --i) {
    uint32_t j = rng.range(0, i + 1);
    T tmp = arr[i];
    arr[i] = arr[j];
    arr[j] = tmp;
  }
}
} // namespace

BombConfig generateBombConfig(uint32_t seed, DifficultyId difficultyId) {
  uint8_t diffIdx = static_cast<uint8_t>(difficultyId);
  if (diffIdx > 2) diffIdx = 1;

  BombConfig cfg = {};
  cfg.seed = seed;
  cfg.difficulty = DIFFICULTY_PROFILES[diffIdx];
  const DifficultyConfig& diff = cfg.difficulty;

  XorShift32 rng(seed ^ (static_cast<uint32_t>(diffIdx) * 0x517cc1b7u));

  // 1. Model Series (MK2..MK5) & Lot (01..99)
  cfg.seriesNum = static_cast<uint8_t>(rng.range(2, 6));
  cfg.lotNum    = static_cast<uint8_t>(rng.range(1, 100));
  std::snprintf(cfg.modelLot, sizeof(cfg.modelLot), "MK%u-%02u", cfg.seriesNum, cfg.lotNum);

  // 2. Bottom OLED Subsystems
  const bool serOn = rng.range(0, 2) == 1;
  const bool parOn = rng.range(0, 2) == 1;
  const bool usbOn = rng.range(0, 2) == 1;
  const bool netOn = rng.range(0, 2) == 1;
  cfg.featureMask = 0;
  if (serOn) cfg.featureMask |= FEATURE_SER;
  if (parOn) cfg.featureMask |= FEATURE_PAR;
  if (usbOn) cfg.featureMask |= FEATURE_USB;
  if (netOn) cfg.featureMask |= FEATURE_NET;
  cfg.barcodeBits = rng.nextU32();

  // 3. Stage 1 — Patchbay (Live Multimeter Probing)
  const uint8_t baseProbeCol = static_cast<uint8_t>(cfg.seriesNum - 1);
  const bool errata1 = diff.patchAllowErrata1 && netOn;
  const uint8_t probeCol = static_cast<uint8_t>(baseProbeCol + (errata1 ? 2 : 0));
  const PatchBridge probeBr = { static_cast<int8_t>(probeCol - 1), static_cast<int8_t>(probeCol - 1 + 6) };

  const PatchReadingDef& reading = PATCH_READINGS[rng.range(0, 4)];
  const bool errata2 = diff.patchAllowErrata2 && serOn;
  const bool mustLeave = diff.patchAlwaysLeaveProbe
    ? true
    : (errata2 ? !reading.leaveDefault : reading.leaveDefault);

  PatchBridge shuntBr = reading.primary;
  if (mustLeave && bridgeUsesAnyPin(probeBr, shuntBr.fromPin, shuntBr.toPin)) {
    shuntBr = reading.fallback;
  }

  cfg.patch.probeCol = probeCol;
  cfg.patch.probeBridge = probeBr;
  cfg.patch.readingId = reading.id;
  cfg.patch.readingCode = reading.code;
  cfg.patch.errata1ProbeShift = errata1;
  cfg.patch.errata2ReverseLeave = errata2;
  cfg.patch.mustLeaveProbe = mustLeave;
  cfg.patch.shuntBridge = shuntBr;

  // 4. Stage 2 — Simon (3-Phase Schematic Glyph)
  cfg.simonGlyphId = static_cast<uint8_t>(rng.range(0, 6));
  cfg.simonSeqLen = diff.simonMaxStage;
  for (uint8_t i = 0; i < diff.simonMaxStage; ++i) {
    cfg.simonSequence[i] = static_cast<uint8_t>(rng.range(0, 3));
  }

  // 5. Stage 3 — Safe Cracker (Words + Absolute / Relative Delta)
  cfg.safeStepCount = diff.safeTumblers;
  if (diff.safeUseHomophones) {
    SafeWordDef pool[16];
    for (int i = 0; i < 16; ++i) pool[i] = SAFE_WORDS_HOMOPHONE[i];
    shuffleArray(pool, 16, rng);
    for (uint8_t i = 0; i < diff.safeTumblers; ++i) {
      SafeWordDef e = pool[i];
      if (diff.safeNetReversesDir && netOn) e.dir = static_cast<int8_t>(-e.dir);
      if (!diff.safeAllowDeltas) e.isDelta = false;
      cfg.safeSteps[i] = e;
    }
  } else {
    SafeWordDef pool[8];
    for (int i = 0; i < 8; ++i) pool[i] = SAFE_WORDS_EASY[i];
    shuffleArray(pool, 8, rng);
    for (uint8_t i = 0; i < diff.safeTumblers; ++i) {
      SafeWordDef e = pool[i];
      if (diff.safeNetReversesDir && netOn) e.dir = static_cast<int8_t>(-e.dir);
      if (!diff.safeAllowDeltas) e.isDelta = false;
      cfg.safeSteps[i] = e;
    }
  }

  // 6. Stage 4 — Morse (3-Letter RGB Beacon + Non-Wrapping 3x3 Grid)
  for (int i = 0; i < 9; ++i) cfg.morse.grid[i] = MORSE_GRID_WORDS[i];
  shuffleArray(cfg.morse.grid, 9, rng);
  cfg.morse.beaconColor = MORSE_COLORS[rng.range(0, 4)];

  uint8_t shiftDist = 0;
  if (diff.morseUseColorOffset) {
    shiftDist = (diff.morseAllowDoubleShift && serOn) ? 2 : 1;
  }
  const int minRow = cfg.morse.beaconColor.dRow < 0 ? shiftDist : 0;
  const int maxRow = cfg.morse.beaconColor.dRow > 0 ? (2 - shiftDist) : 2;
  const int minCol = cfg.morse.beaconColor.dCol < 0 ? shiftDist : 0;
  const int maxCol = cfg.morse.beaconColor.dCol > 0 ? (2 - shiftDist) : 2;

  const int bRow = static_cast<int>(rng.range(minRow, maxRow + 1));
  const int bCol = static_cast<int>(rng.range(minCol, maxCol + 1));
  const uint8_t beaconIdx = static_cast<uint8_t>(bRow * 3 + bCol);
  const int tRow = bRow + cfg.morse.beaconColor.dRow * shiftDist;
  const int tCol = bCol + cfg.morse.beaconColor.dCol * shiftDist;
  const uint8_t targetIdx = static_cast<uint8_t>(tRow * 3 + tCol);

  cfg.morse.beaconIdx = beaconIdx;
  cfg.morse.beaconWord = cfg.morse.grid[beaconIdx].word;
  cfg.morse.shiftDist = shiftDist;
  cfg.morse.targetIdx = targetIdx;
  cfg.morse.targetWord = cfg.morse.grid[targetIdx].word;
  cfg.morse.targetReply = cfg.morse.grid[targetIdx].reply;
  cfg.morse.targetPattern = cfg.morse.grid[targetIdx].pattern;
  cfg.morse.targetRawDots = cfg.morse.grid[targetIdx].rawDots;

  // 7. Stage 5 — Stroop Override Test
  cfg.stroopRoundCount = diff.stroopRounds;
  for (uint8_t r = 0; r < diff.stroopRounds; ++r) {
    uint8_t wordCid = static_cast<uint8_t>(rng.range(0, 4));
    uint8_t inkCid  = static_cast<uint8_t>(rng.range(0, 4));
    if (inkCid == wordCid && rng.range(0, 4) != 0) {
      inkCid = static_cast<uint8_t>((wordCid + 1 + rng.range(0, 3)) % 4);
    }

    char keys[12];
    uint32_t keyPoolLen = 4;
    if (diff.stroopIncludeSymbols) {
      const char full[12] = { '1','2','3','4','5','6','7','8','9','*','0','#' };
      for (int i = 0; i < 12; ++i) keys[i] = full[i];
      keyPoolLen = 12;
    } else {
      const char easy[4] = { '1','2','3','4' };
      for (int i = 0; i < 4; ++i) keys[i] = easy[i];
      keyPoolLen = 4;
    }
    shuffleArray(keys, keyPoolLen, rng);

    uint8_t cols[4] = { 0, 1, 2, 3 };
    shuffleArray(cols, 4, rng);

    StroopRoundConfig& sr = cfg.stroopRounds[r];
    sr.wordColorId = wordCid;
    sr.wordText = STROOP_COLORS[wordCid].name;
    sr.inkColorId = inkCid;
    for (int i = 0; i < 4; ++i) {
      sr.boxes[i] = { keys[i], cols[i] };
    }
  }

  return cfg;
}

} // namespace bomb
