// ============================================================================
// firmware/cores3/src/hal/cores3_hal.cpp
// CoreS3 Hardware Driver Implementation (M5Unified, FastLED, DRV2605L, U8g2,
// EXT.IO2 0x45/0x46, TM1637, MY9221, Port B G8/G9, Port C UART Keypad).
// ============================================================================
#include "cores3_hal.h"
#include "../core/puzzles.h"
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
  cfg.output_power = true;
  M5.begin(cfg);
  M5.Power.setExtOutput(true); // Ensure 5V rail on Port A / B / C is energized!
  M5.Speaker.setVolume(160);

  Serial.begin(115200);
  // Set Port A pins explicitly BEFORE begin() so libraries calling bare Wire.begin() keep GPIO 2/1!
  Wire.setPins(PIN_PORTA_SDA, PIN_PORTA_SCL);
  Wire.begin(PIN_PORTA_SDA, PIN_PORTA_SCL, 400000);

  // Port B: Reed Switch (G9) + Daisy-chained 15-LED strip (G8)
  pinMode(PIN_REED_SWITCH, INPUT_PULLUP);
  FastLED.addLeds<WS2812B, PIN_LED_CHAIN, GRB>(leds, 15);
  FastLED.setBrightness(55); // Keep 15 LEDs < 200 mA on CoreS3 5V rail
  FastLED.clear(true);

  // Port C: Grove 12-Key Capacitive Touch Keypad (UART 9600 8N1)
  Serial2.begin(9600, SERIAL_8N1, PIN_KEYPAD_RX, PIN_KEYPAD_TX);

  // Probe & initialize Port A I2C peripherals
  reprobeI2c();

  // Mount onboard 16 MB Flash LittleFS for /nato/*.wav (501 KB total — no microSD needed!)
  // Optional microSD fallback (CoreS3 TF CS = GPIO 4) if a card is inserted.
  hasFs = LittleFS.begin(false);
  hasSd = hasFs ? false : SD.begin(GPIO_NUM_4, SPI, 25000000);
  Serial.printf("[HAL] Audio FS: %s\n", hasFs ? "LittleFS (onboard flash)" : (hasSd ? "microSD" : "none"));

  display.begin();
  calibrateGyroBias();
  runI2cScan();
}

void CoreS3HAL::initExtIo1() {
  // IO0-1: Encoder inputs, IO2-3: TM1637 Clock, IO4-5: MY9221 24-LED Ring, IO6-7: P9813 Morse RGB LED
  extioSetMode(I2C_ADDR_EXTIO1, 0, 0); // INPUT
  extioSetMode(I2C_ADDR_EXTIO1, 1, 0);
  for (uint8_t p = 2; p < 8; ++p) extioSetMode(I2C_ADDR_EXTIO1, p, 1); // OUTPUT
  // Idle states: TM1637 CLK/DIO high, MY9221 DCKI/DI low, P9813 CLK/DATA low
  extioWrite(I2C_ADDR_EXTIO1, 2, true);
  extioWrite(I2C_ADDR_EXTIO1, 3, true);
  for (uint8_t p = 4; p < 8; ++p) extioWrite(I2C_ADDR_EXTIO1, p, false);
  clockCacheValid = false;
  lastRingHash = 0xFFFFFFFFu;
  lastMorseRgbPacked = 0xFFFFFFFFu;
}

void CoreS3HAL::initExtIo2() {
  // IO0-3: Button switch inputs (Simon R/Y/B + Morse TX)
  for (uint8_t p = 0; p < 4; ++p) extioSetMode(I2C_ADDR_EXTIO2, p, 0); // INPUT
  // IO4-6: Simon R/Y/B LED digital outputs
  for (uint8_t p = 4; p < 7; ++p) {
    extioSetMode(I2C_ADDR_EXTIO2, p, 1); // OUTPUT
    extioWrite(I2C_ADDR_EXTIO2, p, false);
  }
  // IO7: Morse TX Mech Keycap WS2812 RGB LED (EXT.IO2 native RGB_LED_MODE = 4!)
  extioSetMode(I2C_ADDR_EXTIO2, 7, 4);
  extioWriteRgb(I2C_ADDR_EXTIO2, 7, 0, 0, 0);
  lastKeyRgbPacked = 0xFFFFFFFFu;
}

