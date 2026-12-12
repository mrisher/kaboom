# Hardware Arrival & Bring-Up Verification Checklist

Use this checklist when your GoTronic order (n°000696398) arrives—**before** printing the final multi-color faceplate or soldering permanent harnesses.

---

## 1. Mechanical & Caliper Checks (vs. `bomb_box.scad`)

Measure each part with digital calipers and check against the CAD cutouts below. If anything differs by more than **`±0.3 mm`**, tweak the matching parameter in [`bomb_box.scad`](bomb_box.scad).

> **Tip:** Before printing the full multi-color faceplate, export `part = "2d_fit_check"` (or slice `top_faceplate` at `1.2 mm` Z-height) and run a quick 15-minute test print on your Bambu Lab X2D to dry-fit every single module physically.

| Check | Component | What to Measure | Expected CAD Value (`bomb_box.scad`) | Watch-Outs |
| :---: | :--- | :--- | :--- | :--- |
| [ ] | **FH206 Header** (`FH206`) | Outer plastic body `L × W × H` & pin pitch | `15.8 × 5.5 mm` cutout (`+tol`), `6.5 mm` deep collar | Confirm it is a single `2 × 6` (12-pin) dual-row female header (`~15.7 × 5.4 × 8.4 mm`). Test jumper insertion/pull force with `FCR60` solid-core wire! |
| [ ] | **24-LED Ring** (`32234` / `104030013`) | Outer PCB Ø, LED circle radius `R`, center cutout, thickness | `Ø45.4 mm` cradle ID; 24 radial slots spanning `R = 16.0..22.0 mm` | Verify every LED sits cleanly behind one of the 24 radial slots and mark which LED is **index 0** so it aligns with the 12 o'clock triangle. |
| [ ] | **Rotary Encoder** (`32244` / `111020001`) | Threaded bushing Ø & length, shaft Ø, knob height above panel | `Ø7.4 mm` bore, center hub thinned to `2.0 mm` for M7 nut; `26 mm` lid clearance | Verify the M7 nut threads cleanly through the `2.0 mm` hub *and* through the `10 × 10 mm` center cutout of the 24-LED ring. Confirm your chosen knob + shaft clears the `26 mm` lid interior! |
| [ ] | **12-Key Keypad** (`36630` / `101020636`) | Outer PCB `W × H` & outer margin around the 12 touch pads | `54.0 × 75.0 mm` front window, `58.4 × 79.4 mm` underside cradle | Verify the `2.0 mm` bezel lip around the `58 × 79 mm` PCB doesn't cover any touch pad or trigger false capacitive touches. Check Grove socket location on the back (`top` cable notch). |
| [ ] | **Simon Buttons** (`111020044/45/46`) | Square cap `W × H`, cap offset from PCB center, PCB `40 × 20 mm`, hole pitch | `13.4 × 13.4 mm` cutouts, `0 × 20 mm` vertical standoffs (`32 mm` X spacing) | **High-priority check:** On Grove LED Button PCBs, verify whether the button cap is centered between the two 20 mm mounting holes or offset toward one end, and confirm all 3 vertical PCBs clear the 10-LED stick above and keypad below. |
| [ ] | **Morse Mech Keycap** (`111020049`) | Keycap `W × H`, travel height above faceplate, `20 × 20 mm` PCB | `18.6 × 18.6 mm` cutout, `20.4 × 20.4 mm` underside cradle | Check total height from PCB to keycap top (`~30 mm` module spec): verify the keycap sits comfortably proud of the faceplate without hitting the `26 mm` lid interior when closed! |
| [ ] | **Morse 8 mm RGB LED** (`35532` / `104020048`) | LED dome Ø & height, `20 × 20 mm` PCB hole pitch | `Ø8.4 mm` cutout, `20 × 0 mm` standoffs (`h = 6 mm`) | Test fit with the translucent printed dome from `diffuser_inserts` and verify brightness isn't blinding indoors. |
| [ ] | **4-Digit Clock** (`03986` / `104030003`) | Display block `W × H`, PCB `42 × 24 mm`, mounting hole pitch | `30.4 × 14.4 mm` cutout, `36 × 18 mm` standoffs (`h = 5 mm`) | Confirm `5 mm` standoffs put the 7-segment face flush with the top of the `3 mm` faceplate. |
| [ ] | **10-LED Stick** (`31274` / `104020131`) | PCB `L × W`, active LED span, Grove connector side | `72.4 × 10.4 mm` window, `82.4 × 10.4 mm` cradle (`-X` cable notch) | Verify which end has the Grove input socket so it faces the 5-LED strip (`-X`) for the shortest daisy-chain wire. |
| [ ] | **5-LED ZIP Stick** (`03893` / `35129`) | PCB `L × W`, LED span, solder pad pitch | `30.8 × 8.6 mm` window, `34.6 × 10.4 mm` cradle (`±X` open notches) | Confirm `DIN` is on `-X` (or `+X`) and verify pad labeling (`5V / GND / DIN / DOUT`). |
| [ ] | **CoreS3** (`K128` / `38353`) | Front body `54 × 54 mm`, USB-C port vertical offset, DinBase removal | `52.0 × 52.0 mm` window, `54.6 × 54.6 mm` cradle; left USB-C slot at `Z = 20 mm` | Confirm `52 × 52 mm` window leaves the top `LTR-553` light sensor + camera AND the bottom dual MEMS mics completely unobstructed. Confirm USB-C cable plug clears the left-wall slot. |
| [ ] | **0.96" OLED** (`37348` / `104020249`) | Overall PCB `43 × 24 mm`, active glass offset relative to PCB center | `23.4 × 12.8 mm` bottom-corner window, `43.4 × 24.4 mm` floor cradle | **High-priority check:** The active OLED glass is often slightly off-center on Grove `40×20 / 43×24` PCBs because of the Grove header on one end—measure the exact glass-to-PCB-edge offset so the active display centers cleanly in the bottom window! |
| [ ] | **Haptic Motor** (`34238` / `105020011`) | `20 × 20 mm` PCB, coin motor position & height | `20.4 × 20.4 mm` cradle + `3.5 mm` standoffs at `[-26, -25]` | Ensure coin motor presses firmly (or tapes flat) against the faceplate underside for crisp clicks without shorting solder pads. |
| [ ] | **Reed Switch** (`31349` / `101020038`) | `20 × 20 mm` PCB, CT10 glass capsule position on PCB | Front-center shelf (`X = 0`, `21 mm` deep, `20 mm` pitch pins) | Verify CT10 glass capsule sits directly beneath the lid's `Ø8 × 3 mm` magnet boss (`~7 mm` vertical gap). |

