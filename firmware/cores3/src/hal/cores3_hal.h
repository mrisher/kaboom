// ============================================================================
// firmware/cores3/src/hal/cores3_hal.h
// M5Stack CoreS3 Hardware Driver Layer matching GoTronic Order n°000696398 BOM.
// ============================================================================
#pragma once

#include <Arduino.h>
#include <Wire.h>
#include <LittleFS.h>
#include <SD.h>
#include <M5Unified.h>
#include <FastLED.h>
#include <Adafruit_DRV2605.h>
#include <U8g2lib.h>
#include <TM1637Display.h>
#include "../core/config.h"
#include "cores3_display.h"

namespace bomb {

// --- Hardware Pin & I2C Constants (Confirmed BOM) ---
constexpr uint8_t PIN_PORTA_SDA   = 2;    // CoreS3 Port A I2C
constexpr uint8_t PIN_PORTA_SCL   = 1;
constexpr uint8_t PIN_LED_CHAIN   = 8;    // Port B G8: 5-LED ZIP [0..4] -> 10-LED Grove [5..14]
constexpr uint8_t PIN_REED_SWITCH = 9;    // Port B G9: Grove Magnetic Reed Switch (NO, active-low)
constexpr uint8_t PIN_KEYPAD_RX   = 18;   // Port C UART RX (12-Key Touch Keypad 101020636)
constexpr uint8_t PIN_KEYPAD_TX   = 17;   // Port C UART TX

constexpr uint8_t I2C_ADDR_C6_IO  = 0x30; // ESP32-C6 SuperMini I2C Bridge (ALL 7 native GPIO/UART peripherals!)
// Verified ESP32-C6 SuperMini (20-pin) Daughterboard Wiring (firmware/esp32c6_io):
//   CoreS3 ONLY uses Port A (Red, I2C)! Port B and Port C remain EMPTY (zero standoffs cut!).
//   Side 1 (TX, RX, 0..7):
//     GPIO  0 / 1  : Rotary Encoder (111020001) SIGA(Yel)/SIGB(Wht) | GND only (NO 5V!) [Hardware PCNT - VERIFIED]
//     GPIO  2 / 3  : 4-Digit Clock  (104030003) CLK(Yel)/DIO(Wht)   | 3V3 + GND         [TM1637Display - VERIFIED]
//     GPIO  4 / 5  : 24-LED Ring    (104030013) DCKI/DI             | 3V3 + GND         [Grove_LED_Bar LED_CIRCULAR_24 - VERIFIED]
//     GPIO  6 / 7  : CoreS3 Port A  SDA(Wht)/SCL(Yel)               | 5V + GND (Hub)    [I2C Slave 0x30]
//     TX(16)/RX(17): Morse 8mm RGB  (104020048) CI/DI (IN socket!)  | 3V3 + GND         [ChainableLED - VERIFIED]
//   Side 2 (5V, GND, 3V3, 20, 19, 18, 15, 14, 9, 8):
//     GPIO 18      : Magnetic Reed  (101020038) SIG(Yel)->18        | VCC(Red)->GND (NO 5V!)
//     GPIO 19      : 5+10 LED Chain (35129+104020131) DIN->19       | 5V + GND          [FastLED 15 LEDs]
//     GPIO 20      : 12-Key Keypad  (101020636) TX->20              | 3V3 + GND         [Serial1 9600 RX-only]
//     Port A Hub Red (5V) feeds C6 5V pin -> onboard 3.3V LDO powers C6 + 3V3 rail (Clock, Ring, Morse, Keypad).
//     Note: Clock, 24-LED Ring, Morse RGB & Keypad run on 3V3 for 100% 3.3V logic compatibility!
constexpr uint8_t I2C_ADDR_OLED   = 0x3C; // Bottom-corner 0.96" SSD1315 OLED
constexpr uint8_t I2C_ADDR_EXTIO1 = 0x45; // EXT.IO2 (Buttons when 0x30 C6 Bridge present; else legacy #1)
constexpr uint8_t I2C_ADDR_EXTIO2 = 0x46; // EXT.IO2 #2: Btns(0-3), BtnLEDs(4-7)
constexpr uint8_t I2C_ADDR_HAPTIC = 0x5A; // DRV2605L Haptic Motor

// ESP-NOW Sync Packet (CoreS3 <-> Cardputer Adv)
struct __attribute__((packed)) EspNowSyncPacket {
  uint32_t magic;       // 0x4B544233 ("KTB3")
  uint32_t seed;
  uint8_t  difficulty;
  uint8_t  phase;
  uint8_t  stage;
  uint8_t  strikes;
  uint16_t remainingSec;
};

class CoreS3HAL {
public:
  void begin();
  void pollEncoderFast(); // 1 kHz quadrature poll (catches fast EC11 clicks between 20ms game ticks!)
  void sampleInputs(BombInputs& inp, uint32_t dtMs);
  void applyImmediateCues(const BombOutputs& out);
  void applyOutputs(const BombOutputs& out, uint32_t dtMs = TICK_MS);
  void forceDisplayRedraw() { lastDisplayHash = 0xFFFFFFFFu; }
  void flushKeypadQueue();
  bool hasPatchMatrix() const { return hasPatchHw; }
  // Lightweight Simon button & encoder/ring helpers for intro unlock gate
  int pollSimonButtonEdge();
  void setSimonButtonLeds(bool r, bool y, bool b);
  int pollEncoderDelta();
  void setRing24(const float ringLed[24]);
  bool isLidClosed();

  // Bench bring-up & calibration helpers
  void runI2cScan();
  void reprobeI2c();
  void powerCyclePortA();
  bool reprogramExtIo2To0x46();
  void calibrateGyroBias();
  void injectSerialBridge(int8_t pinA, int8_t pinB, bool add, BombInputs& inp);

