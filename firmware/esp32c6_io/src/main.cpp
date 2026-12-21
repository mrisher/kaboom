// ============================================================================
// firmware/esp32c6_io/src/main.cpp
// ESP32-C6 SuperMini I2C Peripheral (0x30) for VH96 Keep Talking Bomb
//
// ALL 10 signal pins sit sequentially on Side 1 (TX, RX, 0..7):
//   GPIO  0 : Rotary Encoder SIGA (Yellow)  [Hardware PCNT, GND only / NO 5V! - VERIFIED]
//   GPIO  1 : Rotary Encoder SIGB (White)   [Hardware PCNT, internal 3.3V pullup]
//   GPIO  2 : 4-Digit Clock  CLK  (Yellow)  [Official TM1637Display, 3V3 + GND - VERIFIED]
//   GPIO  3 : 4-Digit Clock  DIO  (White)   [Official TM1637Display, 3V3 + GND]
//   GPIO  4 : 24-LED Ring    DCKI           [Official Grove_LED_Bar LED_CIRCULAR_24, 3V3 + GND - VERIFIED]
//   GPIO  5 : 24-LED Ring    DI             [Official Grove_LED_Bar LED_CIRCULAR_24, 3V3 + GND]
//   GPIO  6 : CoreS3 Port A  SDA  (White)   [I2C Slave 0x30, 5V + GND from Port A Hub]
//   GPIO  7 : CoreS3 Port A  SCL  (Yellow)  [I2C Slave 0x30]
//   GPIO 16 : Morse 8mm RGB  CI/CLK (TX)    [Official ChainableLED, IN socket, 3V3 + GND - VERIFIED]
//   GPIO 17 : Morse 8mm RGB  DI/DATA (RX)   [Official ChainableLED, IN socket, 3V3 + GND]
//
// Side 2 (5V, GND, 3V3, 20, 19, 18, 15, 14, 9, 8):
//   GPIO 18 : Magnetic Reed Switch (101020038) SIG(Yel) -> 18, VCC(Red) -> GND (NO 5V!)
//   GPIO 19 : 5-LED -> 10-LED NeoPixel Chain (15 LEDs) DIN -> 19, 5V + GND [Official FastLED]
//   GPIO 20 : 12-Key Touch Keypad (101020636) TX -> 20, 3V3 + GND [Serial1 9600 8N1 RX-only]
//   - Port A Hub Red (5V) feeds C6 5V pin -> onboard 3.3V LDO powers C6 + 3V3 rail (Clock, Ring, Morse, Keypad).
//   - GPIOs 15, 14 remain free spares; 9/8 strapping pins untouched.
//
// Also exposes interactive USB-C Serial commands (115200 baud) so you can
// bench-test all 7 modules standalone before plugging into CoreS3 Port A!
// ============================================================================
#include <Arduino.h>
#include <Wire.h>
#include <TM1637Display.h>
#include <ChainableLED.h>
#include <Grove_LED_Bar.h>
#include <FastLED.h>
#include <driver/pulse_cnt.h>
#include <driver/gpio.h>
#include <cstring>

// --- Pin Map ---
static constexpr int PIN_ENC_A     = 0;   // Yellow (SIGA)
static constexpr int PIN_ENC_B     = 1;   // White  (SIGB)
static constexpr int PIN_CLK_CLK   = 2;   // Yellow (CLK)
static constexpr int PIN_CLK_DIO   = 3;   // White  (DIO)
static constexpr int PIN_RING_DCKI = 4;   // Ring DCKI
static constexpr int PIN_RING_DI   = 5;   // Ring DI
static constexpr int PIN_I2C_SDA   = 6;   // CoreS3 Port A SDA (White)
static constexpr int PIN_I2C_SCL   = 7;   // CoreS3 Port A SCL (Yellow)
static constexpr int PIN_MORSE_CLK = 16;  // TX pin -> Morse CI/CLK
static constexpr int PIN_MORSE_DAT = 17;  // RX pin -> Morse DI/DATA
static constexpr int PIN_REED_SW   = 18;  // Side 2: Reed Switch SIG (Yel); VCC(Red)->GND, NO 5V!
static constexpr int PIN_LED_CHAIN = 19;  // Side 2: 5-LED [0..4] -> 10-LED [5..14] NeoPixel DIN
static constexpr int PIN_KEYPAD_RX = 20;  // Side 2: 12-Key Touch Keypad TX -> C6 Serial1 RX (3V3)
static constexpr int PIN_KEYPAD_TX = 14;  // Side 2: Unused spare dummy TX (avoids Serial1 stealing default TX1=GPIO5!)

