// ============================================================================
// firmware/cores3/src/hal/cores3_display.cpp
// 320x240 DMA Sprite Diegetic CRT Renderer — mirrors sim/platform/cores3_canvas.js
// ============================================================================
#include "cores3_display.h"
#include <cmath>
#include <cstdio>

namespace bomb {

namespace {
constexpr uint16_t COL_BG      = 0x0041; // Deep CRT dark teal/black
constexpr uint16_t COL_GRID_G  = 0x0182;
constexpr uint16_t COL_GRID_B  = 0x0144;
constexpr uint16_t COL_GRID_Y  = 0x2180;
constexpr uint16_t COL_GREEN   = 0x4EF0;
constexpr uint16_t COL_CYAN    = 0x3DFF;
constexpr uint16_t COL_AMBER   = 0xFD02;
constexpr uint16_t COL_YELLOW  = 0xFF08;
constexpr uint16_t COL_PURPLE  = 0xC43F;
constexpr uint16_t COL_RED     = 0xF228;
constexpr uint16_t COL_SLATE   = 0x6B6D;
constexpr uint16_t COL_DARKBOX = 0x08C2;
constexpr uint16_t COL_WHITE   = 0xFFFF;
} // namespace

void CoreS3Display::begin() {
  canvas.setPsram(true);
  canvas.setColorDepth(16);
  canvas.createSprite(320, 240);
  canvas.setTextDatum(MC_DATUM);
  initialized = true;
}

void CoreS3Display::drawGrid(uint16_t color) {
  for (int x = 0; x <= 320; x += 32) canvas.drawFastVLine(x, 0, 240, color);
  for (int y = 0; y <= 240; y += 30) canvas.drawFastHLine(0, y, 320, color);
}

void CoreS3Display::drawGlitch(uint32_t t) {
  canvas.fillSprite(0x0021);
  for (int i = 0; i < 20; ++i) {
    int y = static_cast<int>((i * 37 + (t / 3)) % 240);
    int h = 2 + (i % 6);
    uint16_t c = (i % 3 == 0) ? COL_CYAN : COL_GREEN;
    canvas.fillRect((i * 53) % 80, y, 160 + (i * 29) % 140, h, c);
  }
  canvas.setTextColor(COL_WHITE);
  canvas.setTextDatum(MC_DATUM);
  canvas.setTextSize(2);
  canvas.drawString("RELAY SYNC...", 160, 120);
}

void CoreS3Display::drawSimonGlyph(uint8_t glyphId, int cx, int cy, int r, uint16_t c) {
  auto thickLine = [&](int x0, int y0, int x1, int y1) {
    canvas.drawWideLine(x0, y0, x1, y1, 3.5f, c);
  };

  switch (glyphId % 6) {
    case 0: // RETICLE
      canvas.drawCircle(cx, cy, static_cast<int>(r * 0.78f), c);
      canvas.drawCircle(cx, cy, static_cast<int>(r * 0.78f) - 1, c);
      canvas.drawCircle(cx, cy, static_cast<int>(r * 0.78f) + 1, c);
      thickLine(cx - r, cy, cx - r / 3, cy);
      thickLine(cx + r / 3, cy, cx + r, cy);
      thickLine(cx, cy - r, cx, cy - r / 3);
      thickLine(cx, cy + r / 3, cx, cy + r);
      canvas.fillCircle(cx, cy, 7, c);
      break;
    case 1: // PRISM
      thickLine(cx, cy - r * 65 / 100, cx + r * 85 / 100, cy + r * 78 / 100);
      thickLine(cx + r * 85 / 100, cy + r * 78 / 100, cx - r * 85 / 100, cy + r * 78 / 100);
      thickLine(cx - r * 85 / 100, cy + r * 78 / 100, cx, cy - r * 65 / 100);
      thickLine(cx, cy - r * 65 / 100, cx, cy + r * 78 / 100);
      canvas.fillCircle(cx, cy - r * 90 / 100, 6, c);
      break;
    case 2: // TRIDENT
      thickLine(cx - r * 65 / 100, cy - r * 75 / 100, cx - r * 65 / 100, cy + 3);
      thickLine(cx - r * 65 / 100, cy + 3, cx + r * 65 / 100, cy + 3);
      thickLine(cx + r * 65 / 100, cy + 3, cx + r * 65 / 100, cy - r * 75 / 100);
      thickLine(cx, cy - r * 90 / 100, cx, cy + r * 80 / 100);
      thickLine(cx - r * 55 / 100, cy + r * 52 / 100, cx + r * 55 / 100, cy + r * 52 / 100);
      break;
    case 3: // HOURGLASS
      thickLine(cx - r * 75 / 100, cy - r * 78 / 100, cx + r * 75 / 100, cy - r * 78 / 100);
      thickLine(cx + r * 75 / 100, cy - r * 78 / 100, cx - r * 75 / 100, cy + r * 78 / 100);
      thickLine(cx - r * 75 / 100, cy + r * 78 / 100, cx + r * 75 / 100, cy + r * 78 / 100);
      thickLine(cx + r * 75 / 100, cy + r * 78 / 100, cx - r * 75 / 100, cy - r * 78 / 100);
      thickLine(cx - r * 92 / 100, cy, cx - r * 45 / 100, cy);
      thickLine(cx + r * 45 / 100, cy, cx + r * 92 / 100, cy);
      break;
    case 4: // COIL
      thickLine(cx, cy - r * 88 / 100, cx + r * 88 / 100, cy);
      thickLine(cx + r * 88 / 100, cy, cx, cy + r * 88 / 100);
      thickLine(cx, cy + r * 88 / 100, cx - r * 88 / 100, cy);
      thickLine(cx - r * 88 / 100, cy, cx, cy - r * 88 / 100);
      thickLine(cx - r * 58 / 100, cy, cx - r * 30 / 100, cy - r * 28 / 100);
      thickLine(cx - r * 30 / 100, cy - r * 28 / 100, cx, cy + r * 28 / 100);
      thickLine(cx, cy + r * 28 / 100, cx + r * 30 / 100, cy - r * 28 / 100);
      thickLine(cx + r * 30 / 100, cy - r * 28 / 100, cx + r * 58 / 100, cy);
      break;
    case 5: // ORBIT
    default:
      canvas.drawCircle(cx, cy, static_cast<int>(r * 0.68f), c);
      canvas.drawCircle(cx, cy, static_cast<int>(r * 0.68f) - 1, c);
      canvas.drawCircle(cx, cy, static_cast<int>(r * 0.68f) + 1, c);
      thickLine(cx - r * 88 / 100, cy + r * 88 / 100, cx + r * 88 / 100, cy - r * 88 / 100);
      canvas.fillCircle(cx - r * 72 / 100, cy - r * 72 / 100, 7, c);
      canvas.fillCircle(cx + r * 72 / 100, cy + r * 72 / 100, 7, c);
      break;
  }
}

void CoreS3Display::render(const CoreDisplayState& d) {
  if (!initialized) return;

  if (d.phase == GamePhase::ARMED_CLOSED) {
    canvas.fillSprite(0x0000);
    canvas.pushSprite(0, 0);
    return;
  }

  if (d.transitionMs > 0) {
    drawGlitch(d.elapsedMs);
    canvas.pushSprite(0, 0);
    return;
  }

  canvas.fillSprite(COL_BG);

  if (d.phase == GamePhase::DEFUSED) {
    drawGrid(COL_GRID_G);
    canvas.drawFastHLine(16, 120, 288, COL_GREEN);
    canvas.drawFastHLine(16, 121, 288, COL_GREEN);
    canvas.setTextDatum(MC_DATUM);
    canvas.setTextColor(COL_GREEN);
    canvas.setTextSize(3);
    canvas.drawString("DEVICE SAFE", 160, 84);
    canvas.setTextSize(1.5);
    canvas.drawString("BUS ISOLATED // DISARMED", 160, 158);
    canvas.pushSprite(0, 0);
    return;
  }

  if (d.phase == GamePhase::EXPLODED) {
    const bool pulse = ((d.elapsedMs / 200u) % 2u) == 0;
    canvas.fillSprite(pulse ? 0x2800 : 0x1000);
    canvas.setTextDatum(MC_DATUM);
    canvas.setTextColor(COL_RED);
    canvas.setTextSize(3);
    canvas.drawString("DETONATED", 160, 110);
    canvas.setTextSize(1.5);
    canvas.setTextColor(COL_WHITE);
    canvas.drawString("CLOSE LID TO RE-ARM", 160, 156);
    canvas.pushSprite(0, 0);
    return;
  }

  const float t = static_cast<float>(d.elapsedMs);

  // --- STAGE 1: PATCHBAY LIVE MULTIMETER OSCILLOSCOPE ---
  if (d.stage == StageId::PATCH) {
    drawGrid(COL_GRID_G);
    const int8_t rid = d.patchReadingId;
    const uint16_t waveCol = (rid == 0) ? COL_AMBER
                           : (rid == 1) ? COL_SLATE
                           : (rid == 2) ? COL_CYAN
                           : (rid == 3) ? COL_PURPLE : COL_GREEN;

    canvas.setTextDatum(TL_DATUM);
    canvas.setTextColor(waveCol);
    canvas.setTextSize(2);
    canvas.drawString(d.patchReadingCode, 14, 12);

    canvas.setTextDatum(TR_DATUM);
    canvas.setTextColor(COL_SLATE);
    canvas.setTextSize(1.5);
    canvas.drawString(d.patchProbed ? (d.patchProbePulled ? "PROBE:PULLED" : "PROBE:LIVE") : "0xA / 0xB", 306, 16);

    int prevX = 14, prevY = 128;
    for (int x = 14; x <= 306; x += 4) {
      float y = 128.0f;
      if (rid == -1) {
        y = 128.0f + std::sin(x * 0.04f + t * 0.004f) * 10.0f;
      } else if (rid == 0) {
        float s = std::sin(x * 0.065f + t * 0.009f);
        y = 128.0f - (s >= 0 ? 1.0f : -1.0f) * std::pow(std::fabs(s), 0.55f) * 58.0f;
      } else if (rid == 1) {
        y = 128.0f + std::sin(x * 0.7f + t * 0.02f) * 1.2f;
      } else if (rid == 2) {
        y = 128.0f + (std::sin(x * 0.07f + t * 0.007f) >= 0.0f ? -42.0f : 42.0f);
      } else {
        y = 128.0f + std::sin(x * 0.05f + t * 0.008f) * 32.0f + std::sin(x * 0.14f - t * 0.015f) * 20.0f;
      }
      int iy = static_cast<int>(y);
      if (x > 14) canvas.drawWideLine(prevX, prevY, x, iy, 2.5f, waveCol);
      prevX = x; prevY = iy;
    }

  // --- STAGE 2: SIMON STEADY GLYPH + PHASE RELAY ---
  } else if (d.stage == StageId::SIMON) {
    drawGrid(COL_GRID_B);
    drawSimonGlyph(d.simonGlyphId, 160, 104, 58, COL_CYAN);

    canvas.fillRect(14, 192, 292, 34, COL_DARKBOX);
    canvas.setTextDatum(ML_DATUM);
    canvas.setTextColor(d.simonPhaseInverted ? COL_AMBER : COL_GREEN);
    canvas.setTextSize(1.8);
    canvas.drawString(d.simonPhaseInverted ? "PHASE: INVERTED" : "PHASE: NORMAL", 22, 209);

    for (uint8_t i = 0; i < d.simonMaxRound; ++i) {
      uint16_t pc = (i + 1 < d.simonRound) ? COL_GREEN : ((i + 1 == d.simonRound) ? COL_CYAN : COL_SLATE);
      canvas.fillCircle(286 - (d.simonMaxRound - 1 - i) * 16, 209, 4, pc);
    }

  // --- STAGE 3: SAFE CRACKER HOMOPHONE WORD ---
  } else if (d.stage == StageId::SAFE) {
    drawGrid(COL_GRID_Y);
    canvas.drawRect(18, 22, 284, 196, COL_AMBER);
    canvas.setTextDatum(MC_DATUM);
    canvas.setTextColor(COL_YELLOW);
    canvas.setTextSize(5);
    canvas.drawString(d.safeWord, 160, 122);

    for (uint8_t k = 0; k < d.safeTotalSteps; ++k) {
      uint16_t pc = (k < d.safeStep) ? COL_GREEN : ((k == d.safeStep) ? COL_YELLOW : COL_SLATE);
      int cx = 160 + (static_cast<int>(k) * 2 - (static_cast<int>(d.safeTotalSteps) - 1)) * 14;
      canvas.fillCircle(cx, 48, 5, pc);
    }
    if (d.safeHoldProgress > 0.0f) {
      canvas.fillRect(36, 194, static_cast<int>(248.0f * d.safeHoldProgress), 10, COL_GREEN);
    }

  // --- STAGE 4: MORSE FULL-SCREEN 3x3 GRID ---
  } else if (d.stage == StageId::MORSE) {
    canvas.fillSprite(0x0021);
    constexpr int padX = 10, padY = 10, gap = 7;
    constexpr int cellW = (320 - padX * 2 - gap * 2) / 3;
    constexpr int cellH = (240 - padY * 2 - gap * 2) / 3;

    canvas.setTextDatum(MC_DATUM);
    for (int idx = 0; idx < 9; ++idx) {
      const MorseWordDef& item = d.morseGrid[idx];
      int r = idx / 3, c = idx % 3;
      int x = padX + c * (cellW + gap);
      int y = padY + r * (cellH + gap);
      canvas.fillRect(x, y, cellW, cellH, COL_DARKBOX);
      canvas.drawRect(x, y, cellW, cellH, COL_SLATE);

      const bool hasSub = d.morseShowRawDots || d.morseShowReplyCode;
      canvas.setTextColor(COL_WHITE);
      canvas.setTextSize(2.4);
      canvas.drawString(item.word, x + cellW / 2, hasSub ? (y + 26) : (y + cellH / 2));

      if (d.morseShowRawDots) {
        canvas.setTextColor(COL_CYAN);
        canvas.setTextSize(1.8);
        canvas.drawString(item.pattern, x + cellW / 2, y + 52);
      } else if (d.morseShowReplyCode) {
        canvas.setTextColor(COL_AMBER);
        canvas.setTextSize(1.8);
        canvas.drawString(item.reply, x + cellW / 2, y + 52);
      }
    }

  // --- STAGE 5: STROOP OVERRIDE TEST ---
  } else if (d.stage == StageId::KEYPAD) {
    drawGrid(0x10A3);
    const uint16_t inkCol = STROOP_COLORS[d.stroopInkId % 4].rgb565;

    for (uint8_t r = 0; r < d.stroopTotalRounds; ++r) {
      uint16_t pc = (r < d.stroopRound) ? COL_GREEN : ((r == d.stroopRound) ? COL_WHITE : COL_SLATE);
      canvas.fillCircle(302, 34 + r * 22, 5, pc);
    }

    canvas.fillRect(18, 20, 266, 102, COL_DARKBOX);
    canvas.drawRect(18, 20, 266, 102, COL_SLATE);
    canvas.setTextDatum(MC_DATUM);
    canvas.setTextColor(inkCol);
    canvas.setTextSize(5);
    canvas.drawString(d.stroopWord, 151, 72);

    constexpr int boxW = 60, boxH = 72, startX = 18, gap = 9;
    for (int i = 0; i < 4; ++i) {
      const StroopBox& b = d.stroopBoxes[i];
      const uint16_t bCol = STROOP_COLORS[b.colorId % 4].rgb565;
      int bx = startX + i * (boxW + gap);
      int by = 142;
      canvas.fillRect(bx, by, boxW, boxH, COL_DARKBOX);
      canvas.drawRect(bx, by, boxW, boxH, bCol);
      canvas.drawRect(bx + 1, by + 1, boxW - 2, boxH - 2, bCol);
      canvas.fillRect(bx, by, boxW, 12, bCol);

      char keyStr[2] = { b.key, '\0' };
      canvas.setTextColor(COL_WHITE);
      canvas.setTextSize(3.5);
      canvas.drawString(keyStr, bx + boxW / 2, by + 44);
    }
  }

  // Diegetic fault flash banner
  if (d.faultFlashMs > 0) {
    canvas.drawRect(0, 0, 320, 240, COL_RED);
    canvas.drawRect(1, 1, 318, 238, COL_RED);
    canvas.drawRect(2, 2, 316, 236, COL_RED);
    canvas.fillRect(14, 98, 292, 44, 0x9000);
    canvas.setTextDatum(MC_DATUM);
    canvas.setTextColor(COL_WHITE);
    canvas.setTextSize(2);
    canvas.drawString(d.faultText[0] ? d.faultText : "SYSTEM FAULT", 160, 120);
  }

  canvas.pushSprite(0, 0);
}

} // namespace bomb
