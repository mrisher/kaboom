// ============================================================================
// firmware/cores3/src/hal/cam_diag.cpp
// Standalone GC0308 Live Camera & Retinal Scan Diagnostic (CAMDIAG)
//
// Uses a fast pure-C++ YCbCr skin-cluster + bilateral dark-eye-pair detector
// on an 80x60 downsampled grid (<1 ms/frame, full ~13 FPS on Arduino-ESP32,
// zero missing esp-dl kernels and zero extra flash).
// ============================================================================
#include "cam_diag.h"
#include <M5Unified.h>
#include <LittleFS.h>
#include <esp_camera.h>
#include <esp_heap_caps.h>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace bomb {

namespace {

constexpr uint8_t  AW9523_ADDR      = 0x58;
constexpr uint8_t  AW9523_REG_OUT1  = 0x03;
constexpr uint8_t  AW9523_REG_CFG1  = 0x05;
constexpr uint8_t  CAM_RST_BIT      = 0x01; // P1_0 on M5Stack CoreS3 AW9523

constexpr int      SCREEN_W         = 320;
constexpr int      SCREEN_H         = 240;
constexpr int      GRID_W           = 80;
constexpr int      GRID_H           = 60;
constexpr int      GRID_STEP        = 4;

constexpr int      RETICLE_CX       = 160;
constexpr int      RETICLE_CY       = 112;
constexpr int      RETICLE_R        = 54;
constexpr int      RETICLE_LOCK_R   = 78; // Generous acceptance radius (camera sits above LCD)
constexpr uint32_t SCAN_HOLD_MS     = 3000;
constexpr uint32_t AUTH_DISPLAY_MS  = 1900;
constexpr uint32_t BYPASS_SHOW_MS   = 10000;
constexpr uint32_t BYPASS_HOLD_MS   = 1500;

M5Canvas s_canvas(&M5.Display);
bool s_canvasReady = false;
uint8_t* s_authWavBuf = nullptr;
size_t s_authWavLen = 0;

void loadAuthWavOnce() {
  if (s_authWavBuf) return;
  if (!LittleFS.exists("/nato/authorized.wav")) return;
  File f = LittleFS.open("/nato/authorized.wav", FILE_READ);
  if (!f) return;
  const size_t sz = f.size();
  if (sz > 44 && sz <= 96000) {
    uint8_t* buf = reinterpret_cast<uint8_t*>(malloc(sz));
    if (buf && f.read(buf, sz) == sz) {
      s_authWavBuf = buf;
      s_authWavLen = sz;
    } else {
      free(buf);
    }
  }
  f.close();
}

void playAuthorizedAudio() {
  loadAuthWavOnce();
  if (s_authWavBuf && s_authWavLen > 44) {
    M5.Speaker.setChannelVolume(0, 220);
    M5.Speaker.playWav(s_authWavBuf, s_authWavLen, 1, 0, true);
  } else {
    M5.Speaker.tone(1320, 120);
    delay(80);
    M5.Speaker.tone(1760, 220);
  }
}

void drawTextPill(M5Canvas& cv, int cx, int cy, const char* text, uint16_t fg, uint16_t bg, uint16_t border, float textSize = 1.0f) {
  cv.setTextDatum(MC_DATUM);
  cv.setTextSize(textSize);
  const int tw = cv.textWidth(text);
  const int th = static_cast<int>(10 * textSize);
  const int pw = tw + 16;
  const int ph = th + 10;
  cv.fillRoundRect(cx - pw / 2, cy - ph / 2, pw, ph, 5, bg);
  cv.drawRoundRect(cx - pw / 2, cy - ph / 2, pw, ph, 5, border);
  cv.setTextColor(fg);
  cv.drawString(text, cx, cy + 1);
}

uint8_t s_luma[GRID_W * GRID_H];
uint8_t s_skin[GRID_W * GRID_H];
uint8_t s_rowSkin[GRID_H];
uint8_t s_colSkin[GRID_W];

inline void decodeRgb565(uint16_t raw, bool isSwapped, uint8_t& r, uint8_t& g, uint8_t& b) {
  // CoreS3 GC0308 RGB565 buffer is big-endian; swap when not already swapped.
  const uint16_t p = isSwapped ? raw : static_cast<uint16_t>((raw >> 8) | (raw << 8));
  r = static_cast<uint8_t>(((p >> 11) & 0x1F) * 255u / 31u);
  g = static_cast<uint8_t>(((p >> 5) & 0x3F) * 255u / 63u);
  b = static_cast<uint8_t>((p & 0x1F) * 255u / 31u);
}

inline uint8_t rgb565Luma(uint16_t raw, bool isSwapped) {
  uint8_t r, g, b;
  decodeRgb565(raw, isSwapped, r, g, b);
  return static_cast<uint8_t>((r * 77u + g * 150u + b * 29u) >> 8);
}

void drawArcProgress(M5Canvas& cv, int cx, int cy, int rOuter, int rInner, float frac, uint16_t color) {
  if (frac <= 0.0f) return;
  if (frac > 1.0f) frac = 1.0f;
  const float endDeg = -90.0f + frac * 360.0f;
  cv.fillArc(cx, cy, rOuter, rInner, -90.0f, endDeg, color);
}

} // namespace

