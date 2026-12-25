// ============================================================================
// firmware/cores3/src/hal/cam_diag.cpp
// GC0308 Live Camera & Retinal Scan Unlock Gate (+ CAMDIAG)
//
// Intro/Unlock mode: shows live GC0308 feed + sci-fi iris reticle + digit 0-9.
// Runs a fast animation on the 24-LED ring; player turns the rotary dial to
// match the displayed digit (0-9) and then presses the matching physical Simon
// button (d % 3 -> 0=R, 1=Y, 2=B) to authorize and play /nato/authorized.wav.
// (Previous YCbCr eye-tracking version is preserved in git commit 58936e1.)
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
constexpr int      RETICLE_CX       = 160;
constexpr int      RETICLE_CY       = 112;
constexpr int      RETICLE_R        = 54;
constexpr uint32_t SCAN_HOLD_MS     = 3000;
constexpr uint32_t AUTH_DISPLAY_MS  = 1600;
constexpr uint32_t WRONG_FLASH_MS   = 650;
constexpr uint32_t BYPASS_SHOW_MS   = 10000;
constexpr uint32_t BYPASS_HOLD_MS   = 1200;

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
    M5.Speaker.tone(1320, 100);
    delay(70);
    M5.Speaker.tone(1760, 180);
  }
}

void drawTextPill(M5Canvas& cv, int cx, int cy, const char* text, uint16_t fg, uint16_t bg, uint16_t border, float textSize = 1.0f) {
  cv.setTextDatum(MC_DATUM);
  cv.setTextSize(textSize);
  const int tw = cv.textWidth(text);
  const int th = static_cast<int>(10 * textSize);
  const int pw = tw + 18;
  const int ph = th + 10;
  cv.fillRoundRect(cx - pw / 2, cy - ph / 2, pw, ph, 5, bg);
  cv.drawRoundRect(cx - pw / 2, cy - ph / 2, pw, ph, 5, border);
  cv.setTextColor(fg);
  cv.drawString(text, cx, cy + 1);
}

void drawArcProgress(M5Canvas& cv, int cx, int cy, int rOuter, int rInner, float frac, uint16_t color) {
  if (frac <= 0.0f) return;
  if (frac > 1.0f) frac = 1.0f;
  cv.fillArc(cx, cy, rOuter, rInner, -90.0f, -90.0f + frac * 360.0f, color);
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
  wrongFlashMs = 0;
  ringAnimMs = 0;
  holdMs = 0;
  authHoldMs = 0;
  elapsedMs = 0;
  bypassHoldMs = 0;
  lastBeepMs = 0;
  fpsWindowMs = 0;
  fpsFrames = 0;
  fps = 0.0f;
  sweepY = 0;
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
  M5.Speaker.setVolume(introMode ? 185 : 70);
  loadAuthWavOnce();

  Serial.printf("[CAMDIAG] GC0308 initialized (intro=%d, digit=%u, swap=%d)\n",
    introMode ? 1 : 0, targetDigit, swapBytes ? 1 : 0);
  if (!introMode) M5.Speaker.tone(980, 45);
  return true;
}

void CamDiag::end() {
  if (setRingFn) {
    float z[24] = {};
    setRingFn(z);
  }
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
  if (!forceScan) holdMs = 0;
}

