// ============================================================================
// firmware/cores3/src/core/puzzles.cpp
// Seed generator, Nitroglycerine IMU guard, and all 5 puzzle state machines.
// Pure C++17, zero dynamic allocation, bit-exact mirror of sim/core/.
// ============================================================================
#include "puzzles.h"
#include <cmath>
#include <cstdio>
#include <cstring>

namespace bomb {

namespace {
inline void setFault(BombOutputs& out, const char* msg) {
  std::strncpy(out.coreDisplay.faultText, msg, sizeof(out.coreDisplay.faultText) - 1);
  out.coreDisplay.faultText[sizeof(out.coreDisplay.faultText) - 1] = '\0';
}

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

// ============================================================================
// DETERMINISTIC SEED GENERATOR (Bit-exact with sim/core/seed_generator.js)
// ============================================================================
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

  // 2. Underside Data Plate Subsystems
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

  // 3. Diagnostic Bus (Patchbay)
  const uint8_t baseProbeCol = static_cast<uint8_t>(cfg.seriesNum - 1);
  const bool errata1 = diff.patchAllowErrata() && netOn;
  const uint8_t probeCol = static_cast<uint8_t>(baseProbeCol + (errata1 ? 2 : 0));
  const PatchBridge probeBr = { static_cast<int8_t>(probeCol - 1), static_cast<int8_t>(probeCol - 1 + 6) };

  const PatchReadingDef& reading = PATCH_READINGS[rng.range(0, 4)];
  const bool errata2 = diff.patchAllowErrata() && serOn;
  const bool mustLeave = diff.patchAlwaysLeaveProbe()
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

  // 4. Three-Phase Channel Handshake (Simon: 6 glyphs EASY/NORMAL, 16 on HARD)
  cfg.simonGlyphId = static_cast<uint8_t>(rng.range(0, diff.simonGlyphPool));
  cfg.simonSeqLen = diff.simonRounds;
  for (uint8_t i = 0; i < diff.simonRounds; ++i) {
    cfg.simonSequence[i] = static_cast<uint8_t>(rng.range(0, 3));
  }

  // 5. Word Combination Dial (Safe)
  cfg.safeStepCount = diff.dialStops;
  if (diff.dialUseHomophones()) {
    SafeWordDef pool[16];
    for (int i = 0; i < 16; ++i) pool[i] = SAFE_WORDS_HOMOPHONE[i];
    shuffleArray(pool, 16, rng);
    for (uint8_t i = 0; i < diff.dialStops; ++i) {
      SafeWordDef e = pool[i];
      if (diff.dialNetReversesDir() && netOn) e.dir = static_cast<int8_t>(-e.dir);
      if (!diff.dialAllowDeltas()) e.isDelta = false;
      cfg.safeSteps[i] = e;
    }
  } else {
    SafeWordDef pool[8];
    for (int i = 0; i < 8; ++i) pool[i] = SAFE_WORDS_EASY[i];
    shuffleArray(pool, 8, rng);
    for (uint8_t i = 0; i < diff.dialStops; ++i) {
      SafeWordDef e = pool[i];
      if (diff.dialNetReversesDir() && netOn) e.dir = static_cast<int8_t>(-e.dir);
      if (!diff.dialAllowDeltas()) e.isDelta = false;
      cfg.safeSteps[i] = e;
    }
  }

  // 6. Radio Signal Transceiver (Morse 3x3 Grid)
  for (int i = 0; i < 9; ++i) cfg.morse.grid[i] = MORSE_GRID_WORDS[i];
  shuffleArray(cfg.morse.grid, 9, rng);
  cfg.morse.beaconColor = MORSE_COLORS[rng.range(0, 4)];

  const uint8_t shiftDist = diff.morseUseColorOffset() ? 1 : 0;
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