static constexpr uint8_t I2C_SLAVE_ADDR = 0x30;
static constexpr uint8_t I2C_MAGIC      = 0xC6;
static constexpr uint8_t NUM_STRIP_LEDS = 15;

// --- Official Peripheral Drivers ---
class Ring24 : public Origin::LedDevice {
public:
  Ring24(uint32_t pinClk, uint32_t pinDat)
    : Origin::LedDevice(pinClk, pinDat, false, LED_CIRCULAR_24) {}
  void writeLevels(const uint8_t lvl[24]) {
    for (int i = 0; i < 24; ++i) led[i] = lvl[i];
    send();
  }
};

static TM1637Display clockDisp(PIN_CLK_CLK, PIN_CLK_DIO);
static Ring24        ring24(PIN_RING_DCKI, PIN_RING_DI);
static ChainableLED  morseLed(PIN_MORSE_CLK, PIN_MORSE_DAT, 1);
static CRGB          stripLeds[NUM_STRIP_LEDS] = {};

// --- Reed Switch & 12-Key Keypad Queue State ---
static bool    prevReedClosed = false;
static uint8_t keyQueue[16]   = {};
static volatile uint8_t keyHead = 0;
static volatile uint8_t keyTail = 0;
static uint8_t lastKeyRaw = 0;
static uint32_t keyRxCount = 0;

static char decodeKeypadByte(uint8_t b) {
  static constexpr char MAP[12] = { '1','2','3','4','5','6','7','8','9','*','0','#' };
  if (b >= 0xE1 && b <= 0xEC) return MAP[b - 0xE1];
  return 0;
}

// --- Silicon PCNT Quadrature Encoder State ---
static pcnt_unit_handle_t pcntUnit = nullptr;
static int32_t lastPcntRaw = 0;
static int32_t encRemainder = 0;
static volatile int32_t encPendingClicks = 0;
static int32_t encTotalClicks = 0;
static volatile uint8_t i2cSeq = 0;
static volatile uint32_t i2cRxCount = 0;
static volatile uint32_t i2cTxCount = 0;
static volatile uint8_t  i2cLastCmd = 0;

// --- Deferred I2C Command Buffers (written in I2C ISR, executed cleanly in loop()) ---
static volatile bool clkDirty = false;
static uint8_t clkSegs[4] = { 0, 0, 0, 0 };
static uint8_t clkBright  = 0x0f;

static volatile bool ringDirty = false;
static uint8_t ringLvl[24] = {};

static volatile bool morseDirty = false;
static uint8_t morseR = 0, morseG = 0, morseB = 0;

static volatile bool stripDirty = false;
static uint8_t stripRgb[NUM_STRIP_LEDS * 3] = {};

// --- Standalone Serial Bench Test / DIAG State ---
static uint8_t testRingMode = 0; // 0=idle/I2C, 1=blink idx, 2=sweep
static int8_t  testRingIdx  = 0;
static uint32_t testAnimMs  = 0;
static uint8_t testLedMode  = 0; // 0=idle/I2C, 4=chase
static uint32_t testLedMs   = 0;
static uint8_t testLedPos   = 0;
static bool    diagLiveMode = false; // Interactive DIAG: Encoder -> Clock + 24-LED Ring + Morse flash
static uint32_t diagMorseOffMs = 0;

static void writeRingMY9221(const uint8_t lvl[24]);