void CoreS3HAL::reprobeI2c() {
  const bool prevIo1  = hasExtIo1;
  const bool prevIo2  = hasExtIo2;
  const bool prevOled = hasOled;
  const bool prevDrv  = hasDrv;

  hasExtIo1 = i2cProbe(I2C_ADDR_EXTIO1);
  hasExtIo2 = i2cProbe(I2C_ADDR_EXTIO2);
  hasOled   = i2cProbe(I2C_ADDR_OLED);
  hasDrv    = i2cProbe(I2C_ADDR_HAPTIC);

  if (hasExtIo1 && !prevIo1) initExtIo1();
  if (hasExtIo2 && !prevIo2) initExtIo2();
  if (hasDrv && !prevDrv) {
    // Initialize DRV2605L directly on Port A Wire at 100 kHz in LRA mode + Auto-Calibration!
    // (Verified on hardware: Grove 105020011 is a ~220 Hz LRA coin; ERM mode fails DIAG & stalls.)
    Wire.setClock(100000);
    auto drvReg = [](uint8_t reg, uint8_t val) {
      Wire.beginTransmission(I2C_ADDR_HAPTIC);
      Wire.write(reg);
      Wire.write(val);
      Wire.endTransmission();
    };
    auto drvRead = [](uint8_t reg) -> uint8_t {
      Wire.beginTransmission(I2C_ADDR_HAPTIC);
      Wire.write(reg);
      Wire.endTransmission(false);
      Wire.requestFrom(I2C_ADDR_HAPTIC, static_cast<uint8_t>(1));
      return Wire.available() ? Wire.read() : 0xFF;
    };
    drvReg(0x01, 0x00); // Wake from standby
    delay(2);
    drvReg(0x02, 0x00); // RTPIN: 0
    drvReg(0x0D, 0x00); // OVERDRIVE offset
    drvReg(0x0E, 0x00); // SUSTAINPOS offset
    drvReg(0x0F, 0x00); // SUSTAINNEG offset
    drvReg(0x10, 0x00); // BRAKE offset
    drvReg(0x16, 0x58); // RATEDV: ~2.1V RMS closed-loop LRA
    drvReg(0x17, 0x98); // ODCLAMP: ~3.0V peak overdrive clamp
    drvReg(0x1A, 0xB6); // FEEDBACK: LRA mode (bit 7 = 1), 4x brake, med loop gain
    drvReg(0x1B, 0x92); // CONTROL1: drive_time tuned for ~220 Hz LRA
    drvReg(0x1C, 0xF5); // CONTROL2: bidir, 300us sample
    drvReg(0x1D, 0x80); // CONTROL3: closed-loop LRA
    drvReg(0x01, 0x07); // MODE: Auto-Calibration
    drvReg(0x0C, 0x01); // GO!
    uint32_t t0 = millis();
    while ((drvRead(0x0C) & 0x01) && (millis() - t0) < 1500) delay(10);
    const uint8_t st   = drvRead(0x00);
    const uint8_t lraP = drvRead(0x22);
    drvReg(0x01, 0x00); // MODE: internal trigger
    drvReg(0x03, 0x06); // LIBRARY: 6 (LRA ROM library)
    drvReg(0x04, 0x01); // WAVESEQ1: strong click
    drvReg(0x05, 0x00); // WAVESEQ2: end
    Wire.setClock(400000);
    Serial.printf("[HAL] DRV2605L LRA initialized on Port A (STATUS=0x%02X LRA_PER=%u)\n", st, lraP);
  }
  if (hasOled && !prevOled) {
    oled.setI2CAddress(static_cast<uint8_t>(I2C_ADDR_OLED << 1));
    oled.begin();
    oled.setPowerSave(0);
    oled.setContrast(255);
    oled.clearBuffer();
    oled.sendBuffer();
    // Restore 400 kHz clock on Port A Wire after U8g2 init
    Wire.setClock(400000);
    lastOledMask = 0xFF;
    Serial.println("[HAL] Bottom 0.96\" OLED initialized on Port A (0x3C)");
  }

  diagState.hasOled   = hasOled;
  diagState.hasExtIo1 = hasExtIo1;
  diagState.hasExtIo2 = hasExtIo2;
  diagState.hasDrv    = hasDrv;
  diagState.hasFs     = hasFs;
  diagState.hasSd     = hasSd;
}

bool CoreS3HAL::reprogramExtIo2To0x46() {
  if (i2cProbe(I2C_ADDR_EXTIO2)) {
    Serial.println("[SETIO2] ABORT: Device already responds at 0x46! Unplug #2 before running.");
    std::snprintf(diagState.statusMsg, sizeof(diagState.statusMsg), "SETIO2 ABORT: 0x46 ALREADY EXISTS");
    return false;
  }
  if (!i2cProbe(I2C_ADDR_EXTIO1)) {
    Serial.println("[SETIO2] ABORT: No EXT.IO2 found at 0x45! Plug ONLY EXT.IO2 #2 into Port A.");
    std::snprintf(diagState.statusMsg, sizeof(diagState.statusMsg), "SETIO2 FAIL: NO 0x45 FOUND");
    return false;
  }
  Serial.println("[SETIO2] Writing I2C address 0x46 to EXT.IO2 at 0x45 (reg 0xFF)...");
  Wire.beginTransmission(I2C_ADDR_EXTIO1);
  Wire.write(0xFF);            // EXT.IO2 I2C_ADDRESS_REG (persists in STM32 flash!)
  Wire.write(I2C_ADDR_EXTIO2); // 0x46
  Wire.endTransmission();
  delay(120);

  hasExtIo1 = false;
  hasExtIo2 = false;
  reprobeI2c();
  runI2cScan();
  if (hasExtIo2) {
    Serial.println("[SETIO2] SUCCESS! EXT.IO2 #2 is now permanently at 0x46. Label it with tape!");
    std::snprintf(diagState.statusMsg, sizeof(diagState.statusMsg), "SETIO2 OK! NOW AT 0x46");
    return true;
  }
  Serial.println("[SETIO2] WARNING: 0x46 did not respond immediately; power-cycle the unit & run SCAN.");
  std::snprintf(diagState.statusMsg, sizeof(diagState.statusMsg), "SETIO2 SENT - REPLUG & SCAN");
  return false;
}

