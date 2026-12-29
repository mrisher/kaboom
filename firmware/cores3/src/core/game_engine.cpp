// ============================================================================
// firmware/cores3/src/core/game_engine.cpp
// ============================================================================
#include "puzzles.h"
#include <cstdio>
#include <cstring>

namespace bomb {

namespace {
void formatClock(uint32_t ms, char out[5]) {
  const uint32_t secsTotal = (ms + 999u) / 1000u;
  const uint32_t mins = secsTotal / 60u;
  const uint32_t secs = secsTotal % 60u;
  std::snprintf(out, 5, "%02u%02u", static_cast<unsigned>(mins % 100u), static_cast<unsigned>(secs));
}
} // namespace

void GameEngine::reset(uint32_t newSeed, DifficultyId newDiff) {
  difficultyId = newDiff;
  uint32_t seedToUse = newSeed ? newSeed : 1u;
  config = generateBombConfig(seedToUse, difficultyId);

  // Avoid immediately repeating the previous game's Shortwave phrase, Cartouche set, or Simon glyph
  if (hasPrevGame) {
    for (uint8_t attempt = 0; attempt < 16; ++attempt) {
      const bool dupVoice = config.voicePin.phraseIdx == prevVoiceIdx;
      const bool dupHiero = config.hieroSetId == prevHieroSetId;
      const bool dupSimon = config.simonGlyphId == prevSimonGlyphId;
      if (!dupVoice && !dupHiero && !dupSimon) break;
      seedToUse = (seedToUse ^ (0x9e3779b9u * (attempt + 1u + resetCount))) + 0x7f4a7c15u;
      if (seedToUse == 0) seedToUse = 1u;
      config = generateBombConfig(seedToUse, difficultyId);
    }
  }
  if (voiceOverrideSet) {
    config.voicePin.enabled = voiceOverrideVal;
  }
  resetCount++;

  phase = GamePhase::ARMED_CLOSED;
  remainingMs = config.difficulty.initialTimeMs;
  strikes = 0;
  transitionMs = 0;
  faultFlashMs = 0;
  lastWholeSecond = static_cast<int32_t>((remainingMs + 999u) / 1000u);
  elapsedMs = 0;
  wasLidClosed = true;

  imu      = ImuGuardState{};
  patch    = createPatchState(config);
  if (skipPatchStage) patch.solved = true;
  simon    = createSimonState(config);
  safe     = createSafeState(config);
  lab      = createLabyrinthState(config);
  morse    = createMorseState(config);
  sliders  = createSliderState(config);
  hiero    = createHieroSimonState(config);
  keypad   = createKeypadState(config);
  voicePin = createVoicePinState(config);

  // Build & Fisher-Yates shuffle the stage order per bomb seed!
  stageCount = 0;
  if (!skipPatchStage) stageOrder[stageCount++] = StageId::PATCH;
  stageOrder[stageCount++] = StageId::SIMON;
  stageOrder[stageCount++] = StageId::SAFE;
  stageOrder[stageCount++] = StageId::LABYRINTH;
  stageOrder[stageCount++] = StageId::MORSE;
  stageOrder[stageCount++] = StageId::SLIDERS;
  stageOrder[stageCount++] = StageId::KEYPAD;
  stageOrder[stageCount++] = StageId::HIERO_SIMON;
  if (config.voicePin.enabled) stageOrder[stageCount++] = StageId::VOICE_PIN;

  XorShift32 orderRng(config.seed ^ 0xA5A51234u ^ (resetCount * 0x517cc1b7u));
  for (int i = static_cast<int>(stageCount) - 1; i > 0; --i) {
    const int j = static_cast<int>(orderRng.range(0, static_cast<uint32_t>(i + 1)));
    StageId tmp = stageOrder[i];
    stageOrder[i] = stageOrder[j];
    stageOrder[j] = tmp;
  }
  // Avoid starting back-to-back games with the same first stage
  if (hasPrevGame && stageCount > 1 && static_cast<uint8_t>(stageOrder[0]) == prevFirstStage) {
    const uint8_t swapIdx = static_cast<uint8_t>(orderRng.range(1, stageCount));
    StageId tmp = stageOrder[0];
    stageOrder[0] = stageOrder[swapIdx];
    stageOrder[swapIdx] = tmp;
  }
  // Limit number of puzzles per bomb when configured (e.g., NORMAL = 5 puzzles)
  if (config.difficulty.puzzlesPerGame > 0 && stageCount > config.difficulty.puzzlesPerGame) {
    stageCount = config.difficulty.puzzlesPerGame;
  }
  stageIdx = 0;
  stage = stageOrder[0];

  hasPrevGame      = true;
  prevFirstStage   = static_cast<uint8_t>(stageOrder[0]);
  prevVoiceIdx     = config.voicePin.phraseIdx;
  prevHieroSetId   = config.hieroSetId;
  prevSimonGlyphId = config.simonGlyphId;
}

void GameEngine::jumpToStage(StageId targetStage) {
  if (phase == GamePhase::ARMED_CLOSED || phase == GamePhase::BOOT_FAULT) phase = GamePhase::RUNNING;
  stage = targetStage;
  for (uint8_t i = 0; i < stageCount; ++i) {
    if (stageOrder[i] == targetStage) { stageIdx = i; break; }
  }
  morse.rawLen = 0;
  morse.rawBuffer[0] = '\0';
  morse.wasDown = false;
  morse.pressMs = 0;
  morse.releaseMs = 0;
  keypad.roundIdx = 0;
  lab = createLabyrinthState(config);
  sliders = createSliderState(config);
  hiero = createHieroSimonState(config);
  voicePin = createVoicePinState(config);
  transitionMs = 220;
}

void GameEngine::tick(const BombInputs& inp, BombOutputs& out, uint32_t dtMs) {
  const DifficultyConfig& diff = config.difficulty;
  out.clearTickCues();
  elapsedMs += dtMs;

  std::strncpy(out.bottomOled.modelLot, config.modelLot, sizeof(out.bottomOled.modelLot) - 1);
  out.bottomOled.featureMask = config.featureMask;
  out.bottomOled.barcodeBits = config.barcodeBits;
  out.bottomOled.difficulty = diff.id;

  out.coreDisplay.elapsedMs = elapsedMs;
  out.coreDisplay.phase = phase;
  out.coreDisplay.stage = stage;
  out.coreDisplay.difficulty = diff.id;
  out.coreDisplay.strikes = strikes;

  // Lid Reed Switch Trigger (closing lid resets & advances seed with timing jitter!)
  if (inp.lidClosed && !wasLidClosed) {
    reset(config.seed ^ (elapsedMs * 0x85ebca6bu) ^ 0x9e3779b9u, difficultyId);
  }

  // --- ARMED_CLOSED ---
  if (phase == GamePhase::ARMED_CLOSED) {
    if (!inp.lidClosed) {
      if (inp.patchBridgeCount > 0) {
        phase = GamePhase::BOOT_FAULT;
        out.soundCue = SoundEffect::STRIKE;
        out.hapticCue = HapticEffect::WARNING;
      } else {
        phase = GamePhase::RUNNING;
        transitionMs = 280;
        out.soundCue = SoundEffect::ARM_OPEN;
        out.hapticCue = HapticEffect::RELAY_CLACK;
      }
    } else {
      std::strcpy(out.clockText, "----");
      out.clockColon = false;
      out.clockBlink = false;
      for (int i = 0; i < 15; ++i) out.stripRgb[i] = { 0, 0, 0 };
      out.simonLed[0] = out.simonLed[1] = out.simonLed[2] = 0.0f;
      for (int i = 0; i < 24; ++i) out.ringLed[i] = 0.0f;
      out.morseLedRgb = { 0, 0, 0 };
      out.morseBtnLedRgb = { 0, 0, 0 };
      out.bottomOled.visible = false;
      out.coreDisplay.phase = GamePhase::ARMED_CLOSED;
      wasLidClosed = inp.lidClosed;
      return;
    }
  }

  wasLidClosed = inp.lidClosed;

  // --- BOOT_FAULT (Jumpers present on TX/RX at boot) ---
  if (phase == GamePhase::BOOT_FAULT) {
    if (inp.patchBridgeCount == 0) {
      phase = GamePhase::RUNNING;
      transitionMs = 280;
      out.coreDisplay.phase = GamePhase::RUNNING;
      out.soundCue = SoundEffect::ARM_OPEN;
      out.hapticCue = HapticEffect::RELAY_CLACK;
    } else {
      const bool flash = ((elapsedMs / 350u) % 2u) == 0;
      std::strcpy(out.clockText, "----");
      out.clockColon = false;
      out.clockBlink = true;
      for (int i = 0; i < 5; ++i) out.stripRgb[i] = flash ? Rgb{ 255, 110, 15 } : Rgb{ 60, 10, 5 };
      for (int i = 5; i < 15; ++i) out.stripRgb[i] = { 0, 0, 0 };
      out.simonLed[0] = out.simonLed[1] = out.simonLed[2] = 0.0f;
      for (int i = 0; i < 24; ++i) out.ringLed[i] = 0.0f;
      out.morseLedRgb = { 0, 0, 0 };
      out.morseBtnLedRgb = { 0, 0, 0 };
      out.bottomOled.visible = false;
      out.coreDisplay.phase = GamePhase::BOOT_FAULT;
      return;
    }
  }

  // --- DEFUSED / EXPLODED ---
  if (phase == GamePhase::DEFUSED || phase == GamePhase::EXPLODED) {
    out.clockColon = true;
    out.clockBlink = (phase == GamePhase::EXPLODED);
    out.bottomOled.visible = true;
    out.coreDisplay.phase = phase;
    if (phase == GamePhase::DEFUSED) {
      for (int i = 0; i < 15; ++i) out.stripRgb[i] = { 20, 200, 80 };
      for (int i = 0; i < 24; ++i) out.ringLed[i] = 0.5f;
      out.morseLedRgb = { 20, 200, 80 };
    } else {
      const bool flash = ((elapsedMs / 220u) % 2u) == 0;
      for (int i = 0; i < 15; ++i) out.stripRgb[i] = flash ? Rgb{ 255, 25, 25 } : Rgb{ 30, 0, 0 };
      for (int i = 0; i < 24; ++i) out.ringLed[i] = flash ? 1.0f : 0.0f;
      out.morseLedRgb = flash ? Rgb{ 255, 25, 25 } : Rgb{ 0, 0, 0 };
    }
    return;
  }

  // --- RUNNING ---
  if (transitionMs > 0) transitionMs = (transitionMs > dtMs) ? (transitionMs - dtMs) : 0;
  if (faultFlashMs > 0) faultFlashMs = (faultFlashMs > dtMs) ? (faultFlashMs - dtMs) : 0;
  out.coreDisplay.transitionMs = transitionMs;
  out.coreDisplay.faultFlashMs = faultFlashMs;

  const uint32_t scaledDt = static_cast<uint32_t>(static_cast<float>(dtMs) * (1.0f + strikes * diff.strikeTimeMult));
  remainingMs = (remainingMs > scaledDt) ? (remainingMs - scaledDt) : 0;
  formatClock(remainingMs, out.clockText);
  out.clockColon = ((remainingMs / 500u) % 2u) == 0;
  out.clockBlink = remainingMs < 30000u;

  const int32_t wholeSec = static_cast<int32_t>((remainingMs + 999u) / 1000u);
  if (wholeSec != lastWholeSecond) {
    lastWholeSecond = wholeSec;
    if (out.soundCue == SoundEffect::NONE) out.soundCue = SoundEffect::TICK;
    if (remainingMs < 30000u && out.hapticCue == HapticEffect::NONE) {
      out.hapticCue = HapticEffect::HEARTBEAT;
    }
  }

  bool anyStrike = false;
  bool stageSolved = false;
  bool softRelay = false;

  // 1. Always-On Nitroglycerine Guard (Pixels 5..14; paused during Labyrinth so players can tilt freely!)
  if (stage == StageId::LABYRINTH) {
    imu.heat = 0.0f;
    imu.warningActive = false;
    imu.strikeTriggered = false;
    for (int k = 5; k < 15; ++k) out.stripRgb[k] = { 2, 2, 3 };
    out.bottomOled.visible = true;
  } else {
    if (updateImuGuard(imu, inp, out, diff, dtMs)) {
      anyStrike = true;
      std::strncpy(out.coreDisplay.faultText, "NITRO AGITATION", sizeof(out.coreDisplay.faultText) - 1);
    }
    out.bottomOled.visible = true; // Always visible (removed 50-deg tilt-to-peek requirement)
  }

  // 2. Active Stage (randomized per bomb seed!)
  const bool inTrans = transitionMs > 0;
  const PuzzleResult rPatch   = updatePatchPuzzle(patch, inp, out, !inTrans && stage == StageId::PATCH);
  const PuzzleResult rSimon   = updateSimonPuzzle(simon, inp, out, strikes, diff, dtMs, !inTrans && stage == StageId::SIMON);
  const PuzzleResult rSafe    = updateSafePuzzle(safe, inp, out, dtMs, !inTrans && stage == StageId::SAFE);
  const PuzzleResult rLab     = updateLabyrinthPuzzle(lab, inp, out, config, strikes, dtMs, !inTrans && stage == StageId::LABYRINTH);
  const bool morseFaultPause = (faultFlashMs > 0 && stage == StageId::MORSE);
  const PuzzleResult rMorse   = updateMorsePuzzle(morse, inp, out, dtMs, !inTrans && !morseFaultPause && stage == StageId::MORSE);
  if (morseFaultPause) {
    out.morseLedRgb = { 0, 0, 0 };
    out.morseBtnLedRgb = { 0, 0, 0 };
  }
  const PuzzleResult rSliders = updateSliderPuzzle(sliders, inp, out, diff, dtMs, !inTrans && stage == StageId::SLIDERS);
  const PuzzleResult rKeypad  = updateKeypadPuzzle(keypad, inp, out, !inTrans && stage == StageId::KEYPAD);
  const PuzzleResult rHiero   = updateHieroSimonPuzzle(hiero, inp, out, diff, dtMs, !inTrans && stage == StageId::HIERO_SIMON);
  const PuzzleResult rVoice   = updateVoicePinPuzzle(voicePin, inp, out, dtMs, !inTrans && stage == StageId::VOICE_PIN);

  if (rPatch.softRelay || rSimon.softRelay || rSafe.softRelay || rLab.softRelay || rSliders.softRelay || rKeypad.softRelay || rHiero.softRelay || rVoice.softRelay) softRelay = true;
  if (rPatch.strike || rSimon.strike || rSafe.strike || rLab.strike || rMorse.strike || rSliders.strike || rKeypad.strike || rHiero.strike || rVoice.strike) anyStrike = true;
  if (rPatch.solvedNow || rSimon.solvedNow || rSafe.solvedNow || rLab.solvedNow || rMorse.solvedNow || rSliders.solvedNow || rKeypad.solvedNow || rHiero.solvedNow || rVoice.solvedNow) stageSolved = true;

  // 3. Strike / Stage Transition Cues
  if (anyStrike) {
    strikes++;
    faultFlashMs = 750;
    out.coreDisplay.strikes = strikes;
    out.coreDisplay.faultFlashMs = faultFlashMs;
    out.hapticCue = HapticEffect::STRIKE;
    out.soundCue = SoundEffect::STRIKE;
    if (stage == StageId::MORSE) {
      morse.segIdx = 0;
      morse.segTimerMs = 0;
      out.morseLedRgb = { 0, 0, 0 };
      out.morseBtnLedRgb = { 0, 0, 0 };
    }
  } else if (stageSolved) {
    if (stageIdx + 1 < stageCount) {
      stageIdx++;
      stage = stageOrder[stageIdx];
      transitionMs = STAGE_TRANSITION_MS;
      out.coreDisplay.stage = stage;
      out.coreDisplay.transitionMs = transitionMs;
      out.hapticCue = HapticEffect::RELAY_CLACK;
      out.soundCue = SoundEffect::RELAY_STAGE;
    } else {
      phase = GamePhase::DEFUSED;
      out.coreDisplay.phase = GamePhase::DEFUSED;
      out.hapticCue = HapticEffect::RELAY_CLACK;
      out.soundCue = SoundEffect::DEFUSED;
    }
  } else if (softRelay) {
    out.hapticCue = HapticEffect::BUTTON_TAP;
    out.soundCue = SoundEffect::RELAY_SOFT;
  }

  // 4. 5-LED Escalating Hazard Strike Bar (Pixels 0..4)
  constexpr Rgb strikeCols[5] = {
    { 245, 190, 20 }, { 250, 140, 15 }, { 255, 90, 15 }, { 255, 45, 25 }, { 255, 15, 15 }
  };
  for (uint8_t i = 0; i < 5; ++i) {
    if (i >= diff.maxStrikes) {
      out.stripRgb[i] = { 32, 4, 4 };
    } else if (i < strikes) {
      const bool blink = (i == strikes - 1) && (faultFlashMs > 0) && (((elapsedMs / 90u) % 2u) == 0);
      out.stripRgb[i] = blink ? Rgb{ 255, 255, 255 } : strikeCols[i];
    } else {
      out.stripRgb[i] = { 12, 10, 10 };
    }
  }

  // 5. Detonation Check
  if (phase == GamePhase::RUNNING && (strikes >= diff.maxStrikes || remainingMs == 0)) {
    phase = GamePhase::EXPLODED;
    out.coreDisplay.phase = GamePhase::EXPLODED;
    out.soundCue = SoundEffect::EXPLODED;
    out.hapticCue = HapticEffect::STRIKE;
  }
}

} // namespace bomb