// ============================================================================
// 1. Hardware Silicon PCNT Quadrature Encoder (ESP-IDF 5.x driver/pulse_cnt.h)
// ============================================================================
static void initEncoderPcnt() {
  pinMode(PIN_ENC_A, INPUT_PULLUP);
  pinMode(PIN_ENC_B, INPUT_PULLUP);

  pcnt_unit_config_t unitCfg = {};
  unitCfg.low_limit  = -32000;
  unitCfg.high_limit =  32000;
  unitCfg.flags.accum_count = 1;
  ESP_ERROR_CHECK(pcnt_new_unit(&unitCfg, &pcntUnit));

  // Hardware glitch filter: ignore mechanical switch bounce < 1000 ns (1 us)
  pcnt_glitch_filter_config_t filterCfg = {};
  filterCfg.max_glitch_ns = 1000;
  ESP_ERROR_CHECK(pcnt_unit_set_glitch_filter(pcntUnit, &filterCfg));

  // Channel A (edge on A, level on B)
  pcnt_chan_config_t chanACfg = {};
  chanACfg.edge_gpio_num  = PIN_ENC_A;
  chanACfg.level_gpio_num = PIN_ENC_B;
  pcnt_channel_handle_t chanA = nullptr;
  ESP_ERROR_CHECK(pcnt_new_channel(pcntUnit, &chanACfg, &chanA));

  // Channel B (edge on B, level on A)
  pcnt_chan_config_t chanBCfg = {};
  chanBCfg.edge_gpio_num  = PIN_ENC_B;
  chanBCfg.level_gpio_num = PIN_ENC_A;
  pcnt_channel_handle_t chanB = nullptr;
  ESP_ERROR_CHECK(pcnt_new_channel(pcntUnit, &chanBCfg, &chanB));

  // Full 4x quadrature decoding in hardware silicon!
  ESP_ERROR_CHECK(pcnt_channel_set_edge_action(chanA, PCNT_CHANNEL_EDGE_ACTION_DECREASE, PCNT_CHANNEL_EDGE_ACTION_INCREASE));
  ESP_ERROR_CHECK(pcnt_channel_set_level_action(chanA, PCNT_CHANNEL_LEVEL_ACTION_KEEP, PCNT_CHANNEL_LEVEL_ACTION_INVERSE));
  ESP_ERROR_CHECK(pcnt_channel_set_edge_action(chanB, PCNT_CHANNEL_EDGE_ACTION_INCREASE, PCNT_CHANNEL_EDGE_ACTION_DECREASE));
  ESP_ERROR_CHECK(pcnt_channel_set_level_action(chanB, PCNT_CHANNEL_LEVEL_ACTION_KEEP, PCNT_CHANNEL_LEVEL_ACTION_INVERSE));

  // Explicitly enforce internal 3.3V pullups AFTER pcnt_new_channel (ESP-IDF 5.x PCNT doesn't set pullups)
  gpio_set_pull_mode(static_cast<gpio_num_t>(PIN_ENC_A), GPIO_PULLUP_ONLY);
  gpio_set_pull_mode(static_cast<gpio_num_t>(PIN_ENC_B), GPIO_PULLUP_ONLY);

  ESP_ERROR_CHECK(pcnt_unit_enable(pcntUnit));
  ESP_ERROR_CHECK(pcnt_unit_clear_count(pcntUnit));
  ESP_ERROR_CHECK(pcnt_unit_start(pcntUnit));
}

static void updateEncoderFromPcnt() {
  if (!pcntUnit) return;
  int raw = 0;
  if (pcnt_unit_get_count(pcntUnit, &raw) != ESP_OK) return;
  int32_t diff = static_cast<int32_t>(raw) - lastPcntRaw;
  if (diff == 0) return;
  lastPcntRaw = raw;

  // Reset silicon counter periodically so it never approaches ±32000 limits
  if (raw > 16000 || raw < -16000) {
    pcnt_unit_clear_count(pcntUnit);
    lastPcntRaw = 0;
  }

  encRemainder += diff;
  int32_t clicks = encRemainder / 4; // 4 quadrature edges = 1 physical EC11 detent click
  if (clicks != 0) {
    encRemainder -= clicks * 4;
    noInterrupts();
    encPendingClicks += clicks;
    interrupts();
    encTotalClicks += clicks;
    Serial.printf("[C6-ENC] CLICK %+ld -> total=%ld (raw=%d)\n",
      static_cast<long>(clicks), static_cast<long>(encTotalClicks), raw);

    // In interactive DIAG mode, mirror encoder clicks live onto Clock + 24-LED Ring + Morse RGB!
    if (diagLiveMode) {
      int32_t dispVal = encTotalClicks;
      if (dispVal < -999) dispVal = -999;
      if (dispVal > 9999) dispVal = 9999;
      clockDisp.setBrightness(0x0f);
      clockDisp.showNumberDec(dispVal, false);

      int pos = static_cast<int>(encTotalClicks % 24);
      if (pos < 0) pos += 24;
      uint8_t lvl[24] = {};
      lvl[pos] = 255;
      writeRingMY9221(lvl);

      if (clicks > 0) morseLed.setColorRGB(0, 0, 180, 0);   // Green = CW
      else            morseLed.setColorRGB(0, 0, 0, 220);   // Blue  = CCW
      diagMorseOffMs = millis() + 120;
    }
  }
}