void CamDiag::powerOnCamera() {
  M5.Power.Axp2101.setALDO3(3300);

  uint8_t cfg1 = M5.In_I2C.readRegister8(AW9523_ADDR, AW9523_REG_CFG1, 400000);
  cfg1 &= static_cast<uint8_t>(~CAM_RST_BIT);
  M5.In_I2C.writeRegister8(AW9523_ADDR, AW9523_REG_CFG1, cfg1, 400000);

  uint8_t out1 = M5.In_I2C.readRegister8(AW9523_ADDR, AW9523_REG_OUT1, 400000);
  out1 &= static_cast<uint8_t>(~CAM_RST_BIT);
  M5.In_I2C.writeRegister8(AW9523_ADDR, AW9523_REG_OUT1, out1, 400000);
  delay(12);
  out1 |= CAM_RST_BIT;
  M5.In_I2C.writeRegister8(AW9523_ADDR, AW9523_REG_OUT1, out1, 400000);
  delay(25);
}

bool CamDiag::begin() {
  if (active) end();

  active = true;
  camOk = false;
  mirrorApplied = false;
  forceScan = false;
  authorized = false;
  prevTouch = false;
  holdMs = 0;
  authHoldMs = 0;
  elapsedMs = 0;
  bypassHoldMs = 0;
  lastBeepMs = 0;
  fpsWindowMs = 0;
  fpsFrames = 0;
  fps = 0.0f;
  sweepY = 0;
  centerLuma = 0;
  contrastScore = 0;
  inferUs = 0;
  hasFace = false;
  hasEyes = false;
  faceCount = 0;
  errMsg[0] = '\0';

  if (!s_canvasReady) {
    s_canvas.setColorDepth(16);
    s_canvas.setPsram(true);
    s_canvasReady = s_canvas.createSprite(SCREEN_W, SCREEN_H) != nullptr;
  }

  powerOnCamera();

  camera_config_t cfg = {};
  cfg.pin_pwdn       = -1;
  cfg.pin_reset      = -1;
  cfg.pin_xclk       = -1;
  cfg.pin_sccb_sda   = -1;
  cfg.pin_sccb_scl   = -1;
  cfg.pin_d7         = 47;
  cfg.pin_d6         = 48;
  cfg.pin_d5         = 16;
  cfg.pin_d4         = 15;
  cfg.pin_d3         = 42;
  cfg.pin_d2         = 41;
  cfg.pin_d1         = 40;
  cfg.pin_d0         = 39;
  cfg.pin_vsync      = 46;
  cfg.pin_href       = 38;
  cfg.pin_pclk       = 45;
  cfg.xclk_freq_hz   = 20000000;
  cfg.ledc_timer     = LEDC_TIMER_0;
  cfg.ledc_channel   = LEDC_CHANNEL_0;
  cfg.pixel_format   = PIXFORMAT_RGB565;
  cfg.frame_size     = FRAMESIZE_QVGA;
  cfg.jpeg_quality   = 0;
  cfg.fb_count       = 3;
  cfg.fb_location    = CAMERA_FB_IN_PSRAM;
  cfg.grab_mode      = CAMERA_GRAB_WHEN_EMPTY;
  cfg.sccb_i2c_port  = static_cast<int>(M5.In_I2C.getPort());

  const esp_err_t err = esp_camera_init(&cfg);
  if (err != ESP_OK) {
    std::snprintf(errMsg, sizeof(errMsg), "esp_camera_init failed: 0x%X", static_cast<unsigned>(err));
    Serial.printf("[CAMDIAG] ERROR: %s\n", errMsg);
    M5.Display.fillScreen(0x2000);
    M5.Display.setTextDatum(MC_DATUM);
    M5.Display.setTextColor(0xF800);
    M5.Display.setTextSize(1.8);
    M5.Display.drawString("CAM INIT FAILED", 160, 96);
    M5.Display.setTextColor(0xFFFF);
    M5.Display.setTextSize(1.2);
    M5.Display.drawString(errMsg, 160, 126);
    M5.Display.setTextColor(0xFFE0);
    M5.Display.drawString("TAP SCREEN OR TYPE EXIT", 160, 170);
    return false;
  }

  sensor_t* s = esp_camera_sensor_get();
  if (s) {
    s->set_hmirror(s, mirrorX ? 1 : 0);
    s->set_vflip(s, 0);
    s->set_brightness(s, 1);
    s->set_contrast(s, 1);
  }

  camOk = true;
  prevSpeakerVol = M5.Speaker.getVolume();
  M5.Speaker.setVolume(introMode ? 185 : 70); // Louder for game unlock voice, gentle for bench diag
  loadAuthWavOnce();

  const size_t psramFreeKb = heap_caps_get_free_size(MALLOC_CAP_SPIRAM) / 1024u;
  Serial.printf("[CAMDIAG] GC0308 + YCbCr face/eye tracker ready (320x240, swap=%d, vol=70, PSRAM=%u KB)\n",
    swapBytes ? 1 : 0, static_cast<unsigned>(psramFreeKb));
  Serial.println("[CAMDIAG] Commands: M=mirror | B=swap bytes | S=test scan | EXIT=leave");
  M5.Speaker.tone(980, 45);
  return true;
}