---

## 2. Electrical, Bus & Mechanical Bring-Up Checks

- [ ] **Reprogram second `EXT.IO2` I2C address (`0x45` → `0x46`):** Both `U011-B` modules ship at default address `0x45`. Connect **only #2** first, run the M5Stack address-change sketch to set `0x46` (persists in flash), then connect both and run an I2C bus scanner on CoreS3 `Port A`.
- [ ] **Confirm full I2C scan on `Port A` (through both daisy-chained 6-port hubs):**
  - `0x3C` — Bottom 0.96" SSD1315 OLED
  - `0x45` — `EXT.IO2` #1
  - `0x46` — `EXT.IO2` #2
  - `0x5A` — `DRV2605L` Haptic Motor
- [ ] **Resolve `FH206` Patchboard Sensing Pins (Important!):** In the original Port Map, all 16 GPIO pins across `EXT.IO2` #1 & #2 are assigned to Encoder, Clock, 24-LED Ring, Morse LED, and 4× LED Buttons. Decide and bench-test how the 12 patch sockets (`A1–A6` ↔ `B1–B6`) will be read before final wiring—e.g.:
  - Use free CoreS3 M-Bus / bottom-base GPIOs (since the CoreS3 sits right inside the box), **or**
  - Use a simple resistor-ladder on **1 analog pin** per row (with `FCR60` jumpers pulling known voltage dividers).
- [ ] **Verify `32234` (`104030013`) Circular LED Driver Protocol:** Confirm whether your received unit uses the 2-wire `MY9221` (`DI`/`DCKI`) library on `EXT.IO2` `IO4–5` and verify there's no flicker when driven over I2C-expanded GPIO (if bit-banging `MY9221` over I2C is slow, verify update latency on bench!).
- [ ] **Verify `5-LED → 10-LED` Single-Pin Daisy Chain (`Port B G8`):**
  - Wire CoreS3 `Port B` (`5V`, `GND`, `G8`) → `5-LED ZIP Stick (35129)` `IN`, then `35129 OUT` → `10-LED Grove Stick (31274)` `IN`.
  - Test a 15-pixel RGB chase: confirm **pixel color order** (`GRB` vs `RGB`) matches across *both* strips (`WS2812B` on pixels `0–4` and `WS2813 Mini` on pixels `5–14`—if one is `RGB` and one is `GRB`, handle the swap cleanly in `CoreS3HAL`!).
  - Measure 5V current draw at your target indoor brightness (recommend capping brightness around `40–65 / 255` so all 15 LEDs stay well under `200 mA`).
- [ ] **Reed Switch + Magnet Range & Cross-Talk Test:**
  - Hold your `Ø8 × 3 mm` neodymium magnet `7 mm` above the `101020038` reed capsule through a `3 mm` PLA piece—confirm reliable closure when lid is shut and clean release as soon as the lid opens `~10–15°`.
  - Place the optional `Ø6 × 3 mm` front catch magnets `32 mm` to the left and right of the reed switch and verify they **never** falsely trigger the center reed switch.
- [ ] **CoreS3 `LTR-553` Light Sensor & Audio Volume Check:**
  - Measure `LTR-553` lux readings with the lid shut (should be `~0` lux) vs. open in dim room lighting so you can set a reliable wake/confirm threshold.
  - Play a test WAV from microSD with the CoreS3 seated inside the closed box; if the speaker sounds muffled, add a small acoustic vent slot in the left/bottom wall near the speaker.