bool CamDiag::tick(uint32_t dtMs) {
  if (!active) return false;

  M5.update();
  const auto td = M5.Touch.getDetail();
  const bool touched = td.isPressed();

  if (wrongFlashMs > 0) {
    wrongFlashMs = (wrongFlashMs > dtMs) ? (wrongFlashMs - dtMs) : 0;
  }

  if (introMode) {
    ringAnimMs += dtMs;

    // 1. Poll rotary encoder to dial in the target digit (0-9)
    if (!authorized && pollEncFn) {
      const int delta = pollEncFn();
      if (delta != 0) {
        dialTurned = true;
        const uint8_t prev = dialDigit;
        dialDigit = static_cast<uint8_t>(((static_cast<int>(dialDigit) + delta) % 10 + 10) % 10);
        if (dialDigit != prev) {
          const bool nowMatch = (dialDigit == targetDigit);
          if (nowMatch && !dialMatched) {
            M5.Speaker.tone(1320, 45);
          } else {
            M5.Speaker.tone(720 + static_cast<uint16_t>(dialDigit) * 45, 22);
          }
          dialMatched = nowMatch;
        }
      }
    }

    // 2. Drive fast animation on the 24-LED ring
    if (setRingFn) {
      float ring[24] = {};
      if (authorized) {
        // Fast celebratory double-comet spin
        const int head = static_cast<int>((ringAnimMs / 18u) % 24u);
        for (int i = 0; i < 24; ++i) {
          const int d1 = (head - i + 24) % 24;
          const int d2 = ((head + 12) % 24 - i + 24) % 24;
          const int dm = (d1 < d2) ? d1 : d2;
          if (dm < 6) ring[i] = 1.0f - static_cast<float>(dm) * 0.16f;
        }
      } else if (dialMatched) {
        // Locked-on solid glow (ready for button press)
        for (int i = 0; i < 24; ++i) ring[i] = 0.85f;
      } else if (dialTurned) {
        // User turned a click: stop animation, show steady dial cursor only
        const int dialIdx = (static_cast<int>(dialDigit) * 24 + 5) / 10;
        ring[dialIdx % 24] = 1.0f;
        ring[(dialIdx + 23) % 24] = 0.45f;
      } else {
        // Fast sci-fi scanner comet until first dial click
        const int head = static_cast<int>((ringAnimMs / 28u) % 24u);
        for (int i = 0; i < 24; ++i) {
          const int d = (head - i + 24) % 24;
          if (d < 5) ring[i] = 0.70f * (1.0f - static_cast<float>(d) * 0.18f);
        }
      }
      setRingFn(ring);
    }

    // 3. Poll Simon buttons (requires dial match first when encoder is attached)
    if (!authorized && pollBtnFn) {
      const int pressed = pollBtnFn();
      if (pressed >= 0) {
        const int expected = static_cast<int>(targetDigit % 3);
        if (pollEncFn && !dialMatched) {
          wrongFlashMs = WRONG_FLASH_MS;
          M5.Speaker.tone(180, 140);
          Serial.printf("[RETINA] Button %d pressed before dial matched (%u != %u)\n",
            pressed, dialDigit, targetDigit);
        } else if (pressed == expected) {
          authorized = true;
          authHoldMs = 0;
          wrongFlashMs = 0;
          playAuthorizedAudio();
          Serial.printf("[RETINA] AUTHORIZED via dial=%u + Simon btn %d (digit=%u)\n",
            dialDigit, pressed, targetDigit);
        } else {
          wrongFlashMs = WRONG_FLASH_MS;
          M5.Speaker.tone(180, 140);
          Serial.printf("[RETINA] WRONG Simon btn %d (expected %d for digit=%u)\n",
            pressed, expected, targetDigit);
        }
      }
    }
    // Optional touch fallback after 10s if Simon buttons aren't attached
    if (!authorized && elapsedMs >= BYPASS_SHOW_MS && touched && td.y >= 198) {
      bypassHoldMs = min(BYPASS_HOLD_MS, bypassHoldMs + dtMs);
      if (bypassHoldMs >= BYPASS_HOLD_MS) {
        authorized = true;
        authHoldMs = 0;
        playAuthorizedAudio();
        Serial.println("[RETINA] AUTHORIZED via touch bypass.");
      }
    } else {
      bypassHoldMs = (bypassHoldMs > dtMs * 2) ? (bypassHoldMs - dtMs * 2) : 0;
    }
  } else {
    if (touched && !prevTouch) {
      if (!camOk) { prevTouch = touched; end(); return true; }
      if (td.y >= 202) {
        if (td.x < 80)       { toggleMirror(); M5.Speaker.tone(880, 30); }
        else if (td.x < 160) { toggleSwapBytes(); M5.Speaker.tone(960, 30); }
        else if (td.x < 240) { triggerForceScan(); M5.Speaker.tone(1040, 35); }
        else                 { M5.Speaker.tone(660, 40); prevTouch = touched; end(); return true; }
      }
    }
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

  if (s_canvasReady) {
    s_canvas.setSwapBytes(swapBytes);
    s_canvas.pushImage(0, 0, fbW, fbH, pixels);
    s_canvas.setSwapBytes(false);
    esp_camera_fb_return(fb);
    fb = nullptr;
  }

  if (authorized) {
    authHoldMs += dtMs;
    if (authHoldMs >= AUTH_DISPLAY_MS) {
      if (introMode) { end(); return true; }
      authorized = false;
      forceScan = false;
      authHoldMs = 0;
      holdMs = 0;
    }
  } else if (!introMode && forceScan) {
    holdMs = min(SCAN_HOLD_MS, holdMs + dtMs);
    lastBeepMs += dtMs;
    if (lastBeepMs >= 260) {
      lastBeepMs = 0;
      const float frac = static_cast<float>(holdMs) / static_cast<float>(SCAN_HOLD_MS);
      M5.Speaker.tone(static_cast<uint16_t>(620 + frac * 780.0f), 45);
    }
    if (holdMs >= SCAN_HOLD_MS) {
      authorized = true;
      authHoldMs = 0;
      playAuthorizedAudio();
    }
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
  const uint16_t retColor = authorized ? 0x07E0 : (wrongFlashMs > 0 ? 0xF800 : 0x07FF);

  auto renderOverlay = [&](M5Canvas& cv) {
    // Corner targeting brackets
    const int b = 18;
    const int x0 = RETICLE_CX - RETICLE_R - 8;
    const int x1 = RETICLE_CX + RETICLE_R + 8;
    const int y0 = RETICLE_CY - RETICLE_R - 8;
    const int y1 = RETICLE_CY + RETICLE_R + 8;
    cv.drawFastHLine(x0, y0, b, retColor); cv.drawFastVLine(x0, y0, b, retColor);
    cv.drawFastHLine(x1 - b, y0, b, retColor); cv.drawFastVLine(x1, y0, b, retColor);
    cv.drawFastHLine(x0, y1, b, retColor); cv.drawFastVLine(x0, y1 - b, b, retColor);
    cv.drawFastHLine(x1 - b, y1, b, retColor); cv.drawFastVLine(x1, y1 - b, b, retColor);

    // Iris reticle circles & crosshairs
    cv.drawCircle(RETICLE_CX, RETICLE_CY, RETICLE_R, retColor);
    cv.drawCircle(RETICLE_CX, RETICLE_CY, RETICLE_R - 14, 0x7BEF);
    cv.drawFastHLine(RETICLE_CX - 14, RETICLE_CY, 10, retColor);
    cv.drawFastHLine(RETICLE_CX + 5,  RETICLE_CY, 10, retColor);
    cv.drawFastVLine(RETICLE_CX, RETICLE_CY - 14, 10, retColor);
    cv.drawFastVLine(RETICLE_CX, RETICLE_CY + 5,  10, retColor);

    // Sweeping horizontal scan line for sci-fi ambience
    if (!authorized) {
      const int ly = RETICLE_CY - RETICLE_R + sweepY;
      const int dy = ly - RETICLE_CY;
      const int halfW = static_cast<int>(std::sqrt(static_cast<float>(max(0, RETICLE_R * RETICLE_R - dy * dy))));
      cv.drawFastHLine(RETICLE_CX - halfW, ly, halfW * 2, retColor);
    }

    if (prog > 0.0f && !authorized) {
      drawArcProgress(cv, RETICLE_CX, RETICLE_CY, RETICLE_R + 5, RETICLE_R + 1, prog, 0x07E0);
    }

    // Top high-contrast header
    cv.fillRect(0, 0, SCREEN_W, 22, 0x0000);
    cv.drawFastHLine(0, 22, SCREEN_W, retColor);
    cv.setTextDatum(MC_DATUM);
    cv.setTextSize(1);
    cv.setTextColor(0x07FF);
    if (introMode) {
      cv.drawString("RETINAL SCAN - BIOMETRIC UNLOCK", 160, 11);
    } else {
      char topBuf[48];
      std::snprintf(topBuf, sizeof(topBuf), "CAMDIAG %.1fFPS | %uKB PSRAM",
        fps, static_cast<unsigned>(heap_caps_get_free_size(MALLOC_CAP_SPIRAM) / 1024u));
      cv.drawString(topBuf, 160, 11);
    }

    if (authorized) {
      drawTextPill(cv, 160, 112, "AUTHORIZED", 0x07E0, 0x0220, 0x07E0, 2.0f);
    } else if (introMode) {
      // Current dial digit (0-9) on the left side of the reticle
      if (pollEncFn) {
        char dialStr[8];
        std::snprintf(dialStr, sizeof(dialStr), "%u", dialDigit);
        const uint16_t dCol = dialMatched ? 0x07E0 : 0x07FF;
        cv.fillRoundRect(14, 68, 62, 84, 8, 0x0000);
        cv.drawRoundRect(14, 68, 62, 84, 8, dCol);
        cv.drawRoundRect(15, 69, 60, 82, 7, dCol);
        cv.setTextDatum(MC_DATUM);
        cv.setTextSize(1);
        cv.setTextColor(dCol);
        cv.drawString("DIAL", 45, 81);
        cv.setTextSize(5);
        cv.drawString(dialStr, 45, 118);
      }

      // Big high-contrast challenge digit (0-9) on the right side of the reticle
      char digitStr[8];
      std::snprintf(digitStr, sizeof(digitStr), "%u", targetDigit);
      const uint16_t tCol = wrongFlashMs > 0 ? 0xF800 : 0xFFE0;
      cv.fillRoundRect(244, 68, 62, 84, 8, 0x0000);
      cv.drawRoundRect(244, 68, 62, 84, 8, tCol);
      cv.drawRoundRect(245, 69, 60, 82, 7, tCol);
      cv.setTextDatum(MC_DATUM);
      cv.setTextSize(1);
      cv.setTextColor(tCol);
      cv.drawString("TARGET", 275, 81);
      cv.setTextSize(5);
      cv.drawString(digitStr, 275, 118);

      // High-contrast instruction / feedback pill
      if (wrongFlashMs > 0) {
        char errBuf[40];
        if (pollEncFn && !dialMatched) {
          std::snprintf(errBuf, sizeof(errBuf), "TURN DIAL TO %u FIRST", targetDigit);
        } else {
          std::snprintf(errBuf, sizeof(errBuf), "INVALID KEY - TRY AGAIN");
        }
        drawTextPill(cv, 160, 186, errBuf, 0xF800, 0x0000, 0xF800, 1.1f);
      } else if (pollEncFn && !dialMatched) {
        char promptBuf[40];
        std::snprintf(promptBuf, sizeof(promptBuf), "TURN DIAL TO %u", targetDigit);
        drawTextPill(cv, 160, 186, promptBuf, 0xFFFF, 0x0000, retColor, 1.1f);
      } else {
        static constexpr const char* BTN_NAMES[3] = { "RED", "YELLOW", "BLUE" };
        char promptBuf[40];
        std::snprintf(promptBuf, sizeof(promptBuf), "PRESS %s BUTTON", BTN_NAMES[targetDigit % 3]);
        drawTextPill(cv, 160, 186, promptBuf, 0xFFFF, 0x0000, dialMatched ? 0x07E0 : retColor, 1.1f);
      }

      // Optional touch bypass after 10s if Simon buttons aren't wired
      if (elapsedMs >= BYPASS_SHOW_MS) {
        cv.fillRect(0, 206, SCREEN_W, 34, 0x0000);
        cv.drawFastHLine(0, 206, SCREEN_W, 0xFD20);
        cv.fillRoundRect(44, 211, 232, 24, 5, 0x1082);
        if (bypassHoldMs > 0) {
          const int bw = static_cast<int>((228u * bypassHoldMs) / BYPASS_HOLD_MS);
          if (bw > 0) cv.fillRoundRect(46, 213, bw, 20, 4, 0xFD20);
        }
        cv.drawRoundRect(44, 211, 232, 24, 5, 0xFD20);
        cv.setTextDatum(MC_DATUM);
        cv.setTextSize(1);
        cv.setTextColor(bypassHoldMs > (BYPASS_HOLD_MS / 2) ? 0x0000 : 0xFFE0);
        cv.drawString("HOLD HERE TO BYPASS", 160, 223);
      }
    } else {
      // CAMDIAG controls
      if (forceScan) {
        char scanBuf[32];
        std::snprintf(scanBuf, sizeof(scanBuf), "TEST SCAN %d%%", static_cast<int>(prog * 100.0f));
        drawTextPill(cv, 160, 184, scanBuf, 0x07E0, 0x0000, 0x07E0, 1.1f);
      }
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

bool CamDiag::runIntroUnlock(int (*pollSimonBtnFn)(),
                             int (*pollEncoderDeltaFn)(),
                             void (*setRing24Fn)(const float ring[24]),
                             bool (*pollAbortFn)()) {
  introMode = true;
  pollBtnFn = pollSimonBtnFn;
  pollEncFn = pollEncoderDeltaFn;
  setRingFn = setRing24Fn;
  targetDigit = static_cast<uint8_t>(esp_random() % 10);
  dialDigit = static_cast<uint8_t>((targetDigit + 5) % 10);
  dialTurned = false;
  dialMatched = (pollEncFn == nullptr);
  if (!begin()) {
    introMode = false;
    pollBtnFn = nullptr;
    pollEncFn = nullptr;
    setRingFn = nullptr;
    return false;
  }
  uint32_t lastMs = millis();
  bool aborted = false;
  while (active) {
    if (pollAbortFn && pollAbortFn()) {
      aborted = true;
      end();
      break;
    }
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
  pollBtnFn = nullptr;
  pollEncFn = nullptr;
  setRingFn = nullptr;
  return !aborted;
}

} // namespace bomb