void CamDiag::end() {
  M5.Speaker.setVolume(prevSpeakerVol);
  if (camOk) {
    esp_camera_deinit();
    camOk = false;
  }
  if (s_canvasReady) {
    s_canvas.deleteSprite();
    s_canvasReady = false;
  }
  active = false;
  forceScan = false;
  authorized = false;
  holdMs = 0;
  hasFace = false;
  hasEyes = false;
  faceCount = 0;
  Serial.println("[CAMDIAG] Stopped & camera released.");
}

void CamDiag::toggleMirror() {
  mirrorX = !mirrorX;
  if (camOk) {
    sensor_t* s = esp_camera_sensor_get();
    if (s) s->set_hmirror(s, mirrorX ? 1 : 0);
  }
  Serial.printf("[CAMDIAG] Horizontal mirror -> %s\n", mirrorX ? "ON" : "OFF");
}

void CamDiag::toggleSwapBytes() {
  swapBytes = !swapBytes;
  Serial.printf("[CAMDIAG] RGB565 swapBytes -> %s\n", swapBytes ? "ON" : "OFF");
}

void CamDiag::triggerForceScan() {
  forceScan = !forceScan;
  authorized = false;
  authHoldMs = 0;
  if (forceScan) {
    Serial.println("[CAMDIAG] Force scan ON (simulating locked iris for 3s).");
  } else {
    holdMs = 0;
    Serial.println("[CAMDIAG] Force scan OFF (back to eye-pair tracking).");
  }
}

void CamDiag::analyzeReticle(const uint16_t* pixels, int w, int h, uint8_t& outLuma, uint8_t& outContrast) {
  uint32_t sum = 0, cnt = 0;
  uint8_t minL = 255, maxL = 0;
  const int x0 = max(0, RETICLE_CX - 32);
  const int x1 = min(w - 1, RETICLE_CX + 32);
  const int y0 = max(0, RETICLE_CY - 32);
  const int y1 = min(h - 1, RETICLE_CY + 32);
  for (int y = y0; y <= y1; y += 8) {
    for (int x = x0; x <= x1; x += 8) {
      const uint8_t l = rgb565Luma(pixels[y * w + x], swapBytes);
      sum += l;
      cnt++;
      if (l < minL) minL = l;
      if (l > maxL) maxL = l;
    }
  }
  outLuma = cnt ? static_cast<uint8_t>(sum / cnt) : 0;
  outContrast = static_cast<uint8_t>(constrain((int(maxL) - int(minL)) / 2, 0, 100));
}