- [ ] **ESP-NOW Range Test (`CoreS3` ↔ `Cardputer Adv`):**
  - Test wireless pairing and 4-byte seed sync across the actual two rooms you'll play in, confirming reliable packet delivery through closed doors/walls.

---

## 3. Calibrating the BMI270 "Nitroglycerine" Motion Sensor

Because players must physically pick up and flip/tilt the box (`≥ 50°` up to `180°`) to inspect the bottom-corner OLED, the IMU guard is designed as **unstable nitroglycerine**: completely **angle-independent**, triggered strictly by **how fast/jerkily you move it**, not what angle it rests at.

Follow this 4-step calibration routine once the electronics are mounted in the real printed enclosure (weight and hand grip change the numbers noticeably!):

### Step 1 — Measure Stationary Gyro Bias & Noise Floor
1. Flash a quick serial telemetry logger printing `BMI270` gyroscope magnitude at `50 Hz` (`20 ms`):
   ```cpp
   float omega = sqrtf(gx*gx + gy*gy + gz*gz); // deg/s
   ```
2. Place the box flat on a table for 5 seconds and record average `(gx_bias, gy_bias, gz_bias)`. Subtract these biases at boot (during `ARMED_CLOSED` while the box sits still on the table!).
3. Verify that stationary `omega` stays `< 2–3 deg/s` at `0°` (flat), `90°` (on edge), and `180°` (upside-down).

### Step 2 — Reject False Triggers from Button Presses & Haptic Motor
- **Use gyroscope (`deg/s`), NOT raw accelerometer spikes:** Pressing the mechanical Morse keycap (`111020049`), clicking Simon buttons, pulling a tight `FH206` jumper, or firing the `DRV2605L` haptic motor creates sharp high-frequency linear acceleration jolts (`> 1.5 g`) even when the box barely moves.
- **Add light EMA smoothing (`alpha ≈ 0.25–0.35` at `50 Hz`, ~60–80 ms time constant):** Smooths out single-sample vibration spikes while reacting immediately to real hand motion.
- **Haptic blanking test:** Trigger the strongest haptic effect (`DRV2605L` effect `#16` strike rumble and `#1` dial click) while the box sits on a table and while held in two hands. Confirm the 10-LED agitation bar stays at **`0` LEDs**. If haptic rumble leaks into the gyro, either add a `120–180 ms` IMU blanking window during strong haptic pulses or raise the deadband floor slightly.

### Step 3 — Tune the 4 Nitroglycerine Constants with Real Players
Have 2–3 different people perform three maneuvers with the **fully assembled** box while logging `omega` (deg/s) and simulated `heat` (`0..100`):

| Maneuver | Target Player Experience | Target 10-LED Bar Peak |
| :--- | :--- | :--- |
| **Normal play** (pressing buttons, turning safe dial, pulling jumpers) | Zero false alarms | `0` LEDs (calm idle) |
| **Careful 180° flip** to read bottom OLED (~3–4 sec smooth turn) | Exciting tension, clearly readable OLED, **no strike** | `2–4` LEDs (green → hint of yellow) |
| **Rushed / clumsy flip** (~1 sec snappy turn) | Clear haptic warning buzz; forces player to freeze & steady hands | `6–8` LEDs (yellow → red warning) |
| **Violent jerk / shake / drop** | Immediate unmistakable penalty | `10` LEDs → **STRIKE!** |

Tune these four constants in `config.h` (matching [`sim/core/config.js`](sim/core/config.js)):

| Parameter | Simulator Default | How to Tune on Real Hardware |
| :--- | :---: | :--- |
| `IMU_SAFE_RATE_DEG_S` | `45.0` deg/s | Raise to `55–65` if careful flips feel too slow/punishing; lower to `35` for hardcore mode. |
| `IMU_HEAT_GAIN_SCALE` | `1.8` | Controls how quickly excess speed fills the 10-LED bar (`heat += (omega - safe) * gain * dt`). Lower if brief slips strike too fast. |
| `IMU_HEAT_DECAY_PER_S` | `28.0` /s | Controls how fast nitroglycerine "settles" when held still (~3.5 s from 100 → 0). |
| `IMU_STRIKE_COOLDOWN_MS` | `2500` ms | Grace period after a strike so the player has time to set the bomb down without cascading into 3 instant strikes. |

### Step 4 — Verify Angle-Independence & Bottom OLED Readability
- [ ] Hold the box completely still at `0°` (upright), `90°` (vertical), and `180°` (upside-down): confirm agitation decays cleanly to `0` at every orientation.
- [ ] Flip smoothly to `180°`, read the serial number and port glyphs on the recessed `0.96"` bottom OLED in normal room lighting, and flip smoothly back to `0°`—confirm the whole inspection completes cleanly with zero strikes.
