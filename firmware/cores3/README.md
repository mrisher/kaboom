# M5Stack CoreS3 Firmware (`firmware/cores3/`)

PlatformIO (**C++17 / Arduino framework on ESP-IDF**) firmware for the M5Stack CoreS3 bomb prop, mirroring [`sim/core/`](../../sim/core/) **1:1** with bit-for-bit identical `xorshift32` seed generation.

## Directory Layout
- `src/core/` — Pure C++17 game engine in 4 files (`config.h`, `puzzles.h`, `puzzles.cpp`, `game_engine.cpp`). Zero Arduino/ESP headers and zero heap allocations—compiles natively on macOS/Linux!
- `src/hal/` — M5Stack CoreS3 hardware drivers (`M5Unified` BMI270 + gyro bias calibration + haptic blanking, `M5GFX` `320×240` DMA sprite CRT renderer, `FastLED` 15-LED daisy chain on `G8`, Reed switch on `G9`, `EXT.IO2` `0x45`/`0x46`, `U8g2` bottom OLED `0x3C`, `DRV2605L` `0x5A`, Port C UART 12-key keypad, and `EspNowSyncPacket`).
- `test/test_native.cpp` — Host C++17 unit test suite + JS-simulator cross-parity verification.

## Run Native C++17 Tests (No Hardware Needed)
```bash
clang++ -std=c++17 -Wall -Wextra \
  firmware/cores3/src/core/*.cpp \
  firmware/cores3/test/test_native.cpp \
  -o /tmp/test_cores3 && /tmp/test_cores3
```

## Build & Flash to M5Stack CoreS3 (PlatformIO)
1. Install PlatformIO (`brew install platformio` or VS Code PlatformIO extension).
2. Before connecting both `EXT.IO2` units, reprogram #2 from `0x45` → `0x46` (see [`HARDWARE_CHECKLIST.md`](../../HARDWARE_CHECKLIST.md)).
3. Connect CoreS3 via USB-C and upload both the firmware and the `501 KB` onboard LittleFS NATO WAV filesystem (no microSD card required!):
   ```bash
   cd firmware/cores3
   pio run -t uploadfs && pio run -t upload && pio device monitor
   ```
4. Useful USB Serial monitor commands (`115200` baud): `SCAN`, `CAL`, `STATUS`, `DIFF 0|1|2`, `STAGE 0..5`.