// ============================================================================
// 2. Official Seeed Grove_LED_Bar (LED_CIRCULAR_24) 24-LED Ring Driver
// ============================================================================
static void writeRingMY9221(const uint8_t lvl[24]) {
  ring24.writeLevels(lvl);
}

// ============================================================================
// 3. I2C Slave Callbacks (CoreS3 Master <-> ESP32-C6 Slave at 0x30)
// ============================================================================
static void onI2cReceive(int numBytes) {
  if (numBytes < 1 || !Wire.available()) return;
  const uint8_t cmd = Wire.read();
  --numBytes;
  i2cRxCount = i2cRxCount + 1u;
  i2cLastCmd = cmd;
  diagLiveMode = false; // CoreS3 I2C command takes control cleanly

  if (cmd == 0x01 && numBytes >= 5) {
    // Set 4-Digit Clock: [0x01, seg0, seg1, seg2, seg3, brightness]
    for (int i = 0; i < 4; ++i) clkSegs[i] = Wire.read();
    clkBright = Wire.read();
    clkDirty = true;
  } else if (cmd == 0x02 && numBytes >= 24) {
    // Set 24-LED Ring: [0x02, lvl0..lvl23]
    for (int i = 0; i < 24; ++i) ringLvl[i] = Wire.read();
    testRingMode = 0;
    ringDirty = true;
  } else if (cmd == 0x03 && numBytes >= 3) {
    // Set Morse 8mm RGB LED: [0x03, r, g, b]
    morseR = Wire.read();
    morseG = Wire.read();
    morseB = Wire.read();
    morseDirty = true;
  } else if (cmd == 0x04 && numBytes >= (NUM_STRIP_LEDS * 3)) {
    // Set 15-LED NeoPixel Chain (5-LED [0..4] + 10-LED [5..14]): [0x04, r0,g0,b0 .. r14,g14,b14]
    for (int i = 0; i < NUM_STRIP_LEDS * 3; ++i) stripRgb[i] = Wire.read();
    testLedMode = 0;
    stripDirty = true;
  }
  while (Wire.available()) Wire.read(); // Flush any trailing bytes
}

static void onI2cRequest() {
  i2cTxCount = i2cTxCount + 1u;
  int32_t pending = encPendingClicks;
  int8_t report = 0;
  if (pending > 127)       report = 127;
  else if (pending < -127) report = -127;
  else                     report = static_cast<int8_t>(pending);
  encPendingClicks -= report;

  const uint8_t ab = ((digitalRead(PIN_ENC_B) ? 1 : 0) << 1) | (digitalRead(PIN_ENC_A) ? 1 : 0);
  const uint8_t reedClosed = (digitalRead(PIN_REED_SW) == LOW) ? 1u : 0u;
  uint8_t keyRaw = 0;
  if (keyTail != keyHead) {
    keyRaw = keyQueue[keyTail];
    keyTail = static_cast<uint8_t>((keyTail + 1u) & 0x0Fu);
  }
  uint8_t nextSeq = static_cast<uint8_t>(i2cSeq + 1u);
  i2cSeq = nextSeq;
  uint8_t pkt[5] = {
    I2C_MAGIC,
    static_cast<uint8_t>(report),
    static_cast<uint8_t>(0x01u | (ab << 1) | (reedClosed << 3)),
    nextSeq,
    keyRaw
  };
  Wire.write(pkt, 5);
}

// ============================================================================
// 4. Standalone USB Serial Bench Test Console (115200 baud)
// ============================================================================
static void printStatus() {
  const bool reedClosed = (digitalRead(PIN_REED_SW) == LOW);
  const char k = decodeKeypadByte(lastKeyRaw);
  Serial.printf("[C6-STATUS] I2C(0x%02X) RX=%lu TX=%lu lastCmd=0x%02X | SDA(G6)=%d SCL(G7)=%d | ENC A=%d B=%d total=%ld | REED(G18)=%s | KEY(G20)=0x%02X('%c') | DIAG=%s\n",
    I2C_SLAVE_ADDR,
    static_cast<unsigned long>(i2cRxCount),
    static_cast<unsigned long>(i2cTxCount),
    i2cLastCmd,
    digitalRead(PIN_I2C_SDA),
    digitalRead(PIN_I2C_SCL),
    digitalRead(PIN_ENC_A),
    digitalRead(PIN_ENC_B),
    static_cast<long>(encTotalClicks),
    reedClosed ? "CLOSED" : "OPEN",
    lastKeyRaw, k ? k : '-',
    diagLiveMode ? "LIVE" : "IDLE");
}

