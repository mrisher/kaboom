// ============================================================================
// firmware/cores3/src/core/puzzles.h — All 5 Sequential Puzzle State Machines
// ============================================================================
#pragma once

#include <cstdint>
#include "config.h"
#include "bomb_hal.h"
#include "seed_generator.h"

namespace bomb {

struct PuzzleResult {
  bool solvedNow = false;
  bool strike    = false;
  bool softRelay = false;
};

// --- Stage 1: Patchbay (Live Multimeter Probing) ---
struct PatchState {
  bool solved = false;
  PatchConfig cfg = {};
  bool probed = false;
  bool probePresent = false;
};
PatchState createPatchState(const BombConfig& cfg);
PuzzleResult updatePatchPuzzle(PatchState& st, const BombInputs& inp, BombOutputs& out, bool active);

// --- Stage 2: Simon (3-Phase Channel Handshake) ---
struct SimonState {
  bool solved = false;
  uint8_t glyphId = 0;
  uint8_t sequence[5] = {};
  uint8_t maxStage = 4;
  bool allowInversion = true;
  uint8_t stage = 1;
  uint8_t inputIdx = 0;
  uint8_t flashIdx = 0;
  int32_t flashTimerMs = 650;
  bool flashLit = false;
  uint32_t idleMs = 0;
  int8_t feedbackBtn = -1;
  uint32_t feedbackMs = 0;
};
uint8_t translateSimonColor(uint8_t flashColor, uint8_t glyphId, uint8_t strikes, bool allowInversion);
SimonState createSimonState(const BombConfig& cfg);
PuzzleResult updateSimonPuzzle(SimonState& st, const BombInputs& inp, BombOutputs& out, uint8_t strikes, const DifficultyConfig& diff, uint32_t dtMs, bool active);

// --- Stage 3: Safe Cracker (Homophone Word Lock) ---
struct SafeState {
  bool solved = false;
  SafeWordDef steps[3] = {};
  uint8_t stepCount = 3;
  uint32_t holdTargetMs = 850;
  uint8_t step = 0;
  uint8_t pos = 0;
  uint8_t stepStartPos = 0;
  bool movedInDir = false;
  float pulsePhase = 0.0f;
  uint32_t holdMs = 0;
};
uint8_t currentSafeTargetPos(const SafeState& st);
SafeState createSafeState(const BombConfig& cfg);
PuzzleResult updateSafePuzzle(SafeState& st, const BombInputs& inp, BombOutputs& out, uint32_t dtMs, bool active);

// --- Stage 4: Morse (3-Letter RGB Beacon + 3x3 Grid) ---
struct MorseSegment {
  bool on;
  uint8_t halfUnits; // units * 2 (supports 3.5-unit gaps without floats)
};

struct MorseState {
  bool solved = false;
  MorseConfig cfg = {};
  DifficultyConfig diff = {};
  MorseSegment timeline[48] = {};
  uint8_t timelineLen = 0;
  uint8_t segIdx = 0;
  uint32_t segTimerMs = 0;

  bool wasDown = false;
  uint32_t pressMs = 0;
  uint32_t releaseMs = 0;
  char rawBuffer[16] = {};
  uint8_t rawLen = 0;
};
MorseState createMorseState(const BombConfig& cfg);
PuzzleResult updateMorsePuzzle(MorseState& st, const BombInputs& inp, BombOutputs& out, uint32_t dtMs, bool active);

// --- Stage 5: Stroop Override Test (12-Key Pad) ---
struct StroopExpected {
  uint8_t slotIdx;
  char key;
};
struct KeypadState {
  bool solved = false;
  StroopRoundConfig rounds[5] = {};
  uint8_t roundCount = 4;
  bool parOn = false;
  bool parMirrorsSlots = false;
  bool resetOnStrike = false;
  uint8_t roundIdx = 0;
};
StroopExpected computeStroopExpected(const StroopRoundConfig& round, bool parOn, bool parMirrorsSlots);
KeypadState createKeypadState(const BombConfig& cfg);
PuzzleResult updateKeypadPuzzle(KeypadState& st, const BombInputs& inp, BombOutputs& out, bool active);

} // namespace bomb
