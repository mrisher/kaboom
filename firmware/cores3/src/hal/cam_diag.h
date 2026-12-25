// ============================================================================
// firmware/cores3/src/hal/cam_diag.h
// Standalone GC0308 Live Camera & Retinal Scan Diagnostic (CAMDIAG)
// Runs inside DIAG mode without modifying the partition table or game logic.
// ============================================================================
#pragma once

#include <Arduino.h>

namespace bomb {

class CamDiag {
public:
  bool begin();
  void end();
  // Returns true when user taps EXIT on screen.
  bool tick(uint32_t dtMs);
  // Blocking intro/unlock gate: live camera + reticle + fast ring anim + digit 0-9 -> turn dial & press matching Simon button (0=R,1=Y,2=B).
  bool runIntroUnlock(int (*pollSimonBtnFn)(),
                      int (*pollEncoderDeltaFn)() = nullptr,
                      void (*setRingFn)(const float ring[24]) = nullptr,
                      bool (*pollAbortFn)() = nullptr);

  bool isActive() const { return active; }
  void toggleMirror();
  void toggleSwapBytes();
  void triggerForceScan();

private:
  bool active = false;
  bool introMode = false;
  bool camOk = false;
  bool mirrorX = true;
  bool mirrorApplied = false;
  bool swapBytes = false;
  bool forceScan = false;
  bool authorized = false;
  bool prevTouch = false;

  uint8_t  targetDigit = 0;
  uint8_t  dialDigit = 0;
  bool     dialTurned = false;
  bool     dialMatched = false;
  uint32_t wrongFlashMs = 0;
  uint32_t ringAnimMs = 0;
  uint32_t holdMs = 0;
  uint32_t authHoldMs = 0;
  uint32_t elapsedMs = 0;
  uint32_t bypassHoldMs = 0;
  uint32_t lastBeepMs = 0;
  uint32_t fpsWindowMs = 0;
  uint16_t fpsFrames = 0;
  float    fps = 0.0f;
  uint8_t  sweepY = 0;
  uint8_t  centerLuma = 0;
  uint8_t  contrastScore = 0;
  uint8_t  prevSpeakerVol = 235;
  int (*pollBtnFn)() = nullptr;
  int (*pollEncFn)() = nullptr;
  void (*setRingFn)(const float ring[24]) = nullptr;
  char     errMsg[64] = {};

  void powerOnCamera();
};

} // namespace bomb