static void runFullDiag() {
  testRingMode = 0;
  diagLiveMode = false;
  Serial.println("\n[C6-DIAG] === ESP32-C6 Daughterboard Full Self-Test ===");
  printStatus();

  if (digitalRead(PIN_I2C_SDA) == LOW || digitalRead(PIN_I2C_SCL) == LOW) {
    Serial.println("[C6-DIAG] Note: SDA(G6) or SCL(G7) is LOW (normal if CoreS3 Port A is unplugged; should be HIGH when plugged into Port A Hub).");
  }

  // 1. 4-Digit Clock (TM1637Display)
  Serial.println("[C6-DIAG] Step 1/4: 4-Digit Clock (G2=CLK, G3=DIO) -> 88:88 then 12:34...");
  clockDisp.setBrightness(0x0f);
  clockDisp.showNumberDecEx(8888, 0b01000000, true);
  delay(800);
  clockDisp.showNumberDecEx(1234, 0b01000000, true);
  delay(800);

  // 2. Morse 8mm RGB LED (ChainableLED)
  Serial.println("[C6-DIAG] Step 2/4: Morse 8mm RGB (TX/G16=CLK, RX/G17=DATA) -> R, G, B, W, OFF...");
  morseLed.setColorRGB(0, 255, 0, 0); delay(450);
  morseLed.setColorRGB(0, 0, 255, 0); delay(450);
  morseLed.setColorRGB(0, 0, 0, 255); delay(450);
  morseLed.setColorRGB(0, 180, 180, 180); delay(450);
  morseLed.setColorRGB(0, 0, 0, 0);

  // 3. 24-LED Circular Ring (MY9221)
  Serial.println("[C6-DIAG] Step 3/4: 24-LED Ring (G4=DCKI, G5=DI) -> clockwise sweep 0..23...");
  uint8_t lvl[24] = {};
  for (int i = 0; i < 24; ++i) {
    std::memset(lvl, 0, sizeof(lvl));
    lvl[i] = 255;
    writeRingMY9221(lvl);
    delay(55);
  }
  std::memset(lvl, 0, sizeof(lvl));
  lvl[0] = 255;
  writeRingMY9221(lvl);

  // 4. Live Interactive Encoder Mode (PCNT -> Clock + Ring + Morse flash)
  encTotalClicks = 0;
  clockDisp.showNumberDec(0, false);
  diagLiveMode = true;
  Serial.println("[C6-DIAG] Step 4/4: LIVE ENCODER MODE active!");
  Serial.println("  -> Turn Rotary Encoder (G0/G1): Clock shows count, Ring tracks 0..23, Morse flashes G(CW)/B(CCW).");
  Serial.println("  -> LED #0 is lit now (good time to mark 12 o'clock on the 24-LED Ring!).");
  Serial.println("  -> Type STOP (or RING0 / STATUS) when done.\n");
}

static void printHelp() {
  Serial.println("\n=== VH96 ESP32-C6 IO BRIDGE (I2C 0x30) STANDALONE DIAG ===");
  Serial.println("  Pin Map (Side 1: TX, RX, 0..7 | Side 2: 5V, 3V3, GND, 18, 19, 20):");
  Serial.println("    GPIO  0/1  : Rotary Encoder SIGA/SIGB (PCNT | GND only, NO 5V)");
  Serial.println("    GPIO  2/3  : 4-Digit Clock CLK/DIO    (TM1637Display | 3V3 + GND)");
  Serial.println("    GPIO  4/5  : 24-LED Ring DCKI/DI      (Grove_LED_Bar | 3V3 + GND)");
  Serial.println("    GPIO  6/7  : CoreS3 Port A SDA/SCL    (I2C Slave 0x30 | 5V + GND)");
  Serial.println("    GPIO 16/17 : Morse RGB CI/DI (TX/RX)  (ChainableLED IN | 3V3 + GND)");
  Serial.println("    GPIO 18    : Magnetic Reed SIG(Yel)   (INPUT_PULLUP | VCC->GND, NO 5V)");
  Serial.println("    GPIO 19    : 5+10 NeoPixel Chain DIN  (FastLED 15 LEDs | 5V + GND)");
  Serial.println("    GPIO 20    : 12-Key Touch Keypad TX   (Serial1 9600 RX | 3V3 + GND)");
  Serial.println("  Commands:");
  Serial.println("    DIAG              Run full sweep + live encoder->clock/ring test");
  Serial.println("    STATUS            Print I2C RX/TX, GPIO, Reed, Keypad, Encoder");
  Serial.println("    STOP / OFF        Stop DIAG & turn all outputs OFF");
  Serial.println("    CLK <1234>        Show 4 digits + colon on 4-Digit Clock");
  Serial.println("    RING0 / RINGSTEP  Blink LED #0 / sweep 0..23 on 24-LED Ring");
  Serial.println("    RING <0..23|OFF>  Light single LED index on 24-LED Ring");
  Serial.println("    MORSE R|G|B|W|OFF Test 8mm P9813 RGB LED");
  Serial.println("    LED R|G|B|CHASE|OFF Test 5-LED -> 10-LED chain on GPIO 19");
  Serial.println("    ENC / REED / KEY  Print Encoder, Reed Switch, or Keypad status");
  Serial.println("==========================================================\n");
}

