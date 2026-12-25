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
  cfg.output_power = false; // Hold Port A 5V off briefly to cold-reset ATtiny1616 keypad baseline!
  M5.begin(cfg);
  M5.Power.setBatteryCharge(true); // Explicitly enable internal LiPo battery charging!
  M5.Power.setExtOutput(false);
  pinMode(PIN_PORTA_SDA, INPUT);
  pinMode(PIN_PORTA_SCL, INPUT);
  delay(500);                      // Fully discharge Port A 5V/3V3 rail -> fresh keypad zero-state!
  M5.Power.setExtOutput(true);     // Energize 5V rail on Port A / B / C!
  M5.Speaker.setVolume(235);

  Serial.begin(115200);
  // Set Port A pins explicitly BEFORE begin() so libraries calling bare Wire.begin() keep GPIO 2/1!
  // Keep Port A at 100 kHz (C6 bridge, EXT.IO2, and DRV2605L all run reliably at 100 kHz;
  // avoids per-tick Wire.setClock() reconfiguration overhead!).
  Wire.setPins(PIN_PORTA_SDA, PIN_PORTA_SCL);
  Wire.begin(PIN_PORTA_SDA, PIN_PORTA_SCL, 100000);

  // Port B: Reed Switch (G9) + Daisy-chained 15-LED strip (G8)
  pinMode(PIN_REED_SWITCH, INPUT_PULLUP);
  FastLED.addLeds<WS2812B, PIN_LED_CHAIN, GRB>(leds, 15);
  FastLED.setBrightness(55); // Keep 15 LEDs < 200 mA on CoreS3 5V rail
  FastLED.clear(true);

  // Port C: Grove 12-Key Capacitive Touch Keypad (UART 9600 8N1)
  Serial2.begin(9600, SERIAL_8N1, PIN_KEYPAD_RX, PIN_KEYPAD_TX);

  // Mount onboard 16 MB Flash LittleFS for /nato/*.wav (501 KB total — no microSD needed!)
  // Optional microSD fallback (CoreS3 TF CS = GPIO 4) if a card is inserted.
  hasFs = LittleFS.begin(false);
  hasSd = hasFs ? false : SD.begin(GPIO_NUM_4, SPI, 25000000);
  Serial.printf("[HAL] Audio FS: %s\n", hasFs ? "LittleFS (onboard flash)" : (hasSd ? "microSD" : "none"));

  // Init display & calibrate BMI270 FIRST while Port A MCUs (ESP32-C6 0x30 & EXT.IO2 0x45) cold-boot!
  display.begin();
  calibrateGyroBias();

  // Wait up to 900 ms for ESP32-C6 IO Bridge (0x30) to finish booting on cold Port A power
  // (breaks immediately in <1 ms if already awake), preventing 0x45 from mis-initing as legacy EXT.IO2 #1.
  const uint32_t c6WaitStart = millis();
  while (!i2cProbe(I2C_ADDR_C6_IO) && (millis() - c6WaitStart) < 900u) {
    delay(40);
  }
  runI2cScan();
}

void CoreS3HAL::flushKeypadQueue() {
  // Drain stale bytes queued in C6 FIFO (or Port C UART) during boot/upload/DIAG
  if (hasC6Io) {
    int8_t d = 0; uint8_t ab = 3; bool reed = false; uint8_t k = 0;
    for (int i = 0; i < 16; ++i) {
      if (!pollC6Status(d, ab, reed, k) || k == 0) break;
    }
  }
  while (Serial2.available() > 0) Serial2.read();
}

void CoreS3HAL::powerCyclePortA() {
  Serial.println("[HAL] Power-cycling Port A 5V rail (re-zeroing 12-key capacitive keypad + C6)...");
  std::snprintf(diagState.statusMsg, sizeof(diagState.statusMsg), "RESETTING BUS/KEYPAD...");
  display.renderDiag(diagState);

  // Release I2C lines first so SDA/SCL pull-ups cannot back-feed the 3.3V rail while 5V is off
  Wire.end();
  pinMode(PIN_PORTA_SDA, INPUT);
  pinMode(PIN_PORTA_SCL, INPUT);
  M5.Power.setExtOutput(false);
  delay(350);

  // Restore Port A 5V rail & I2C bus
  M5.Power.setExtOutput(true);
  delay(50);
  Wire.setPins(PIN_PORTA_SDA, PIN_PORTA_SCL);
  Wire.begin(PIN_PORTA_SDA, PIN_PORTA_SCL, 100000);

  // Force full re-initialization of all Port A peripherals after cold reboot
  hasC6Io = hasExtIo1 = hasExtIo2 = hasOled = hasDrv = false;
  btnExtIoAddr = 0;
  clockCacheValid = false;
  lastRingHash = 0xFFFFFFFFu;
  lastStripHash = 0xFFFFFFFFu;
  lastMorseRgbPacked = 0xFFFFFFFFu;
  lastKeyRgbPacked = 0xFFFFFFFFu;
  lastSimonLedMask = 0xFF;
  lastOledMask = 0xFF;

  const uint32_t t0 = millis();
  while (!i2cProbe(I2C_ADDR_C6_IO) && (millis() - t0) < 1200u) {
    delay(40);
  }
  runI2cScan();
  if (hasOled && diagState.togOled) diagTestOled();
  delay(150);
  flushKeypadQueue(); // Discard ATtiny1616 cold-boot phantom burst (4/5/7)
  std::snprintf(diagState.statusMsg, sizeof(diagState.statusMsg), "KEYPAD + BUS RESET OK");
  Serial.println("[HAL] Port A power-cycle complete (keypad baseline re-zeroed).");
}

void CoreS3HAL::initExtIo1() {
  // IO0-1: Encoder inputs, IO2-3: TM1637 Clock, IO4-5: MY9221 24-LED Ring, IO6-7: P9813 Morse RGB LED
  Wire.setClock(100000);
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

void CoreS3HAL::initExtIo2(uint8_t addr) {
  Wire.setClock(100000);
  // Adjacent button/LED pairs:
  //   IO0/1 = Simon RED   (Btn IN / LED OUT)
  //   IO2/3 = Simon YELLOW(Btn IN / LED OUT)
  //   IO4/5 = Simon BLUE  (Btn IN / LED OUT)
  //   IO6/7 = Morse TX    (Btn IN / WS2812 RGB_LED_MODE=4)
  for (uint8_t p = 0; p < 8; p += 2) extioSetMode(addr, p, 0); // Even pins: Button INPUT
  for (uint8_t p = 1; p < 7; p += 2) {
    extioSetMode(addr, p, 1); // Odd pins 1, 3, 5: Simon LED OUTPUT
    extioWrite(addr, p, false);
  }
  // IO7: Morse TX Mech Keycap WS2812 RGB LED (EXT.IO2 native RGB_LED_MODE = 4!)
  extioSetMode(addr, 7, 4);
  extioWriteRgb(addr, 7, 0, 0, 0);
  Wire.setClock(100000);
  lastKeyRgbPacked = 0xFFFFFFFFu;
  lastSimonLedMask = 0xFF;
}

void CoreS3HAL::reprobeI2c() {
  const bool prevC6   = hasC6Io;
  const bool prevIo1  = hasExtIo1;
  const uint8_t prevBtnAddr = btnExtIoAddr;
  const bool prevOled = hasOled;
  const bool prevDrv  = hasDrv;

  Wire.setClock(100000);
  hasC6Io   = i2cProbe(I2C_ADDR_C6_IO);
  hasExtIo1 = i2cProbe(I2C_ADDR_EXTIO1);
  hasExtIo2 = i2cProbe(I2C_ADDR_EXTIO2);
  hasOled   = i2cProbe(I2C_ADDR_OLED);
  hasDrv    = i2cProbe(I2C_ADDR_HAPTIC);

  // When ESP32-C6 Bridge (0x30) is present, it owns Encoder/Clock/Ring/MorseLED,
  // so ANY single EXT.IO2 (0x46 or default 0x45!) automatically runs the 4 illuminated buttons!
  if (hasExtIo2) {
    btnExtIoAddr = I2C_ADDR_EXTIO2;
  } else if (hasC6Io && hasExtIo1) {
    btnExtIoAddr = I2C_ADDR_EXTIO1;
  } else {
    btnExtIoAddr = 0;
  }

  if (hasC6Io && !prevC6) {
    clockCacheValid = false;
    lastRingHash = 0xFFFFFFFFu;
    lastStripHash = 0xFFFFFFFFu;
    lastMorseRgbPacked = 0xFFFFFFFFu;
    Serial.println("[HAL] ESP32-C6 IO Bridge detected on Port A (0x30: Enc/Clk/Ring/Morse/Reed/LED15/Keypad)");
  }
  if (!hasC6Io && hasExtIo1 && !prevIo1) initExtIo1();
  if (btnExtIoAddr != 0 && btnExtIoAddr != prevBtnAddr) {
    initExtIo2(btnExtIoAddr);
    Serial.printf("[HAL] EXT.IO2 Buttons initialized at 0x%02X (Simon R/Y/B + Morse TX)\n", btnExtIoAddr);
  }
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
    drvReg(0x01, 0x00); // Wake from standby
    delay(2);
    drvReg(0x02, 0x00); // RTPIN: 0
    drvReg(0x0D, 0x00); // OVERDRIVE offset
    drvReg(0x0E, 0x00); // SUSTAINPOS offset
    drvReg(0x0F, 0x00); // SUSTAINNEG offset
    drvReg(0x10, 0x00); // BRAKE offset
    drvReg(0x16, 0x78); // RATEDV: Hot closed-loop LRA (Tier 2 verified strongest)
    drvReg(0x17, 0xC0); // ODCLAMP: ~3.8V peak overdrive clamp
    drvReg(0x1A, 0xB6); // FEEDBACK: LRA mode (bit 7 = 1), 4x brake, med loop gain
    drvReg(0x1B, 0x92); // CONTROL1: drive_time tuned for ~212-220 Hz LRA
    drvReg(0x1C, 0xC5); // CONTROL2: bidir, shortest 150us BEMF sample dead-time
    drvReg(0x1D, 0x80); // CONTROL3: closed-loop LRA
    drvReg(0x01, 0x00); // MODE: internal trigger (skip boot auto-cal buzz; use measured drvLraPeriod=48)
    drvReg(0x03, 0x06); // LIBRARY: 6 (LRA ROM library)
    drvReg(0x04, 0x01); // WAVESEQ1: strong click
    drvReg(0x05, 0x00); // WAVESEQ2: end
    Serial.printf("[HAL] DRV2605L LRA (Tier 2 Hot) initialized silently on Port A (LRA_PER=%u)\n", drvLraPeriod);
  }
  if (hasOled && !prevOled) {
    oled.setI2CAddress(static_cast<uint8_t>(I2C_ADDR_OLED << 1));
    oled.begin();
    oled.setPowerSave(0);
    oled.setContrast(255);
    oled.clearBuffer();
    oled.sendBuffer();
    // Restore 100 kHz clock on Port A Wire after U8g2 init
    Wire.setClock(100000);
    lastOledMask = 0xFF;
    Serial.println("[HAL] Bottom 0.96\" OLED initialized on Port A (0x3C)");
  }

  diagState.hasOled   = hasOled;
  diagState.hasC6Io   = hasC6Io;
  diagState.hasExtIo1 = hasC6Io || hasExtIo1;
  diagState.hasExtIo2 = (btnExtIoAddr != 0);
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
      if (addr == I2C_ADDR_C6_IO)  tag = " (ESP32-C6 IO Bridge: Enc/Clk/Ring/Morse)";
      if (addr == I2C_ADDR_OLED)   tag = " (Bottom 0.96\" OLED)";
      if (addr == I2C_ADDR_EXTIO1) tag = hasC6Io ? " (EXT.IO2: Simon/TX Btns)" : " (EXT.IO2 #1: Enc/Clk/Ring/Morse)";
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
  // Let BMI270 settle briefly after power-on / reset
  delay(150);
  float sx = 0, sy = 0, sz = 0;
  float ax = 0, ay = 0, az = 0;
  constexpr int N = 60;
  int valid = 0;

  // Reject transient motion spikes if user is still plugging USB / placing box down
  const uint32_t deadline = millis() + 1200;
  while (valid < N && millis() < deadline) {
    M5.Imu.update();
    auto d = M5.Imu.getImuData();
    const float gMag = std::sqrt(d.gyro.x * d.gyro.x + d.gyro.y * d.gyro.y + d.gyro.z * d.gyro.z);
    if (gMag < 25.0f) {
      sx += d.gyro.x; sy += d.gyro.y; sz += d.gyro.z;
      ax += d.accel.x; ay += d.accel.y; az += d.accel.z;
      ++valid;
    }
    delay(5);
  }
  if (valid >= 10) {
    gyroBiasX = sx / valid;
    gyroBiasY = sy / valid;
    gyroBiasZ = sz / valid;
    const float am = std::sqrt(ax * ax + ay * ay + az * az);
    if (am > 0.2f) {
      refAccX = ax / am;
      refAccY = ay / am;
      refAccZ = az / am;
      float avgMag = am / static_cast<float>(valid);
      if (avgMag < 0.85f) avgMag = 0.85f;
      if (avgMag > 1.15f) avgMag = 1.15f;
      refAccMag = avgMag;
    }
  }
  filteredOmega = 0.0f;
  imuWarmupMs = 800; // 0.8s grace window after calibration
  Serial.printf("[HAL] BMI270 Calibrated (%d samples): gyroBias=(%.2f, %.2f, %.2f) d/s | refUp=(%.3f, %.3f, %.3f) | refG=%.3f\n",
    valid, gyroBiasX, gyroBiasY, gyroBiasZ, refAccX, refAccY, refAccZ, refAccMag);
}