  // Interactive DIAG / Hardware Bring-Up Mode
  void diagEnter();
  bool diagTick(uint32_t dtMs); // Returns true if user tapped EXIT button on screen!
  void diagSetLedMode(uint8_t mode);             // 0=OFF, 1=RED, 2=GRN, 3=BLU, 4=CHASE
  void diagSetRingMode(uint8_t mode, int8_t idx = 0); // 0=OFF, 1=BLINK_IDX, 2=SOLID_IDX, 3=SWEEP
  void diagSetClock(const char text[5], bool colon);
  void diagSetMorseRgb(uint8_t r, uint8_t g, uint8_t b);
  void diagTestOled();
  void diagBuzz(uint8_t waveformId);
  void diagBuzzTest();
  void diagBuzzMax();
  void diagDumpExtIo();
  void diagTestEncoderPortB();
  void diagTestClockPortB();
  void diagTestC6Bridge();
  void diagPlayWav(char ch);
  void diagResetPeak();

private:
  CoreS3Display display;
  Adafruit_DRV2605 drv;
  bool hasC6Io = false;
  bool hasDrv = false;
  bool hasOled = false;
  bool hasExtIo1 = false;
  bool hasExtIo2 = false;
  uint8_t btnExtIoAddr = 0; // Active EXT.IO2 address for Simon/Morse buttons (0x46 or 0x45 when 0x30 present)
  bool hasFs = false;
  bool hasSd = false;
  bool hasPatchHw = false; // Set true once FH206 2x6 continuity matrix hardware is wired
  uint8_t drvLraPeriod = 48; // Faceplate-mounted LRA peak resonance (PER=48, 211.6 Hz)
  uint32_t drvRtpStopMs = 0; // Non-blocking stop deadline for Open-Loop STRIKE RTP pulse

  U8G2_SSD1306_128X64_NONAME_F_HW_I2C oled{ U8G2_R2, U8X8_PIN_NONE, PIN_PORTA_SCL, PIN_PORTA_SDA };
  CRGB leds[15] = {};

  // IMU gyro + upright-tilt calibration + fast-attack agitation filter + haptic blanking
  float gyroBiasX = 0.0f, gyroBiasY = 0.0f, gyroBiasZ = 0.0f;
  float refAccX = 0.0f, refAccY = 0.0f, refAccZ = 1.0f; // Calibrated upright gravity unit vector
  float refAccMag = 1.0f;                               // Calibrated 1g baseline magnitude for linear shock
  float filteredOmega = 0.0f;
  uint32_t hapticBlankMs = 0;
  uint32_t imuWarmupMs = 800; // 0.8s post-boot/post-cal grace window so setting box down never strikes

  // Edge tracking & dirty-check output caches
  bool prevSimonBtn[3] = { false, false, false };
  uint8_t prevEncAB = 0x03;
  int8_t  encQuarterSteps = 0;
  int8_t  encLastDir = 0;
  uint32_t encLastEdgeMs = 0;
  int16_t encPendingDetents = 0;
  uint32_t lastEncPollUs = 0;
  uint8_t encSeenMask = 0; // Bitmask of AB states seen (0..3) for DIAG wiring verify
  char lastOledModel[12] = {};
  uint8_t lastOledMask = 0xFF;
  uint8_t lastOledDiff = 0xFF;
  bool lastOledVis = false;

  char lastClockText[5] = {};
  bool lastClockColon = false;
  bool clockCacheValid = false;
  uint32_t lastRingHash = 0xFFFFFFFFu;
  uint32_t lastStripHash = 0xFFFFFFFFu;
  uint32_t lastMorseRgbPacked = 0xFFFFFFFFu;
  uint32_t lastKeyRgbPacked = 0xFFFFFFFFu;
  uint8_t  lastSimonLedMask = 0xFF;
  uint32_t lastDisplayHash = 0xFFFFFFFFu;
  uint32_t displayRefreshMs = 0;

  // Interactive DIAG state
  DiagSnapshot diagState{};
  uint8_t diagLedMode = 0;
  uint8_t diagRingMode = 0;
  int8_t  diagRingIdx = 0;
  uint32_t diagAnimMs = 0;
  uint32_t diagDisplayMs = 0;
  uint32_t diagAutoScanMs = 0;
  bool diagPrevTouch = false;
  uint8_t diagNatoIdx = 0;

  // Low-level EXT.IO2 I2C helpers (M5Stack U011-B official register protocol)
  void initExtIo1();
  void initExtIo2(uint8_t addr);
  bool pollC6Status(int8_t& encDeltaOut, uint8_t& rawAbOut, bool& reedClosedOut, uint8_t& keypadRawOut);
  void writeStrip15(const CRGB strip[15]);
  void extioSetMode(uint8_t addr, uint8_t pin, uint8_t mode);
  void extioWrite(uint8_t addr, uint8_t pin, bool high);
  void extioWriteRgb(uint8_t addr, uint8_t pin, uint8_t r, uint8_t g, uint8_t b);
  uint8_t extioReadAll(uint8_t addr);

  // Peripheral output helpers
  void writeClockTM1637(const char text[5], bool colon);
  void writeRingMY9221(const float ringLed[24]);
  void writeMorseLedP9813(uint8_t r, uint8_t g, uint8_t b);
  void writeBottomOled(const BottomOledState& st);
  void playSound(SoundEffect sfx, uint8_t strikes = 0, uint8_t difficulty = 1);
  void playNatoWav(char ch, float signalStrength);
  void updateRadioTunerAudio(bool active, uint8_t dist, bool dialMoved);
  void playHaptic(HapticEffect eff);
};

} // namespace bomb