static void handleSerial() {
  if (!Serial.available()) return;
  String line = Serial.readStringUntil('\n');
  line.trim();
  line.toUpperCase();
  if (line.length() == 0) return;

  if (line == "HELP" || line == "?") {
    printHelp();
  } else if (line == "DIAG" || line == "TEST" || line == "SELF") {
    runFullDiag();
  } else if (line == "STATUS") {
    printStatus();
  } else if (line == "STOP" || line == "OFF") {
    diagLiveMode = false;
    testRingMode = 0;
    testLedMode = 0;
    clockDisp.clear();
    std::memset(ringLvl, 0, sizeof(ringLvl));
    writeRingMY9221(ringLvl);
    morseLed.setColorRGB(0, 0, 0, 0);
    FastLED.clear(true);
    Serial.println("[C6-DIAG] Stopped; all outputs OFF (ready for CoreS3 I2C).");
  } else if (line.startsWith("CLK ")) {
    diagLiveMode = false;
    int val = line.substring(4).toInt();
    clockDisp.setBrightness(0x0f);
    clockDisp.showNumberDecEx(val, 0b01000000, true);
    Serial.printf("[C6-CLK] Displayed %04d (colon ON)\n", val);
  } else if (line == "RING0") {
    diagLiveMode = false;
    testRingMode = 1;
    testRingIdx = 0;
    Serial.println("[C6-RING] Blinking LED #0 (mark 12 o'clock!)");
  } else if (line == "RINGSTEP") {
    diagLiveMode = false;
    testRingMode = 2;
    testRingIdx = 0;
    Serial.println("[C6-RING] Sweeping 0..23...");
  } else if (line == "RING OFF" || line == "RINGOFF") {
    diagLiveMode = false;
    testRingMode = 0;
    std::memset(ringLvl, 0, sizeof(ringLvl));
    writeRingMY9221(ringLvl);
    Serial.println("[C6-RING] OFF");
  } else if (line.startsWith("RING ")) {
    diagLiveMode = false;
    testRingMode = 0;
    int idx = constrain(line.substring(5).toInt(), 0, 23);
    std::memset(ringLvl, 0, sizeof(ringLvl));
    ringLvl[idx] = 255;
    uint32_t t0 = micros();
    writeRingMY9221(ringLvl);
    Serial.printf("[C6-RING] Lit LED #%d in %lu us\n", idx, static_cast<unsigned long>(micros() - t0));
  } else if (line == "MORSE R" || line == "MORSE RED") {
    diagLiveMode = false;
    morseLed.setColorRGB(0, 255, 0, 0);
    Serial.println("[C6-MORSE] RED");
  } else if (line == "MORSE G" || line == "MORSE GREEN") {
    diagLiveMode = false;
    morseLed.setColorRGB(0, 0, 255, 0);
    Serial.println("[C6-MORSE] GREEN");
  } else if (line == "MORSE B" || line == "MORSE BLUE") {
    diagLiveMode = false;
    morseLed.setColorRGB(0, 0, 0, 255);
    Serial.println("[C6-MORSE] BLUE");
  } else if (line == "MORSE W" || line == "MORSE WHITE") {
    diagLiveMode = false;
    morseLed.setColorRGB(0, 200, 200, 200);
    Serial.println("[C6-MORSE] WHITE");
  } else if (line == "MORSE OFF") {
    diagLiveMode = false;
    morseLed.setColorRGB(0, 0, 0, 0);
    Serial.println("[C6-MORSE] OFF");
  } else if (line == "LED R" || line == "LED RED") {
    testLedMode = 0;
    fill_solid(stripLeds, NUM_STRIP_LEDS, CRGB::Red);
    FastLED.show();
    Serial.println("[C6-LED] All 15 LEDs RED (verify color order!)");
  } else if (line == "LED G" || line == "LED GREEN") {
    testLedMode = 0;
    fill_solid(stripLeds, NUM_STRIP_LEDS, CRGB::Green);
    FastLED.show();
    Serial.println("[C6-LED] All 15 LEDs GREEN");
  } else if (line == "LED B" || line == "LED BLUE") {
    testLedMode = 0;
    fill_solid(stripLeds, NUM_STRIP_LEDS, CRGB::Blue);
    FastLED.show();
    Serial.println("[C6-LED] All 15 LEDs BLUE");
  } else if (line == "LED CHASE" || line == "LEDTEST") {
    testLedMode = 4;
    testLedPos = 0;
    Serial.println("[C6-LED] Chase 0..4 (Red) -> 5..14 (Green)...");
  } else if (line == "LED OFF" || line == "LEDOFF") {
    testLedMode = 0;
    FastLED.clear(true);
    Serial.println("[C6-LED] OFF");
  } else if (line == "REED") {
    Serial.printf("[C6-REED] GPIO 18 = %s (raw=%d)\n",
      digitalRead(PIN_REED_SW) == LOW ? "CLOSED (magnet)" : "OPEN", digitalRead(PIN_REED_SW));
  } else if (line == "KEY") {
    const char k = decodeKeypadByte(lastKeyRaw);
    Serial.printf("[C6-KEY] rxCount=%lu last=0x%02X('%c') G20_idle=%d (should be 1 when idle!)\n",
      static_cast<unsigned long>(keyRxCount), lastKeyRaw, k ? k : '-', digitalRead(PIN_KEYPAD_RX));
  } else if (line == "ENC") {
    Serial.printf("[C6-ENC] total=%ld pending=%ld A=%d B=%d\n",
      static_cast<long>(encTotalClicks), static_cast<long>(encPendingClicks),
      digitalRead(PIN_ENC_A), digitalRead(PIN_ENC_B));
  } else {
    Serial.printf("[C6] Unknown cmd '%s' - type HELP\n", line.c_str());
  }
}

