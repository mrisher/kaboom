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

constexpr uint8_t I2C_ADDR_OLED   = 0x3C; // Bottom-corner 0.96" SSD1315 OLED
constexpr uint8_t I2C_ADDR_EXTIO1 = 0x45; // EXT.IO2 #1: Encoder(0-1), Clock(2-3), 24-Ring(4-5), MorseLED(6-7)
constexpr uint8_t I2C_ADDR_EXTIO2 = 0x46; // EXT.IO2 #2: Btns(0-3), BtnLEDs(4-7) (reprogram from 0x45!)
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
  void sampleInputs(BombInputs& inp, uint32_t dtMs);
  void applyOutputs(const BombOutputs& out);

  // Bench bring-up helpers
  void runI2cScan();
  void calibrateGyroBias();
  void injectSerialBridge(int8_t pinA, int8_t pinB, bool add, BombInputs& inp);

private:
  CoreS3Display display;
  Adafruit_DRV2605 drv;
  bool hasDrv = false;
  bool hasOled = false;
  bool hasExtIo1 = false;
  bool hasExtIo2 = false;
  bool hasFs = false;
  bool hasSd = false;

  U8G2_SSD1306_128X64_NONAME_F_HW_I2C oled{ U8G2_R0, U8X8_PIN_NONE };
  CRGB leds[15] = {};

  // IMU gyro bias + EMA filter + haptic blanking
  float gyroBiasX = 0.0f, gyroBiasY = 0.0f, gyroBiasZ = 0.0f;
  float filteredOmega = 0.0f;
  uint32_t hapticBlankMs = 0;

  // Edge tracking
  bool prevSimonBtn[3] = { false, false, false };
  uint8_t prevEncAB = 0;
  char lastOledModel[12] = {};
  uint8_t lastOledMask = 0xFF;
  bool lastOledVis = false;

  // Low-level EXT.IO2 I2C helpers (M5Stack U011-B register protocol)
  void extioSetMode(uint8_t addr, uint8_t pin, uint8_t mode);
  void extioWrite(uint8_t addr, uint8_t pin, bool high);
  uint8_t extioReadAll(uint8_t addr);

  // Peripheral output helpers
  void writeClockTM1637(const char text[5], bool colon);
  void writeRingMY9221(const float ringLed[24]);
  void writeBottomOled(const BottomOledState& st);
  void playSound(SoundEffect sfx);
  void playNatoWav(char ch, float signalStrength);
  void updateRadioTunerAudio(bool active, uint8_t dist, bool dialMoved);
  void playHaptic(HapticEffect eff);
};

} // namespace bomb
