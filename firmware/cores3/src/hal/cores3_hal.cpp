// ============================================================================
// firmware/cores3/src/hal/cores3_hal.cpp
// CoreS3 Hardware Driver Implementation (M5Unified, FastLED, DRV2605L, U8g2,
// EXT.IO2 0x45/0x46, TM1637, MY9221, Port B G8/G9, Port C UART Keypad).
// ============================================================================
#include "cores3_hal.h"
#include <cmath>
#include <cstdio>
#include <cstring>

namespace bomb {

namespace {
bool i2cProbe(uint8_t addr) {
  Wire.beginTransmission(addr);
  return Wire.endTransmission() == 0;
}

// 7-segment font for TM1637 (0..9, '-')
uint8_t segGlyph(char ch) {
  switch (ch) {
    case '0': return 0x3F; case '1': return 0x06; case '2': return 0x5B;
    case '3': return 0x4F; case '4': return 0x66; case '5': return 0x6D;
    case '6': return 0x7D; case '7': return 0x07; case '8': return 0x7F;
    case '9': return 0x6F; case '-': return 0x40; default:  return 0x00;
  }
}

// Grove 12-Channel Capacitive Touch Keypad (ATtiny1616, Port C UART 9600 baud)
// Maps raw UART byte 0xE1..0xEC -> '1'..'9', '*', '0', '#'
char decodeKeypadByte(uint8_t b) {
  static constexpr char MAP[12] = { '1','2','3','4','5','6','7','8','9','*','0','#' };
  if (b >= 0xE1 && b <= 0xEC) return MAP[b - 0xE1];
  return 0;
}
} // namespace

void CoreS3HAL::begin() {
  auto cfg = M5.config();
  cfg.internal_imu = true;
  cfg.internal_spk = true;
  cfg.internal_mic = true;
  M5.begin(cfg);
  M5.Speaker.setVolume(160);

  Serial.begin(115200);
  Wire.begin(PIN_PORTA_SDA, PIN_PORTA_SCL, 400000);

  // Port B: Reed Switch (G9) + Daisy-chained 15-LED strip (G8)
  pinMode(PIN_REED_SWITCH, INPUT_PULLUP);
  FastLED.addLeds<WS2812B, PIN_LED_CHAIN, GRB>(leds, 15);
  FastLED.setBrightness(55); // Keep 15 LEDs < 200 mA on CoreS3 5V rail
  FastLED.clear(true);

  // Port C: Grove 12-Key Capacitive Touch Keypad (UART 9600 8N1)
  Serial2.begin(9600, SERIAL_8N1, PIN_KEYPAD_RX, PIN_KEYPAD_TX);

  // Probe I2C bus peripherals
  hasExtIo1 = i2cProbe(I2C_ADDR_EXTIO1);
  hasExtIo2 = i2cProbe(I2C_ADDR_EXTIO2);
  hasOled   = i2cProbe(I2C_ADDR_OLED);
  hasDrv    = i2cProbe(I2C_ADDR_HAPTIC);

  if (hasExtIo1) {
    // IO0-1: Encoder inputs, IO2-3: Clock outputs, IO4-5: 24-LED Ring, IO6-7: Morse LED
    extioSetMode(I2C_ADDR_EXTIO1, 0, 0); // INPUT
    extioSetMode(I2C_ADDR_EXTIO1, 1, 0);
    for (uint8_t p = 2; p < 8; ++p) extioSetMode(I2C_ADDR_EXTIO1, p, 1); // OUTPUT
  }
  if (hasExtIo2) {
    // IO0-3: Button switch inputs (Simon R/Y/B + Morse TX), IO4-7: Button LED outputs
    for (uint8_t p = 0; p < 4; ++p) extioSetMode(I2C_ADDR_EXTIO2, p, 0);
    for (uint8_t p = 4; p < 8; ++p) extioSetMode(I2C_ADDR_EXTIO2, p, 1);
  }
  if (hasDrv) {
    drv.begin();
    drv.selectLibrary(1);
    drv.setMode(DRV2605_MODE_INTTRIG);
  }
  if (hasOled) {
    oled.begin();
    oled.clearBuffer();
    oled.sendBuffer();
  }

  // Mount onboard 16 MB Flash LittleFS for /nato/*.wav (501 KB total — no microSD needed!)
  // Optional microSD fallback (CoreS3 TF CS = GPIO 4) if a card is inserted.
  hasFs = LittleFS.begin(false);
  hasSd = hasFs ? false : SD.begin(GPIO_NUM_4, SPI, 25000000);
  Serial.printf("[HAL] Audio FS: %s\n", hasFs ? "LittleFS (onboard flash)" : (hasSd ? "microSD" : "none"));

  display.begin();
  calibrateGyroBias();
  runI2cScan();
}

void CoreS3HAL::runI2cScan() {
  Serial.println("[HAL] I2C Scan (Port A):");
  for (uint8_t addr = 0x08; addr < 0x78; ++addr) {
    if (i2cProbe(addr)) {
      Serial.printf("  - Found device at 0x%02X\n", addr);
    }
  }
}

void CoreS3HAL::calibrateGyroBias() {
  float sx = 0, sy = 0, sz = 0;
  constexpr int N = 40;
  for (int i = 0; i < N; ++i) {
    M5.Imu.update();
    auto d = M5.Imu.getImuData();
    sx += d.gyro.x; sy += d.gyro.y; sz += d.gyro.z;
    delay(5);
  }
  gyroBiasX = sx / N;
  gyroBiasY = sy / N;
  gyroBiasZ = sz / N;
  Serial.printf("[HAL] BMI270 Gyro Bias: %.2f, %.2f, %.2f deg/s\n", gyroBiasX, gyroBiasY, gyroBiasZ);
}

void CoreS3HAL::sampleInputs(BombInputs& inp, uint32_t dtMs) {
  M5.update();

  // 1. Lid Reed Switch (Port B G9: LOW when lid magnet closes switch)
  inp.lidClosed = (digitalRead(PIN_REED_SWITCH) == LOW);

  // 2. BMI270 IMU (Gyro magnitude w/ EMA filter + haptic blanking!)
  if (hapticBlankMs > 0) {
    hapticBlankMs = (hapticBlankMs > dtMs) ? (hapticBlankMs - dtMs) : 0;
  }
  if (M5.Imu.update()) {
    auto d = M5.Imu.getImuData();
    const float gx = d.gyro.x - gyroBiasX;
    const float gy = d.gyro.y - gyroBiasY;
    const float gz = d.gyro.z - gyroBiasZ;
    const float rawOmega = std::sqrt(gx * gx + gy * gy + gz * gz);

    // Tilt angle from upright +Z vector (0 deg flat -> 180 deg upside-down)
    const float accMag = std::sqrt(d.accel.x * d.accel.x + d.accel.y * d.accel.y + d.accel.z * d.accel.z);
    if (accMag > 0.2f) {
      float cosA = d.accel.z / accMag;
      if (cosA < -1.0f) cosA = -1.0f;
      if (cosA >  1.0f) cosA =  1.0f;
      inp.tiltDeg = std::acos(cosA) * (180.0f / 3.14159265f);
    }

    if (hapticBlankMs == 0) {
      filteredOmega = filteredOmega * 0.70f + rawOmega * 0.30f;
    }
    inp.angularRateDegS = filteredOmega;
  }

  // 3. Rotary Encoder (EXT.IO2 #1 IO0-1 quadrature)
  if (hasExtIo1) {
    uint8_t bits = extioReadAll(I2C_ADDR_EXTIO1);
    uint8_t ab = bits & 0x03;
    static constexpr int8_t QTABLE[16] = {
       0, -1,  1,  0,
       1,  0,  0, -1,
      -1,  0,  0,  1,
       0,  1, -1,  0
    };
    inp.encoderDelta += QTABLE[(prevEncAB << 2) | ab];
    prevEncAB = ab;
  }

  // 4. Simon 3x LED Buttons + Morse TX Switch (EXT.IO2 #2 IO0-3)
  if (hasExtIo2) {
    uint8_t bits = extioReadAll(I2C_ADDR_EXTIO2);
    for (int i = 0; i < 3; ++i) {
      // Grove LED Button switches pull LOW when pressed (verify polarity on bench!)
      bool down = ((bits >> i) & 1) == 0;
      inp.simonBtnPressed[i] = down && !prevSimonBtn[i];
      inp.simonBtnDown[i] = down;
      prevSimonBtn[i] = down;
    }
    bool morseDown = ((bits >> 3) & 1) == 0;
    if (morseDown && !inp.morseBtnDown) inp.morseQuickTap = true;
    inp.morseBtnDown = morseDown;
  }

  // 5. 12-Key Capacitive Touch Keypad (Port C UART)
  while (Serial2.available() > 0) {
    char k = decodeKeypadByte(static_cast<uint8_t>(Serial2.read()));
    if (k != 0) inp.keypadKeyPressed = k;
  }

  // 6. FH206 2x6 Patchboard Matrix:
  // TODO (after HARDWARE_CHECKLIST.md wiring choice): wire 12-pin continuity matrix
  // scan here (e.g., CoreS3 M-Bus GPIOs or analog ladder). Meanwhile, USB Serial
  // commands `PATCH A3 B3` / `UNPATCH A3 B3` in main.cpp inject bridges directly!
}

void CoreS3HAL::applyOutputs(const BombOutputs& out) {
  // 1. CoreS3 320x240 DMA CRT Display
  display.render(out.coreDisplay);

  // 2. Daisy-chained 15-LED strip on Port B G8 (5-Strike + 10-Nitro)
  for (int i = 0; i < 15; ++i) {
    leds[i] = CRGB(out.stripRgb[i].r, out.stripRgb[i].g, out.stripRgb[i].b);
  }
  FastLED.show();

  // 3. Simon Button LEDs + Morse Keycap LED (EXT.IO2 #2 IO4-7)
  if (hasExtIo2) {
    for (int i = 0; i < 3; ++i) extioWrite(I2C_ADDR_EXTIO2, 4 + i, out.simonLed[i] > 0.3f);
    bool keyLit = (out.morseBtnLedRgb.r + out.morseBtnLedRgb.g + out.morseBtnLedRgb.b) > 60;
    extioWrite(I2C_ADDR_EXTIO2, 7, keyLit);
  }

  // 4. 4-Digit Clock, 24-LED Ring, Morse RGB LED (EXT.IO2 #1)
  if (hasExtIo1) {
    writeClockTM1637(out.clockText, out.clockColon);
    writeRingMY9221(out.ringLed);
    bool beaconOn = (out.morseLedRgb.r + out.morseLedRgb.g + out.morseLedRgb.b) > 40;
    extioWrite(I2C_ADDR_EXTIO1, 6, beaconOn);
  }

  // 5. Bottom-corner 0.96" Yellow/Blue OLED (only redraw when state changes!)
  if (hasOled) writeBottomOled(out.bottomOled);

  // 6. Audio, Shortwave Tuner & Haptic Cues
  if (out.soundCue != SoundEffect::NONE) playSound(out.soundCue);
  updateRadioTunerAudio(out.radioActive, out.radioDist, out.radioDialMoved);
  if (out.voiceSpeakChar != 0) playNatoWav(out.voiceSpeakChar, out.radioSignal);
  if (out.hapticCue != HapticEffect::NONE) playHaptic(out.hapticCue);
}

void CoreS3HAL::writeBottomOled(const BottomOledState& st) {
  if (st.visible == lastOledVis && st.featureMask == lastOledMask &&
      std::strcmp(st.modelLot, lastOledModel) == 0) {
    return;
  }
  lastOledVis = st.visible;
  lastOledMask = st.featureMask;
  std::strncpy(lastOledModel, st.modelLot, sizeof(lastOledModel) - 1);

  oled.clearBuffer();
  if (st.visible) {
    // Yellow top band (y = 0..15): Model & Lot
    oled.setFont(u8g2_font_7x14B_tr);
    oled.drawStr(2, 13, st.modelLot);
    // Blue lower band (y = 16..63): Enabled/Disabled features
    oled.setFont(u8g2_font_6x12_tr);
    char line1[24], line2[24];
    std::snprintf(line1, sizeof(line1), "SER%c   PAR%c",
      (st.featureMask & FEATURE_SER) ? '+' : '-',
      (st.featureMask & FEATURE_PAR) ? '+' : '-');
    std::snprintf(line2, sizeof(line2), "USB%c   NET%c",
      (st.featureMask & FEATURE_USB) ? '+' : '-',
      (st.featureMask & FEATURE_NET) ? '+' : '-');
    oled.drawStr(2, 34, line1);
    oled.drawStr(2, 52, line2);
  }
  oled.sendBuffer();
}

void CoreS3HAL::playSound(SoundEffect sfx) {
  switch (sfx) {
    case SoundEffect::ARM_OPEN:    M5.Speaker.tone(440, 100); break;
    case SoundEffect::TICK:        M5.Speaker.tone(1250, 20); break;
    case SoundEffect::DETENT:      M5.Speaker.tone(1850, 15); break;
    case SoundEffect::SIMON_R:     M5.Speaker.tone(330, 200); break;
    case SoundEffect::SIMON_Y:     M5.Speaker.tone(440, 200); break;
    case SoundEffect::SIMON_B:     M5.Speaker.tone(554, 200); break;
    case SoundEffect::KEY_BEEP:    M5.Speaker.tone(920, 45);  break;
    case SoundEffect::MORSE_DOT:   M5.Speaker.tone(760, 65);  break;
    case SoundEffect::RELAY_SOFT:  M5.Speaker.tone(300, 35);  break;
    case SoundEffect::RELAY_STAGE: M5.Speaker.tone(190, 80);  break;
    case SoundEffect::STRIKE:      M5.Speaker.tone(140, 280); break;
    case SoundEffect::DEFUSED:     M5.Speaker.tone(784, 350); break;
    case SoundEffect::EXPLODED:    M5.Speaker.tone(80,  800); break;
    default: break;
  }
}

void CoreS3HAL::updateRadioTunerAudio(bool active, uint8_t dist, bool dialMoved) {
  if (!active) return;
  // Movie-style heterodyne tuning sine whistle on channel 1 as dial approaches station
  if (dialMoved) {
    const float sweepHz = (dist == 0) ? 0.0f : (380.0f + static_cast<float>(dist) * 260.0f);
    if (sweepHz > 0.0f) M5.Speaker.tone(sweepHz, 120, 1, true);
  } else if (dist >= 1 && dist <= 3) {
    // Subtle continuous carrier beat-note whistle while parked 1..3 clicks off-frequency
    static uint8_t tickDiv = 0;
    if ((++tickDiv % 6) == 0) {
      const float beatHz = (dist == 1) ? 460.0f : ((dist == 2) ? 980.0f : 1560.0f);
      M5.Speaker.setChannelVolume(1, dist == 1 ? 65 : 40);
      M5.Speaker.tone(beatHz, 130, 1, true);
    }
  }
}

void CoreS3HAL::playNatoWav(char ch, float signalStrength) {
  char path[24];
  if (ch == '!') {
    std::strcpy(path, "/nato/squelch.wav");
  } else if (ch == '~') {
    std::strcpy(path, "/nato/chime.wav");
  } else if (ch >= 'A' && ch <= 'Z') {
    std::snprintf(path, sizeof(path), "/nato/%c.wav", ch);
  } else {
    return;
  }

  if (!hasFs && !hasSd) {
    Serial.printf("[VOICE] (no FS) %s (sig=%.2f)\n", path, signalStrength);
    return;
  }
  File f = hasFs ? LittleFS.open(path, FILE_READ) : SD.open(path, FILE_READ);
  if (!f) {
    Serial.printf("[VOICE] missing %s\n", path);
    return;
  }
  // All NATO WAVs are 12-27 KB; reuse a single PSRAM buffer (zero fragmentation)
  static uint8_t* wavBuf = nullptr;
  static constexpr size_t MAX_WAV_BYTES = 36 * 1024;
  if (!wavBuf) wavBuf = static_cast<uint8_t*>(ps_malloc(MAX_WAV_BYTES));
  const size_t sz = f.size();
  if (wavBuf && sz > 44 && sz <= MAX_WAV_BYTES) {
    f.read(wavBuf, sz);
    const uint8_t vol = (ch == '!') ? 180 : static_cast<uint8_t>(40 + signalStrength * 190.0f);
    M5.Speaker.setChannelVolume(0, vol);
    M5.Speaker.playWav(wavBuf, sz, 1, 0, true);
  }
  f.close();
}

void CoreS3HAL::playHaptic(HapticEffect eff) {
  if (!hasDrv) return;
  uint8_t wf = 1;
  switch (eff) {
    case HapticEffect::DETENT_TICK: wf = 1;  hapticBlankMs = 60;  break;
    case HapticEffect::BUTTON_TAP:  wf = 10; hapticBlankMs = 80;  break;
    case HapticEffect::RELAY_CLACK: wf = 14; hapticBlankMs = 150; break;
    case HapticEffect::WARNING:     wf = 47; hapticBlankMs = 180; break;
    case HapticEffect::STRIKE:      wf = 16; hapticBlankMs = 200; break;
    case HapticEffect::HEARTBEAT:   wf = 12; hapticBlankMs = 100; break;
    default: return;
  }
  drv.setWaveform(0, wf);
  drv.setWaveform(1, 0);
  drv.go();
}

// --- EXT.IO2 (M5Stack U011-B) minimal register helpers ---
void CoreS3HAL::extioSetMode(uint8_t addr, uint8_t pin, uint8_t mode) {
  Wire.beginTransmission(addr);
  Wire.write(0x00 + pin); // Mode register base 0x00
  Wire.write(mode);
  Wire.endTransmission();
}

void CoreS3HAL::extioWrite(uint8_t addr, uint8_t pin, bool high) {
  Wire.beginTransmission(addr);
  Wire.write(0x10 + pin); // Digital output register base 0x10
  Wire.write(high ? 1 : 0);
  Wire.endTransmission();
}

uint8_t CoreS3HAL::extioReadAll(uint8_t addr) {
  Wire.beginTransmission(addr);
  Wire.write(0x20); // Digital input bitmask register 0x20
  Wire.endTransmission(false);
  Wire.requestFrom(addr, static_cast<uint8_t>(1));
  return Wire.available() ? Wire.read() : 0xFF;
}

// Stubs for bit-banged TM1637 & MY9221 over EXT.IO2 #1 (verify timing on bench per HARDWARE_CHECKLIST.md)
void CoreS3HAL::writeClockTM1637(const char text[5], bool colon) {
  (void)text; (void)colon; (void)segGlyph('0');
}

void CoreS3HAL::writeRingMY9221(const float ringLed[24]) {
  (void)ringLed;
}

void CoreS3HAL::injectSerialBridge(int8_t pinA, int8_t pinB, bool add, BombInputs& inp) {
  PatchBridge br = { pinA, pinB };
  if (add) {
    if (inp.patchBridgeCount < 6) {
      inp.patchBridges[inp.patchBridgeCount++] = br;
      inp.hasPatchAdded = true;
      inp.patchAdded = br;
    }
  } else {
    for (uint8_t i = 0; i < inp.patchBridgeCount; ++i) {
      if (sameBridge(inp.patchBridges[i], br)) {
        for (uint8_t j = i; j + 1 < inp.patchBridgeCount; ++j) {
          inp.patchBridges[j] = inp.patchBridges[j + 1];
        }
        inp.patchBridgeCount--;
        inp.hasPatchRemoved = true;
        inp.patchRemoved = br;
        break;
      }
    }
  }
}

} // namespace bomb
