# HTML Hardware Simulator (`sim/`)

Interactive browser simulator overlaid pixel-accurately onto the CAD overhead render ([`../docs/images/faceplate_top.png`](../docs/images/faceplate_top.png)) so you can playtest every puzzle, rule table, and timing threshold before flashing firmware to the **M5Stack CoreS3**.

## Quick Start

- **Run in browser:** Double-click [`index.html`](index.html) directly (works over `file://`, no build step or server required), or serve the repo root with `python3 -m http.server 8000` and open `http://localhost:8000/sim/`.
- **Run headless logic tests:**
  ```bash
  node sim/test_engine.js
  ```

## Architecture — Built for Clean CoreS3 (C++ / Arduino / ESP-IDF) Porting

All code is split strictly across a **Hardware Abstraction Layer (`BombHAL`)**:

```text
sim/
├── core/                  # PURE GAME ENGINE (zero DOM, zero browser APIs)
│   ├── config.js          # -> firmware/include/config.h
│   ├── hal_interface.js   # -> firmware/include/bomb_hal.h (InputState / OutputState structs)
│   ├── rng.js             # -> firmware/src/rng.cpp (identical 32-bit xorshift32!)
│   ├── seed_generator.js  # -> shared by BOTH CoreS3 and Cardputer Adv over ESP-NOW!
│   ├── imu_guard.js       # -> BMI270 <45°/s nitroglycerine guard (10-LED agitation bar)
│   ├── puzzle_patch.js    # -> FH206 2x6 patchboard state machine
│   ├── puzzle_simon.js    # -> 3-button Red/Yellow/Blue Simon w/ vowel+strike translation
│   ├── puzzle_safe.js     # -> 24-LED circular ring + rotary encoder CW/CCW tumbler combo
│   ├── puzzle_labyrinth.js# -> 9-hole IMU tilt labyrinth on the CoreS3 screen (Stage 4!)
│   ├── puzzle_morse.js    # -> 8 mm RGB beacon playback + Mech Keycap dot/dash decoder
│   ├── puzzle_sliders.js  # -> 3 ping-pong tracks tapped on the CoreS3 touch screen
│   ├── puzzle_keypad.js   # -> 12-key capacitive PIN entry
│   ├── puzzle_voice.js    # -> optional shortwave numbers-station tuner + 4-digit PIN
│   └── game_engine.js     # -> Master 50 Hz (20 ms) fixed-timestep state machine
├── platform/              # BROWSER-ONLY ADAPTER (replaced by CoreS3 HAL on hardware)
│   ├── browser_hal.js     # Maps bomb_box.scad mm coords -> PNG % overlays (+ touch overlay)
│   ├── audio_synth.js     # WebAudio beeps/SFX (replaced by M5.Speaker + microSD WAV)
│   ├── cardputer_panel.js # Simulated ESP-NOW Expert Manual & GM Cheat Sheet
│   ├── cores3_canvas.js   # Diegetic 320x240 CoreS3 CRT renderer (all 8 stages)
│   └── main.js            # 50 Hz fixed-timestep runner & physical tilt/lid lab controls
├── index.html
├── style.css
└── test_engine.js         # Headless Node end-to-end test suite
```

## Stage Order & New Controls

`1: Patch → 2: Simon → 3: Safe → 4: Labyrinth → 5: Morse → 6: Sliders → 7: Stroop → 8: Voice PIN (optional)`

- **Stage 4 — Tilt Labyrinth:** the CoreS3 shows a 9-hole maze; the Defuser must
  *physically tilt the whole bomb* (BMI270 pitch/roll) to roll the ball slowly
  into the manual-rule target hole (**WASD** — or arrows while on this stage —
  emulate tilting at ≤34°/s; fast tilting still trips the nitro guard!).
- **Stage 6 — Brake Interlock:** three ping-pong sliders sweep the CoreS3
  touchscreen; tap the track (**click on the CRT, or press `1/2/3`**) while its
  marker is inside the target zone from the 3-digit code.

### Why This Porting Pattern Works So Well
1. **1:1 C++ Struct & Loop Mirroring:** Every module in `sim/core/` uses flat state objects, integer enums, and a deterministic `update(state, in, out, dt_ms)` signature called at **50 Hz (`20 ms`)**—matching a standard FreeRTOS/Arduino `loop()` on ESP32-S3.
2. **ESP-NOW Zero-Sync Seed Sharing:** `rng.js` uses 32-bit `xorshift32`. Porting `rng.js` + `seed_generator.js` to C++ `uint32_t` lets the **CoreS3** send just a **4-byte seed** over ESP-NOW to the **Cardputer Adv**, and both devices deterministically derive the exact same serial number, port flags, and puzzle rules!
3. **Optional Future Single-Source Upgrade (C++ → WASM):** Once you port `sim/core/` into `firmware/core/*.cpp`, you can compile that exact C++ directory to WebAssembly via Emscripten (`emcc`) and swap `sim/core/*.js` for a tiny WASM bridge while keeping `sim/platform/browser_hal.js` and `index.html` 100% unchanged.