void setup() {
  Serial.begin(115200);
  delay(200);

  // 1. Hardware PCNT Rotary Encoder
  initEncoderPcnt();

  // 2. Official TM1637Display 4-Digit Clock
  clockDisp.setBrightness(0x0f);
  clockDisp.clear();

  // 3. Official Seeed Grove_LED_Bar (LED_CIRCULAR_24) 24-LED Ring
  std::memset(ringLvl, 0, sizeof(ringLvl));
  writeRingMY9221(ringLvl);

  // 4. Official ChainableLED Morse 8mm RGB LED (initialized in constructor)
  morseLed.setColorRGB(0, 0, 0, 0);

  // 5. Magnetic Reed Switch (GPIO 18, active-LOW w/ internal 3.3V pullup)
  pinMode(PIN_REED_SW, INPUT_PULLUP);
  prevReedClosed = (digitalRead(PIN_REED_SW) == LOW);

  // 6. 5-LED -> 10-LED NeoPixel Chain (GPIO 19, Official FastLED)
  FastLED.addLeds<WS2812B, PIN_LED_CHAIN, GRB>(stripLeds, NUM_STRIP_LEDS);
  FastLED.setBrightness(55); // Safe <180 mA cap on Port A 5V rail
  FastLED.clear(true);

  // 7. 12-Key Capacitive Touch Keypad (GPIO 20 RX, dummy spare GPIO 14 TX so Serial1 does NOT hijack GPIO 5!)
  pinMode(PIN_KEYPAD_RX, INPUT_PULLUP);
  Serial1.begin(9600, SERIAL_8N1, PIN_KEYPAD_RX, PIN_KEYPAD_TX);

  // 8. I2C Slave on CoreS3 Port A (address 0x30)
  Wire.onReceive(onI2cReceive);
  Wire.onRequest(onI2cRequest);
  bool ok = Wire.begin(I2C_SLAVE_ADDR, PIN_I2C_SDA, PIN_I2C_SCL, 100000);
  Serial.printf("[C6] VH96 IO Bridge booted (I2C Slave 0x%02X on SDA=%d SCL=%d -> %s)\n",
    I2C_SLAVE_ADDR, PIN_I2C_SDA, PIN_I2C_SCL, ok ? "OK" : "FAIL");
  printHelp();
}

