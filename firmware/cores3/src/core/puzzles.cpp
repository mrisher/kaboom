// ============================================================================
// firmware/cores3/src/core/puzzles.cpp — Implementation of all 5 Puzzles
// Pure C++17, zero dynamic allocation, 1:1 mirror of sim/core/puzzle_*.js.
// ============================================================================
#include "puzzles.h"
#include <cmath>
#include <cstring>

namespace bomb {

namespace {
inline void setFault(BombOutputs& out, const char* msg) {
  std::strncpy(out.coreDisplay.faultText, msg, sizeof(out.coreDisplay.faultText) - 1);
  out.coreDisplay.faultText[sizeof(out.coreDisplay.faultText) - 1] = '\0';
}
} // namespace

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
  const SimonGlyphDef& g = SIMON_GLYPHS[glyphId % 6];
  const bool inv = allowInversion && ((strikes % 2) == 1);
  return inv ? g.inverted[flashColor % 3] : g.normal[flashColor % 3];
}

SimonState createSimonState(const BombConfig& cfg) {
  SimonState st = {};
  st.glyphId = cfg.simonGlyphId;
  st.maxStage = cfg.simonSeqLen;
  st.allowInversion = cfg.difficulty.simonStrikeInversion;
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
  st.holdTargetMs = cfg.difficulty.safeHoldMs;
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
    out.hapticCue = HapticEffect::DETENT_TICK;
    out.soundCue = SoundEffect::DETENT;
    st.movedInDir = (inp.encoderDelta > 0 && cur.dir > 0) || (inp.encoderDelta < 0 && cur.dir < 0);
  }

  const bool onTarget = st.movedInDir && (st.pos == target);
  if (onTarget) {
    st.holdMs += dtMs;
    out.coreDisplay.safeHoldProgress = (st.holdMs >= st.holdTargetMs)
      ? 1.0f : (static_cast<float>(st.holdMs) / static_cast<float>(st.holdTargetMs));
    if (st.holdMs >= st.holdTargetMs) {
      st.step++;
      st.stepStartPos = st.pos;
      st.movedInDir = false;
      st.holdMs = 0;
      if (st.step >= st.stepCount) {
        st.solved = true;
        return { true, false, false };
      }
      return { false, false, true };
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

  const char* word = cfg.morse.beaconWord;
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
  out.coreDisplay.morseShowRawDots = st.diff.morseShowRawDotsOnScreen;
  out.coreDisplay.morseShowReplyCode = (st.diff.id <= 1);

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
  st.parMirrorsSlots = cfg.difficulty.stroopParMirrorsSlots;
  st.resetOnStrike = cfg.difficulty.stroopResetOnStrike;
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

} // namespace bomb
