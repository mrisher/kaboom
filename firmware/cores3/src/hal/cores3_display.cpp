// ============================================================================
// firmware/cores3/src/hal/cores3_display.cpp
// 320x240 DMA Sprite Diegetic CRT Renderer — mirrors sim/platform/cores3_canvas.js
// ============================================================================
#include "cores3_display.h"
#include "glyph_bitmaps.h"
#include "hiero_bitmaps.h"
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

void CoreS3Display::render(const CoreDisplayState& d) {
  if (!initialized) return;

  if (d.phase == GamePhase::ARMED_CLOSED) {
    canvas.fillSprite(0x0000);
    canvas.pushSprite(0, 0);
    return;
  }

  if (d.phase == GamePhase::BOOT_FAULT) {
    const bool pulse = ((d.elapsedMs / 350u) % 2u) == 0;
    canvas.fillSprite(pulse ? 0x2040 : 0x1020);
    canvas.drawRect(10, 10, 300, 220, pulse ? COL_AMBER : COL_RED);
    canvas.drawRect(11, 11, 298, 218, pulse ? COL_AMBER : COL_RED);
    canvas.setTextDatum(MC_DATUM);
    canvas.setTextColor(COL_RED);
    canvas.setTextSize(3);
    canvas.drawString("FAULT:", 160, 82);
    canvas.setTextColor(COL_WHITE);
    canvas.setTextSize(2);
    canvas.drawString("Remove patchbay wires", 160, 126);
    canvas.setTextColor(COL_AMBER);
    canvas.setTextSize(1.5);
    canvas.drawString("CLEAR TX / RX BUS TO ARM", 160, 174);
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
    canvas.drawString(d.patchProbed ? (d.patchProbePulled ? "PROBE:PULLED" : "PROBE:LIVE") : "TX / RX", 306, 16);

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
    if (x > 14) {
      canvas.drawLine(prevX, prevY - 1, x, iy - 1, waveCol);
      canvas.drawLine(prevX, prevY,     x, iy,     waveCol);
      canvas.drawLine(prevX, prevY + 1, x, iy + 1, waveCol);
    }
      prevX = x; prevY = iy;
    }

  // --- STAGE 2: SIMON STEADY GLYPH + PHASE RELAY ---
  } else if (d.stage == StageId::SIMON) {
    drawGrid(COL_GRID_B);
    canvas.drawBitmap(160 - GLYPH_BMP_W / 2, 104 - GLYPH_BMP_H / 2,
                      GLYPH_BITMAPS[d.simonGlyphId % GLYPH_BMP_COUNT], GLYPH_BMP_W, GLYPH_BMP_H, COL_CYAN);

    if (d.simonMaxRound == 10) {
      canvas.setTextDatum(MC_DATUM);
      canvas.setTextColor(COL_YELLOW);
      canvas.setTextSize(2.0);
      canvas.drawString("TALLY", 160, 22);
    }

    canvas.fillRect(14, 192, 292, 34, COL_DARKBOX);
    canvas.setTextDatum(ML_DATUM);
    canvas.setTextColor(d.simonPhaseInverted ? COL_AMBER : COL_GREEN);
    canvas.setTextSize(1.8);
    canvas.drawString(d.simonPhaseInverted ? "PHASE: INVERTED" : "PHASE: NORMAL", 22, 209);

    if (d.simonMaxRound == 10) {
      canvas.setTextDatum(MR_DATUM);
      canvas.setTextColor(COL_YELLOW);
      canvas.setTextSize(1.4);
      canvas.drawString("KEYPAD [0-9]", 298, 209);
    } else {
      for (uint8_t i = 0; i < d.simonMaxRound; ++i) {
        uint16_t pc = (i + 1 < d.simonRound) ? COL_GREEN : ((i + 1 == d.simonRound) ? COL_CYAN : COL_SLATE);
        canvas.fillCircle(286 - (d.simonMaxRound - 1 - i) * 16, 209, 4, pc);
      }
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
    if (d.difficulty == 0 && d.safeHoldProgress > 0.0f) {
      canvas.fillRect(36, 194, static_cast<int>(248.0f * d.safeHoldProgress), 10, COL_GREEN);
    }

  // --- TILT LABYRINTH (IMU 2-Axis Ball Maze, Course A..D, Holes 1..9) ---
  } else if (d.stage == StageId::LABYRINTH) {
    canvas.fillSprite(0x0021);
    const LabBoardDef& board = LAB_BOARDS[d.labBoardId & 0x03];

    // Header: Course letter only (target hole is strictly in the Expert manual!)
    canvas.setTextDatum(MC_DATUM);
    canvas.setTextColor(COL_CYAN);
    canvas.setTextSize(1.8);
    char hdr[28];
    std::snprintf(hdr, sizeof(hdr), "CONDUIT COURSE %c", board.code);
    canvas.drawString(hdr, 160, 20);

    // Playfield border (red flash on wrong-hole respawn)
    const uint16_t borderCol = (d.labResetFlashMs > 0) ? COL_RED : COL_SLATE;
    canvas.fillRect(static_cast<int>(LAB_FIELD_X), static_cast<int>(LAB_FIELD_Y),
                    static_cast<int>(LAB_FIELD_W), static_cast<int>(LAB_FIELD_H), COL_DARKBOX);
    canvas.drawRect(static_cast<int>(LAB_FIELD_X), static_cast<int>(LAB_FIELD_Y),
                    static_cast<int>(LAB_FIELD_W), static_cast<int>(LAB_FIELD_H), borderCol);

    // Maze walls
    for (uint8_t wi = 0; wi < board.wallCount; ++wi) {
      const LabWallDef& w = board.walls[wi];
      canvas.fillRect(static_cast<int>(w.x), static_cast<int>(w.y),
                      static_cast<int>(w.w), static_cast<int>(w.h), COL_CYAN);
    }

    // 9 numbered holes (identical styling so target isn't leaked!)
    canvas.setTextSize(1.4);
    for (int i = 0; i < 9; ++i) {
      const LabHoleDef& h = LAB_HOLES[i];
      canvas.fillCircle(static_cast<int>(h.x), static_cast<int>(h.y), static_cast<int>(LAB_HOLE_R), 0x0000);
      canvas.drawCircle(static_cast<int>(h.x), static_cast<int>(h.y), static_cast<int>(LAB_HOLE_R), COL_AMBER);
      char nb[4];
      std::snprintf(nb, sizeof(nb), "%u", h.n);
      canvas.setTextColor(COL_WHITE);
      canvas.drawString(nb, static_cast<int>(h.x), static_cast<int>(h.y - LAB_HOLE_R - 8));
    }

    // Steel ball (shrinks smoothly into hole during drop animation)
    float br = LAB_BALL_R;
    int bx = static_cast<int>(d.labBallX);
    int by = static_cast<int>(d.labBallY);
    if (d.labDropHoleIdx >= 0 && d.labDropHoleIdx < 9) {
      const LabHoleDef& dh = LAB_HOLES[d.labDropHoleIdx];
      const float t = static_cast<float>(d.labDropMs) / static_cast<float>(LAB_DROP_ANIM_MS);
      br = LAB_BALL_R * (1.0f - 0.75f * t);
      bx = static_cast<int>(dh.x);
      by = static_cast<int>(dh.y);
    }
    if (br >= 1.5f) {
      canvas.fillCircle(bx, by, static_cast<int>(br), COL_WHITE);
      canvas.fillCircle(bx - 2, by - 2, static_cast<int>(br > 3.0f ? 2 : 1), COL_CYAN);
    }

  // --- PING-PONG SLIDERS (3 Vertical Touchscreen Tracks, Zones 1..5) ---
  } else if (d.stage == StageId::SLIDERS) {
    canvas.fillSprite(0x0021);
    canvas.setTextDatum(MC_DATUM);
    canvas.setTextColor(COL_CYAN);
    canvas.setTextSize(1.8);
    canvas.drawString("BRAKE INTERLOCK", 160, 18);

    constexpr int TOTAL_W = SLIDER_TRACK_W * 3;
    constexpr int GAP = (320 - TOTAL_W) / 4;
    constexpr int TRACK_H = SLIDER_BOT_Y - SLIDER_TOP_Y;
    constexpr int ZONE_H = TRACK_H / SLIDER_ZONES;
    static constexpr const char* T_LABELS[3] = { "RED", "YEL", "BLU" };
    static constexpr uint16_t T_COLS[3] = { COL_RED, COL_YELLOW, COL_CYAN };

    for (int t = 0; t < 3; ++t) {
      const int rx = GAP + t * (SLIDER_TRACK_W + GAP);
      const bool locked = d.sliderLocked[t];
      const uint8_t cIdx = d.sliderBtnColor[t] % 3;
      uint16_t edgeCol = locked ? COL_GREEN : T_COLS[cIdx];
      if (d.sliderFlashMs[t] > 0) {
        edgeCol = (d.sliderFlashType[t] == 1) ? COL_GREEN : COL_RED;
      }

      // Column header RED / YEL / BLU (shuffled per bomb to match physical Simon buttons!)
      canvas.setTextColor(locked ? COL_GREEN : T_COLS[cIdx]);
      canvas.setTextSize(1.8);
      canvas.drawString(T_LABELS[cIdx], rx + SLIDER_TRACK_W / 2, 34);

      // Track body & 5 numbered zones (shifted per track on TUTORIAL/NORMAL so exact digit appears!)
      canvas.fillRect(rx, SLIDER_TOP_Y, SLIDER_TRACK_W, TRACK_H, COL_DARKBOX);
      for (int z = 0; z < SLIDER_ZONES; ++z) {
        const int zy = SLIDER_TOP_Y + z * ZONE_H;
        if (z > 0) canvas.drawFastHLine(rx, zy, SLIDER_TRACK_W, 0x2145);
        char zb[4];
        std::snprintf(zb, sizeof(zb), "%d", static_cast<int>(d.sliderZoneBase[t]) + z);
        canvas.setTextColor(locked ? COL_GREEN : COL_SLATE);
        canvas.setTextSize(1.5);
        canvas.drawString(zb, rx + SLIDER_TRACK_W / 2, zy + ZONE_H / 2);
      }
      canvas.drawRect(rx, SLIDER_TOP_Y, SLIDER_TRACK_W, TRACK_H, edgeCol);

      // Moving / locked marker bar
      constexpr int MARKER_HALF = 5;
      const float travel = static_cast<float>(TRACK_H - MARKER_HALF * 2);
      const int my = SLIDER_TOP_Y + MARKER_HALF + static_cast<int>(d.sliderPosNorm[t] * travel);
      const uint16_t mCol = locked ? COL_GREEN : ((d.sliderFlashMs[t] > 0 && d.sliderFlashType[t] == 2) ? COL_RED : T_COLS[cIdx]);
      canvas.fillRect(rx + 3, my - MARKER_HALF, SLIDER_TRACK_W - 6, MARKER_HALF * 2, mCol);
      canvas.drawRect(rx + 3, my - MARKER_HALF, SLIDER_TRACK_W - 6, MARKER_HALF * 2, COL_WHITE);
    }

  // --- EGYPTIAN HIEROGLYPH SIMON (2x2 Touchscreen Grid) ---
  } else if (d.stage == StageId::HIERO_SIMON) {
    canvas.fillSprite(0x0021);
    canvas.setTextDatum(MC_DATUM);
    canvas.setTextColor(COL_AMBER);
    canvas.setTextSize(1.6);
    char hdr[32];
    std::snprintf(hdr, sizeof(hdr), "CARTOUCHE %s", HIERO_SETS[d.hieroSetId % 3].name);
    canvas.drawString(hdr, 120, 18);

    // Stage progress dots top-right
    for (uint8_t r = 1; r <= d.hieroMaxStage; ++r) {
      uint16_t pc = (r < d.hieroStage) ? COL_GREEN : ((r == d.hieroStage) ? COL_WHITE : COL_SLATE);
      canvas.fillCircle(216 + r * 14, 18, 4, pc);
    }

    // 2x2 large touch tiles (146 x 92 px each)
    constexpr int padX = 10, padY = 38, gapX = 8, gapY = 8;
    constexpr int tileW = 146, tileH = 92;
    for (int t = 0; t < 4; ++t) {
      const int row = t / 2, col = t % 2;
      const int tx = padX + col * (tileW + gapX);
      const int ty = padY + row * (tileH + gapY);
      const bool lit = (d.hieroLitTile == t);
      uint16_t bgCol = COL_DARKBOX;
      uint16_t fgCol = COL_AMBER;
      uint16_t brCol = COL_SLATE;
      if (lit) {
        if (d.hieroLitMode == 1)      { bgCol = 0x0360; fgCol = COL_WHITE; brCol = COL_GREEN; }
        else if (d.hieroLitMode == 2) { bgCol = 0x5800; fgCol = COL_WHITE; brCol = COL_RED;   }
        else                          { bgCol = 0x4A20; fgCol = COL_YELLOW; brCol = COL_YELLOW; }
      }
      canvas.fillRoundRect(tx, ty, tileW, tileH, 8, bgCol);
      canvas.drawRoundRect(tx, ty, tileW, tileH, 8, brCol);
      const uint8_t gid = d.hieroTileGlyph[t] % 12;
      canvas.drawBitmap(tx + (tileW - HIERO_BMP_W) / 2, ty + (tileH - HIERO_BMP_H) / 2,
                        HIERO_BMPS[gid], HIERO_BMP_W, HIERO_BMP_H, fgCol);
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
    // Shaded ~1 cm upper corner triangles (bit 0 = UL swap word<->Color, bit 1 = UR mirror slots)
    if (d.stroopCornerMask & 0x01u) {
      canvas.fillTriangle(18, 20, 18 + 42, 20, 18, 20 + 42, COL_SLATE);
    }
    if (d.stroopCornerMask & 0x02u) {
      canvas.fillTriangle(284, 20, 284 - 42, 20, 284, 20 + 42, COL_SLATE);
    }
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

  // --- OPTIONAL STAGE: SHORTWAVE NUMBERS STATION TUNER ---
  } else if (d.stage == StageId::VOICE_PIN) {
    drawGrid(COL_GRID_B);
    canvas.fillRect(14, 12, 292, 100, COL_DARKBOX);
    canvas.drawRect(14, 12, 292, 100, d.voiceLocked ? COL_GREEN : COL_CYAN);

    // Top Shortwave Frequency Readout (4.10 .. 8.70 MHz) + Lock Badge
    char freqBuf[20];
    const int mhz100 = 410 + static_cast<int>(d.voiceTunedChan) * 20;
    std::snprintf(freqBuf, sizeof(freqBuf), "%d.%02d MHz", mhz100 / 100, mhz100 % 100);
    canvas.setTextDatum(ML_DATUM);
    canvas.setTextColor(d.voiceLocked ? COL_GREEN : COL_YELLOW);
    canvas.setTextSize(2.2);
    canvas.drawString(freqBuf, 24, 30);

    canvas.setTextDatum(MR_DATUM);
    canvas.setTextColor(d.voiceLocked ? COL_GREEN : COL_AMBER);
    canvas.setTextSize(1.5);
    canvas.drawString(d.voiceLocked ? "CARRIER LOCK" : "TUNE DIAL", 296, 30);

    // S-Meter Signal Bar (10 segments)
    const int segs = static_cast<int>(d.voiceSignal * 10.0f + 0.4f);
    for (int s = 0; s < 10; ++s) {
      uint16_t sc = (s < segs)
        ? (s >= 8 ? COL_GREEN : (s >= 4 ? COL_YELLOW : COL_AMBER))
        : COL_SLATE;
      canvas.fillRect(24 + s * 27, 46, 22, 8, sc);
    }

    // Live Shortwave Receiver Waveform (jagged static off-station -> voice wave on lock)
    int prevX = 22, prevY = 82;
    const uint16_t wfCol = d.voiceLocked ? (d.voiceSpeaking ? COL_GREEN : COL_CYAN) : COL_AMBER;
    for (int x = 22; x <= 298; x += 6) {
      float ph = static_cast<float>(d.elapsedMs) * 0.025f + static_cast<float>(x) * 0.14f;
      float noise = std::sin(ph * 3.7f) * std::cos(ph * 7.3f);
      float voice = std::sin(ph) * (d.voiceSpeaking ? 19.0f : 4.0f);
      float amp = d.voiceLocked ? (voice + noise * 3.5f) : (noise * (14.0f - d.voiceSignal * 5.0f));
      int iy = 82 + static_cast<int>(amp);
      if (x > 22) canvas.drawLine(prevX, prevY, x, iy, wfCol);
      prevX = x; prevY = iy;
    }

    // 4-Digit Override PIN Slots
    for (int i = 0; i < 4; ++i) {
      int bx = 26 + i * 70;
      int by = 126;
      bool filled = i < d.voiceEnteredLen;
      canvas.fillRect(bx, by, 58, 72, COL_DARKBOX);
      canvas.drawRect(bx, by, 58, 72, filled ? COL_GREEN : COL_CYAN);
      canvas.drawRect(bx + 1, by + 1, 56, 70, filled ? COL_GREEN : COL_CYAN);
      char ch[2] = { filled ? d.voiceEntered[i] : '_', '\0' };
      canvas.setTextDatum(MC_DATUM);
      canvas.setTextColor(filled ? COL_WHITE : COL_SLATE);
      canvas.setTextSize(4);
      canvas.drawString(ch, bx + 29, by + 38);
    }

    canvas.setTextDatum(MC_DATUM);
    canvas.setTextColor(COL_SLATE);
    canvas.setTextSize(1.5);
    canvas.drawString("[*] CLEAR    [#] REPLAY", 160, 218);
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

void CoreS3Display::renderDiag(const DiagSnapshot& s) {
  if (!initialized) return;

  canvas.fillSprite(COL_BG);
  drawGrid(COL_GRID_B);

  // Header bar (Title + Page + Battery + FS)
  canvas.fillRect(0, 0, 320, 24, 0x0985);
  canvas.setTextDatum(ML_DATUM);
  canvas.setTextSize(1.4);
  canvas.setTextColor(COL_AMBER);
  canvas.drawString(s.diagPage == 0 ? "DIAG 1/2 STATUS" : "DIAG 2/2 TESTS", 8, 12);

  char hdrBuf[40];
  const char* chgStr = (s.batCharging == 1) ? "CHG" : ((s.batCharging == 0) ? "BAT" : "PWR");
  std::snprintf(hdrBuf, sizeof(hdrBuf), "%s %ld%% %.2fV %s",
    chgStr, static_cast<long>(s.batLevel), static_cast<float>(s.batVoltageMv) / 1000.0f,
    s.hasFs ? "FS" : (s.hasSd ? "SD" : "NOFS"));
  canvas.setTextDatum(MR_DATUM);
  canvas.setTextSize(1);
  const uint16_t batCol = (s.batCharging == 1) ? COL_CYAN
                        : (s.batLevel >= 30 ? COL_GREEN : (s.batLevel >= 15 ? COL_AMBER : COL_RED));
  canvas.setTextColor(batCol);
  canvas.drawString(hdrBuf, 312, 12);

  // =========================================================================
  // PAGE 2: DEDICATED 3x3 COMPONENT TOGGLE GRID (ZERO OVERLOADING!)
  // =========================================================================
  if (s.diagPage == 1) {
    struct GridBtn { const char* lbl; const char* sub; bool isToggle; bool on; };
    const GridBtn grid[9] = {
      { "CLK 12:34", s.togClock   ? "ON" : "OFF", true,  s.togClock },
      { "RING 24",   s.togRing    ? "SWEEP" : "OFF", true, s.togRing },
      { "LED 15",    s.togLed15   ? "CHASE" : "OFF", true, s.togLed15 },
      { "MORSE LED", s.togMorse   ? "ON" : "OFF", true,  s.togMorse },
      { "BTN LEDS",  s.togBtnLeds ? "ON" : "OFF", true,  s.togBtnLeds },
      { "OLED",      s.togOled    ? "ON" : "OFF", true,  s.togOled },
      { "HAPTIC",    s.togHaptic  ? "ON" : "OFF", true,  s.togHaptic },
      { "NATO WAV",  "TAP",                       false, false },
      { "C6 I2C",    "TEST",                      false, false }
    };

    canvas.setTextDatum(MC_DATUM);
    for (int idx = 0; idx < 9; ++idx) {
      const int r = idx / 3;
      const int c = idx % 3;
      const int bx = 7 + c * 104;
      const int by = 29 + r * 49;
      const int bw = 98;
      const int bh = 44;

      const uint16_t fill = grid[idx].isToggle
        ? (grid[idx].on ? 0x03A0 : COL_DARKBOX)
        : 0x0985;
      const uint16_t bdr = grid[idx].isToggle
        ? (grid[idx].on ? COL_GREEN : COL_SLATE)
        : COL_CYAN;

      canvas.fillRect(bx, by, bw, bh, fill);
      canvas.drawRect(bx, by, bw, bh, bdr);
      if (grid[idx].on) canvas.drawRect(bx + 1, by + 1, bw - 2, bh - 2, COL_GREEN);

      canvas.setTextSize(1.25);
      canvas.setTextColor(COL_WHITE);
      canvas.drawString(grid[idx].lbl, bx + bw / 2, by + 15);
      canvas.setTextSize(1.0);
      canvas.setTextColor(grid[idx].on ? COL_GREEN : (grid[idx].isToggle ? COL_SLATE : COL_AMBER));
      canvas.drawString(grid[idx].sub, bx + bw / 2, by + 32);
    }

    // Status line above bottom nav
    canvas.setTextDatum(MC_DATUM);
    canvas.setTextSize(1);
    canvas.setTextColor(COL_WHITE);
    canvas.drawString(s.statusMsg, 160, 183);

    // Bottom 3 navigation buttons: < STATUS | ALL OFF | EXIT
    struct NavBtn { const char* lbl; uint16_t fill; uint16_t bdr; };
    const NavBtn nav[3] = {
      { "< STATUS", 0x0985, COL_CYAN },
      { "ALL OFF",  0x3800, COL_AMBER },
      { "EXIT",     0x18C3, COL_WHITE }
    };
    canvas.setTextSize(1.4);
    for (int i = 0; i < 3; ++i) {
      const int bx = 7 + i * 104;
      canvas.fillRect(bx, 194, 98, 40, nav[i].fill);
      canvas.drawRect(bx, 194, 98, 40, nav[i].bdr);
      canvas.setTextColor(COL_WHITE);
      canvas.drawString(nav[i].lbl, bx + 49, 214);
    }
    canvas.pushSprite(0, 0);
    return;
  }

  // =========================================================================
  // PAGE 1: LIVE SENSORS & I2C BUS STATUS
  // =========================================================================
  struct Pill { const char* lbl; bool ok; };
  const Pill i2cPills[4] = {
    { "OLED 3C", s.hasOled },
    { "C6 30",   s.hasC6Io },
    { "BTN 45",  s.hasExtIo2 },
    { "HAP 5A",  s.hasDrv }
  };
  canvas.setTextDatum(MC_DATUM);
  canvas.setTextSize(1);
  for (int i = 0; i < 4; ++i) {
    const int bx = 8 + i * 78;
    const uint16_t fill = i2cPills[i].ok ? 0x0320 : 0x3800;
    const uint16_t bdr  = i2cPills[i].ok ? COL_GREEN : COL_RED;
    canvas.fillRect(bx, 28, 72, 22, fill);
    canvas.drawRect(bx, 28, 72, 22, bdr);
    canvas.setTextColor(i2cPills[i].ok ? COL_WHITE : 0xFBEF);
    canvas.drawString(i2cPills[i].lbl, bx + 36, 39);
  }

  // Row 2: Reed Switch (C6 G18) + 12-Key Keypad (C6 G20)
  char buf[48];
  canvas.fillRect(8, 54, 148, 28, s.lidClosed ? 0x0320 : COL_DARKBOX);
  canvas.drawRect(8, 54, 148, 28, s.lidClosed ? COL_GREEN : COL_SLATE);
  canvas.setTextDatum(ML_DATUM);
  canvas.setTextColor(COL_SLATE);
  canvas.drawString("REED (C6 G18)", 14, 63);
  canvas.setTextColor(s.lidClosed ? COL_GREEN : COL_AMBER);
  canvas.drawString(s.lidClosed ? "CLOSED (MAG)" : "OPEN", 14, 74);

  canvas.fillRect(164, 54, 148, 28, COL_DARKBOX);
  canvas.drawRect(164, 54, 148, 28, s.lastKey ? COL_CYAN : COL_SLATE);
  canvas.setTextColor(COL_SLATE);
  canvas.drawString("KEYPAD (C6 G20)", 170, 63);
  if (s.lastKey) {
    std::snprintf(buf, sizeof(buf), "KEY '%c' (0x%02X)", s.lastKey, s.lastKeyHex);
    canvas.setTextColor(COL_CYAN);
  } else {
    std::snprintf(buf, sizeof(buf), "NONE (0x%02X)", s.lastKeyHex);
    canvas.setTextColor(COL_SLATE);
  }
  canvas.drawString(buf, 170, 74);

  // Row 3: Encoder + 24-Ring / 15-LED status
  canvas.fillRect(8, 86, 148, 28, COL_DARKBOX);
  canvas.drawRect(8, 86, 148, 28, s.hasC6Io ? COL_CYAN : COL_SLATE);
  canvas.setTextColor(COL_SLATE);
  canvas.drawString("ENC (C6 PCNT)", 14, 95);
  std::snprintf(buf, sizeof(buf), "CNT:%ld AB:%u%u",
    static_cast<long>(s.encCount),
    static_cast<unsigned>((s.encRawAB >> 1) & 1),
    static_cast<unsigned>(s.encRawAB & 1));
  canvas.setTextColor(COL_WHITE);
  canvas.drawString(buf, 14, 106);

  canvas.fillRect(164, 86, 148, 28, COL_DARKBOX);
  canvas.drawRect(164, 86, 148, 28, COL_SLATE);
  canvas.setTextColor(COL_SLATE);
  std::snprintf(buf, sizeof(buf), "LED15:%s", s.ledLabel);
  canvas.drawString(buf, 170, 95);
  std::snprintf(buf, sizeof(buf), "RING:%s", s.ringLabel);
  canvas.setTextColor(COL_YELLOW);
  canvas.drawString(buf, 170, 106);

  // Row 4: Simon R / Y / B + Morse TX Buttons (EXT.IO2 0x45)
  const char* btnLbls[4] = { "SIM R", "SIM Y", "SIM B", "TX KEY" };
  const uint16_t btnCols[4] = { COL_RED, COL_YELLOW, COL_CYAN, COL_WHITE };
  canvas.setTextDatum(MC_DATUM);
  for (int i = 0; i < 4; ++i) {
    const int bx = 8 + i * 78;
    const bool dn = s.btnDown[i];
    canvas.fillRect(bx, 118, 72, 22, dn ? btnCols[i] : COL_DARKBOX);
    canvas.drawRect(bx, 118, 72, 22, dn ? COL_WHITE : btnCols[i]);
    canvas.setTextColor(dn ? 0x0000 : btnCols[i]);
    canvas.drawString(btnLbls[i], bx + 36, 129);
  }

  // Row 5: BMI270 Gyro & Tilt (Nitroglycerine Calibration)
  const uint16_t imuCol = (s.omegaDegS > 36.0f) ? COL_RED
                        : (s.omegaDegS > 18.0f) ? COL_AMBER : COL_GREEN;
  canvas.fillRect(8, 144, 304, 36, COL_DARKBOX);
  canvas.drawRect(8, 144, 304, 36, imuCol);
  canvas.setTextDatum(ML_DATUM);
  canvas.setTextColor(imuCol);
  canvas.setTextSize(1.5);
  std::snprintf(buf, sizeof(buf), "GYRO:%5.1f d/s", s.omegaDegS);
  canvas.drawString(buf, 14, 156);
  canvas.setTextDatum(MR_DATUM);
  canvas.setTextColor(COL_CYAN);
  std::snprintf(buf, sizeof(buf), "TILT:%5.1f", s.tiltDeg);
  canvas.drawString(buf, 306, 156);
  canvas.setTextDatum(ML_DATUM);
  canvas.setTextSize(1);
  canvas.setTextColor(COL_SLATE);
  std::snprintf(buf, sizeof(buf), "PEAK:%5.1f d/s", s.peakOmegaDegS);
  canvas.drawString(buf, 14, 172);
  canvas.setTextDatum(MR_DATUM);
  canvas.setTextColor(COL_WHITE);
  canvas.drawString(s.statusMsg, 306, 172);

  // Row 6: 4 Clean Bottom Buttons: SCAN | CAL | TESTS > | EXIT
  struct TouchBtn { const char* lbl; uint16_t fill; uint16_t bdr; };
  const TouchBtn tBtns[4] = {
    { "SCAN",    0x0985, COL_CYAN },
    { "CAL",     0x0985, COL_GREEN },
    { "TESTS >", 0x2104, COL_AMBER },
    { "EXIT",    0x18C3, COL_WHITE }
  };
  canvas.setTextDatum(MC_DATUM);
  canvas.setTextSize(1.35);
  for (int i = 0; i < 4; ++i) {
    const int bx = 7 + i * 78;
    canvas.fillRect(bx, 188, 72, 46, tBtns[i].fill);
    canvas.drawRect(bx, 188, 72, 46, tBtns[i].bdr);
    canvas.drawRect(bx + 1, 189, 70, 44, tBtns[i].bdr);
    canvas.setTextColor(COL_WHITE);
    canvas.drawString(tBtns[i].lbl, bx + 36, 211);
  }

  canvas.pushSprite(0, 0);
}

} // namespace bomb