void loop() {
  handleSerial();
  updateEncoderFromPcnt();

  // Monitor Reed Switch (GPIO 18) changes for bench Serial diagnostics
  const bool reedClosed = (digitalRead(PIN_REED_SW) == LOW);
  if (reedClosed != prevReedClosed) {
    prevReedClosed = reedClosed;
    Serial.printf("[C6-REED] GPIO 18 -> %s\n", reedClosed ? "CLOSED (magnet)" : "OPEN");
  }

  // Drain 12-Key Touch Keypad UART (GPIO 20) into I2C FIFO + log to Serial
  while (Serial1.available() > 0) {
    const uint8_t raw = static_cast<uint8_t>(Serial1.read());
    ++keyRxCount;
    lastKeyRaw = raw;
    const char k = decodeKeypadByte(raw);
    Serial.printf("[C6-KEY] UART byte=0x%02X -> '%c'\n", raw, k ? k : '?');
    noInterrupts();
    uint8_t nextHead = static_cast<uint8_t>((keyHead + 1u) & 0x0Fu);
    if (nextHead != keyTail) {
      keyQueue[keyHead] = raw;
      keyHead = nextHead;
    }
    interrupts();
  }

  // Apply deferred I2C writes from CoreS3 outside ISR context
  if (clkDirty) {
    uint8_t segs[4];
    uint8_t br;
    noInterrupts();
    std::memcpy(segs, clkSegs, 4);
    br = clkBright;
    clkDirty = false;
    interrupts();
    clockDisp.setBrightness(br);
    clockDisp.setSegments(segs);
  }

  if (ringDirty) {
    uint8_t lvl[24];
    noInterrupts();
    std::memcpy(lvl, ringLvl, 24);
    ringDirty = false;
    interrupts();
    writeRingMY9221(lvl);
  }

  if (morseDirty) {
    uint8_t r, g, b;
    noInterrupts();
    r = morseR; g = morseG; b = morseB;
    morseDirty = false;
    interrupts();
    morseLed.setColorRGB(0, r, g, b);
  }

  if (stripDirty) {
    uint8_t buf[NUM_STRIP_LEDS * 3];
    noInterrupts();
    std::memcpy(buf, stripRgb, sizeof(buf));
    stripDirty = false;
    interrupts();
    for (int i = 0; i < NUM_STRIP_LEDS; ++i) {
      stripLeds[i].setRGB(buf[i * 3 + 0], buf[i * 3 + 1], buf[i * 3 + 2]);
    }
    FastLED.show();
  }

  // Standalone serial 15-LED chase (LED CHASE)
  if (testLedMode == 4 && (millis() - testLedMs) >= 140) {
    testLedMs = millis();
    FastLED.clear();
    stripLeds[testLedPos] = (testLedPos < 5) ? CRGB::Red : CRGB::Green;
    FastLED.show();
    testLedPos = static_cast<uint8_t>((testLedPos + 1u) % NUM_STRIP_LEDS);
  }

  // Auto-extinguish brief CW/CCW Morse flash in interactive DIAG mode
  if (diagLiveMode && diagMorseOffMs != 0 && millis() >= diagMorseOffMs) {
    diagMorseOffMs = 0;
    morseLed.setColorRGB(0, 0, 0, 0);
  }

  // Standalone serial ring animation (RING0 / RINGSTEP)
  if (testRingMode != 0 && (millis() - testAnimMs) >= (testRingMode == 1 ? 300 : 220)) {
    testAnimMs = millis();
    uint8_t lvl[24] = {};
    if (testRingMode == 1) {
      static bool blinkOn = false;
      blinkOn = !blinkOn;
      if (blinkOn) lvl[testRingIdx] = 255;
    } else if (testRingMode == 2) {
      lvl[testRingIdx] = 255;
      Serial.printf("[C6-RING] step #%d\n", testRingIdx);
      testRingIdx = static_cast<int8_t>((testRingIdx + 1) % 24);
    }
    writeRingMY9221(lvl);
  }

  delay(2);
}