bool CoreS3HAL::pollC6Status(int8_t& encDeltaOut, uint8_t& rawAbOut, bool& reedClosedOut, uint8_t& keypadRawOut) {
  encDeltaOut = 0;
  rawAbOut = 3;
  reedClosedOut = false;
  keypadRawOut = 0;
  if (!hasC6Io) return false;
  const uint8_t got = Wire.requestFrom(I2C_ADDR_C6_IO, static_cast<uint8_t>(5));
  if (got < 5) return false;
  const uint8_t magic = Wire.read();
  const int8_t  delta = static_cast<int8_t>(Wire.read());
  const uint8_t flags = Wire.read();
  (void)Wire.read(); // seq
  const uint8_t keyRaw = Wire.read();
  if (magic != 0xC6) return false;
  // Invert C6 PCNT encoder delta so physical CW knob turn = +1 (matches 24-LED ring & Safe Cracker CW)
  encDeltaOut   = (delta == -128) ? static_cast<int8_t>(127) : static_cast<int8_t>(-delta);
  rawAbOut      = (flags >> 1) & 0x03;
  reedClosedOut = ((flags >> 3) & 0x01) != 0;
  keypadRawOut  = keyRaw;
  return true;
}

void CoreS3HAL::writeStrip15(const CRGB strip[15]) {
  if (!hasC6Io) {
    for (int i = 0; i < 15; ++i) leds[i] = strip[i];
    FastLED.show();
    return;
  }
  uint32_t h = 2166136261u;
  for (int i = 0; i < 15; ++i) {
    h = (h ^ strip[i].r) * 16777619u;
    h = (h ^ strip[i].g) * 16777619u;
    h = (h ^ strip[i].b) * 16777619u;
  }
  if (h == lastStripHash) return;
  lastStripHash = h;

  Wire.beginTransmission(I2C_ADDR_C6_IO);
  Wire.write(static_cast<uint8_t>(0x04)); // Set 15-LED NeoPixel Chain
  for (int i = 0; i < 15; ++i) {
    Wire.write(strip[i].r);
    Wire.write(strip[i].g);
    Wire.write(strip[i].b);
  }
  Wire.endTransmission();
}

void CoreS3HAL::pollEncoderFast() {
  // When ESP32-C6 Bridge (0x30) is active, its silicon PCNT counts all clicks in hardware!
  if (hasC6Io || !hasExtIo1) return;
  const uint32_t nowUs = micros();
  if (nowUs - lastEncPollUs < 1000) return; // 1 kHz (1 ms) single-byte atomic read of reg 0x28!
  lastEncPollUs = nowUs;

  // Single-byte atomic read of EXT.IO2 DIGITAL_INPUTS_REG (0x28) at 100 kHz
  Wire.beginTransmission(I2C_ADDR_EXTIO1);
  Wire.write(0x28);
  if (Wire.endTransmission(true) != 0) return;
  if (Wire.requestFrom(I2C_ADDR_EXTIO1, static_cast<uint8_t>(1)) < 1) return;
  const uint8_t allBits = Wire.read();

  const uint8_t ab = allBits & 0x03;
  encSeenMask |= static_cast<uint8_t>(1u << ab);
  diagState.encRawAB = ab;
  if (ab == prevEncAB) return;

  static constexpr int8_t QTABLE[16] = {
     0, -1,  1,  0,
     1,  0,  0, -1,
    -1,  0,  0,  1,
     0,  1, -1,  0
  };
  const uint8_t oldAB = prevEncAB;
  int8_t d = QTABLE[(oldAB << 2) | ab];
  const uint32_t nowMs = millis();
  if (d != 0) {
    encLastDir = d;
    encLastEdgeMs = nowMs;
    encQuarterSteps += d;
  } else if (((oldAB ^ ab) == 0x03) && encLastDir != 0 && (nowMs - encLastEdgeMs) < 120) {
    // Both bits flipped during an SPI display frame -> recover 2-step jump in current spin direction
    encQuarterSteps += static_cast<int8_t>(encLastDir * 2);
    encLastEdgeMs = nowMs;
  }
  prevEncAB = ab;

  // Detent-aligned click emission (every resting detent on EC11 is AB == 11):
  // Resets accumulator cleanly at each detent so even a 1-edge skip never loses sync!
  if (ab == 0x03) {
    if (encQuarterSteps >= 2) {
      encPendingDetents += 1;
    } else if (encQuarterSteps <= -2) {
      encPendingDetents -= 1;
    }
    encQuarterSteps = 0;
  } else if (encQuarterSteps >= 4) {
    encQuarterSteps -= 4;
    encPendingDetents += 1;
  } else if (encQuarterSteps <= -4) {
    encQuarterSteps += 4;
    encPendingDetents -= 1;
  }
}

int CoreS3HAL::pollSimonButtonEdge() {
  if (btnExtIoAddr == 0) return -1;
  uint8_t bits = extioReadAll(btnExtIoAddr);
  int edge = -1;
  for (int i = 0; i < 3; ++i) {
    bool down = ((bits >> (i * 2)) & 1) == 0;
    if (down && !prevSimonBtn[i] && edge < 0) edge = i;
    prevSimonBtn[i] = down;
  }
  return edge;
}

void CoreS3HAL::setSimonButtonLeds(bool r, bool y, bool b) {
  if (btnExtIoAddr == 0) return;
  extioWrite(btnExtIoAddr, 1, r);
  extioWrite(btnExtIoAddr, 3, y);
  extioWrite(btnExtIoAddr, 5, b);
  lastSimonLedMask = 0xFF; // Force game loop refresh
}

int CoreS3HAL::pollEncoderDelta() {
  if (hasC6Io) {
    int8_t d = 0;
    uint8_t ab = 3;
    bool reed = false;
    uint8_t keyRaw = 0;
    if (pollC6Status(d, ab, reed, keyRaw)) {
      return static_cast<int>(d);
    }
    return 0;
  }
  pollEncoderFast();
  const int d = static_cast<int>(encPendingDetents);
  encPendingDetents = 0;
  return d;
}

void CoreS3HAL::setRing24(const float ringLed[24]) {
  if (!hasC6Io && !hasExtIo1) return;
  writeRingMY9221(ringLed);
}

bool CoreS3HAL::isLidClosed() {
  if (hasC6Io) {
    int8_t d = 0;
    uint8_t ab = 3;
    bool reed = false;
    uint8_t keyRaw = 0;
    if (pollC6Status(d, ab, reed, keyRaw)) {
      return reed;
    }
  }
  return (digitalRead(PIN_REED_SWITCH) == LOW);
}