void CoreS3HAL::runI2cScan() {
  reprobeI2c();
  Serial.println("[HAL] I2C Scan (Port A):");
  int count = 0;
  for (uint8_t addr = 0x08; addr < 0x78; ++addr) {
    if (i2cProbe(addr)) {
      const char* tag = "";
      if (addr == I2C_ADDR_OLED)   tag = " (Bottom 0.96\" OLED)";
      if (addr == I2C_ADDR_EXTIO1) tag = " (EXT.IO2 #1: Enc/Clk/Ring/Morse)";
      if (addr == I2C_ADDR_EXTIO2) tag = " (EXT.IO2 #2: Simon/TX Btns)";
      if (addr == I2C_ADDR_HAPTIC) tag = " (DRV2605L Haptic)";
      Serial.printf("  - 0x%02X%s\n", addr, tag);
      ++count;
    }
  }
  if (count == 0) Serial.println("  (no external Port A devices detected)");
  std::snprintf(diagState.statusMsg, sizeof(diagState.statusMsg), "I2C SCAN: %d DEV(S)", count);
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

  // 3. Simon Button LEDs + Morse Keycap RGB LED (EXT.IO2 #2 IO4-7)
  if (hasExtIo2) {
    for (int i = 0; i < 3; ++i) extioWrite(I2C_ADDR_EXTIO2, 4 + i, out.simonLed[i] > 0.3f);
    const uint32_t packed = (static_cast<uint32_t>(out.morseBtnLedRgb.r) << 16)
                          | (static_cast<uint32_t>(out.morseBtnLedRgb.g) << 8)
                          | static_cast<uint32_t>(out.morseBtnLedRgb.b);
    if (packed != lastKeyRgbPacked) {
      lastKeyRgbPacked = packed;
      extioWriteRgb(I2C_ADDR_EXTIO2, 7, out.morseBtnLedRgb.r, out.morseBtnLedRgb.g, out.morseBtnLedRgb.b);
    }
  }

  // 4. 4-Digit Clock, 24-LED Ring, Morse RGB LED (EXT.IO2 #1)
  if (hasExtIo1) {
    writeClockTM1637(out.clockText, out.clockColon);
    writeRingMY9221(out.ringLed);
    writeMorseLedP9813(out.morseLedRgb.r, out.morseLedRgb.g, out.morseLedRgb.b);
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
  Wire.setClock(100000);
  auto drvReg = [](uint8_t reg, uint8_t val) {
    Wire.beginTransmission(I2C_ADDR_HAPTIC);
    Wire.write(reg);
    Wire.write(val);
    Wire.endTransmission();
  };
  drvReg(0x01, 0x00); // Ensure out of standby / internal trigger
  drvReg(0x04, wf);   // WAVESEQ1
  drvReg(0x05, 0x00); // WAVESEQ2 end
  drvReg(0x0C, 0x01); // GO!
  Wire.setClock(400000);
}

// --- EXT.IO2 (M5Stack U011-B) official register helpers ---
void CoreS3HAL::extioSetMode(uint8_t addr, uint8_t pin, uint8_t mode) {
  Wire.beginTransmission(addr);
  Wire.write(0x00 + pin); // Mode register base 0x00 (0=IN, 1=OUT, 4=RGB)
  Wire.write(mode);
  Wire.endTransmission();
}

void CoreS3HAL::extioWrite(uint8_t addr, uint8_t pin, bool high) {
  Wire.beginTransmission(addr);
  Wire.write(0x10 + pin); // Digital output register base 0x10
  Wire.write(high ? 1 : 0);
  Wire.endTransmission();
}

void CoreS3HAL::extioWriteRgb(uint8_t addr, uint8_t pin, uint8_t r, uint8_t g, uint8_t b) {
  Wire.beginTransmission(addr);
  Wire.write(static_cast<uint8_t>(0x70 + pin * 3)); // RGB888 register base 0x70
  Wire.write(r);
  Wire.write(g);
  Wire.write(b);
  Wire.endTransmission();
}

uint8_t CoreS3HAL::extioReadAll(uint8_t addr) {
  // EXT.IO2 stores CH0..CH7 digital inputs as 8 separate 1-byte registers at 0x20..0x27!
  Wire.beginTransmission(addr);
  Wire.write(0x20);
  if (Wire.endTransmission(false) != 0) return 0xFF;
  const uint8_t got = Wire.requestFrom(addr, static_cast<uint8_t>(8));
  if (got < 8) return 0xFF;
  uint8_t mask = 0;
  for (uint8_t i = 0; i < 8; ++i) {
    if (Wire.read() != 0) mask |= static_cast<uint8_t>(1u << i);
  }
  return mask;
}

// --- TM1637 4-Digit 7-Segment Display (Grove 104030003) on EXT.IO2 #1 IO2(CLK) / IO3(DIO) ---
void CoreS3HAL::writeClockTM1637(const char text[5], bool colon) {
  if (!hasExtIo1) return;
  if (clockCacheValid && colon == lastClockColon && std::strncmp(text, lastClockText, 4) == 0) {
    return;
  }
  std::memcpy(lastClockText, text, 4);
  lastClockText[4] = '\0';
  lastClockColon = colon;
  clockCacheValid = true;

  constexpr uint8_t CLK = 2;
  constexpr uint8_t DIO = 3;
  auto startCond = [&]() {
    extioWrite(I2C_ADDR_EXTIO1, DIO, true);
    extioWrite(I2C_ADDR_EXTIO1, CLK, true);
    extioWrite(I2C_ADDR_EXTIO1, DIO, false);
    extioWrite(I2C_ADDR_EXTIO1, CLK, false);
  };
  auto stopCond = [&]() {
    extioWrite(I2C_ADDR_EXTIO1, CLK, false);
    extioWrite(I2C_ADDR_EXTIO1, DIO, false);
    extioWrite(I2C_ADDR_EXTIO1, CLK, true);
    extioWrite(I2C_ADDR_EXTIO1, DIO, true);
  };
  auto writeByte = [&](uint8_t b) {
    for (uint8_t i = 0; i < 8; ++i) {
      extioWrite(I2C_ADDR_EXTIO1, CLK, false);
      extioWrite(I2C_ADDR_EXTIO1, DIO, (b & (1u << i)) != 0);
      extioWrite(I2C_ADDR_EXTIO1, CLK, true);
    }
    // ACK cycle: release DIO to INPUT so TM1637 can pull low cleanly
    extioWrite(I2C_ADDR_EXTIO1, CLK, false);
    extioSetMode(I2C_ADDR_EXTIO1, DIO, 0);
    extioWrite(I2C_ADDR_EXTIO1, CLK, true);
    extioWrite(I2C_ADDR_EXTIO1, CLK, false);
    extioSetMode(I2C_ADDR_EXTIO1, DIO, 1);
  };

  startCond(); writeByte(0x40); stopCond(); // Auto-increment write mode
  startCond();
  writeByte(0xC0); // Start at digit 0
  for (int i = 0; i < 4; ++i) {
    uint8_t seg = segGlyph(text[i]);
    if (i == 1 && colon) seg |= 0x80; // Colon bit on digit 1
    writeByte(seg);
  }
  stopCond();
  startCond(); writeByte(0x8B); stopCond(); // Display ON, medium brightness (3/7)
}

// --- MY9221 24-LED Circular Ring (Grove 104030013) on EXT.IO2 #1 IO4(DCKI) / IO5(DI) ---
// Dual-edge clocking across 2 cascaded MY9221 chips (24 channels); skips redundant DI writes for speed!
void CoreS3HAL::writeRingMY9221(const float ringLed[24]) {
  if (!hasExtIo1) return;

  // Quantize to 8-bit levels & dirty-check hash
  uint8_t lvl[24];
  uint32_t hash = 2166136261u;
  for (int i = 0; i < 24; ++i) {
    float v = ringLed[i];
    if (v < 0.0f) v = 0.0f;
    if (v > 1.0f) v = 1.0f;
    lvl[i] = static_cast<uint8_t>(v * 255.0f + 0.5f);
    hash = (hash ^ lvl[i]) * 16777619u;
  }
  if (hash == lastRingHash) return;
  lastRingHash = hash;

  constexpr uint8_t DCKI = 4;
  constexpr uint8_t DI   = 5;
  bool clkState = false;
  int8_t lastDi = -1;
  extioWrite(I2C_ADDR_EXTIO1, DCKI, false);

  auto setDi = [&](bool bit) {
    int8_t v = bit ? 1 : 0;
    if (v != lastDi) {
      extioWrite(I2C_ADDR_EXTIO1, DI, bit);
      lastDi = v;
    }
  };
  auto send16 = [&](uint16_t word) {
    for (int b = 15; b >= 0; --b) {
      setDi(((word >> b) & 1u) != 0);
      clkState = !clkState;
      extioWrite(I2C_ADDR_EXTIO1, DCKI, clkState);
    }
  };

  // Chip 2 (LEDs 23..12) then Chip 1 (LEDs 11..0); cmd 0x0000 = 8-bit grayscale
  send16(0x0000);
  for (int i = 23; i >= 12; --i) send16(static_cast<uint16_t>(lvl[i]));
  send16(0x0000);
  for (int i = 11; i >= 0; --i)  send16(static_cast<uint16_t>(lvl[i]));

  // Latch pulse: hold DCKI steady >=220 us, then toggle DI high/low 4 times
  setDi(false);
  delayMicroseconds(260);
  for (int i = 0; i < 4; ++i) {
    extioWrite(I2C_ADDR_EXTIO1, DI, true);
    extioWrite(I2C_ADDR_EXTIO1, DI, false);
  }
}

// --- P9813 Chainable RGB LED V2.0 (Grove 104020048) on EXT.IO2 #1 IO6(CLK) / IO7(DATA) ---
void CoreS3HAL::writeMorseLedP9813(uint8_t r, uint8_t g, uint8_t b) {
  if (!hasExtIo1) return;
  const uint32_t packed = (static_cast<uint32_t>(r) << 16)
                        | (static_cast<uint32_t>(g) << 8)
                        | static_cast<uint32_t>(b);
  if (packed == lastMorseRgbPacked) return;
  lastMorseRgbPacked = packed;

  constexpr uint8_t CLK  = 6;
  constexpr uint8_t DATA = 7;
  int8_t lastData = -1;
  auto sendByte = [&](uint8_t val) {
    for (int i = 7; i >= 0; --i) {
      int8_t bit = (val & (1u << i)) ? 1 : 0;
      if (bit != lastData) {
        extioWrite(I2C_ADDR_EXTIO1, DATA, bit != 0);
        lastData = bit;
      }
      extioWrite(I2C_ADDR_EXTIO1, CLK, true);
      extioWrite(I2C_ADDR_EXTIO1, CLK, false);
    }
  };

  const uint8_t flag = static_cast<uint8_t>(
    0xC0u | ((~b & 0xC0u) >> 2) | ((~g & 0xC0u) >> 4) | ((~r & 0xC0u) >> 6)
  );
  // Start frame (32 zero bits), color packet, end frame (32 zero bits)
  for (int i = 0; i < 4; ++i) sendByte(0x00);
  sendByte(flag);
  sendByte(b);
  sendByte(g);
  sendByte(r);
  for (int i = 0; i < 4; ++i) sendByte(0x00);
}

// ============================================================================
// --- INTERACTIVE DIAG / HARDWARE BRING-UP & CALIBRATION MODE ---
// ============================================================================
void CoreS3HAL::diagEnter() {
  diagState = DiagSnapshot{};
  diagLedMode = 0;
  diagRingMode = 0;
  diagRingIdx = 0;
  diagAnimMs = 0;
  diagDisplayMs = 0;
  reprobeI2c();
  FastLED.clear(true);
  if (hasExtIo1) {
    float z[24] = {};
    writeRingMY9221(z);
    writeClockTM1637("8888", true);
    writeMorseLedP9813(0, 0, 0);
  }
  if (hasOled) diagTestOled();
  std::snprintf(diagState.statusMsg, sizeof(diagState.statusMsg), "DIAG ACTIVE - TYPE HELP");
  display.renderDiag(diagState);
}

void CoreS3HAL::diagResetPeak() {
  diagState.peakOmegaDegS = 0.0f;
  diagState.encCount = 0;
}

void CoreS3HAL::diagSetLedMode(uint8_t mode) {
  diagLedMode = mode;
  static const char* NAMES[5] = { "OFF", "RED", "GRN", "BLU", "CHASE" };
  std::snprintf(diagState.ledLabel, sizeof(diagState.ledLabel), "%s", NAMES[mode < 5 ? mode : 0]);
  std::snprintf(diagState.statusMsg, sizeof(diagState.statusMsg), "LED15 -> %s (5+10 CHAIN)", diagState.ledLabel);
  if (mode == 0) {
    FastLED.clear(true);
  } else if (mode <= 3) {
    CRGB c = (mode == 1) ? CRGB::Red : ((mode == 2) ? CRGB::Green : CRGB::Blue);
    for (int i = 0; i < 15; ++i) leds[i] = c;
    FastLED.show();
  }
  Serial.printf("[DIAG] LED15 mode -> %s (check pixels 0-4 and 5-14 match color!)\n", diagState.ledLabel);
}

void CoreS3HAL::diagSetRingMode(uint8_t mode, int8_t idx) {
  diagRingMode = mode;
  diagRingIdx = static_cast<int8_t>((idx % 24 + 24) % 24);
  if (mode == 0) {
    std::snprintf(diagState.ringLabel, sizeof(diagState.ringLabel), "OFF");
    float z[24] = {};
    writeRingMY9221(z);
  } else if (mode == 1) {
    std::snprintf(diagState.ringLabel, sizeof(diagState.ringLabel), "BLINK #%d", diagRingIdx);
    std::snprintf(diagState.statusMsg, sizeof(diagState.statusMsg), "RING BLINK LED #%d (MARK 12:00!)", diagRingIdx);
  } else if (mode == 2) {
    std::snprintf(diagState.ringLabel, sizeof(diagState.ringLabel), "LED #%d", diagRingIdx);
    float r[24] = {};
    r[diagRingIdx] = 1.0f;
    writeRingMY9221(r);
  } else if (mode == 3) {
    std::snprintf(diagState.ringLabel, sizeof(diagState.ringLabel), "SWEEP");
    std::snprintf(diagState.statusMsg, sizeof(diagState.statusMsg), "RING SWEEPING 0..23 CW");
  }
  Serial.printf("[DIAG] 24-LED Ring -> %s (IO1 present=%d)\n", diagState.ringLabel, hasExtIo1 ? 1 : 0);
}

void CoreS3HAL::diagSetClock(const char text[5], bool colon) {
  writeClockTM1637(text, colon);
  std::snprintf(diagState.statusMsg, sizeof(diagState.statusMsg), "CLK -> %.4s %s", text, colon ? "(COLON)" : "");
  Serial.printf("[DIAG] 4-Digit Clock -> %.4s colon=%d (IO1 present=%d)\n", text, colon ? 1 : 0, hasExtIo1 ? 1 : 0);
}

void CoreS3HAL::diagSetMorseRgb(uint8_t r, uint8_t g, uint8_t b) {
  writeMorseLedP9813(r, g, b);
  if (hasExtIo2) extioWriteRgb(I2C_ADDR_EXTIO2, 7, r, g, b);
  std::snprintf(diagState.statusMsg, sizeof(diagState.statusMsg), "MORSE RGB (%u,%u,%u)", r, g, b);
  Serial.printf("[DIAG] Morse P9813 + TX Keycap RGB -> (%u,%u,%u)\n", r, g, b);
}

void CoreS3HAL::diagTestOled() {
  if (!hasOled) {
    Serial.println("[DIAG] Bottom OLED (0x3C) not detected!");
    std::snprintf(diagState.statusMsg, sizeof(diagState.statusMsg), "NO OLED AT 0x3C");
    return;
  }
  oled.clearBuffer();
  // Full perimeter border + center crosshair so you can visually center glass in bottom window!
  oled.drawFrame(0, 0, 128, 64);
  oled.drawFrame(2, 2, 124, 60);
  oled.drawHLine(0, 32, 128);
  oled.drawVLine(64, 0, 64);
  oled.setFont(u8g2_font_7x14B_tr);
  oled.drawStr(14, 14, "VH96 OLED OK");
  oled.setFont(u8g2_font_6x12_tr);
  oled.drawStr(16, 48, "CENTER IN WINDOW");
  oled.sendBuffer();
  lastOledMask = 0xFF;
  std::snprintf(diagState.statusMsg, sizeof(diagState.statusMsg), "OLED ALIGN PATTERN SENT");
  Serial.println("[DIAG] Bottom OLED: drew border + crosshair alignment pattern.");
}

void CoreS3HAL::diagBuzz(uint8_t waveformId) {
  if (!hasDrv) {
    Serial.println("[DIAG] DRV2605L Haptic (0x5A) not detected!");
    std::snprintf(diagState.statusMsg, sizeof(diagState.statusMsg), "NO HAPTIC AT 0x5A");
    return;
  }
  Wire.setClock(100000); // Safe 100 kHz for Grove Haptic Motor I2C level shifter
  auto drvWrite = [](uint8_t reg, uint8_t val) -> uint8_t {
    Wire.beginTransmission(I2C_ADDR_HAPTIC);
    Wire.write(reg);
    Wire.write(val);
    return Wire.endTransmission();
  };
  auto drvRead = [](uint8_t reg) -> uint8_t {
    Wire.beginTransmission(I2C_ADDR_HAPTIC);
    Wire.write(reg);
    Wire.endTransmission(false);
    Wire.requestFrom(I2C_ADDR_HAPTIC, static_cast<uint8_t>(1));
    return Wire.available() ? Wire.read() : 0xFF;
  };
  uint8_t err = 0;
  err |= drvWrite(0x01, 0x00);       // Ensure out of standby
  delay(2);                          // Wakeup settle time
  err |= drvWrite(0x04, waveformId); // WAVESEQ1
  err |= drvWrite(0x05, 0x00);       // WAVESEQ2 end
  err |= drvWrite(0x0C, 0x01);       // GO!
  const uint8_t st   = drvRead(0x00);
  const uint8_t mode = drvRead(0x01);
  const uint8_t lib  = drvRead(0x03);
  const uint8_t go   = drvRead(0x0C);
  const uint8_t fb   = drvRead(0x1A);
  const uint8_t vbat = drvRead(0x21);
  Wire.setClock(400000);
  const float volts = static_cast<float>(vbat) * 5.6f / 255.0f;
  std::snprintf(diagState.statusMsg, sizeof(diagState.statusMsg), "BUZZ WF#%u ST=%02X %.1fV", waveformId, st, volts);
  Serial.printf("[DIAG] DRV2605L WF#%u err=%u STATUS=0x%02X MODE=0x%02X LIB=%u GO=%u FB=0x%02X VBAT=%.2fV\n",
    waveformId, err, st, mode, lib, go, fb, volts);
}

void CoreS3HAL::diagBuzzTest() {
  if (!hasDrv) {
    Serial.println("[DIAG] DRV2605L Haptic (0x5A) not detected!");
    return;
  }
  Wire.setClock(100000);
  auto drvWrite = [](uint8_t reg, uint8_t val) -> uint8_t {
    Wire.beginTransmission(I2C_ADDR_HAPTIC);
    Wire.write(reg);
    Wire.write(val);
    return Wire.endTransmission();
  };
  auto drvRead = [](uint8_t reg) -> uint8_t {
    Wire.beginTransmission(I2C_ADDR_HAPTIC);
    Wire.write(reg);
    Wire.endTransmission(false);
    Wire.requestFrom(I2C_ADDR_HAPTIC, static_cast<uint8_t>(1));
    return Wire.available() ? Wire.read() : 0xFF;
  };
  auto waitGoClear = [&](uint32_t maxMs) {
    uint32_t t0 = millis();
    while ((drvRead(0x0C) & 0x01) && (millis() - t0) < maxMs) delay(10);
  };

  Serial.println("[BUZZTEST] === DRV2605L Full Hardware Diagnostic ===");
  drvWrite(0x01, 0x00); // Wake from standby
  delay(2);
  uint8_t st0 = drvRead(0x00);
  float v0 = static_cast<float>(drvRead(0x21)) * 5.6f / 255.0f;
  Serial.printf("[BUZZTEST] Initial: STATUS=0x%02X (ID=%u) VBAT=%.2fV\n", st0, (st0 >> 5) & 7, v0);

  // Step 1: Built-in Hardware Diagnostic (MODE=0x06)
  drvWrite(0x01, 0x06);
  drvWrite(0x0C, 0x01);
  waitGoClear(1000);
  uint8_t stDiag = drvRead(0x00);
  Serial.printf("[BUZZTEST] Step 1 HW Diag: STATUS=0x%02X (DIAG_FAIL=%u OC=%u OVERTEMP=%u)\n",
    stDiag, (stDiag >> 3) & 1, stDiag & 1, (stDiag >> 1) & 1);

  // Step 2: Test A — ERM Open-Loop strong waveform (#16 = 1s alert)
  Serial.println("[BUZZTEST] Step 2: ERM Open-Loop WF #16 (1s)...");
  drvWrite(0x01, 0x00);
  drvWrite(0x03, 0x01); // ERM Lib 1
  drvWrite(0x16, 0x60); // RATEDV
  drvWrite(0x17, 0xA5); // ODCLAMP ~3.5V open-loop
  drvWrite(0x1A, 0x36); // ERM
  drvWrite(0x1D, 0xA0); // ERM Open-Loop (default high bits + bit5=1)
  drvWrite(0x04, 16);
  drvWrite(0x05, 0x00);
  drvWrite(0x0C, 0x01);
  waitGoClear(1200);
  delay(300);

  // Step 3: Test B — LRA Auto-Cal + LRA Library 6 waveform (#16 = 1s alert)
  Serial.println("[BUZZTEST] Step 3: LRA Auto-Cal + LRA Lib 6 WF #16 (1s)...");
  drvWrite(0x16, 0x53); // RATEDV ~2.0V
  drvWrite(0x17, 0x89); // ODCLAMP ~3.0V
  drvWrite(0x1A, 0xB6); // LRA mode (bit7=1)
  drvWrite(0x1B, 0x93); // CONTROL1
  drvWrite(0x1C, 0xF5); // CONTROL2
  drvWrite(0x1D, 0x80); // CONTROL3 (closed-loop LRA)
  drvWrite(0x01, 0x07); // Auto-Calibration mode
  drvWrite(0x0C, 0x01);
  waitGoClear(1500);
  uint8_t stCal = drvRead(0x00);
  uint8_t comp  = drvRead(0x18);
  uint8_t bemf  = drvRead(0x19);
  uint8_t lraP  = drvRead(0x22);
  Serial.printf("[BUZZTEST] LRA AutoCal: STATUS=0x%02X (FAIL=%u) COMP=0x%02X BEMF=0x%02X LRA_PER=%u\n",
    stCal, (stCal >> 3) & 1, comp, bemf, lraP);
  drvWrite(0x01, 0x00); // Internal trigger
  drvWrite(0x03, 0x06); // LRA Library 6!
  drvWrite(0x04, 16);
  drvWrite(0x05, 0x00);
  drvWrite(0x0C, 0x01);
  waitGoClear(1200);
  delay(300);

  // Step 4: Test C — Direct RTP raw drive (ERM open-loop full drive for 400ms)
  Serial.println("[BUZZTEST] Step 4: Direct RTP raw drive (400ms)...");
  drvWrite(0x1A, 0x36); // ERM
  drvWrite(0x1D, 0xA0); // ERM Open-Loop
  drvWrite(0x17, 0xA5);
  drvWrite(0x01, 0x05); // RTP mode
  drvWrite(0x02, 0x7F); // +100% drive
  delay(400);
  drvWrite(0x02, 0x00);
  drvWrite(0x01, 0x00);
  // Restore LRA mode so subsequent BUZZ commands work properly
  drvWrite(0x16, 0x58);
  drvWrite(0x17, 0x98);
  drvWrite(0x1A, 0xB6);
  drvWrite(0x1B, 0x92);
  drvWrite(0x1D, 0x80);
  drvWrite(0x03, 0x06);
  drvWrite(0x01, 0x00);
  uint8_t stEnd = drvRead(0x00);
  float vEnd = static_cast<float>(drvRead(0x21)) * 5.6f / 255.0f;
  Serial.printf("[BUZZTEST] Done! Final STATUS=0x%02X VBAT=%.2fV (restored LRA Lib 6)\n", stEnd, vEnd);
  Wire.setClock(400000);
}

void CoreS3HAL::diagPlayWav(char ch) {
  playNatoWav(ch, 1.0f);
  std::snprintf(diagState.statusMsg, sizeof(diagState.statusMsg), "PLAY WAV '%c'", ch);
  Serial.printf("[DIAG] Playing NATO WAV '%c' (LittleFS=%d SD=%d)\n", ch, hasFs ? 1 : 0, hasSd ? 1 : 0);
}

void CoreS3HAL::diagTick(uint32_t dtMs) {
  M5.update();
  diagAnimMs += dtMs;
  diagDisplayMs += dtMs;

  // Touching CoreS3 screen in DIAG mode re-scans I2C + zeroes peak omega!
  auto td = M5.Touch.getDetail();
  const bool touched = td.isPressed();
  if (touched && !diagPrevTouch) {
    diagResetPeak();
    runI2cScan();
    M5.Speaker.tone(1200, 30);
  }
  diagPrevTouch = touched;

  // 1. Reed Switch
  const bool prevReed = diagState.lidClosed;
  diagState.lidClosed = (digitalRead(PIN_REED_SWITCH) == LOW);
  if (diagState.lidClosed != prevReed) {
    Serial.printf("[DIAG] Reed G9 -> %s\n", diagState.lidClosed ? "CLOSED (magnet)" : "OPEN");
  }

  // 2. BMI270 IMU (no haptic blanking in DIAG so you can measure raw vibration leakage!)
  if (M5.Imu.update()) {
    auto d = M5.Imu.getImuData();
    const float gx = d.gyro.x - gyroBiasX;
    const float gy = d.gyro.y - gyroBiasY;
    const float gz = d.gyro.z - gyroBiasZ;
    const float rawOmega = std::sqrt(gx * gx + gy * gy + gz * gz);
    filteredOmega = filteredOmega * 0.70f + rawOmega * 0.30f;
    diagState.omegaDegS = filteredOmega;
    if (filteredOmega > diagState.peakOmegaDegS) diagState.peakOmegaDegS = filteredOmega;

    const float accMag = std::sqrt(d.accel.x * d.accel.x + d.accel.y * d.accel.y + d.accel.z * d.accel.z);
    if (accMag > 0.2f) {
      float cosA = d.accel.z / accMag;
      if (cosA < -1.0f) cosA = -1.0f;
      if (cosA >  1.0f) cosA =  1.0f;
      diagState.tiltDeg = std::acos(cosA) * (180.0f / 3.14159265f);
    }
  }

  // 3. Rotary Encoder (EXT.IO2 #1 IO0-1)
  if (hasExtIo1) {
    uint8_t bits = extioReadAll(I2C_ADDR_EXTIO1);
    uint8_t ab = bits & 0x03;
    static constexpr int8_t QTABLE[16] = {
       0, -1,  1,  0,
       1,  0,  0, -1,
      -1,  0,  0,  1,
       0,  1, -1,  0
    };
    int8_t delta = QTABLE[(prevEncAB << 2) | ab];
    prevEncAB = ab;
    diagState.encRawAB = ab;
    if (delta != 0) {
      diagState.encCount += delta;
      Serial.printf("[DIAG] Encoder delta=%+d count=%ld (AB=%u%u)\n",
        delta, static_cast<long>(diagState.encCount), (ab >> 1) & 1, ab & 1);
    }
  }

  // 4. Simon R/Y/B + Morse TX Buttons (EXT.IO2 #2 IO0-3) -> mirror each button to its own LED!
  if (hasExtIo2) {
    uint8_t bits = extioReadAll(I2C_ADDR_EXTIO2);
    for (int i = 0; i < 4; ++i) {
      bool dn = ((bits >> i) & 1u) == 0;
      if (dn != diagState.btnDown[i]) {
        diagState.btnDown[i] = dn;
        Serial.printf("[DIAG] Button %d (%s) -> %s\n", i,
          i == 0 ? "SIM_R" : (i == 1 ? "SIM_Y" : (i == 2 ? "SIM_B" : "MORSE_TX")),
          dn ? "DOWN" : "UP");
        if (i < 3) {
          extioWrite(I2C_ADDR_EXTIO2, 4 + i, dn);
        } else {
          extioWriteRgb(I2C_ADDR_EXTIO2, 7, dn ? 0 : 0, dn ? 180 : 0, dn ? 255 : 0);
        }
      }
    }
  }

  // 5. 12-Key Keypad (Port C UART)
  while (Serial2.available() > 0) {
    uint8_t raw = static_cast<uint8_t>(Serial2.read());
    char k = decodeKeypadByte(raw);
    diagState.lastKeyHex = raw;
    if (k != 0) diagState.lastKey = k;
    Serial.printf("[DIAG] Keypad UART byte=0x%02X -> '%c'\n", raw, k ? k : '?');
    M5.Speaker.tone(920, 30);
  }

  // 6. Animated 15-LED chase mode (mode 4)
  if (diagLedMode == 4 && (diagAnimMs % 120) < dtMs) {
    int pos = static_cast<int>((diagAnimMs / 120) % 15);
    FastLED.clear();
    leds[pos] = (pos < 5) ? CRGB::Red : CRGB::Green;
    FastLED.show();
  }

  // 7. Animated 24-LED Ring modes (1 = blink idx, 3 = sweep 0..23)
  if (hasExtIo1 && (diagRingMode == 1 || diagRingMode == 3)) {
    float r[24] = {};
    if (diagRingMode == 1) {
      bool on = ((diagAnimMs / 350) % 2) == 0;
      if (on) r[diagRingIdx] = 1.0f;
      writeRingMY9221(r);
    } else if (diagRingMode == 3) {
      int pos = static_cast<int>((diagAnimMs / 300) % 24);
      r[pos] = 1.0f;
      std::snprintf(diagState.ringLabel, sizeof(diagState.ringLabel), "SWEEP #%d", pos);
      writeRingMY9221(r);
    }
  }

  // 8. Refresh CoreS3 DIAG screen at ~10 Hz
  if (diagDisplayMs >= 100) {
    diagDisplayMs = 0;
    display.renderDiag(diagState);
  }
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