void CamDiag::detectFaceAndEyes(const uint16_t* pixels, int w, int h, bool isSwapped) {
  const uint32_t t0 = micros();
  std::memset(s_rowSkin, 0, sizeof(s_rowSkin));
  std::memset(s_colSkin, 0, sizeof(s_colSkin));

  // Ignore the top 20px HUD bar and bottom 36px button bar (y in [5..50] in grid coords)
  constexpr int gyMin = 5;
  constexpr int gyMax = 50;

  int totalSkin = 0;
  for (int gy = gyMin; gy <= gyMax; ++gy) {
    const int sy = gy * GRID_STEP + 2;
    if (sy >= h) break;
    for (int gx = 0; gx < GRID_W; ++gx) {
      const int sx = gx * GRID_STEP + 2;
      if (sx >= w) break;
      uint8_t r, g, b;
      decodeRgb565(pixels[sy * w + sx], isSwapped, r, g, b);

      // Fast integer BT.601 YCbCr
      const int y  = (77 * r + 150 * g + 29 * b) >> 8;
      const int cb = 128 + ((-43 * r - 85 * g + 128 * b) >> 8);
      const int cr = 128 + ((128 * r - 107 * g - 21 * b) >> 8);

      const int idx = gy * GRID_W + gx;
      s_luma[idx] = static_cast<uint8_t>(constrain(y, 0, 255));

      // Broad, lighting-tolerant skin-tone classifier
      const bool isSkin = (y >= 35 && y <= 240 && cb >= 77 && cb <= 129 && cr >= 132 && cr <= 178);
      s_skin[idx] = isSkin ? 1 : 0;
      if (isSkin) {
        s_rowSkin[gy]++;
        s_colSkin[gx]++;
        totalSkin++;
      }
    }
  }

  static uint32_t lastDbgMs = 0;
  const uint32_t nowMs = millis();
  const bool doDbg = (nowMs - lastDbgMs) >= 1000;
  if (doDbg) {
    lastDbgMs = nowMs;
    uint8_t cr0 = 0, cg0 = 0, cb0 = 0;
    decodeRgb565(pixels[(h / 2) * w + (w / 2)], isSwapped, cr0, cg0, cb0);
    const int cy  = (77 * cr0 + 150 * cg0 + 29 * cb0) >> 8;
    const int ccb = 128 + ((-43 * cr0 - 85 * cg0 + 128 * cb0) >> 8);
    const int ccr = 128 + ((128 * cr0 - 107 * cg0 - 21 * cb0) >> 8);
    Serial.printf("[CAMDBG] ctr RGB=(%u,%u,%u) YCbCr=(%d,%d,%d) skin=%d ",
      cr0, cg0, cb0, cy, ccb, ccr, totalSkin);
  }

  // Need enough skin pixels to be a real face (rejects empty rooms & small fingers)
  if (totalSkin < 140) {
    if (doDbg) Serial.println("-> TOO_FEW_SKIN");
    hasFace = false;
    hasEyes = false;
    faceCount = 0;
    inferUs = micros() - t0;
    return;
  }

  // Find densest contiguous horizontal & vertical span of skin (projection bounding box)
  int peakCol = 0;
  for (int gx = 0; gx < GRID_W; ++gx) peakCol = max(peakCol, int(s_colSkin[gx]));
  const int colThr = max(6, peakCol / 3);

  int bestX0 = 0, bestX1 = 0, bestXScore = 0;
  for (int gx = 0; gx < GRID_W; ++gx) {
    if (s_colSkin[gx] >= colThr) {
      int start = gx, score = 0;
      while (gx < GRID_W && s_colSkin[gx] >= colThr) {
        score += s_colSkin[gx];
        ++gx;
      }
      if (score > bestXScore) {
        bestXScore = score;
        bestX0 = start;
        bestX1 = gx - 1;
      }
    }
  }

  int peakRow = 0;
  for (int gy = gyMin; gy <= gyMax; ++gy) peakRow = max(peakRow, int(s_rowSkin[gy]));
  const int rowThr = max(6, peakRow / 3);

  int bestY0 = gyMin, bestY1 = gyMin, bestYScore = 0;
  for (int gy = gyMin; gy <= gyMax; ++gy) {
    if (s_rowSkin[gy] >= rowThr) {
      int start = gy, score = 0;
      while (gy <= gyMax && s_rowSkin[gy] >= rowThr) {
        score += s_rowSkin[gy];
        ++gy;
      }
      if (score > bestYScore) {
        bestYScore = score;
        bestY0 = start;
        bestY1 = gy - 1;
      }
    }
  }

  const int bw = bestX1 - bestX0 + 1;
  const int bh = bestY1 - bestY0 + 1;
  const float aspect = static_cast<float>(bw) / max(1, bh);

  // Measure skin fill ratio inside the box to reject walls/desks/flat beige backgrounds
  int boxSkin = 0;
  uint32_t skinLumaSum = 0;
  for (int gy = bestY0; gy <= bestY1; ++gy) {
    for (int gx = bestX0; gx <= bestX1; ++gx) {
      if (s_skin[gy * GRID_W + gx]) {
        boxSkin++;
        skinLumaSum += s_luma[gy * GRID_W + gx];
      }
    }
  }
  const float fillRatio = static_cast<float>(boxSkin) / max(1, bw * bh);
  const float skinAvgY = boxSkin ? static_cast<float>(skinLumaSum) / boxSkin : 0.0f;

  // Reject flat full-frame warm walls (fill >= 0.96) while allowing real faces & close-ups
  const bool boxValid = (bw >= 12 && bw <= 78 && bh >= 14 && bh <= 46 &&
                         aspect >= 0.45f && aspect <= 1.75f &&
                         fillRatio >= 0.30f && fillRatio < 0.96f);
  if (!boxValid) {
    if (doDbg) {
      Serial.printf("box=%dx%d asp=%.2f fill=%.2f -> BAD_BOX\n", bw, bh, aspect, fillRatio);
    }
    hasFace = false;
    hasEyes = false;
    faceCount = 0;
    inferUs = micros() - t0;
    return;
  }

  // Stage 2: Search upper half of face box for a bilateral dark eye pair
  const int eyeY0 = bestY0 + max(2, (bh * 18) / 100);
  const int eyeY1 = bestY0 + max(4, (bh * 56) / 100);
  const int midX  = (bestX0 + bestX1) / 2;
  const int leftMinX  = bestX0 + max(1, bw / 10);
  const int leftMaxX  = midX - max(1, bw / 12);
  const int rightMinX = midX + max(1, bw / 12);
  const int rightMaxX = bestX1 - max(1, bw / 10);

  int lxBest = -1, lyBest = -1, lScoreBest = 0;
  int rxBest = -1, ryBest = -1, rScoreBest = 0;

  auto scoreEyeCandidate = [&](int gx, int gy) -> int {
    const int idx = gy * GRID_W + gx;
    const int yCenter = s_luma[idx];
    // Eye pupil/iris/lash is noticeably darker than surrounding face skin (dim-room tuned)
    const int darkDiff = static_cast<int>(skinAvgY) - yCenter;
    if (darkDiff < 13) return 0;
    const int yAbove = (gy > bestY0) ? s_luma[(gy - 1) * GRID_W + gx] : yCenter;
    const int yBelow = (gy < bestY1) ? s_luma[(gy + 1) * GRID_W + gx] : yCenter;
    const int yLeft  = (gx > bestX0) ? s_luma[gy * GRID_W + (gx - 1)] : yCenter;
    const int yRight = (gx < bestX1) ? s_luma[gy * GRID_W + (gx + 1)] : yCenter;
    const int localContrast = ((yAbove + yBelow + yLeft + yRight) / 4) - yCenter;
    if (localContrast < 5) return 0;
    return darkDiff + localContrast * 2;
  };

  for (int gy = eyeY0; gy <= eyeY1; ++gy) {
    for (int gx = leftMinX; gx <= leftMaxX; ++gx) {
      const int sc = scoreEyeCandidate(gx, gy);
      if (sc > lScoreBest) {
        lScoreBest = sc;
        lxBest = gx;
        lyBest = gy;
      }
    }
    for (int gx = rightMinX; gx <= rightMaxX; ++gx) {
      const int sc = scoreEyeCandidate(gx, gy);
      if (sc > rScoreBest) {
        rScoreBest = sc;
        rxBest = gx;
        ryBest = gy;
      }
    }
  }

  // Require a valid horizontal eye pair inside the face box (midpoint tuning)
  bool eyesOk = false;
  if (lxBest >= 0 && rxBest >= 0 && lScoreBest >= 34 && rScoreBest >= 34) {
    const int sep = rxBest - lxBest;
    const int dy  = abs(ryBest - lyBest);
    if (sep >= max(2, bw / 6) && sep <= (bw * 5) / 6 && dy <= max(4, bw / 4)) {
      eyesOk = true;
    }
  }
  // Close-up iris fallback: if face fills most of frame, detect a single strong dark eye
  // near the center reticle surrounded by skin (handles dim lighting / one-sided shadows).
  const bool closeUpSkin = (bw >= 16 && fillRatio >= 0.65f && fillRatio < 0.96f && skinAvgY >= 48.0f);
  if (!eyesOk && closeUpSkin) {
    int cBestX = -1, cBestY = -1, cBestSc = 0;
    const int rcx = RETICLE_CX / GRID_STEP;
    const int rcy = RETICLE_CY / GRID_STEP;
    for (int gy = max(bestY0, rcy - 10); gy <= min(bestY1, rcy + 10); ++gy) {
      for (int gx = max(bestX0, rcx - 12); gx <= min(bestX1, rcx + 12); ++gx) {
        const int yC = s_luma[gy * GRID_W + gx];
        const int dip = static_cast<int>(skinAvgY) - yC;
        if (dip >= 48 && dip > cBestSc) {
          cBestSc = dip;
          cBestX = gx;
          cBestY = gy;
        }
      }
    }
    if (cBestX >= 0) {
      lxBest = rxBest = cBestX;
      lyBest = ryBest = cBestY;
      lScoreBest = rScoreBest = cBestSc;
      eyesOk = true;
    }
  }
  if (doDbg) {
    const int clx = lxBest * GRID_STEP + 2;
    const int cly = lyBest * GRID_STEP + 2;
    const int crx = rxBest * GRID_STEP + 2;
    const int cry = ryBest * GRID_STEP + 2;
    const bool inL = (lxBest >= 0) && ((clx - RETICLE_CX) * (clx - RETICLE_CX) + (cly - RETICLE_CY) * (cly - RETICLE_CY) <= RETICLE_LOCK_R * RETICLE_LOCK_R);
    const bool inR = (rxBest >= 0) && ((crx - RETICLE_CX) * (crx - RETICLE_CX) + (cry - RETICLE_CY) * (cry - RETICLE_CY) <= RETICLE_LOCK_R * RETICLE_LOCK_R);
    Serial.printf("box=%dx%d fill=%.2f skinY=%.0f lSc=%d rSc=%d eyes=%d eIn=%d\n",
      bw, bh, fillRatio, skinAvgY, lScoreBest, rScoreBest, eyesOk ? 1 : 0, (eyesOk && (inL || inR)) ? 1 : 0);
  }

  // Smooth box & eye coordinates in 320x240 image space
  const float nx0 = static_cast<float>(bestX0 * GRID_STEP);
  const float ny0 = static_cast<float>(bestY0 * GRID_STEP);
  const float nx1 = static_cast<float>((bestX1 + 1) * GRID_STEP);
  const float ny1 = static_cast<float>((bestY1 + 1) * GRID_STEP);

  if (!hasFace) {
    fx0 = nx0; fy0 = ny0; fx1 = nx1; fy1 = ny1;
  } else {
    fx0 += (nx0 - fx0) * 0.45f;
    fy0 += (ny0 - fy0) * 0.45f;
    fx1 += (nx1 - fx1) * 0.45f;
    fy1 += (ny1 - fy1) * 0.45f;
  }
  hasFace = true;
  faceCount = 1;

  if (eyesOk) {
    const float nlx = static_cast<float>(lxBest * GRID_STEP + 2);
    const float nly = static_cast<float>(lyBest * GRID_STEP + 2);
    const float nrx = static_cast<float>(rxBest * GRID_STEP + 2);
    const float nry = static_cast<float>(ryBest * GRID_STEP + 2);
    if (!hasEyes) {
      elx = nlx; ely = nly; erx = nrx; ery = nry;
    } else {
      elx += (nlx - elx) * 0.45f;
      ely += (nly - ely) * 0.45f;
      erx += (nrx - erx) * 0.45f;
      ery += (nry - ery) * 0.45f;
    }
    hasEyes = true;
  } else {
    hasEyes = false;
  }

  inferUs = micros() - t0;
}