void CoreS3HAL::sampleInputs(BombInputs& inp, uint32_t dtMs) {
  M5.update();

  // 1. Lid Reed Switch (Port B G9: LOW when lid magnet closes switch)
  inp.lidClosed = (digitalRead(PIN_REED_SWITCH) == LOW);

  // Stop non-blocking Open-Loop LRA STRIKE pulse once its window expires (wrap-safe)
  if (drvRtpStopMs != 0 && static_cast<int32_t>(millis() - drvRtpStopMs) >= 0) {
    drvRtpStopMs = 0;
    if (hasDrv) {
      auto drvReg = [](uint8_t reg, uint8_t val) {
        Wire.beginTransmission(I2C_ADDR_HAPTIC);
        Wire.write(reg);
        Wire.write(val);
        Wire.endTransmission();
      };
      drvReg(0x02, 0x00); // RTP = 0
      drvReg(0x17, 0xC0); // Restore Tier 2 Hot Closed-Loop LRA
      drvReg(0x1D, 0x80);
      drvReg(0x01, 0x00);
    }
  }

  // 2. BMI270 IMU (Gyro magnitude w/ deadband + EMA + haptic blanking + upright-calibrated tilt!)
  if (hapticBlankMs > 0) {
    hapticBlankMs = (hapticBlankMs > dtMs) ? (hapticBlankMs - dtMs) : 0;
  }
  if (imuWarmupMs > 0) {
    imuWarmupMs = (imuWarmupMs > dtMs) ? (imuWarmupMs - dtMs) : 0;
  }
  if (M5.Imu.update()) {
    auto d = M5.Imu.getImuData();
    const float gx = d.gyro.x - gyroBiasX;
    const float gy = d.gyro.y - gyroBiasY;
    const float gz = d.gyro.z - gyroBiasZ;
    float rawOmega = std::sqrt(gx * gx + gy * gy + gz * gz);
    if (rawOmega < 0.6f) rawOmega = 0.0f; // Suppress idle sensor noise floor

    // Tilt angle relative to calibrated upright gravity vector (0 deg at rest -> 180 deg inverted)
    const float accMag = std::sqrt(d.accel.x * d.accel.x + d.accel.y * d.accel.y + d.accel.z * d.accel.z);
    if (accMag > 0.2f) {
      float cosA = (d.accel.x * refAccX + d.accel.y * refAccY + d.accel.z * refAccZ) / accMag;
      if (cosA < -1.0f) cosA = -1.0f;
      if (cosA >  1.0f) cosA =  1.0f;
      float deg = std::acos(cosA) * (180.0f / 3.14159265f);
      if (deg < 0.5f) deg = 0.0f;
      inp.tiltDeg = deg;

      // 2-axis screen-plane pitch/roll for Labyrinth ball rolling (deadzone 1.5 deg keeps ball still flat)
      // Signs inverted to match physical CoreS3 BMI270 mounting orientation inside enclosure
      auto clamp1 = [](float v) { return (v < -1.0f) ? -1.0f : ((v > 1.0f) ? 1.0f : v); };
      float rollDeg  = -std::asin(clamp1((d.accel.x - refAccX) / accMag)) * (180.0f / 3.14159265f);
      float pitchDeg =  std::asin(clamp1((d.accel.y - refAccY) / accMag)) * (180.0f / 3.14159265f);
      if (std::fabs(rollDeg)  < 1.5f) rollDeg  = 0.0f;
      if (std::fabs(pitchDeg) < 1.5f) pitchDeg = 0.0f;
      inp.tiltRollDeg  = rollDeg;
      inp.tiltPitchDeg = pitchDeg;
    }

    // Angle-independent linear shock / jolt (catches linear shakes, slams, and bumps!)
    const float linG = std::fabs(accMag - refAccMag);
    const float linShock = (linG > 0.08f) ? ((linG - 0.08f) * 320.0f) : 0.0f;
    const float rawAgitation = rawOmega + linShock;

    if (hapticBlankMs == 0 && imuWarmupMs == 0) {
      // Instant-attack / smooth-release filter so even brief tilts, jerks & bumps register at 100%
      if (rawAgitation > filteredOmega) {
        filteredOmega = rawAgitation;
      } else {
        filteredOmega = filteredOmega * 0.78f + rawAgitation * 0.22f;
      }
    } else {
      filteredOmega = 0.0f;
    }
    inp.angularRateDegS = filteredOmega;
  }

  // 3. ESP32-C6 Daughterboard (0x30: Encoder PCNT + Reed G18 + 12-Key Keypad G20)
  //    Falls back to legacy CoreS3 Port B/C + EXT.IO2 #1 if C6 is absent.
  if (hasC6Io) {
    int8_t  d = 0;
    uint8_t ab = 3;
    bool    c6Reed = false;
    uint8_t c6Key = 0;
    if (pollC6Status(d, ab, c6Reed, c6Key)) {
      diagState.encRawAB = ab;
      inp.encoderDelta += d;
      inp.lidClosed = c6Reed;
      if (c6Key != 0 && hapticBlankMs == 0) {
        char k = decodeKeypadByte(c6Key);
        if (k != 0) inp.keypadKeyPressed = k;
      }
    }
  } else if (encPendingDetents != 0) {
    inp.encoderDelta += encPendingDetents;
    encPendingDetents = 0;
  }

  // 4. Simon 3x LED Buttons + Morse TX Switch (EXT.IO2 even pins IO0, IO2, IO4, IO6)
  if (btnExtIoAddr != 0) {
    uint8_t bits = extioReadAll(btnExtIoAddr);
    for (int i = 0; i < 3; ++i) {
      // Grove LED Button switches pull LOW when pressed
      bool down = ((bits >> (i * 2)) & 1) == 0;
      inp.simonBtnPressed[i] = down && !prevSimonBtn[i];
      inp.simonBtnDown[i] = down;
      prevSimonBtn[i] = down;
    }
    // Grove Mech Keycap (111020049) has an onboard pull-down resistor -> Active-HIGH (1 = pressed)!
    bool morseDown = ((bits >> 6) & 1) != 0;
    if (morseDown && !inp.morseBtnDown) inp.morseQuickTap = true;
    inp.morseBtnDown = morseDown;
  }

  // 5. 12-Key Capacitive Touch Keypad (Port C UART)
  while (Serial2.available() > 0) {
    char k = decodeKeypadByte(static_cast<uint8_t>(Serial2.read()));
    if (k != 0 && hapticBlankMs == 0) inp.keypadKeyPressed = k;
  }

  // 6. FH206 2x6 Patchboard Matrix:
  // TODO (after HARDWARE_CHECKLIST.md wiring choice): wire 12-pin continuity matrix
  // scan here (e.g., CoreS3 M-Bus GPIOs or analog ladder). Meanwhile, USB Serial
  // commands `PATCH A3 B3` / `UNPATCH A3 B3` in main.cpp inject bridges directly!
}

void CoreS3HAL::applyImmediateCues(const BombOutputs& out) {
  // Audio, Shortwave Tuner & Haptic Cues (run per simulation tick so catch-up steps never drop a cue!)
  if (out.soundCue != SoundEffect::NONE) {
    playSound(out.soundCue, out.coreDisplay.strikes, out.coreDisplay.difficulty);
  }
  updateRadioTunerAudio(out.radioActive, out.radioDist, out.radioDialMoved);
  if (out.voiceSpeakChar != 0) playNatoWav(out.voiceSpeakChar, out.radioSignal);
  if (out.hapticCue != HapticEffect::NONE) playHaptic(out.hapticCue);
}

void CoreS3HAL::applyOutputs(const BombOutputs& out, uint32_t dtMs) {
  // 1. CoreS3 320x240 DMA CRT Display (immediate on discrete state change, ~12.5 Hz while animated)
  const CoreDisplayState& d = out.coreDisplay;
  uint32_t dh = 2166136261u;
  auto mix = [&](uint32_t v) { dh = (dh ^ v) * 16777619u; };
  mix(static_cast<uint32_t>(d.phase));
  mix(static_cast<uint32_t>(d.stage));
  mix(d.difficulty);
  mix(d.strikes);
  mix(d.transitionMs > 0 ? 1u : 0u);
  mix(d.faultFlashMs > 0 ? 1u : 0u);
  mix(d.patchProbed ? 1u : 0u);
  mix(static_cast<uint32_t>(d.patchReadingId + 2));
  mix(d.patchProbePulled ? 1u : 0u);
  mix(d.simonGlyphId);
  mix(d.simonPhaseInverted ? 1u : 0u);
  mix(d.simonRound);
  mix(d.safeStep);
  mix(static_cast<uint32_t>(d.safeHoldProgress * 100.0f));
  mix(d.stroopRound);
  mix(d.stroopInkId);
  mix(d.stroopCornerMask);
  mix(d.voiceTunedChan);
  mix(d.voiceLocked ? 1u : 0u);
  mix(d.voiceSpeaking ? 1u : 0u);
  mix(d.voiceEnteredLen);
  mix(static_cast<uint32_t>(d.hieroLitTile + 2));
  mix(d.hieroLitMode);
  mix(d.hieroStage);
  for (uint8_t i = 0; i < d.voiceEnteredLen && i < 4; ++i) mix(static_cast<uint8_t>(d.voiceEntered[i]));

  const bool isAnimated = (d.transitionMs > 0)
    || (d.phase == GamePhase::BOOT_FAULT)
    || (d.phase == GamePhase::EXPLODED)
    || (d.phase == GamePhase::RUNNING && (d.stage == StageId::PATCH || d.stage == StageId::LABYRINTH || d.stage == StageId::SLIDERS || d.stage == StageId::HIERO_SIMON || d.stage == StageId::VOICE_PIN));

  displayRefreshMs += dtMs;
  const uint32_t animIntervalMs = (d.phase == GamePhase::RUNNING && (d.stage == StageId::LABYRINTH || d.stage == StageId::SLIDERS)) ? 33u : 80u;
  if (dh != lastDisplayHash || (isAnimated && displayRefreshMs >= animIntervalMs)) {
    lastDisplayHash = dh;
    displayRefreshMs = 0;
    display.render(d);
  }

  // 2. Daisy-chained 15-LED strip (5-Strike + 10-Nitro -> C6 GPIO 19 or Port B G8 fallback)
  for (int i = 0; i < 15; ++i) {
    leds[i] = CRGB(out.stripRgb[i].r, out.stripRgb[i].g, out.stripRgb[i].b);
  }
  writeStrip15(leds);

  // 3. Simon Button LEDs + Morse Keycap RGB LED (EXT.IO2 odd pins IO1, IO3, IO5, IO7)
  if (btnExtIoAddr != 0) {
    uint8_t simonMask = 0;
    for (int i = 0; i < 3; ++i) {
      if (out.simonLed[i] > 0.3f) simonMask |= static_cast<uint8_t>(1u << i);
    }
    if (simonMask != lastSimonLedMask) {
      lastSimonLedMask = simonMask;
      for (int i = 0; i < 3; ++i) {
        extioWrite(btnExtIoAddr, static_cast<uint8_t>(i * 2 + 1), ((simonMask >> i) & 1u) != 0);
      }
    }
    const uint32_t packed = (static_cast<uint32_t>(out.morseBtnLedRgb.r) << 16)
                          | (static_cast<uint32_t>(out.morseBtnLedRgb.g) << 8)
                          | static_cast<uint32_t>(out.morseBtnLedRgb.b);
    if (packed != lastKeyRgbPacked) {
      lastKeyRgbPacked = packed;
      extioWriteRgb(btnExtIoAddr, 7, out.morseBtnLedRgb.r, out.morseBtnLedRgb.g, out.morseBtnLedRgb.b);
    }
  }

  // 4. 4-Digit Clock, 24-LED Ring, Morse RGB LED (ESP32-C6 0x30 or legacy EXT.IO2 #1)
  if (hasC6Io || hasExtIo1) {
    writeClockTM1637(out.clockText, out.clockColon);
    writeRingMY9221(out.ringLed);
    writeMorseLedP9813(out.morseLedRgb.r, out.morseLedRgb.g, out.morseLedRgb.b);
  }

  // 5. Bottom-corner 0.96" Yellow/Blue OLED (only redraw when state changes!)
  if (hasOled) writeBottomOled(out.bottomOled);
}

