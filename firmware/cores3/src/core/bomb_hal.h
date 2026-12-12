// ============================================================================
// firmware/cores3/src/core/bomb_hal.h
// Hardware Abstraction Layer contract — plain fixed-size structs exchanged
// between pure C++ game engine and CoreS3 hardware drivers (or native tests).
// ============================================================================
#pragma once

#include <cstdint>
#include <cstring>
#include "config.h"

namespace bomb {

struct StroopBox {
  char key;
  uint8_t colorId;
};

struct BombInputs {
  bool lidClosed = true;
  float ambientLightLux = 0.0f;
  float micLevel = 0.0f;

  // BMI270 IMU
  float tiltDeg = 0.0f;
  float angularRateDegS = 0.0f;

  // 3x Simon LED Buttons (EXT.IO2 0x46 IO0..2)
  bool simonBtnDown[3] = { false, false, false };
  bool simonBtnPressed[3] = { false, false, false };

  // Rotary Encoder (EXT.IO2 0x45 IO0..1)
  int8_t encoderDelta = 0;

  // FH206 2x6 Patchboard continuity bridges (starts empty, up to 6 bridges)
  PatchBridge patchBridges[6] = {};
  uint8_t patchBridgeCount = 0;
  bool hasPatchAdded = false;
  PatchBridge patchAdded = { -1, -1 };
  bool hasPatchRemoved = false;
  PatchBridge patchRemoved = { -1, -1 };

  // Morse TX Mechanical Switch (EXT.IO2 0x46 IO3)
  bool morseBtnDown = false;
  bool morseQuickTap = false;

  // 12-Key Capacitive Touch Keypad (Port C UART) — 0 if none pressed this tick
  char keypadKeyPressed = 0;

  void clearEdges() {
    simonBtnPressed[0] = simonBtnPressed[1] = simonBtnPressed[2] = false;
    encoderDelta = 0;
    hasPatchAdded = false;
    hasPatchRemoved = false;
    morseQuickTap = false;
    keypadKeyPressed = 0;
  }
};

struct BottomOledState {
  char modelLot[12] = {};
  uint8_t featureMask = 0;
  uint32_t barcodeBits = 0;
  bool visible = false;
};

struct CoreDisplayState {
  GamePhase phase = GamePhase::ARMED_CLOSED;
  StageId stage = StageId::PATCH;
  uint8_t difficulty = 1;
  uint32_t transitionMs = 0;
  uint32_t faultFlashMs = 0;
  char faultText[32] = {};
  uint32_t elapsedMs = 0;
  uint8_t strikes = 0;

  // Stage 1: Patchbay
  bool patchProbed = false;
  int8_t patchReadingId = -1;
  const char* patchReadingCode = "AWAITING PROBE";
  bool patchProbePulled = false;

  // Stage 2: Simon
  uint8_t simonGlyphId = 0;
  bool simonPhaseInverted = false;
  uint8_t simonRound = 1;
  uint8_t simonMaxRound = 4;

  // Stage 3: Safe
  const char* safeWord = "";
  uint8_t safeStep = 0;
  uint8_t safeTotalSteps = 3;
  float safeHoldProgress = 0.0f;

  // Stage 4: Morse (3x3 Grid)
  MorseWordDef morseGrid[9] = {};
  bool morseShowRawDots = false;
  bool morseShowReplyCode = true;

  // Stage 5: Stroop Override
  const char* stroopWord = "RED";
  uint8_t stroopInkId = 1;
  StroopBox stroopBoxes[4] = {};
  uint8_t stroopRound = 0;
  uint8_t stroopTotalRounds = 4;
};

struct BombOutputs {
  char clockText[5] = "0500";
  bool clockColon = true;
  bool clockBlink = false;

  // Daisy-chained 15-LED strip on Port B G8:
  //   [0..4]  = 5-LED Strike Hazard Bar
  //   [5..14] = 10-LED Nitroglycerine Agitation Guard
  Rgb stripRgb[15] = {};

  float simonLed[3] = { 0, 0, 0 };
  float ringLed[24] = {};
  Rgb morseLedRgb = { 0, 0, 0 };
  Rgb morseBtnLedRgb = { 0, 0, 0 };

  BottomOledState bottomOled = {};
  CoreDisplayState coreDisplay = {};

  HapticEffect hapticCue = HapticEffect::NONE;
  SoundEffect soundCue = SoundEffect::NONE;

  void clearTickCues() {
    hapticCue = HapticEffect::NONE;
    soundCue = SoundEffect::NONE;
  }
};

} // namespace bomb
