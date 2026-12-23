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
  // Blocking intro/unlock gate before game starts (returns true when authorized or bypassed).
  bool runIntroUnlock();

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
  uint32_t inferUs = 0;
  bool     hasFace = false;
  bool     hasEyes = false;
  int      faceCount = 0;
  uint8_t  prevSpeakerVol = 235;
  // Smoothed face/eye coordinates (in 320x240 image space)
  float    fx0 = 0, fy0 = 0, fx1 = 0, fy1 = 0;
  float    elx = 0, ely = 0, erx = 0, ery = 0;
  char     errMsg[64] = {};

  void detectFaceAndEyes(const uint16_t* pixels, int w, int h, bool isSwapped);
  void powerOnCamera();
  void analyzeReticle(const uint16_t* pixels, int w, int h, uint8_t& outLuma, uint8_t& outContrast);
};

} // namespace bomb