// Bottom 0.96" OLED visible crop region (top half of yellow band y=0..7 occluded by printed bezel)
constexpr int OLED_VIS_X = 0;
constexpr int OLED_VIS_Y = 8;
constexpr int OLED_VIS_W = 128;
constexpr int OLED_VIS_H = 56; // y = 8..63 visible (lower half of yellow y=8..15 + full blue y=16..63)

static void drawBottomOledLayout(U8G2& disp, const char* modelLot, uint8_t featureMask, uint8_t difficulty, bool showFrame) {
  disp.clearBuffer();
  if (showFrame) {
    // Frame only the blue zone (y=16..63) so the yellow feature tags (y=9..15) have maximum unobstructed space
    disp.drawFrame(OLED_VIS_X, 16, OLED_VIS_W, 48);
  }
  // Yellow lower half (y = 8..15): fixed-slot 5x7 feature tags; shown only when active
  disp.setFont(u8g2_font_5x7_tr);
  static constexpr struct { uint8_t bit; const char* label; int x; } TAGS[4] = {
    { FEATURE_SER, "SER",  12 },
    { FEATURE_PAR, "PAR",  42 },
    { FEATURE_USB, "USB",  72 },
    { FEATURE_NET, "NET", 102 },
  };
  for (const auto& t : TAGS) {
    if (featureMask & t.bit) {
      disp.drawStr(t.x, 15, t.label);
    }
  }

  // Blue full height (y = 16..63): large centered serial/model number
  disp.setFont(u8g2_font_logisoso24_tr);
  int mw = disp.getStrWidth(modelLot);
  int my = 50;
  if (mw > 122) {
    disp.setFont(u8g2_font_10x20_tr);
    mw = disp.getStrWidth(modelLot);
    my = 47;
  }
  disp.drawStr((128 - mw) / 2, my, modelLot);

  // Subtle 1/2/3-dot difficulty tier along bottom-right of blue zone
  const uint8_t dots = (difficulty <= 2) ? static_cast<uint8_t>(difficulty + 1) : 2;
  for (uint8_t k = 0; k < dots; ++k) {
    disp.drawDisc(122 - k * 7, 59, 2);
  }
  disp.sendBuffer();
}

void CoreS3HAL::writeBottomOled(const BottomOledState& st) {
  if (st.visible == lastOledVis && st.featureMask == lastOledMask &&
      st.difficulty == lastOledDiff &&
      std::strcmp(st.modelLot, lastOledModel) == 0) {
    return;
  }
  lastOledVis = st.visible;
  lastOledMask = st.featureMask;
  lastOledDiff = st.difficulty;
  std::strncpy(lastOledModel, st.modelLot, sizeof(lastOledModel) - 1);

  if (st.visible) {
    drawBottomOledLayout(oled, st.modelLot, st.featureMask, st.difficulty, false);
    Serial.printf("[OLED] %s (diff=%u) | SER%c PAR%c USB%c NET%c\n",
      st.modelLot, static_cast<unsigned>(st.difficulty),
      (st.featureMask & FEATURE_SER) ? '+' : '-',
      (st.featureMask & FEATURE_PAR) ? '+' : '-',
      (st.featureMask & FEATURE_USB) ? '+' : '-',
      (st.featureMask & FEATURE_NET) ? '+' : '-');
  } else {
    oled.clearBuffer();
    oled.sendBuffer();
    Serial.println("[OLED] (hidden)");
  }
  Wire.setClock(100000);
}

void CoreS3HAL::playSound(SoundEffect sfx, uint8_t strikes, uint8_t difficulty) {
  switch (sfx) {
    case SoundEffect::ARM_OPEN:    M5.Speaker.tone(440, 100); break;
    case SoundEffect::TICK: {
      // Dedicated channel 3: start quiet & crisp at 0 strikes, ramp volume/pitch/length up to max urgency!
      const uint8_t maxStrikes = DIFFICULTY_PROFILES[difficulty < 3 ? difficulty : 1].maxStrikes;
      const uint8_t maxActive = (maxStrikes > 1) ? static_cast<uint8_t>(maxStrikes - 1) : 1;
      float frac = static_cast<float>(strikes) / static_cast<float>(maxActive);
      if (frac > 1.0f) frac = 1.0f;
      const uint8_t  tickVol = static_cast<uint8_t>(28.0f + frac * 187.0f);  // 28 (soft) -> 215 (urgent)
      const float    tickHz  = 1100.0f + frac * 500.0f;                       // 1100 Hz -> 1600 Hz
      const uint32_t tickMs  = static_cast<uint32_t>(12.0f + frac * 16.0f);   // 12 ms -> 28 ms
      M5.Speaker.setChannelVolume(3, tickVol);
      M5.Speaker.tone(tickHz, tickMs, 3, true);
      break;
    }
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
  } else if ((ch >= 'A' && ch <= 'Z') || (ch >= '0' && ch <= '9')) {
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
    const uint8_t vol = (ch == '!') ? 190 : static_cast<uint8_t>(95 + signalStrength * 160.0f);
    M5.Speaker.setChannelVolume(0, vol);
    M5.Speaker.playWav(wavBuf, sz, 1, 0, true);
  }
  f.close();
}

void CoreS3HAL::playHaptic(HapticEffect eff) {
  if (!hasDrv && eff == HapticEffect::NONE) return;
  uint8_t wf = 1;
  bool useOpenLoopStrike = false;
  switch (eff) {
    case HapticEffect::DETENT_TICK:
      wf = 1; hapticBlankMs = 60;
      M5.Speaker.setChannelVolume(1, 55);
      M5.Speaker.tone(720, 10, 1, true);
      break;
    case HapticEffect::BUTTON_TAP:
      // No haptic buzz on normal/correct button taps
      return;
    case HapticEffect::RELAY_CLACK:
      // Keep audio clack on stage solve/defuse, but skip haptic motor buzz
      M5.Speaker.setChannelVolume(1, 180);
      M5.Speaker.setChannelVolume(2, 180);
      M5.Speaker.tone(190, 55, 1, true);
      M5.Speaker.tone(110, 75, 2, true);
      return;
    case HapticEffect::WARNING:
      wf = 47; hapticBlankMs = 180;
      M5.Speaker.setChannelVolume(1, 170);
      M5.Speaker.tone(150, 180, 1, true);
      break;
    case HapticEffect::STRIKE:
      useOpenLoopStrike = true; hapticBlankMs = 750;
      M5.Speaker.setChannelVolume(1, 220);
      M5.Speaker.setChannelVolume(2, 220);
      M5.Speaker.tone(212, 420, 1, true);
      M5.Speaker.tone(106, 420, 2, true);
      break;
    case HapticEffect::HEARTBEAT:
      wf = 12; hapticBlankMs = 100;
      break;
    default: return;
  }
  if (!hasDrv) return;
  auto drvReg = [](uint8_t reg, uint8_t val) {
    Wire.beginTransmission(I2C_ADDR_HAPTIC);
    Wire.write(reg);
    Wire.write(val);
    Wire.endTransmission();
  };
  if (useOpenLoopStrike) {
    // Full-power Open-Loop LRA at mounted faceplate peak resonance (PER=48, 211.6 Hz)
    drvReg(0x1D, 0x81); // LRA_OPEN_LOOP = 1
    drvReg(0x17, 0xC8); // ODCLAMP ~4.0V peak
    drvReg(0x20, 48);   // Exact faceplate-mounted resonance peak (211.6 Hz)
    drvReg(0x01, 0x05); // RTP mode
    drvReg(0x02, 0x7F); // +100% drive
    drvRtpStopMs = millis() + 420;
  } else {
    if (drvRtpStopMs != 0) {
      drvRtpStopMs = 0;
      drvReg(0x02, 0x00);
      drvReg(0x17, 0xC0);
      drvReg(0x1D, 0x80);
    }
    drvReg(0x01, 0x00); // Ensure out of standby / internal trigger
    drvReg(0x04, wf);   // WAVESEQ1
    drvReg(0x05, 0x00); // WAVESEQ2 end
    drvReg(0x0C, 0x01); // GO!
  }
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
  // Single atomic 1-byte read of EXT.IO2 DIGITAL_INPUTS_REG (0x28) at 100 kHz
  Wire.beginTransmission(addr);
  Wire.write(0x28);
  if (Wire.endTransmission(true) != 0) return 0xFF;
  return (Wire.requestFrom(addr, static_cast<uint8_t>(1)) >= 1) ? Wire.read() : 0xFF;
}

// --- TM1637 4-Digit 7-Segment Display (Grove 104030003) on EXT.IO2 #1 IO2(CLK) / IO3(DIO) ---
// Uses open-drain bit-banging (INPUT = release to TM1637's 10k pull-ups; OUTPUT LOW = drive 0V)
// matching Avishorp TM1637Display so 3.3V EXT.IO2 reliably meets TM1637's 0.7*VCC VIH threshold!
void CoreS3HAL::writeClockTM1637(const char text[5], bool colon) {
  if (!hasC6Io && !hasExtIo1) return;
  if (clockCacheValid && colon == lastClockColon && std::strncmp(text, lastClockText, 4) == 0) {
    return;
  }
  std::memcpy(lastClockText, text, 4);
  lastClockText[4] = '\0';
  lastClockColon = colon;
  clockCacheValid = true;

  if (hasC6Io) {
    uint8_t pkt[6];
    pkt[0] = 0x01; // CMD_SET_CLOCK
    for (int i = 0; i < 4; ++i) {
      uint8_t seg = segGlyph(text[i]);
      if (i == 1 && colon) seg |= 0x80;
      pkt[1 + i] = seg;
    }
    pkt[5] = 0x0f; // Full brightness
    Wire.beginTransmission(I2C_ADDR_C6_IO);
    Wire.write(pkt, 6);
    uint8_t err = Wire.endTransmission(true);
    if (err != 0) {
      Serial.printf("[C6-I2C] Clock '%.4s' sent to 0x30 (err=%u)\n", text, err);
    }
    return;
  }

  constexpr uint8_t CLK = 2;
  constexpr uint8_t DIO = 3;
  auto setLine = [&](uint8_t pin, bool high) {
    if (high) {
      extioSetMode(I2C_ADDR_EXTIO1, pin, 0); // Release (INPUT) -> external 10k pull-up pulls HIGH
    } else {
      extioSetMode(I2C_ADDR_EXTIO1, pin, 1); // OUTPUT
      extioWrite(I2C_ADDR_EXTIO1, pin, false);
    }
  };
  auto readPin = [&](uint8_t pin) -> uint8_t {
    Wire.beginTransmission(I2C_ADDR_EXTIO1);
    Wire.write(static_cast<uint8_t>(0x20 + pin));
    if (Wire.endTransmission(true) != 0) return 1;
    return (Wire.requestFrom(I2C_ADDR_EXTIO1, static_cast<uint8_t>(1)) >= 1) ? Wire.read() : 1;
  };
  auto startCond = [&]() {
    setLine(DIO, true);
    setLine(CLK, true);
    setLine(DIO, false);
    setLine(CLK, false);
  };
  auto stopCond = [&]() {
    setLine(CLK, false);
    setLine(DIO, false);
    setLine(CLK, true);
    setLine(DIO, true);
  };
  int acksOk = 0;
  auto writeByte = [&](uint8_t b) {
    for (uint8_t i = 0; i < 8; ++i) {
      setLine(CLK, false);
      setLine(DIO, (b & (1u << i)) != 0);
      setLine(CLK, true);
    }
    // 9th clock: release DIO and read TM1637 ACK (0 = ACK received!)
    setLine(CLK, false);
    setLine(DIO, true);
    setLine(CLK, true);
    if (readPin(DIO) == 0) ++acksOk;
    setLine(CLK, false);
  };

  Wire.setClock(100000); // EXT.IO2 requires 100 kHz I2C for reliable writes
  startCond(); writeByte(0x40); stopCond(); // Auto-increment write mode (1 byte)
  startCond();
  writeByte(0xC0); // Start at digit 0 (1 byte)
  for (int i = 0; i < 4; ++i) {
    uint8_t seg = segGlyph(text[i]);
    if (i == 1 && colon) seg |= 0x80; // Colon bit on digit 1
    writeByte(seg); // 4 bytes
  }
  stopCond();
  startCond(); writeByte(0x8F); stopCond(); // Display ON, full brightness (7/7) (1 byte)
  (void)acksOk;
}