bool CamDiag::tick(uint32_t dtMs) {
  if (!active) return false;

  M5.update();
  const auto td = M5.Touch.getDetail();
  const bool touched = td.isPressed();
  if (!introMode) {
    if (touched && !prevTouch) {
      if (!camOk) {
        prevTouch = touched;
        end();
        return true;
      }
      if (td.y >= 202) {
        if (td.x < 80) {
          toggleMirror();
          M5.Speaker.tone(880, 30);
        } else if (td.x < 160) {
          toggleSwapBytes();
          M5.Speaker.tone(960, 30);
        } else if (td.x < 240) {
          triggerForceScan();
          M5.Speaker.tone(1040, 35);
        } else {
          M5.Speaker.tone(660, 40);
          prevTouch = touched;
          end();
          return true;
        }
      }
    }
  } else if (elapsedMs >= BYPASS_SHOW_MS && !authorized && touched && td.y >= 198) {
    bypassHoldMs = min(BYPASS_HOLD_MS, bypassHoldMs + dtMs);
    if (bypassHoldMs >= BYPASS_HOLD_MS) {
      authorized = true;
      authHoldMs = 0;
      playAuthorizedAudio();
      Serial.println("[RETINA] Bypassed via dark-room hold button.");
    }
  } else {
    bypassHoldMs = (bypassHoldMs > dtMs * 2) ? (bypassHoldMs - dtMs * 2) : 0;
  }
  prevTouch = touched;
  elapsedMs += dtMs;

  if (!camOk) return false;

  camera_fb_t* fb = esp_camera_fb_get();
  if (!fb) return false;
  if (fb->len < static_cast<size_t>(fb->width * fb->height * 2)) {
    esp_camera_fb_return(fb);
    return false;
  }

  if (!mirrorApplied) {
    mirrorApplied = true;
    sensor_t* s = esp_camera_sensor_get();
    if (s) s->set_hmirror(s, mirrorX ? 1 : 0);
  }

  const uint16_t* pixels = reinterpret_cast<const uint16_t*>(fb->buf);
  const int fbW = fb->width;
  const int fbH = fb->height;
  analyzeReticle(pixels, fbW, fbH, centerLuma, contrastScore);
  detectFaceAndEyes(pixels, fbW, fbH, swapBytes);

  // Copy raw frame into sprite immediately and release DMA buffer to prevent FB-OVF
  if (s_canvasReady) {
    s_canvas.setSwapBytes(swapBytes);
    s_canvas.pushImage(0, 0, fbW, fbH, pixels);
    s_canvas.setSwapBytes(false);
    esp_camera_fb_return(fb);
    fb = nullptr;
  }

  bool eyeInReticle = false;
  if (hasEyes) {
    const float dlx = elx - RETICLE_CX;
    const float dly = ely - RETICLE_CY;
    const float drx = erx - RETICLE_CX;
    const float dry = ery - RETICLE_CY;
    if (dlx * dlx + dly * dly <= RETICLE_LOCK_R * RETICLE_LOCK_R ||
        drx * drx + dry * dry <= RETICLE_LOCK_R * RETICLE_LOCK_R) {
      eyeInReticle = true;
    }
  }

  const bool locked = !authorized && (forceScan || eyeInReticle);

  if (authorized) {
    authHoldMs += dtMs;
    if (authHoldMs >= AUTH_DISPLAY_MS) {
      if (introMode) {
        end();
        return true;
      }
      authorized = false;
      forceScan = false;
      authHoldMs = 0;
      holdMs = 0;
    }
  } else if (locked) {
    holdMs = min(SCAN_HOLD_MS, holdMs + dtMs);
    lastBeepMs += dtMs;
    if (lastBeepMs >= 260) {
      lastBeepMs = 0;
      const float frac = static_cast<float>(holdMs) / static_cast<float>(SCAN_HOLD_MS);
      const uint16_t hz = static_cast<uint16_t>(620 + frac * 780.0f);
      M5.Speaker.tone(hz, 45);
    }
    if (holdMs >= SCAN_HOLD_MS) {
      authorized = true;
      authHoldMs = 0;
      playAuthorizedAudio();
      Serial.printf("[RETINA] AUTHORIZED! (face=%d eyes=%d eyeInRet=%d infer=%uus force=%d)\n",
        hasFace ? 1 : 0, hasEyes ? 1 : 0, eyeInReticle ? 1 : 0,
        static_cast<unsigned>(inferUs), forceScan ? 1 : 0);
    }
  } else {
    holdMs = (holdMs > dtMs / 4) ? (holdMs - dtMs / 4) : 0;
    lastBeepMs = 200;
  }

  fpsFrames++;
  fpsWindowMs += dtMs;
  if (fpsWindowMs >= 500) {
    fps = (static_cast<float>(fpsFrames) * 1000.0f) / static_cast<float>(fpsWindowMs);
    fpsFrames = 0;
    fpsWindowMs = 0;
  }

  sweepY = static_cast<uint8_t>((sweepY + 4) % (RETICLE_R * 2));
  const float prog = static_cast<float>(holdMs) / static_cast<float>(SCAN_HOLD_MS);
  const uint16_t retColor = authorized ? 0x07E0 : (locked ? 0x3FE0 : (hasEyes ? 0xFFE0 : 0xF800));
  const size_t psramFreeKb = heap_caps_get_free_size(MALLOC_CAP_SPIRAM) / 1024u;

  auto renderOverlay = [&](M5Canvas& cv) {
    if (hasFace) {
      const int bx = static_cast<int>(fx0);
      const int by = static_cast<int>(fy0);
      const int bw = max(1, static_cast<int>(fx1 - fx0));
      const int bh = max(1, static_cast<int>(fy1 - fy0));
      const uint16_t boxCol = eyeInReticle ? 0x07E0 : (hasEyes ? 0x07FF : 0xFD20);
      cv.drawRect(bx, by, bw, bh, boxCol);
      if (hasEyes) {
        cv.drawCircle(static_cast<int>(elx), static_cast<int>(ely), 9, boxCol);
        cv.fillCircle(static_cast<int>(elx), static_cast<int>(ely), 2, 0x07E0);
        if (std::fabs(erx - elx) > 4.0f || std::fabs(ery - ely) > 4.0f) {
          cv.drawCircle(static_cast<int>(erx), static_cast<int>(ery), 9, boxCol);
          cv.fillCircle(static_cast<int>(erx), static_cast<int>(ery), 2, 0x07E0);
        }
      }
    }

    // Reticle brackets & circles
    const int b = 16;
    const int x0 = RETICLE_CX - RETICLE_R - 8;
    const int x1 = RETICLE_CX + RETICLE_R + 8;
    const int y0 = RETICLE_CY - RETICLE_R - 8;
    const int y1 = RETICLE_CY + RETICLE_R + 8;
    cv.drawFastHLine(x0, y0, b, retColor); cv.drawFastVLine(x0, y0, b, retColor);
    cv.drawFastHLine(x1 - b, y0, b, retColor); cv.drawFastVLine(x1, y0, b, retColor);
    cv.drawFastHLine(x0, y1, b, retColor); cv.drawFastVLine(x0, y1 - b, b, retColor);
    cv.drawFastHLine(x1 - b, y1, b, retColor); cv.drawFastVLine(x1, y1 - b, b, retColor);

    cv.drawCircle(RETICLE_CX, RETICLE_CY, RETICLE_R, retColor);
    cv.drawCircle(RETICLE_CX, RETICLE_CY, RETICLE_R - 14, 0x7BEF);
    cv.drawFastHLine(RETICLE_CX - 14, RETICLE_CY, 10, retColor);
    cv.drawFastHLine(RETICLE_CX + 5,  RETICLE_CY, 10, retColor);
    cv.drawFastVLine(RETICLE_CX, RETICLE_CY - 14, 10, retColor);
    cv.drawFastVLine(RETICLE_CX, RETICLE_CY + 5,  10, retColor);

    if (prog > 0.0f && !authorized) {
      drawArcProgress(cv, RETICLE_CX, RETICLE_CY, RETICLE_R + 5, RETICLE_R + 1, prog, 0x07E0);
    }

    if (locked && !authorized) {
      const int ly = RETICLE_CY - RETICLE_R + sweepY;
      const int dy = ly - RETICLE_CY;
      const int halfW = static_cast<int>(std::sqrt(static_cast<float>(max(0, RETICLE_R * RETICLE_R - dy * dy))));
      cv.drawFastHLine(RETICLE_CX - halfW, ly, halfW * 2, 0x07FF);
    }

    // Top high-contrast header / telemetry bar
    cv.fillRect(0, 0, SCREEN_W, 22, 0x0000);
    cv.drawFastHLine(0, 22, SCREEN_W, introMode ? retColor : 0x07FF);
    if (introMode) {
      cv.setTextDatum(MC_DATUM);
      cv.setTextSize(1);
      cv.setTextColor(0x07FF);
      cv.drawString("BIOMETRIC UNLOCK - RETINAL SCAN", 160, 11);
    } else {
      cv.setTextDatum(TL_DATUM);
      cv.setTextSize(1);
      cv.setTextColor(0x07FF);
      char topBuf[64];
      std::snprintf(topBuf, sizeof(topBuf), "%.1fFPS %.1fms F:%d E:%d L:%u %uKB",
        fps, static_cast<float>(inferUs) / 1000.0f,
        hasFace ? 1 : 0, hasEyes ? 1 : 0, centerLuma, static_cast<unsigned>(psramFreeKb));
      cv.drawString(topBuf, 6, 7);
    }

    // High-contrast status pill
    if (authorized) {
      drawTextPill(cv, 160, 112, "AUTHORIZED", 0x07E0, 0x0220, 0x07E0, 2.0f);
    } else if (locked) {
      char scanBuf[36];
      std::snprintf(scanBuf, sizeof(scanBuf), "HOLD STILL %d%%", static_cast<int>(prog * 100.0f));
      drawTextPill(cv, 160, 184, scanBuf, 0x07E0, 0x0000, 0x07E0, 1.2f);
    } else {
      const char* msg = hasEyes ? "ALIGN EYE WITH RETICLE" : (hasFace ? "HOLD EYE IN RETICLE" : "LOOK INTO CAMERA");
      const uint16_t fg = hasEyes ? 0xFFE0 : (hasFace ? 0xFD20 : 0xFFFF);
      const uint16_t bd = hasEyes ? 0xFFE0 : (hasFace ? 0xFD20 : 0xF800);
      drawTextPill(cv, 160, 184, msg, fg, 0x0000, bd, 1.1f);
    }

    // Bottom bar: dark-room bypass in intro mode, or diag controls in CAMDIAG
    if (introMode) {
      if (elapsedMs >= BYPASS_SHOW_MS && !authorized) {
        cv.fillRect(0, 204, SCREEN_W, 36, 0x0000);
        cv.drawFastHLine(0, 204, SCREEN_W, 0xFD20);
        cv.fillRoundRect(44, 209, 232, 26, 5, 0x1082);
        if (bypassHoldMs > 0) {
          const int bw = static_cast<int>((228u * bypassHoldMs) / BYPASS_HOLD_MS);
          if (bw > 0) cv.fillRoundRect(46, 211, bw, 22, 4, 0xFD20);
        }
        cv.drawRoundRect(44, 209, 232, 26, 5, 0xFD20);
        cv.setTextDatum(MC_DATUM);
        cv.setTextSize(1);
        cv.setTextColor(bypassHoldMs > (BYPASS_HOLD_MS / 2) ? 0x0000 : 0xFFE0);
        cv.drawString("LOW LIGHT? HOLD TO BYPASS", 160, 222);
      }
    } else {
      cv.fillRect(0, 204, SCREEN_W, 36, 0x0841);
      cv.drawRoundRect(4, 208, 74, 28, 4, mirrorX ? 0x07FF : 0x7BEF);
      cv.drawRoundRect(83, 208, 74, 28, 4, swapBytes ? 0xFD20 : 0x7BEF);
      cv.drawRoundRect(162, 208, 74, 28, 4, forceScan ? 0x07E0 : 0xFFE0);
      cv.drawRoundRect(241, 208, 74, 28, 4, 0xF800);
      cv.setTextDatum(MC_DATUM);
      cv.setTextSize(1);
      cv.setTextColor(mirrorX ? 0x07FF : 0xFFFF);
      cv.drawString(mirrorX ? "MIR:ON" : "MIR:OFF", 41, 222);
      cv.setTextColor(swapBytes ? 0xFD20 : 0xFFFF);
      cv.drawString(swapBytes ? "SWP:ON" : "SWP:OFF", 120, 222);
      cv.setTextColor(forceScan ? 0x07E0 : 0xFFE0);
      cv.drawString(forceScan ? "LOCKED" : "SCAN", 199, 222);
      cv.setTextColor(0xF800);
      cv.drawString("EXIT", 278, 222);
    }
  };

  if (s_canvasReady) {
    renderOverlay(s_canvas);
    s_canvas.pushSprite(0, 0);
  } else if (fb) {
    M5.Display.setSwapBytes(swapBytes);
    M5.Display.pushImage(0, 0, fbW, fbH, pixels);
    M5.Display.setSwapBytes(false);
    esp_camera_fb_return(fb);
    fb = nullptr;
  }

  if (fb) esp_camera_fb_return(fb);
  return false;
}

bool CamDiag::runIntroUnlock() {
  introMode = true;
  if (!begin()) {
    // Camera unavailable: don't block the game from starting
    introMode = false;
    return false;
  }
  uint32_t lastMs = millis();
  while (active) {
    const uint32_t now = millis();
    uint32_t dt = now - lastMs;
    if (dt >= 20) {
      if (dt > 150) dt = 150;
      lastMs = now;
      if (tick(dt)) break;
    } else {
      delay(4);
    }
  }
  introMode = false;
  return true;
}

} // namespace bomb