  // 7. Chromatic Override Keypad (Stroop)
  cfg.stroopRoundCount = diff.stroopRounds;
  for (uint8_t r = 0; r < diff.stroopRounds; ++r) {
    uint8_t wordCid = static_cast<uint8_t>(rng.range(0, 4));
    uint8_t inkCid  = static_cast<uint8_t>(rng.range(0, 4));
    if (inkCid == wordCid && rng.range(0, 4) != 0) {
      inkCid = static_cast<uint8_t>((wordCid + 1 + rng.range(0, 3)) % 4);
    }

    char keys[12];
    uint32_t keyPoolLen = 4;
    if (diff.stroopIncludeSymbols()) {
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
    for (int i = 0; i < 4; ++i) sr.boxes[i] = { keys[i], cols[i] };
  }

  // 8. Optional Shortwave Numbers Station (3-Word NATO Phrase + Hidden Frequency -> 4-Digit Code)
  const uint8_t phraseIdx = static_cast<uint8_t>(rng.range(0, 16));
  const uint8_t targetChan = static_cast<uint8_t>(rng.range(4, 21)); // 4..20 (away from start 0)
  const NatoPhraseDef& phr = NATO_PHRASES[phraseIdx];
  cfg.voicePin.enabled = diff.voicePinEnabled();
  cfg.voicePin.reversed = diff.voiceUsbReversesPin() && usbOn;
  cfg.voicePin.phraseIdx = phraseIdx;
  cfg.voicePin.targetChan = targetChan;
  for (uint8_t i = 0; i < 3; ++i) cfg.voicePin.words[i] = phr.words[i];
  for (uint8_t i = 0; i < 4; ++i) {
    const uint8_t srcIdx = cfg.voicePin.reversed ? static_cast<uint8_t>(3 - i) : i;
    cfg.voicePin.expectedPin[i] = phr.code[srcIdx];
  }
  cfg.voicePin.expectedPin[4] = '\0';

  // 9. Tilt Labyrinth (Course A..D from MK2..MK5, base hole + flag shifts)
  {
    const uint8_t boardId = static_cast<uint8_t>((cfg.seriesNum - 2) & 0x03);
    int shift = 0;
    if (diff.labUseFlags) {
      if (serOn) shift += 1;
      if (parOn) shift += 2;
      if (usbOn) shift += 3;
      if (netOn) shift += 4;
    }
    const int base = static_cast<int>(LAB_COURSE_BASE_HOLE[boardId]) + shift;
    cfg.labyrinth.boardId = boardId;
    cfg.labyrinth.baseHole = static_cast<uint8_t>(((base - 1) % 9 + 9) % 9 + 1);
  }

  // 10. Ping-Pong Sliders (3 digits wrapped 1..5)
  {
    auto wrap1to5 = [](int v) -> uint8_t { return static_cast<uint8_t>(((v - 1) % 5 + 5) % 5 + 1); };
    const bool uf = diff.slidersUseFlags;
    cfg.sliderDigits[0] = wrap1to5((cfg.lotNum % 10) + ((uf && netOn) ? 2 : 0) + ((uf && serOn) ? 1 : 0));
    cfg.sliderDigits[1] = wrap1to5((cfg.lotNum / 10) + ((uf && usbOn) ? 2 : 0) + ((uf && parOn) ? 1 : 0));
    cfg.sliderDigits[2] = wrap1to5(cfg.seriesNum + ((uf && serOn) ? 2 : 0) + ((uf && parOn) ? 1 : 0) + ((uf && usbOn) ? 1 : 0) + ((uf && netOn) ? 1 : 0));
    cfg.sliderBtnOrder[0] = 0; cfg.sliderBtnOrder[1] = 1; cfg.sliderBtnOrder[2] = 2;
    shuffleArray(cfg.sliderBtnOrder, 3, rng);
  }

  // 11. Egyptian Hieroglyph Simon (2x2 touch grid, 3 cartouche sets)
  {
    cfg.hieroSetId = static_cast<uint8_t>(rng.range(0, 3));
    for (int i = 0; i < 4; ++i) cfg.hieroTileOrder[i] = static_cast<uint8_t>(i);
    shuffleArray(cfg.hieroTileOrder, 4, rng);
    cfg.hieroMaxStage = diff.simonRounds;
    cfg.hieroStartStage = (diff.id == 2) ? 3 : ((diff.id == 1) ? 2 : 1);
    for (uint8_t i = 0; i < diff.simonRounds; ++i) {
      cfg.hieroSequence[i] = static_cast<uint8_t>(rng.range(0, 4));
    }
    cfg.hieroUseSerMap = (diff.id >= 1); // NORMAL & HARD check SER+ for Col B
    cfg.hieroReverse   = (diff.id == 2); // HARD reverses answer order
  }

  return cfg;
}

// ============================================================================
// NITROGLYCERINE MOTION GUARD (Angle-Independent Agitation Meter)
// ============================================================================
bool updateImuGuard(ImuGuardState& st, const BombInputs& inp, BombOutputs& out, const DifficultyConfig& diff, uint32_t dtMs) {
  const float dtS = static_cast<float>(dtMs) / 1000.0f;
  st.strikeTriggered = false;

  if (st.cooldownMs > 0) {
    st.cooldownMs = (st.cooldownMs > dtMs) ? (st.cooldownMs - dtMs) : 0;
  }

  const float absRate = std::fabs(inp.angularRateDegS);
  const float excess = (absRate > diff.imuSafeRateDegS) ? (absRate - diff.imuSafeRateDegS) : 0.0f;

  if (excess > 0.0f) {
    st.heat += excess * diff.imuHeatGainScale * dtS;
    if (st.heat > IMU_STRIKE_HEAT) st.heat = IMU_STRIKE_HEAT;
    st.warningActive = st.heat > 45.0f;
    if (st.heat >= IMU_STRIKE_HEAT && st.cooldownMs == 0) {
      st.strikeTriggered = true;
      st.heat = 40.0f;
      st.cooldownMs = IMU_STRIKE_COOLDOWN_MS;
    }
  } else {
    st.heat -= diff.imuHeatDecayPerS * dtS;
    if (st.heat < 0.0f) st.heat = 0.0f;
    st.warningActive = false;
  }

  st.oledReadable = (std::fabs(inp.tiltDeg) >= OLED_PEEK_MIN_TILT_DEG) &&
                    (absRate <= diff.imuSafeRateDegS * 1.25f);

  const int litCount = static_cast<int>(std::ceil((st.heat / IMU_STRIKE_HEAT) * 10.0f));
  for (int k = 0; k < 10; ++k) {
    const int px = 5 + k;
    if (k < litCount) {
      if (k < 4)      out.stripRgb[px] = {  35, 220, 85 };
      else if (k < 7) out.stripRgb[px] = { 250, 190, 20 };
      else            out.stripRgb[px] = { 255,  40, 40 };
    } else {
      out.stripRgb[px] = (k == 0 && litCount == 0) ? Rgb{ 3, 12, 4 } : Rgb{ 2, 2, 3 };
    }
  }

  return st.strikeTriggered;
}

// ============================================================================
// STAGE 1 — PATCHBAY (Live Multimeter Probing)
// ============================================================================
PatchState createPatchState(const BombConfig& cfg) {
  PatchState st = {};
  st.cfg = cfg.patch;
  return st;
}

PuzzleResult updatePatchPuzzle(PatchState& st, const BombInputs& inp, BombOutputs& out, bool active) {
  const PatchConfig& p = st.cfg;
  out.coreDisplay.patchProbed = st.probed;
  out.coreDisplay.patchReadingId = st.probed ? static_cast<int8_t>(p.readingId) : -1;
  out.coreDisplay.patchReadingCode = st.probed ? p.readingCode : "AWAITING PROBE";
  out.coreDisplay.patchProbePulled = st.probed && !st.probePresent;

  if (!active || st.solved) return {};

  if (inp.hasPatchRemoved && sameBridge(inp.patchRemoved, p.probeBridge)) {
    st.probePresent = false;
    if (st.probed && p.mustLeaveProbe) {
      setFault(out, "PROBE DISCONNECTED");
      return { false, true, false };
    } else if (st.probed && !p.mustLeaveProbe) {
      return { false, false, true };
    }
  }

  if (inp.hasPatchAdded) {
    const PatchBridge added = inp.patchAdded;
    if (!st.probed || (p.mustLeaveProbe && !st.probePresent)) {
      if (sameBridge(added, p.probeBridge)) {
        st.probed = true;
        st.probePresent = true;
        out.coreDisplay.patchProbed = true;
        out.coreDisplay.patchReadingId = static_cast<int8_t>(p.readingId);
        out.coreDisplay.patchReadingCode = p.readingCode;
        return { false, false, true };
      } else {
        setFault(out, "INVALID PROBE CHANNEL");
        return { false, true, false };
      }
    }

    if (!p.mustLeaveProbe && st.probePresent) {
      setFault(out, "PULL PROBE #1 FIRST");
      return { false, true, false };
    }

    if (sameBridge(added, p.shuntBridge)) {
      st.solved = true;
      return { true, false, false };
    } else {
      setFault(out, "BUS SHORT DETECTED");
      return { false, true, false };
    }
  }

  return {};
}

// ============================================================================
// STAGE 2 — SIMON (3-Phase Channel Handshake)
// ============================================================================
uint8_t translateSimonColor(uint8_t flashColor, uint8_t glyphId, uint8_t strikes, bool allowInversion) {
  const SimonGlyphDef& g = SIMON_GLYPHS[glyphId % 16];
  const bool inv = allowInversion && ((strikes % 2) == 1);
  return inv ? g.inverted[flashColor % 3] : g.normal[flashColor % 3];
}

SimonState createSimonState(const BombConfig& cfg) {
  SimonState st = {};
  st.glyphId = cfg.simonGlyphId;
  st.stage = (cfg.difficulty.id == 2) ? 3 : ((cfg.difficulty.id == 1) ? 2 : 1); // EASY 1-2-3, NORMAL 2-3-4, HARD 3-4-5-6
  st.maxStage = cfg.simonSeqLen;
  st.allowInversion = cfg.difficulty.simonInvertPhase;
  for (uint8_t i = 0; i < cfg.simonSeqLen; ++i) st.sequence[i] = cfg.simonSequence[i];
  return st;
}

PuzzleResult updateSimonPuzzle(SimonState& st, const BombInputs& inp, BombOutputs& out, uint8_t strikes, const DifficultyConfig& diff, uint32_t dtMs, bool active) {
  constexpr SoundEffect btnSfx[3] = { SoundEffect::SIMON_R, SoundEffect::SIMON_Y, SoundEffect::SIMON_B };
  out.simonLed[0] = out.simonLed[1] = out.simonLed[2] = 0.0f;
  out.coreDisplay.simonGlyphId = st.glyphId;
  out.coreDisplay.simonPhaseInverted = st.allowInversion && ((strikes % 2) == 1);
  out.coreDisplay.simonRound = st.stage;
  out.coreDisplay.simonMaxRound = st.maxStage;

  if (!active) {
    if (st.solved) out.simonLed[0] = out.simonLed[1] = out.simonLed[2] = 0.2f;
    return {};
  }

  if (st.feedbackMs > 0) {
    st.feedbackMs = (st.feedbackMs > dtMs) ? (st.feedbackMs - dtMs) : 0;
    if (st.feedbackBtn >= 0) out.simonLed[st.feedbackBtn] = 1.0f;
  }

  for (uint8_t b = 0; b < 3; ++b) {
    if (inp.simonBtnPressed[b]) {
      st.idleMs = 0;
      st.feedbackBtn = static_cast<int8_t>(b);
      st.feedbackMs = 260;
      out.simonLed[b] = 1.0f;
      out.soundCue = btnSfx[b];

      const uint8_t expected = translateSimonColor(st.sequence[st.inputIdx], st.glyphId, strikes, st.allowInversion);
      if (b == expected) {
        st.inputIdx++;
        if (st.inputIdx >= st.stage) {
          if (st.stage >= st.maxStage) {
            st.solved = true;
            return { true, false, false };
          }
          st.stage++;
          st.inputIdx = 0;
          st.flashIdx = 0;
          st.flashLit = false;
          st.flashTimerMs = 900;
          return { false, false, true };
        }
      } else {
        st.inputIdx = 0;
        st.flashIdx = 0;
        st.flashLit = false;
        st.flashTimerMs = 1000;
        setFault(out, "PHASE MISMATCH");
        return { false, true, false };
      }
    }
  }

  if (st.feedbackMs == 0) {
    st.idleMs += dtMs;
    if (st.inputIdx == 0 || st.idleMs > 3000) {
      st.flashTimerMs -= static_cast<int32_t>(dtMs);
      if (st.flashTimerMs <= 0) {
        if (!st.flashLit) {
          if (st.flashIdx < st.stage) {
            st.flashLit = true;
            st.flashTimerMs = static_cast<int32_t>(diff.simonFlashOnMs);
          } else {
            st.flashIdx = 0;
            st.flashTimerMs = static_cast<int32_t>(SIMON_REPEAT_PAUSE_MS);
          }
        } else {
          st.flashLit = false;
          st.flashIdx++;
          st.flashTimerMs = (st.flashIdx < st.stage)
            ? static_cast<int32_t>(diff.simonFlashGapMs)
            : static_cast<int32_t>(SIMON_REPEAT_PAUSE_MS);
        }
      }
      if (st.flashLit && st.flashIdx < st.stage) {
        out.simonLed[st.sequence[st.flashIdx]] = 1.0f;
      }
    }
  }

  return {};
}

// ============================================================================
// STAGE 3 — SAFE CRACKER (Homophone Word Lock + Overshoot Recovery)
// ============================================================================
uint8_t currentSafeTargetPos(const SafeState& st) {
  if (st.step >= st.stepCount) return 0;
  const SafeWordDef& cur = st.steps[st.step];
  if (!cur.isDelta) return cur.val % SAFE_STEPS;
  int target = (static_cast<int>(st.stepStartPos) + static_cast<int>(cur.dir) * static_cast<int>(cur.val)) % SAFE_STEPS;
  if (target < 0) target += SAFE_STEPS;
  return static_cast<uint8_t>(target);
}

SafeState createSafeState(const BombConfig& cfg) {
  SafeState st = {};
  st.stepCount = cfg.safeStepCount;
  st.holdTargetMs = cfg.difficulty.dialHoldMs;
  for (uint8_t i = 0; i < cfg.safeStepCount; ++i) st.steps[i] = cfg.safeSteps[i];
  return st;
}

PuzzleResult updateSafePuzzle(SafeState& st, const BombInputs& inp, BombOutputs& out, uint32_t dtMs, bool active) {
  for (int i = 0; i < 24; ++i) out.ringLed[i] = 0.0f;
  out.coreDisplay.safeWord = (st.step < st.stepCount) ? st.steps[st.step].word : "";
  out.coreDisplay.safeStep = st.step;
  out.coreDisplay.safeTotalSteps = st.stepCount;
  out.coreDisplay.safeHoldProgress = 0.0f;

  if (!active) {
    if (st.solved) {
      for (int i = 0; i < 24; ++i) out.ringLed[i] = 0.45f;
    }
    return {};
  }

  const SafeWordDef& cur = st.steps[st.step];
  const uint8_t target = currentSafeTargetPos(st);
  st.pulsePhase += static_cast<float>(dtMs) * 0.006f;

  if (inp.encoderDelta != 0) {
    int nextPos = (static_cast<int>(st.pos) + inp.encoderDelta) % SAFE_STEPS;
    if (nextPos < 0) nextPos += SAFE_STEPS;
    st.pos = static_cast<uint8_t>(nextPos);
    st.holdMs = 0;
    st.wrongHoldMs = 0;
    st.hasTurned = true;
    out.hapticCue = HapticEffect::DETENT_TICK;
    out.soundCue = SoundEffect::DETENT;
    st.movedInDir = (inp.encoderDelta > 0 && cur.dir > 0) || (inp.encoderDelta < 0 && cur.dir < 0);
  }

  const bool onTarget = st.movedInDir && (st.pos == target);
  if (onTarget) {
    st.wrongHoldMs = 0;
    st.holdMs += dtMs;
    out.coreDisplay.safeHoldProgress = (st.holdMs >= st.holdTargetMs)
      ? 1.0f : (static_cast<float>(st.holdMs) / static_cast<float>(st.holdTargetMs));
    if (st.holdMs >= st.holdTargetMs) {
      st.step++;
      st.stepStartPos = st.pos;
      st.movedInDir = false;
      st.hasTurned = false;
      st.holdMs = 0;
      st.wrongHoldMs = 0;
      if (st.step >= st.stepCount) {
        st.solved = true;
        return { true, false, false };
      }
      return { false, false, true };
    }
  } else if (st.hasTurned) {
    st.wrongHoldMs += dtMs;
    const uint32_t wrongLimitMs = st.holdTargetMs + 750u;
    if (st.wrongHoldMs >= wrongLimitMs) {
      st.wrongHoldMs = 0;
      st.hasTurned = false; // Require fresh turn before next fault (no spam)
      setFault(out, "WRONG STOP");
      return { false, true, false };
    }
  }

  const float startGlow = cur.isDelta
    ? (0.22f + 0.20f * (0.5f + 0.5f * std::sin(st.pulsePhase)))
    : 0.18f;
  out.ringLed[st.stepStartPos] = startGlow;
  out.ringLed[st.pos] = 1.0f;
  if (onTarget) {
    const float p = static_cast<float>(st.holdMs) / static_cast<float>(st.holdTargetMs);
    const uint8_t p1 = (st.pos + 1) % 24;
    const uint8_t p2 = (st.pos + 23) % 24;
    if (0.5f * p > out.ringLed[p1]) out.ringLed[p1] = 0.5f * p;
    if (0.5f * p > out.ringLed[p2]) out.ringLed[p2] = 0.5f * p;
  }

  return {};
}

// ============================================================================
// STAGE 4 — MORSE (3-Letter RGB Beacon + Non-Wrapping 3x3 Grid)
// ============================================================================
MorseState createMorseState(const BombConfig& cfg) {
  MorseState st = {};
  st.cfg = cfg.morse;
  st.diff = cfg.difficulty;

  // EASY blinks a single unique letter; NORMAL/HARD blink the full 3-letter word
  char singleBuf[2] = { cfg.morse.grid[cfg.morse.beaconIdx].easyLetter, '\0' };
  const char* word = (cfg.difficulty.id == 0) ? singleBuf : cfg.morse.beaconWord;
  const size_t wlen = std::strlen(word);
  uint8_t n = 0;
  for (size_t i = 0; i < wlen; ++i) {
    const char* code = morseCodeForChar(word[i]);
    const size_t clen = std::strlen(code);
    for (size_t j = 0; j < clen; ++j) {
      st.timeline[n++] = { true, static_cast<uint8_t>(code[j] == '-' ? 6 : 2) };
      if (j + 1 < clen) st.timeline[n++] = { false, 2 };
    }
    if (i + 1 < wlen) st.timeline[n++] = { false, 7 }; // 3.5 units
  }
  st.timeline[n++] = { false, 28 }; // 14-unit long dark repeat pause
  st.timelineLen = n;
  return st;
}

PuzzleResult updateMorsePuzzle(MorseState& st, const BombInputs& inp, BombOutputs& out, uint32_t dtMs, bool active) {
  for (int i = 0; i < 9; ++i) out.coreDisplay.morseGrid[i] = st.cfg.grid[i];
  out.coreDisplay.morseShowRawDots = true;      // Always show reply dots/dashes under each word on screen
  out.coreDisplay.morseShowReplyCode = false;

  if (!active) {
    out.morseLedRgb = st.solved ? Rgb{ 25, 180, 70 } : Rgb{ 0, 0, 0 };
    out.morseBtnLedRgb = st.solved ? Rgb{ 12, 70, 28 } : Rgb{ 0, 0, 0 };
    return {};
  }

  // 1. RGB Beacon playback
  const MorseSegment& seg = st.timeline[st.segIdx];
  st.segTimerMs += dtMs;
  const uint32_t segDurMs = (static_cast<uint32_t>(seg.halfUnits) * st.diff.morseUnitMs) / 2u;
  if (st.segTimerMs >= segDurMs) {
    st.segTimerMs = 0;
    st.segIdx = static_cast<uint8_t>((st.segIdx + 1) % st.timelineLen);
  }
  out.morseLedRgb = st.timeline[st.segIdx].on ? st.cfg.beaconColor.rgb : Rgb{ 8, 8, 12 };

  // 2. Clean Mechanical Keycap TX Decoder (zero dropped fast taps!)
  if (inp.morseQuickTap && !inp.morseBtnDown && !st.wasDown) {
    if (st.rawLen < sizeof(st.rawBuffer) - 1) {
      st.rawBuffer[st.rawLen++] = '.';
      st.rawBuffer[st.rawLen] = '\0';
    }
    st.releaseMs = 0;
    out.soundCue = SoundEffect::MORSE_DOT;
    out.morseBtnLedRgb = { 240, 245, 255 };
  } else if (inp.morseBtnDown) {
    if (!st.wasDown) {
      st.pressMs = 0;
      out.soundCue = SoundEffect::MORSE_DOT;
    }
    st.pressMs += dtMs;
    st.releaseMs = 0;
    out.morseBtnLedRgb = { 240, 245, 255 };
  } else {
    out.morseBtnLedRgb = { 12, 16, 24 };
    if (st.wasDown) {
      if (st.pressMs >= MORSE_DEBOUNCE_MS && st.rawLen < sizeof(st.rawBuffer) - 1) {
        st.rawBuffer[st.rawLen++] = (st.pressMs >= st.diff.morseTxDashMs) ? '-' : '.';
        st.rawBuffer[st.rawLen] = '\0';
      }
      st.pressMs = 0;
      st.releaseMs = 0;
    } else if (st.rawLen > 0) {
      st.releaseMs += dtMs;
      const bool exactMatchReady = (std::strcmp(st.rawBuffer, st.cfg.targetRawDots) == 0) && (st.releaseMs >= 550);
      if (exactMatchReady || st.releaseMs >= st.diff.morseSubmitPauseMs) {
        const bool ok = (std::strcmp(st.rawBuffer, st.cfg.targetRawDots) == 0);
        st.rawLen = 0;
        st.rawBuffer[0] = '\0';
        st.releaseMs = 0;
        if (ok) {
          st.solved = true;
          return { true, false, false };
        } else {
          setFault(out, "RF REPLY REJECTED");
          return { false, true, false };
        }
      }
    }
  }

  st.wasDown = inp.morseBtnDown;
  return {};
}

// ============================================================================
// STAGE 5 — STROOP OVERRIDE TEST (12-Key Capacitive Keypad)
// ============================================================================
StroopExpected computeStroopExpected(const StroopRoundConfig& round, bool parOn, bool parMirrorsSlots) {
  const uint8_t W = round.wordColorId;
  const uint8_t I = round.inkColorId;

  auto byColor = [&](uint8_t cid) -> StroopExpected {
    for (uint8_t i = 0; i < 4; ++i) {
      if (round.boxes[i].colorId == cid) return { i, round.boxes[i].key };
    }
    return { 0, round.boxes[0].key };
  };
  auto bySlot = [&](uint8_t slot0) -> StroopExpected {
    const uint8_t s = (parMirrorsSlots && parOn) ? static_cast<uint8_t>(3 - slot0) : slot0;
    return { s, round.boxes[s].key };
  };

  if (W == I) return bySlot(3);
  if (W == 0) return (I == 3) ? bySlot(0) : byColor(I);
  if (I == 1) return bySlot(2);
  if (I == 2) return byColor(W);
  return bySlot(1);
}

KeypadState createKeypadState(const BombConfig& cfg) {
  KeypadState st = {};
  st.roundCount = cfg.stroopRoundCount;
  st.parOn = (cfg.featureMask & FEATURE_PAR) != 0;
  st.parMirrorsSlots = cfg.difficulty.stroopParMirrorsSlots();
  st.resetOnStrike = cfg.difficulty.stroopResetOnStrike();
  for (uint8_t i = 0; i < cfg.stroopRoundCount; ++i) st.rounds[i] = cfg.stroopRounds[i];
  return st;
}

PuzzleResult updateKeypadPuzzle(KeypadState& st, const BombInputs& inp, BombOutputs& out, bool active) {
  const uint8_t idx = (st.roundIdx < st.roundCount) ? st.roundIdx : static_cast<uint8_t>(st.roundCount - 1);
  const StroopRoundConfig& cur = st.rounds[idx];
  out.coreDisplay.stroopWord = cur.wordText;
  out.coreDisplay.stroopInkId = cur.inkColorId;
  for (int i = 0; i < 4; ++i) out.coreDisplay.stroopBoxes[i] = cur.boxes[i];
  out.coreDisplay.stroopRound = st.roundIdx;
  out.coreDisplay.stroopTotalRounds = st.roundCount;

  if (!active || st.solved || inp.keypadKeyPressed == 0) return {};

  out.soundCue = SoundEffect::KEY_BEEP;
  out.hapticCue = HapticEffect::BUTTON_TAP;

  const StroopExpected exp = computeStroopExpected(cur, st.parOn, st.parMirrorsSlots);
  if (inp.keypadKeyPressed == exp.key) {
    st.roundIdx++;
    if (st.roundIdx >= st.roundCount) {
      st.solved = true;
      return { true, false, false };
    }
    return { false, false, true };
  } else {
    setFault(out, "STROOP FAULT");
    if (st.resetOnStrike) st.roundIdx = 0;
    return { false, true, false };
  }
}

// ============================================================================
// OPTIONAL STAGE — SHORTWAVE NUMBERS STATION (Rotary Tuner + 3-Word NATO PIN)
// ============================================================================
VoicePinState createVoicePinState(const BombConfig& cfg) {
  VoicePinState st = {};
  st.cfg = cfg.voicePin;
  return st;
}

PuzzleResult updateVoicePinPuzzle(VoicePinState& st, const BombInputs& inp, BombOutputs& out, uint32_t dtMs, bool active) {
  if (!active || st.solved) {
    return {};
  }

  // 1. Rotary Encoder Shortwave Tuning (0..23 -> 4.10 .. 8.70 MHz)
  if (inp.encoderDelta != 0) {
    int nextCh = (static_cast<int>(st.tunedChan) + inp.encoderDelta) % SAFE_STEPS;
    if (nextCh < 0) nextCh += SAFE_STEPS;
    st.tunedChan = static_cast<uint8_t>(nextCh);
    out.radioDialMoved = true;
    out.hapticCue = HapticEffect::DETENT_TICK;
  }

  const int rawDiff = std::abs(static_cast<int>(st.tunedChan) - static_cast<int>(st.cfg.targetChan));
  const uint8_t dist = static_cast<uint8_t>((rawDiff <= 12) ? rawDiff : (24 - rawDiff));
  float signal = 0.03f;
  if (dist == 0)      signal = 1.00f;
  else if (dist == 1) signal = 0.62f;
  else if (dist == 2) signal = 0.34f;
  else if (dist == 3) signal = 0.15f;
  const bool locked = (dist == 0);

  out.radioActive = true;
  out.radioSignal = signal;
  out.radioDist = dist;

  out.coreDisplay.voiceTunedChan = st.tunedChan;
  out.coreDisplay.voiceSignal = signal;
  out.coreDisplay.voiceLocked = locked;
  out.coreDisplay.voiceSpeaking = st.speakVisMs > 0;
  std::memcpy(out.coreDisplay.voiceEntered, st.entered, sizeof(st.entered));
  out.coreDisplay.voiceEnteredLen = st.enteredLen;

  // Drive 24-LED Circular Ring as a glowing shortwave frequency dial + lock eye
  st.pulsePhase += static_cast<float>(dtMs) * 0.008f;
  for (int i = 0; i < 24; ++i) out.ringLed[i] = 0.0f;
  out.ringLed[st.tunedChan] = 1.0f;
  if (dist <= 2) {
    const float flare = locked
      ? (0.45f + 0.35f * (0.5f + 0.5f * std::sin(st.pulsePhase)))
      : (0.28f * signal);
    out.ringLed[(st.tunedChan + 1) % 24] = flare;
    out.ringLed[(st.tunedChan + 23) % 24] = flare;
    if (locked) {
      out.ringLed[(st.tunedChan + 2) % 24] = flare * 0.45f;
      out.ringLed[(st.tunedChan + 22) % 24] = flare * 0.45f;
    }
  }

  // Trigger crisp radio squelch + restart broadcast right when locking onto target frequency!
  if (locked && !st.wasLocked) {
    out.voiceSpeakChar = '!';
    out.hapticCue = HapticEffect::BUTTON_TAP;
    st.step = 0;
    st.timerMs = 260;
  }
  st.wasLocked = locked;

  if (st.speakVisMs > 0) {
    st.speakVisMs = (st.speakVisMs > dtMs) ? (st.speakVisMs - dtMs) : 0;
    out.coreDisplay.voiceSpeaking = st.speakVisMs > 0;
  }

  // 2. Repeating 3-Word Numbers Station Broadcast (audible within +-2 clicks, crystal clear on lock)
  if (dist <= 2) {
    st.timerMs -= static_cast<int32_t>(dtMs);
    if (st.timerMs <= 0) {
      if (st.step == 0) {
        out.voiceSpeakChar = '~'; // 3-note Numbers Station interval chime
        st.speakVisMs = 460;
        st.step = 1;
        st.timerMs = 680;
      } else {
        const uint8_t wIdx = static_cast<uint8_t>(st.step - 1);
        out.voiceSpeakChar = st.cfg.words[wIdx];
        st.speakVisMs = 600;
        st.step++;
        if (st.step <= 3) {
          st.timerMs = 960;       // deliberate numbers-station gap between the 3 NATO words
        } else {
          st.step = 0;
          st.timerMs = 2200;      // pause before repeating chime + 3-word phrase
        }
      }
      out.coreDisplay.voiceSpeaking = true;
    }
  } else {
    st.step = 0;
    st.timerMs = 300;
  }

  // 3. 12-Key Override Keypad PIN Entry (* = clear, # = replay phrase)
  const char k = inp.keypadKeyPressed;
  if (k == 0) return {};

  out.soundCue = SoundEffect::KEY_BEEP;
  out.hapticCue = HapticEffect::BUTTON_TAP;

  if (k == '*') {
    st.enteredLen = 0;
    std::memset(st.entered, 0, sizeof(st.entered));
    return {};
  }
  if (k == '#') {
    if (dist <= 2) {
      out.voiceSpeakChar = '!';
      st.step = 0;
      st.timerMs = 220;
    }
    return {};
  }
  if (k >= '0' && k <= '9' && st.enteredLen < 4) {
    st.entered[st.enteredLen++] = k;
    st.entered[st.enteredLen] = '\0';
    std::memcpy(out.coreDisplay.voiceEntered, st.entered, sizeof(st.entered));
    out.coreDisplay.voiceEnteredLen = st.enteredLen;

    if (st.enteredLen == 4) {
      const bool ok = (std::strcmp(st.entered, st.cfg.expectedPin) == 0);
      if (ok) {
        st.solved = true;
        return { true, false, false };
      } else {
        st.enteredLen = 0;
        std::memset(st.entered, 0, sizeof(st.entered));
        setFault(out, "DISPATCH CODE FAULT");
        return { false, true, false };
      }
    }
  }

  return {};
}

// ============================================================================
// TILT LABYRINTH (IMU 2-Axis Ball Maze — 9 Numbered Holes)
// ============================================================================
uint8_t currentLabTargetHole(const BombConfig& cfg, uint8_t strikes) {
  const int base = static_cast<int>(cfg.labyrinth.baseHole);
  if (cfg.difficulty.labStrikeParityTwist && ((strikes % 2) == 1)) {
    return static_cast<uint8_t>((base % 9) + 1);
  }
  return cfg.labyrinth.baseHole;
}

LabyrinthState createLabyrinthState(const BombConfig& cfg) {
  (void)cfg;
  return LabyrinthState{};
}

PuzzleResult updateLabyrinthPuzzle(LabyrinthState& st, const BombInputs& inp, BombOutputs& out, const BombConfig& cfg, uint8_t strikes, uint32_t dtMs, bool active) {
  const float dtS = static_cast<float>(dtMs) / 1000.0f;
  const uint8_t boardId = cfg.labyrinth.boardId & 0x03;
  const LabBoardDef& board = LAB_BOARDS[boardId];
  const uint8_t targetHole = currentLabTargetHole(cfg, strikes);

  auto emit = [&]() {
    out.coreDisplay.labBallX = st.x;
    out.coreDisplay.labBallY = st.y;
    out.coreDisplay.labDropHoleIdx = st.dropHoleIdx;
    out.coreDisplay.labDropMs = st.dropMs;
    out.coreDisplay.labResetFlashMs = st.resetFlashMs;
    out.coreDisplay.labSolved = st.solved;
    out.coreDisplay.labTargetHole = targetHole;
    out.coreDisplay.labBoardId = boardId;
  };

  if (st.resetFlashMs > 0) st.resetFlashMs = (st.resetFlashMs > dtMs) ? (st.resetFlashMs - dtMs) : 0;
  if (!active || st.solved) {
    emit();
    return {};
  }

  if (st.dropHoleIdx >= 0) {
    st.dropMs += dtMs;
    if (st.dropMs >= LAB_DROP_ANIM_MS) {
      const LabHoleDef& hole = LAB_HOLES[st.dropHoleIdx];
      if (hole.n == targetHole) {
        st.solved = true;
        emit();
        return { true, false, false };
      }
      st.x = LAB_START_X;
      st.y = LAB_START_Y;
      st.vx = 0.0f;
      st.vy = 0.0f;
      st.dropHoleIdx = -1;
      st.dropMs = 0;
      st.resetFlashMs = 900;
      setFault(out, "WRONG CONDUIT");
      emit();
      return { false, true, false };
    }
    emit();
    return {};
  }

  float pitch = inp.tiltPitchDeg;
  float roll  = inp.tiltRollDeg;
  if (pitch < -LAB_MAX_TILT_DEG) pitch = -LAB_MAX_TILT_DEG;
  if (pitch >  LAB_MAX_TILT_DEG) pitch =  LAB_MAX_TILT_DEG;
  if (roll  < -LAB_MAX_TILT_DEG) roll  = -LAB_MAX_TILT_DEG;
  if (roll  >  LAB_MAX_TILT_DEG) roll  =  LAB_MAX_TILT_DEG;

  constexpr float DEG2RAD = 3.14159265f / 180.0f;
  st.vx += std::sin(roll  * DEG2RAD) * LAB_ACCEL_PX_S2 * dtS;
  st.vy += std::sin(pitch * DEG2RAD) * LAB_ACCEL_PX_S2 * dtS;

  float damp = 1.0f - LAB_FRICTION_PER_S * dtS;
  if (damp < 0.0f) damp = 0.0f;
  st.vx *= damp;
  st.vy *= damp;
  float speed = std::sqrt(st.vx * st.vx + st.vy * st.vy);
  if (speed > LAB_MAX_SPEED_PX_S) {
    const float s = LAB_MAX_SPEED_PX_S / speed;
    st.vx *= s;
    st.vy *= s;
    speed = LAB_MAX_SPEED_PX_S;
  }

  st.x += st.vx * dtS;
  st.y += st.vy * dtS;

  bool bumped = false;
  if (st.x < LAB_FIELD_X + LAB_BALL_R)               { st.x = LAB_FIELD_X + LAB_BALL_R;               st.vx = -st.vx * LAB_BOUNCE_REST; bumped = true; }
  if (st.x > LAB_FIELD_X + LAB_FIELD_W - LAB_BALL_R) { st.x = LAB_FIELD_X + LAB_FIELD_W - LAB_BALL_R; st.vx = -st.vx * LAB_BOUNCE_REST; bumped = true; }
  if (st.y < LAB_FIELD_Y + LAB_BALL_R)               { st.y = LAB_FIELD_Y + LAB_BALL_R;               st.vy = -st.vy * LAB_BOUNCE_REST; bumped = true; }
  if (st.y > LAB_FIELD_Y + LAB_FIELD_H - LAB_BALL_R) { st.y = LAB_FIELD_Y + LAB_FIELD_H - LAB_BALL_R; st.vy = -st.vy * LAB_BOUNCE_REST; bumped = true; }

  for (uint8_t wi = 0; wi < board.wallCount; ++wi) {
    const LabWallDef& w = board.walls[wi];
    const float cx = (st.x < w.x) ? w.x : ((st.x > w.x + w.w) ? (w.x + w.w) : st.x);
    const float cy = (st.y < w.y) ? w.y : ((st.y > w.y + w.h) ? (w.y + w.h) : st.y);
    const float dx = st.x - cx;
    const float dy = st.y - cy;
    const float d2 = dx * dx + dy * dy;
    if (d2 >= LAB_BALL_R * LAB_BALL_R) continue;
    if (d2 < 1e-6f) {
      const float mL = st.x - w.x, mR = (w.x + w.w) - st.x;
      const float mT = st.y - w.y, mB = (w.y + w.h) - st.y;
      const float m = std::fmin(std::fmin(mL, mR), std::fmin(mT, mB));
      if (m == mL)      st.x = w.x - LAB_BALL_R;
      else if (m == mR) st.x = w.x + w.w + LAB_BALL_R;
      else if (m == mT) st.y = w.y - LAB_BALL_R;
      else              st.y = w.y + w.h + LAB_BALL_R;
      continue;
    }
    const float d = std::sqrt(d2);
    const float push = LAB_BALL_R - d;
    st.x += (dx / d) * push;
    st.y += (dy / d) * push;
    if (std::fabs(dx) >= std::fabs(dy)) st.vx = -st.vx * LAB_BOUNCE_REST;
    else                                st.vy = -st.vy * LAB_BOUNCE_REST;
    bumped = true;
  }

  if (bumped && speed > 70.0f) {
    out.soundCue = SoundEffect::DETENT;
    out.hapticCue = HapticEffect::DETENT_TICK;
  }

  for (int i = 0; i < 9; ++i) {
    const float dx = st.x - LAB_HOLES[i].x;
    const float dy = st.y - LAB_HOLES[i].y;
    if ((dx * dx + dy * dy) <= (LAB_HOLE_R - 3.0f) * (LAB_HOLE_R - 3.0f) && speed <= LAB_CAPTURE_SPEED_PX_S) {
      st.dropHoleIdx = static_cast<int8_t>(i);
      st.dropMs = 0;
      st.vx = 0.0f;
      st.vy = 0.0f;
      out.soundCue = SoundEffect::RELAY_SOFT;
      out.hapticCue = HapticEffect::BUTTON_TAP;
      emit();
      return { false, false, true };
    }
  }

  emit();
  return {};
}

// ============================================================================
// PING-PONG SLIDERS (3 Vertical Touchscreen Tracks, Zones 1..5)
// ============================================================================
SliderState createSliderState(const BombConfig& cfg) {
  SliderState st = {};
  for (int i = 0; i < 3; ++i) {
    const uint8_t btnIdx = cfg.sliderBtnOrder[i] % 3;
    st.btnOrder[i] = btnIdx;
    st.targets[i] = cfg.sliderDigits[btnIdx]; // Target digit follows button COLOR (0=RED, 1=YEL, 2=BLU)!
  }
  return st;
}

PuzzleResult updateSliderPuzzle(SliderState& st, const BombInputs& inp, BombOutputs& out, const DifficultyConfig& diff, uint32_t dtMs, bool active) {
  auto emit = [&]() {
    for (int i = 0; i < 3; ++i) {
      out.coreDisplay.sliderPosNorm[i] = st.posNorm[i];
      out.coreDisplay.sliderLocked[i] = st.locked[i];
      out.coreDisplay.sliderFlashMs[i] = st.flashMs[i];
      out.coreDisplay.sliderFlashType[i] = st.flashType[i];
      out.coreDisplay.sliderTargets[i] = st.targets[i];
      out.coreDisplay.sliderBtnColor[i] = st.btnOrder[i];
    }
  };

  if (st.solved || !active) {
    emit();
    return {};
  }

  for (int t = 0; t < 3; ++t) {
    if (st.flashMs[t] > 0) st.flashMs[t] = (st.flashMs[t] > dtMs) ? (st.flashMs[t] - dtMs) : 0;
    // Keep unlocked shuffled Simon R/Y/B button LEDs lit to signal active tracks!
    out.simonLed[st.btnOrder[t] % 3] = st.locked[t] ? 0.12f : 0.85f;
  }

  constexpr float MARKER_HALF = 5.0f;
  constexpr float TRAVEL_PX = static_cast<float>(SLIDER_BOT_Y - SLIDER_TOP_Y) - MARKER_HALF * 2.0f;
  const float dtS = static_cast<float>(dtMs) / 1000.0f;
  for (int t = 0; t < 3; ++t) {
    if (st.locked[t]) continue;
    const float dy = (diff.sliderSpeed * SLIDER_SPEED_MULTS[t] * dtS) / TRAVEL_PX;
    if (st.dirUp[t]) {
      st.posNorm[t] -= dy;
      if (st.posNorm[t] <= 0.0f) { st.posNorm[t] = 0.0f; st.dirUp[t] = false; }
    } else {
      st.posNorm[t] += dy;
      if (st.posNorm[t] >= 1.0f) { st.posNorm[t] = 1.0f; st.dirUp[t] = true; }
    }
  }

  // Shuffled physical Simon buttons (btnIdx = st.btnOrder[t]) lock each track in!
  for (int t = 0; t < 3; ++t) {
    const uint8_t btnIdx = st.btnOrder[t] % 3;
    if (st.locked[t] || !inp.simonBtnPressed[btnIdx]) continue;
    const float y = static_cast<float>(SLIDER_TOP_Y) + MARKER_HALF + st.posNorm[t] * TRAVEL_PX;
    const float zoneH = static_cast<float>(SLIDER_BOT_Y - SLIDER_TOP_Y) / static_cast<float>(SLIDER_ZONES);
    int zone = static_cast<int>(std::ceil((y - static_cast<float>(SLIDER_TOP_Y)) / zoneH));
    if (zone < 1) zone = 1;
    if (zone > SLIDER_ZONES) zone = SLIDER_ZONES;
    if (static_cast<uint8_t>(zone) == st.targets[t]) {
      st.locked[t] = true;
      st.flashMs[t] = 600;
      st.flashType[t] = 1;
      out.simonLed[btnIdx] = 0.12f;
      out.soundCue = SoundEffect::KEY_BEEP;
      out.hapticCue = HapticEffect::BUTTON_TAP;
      if (st.locked[0] && st.locked[1] && st.locked[2]) {
        st.solved = true;
        emit();
        return { true, false, false };
      }
      emit();
      return { false, false, true };
    }
    st.flashMs[t] = 600;
    st.flashType[t] = 2;
    setFault(out, "BRAKE MISALIGNED");
    emit();
    return { false, true, false };
  }

  emit();
  return {};
}

// ============================================================================
// EGYPTIAN HIEROGLYPH SIMON (2x2 Touchscreen Grid, 3 Cartouche Sets)
// ============================================================================
HieroSimonState createHieroSimonState(const BombConfig& cfg) {
  HieroSimonState st = {};
  st.setId = cfg.hieroSetId;
  for (int i = 0; i < 4; ++i) st.tileOrder[i] = cfg.hieroTileOrder[i];
  for (int i = 0; i < 6; ++i) st.sequence[i] = cfg.hieroSequence[i];
  st.stage = cfg.hieroStartStage;
  st.maxStage = cfg.hieroMaxStage;
  st.useSerMap = cfg.hieroUseSerMap;
  st.reverseOrder = cfg.hieroReverse;
  st.serOn = (cfg.featureMask & FEATURE_SER) != 0;
  return st;
}

PuzzleResult updateHieroSimonPuzzle(HieroSimonState& st, const BombInputs& inp, BombOutputs& out, const DifficultyConfig& diff, uint32_t dtMs, bool active) {
  const HieroSetDef& hset = HIERO_SETS[st.setId % 3];
  auto emit = [&](int8_t litTile, uint8_t litMode) {
    out.coreDisplay.hieroSetId = st.setId;
    for (int i = 0; i < 4; ++i) out.coreDisplay.hieroTileGlyph[i] = hset.glyphs[st.tileOrder[i] & 0x03];
    out.coreDisplay.hieroLitTile = litTile;
    out.coreDisplay.hieroLitMode = litMode;
    out.coreDisplay.hieroStage = st.stage;
    out.coreDisplay.hieroMaxStage = st.maxStage;
  };

  if (st.solved || !active) {
    emit(-1, 0);
    return {};
  }

  if (st.feedbackMs > 0) {
    st.feedbackMs = (st.feedbackMs > dtMs) ? (st.feedbackMs - dtMs) : 0;
  }

  // Handle 2x2 touchscreen tile tap
  if (inp.coreTouchTapped) {
    int8_t tappedTile = -1;
    if (inp.coreTouchY >= 40 && inp.coreTouchY <= 234 && inp.coreTouchX >= 8 && inp.coreTouchX <= 312) {
      const int col = (inp.coreTouchX >= 160) ? 1 : 0;
      const int row = (inp.coreTouchY >= 137) ? 1 : 0;
      tappedTile = static_cast<int8_t>(row * 2 + col);
    }
    if (tappedTile >= 0) {
      st.idleMs = 0;
      const uint8_t seqPos = st.reverseOrder ? static_cast<uint8_t>(st.stage - 1 - st.inputIdx) : st.inputIdx;
      const uint8_t flashedInSet = st.sequence[seqPos] & 0x03;
      const bool useB = st.useSerMap && st.serOn;
      const uint8_t expectedInSet = useB ? hset.mapB[flashedInSet] : hset.mapA[flashedInSet];
      const uint8_t tappedInSet = st.tileOrder[tappedTile] & 0x03;

      st.feedbackTile = tappedTile;
      st.feedbackMs = 280;
      constexpr SoundEffect tileSfx[4] = { SoundEffect::SIMON_R, SoundEffect::SIMON_Y, SoundEffect::SIMON_B, SoundEffect::KEY_BEEP };
      out.soundCue = tileSfx[tappedTile];

      if (tappedInSet == expectedInSet) {
        st.feedbackMode = 1; // green
        st.inputIdx++;
        if (st.inputIdx >= st.stage) {
          if (st.stage >= st.maxStage) {
            st.solved = true;
            emit(tappedTile, 1);
            return { true, false, false };
          }
          st.stage++;
          st.inputIdx = 0;
          st.flashIdx = 0;
          st.flashLit = false;
          st.flashTimerMs = 850;
          emit(tappedTile, 1);
          return { false, false, true };
        }
      } else {
        st.feedbackMode = 2; // red
        st.inputIdx = 0;
        st.flashIdx = 0;
        st.flashLit = false;
        st.flashTimerMs = 1000;
        setFault(out, "CARTOUCHE FAULT");
        emit(tappedTile, 2);
        return { false, true, false };
      }
    }
  }

  // Flash playback when no active tap feedback
  int8_t litTile = (st.feedbackMs > 0) ? st.feedbackTile : -1;
  uint8_t litMode = (st.feedbackMs > 0) ? st.feedbackMode : 0;

  if (st.feedbackMs == 0) {
    st.idleMs += dtMs;
    if (st.inputIdx == 0 || st.idleMs > 3000) {
      st.flashTimerMs -= static_cast<int32_t>(dtMs);
      if (st.flashTimerMs <= 0) {
        if (!st.flashLit) {
          if (st.flashIdx < st.stage) {
            st.flashLit = true;
            st.flashTimerMs = static_cast<int32_t>(diff.simonFlashOnMs);
          } else {
            st.flashIdx = 0;
            st.flashTimerMs = static_cast<int32_t>(SIMON_REPEAT_PAUSE_MS);
          }
        } else {
          st.flashLit = false;
          st.flashIdx++;
          st.flashTimerMs = static_cast<int32_t>(diff.simonFlashGapMs);
        }
      }
      if (st.flashLit && st.flashIdx < st.stage) {
        const uint8_t targetInSet = st.sequence[st.flashIdx] & 0x03;
        for (int t = 0; t < 4; ++t) {
          if (st.tileOrder[t] == targetInSet) { litTile = static_cast<int8_t>(t); break; }
        }
        litMode = 0;
      }
    }
  }

  emit(litTile, litMode);
  return {};
}

} // namespace bomb