// --- MY9221 24-LED Circular Ring (Grove 104030013) on EXT.IO2 #1 IO4(DCKI) / IO5(DI) ---
// Dual-edge clocking across 2 cascaded MY9221 chips (24 channels); skips redundant DI writes for speed!
void CoreS3HAL::writeRingMY9221(const float ringLed[24]) {
  if (!hasC6Io && !hasExtIo1) return;

  // Physical 24-LED ring rotation offset (steps CW from faceplate 12:00).
  // Logical 0 lit up at faceplate "6" (3 o'clock), so shift -6 (mod 24) -> 12 o'clock.
  constexpr int RING_ZERO_OFFSET = -6;

  // Quantize to 8-bit levels, apply physical zero-point rotation, & dirty-check hash
  uint8_t lvl[24];
  uint32_t hash = 2166136261u;
  for (int i = 0; i < 24; ++i) {
    const int phys = ((i + RING_ZERO_OFFSET) % 24 + 24) % 24;
    float v = ringLed[i];
    if (v < 0.0f) v = 0.0f;
    if (v > 1.0f) v = 1.0f;
    lvl[phys] = static_cast<uint8_t>(v * 255.0f + 0.5f);
  }
  for (int i = 0; i < 24; ++i) {
    hash = (hash ^ lvl[i]) * 16777619u;
  }
  if (hash == lastRingHash) return;
  lastRingHash = hash;

  if (hasC6Io) {
    Wire.beginTransmission(I2C_ADDR_C6_IO);
    Wire.write(static_cast<uint8_t>(0x02)); // CMD_SET_RING
    Wire.write(lvl, 24);
    Wire.endTransmission(true);
    return;
  }

  const uint32_t t0 = millis();
  Wire.setClock(100000); // EXT.IO2 reliable clock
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
  Serial.printf("[RING] MY9221 frame updated in %lu ms\n", static_cast<unsigned long>(millis() - t0));
}

// --- P9813 Chainable RGB LED V2.0 (Grove 104020048) on EXT.IO2 #1 IO6(CLK) / IO7(DATA) ---
void CoreS3HAL::writeMorseLedP9813(uint8_t r, uint8_t g, uint8_t b) {
  if (!hasC6Io && !hasExtIo1) return;
  const uint32_t packed = (static_cast<uint32_t>(r) << 16)
                        | (static_cast<uint32_t>(g) << 8)
                        | static_cast<uint32_t>(b);
  if (packed == lastMorseRgbPacked) return;
  lastMorseRgbPacked = packed;

  if (hasC6Io) {
    uint8_t pkt[4] = { 0x03, r, g, b }; // CMD_SET_MORSE_RGB
    Wire.beginTransmission(I2C_ADDR_C6_IO);
    Wire.write(pkt, 4);
    Wire.endTransmission(true);
    return;
  }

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
  Wire.setClock(100000);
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
  diagAutoScanMs = 0;
  lastDisplayHash = 0xFFFFFFFFu;
  lastSimonLedMask = 0xFF;
  runI2cScan();
  for (int i = 0; i < 15; ++i) leds[i] = CRGB::Black;
  writeStrip15(leds);
  if (hasC6Io || hasExtIo1) {
    float z[24] = {};
    writeRingMY9221(z);
    writeClockTM1637("    ", false);
    writeMorseLedP9813(0, 0, 0);
  }
  if (hasOled) {
    diagTestOled();
    diagState.togOled = true;
  }
  diagState.batLevel     = M5.Power.getBatteryLevel();
  diagState.batVoltageMv = M5.Power.getBatteryVoltage();
  diagState.batCharging  = static_cast<int8_t>(M5.Power.isCharging());
  std::snprintf(diagState.statusMsg, sizeof(diagState.statusMsg), "TAP TESTS > FOR TOGGLES");
  display.renderDiag(diagState);
}

void CoreS3HAL::diagResetPeak() {
  diagState.peakOmegaDegS = 0.0f;
  diagState.encCount = 0;
}

void CoreS3HAL::diagSetLedMode(uint8_t mode) {
  diagLedMode = mode;
  lastStripHash = 0xFFFFFFFFu;
  static const char* NAMES[5] = { "OFF", "RED", "GRN", "BLU", "CHASE" };
  std::snprintf(diagState.ledLabel, sizeof(diagState.ledLabel), "%s", NAMES[mode < 5 ? mode : 0]);
  std::snprintf(diagState.statusMsg, sizeof(diagState.statusMsg), "LED15 -> %s (5+10 CHAIN)", diagState.ledLabel);
  if (mode == 0) {
    for (int i = 0; i < 15; ++i) leds[i] = CRGB::Black;
    writeStrip15(leds);
  } else if (mode <= 3) {
    CRGB c = (mode == 1) ? CRGB::Red : ((mode == 2) ? CRGB::Green : CRGB::Blue);
    for (int i = 0; i < 15; ++i) leds[i] = c;
    writeStrip15(leds);
  }
  Serial.printf("[DIAG] LED15 mode -> %s (via %s)\n", diagState.ledLabel, hasC6Io ? "C6 G19" : "Port B G8");
}

void CoreS3HAL::diagSetRingMode(uint8_t mode, int8_t idx) {
  diagRingMode = mode;
  diagRingIdx = static_cast<int8_t>((idx % 24 + 24) % 24);
  lastRingHash = 0xFFFFFFFFu; // Always force fresh transmit in DIAG mode!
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
  clockCacheValid = false; // Always force fresh transmit in DIAG mode!
  writeClockTM1637(text, colon);
  std::snprintf(diagState.statusMsg, sizeof(diagState.statusMsg), "CLK -> %.4s %s", text, colon ? "(COLON)" : "");
  Serial.printf("[DIAG] 4-Digit Clock -> %.4s colon=%d (IO1 present=%d)\n", text, colon ? 1 : 0, hasExtIo1 ? 1 : 0);
}

void CoreS3HAL::diagSetMorseRgb(uint8_t r, uint8_t g, uint8_t b) {
  lastMorseRgbPacked = 0xFFFFFFFFu; // Always force fresh transmit in DIAG mode!
  writeMorseLedP9813(r, g, b);
  if (btnExtIoAddr != 0) {
    extioWriteRgb(btnExtIoAddr, 7, r, g, b);
  }
  std::snprintf(diagState.statusMsg, sizeof(diagState.statusMsg), "MORSE RGB (%u,%u,%u)", r, g, b);
  Serial.printf("[DIAG] Morse P9813 + TX Keycap RGB -> (%u,%u,%u)\n", r, g, b);
}

void CoreS3HAL::diagTestOled() {
  if (!hasOled) {
    Serial.println("[DIAG] Bottom OLED (0x3C) not detected!");
    std::snprintf(diagState.statusMsg, sizeof(diagState.statusMsg), "NO OLED AT 0x3C");
    return;
  }
  // Render sample live layout (yellow feature tags y=9..15 + large blue serial) inside 128x56 crop border
  drawBottomOledLayout(oled, "MK4-27", static_cast<uint8_t>(FEATURE_SER | FEATURE_USB), 1, true);
  Wire.setClock(100000);
  lastOledMask = 0xFF;
  std::snprintf(diagState.statusMsg, sizeof(diagState.statusMsg), "OLED LAYOUT PREVIEW SENT");
  Serial.println("[DIAG] Bottom OLED: drew MK4-27 layout preview inside 128x56 (y=8..63) border.");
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
}

