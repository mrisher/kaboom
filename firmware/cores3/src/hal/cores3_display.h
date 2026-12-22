// ============================================================================
// firmware/cores3/src/hal/cores3_display.h
// 320x240 M5GFX DMA Sprite Diegetic CRT Renderer for M5Stack CoreS3.
// ============================================================================
#pragma once

#include <M5Unified.h>
#include "../core/config.h"

namespace bomb {

struct DiagSnapshot {
  bool hasOled = false;
  bool hasC6Io = false;
  bool hasExtIo1 = false;
  bool hasExtIo2 = false;
  bool hasDrv = false;
  bool hasFs = false;
  bool hasSd = false;

  int32_t batLevel = -1;
  int16_t batVoltageMv = 0;
  int8_t  batCharging = -1; // 1=charging, 0=discharging, -1/2=unknown

  bool lidClosed = false;
  int32_t encCount = 0;
  uint8_t encRawAB = 0;
  bool btnDown[4] = { false, false, false, false }; // Simon R, Y, B, Morse TX
  char lastKey = 0;
  uint8_t lastKeyHex = 0;

  float omegaDegS = 0.0f;
  float peakOmegaDegS = 0.0f;
  float tiltDeg = 0.0f;

  char ledLabel[12] = "OFF";
  char ringLabel[12] = "OFF";
  char statusMsg[36] = "READY";

  uint8_t diagPage = 0; // 0 = Live Status, 1 = Component Toggle Grid
  bool togClock   = false;
  bool togRing    = false;
  bool togLed15   = false;
  bool togMorse   = false;
  bool togBtnLeds = false;
  bool togOled    = false;
  bool togHaptic  = false;
};

class CoreS3Display {
public:
  void begin();
  void render(const CoreDisplayState& d);
  void renderDiag(const DiagSnapshot& s);

private:
  M5Canvas canvas{ &M5.Display };
  bool initialized = false;

  void drawGrid(uint16_t color);
  void drawGlitch(uint32_t t);
};

} // namespace bomb
