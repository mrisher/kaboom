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
4. **Hardware Bring-Up & Calibration Mode (`DIAG`):** Hold a finger on the CoreS3 touchscreen during boot — or type **`DIAG`** in the `115200` baud serial monitor — to open the live on-screen hardware dashboard (pauses the bomb game while testing). Useful commands:
   - `HELP` — print all commands
   - `SCAN` — scan Port A I2C bus & auto-initialize newly plugged-in devices (`0x3C`, `0x45`, `0x46`, `0x5A`)
   - `SETIO2` — safely reprogram a lone `EXT.IO2` on `0x45` → **`0x46`** (plug ONLY #2 into Port A!)
   - `RING0` / `RING <0..23>` / `RINGSTEP` — blink LED #0 (12 o'clock) or sweep the 24-LED MY9221 ring
   - `LED R|G|B|CHASE|OFF` — test the `5-LED → 10-LED` daisy chain (`G8`) & RGB/GRB color order
   - `CLK <1234>` — test the TM1637 4-Digit Clock (`IO2/3`)
   - `MORSE R|G|B|W|OFF` — test the 8 mm P9813 RGB LED (`IO6/7`) & Morse TX keycap RGB (`IO7`)
   - `OLED` — draw alignment border & crosshair on the bottom `0.96"` OLED (`0x3C`)
   - `BUZZ [id]` / `WAV [A..Z|!|~]` / `CAL` — test DRV2605L haptic + gyro leakage, LittleFS audio, and BMI270 bias
   - `EXIT` — exit `DIAG` mode and resume normal game (`STATUS`, `DIFF 0|1|2`, `STAGE 0..5`)

> **Note (Dec 2025):** Two new simulator stages are **not yet ported** to C++:
> **Stage 4 — Tilt Labyrinth** ([`sim/core/puzzle_labyrinth.js`](../../sim/core/puzzle_labyrinth.js)) and
> **Stage 6 — Brake Interlock Sliders** ([`sim/core/puzzle_sliders.js`](../../sim/core/puzzle_sliders.js)).
> They need 2-axis IMU input (`tiltPitchDeg`/`tiltRollDeg`), the CoreS3 touch overlay
> (`inp.coreTouch`), and two new renderer pages before the JS↔C++ parity claim covers
> them. Until then `STAGE 0..5` on the serial console still selects the original 6 stages.