void CoreS3HAL::diagBuzzMax() {
  if (!hasDrv) {
    Serial.println("[DIAG] DRV2605L Haptic (0x5A) not detected!");
    return;
  }
  Wire.setClock(100000);
  auto drvWrite = [](uint8_t reg, uint8_t val) {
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
  auto waitGo = [&](uint32_t maxMs) {
    uint32_t t0 = millis();
    while ((drvRead(0x0C) & 0x01) && (millis() - t0) < maxMs) delay(10);
  };

  Serial.println("[BUZZMAX] === Haptic + CoreS3 Speaker Tactile Combos ===");

  // 1. Check Open-Loop PER = 48, 49, 50 (no speaker) to confirm exact mechanical peak
  Serial.println("[BUZZMAX] Step 1: Open-Loop resonance check PER=48..50 (haptic only):");
  drvWrite(0x1A, 0xB6); // LRA mode
  drvWrite(0x1D, 0x81); // LRA_OPEN_LOOP = 1
  drvWrite(0x17, 0xC8); // ODCLAMP ~4.0V peak
  drvWrite(0x01, 0x05); // RTP mode
  for (uint8_t p = 48; p <= 50; ++p) {
    Serial.printf("  -> Open-Loop PER=%u (%.1f Hz)...\n", p, 1000000.0f / (p * 98.46f));
    drvWrite(0x20, p);
    drvWrite(0x02, 0x7F);
    delay(320);
    drvWrite(0x02, 0x00);
    delay(260);
  }
  delay(400);

  // Switch to Tier 2 Hot Closed-Loop for crisp clicks/clacks
  drvWrite(0x16, 0x78); drvWrite(0x17, 0xC0);
  drvWrite(0x1A, 0xB6); drvWrite(0x1B, 0x92); drvWrite(0x1C, 0xC5); drvWrite(0x1D, 0x80);
  drvWrite(0x03, 0x06); drvWrite(0x01, 0x00);
  M5.Speaker.setVolume(230);

  // 2. Combo A: Safe-Dial Detent Click (3 rapid ticks: LRA WF#1 + subtle low-vol speaker tick)
  Serial.println("[BUZZMAX] Combo A: Safe-Dial Detent Click x3 (Tier 2 WF#1 + quiet tick)");
  M5.Speaker.setChannelVolume(1, 55);
  for (int i = 0; i < 3; ++i) {
    M5.Speaker.tone(720, 10, 1, true);
    drvWrite(0x04, 1); drvWrite(0x05, 0); drvWrite(0x0C, 1);
    delay(220);
  }
  M5.Speaker.setChannelVolume(1, 200);
  delay(450);

  // 3. Combo B: Relay Clack / Stage Lock (Tier 2 WF#14 + 190 Hz mechanical thud)
  Serial.println("[BUZZMAX] Combo B: Relay Clack (Tier 2 WF#14 + 190Hz/110Hz thud)");
  M5.Speaker.tone(190, 55, 1, true);
  M5.Speaker.tone(110, 75, 2, true);
  drvWrite(0x04, 14); drvWrite(0x05, 0); drvWrite(0x0C, 1);
  waitGo(400);
  delay(550);

  // 4. Combo C: Nitro Warning Pulse (Tier 2 WF#47 + 150Hz low rumble)
  Serial.println("[BUZZMAX] Combo C: Nitro Warning (Tier 2 WF#47 + 150Hz rumble)");
  M5.Speaker.tone(150, 180, 1, true);
  drvWrite(0x04, 47); drvWrite(0x05, 0); drvWrite(0x0C, 1);
  waitGo(500);
  delay(550);

  // 5. Combo D: FULL STRIKE JOLT (Open-Loop PER=48 100% + synced 212Hz & 106Hz dual-channel bass rattle!)
  Serial.println("[BUZZMAX] Combo D: FULL STRIKE (Open-Loop PER=48 100% + 212Hz/106Hz speaker rattle!)");
  drvWrite(0x1D, 0x81); // LRA_OPEN_LOOP
  drvWrite(0x17, 0xC8);
  drvWrite(0x20, 48);   // 211.6 Hz exact faceplate-mounted peak
  drvWrite(0x01, 0x05); // RTP
  M5.Speaker.tone(212, 420, 1, true);
  M5.Speaker.tone(106, 420, 2, true);
  drvWrite(0x02, 0x7F);
  delay(420);
  drvWrite(0x02, 0x00);

  // Restore Tier 2 Hot Closed-Loop + normal speaker volume
  M5.Speaker.setVolume(235);
  drvWrite(0x16, 0x78); drvWrite(0x17, 0xC0);
  drvWrite(0x1A, 0xB6); drvWrite(0x1B, 0x92); drvWrite(0x1C, 0xC5); drvWrite(0x1D, 0x80);
  drvWrite(0x03, 0x06); drvWrite(0x01, 0x00);
  Serial.println("[BUZZMAX] Done! Let me know how Combos A-D felt & sounded.");
}

void CoreS3HAL::diagDumpExtIo() {
  if (!hasExtIo1) {
    Serial.println("[ENC] EXT.IO2 #1 (0x45) not detected! Run SCAN.");
    return;
  }
  Wire.setClock(100000);
  Serial.print("[EXTIO1 0x45] modes(0x00..07)=");
  for (uint8_t p = 0; p < 8; ++p) {
    Wire.beginTransmission(I2C_ADDR_EXTIO1);
    Wire.write(p);
    uint8_t e = Wire.endTransmission(true);
    uint8_t v = (e == 0 && Wire.requestFrom(I2C_ADDR_EXTIO1, static_cast<uint8_t>(1)) >= 1) ? Wire.read() : 0xEE;
    Serial.printf("%02X ", v);
  }
  Serial.print("| in(0x20..27)=");
  for (uint8_t p = 0; p < 8; ++p) {
    Wire.beginTransmission(I2C_ADDR_EXTIO1);
    Wire.write(static_cast<uint8_t>(0x20 + p));
    uint8_t e = Wire.endTransmission(true);
    uint8_t v = (e == 0 && Wire.requestFrom(I2C_ADDR_EXTIO1, static_cast<uint8_t>(1)) >= 1) ? Wire.read() : 0xEE;
    Serial.printf("%02X ", v);
  }
  Wire.beginTransmission(I2C_ADDR_EXTIO1);
  Wire.write(0x28);
  uint8_t e28 = Wire.endTransmission(true);
  uint8_t v28 = (e28 == 0 && Wire.requestFrom(I2C_ADDR_EXTIO1, static_cast<uint8_t>(1)) >= 1) ? Wire.read() : 0xEE;
  Serial.printf("| reg28=0x%02X seen=0x%X\n", v28, encSeenMask);
}

void CoreS3HAL::diagTestEncoderPortB() {
  Serial.println("[ENCTESTB] === Direct CoreS3 Port B Encoder Test (15 sec, 10 kHz) ===");
  Serial.println("[ENCTESTB] Wire: Enc BLK->PortB BLK, Enc WHT->PortB WHT(G9), Enc YEL->PortB YEL(G8). Leave RED unplugged!");
  pinMode(PIN_LED_CHAIN, INPUT_PULLUP);   // G8 (Port B Yellow)
  pinMode(PIN_REED_SWITCH, INPUT_PULLUP); // G9 (Port B White)
  delay(5);

  static constexpr int8_t QTABLE[16] = {
     0, -1,  1,  0,
     1,  0,  0, -1,
    -1,  0,  0,  1,
     0,  1, -1,  0
  };
  uint8_t prev = ((digitalRead(PIN_REED_SWITCH) ? 1 : 0) << 1) | (digitalRead(PIN_LED_CHAIN) ? 1 : 0);
  uint8_t seen = static_cast<uint8_t>(1u << prev);
  int32_t q = 0;
  int32_t clicks = 0;
  Serial.printf("[ENCTESTB] Start: G9(Wht)=%u G8(Yel)=%u\n", (prev >> 1) & 1, prev & 1);

  const uint32_t t0 = millis();
  while (millis() - t0 < 15000) {
    uint8_t ab = ((digitalRead(PIN_REED_SWITCH) ? 1 : 0) << 1) | (digitalRead(PIN_LED_CHAIN) ? 1 : 0);
    if (ab != prev) {
      seen |= static_cast<uint8_t>(1u << ab);
      int8_t d = QTABLE[(prev << 2) | ab];
      q += d;
      if (q >= 4) { q -= 4; clicks += 1; }
      else if (q <= -4) { q += 4; clicks -= 1; }
      Serial.printf("[ENCTESTB] G9/G8: %u%u -> %u%u  d=%+d  q=%+ld  clicks=%+ld  seen=0x%X\n",
        (prev >> 1) & 1, prev & 1, (ab >> 1) & 1, ab & 1,
        d, static_cast<long>(q), static_cast<long>(clicks), seen);
      prev = ab;
      delay(1); // 1 ms mechanical contact debounce
    } else {
      delayMicroseconds(100);
    }
  }
  Serial.printf("[ENCTESTB] Done! clicks=%+ld seen=0x%X (0xF = both channels working!)\n",
    static_cast<long>(clicks), seen);
  // Restore Port B G8 for FastLED
  pinMode(PIN_LED_CHAIN, OUTPUT);
  digitalWrite(PIN_LED_CHAIN, LOW);
}

void CoreS3HAL::diagTestClockPortB() {
  Serial.println("[CLKTESTB] === Official TM1637Display Library Test on CoreS3 Port B ===");
  Serial.println("[CLKTESTB] Plug 4-Digit Clock directly into Port B (Black) with 1 Grove cable.");

  Serial.println("[CLKTESTB] Try 1: CLK=G8(Yel), DIO=G9(Wht) -> showing 12:34 for 3s...");
  {
    TM1637Display d1(PIN_LED_CHAIN, PIN_REED_SWITCH);
    d1.setBrightness(0x0f);
    d1.showNumberDecEx(1234, 0b01000000, true);
  }
  delay(3000);

  Serial.println("[CLKTESTB] Try 2: CLK=G9(Wht), DIO=G8(Yel) -> showing 56:78 for 3s...");
  {
    TM1637Display d2(PIN_REED_SWITCH, PIN_LED_CHAIN);
    d2.setBrightness(0x0f);
    d2.showNumberDecEx(5678, 0b01000000, true);
  }
  delay(3000);

  // Restore Port B pins
  pinMode(PIN_REED_SWITCH, INPUT_PULLUP);
  pinMode(PIN_LED_CHAIN, OUTPUT);
  digitalWrite(PIN_LED_CHAIN, LOW);
  Serial.println("[CLKTESTB] Done! Tell me if you saw 12:34 (Try 1) or 56:78 (Try 2).");
}

void CoreS3HAL::diagTestC6Bridge() {
  Serial.println("\n[C6DIAG] === CoreS3 <-> ESP32-C6 Daughterboard (0x30) End-to-End Test ===");
  reprobeI2c();

  if (!hasC6Io) {
    Serial.println("[C6DIAG] FAIL: No device at I2C 0x30 on Port A!");
    Serial.println("[C6DIAG] Check Port A Hub wiring -> C6 Exp Board:");
    Serial.println("         Red -> 5V, Black -> GND, White (SDA) -> G6, Yellow (SCL) -> G7");
    Serial.println("         (Unplug USB-C from C6 so Port A Hub powers it cleanly, or ensure common GND.)");
    std::snprintf(diagState.statusMsg, sizeof(diagState.statusMsg), "C6DIAG FAIL: NO 0x30");
    return;
  }
  Serial.println("[C6DIAG] Step 1/5: I2C Probe 0x30 -> PASS");

  // Step 2: Read 3 consecutive 5-byte status packets to verify magic (0xC6) + advancing seq counter
  bool readOk = true;
  uint8_t prevSeq = 0;
  for (int i = 0; i < 3; ++i) {
    uint8_t got = Wire.requestFrom(I2C_ADDR_C6_IO, static_cast<uint8_t>(5));
    uint8_t pkt[5] = { 0, 0, 0, 0, 0 };
    for (int b = 0; b < 5 && Wire.available(); ++b) pkt[b] = Wire.read();

    const bool magicOk = (got == 5 && pkt[0] == 0xC6);
    const bool seqOk   = (i == 0) || (pkt[3] != prevSeq);
    prevSeq = pkt[3];
    if (!magicOk || !seqOk) readOk = false;
    Serial.printf("[C6DIAG] Step 2/6 Read #%d: got=%u [magic=0x%02X delta=%+d AB=%u%u reed=%s seq=%u key=0x%02X] -> %s\n",
      i + 1, got, pkt[0], static_cast<int8_t>(pkt[1]),
      (pkt[2] >> 2) & 1, (pkt[2] >> 1) & 1,
      ((pkt[2] >> 3) & 1) ? "CLOSED" : "OPEN",
      pkt[3], pkt[4],
      (magicOk && seqOk) ? "OK" : "FAIL");
    delay(40);
  }

  // Step 3: 4-Digit Clock over I2C (cmd 0x01)
  Serial.println("[C6DIAG] Step 3/6: Clock over I2C -> 88:88 then 12:34...");
  clockCacheValid = false;
  writeClockTM1637("8888", true);
  delay(700);
  clockCacheValid = false;
  writeClockTM1637("1234", true);
  delay(700);

  // Step 4: Morse 8mm RGB LED over I2C (cmd 0x03)
  Serial.println("[C6DIAG] Step 4/6: Morse 8mm RGB over I2C -> R, G, B, OFF...");
  lastMorseRgbPacked = 0xFFFFFFFFu; writeMorseLedP9813(255, 0, 0); delay(450);
  lastMorseRgbPacked = 0xFFFFFFFFu; writeMorseLedP9813(0, 255, 0); delay(450);
  lastMorseRgbPacked = 0xFFFFFFFFu; writeMorseLedP9813(0, 0, 255); delay(450);
  lastMorseRgbPacked = 0xFFFFFFFFu; writeMorseLedP9813(0, 0, 0);

  // Step 5: 24-LED Ring sweep over I2C (cmd 0x02)
  Serial.println("[C6DIAG] Step 5/6: 24-LED Ring sweep 0..23 over I2C...");
  float ring[24] = {};
  for (int i = 0; i < 24; ++i) {
    std::memset(ring, 0, sizeof(ring));
    ring[i] = 1.0f;
    lastRingHash = 0xFFFFFFFFu;
    writeRingMY9221(ring);
    delay(45);
  }

  // Step 6: 15-LED NeoPixel Chain over I2C (cmd 0x04)
  Serial.println("[C6DIAG] Step 6/6: 15-LED Chain (5-LED + 10-LED on C6 G19) -> R, G, B, OFF...");
  for (int c = 0; c < 3; ++c) {
    CRGB col = (c == 0) ? CRGB::Red : ((c == 1) ? CRGB::Green : CRGB::Blue);
    for (int i = 0; i < 15; ++i) leds[i] = col;
    lastStripHash = 0xFFFFFFFFu;
    writeStrip15(leds);
    delay(400);
  }
  for (int i = 0; i < 15; ++i) leds[i] = CRGB::Black;
  lastStripHash = 0xFFFFFFFFu;
  writeStrip15(leds);

  // Bonus Live 10-second Input Test (Encoder + Reed G18 + 12-Key Keypad G20 over I2C!)
  Serial.println("[C6DIAG] Live 10s Input Test: turn Encoder, wave magnet on Reed (G18), or tap Keypad (G20)!");
  int32_t clicks = 0;
  bool prevReed = false;
  std::memset(ring, 0, sizeof(ring));
  ring[0] = 1.0f;
  lastRingHash = 0xFFFFFFFFu;
  writeRingMY9221(ring);
  clockCacheValid = false;
  writeClockTM1637("0000", false);

  const uint32_t t0 = millis();
  while (millis() - t0 < 10000) {
    int8_t d = 0;
    uint8_t ab = 3;
    bool reed = false;
    uint8_t keyRaw = 0;
    if (pollC6Status(d, ab, reed, keyRaw)) {
      if (reed != prevReed) {
        prevReed = reed;
        Serial.printf("[C6DIAG] REED-I2C (G18) -> %s\n", reed ? "CLOSED (magnet)" : "OPEN");
      }
      if (keyRaw != 0) {
        char k = decodeKeypadByte(keyRaw);
        Serial.printf("[C6DIAG] KEY-I2C (G20) byte=0x%02X -> '%c'\n", keyRaw, k ? k : '?');
        M5.Speaker.tone(920, 30);
      }
      if (d != 0) {
        clicks += d;
        Serial.printf("[C6DIAG] ENC-I2C CLICK %+d -> total=%+ld (AB=%u%u)\n",
          d, static_cast<long>(clicks), (ab >> 1) & 1, ab & 1);
        char buf[5];
        int32_t clamped = clicks;
        if (clamped < -999) clamped = -999;
        if (clamped > 9999) clamped = 9999;
        if (clamped < 0) std::snprintf(buf, sizeof(buf), "-%03ld", static_cast<long>(-clamped));
        else             std::snprintf(buf, sizeof(buf), "%04ld", static_cast<long>(clamped));
        clockCacheValid = false;
        writeClockTM1637(buf, false);

        int pos = static_cast<int>(clicks % 24);
        if (pos < 0) pos += 24;
        std::memset(ring, 0, sizeof(ring));
        ring[pos] = 1.0f;
        lastRingHash = 0xFFFFFFFFu;
        writeRingMY9221(ring);
      }
    }
    delay(20);
  }

  Serial.printf("[C6DIAG] === DONE | I2C-Read=%s | Live Encoder Clicks=%+ld ===\n\n",
    readOk ? "PASS" : "FAIL", static_cast<long>(clicks));
  std::snprintf(diagState.statusMsg, sizeof(diagState.statusMsg), "C6DIAG %s (ENC=%+ld)",
    readOk ? "OK" : "READ FAIL", static_cast<long>(clicks));
}

void CoreS3HAL::diagPlayWav(char ch) {
  playNatoWav(ch, 1.0f);
  std::snprintf(diagState.statusMsg, sizeof(diagState.statusMsg), "PLAY WAV '%c'", ch);
  Serial.printf("[DIAG] Playing NATO WAV '%c' (LittleFS=%d SD=%d)\n", ch, hasFs ? 1 : 0, hasSd ? 1 : 0);
}

bool CoreS3HAL::diagTick(uint32_t dtMs) {
  M5.update();
  diagAnimMs += dtMs;
  diagDisplayMs += dtMs;
  if (!hasC6Io || btnExtIoAddr == 0) {
    diagAutoScanMs += dtMs;
    if (diagAutoScanMs >= 1000u) {
      diagAutoScanMs = 0;
      reprobeI2c();
      diagDisplayMs = 100; // Refresh I2C pills immediately if newly found
    }
  } else {
    diagAutoScanMs = 0;
  }

  // On-screen 2-page interactive DIAG touch controls (zero USB needed!)
  auto td = M5.Touch.getDetail();
  const bool touched = td.isPressed();
  bool wantsExit = false;
  if (touched && !diagPrevTouch) {
    const int tx = td.x;
    const int ty = td.y;
    if (diagState.diagPage == 0) {
      // PAGE 1: Tap KEYPAD box (x=164..312, y=54..82) to power-cycle Port A & re-zero capacitive keypad!
      if (tx >= 164 && tx <= 312 && ty >= 54 && ty <= 82) {
        M5.Speaker.tone(1300, 30);
        powerCyclePortA();
        diagDisplayMs = 100;
      } else if (ty >= 186) {
        int btnIdx = (tx - 7) / 78;
        if (btnIdx < 0) btnIdx = 0;
        if (btnIdx > 3) btnIdx = 3;
        if (btnIdx == 0) {
          M5.Speaker.tone(1200, 30);
          diagResetPeak();
          runI2cScan();
        } else if (btnIdx == 1) {
          M5.Speaker.tone(1400, 30);
          calibrateGyroBias();
          diagResetPeak();
          std::snprintf(diagState.statusMsg, sizeof(diagState.statusMsg), "GYRO + TILT ZEROED");
        } else if (btnIdx == 2) {
          M5.Speaker.tone(1100, 25);
          diagState.diagPage = 1;
          diagDisplayMs = 100; // Redraw immediately
        } else if (btnIdx == 3) {
          M5.Speaker.tone(880, 40);
          wantsExit = true;
        }
      }
    } else {
      // PAGE 2: 3x3 Component Toggle Grid (y = 28..176) + Bottom 3 Nav Buttons (y >= 190)
      if (ty >= 190) {
        int navIdx = (tx - 7) / 104;
        if (navIdx < 0) navIdx = 0;
        if (navIdx > 2) navIdx = 2;
        if (navIdx == 0) {
          M5.Speaker.tone(1000, 25);
          diagState.diagPage = 0;
          diagDisplayMs = 100;
        } else if (navIdx == 1) {
          // ALL OFF: turn every component toggle OFF cleanly
          M5.Speaker.tone(700, 40);
          diagState.togClock = false;
          diagState.togRing = false;
          diagState.togLed15 = false;
          diagState.togMorse = false;
          diagState.togBtnLeds = false;
          diagState.togOled = false;
          diagState.togHaptic = false;
          drvRtpStopMs = 0;
          if (hasDrv) {
            auto drvReg = [](uint8_t reg, uint8_t val) {
              Wire.beginTransmission(I2C_ADDR_HAPTIC);
              Wire.write(reg);
              Wire.write(val);
              Wire.endTransmission();
            };
            drvReg(0x02, 0x00); // RTP = 0
            drvReg(0x17, 0xC0); // Restore Tier 2 Hot Closed-Loop LRA
            drvReg(0x1D, 0x80);
            drvReg(0x01, 0x00);
          }
          diagSetClock("    ", false);
          diagSetRingMode(0, 0);
          diagSetLedMode(0);
          diagSetMorseRgb(0, 0, 0);
          if (btnExtIoAddr != 0) {
            for (int i = 0; i < 3; ++i) extioWrite(btnExtIoAddr, static_cast<uint8_t>(i * 2 + 1), false);
            extioWriteRgb(btnExtIoAddr, 7, 0, 0, 0);
            lastSimonLedMask = 0x00;
          }
          if (hasOled) {
            oled.clearBuffer();
            oled.sendBuffer();
            Wire.setClock(100000);
            lastOledMask = 0xFF;
          }
          std::snprintf(diagState.statusMsg, sizeof(diagState.statusMsg), "ALL OUTPUTS OFF");
        } else if (navIdx == 2) {
          if (diagState.togHaptic || drvRtpStopMs != 0) {
            diagState.togHaptic = false;
            drvRtpStopMs = 0;
            if (hasDrv) {
              auto drvReg = [](uint8_t reg, uint8_t val) {
                Wire.beginTransmission(I2C_ADDR_HAPTIC);
                Wire.write(reg);
                Wire.write(val);
                Wire.endTransmission();
              };
              drvReg(0x02, 0x00);
              drvReg(0x17, 0xC0);
              drvReg(0x1D, 0x80);
              drvReg(0x01, 0x00);
            }
          }
          M5.Speaker.tone(880, 40);
          wantsExit = true;
        }
      } else if (ty >= 26 && ty <= 178) {
        int col = (tx - 7) / 104;
        int row = (ty - 29) / 49;
        if (col < 0) col = 0;
        if (col > 2) col = 2;
        if (row < 0) row = 0;
        if (row > 2) row = 2;
        const int idx = row * 3 + col;
        M5.Speaker.tone(1150, 20);

        if (idx == 0) {
          // CLK 12:34 toggle
          diagState.togClock = !diagState.togClock;
          diagSetClock(diagState.togClock ? "1234" : "    ", diagState.togClock);
        } else if (idx == 1) {
          // RING 24 sweep toggle
          diagState.togRing = !diagState.togRing;
          diagSetRingMode(diagState.togRing ? 3 : 0, 0);
        } else if (idx == 2) {
          // LED 15 chase toggle
          diagState.togLed15 = !diagState.togLed15;
          diagSetLedMode(diagState.togLed15 ? 4 : 0);
        } else if (idx == 3) {
          // MORSE 8mm RGB LED toggle
          diagState.togMorse = !diagState.togMorse;
          lastMorseRgbPacked = 0xFFFFFFFFu;
          writeMorseLedP9813(diagState.togMorse ? 255 : 0, diagState.togMorse ? 180 : 0, diagState.togMorse ? 40 : 0);
          std::snprintf(diagState.statusMsg, sizeof(diagState.statusMsg),
            diagState.togMorse ? "MORSE LED ON" : "MORSE LED OFF");
        } else if (idx == 4) {
          // BTN LEDS (Simon R/Y/B + Morse TX keycap on EXT.IO2) toggle
          diagState.togBtnLeds = !diagState.togBtnLeds;
          if (btnExtIoAddr != 0) {
            for (int i = 0; i < 3; ++i) {
              extioWrite(btnExtIoAddr, static_cast<uint8_t>(i * 2 + 1), diagState.togBtnLeds);
            }
            extioWriteRgb(btnExtIoAddr, 7, 0, diagState.togBtnLeds ? 180 : 0, diagState.togBtnLeds ? 255 : 0);
            lastSimonLedMask = diagState.togBtnLeds ? 0x07 : 0x00;
            std::snprintf(diagState.statusMsg, sizeof(diagState.statusMsg),
              diagState.togBtnLeds ? "BTN LEDS ON" : "BTN LEDS OFF");
          } else {
            diagState.togBtnLeds = false;
            std::snprintf(diagState.statusMsg, sizeof(diagState.statusMsg), "NO EXT.IO2 AT 0x45");
          }
        } else if (idx == 5) {
          // OLED alignment pattern toggle
          diagState.togOled = !diagState.togOled;
          if (diagState.togOled) {
            diagTestOled();
            if (!hasOled) diagState.togOled = false;
          } else if (hasOled) {
            oled.clearBuffer();
            oled.sendBuffer();
            Wire.setClock(100000);
            lastOledMask = 0xFF;
            std::snprintf(diagState.statusMsg, sizeof(diagState.statusMsg), "OLED OFF");
          }
        } else if (idx == 6) {
          // HAPTIC continuous toggle (ON / OFF)
          diagState.togHaptic = !diagState.togHaptic;
          drvRtpStopMs = 0;
          auto drvReg = [](uint8_t reg, uint8_t val) {
            Wire.beginTransmission(I2C_ADDR_HAPTIC);
            Wire.write(reg);
            Wire.write(val);
            Wire.endTransmission();
          };
          if (diagState.togHaptic) {
            if (!hasDrv) {
              diagState.togHaptic = false;
              std::snprintf(diagState.statusMsg, sizeof(diagState.statusMsg), "NO HAPTIC AT 0x5A");
            } else {
              drvReg(0x1D, 0x81); // LRA_OPEN_LOOP = 1
              drvReg(0x17, 0xC8); // ODCLAMP ~4.0V peak
              drvReg(0x20, 48);   // Faceplate-mounted resonance peak (211.6 Hz)
              drvReg(0x01, 0x05); // RTP mode
              drvReg(0x02, 0x7F); // +100% drive
              std::snprintf(diagState.statusMsg, sizeof(diagState.statusMsg), "HAPTIC ON (TAP TO STOP)");
            }
          } else {
            if (hasDrv) {
              drvReg(0x02, 0x00); // RTP = 0
              drvReg(0x17, 0xC0); // Restore Tier 2 Hot Closed-Loop LRA
              drvReg(0x1D, 0x80);
              drvReg(0x01, 0x00);
            }
            std::snprintf(diagState.statusMsg, sizeof(diagState.statusMsg), "HAPTIC OFF");
          }
        } else if (idx == 7) {
          // NATO WAV one-shot cycle
          static constexpr char NATO_SEQ[] = "~AF079!BCDEGHJKLMNPQRSTUVWXYZ1234568";
          const char ch = NATO_SEQ[diagNatoIdx % (sizeof(NATO_SEQ) - 1)];
          diagNatoIdx = static_cast<uint8_t>((diagNatoIdx + 1) % (sizeof(NATO_SEQ) - 1));
          diagPlayWav(ch);
        } else if (idx == 8) {
          // C6 I2C bridge full diagnostic
          diagTestC6Bridge();
        }
        diagDisplayMs = 100; // Redraw immediately
      }
    }
  }
  diagPrevTouch = touched;
  if (wantsExit) return true;

  // 1. Reed Switch + 3. Encoder + 5. Keypad (via ESP32-C6 0x30 when present; else legacy Port B/C)
  if (hasC6Io) {
    int8_t  delta = 0;
    uint8_t ab = 3;
    bool    c6Reed = false;
    uint8_t c6Key = 0;
    if (pollC6Status(delta, ab, c6Reed, c6Key)) {
      if (c6Reed != diagState.lidClosed) {
        diagState.lidClosed = c6Reed;
        Serial.printf("[DIAG] C6 Reed (G18) -> %s\n", c6Reed ? "CLOSED (magnet)" : "OPEN");
      }
      diagState.encRawAB = ab;
      if (delta != 0) {
        diagState.encCount += delta;
        Serial.printf("[DIAG] C6-PCNT Encoder CLICK %+d -> count=%ld (AB=%u%u)\n",
          delta, static_cast<long>(diagState.encCount), (ab >> 1) & 1, ab & 1);
      }
      if (c6Key != 0) {
        char k = decodeKeypadByte(c6Key);
        diagState.lastKeyHex = c6Key;
        if (k != 0) diagState.lastKey = k;
        Serial.printf("[DIAG] C6 Keypad (G20) byte=0x%02X -> '%c'\n", c6Key, k ? k : '?');
        M5.Speaker.tone(920, 30);
      }
    }
  } else {
    const bool prevReed = diagState.lidClosed;
    diagState.lidClosed = (digitalRead(PIN_REED_SWITCH) == LOW);
    if (diagState.lidClosed != prevReed) {
      Serial.printf("[DIAG] Reed G9 -> %s\n", diagState.lidClosed ? "CLOSED (magnet)" : "OPEN");
    }
  }

  // 2. BMI270 IMU (no haptic blanking in DIAG so you can measure raw vibration leakage!)
  if (M5.Imu.update()) {
    auto d = M5.Imu.getImuData();
    const float gx = d.gyro.x - gyroBiasX;
    const float gy = d.gyro.y - gyroBiasY;
    const float gz = d.gyro.z - gyroBiasZ;
    float rawOmega = std::sqrt(gx * gx + gy * gy + gz * gz);
    if (rawOmega < 0.6f) rawOmega = 0.0f;

    const float accMag = std::sqrt(d.accel.x * d.accel.x + d.accel.y * d.accel.y + d.accel.z * d.accel.z);
    if (accMag > 0.2f) {
      float cosA = (d.accel.x * refAccX + d.accel.y * refAccY + d.accel.z * refAccZ) / accMag;
      if (cosA < -1.0f) cosA = -1.0f;
      if (cosA >  1.0f) cosA =  1.0f;
      float deg = std::acos(cosA) * (180.0f / 3.14159265f);
      if (deg < 0.5f) deg = 0.0f;
      diagState.tiltDeg = deg;
    }

    const float linG = std::fabs(accMag - refAccMag);
    const float linShock = (linG > 0.08f) ? ((linG - 0.08f) * 320.0f) : 0.0f;
    const float rawAgitation = rawOmega + linShock;
    if (rawAgitation > filteredOmega) {
      filteredOmega = rawAgitation;
    } else {
      filteredOmega = filteredOmega * 0.78f + rawAgitation * 0.22f;
    }
    diagState.omegaDegS = filteredOmega;
    if (filteredOmega > diagState.peakOmegaDegS) diagState.peakOmegaDegS = filteredOmega;
  }

  // 3b. Legacy EXT.IO2 #1 encoder fallback (only when C6 absent)
  if (!hasC6Io && hasExtIo1) {
    if (encPendingDetents != 0) {
      int16_t delta = encPendingDetents;
      encPendingDetents = 0;
      diagState.encCount += delta;
      Serial.printf("[DIAG] Encoder CLICK %+d -> count=%ld (AB=%u%u seen=0x%X)\n",
        delta, static_cast<long>(diagState.encCount),
        (diagState.encRawAB >> 1) & 1, diagState.encRawAB & 1, encSeenMask);
    }
  }

  // 4. Simon R/Y/B (active-LOW) + Morse TX Mech Keycap (active-HIGH!) on EXT.IO2
  if (btnExtIoAddr != 0) {
    uint8_t bits = extioReadAll(btnExtIoAddr);
    for (int i = 0; i < 4; ++i) {
      const bool rawHigh = ((bits >> (i * 2)) & 1u) != 0;
      const bool dn = (i == 3) ? rawHigh : !rawHigh; // Simon 0..2 = active-LOW, Morse TX (IO6) = active-HIGH!
      if (dn != diagState.btnDown[i]) {
        diagState.btnDown[i] = dn;
        Serial.printf("[DIAG] Button IO%d (%s) -> %s\n", i * 2,
          i == 0 ? "SIM_R" : (i == 1 ? "SIM_Y" : (i == 2 ? "SIM_B" : "MORSE_TX")),
          dn ? "DOWN" : "UP");
        if (!diagState.togBtnLeds) {
          if (i < 3) {
            extioWrite(btnExtIoAddr, static_cast<uint8_t>(i * 2 + 1), dn);
          } else {
            extioWriteRgb(btnExtIoAddr, 7, 0, dn ? 180 : 0, dn ? 255 : 0);
          }
          lastSimonLedMask = 0xFF;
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

  // 6. Animated 15-LED chase mode (mode 4 -> C6 GPIO 19 or Port B G8 fallback)
  if (diagLedMode == 4 && (diagAnimMs % 140) < dtMs) {
    int pos = static_cast<int>((diagAnimMs / 140) % 15);
    for (int i = 0; i < 15; ++i) leds[i] = CRGB::Black;
    leds[pos] = (pos < 5) ? CRGB::Red : CRGB::Green;
    writeStrip15(leds);
  }

  // 7. Animated 24-LED Ring modes (1 = blink idx, 3 = sweep 0..23)
  if ((hasC6Io || hasExtIo1) && (diagRingMode == 1 || diagRingMode == 3)) {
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

  // 8. Refresh CoreS3 DIAG screen + battery telemetry at ~10 Hz
  if (diagDisplayMs >= 100) {
    diagDisplayMs = 0;
    diagState.batLevel     = M5.Power.getBatteryLevel();
    diagState.batVoltageMv = M5.Power.getBatteryVoltage();
    diagState.batCharging  = static_cast<int8_t>(M5.Power.isCharging());
    display.renderDiag(diagState);
  }
  return false;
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
