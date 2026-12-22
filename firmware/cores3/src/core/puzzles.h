// ============================================================================
// firmware/cores3/src/core/puzzles.h
// Unified header for BombConfig, Nitroglycerine IMU Guard, all 5 puzzles,
// and the master GameEngine. Zero Arduino/ESP dependencies.
// ============================================================================
#pragma once

#include <cstdint>
#include "config.h"

namespace bomb {

// --- Deterministic BombConfig (shared by CoreS3, Cardputer, & JS Sim) ---
struct PatchConfig {
  uint8_t probeCol;
  PatchBridge probeBridge;
  uint8_t readingId;
  const char* readingCode;
  bool errata1ProbeShift;
  bool errata2ReverseLeave;
  bool mustLeaveProbe;
  PatchBridge shuntBridge;
};

struct MorseConfig {
  MorseWordDef grid[9];
  uint8_t beaconIdx;
  const char* beaconWord;
  MorseColorDef beaconColor;
  uint8_t shiftDist;
  uint8_t targetIdx;
  const char* targetWord;
  const char* targetReply;
  const char* targetPattern;
  const char* targetRawDots;
};

struct StroopRoundConfig {
  uint8_t wordColorId;
  const char* wordText;
  uint8_t inkColorId;
  StroopBox boxes[4];
};

struct VoicePinConfig {
  bool enabled;
  bool reversed;
  uint8_t phraseIdx;
  uint8_t targetChan;     // Hidden shortwave frequency slot 4..20 (4.90 .. 8.10 MHz)
  char words[3];          // 3-word NATO phrase (e.g. 'A','S','T')
  char expectedPin[5];    // 4-digit code from manual (reversed if HARD USB+)
};

struct BombConfig {
  uint32_t seed;
  DifficultyConfig difficulty;
  uint8_t seriesNum;
  uint8_t lotNum;
  char modelLot[12];
  uint8_t featureMask;
  uint32_t barcodeBits;

  PatchConfig patch;

  uint8_t simonGlyphId;
  uint8_t simonSequence[6];
  uint8_t simonSeqLen;

  SafeWordDef safeSteps[3];
  uint8_t safeStepCount;

  MorseConfig morse;

  StroopRoundConfig stroopRounds[5];
  uint8_t stroopRoundCount;

  VoicePinConfig voicePin;
};

inline bool sameBridge(PatchBridge a, PatchBridge b) {
  return (a.fromPin == b.fromPin && a.toPin == b.toPin) ||
         (a.fromPin == b.toPin   && a.toPin == b.fromPin);
}

inline bool bridgeUsesAnyPin(PatchBridge br, int8_t pinA, int8_t pinB) {
  return br.fromPin == pinA || br.fromPin == pinB ||
         br.toPin   == pinA || br.toPin   == pinB;
}

BombConfig generateBombConfig(uint32_t seed, DifficultyId difficultyId);

// --- Nitroglycerine Motion Guard ---
struct ImuGuardState {
  float heat = 0.0f;
  uint32_t cooldownMs = 0;
  bool warningActive = false;
  bool strikeTriggered = false;
  bool oledReadable = false;
};

bool updateImuGuard(ImuGuardState& st, const BombInputs& inp, BombOutputs& out, const DifficultyConfig& diff, uint32_t dtMs);

// --- Puzzle State Machines ---
struct PuzzleResult {
  bool solvedNow = false;
  bool strike    = false;
  bool softRelay = false;
};

struct PatchState {
  bool solved = false;
  PatchConfig cfg = {};
  bool probed = false;
  bool probePresent = false;
};
PatchState createPatchState(const BombConfig& cfg);
PuzzleResult updatePatchPuzzle(PatchState& st, const BombInputs& inp, BombOutputs& out, bool active);

struct SimonState {
  bool solved = false;
  uint8_t glyphId = 0;
  uint8_t sequence[6] = {};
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

struct MorseSegment {
  bool on;
  uint8_t halfUnits;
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

struct VoicePinState {
  bool solved = false;
  VoicePinConfig cfg = {};
  uint8_t tunedChan = 0;   // Current rotary encoder frequency slot 0..23
  bool wasLocked = false;
  uint8_t step = 0;        // 0 = chime, 1..3 = words 0..2
  int32_t timerMs = 350;
  uint32_t speakVisMs = 0;
  float pulsePhase = 0.0f;
  char entered[5] = {};
  uint8_t enteredLen = 0;
};
VoicePinState createVoicePinState(const BombConfig& cfg);
PuzzleResult updateVoicePinPuzzle(VoicePinState& st, const BombInputs& inp, BombOutputs& out, uint32_t dtMs, bool active);

// --- Master Game Engine ---
struct GameEngine {
  GamePhase phase = GamePhase::ARMED_CLOSED;
  StageId stage = StageId::PATCH;
  DifficultyId difficultyId = DifficultyId::NORMAL;
  bool voiceOverrideSet = false;
  bool voiceOverrideVal = true;
  bool skipPatchStage = false;
  BombConfig config = {};

  uint32_t remainingMs = 300000;
  uint8_t strikes = 0;
  uint32_t transitionMs = 0;
  uint32_t faultFlashMs = 0;
  int32_t lastWholeSecond = -1;
  uint32_t elapsedMs = 0;
  bool wasLidClosed = true;

  ImuGuardState imu = {};
  PatchState patch = {};
  SimonState simon = {};
  SafeState safe = {};
  MorseState morse = {};
  KeypadState keypad = {};
  VoicePinState voicePin = {};

  void reset(uint32_t newSeed, DifficultyId newDiff);
  void jumpToStage(StageId targetStage);
  void tick(const BombInputs& inp, BombOutputs& out, uint32_t dtMs);
};

} // namespace bomb
