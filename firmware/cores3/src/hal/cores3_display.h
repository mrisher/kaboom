// ============================================================================
// firmware/cores3/src/hal/cores3_display.h
// 320x240 M5GFX DMA Sprite Diegetic CRT Renderer for M5Stack CoreS3.
// ============================================================================
#pragma once

#include <M5Unified.h>
#include "../core/bomb_hal.h"

namespace bomb {

class CoreS3Display {
public:
  void begin();
  void render(const CoreDisplayState& d);

private:
  M5Canvas canvas{ &M5.Display };
  bool initialized = false;

  void drawGrid(uint16_t color);
  void drawGlitch(uint32_t t);
  void drawSimonGlyph(uint8_t glyphId, int cx, int cy, int r, uint16_t color);
};

} // namespace bomb
