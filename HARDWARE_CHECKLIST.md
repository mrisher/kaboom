# Hardware Arrival & Bring-Up Verification Checklist

Use this checklist when your GoTronic order (n°000696398) arrives—**before** printing the final multi-color faceplate or soldering permanent harnesses.

---

## 0. Mechanical Assembly Hardware & Consumables (Not in GoTronic Order)

| Category | Qty | Exact Spec | Where It Goes (`bomb_box.scad`) |
| :--- | :---: | :--- | :--- |
| **Faceplate Screws** | `4` | **M3 × 12 mm countersunk** *(from 1490-pc carbon steel kit)* | 4 corner bosses (true 90° countersink in faceplate, `Ø2.8 × 15 mm` self-tapping PLA pilot) |
| **Lid Hinge Pins** | `2` | **3D-printed horizontal hinge pins + keeper caps** *(or M3 × 35 mm bolts + nyloc)* | Printed flat on `vh96_knob_and_hinge_pins.stl` (`Ø3.05 × 31.2 mm` shaft fits `28.8 mm` knuckle span; glue/press keeper cap onto protruding tip) |
| **Standoff Screws** | `14` | **M2 × 8 mm countersunk + M2 washers** *(from kit)* | `6×` w/ `1×` M2 washer each for 3 Simon buttons (`6.0 mm` standoffs); `8×` w/ `2×` M2 washers each for 4 floor mounts (`5.2 mm` standoffs) |
| **Reed Magnet** | `1` | **Ø8 × 3 mm neodymium disc** *(required)* | Lid front-center boss (`Ø8.2 × 3.2 mm` pocket) above the reed switch |
| **Catch Magnets** | `4` | **Ø6 × 3 mm neodymium discs** *(optional)* | Front box + lid closure lugs (`Ø6.2 × 3.2 mm` pockets — verify polarity before gluing!) |
| **Rubber Feet** | `4` | **Ø12 mm stick-on rubber bumper dots** *(optional)* | 4 bottom-plate recesses (`Ø12.4 × 1.0 mm`) to protect OLED glass *(printable PLA fallback included in `diffuser_inserts`)* |
| **Adhesives** | — | **Hot glue** + **CA / superglue** + **thin double-sided tape** | Hot glue for cradle-mounted PCBs; CA glue for magnets, diffusers, and `FH206` header; double-sided tape to couple `DRV2605L` haptic motor to faceplate |
| **Hookup Wire** | — | **26–28 AWG silicone wire + solder** | Short leads to daisy-chain the 5-LED ZIP Stick (`35129`) inline before the 10-LED stick (`Port B G8`), plus `FH206` patch-matrix leads |

**What you do NOT need to buy separately:**
- **Rotary Encoder Knob:** Included directly in `bomb_box.scad` (`part = "rotary_knob"`, support-free `Ø22 × 15 mm` 24-flute knurled `Ø6 mm` D-shaft knob with M7 nut clearance skirt).
- **microSD Card:** Not needed — all 28 vintage shortwave NATO WAV files (`501 KB` total) fit comfortably in the CoreS3's **16 MB onboard LittleFS flash** (`pio run -t uploadfs`). *(MicroSD slot remains supported as an optional fallback.)*
- **Battery:** The **M5Stack CoreS3 IoT Kit (`K128`)** ships with the **DinBase**, which includes a built-in **500 mAh LiPo battery**, physical power switch, and USB-C charging (`AXP2101`/`TP4057`). *(An internal USB power bank is only needed later if you want multi-hour endurance between charges.)*

---

## 1. Mechanical & Caliper Checks (vs. `bomb_box.scad`)

All outer PCB footprints have been verified against official Seeed Studio / Kitronik / GoTronic datasheets (including the `40 × 20 mm` Morse RGB LED, `42 × 24 mm` Haptic Motor & 4-Digit Clock cradles, `6.86 mm` Kitronik 5-LED pitch, and `8.0 mm` Grove 10-LED pitch).

### Priority Pre-Print Checks (3 Dimensions Not Published in Datasheets)
Before printing the final multi-color faceplate, measure these **3 exact items** with calipers (if anything differs by `> ±0.3 mm`, tweak `bomb_box.scad` first; you can safely print `bottom_box` and `lid` ahead of time):

1. [ ] **Grove Circular LED (`104030013`) + Encoder (`111020001`):** Confirm the exact **24-LED circle radius** (our radial slots span `R = 16.0–22.0 mm` around `R = 19.0 mm`), mark **LED #0** for 12 o'clock, and verify the Encoder's `7 mm` **M7 threaded bushing** clears both the Circular LED PCB (`1.6 mm`) and the `2.0 mm` counterbored faceplate hub.
2. [ ] **Grove Red / Yellow / Blue LED Buttons (`111020044/45/46`):** Confirm exact **removable square cap size** (`12` vs `13 mm` — cutouts are `13.4 + 0.25 mm`) and the exact **cap center offset** along the `40 × 20 mm` horizontal PCB relative to the `20 mm` mounting holes.
3. [ ] **Bottom 0.96" OLED (`104020249`):** Confirm exact **PCB revision** (`40 × 20 mm` vs `42 × 24 mm`, sits inside our `43.4 × 24.4 mm` floor cradle) and the **active glass center offset** relative to the PCB edges so the `21.74 × 11.18 mm` display centers cleanly inside the `23.4 × 12.8 mm` bottom window.

> **Tip:** Before printing the full multi-color faceplate, export `part = "2d_fit_check"` (or slice `top_faceplate` at `1.2 mm` Z-height) and run a quick 15-minute dry-fit print on your Bambu Lab X2D.

### Full Component Reference Table
| Check | Component | What to Measure | Expected CAD Value (`bomb_box.scad`) | Watch-Outs |
| :---: | :--- | :--- | :--- | :--- |
| [ ] | **FH206 Header** (`FH206`) | Outer plastic body `L × W × H` & pin pitch | `15.8 × 5.5 mm` cutout (`+tol`), `6.5 mm` deep collar | Confirm single `2 × 6` (12-pin) dual-row female header (`~15.7 × 5.4 × 8.4 mm`). Test jumper insertion/pull force with `FCR60` solid-core wire. |
| [ ] | **24-LED Ring** (`32234` / `104030013`) | Outer PCB Ø, **LED circle radius `R`**, center cutout | `Ø45.4 mm` cradle ID; 24 radial slots `R = 16.0..22.0 mm` | **Priority #1:** Verify every LED aligns behind a slot and mark **LED #0** for 12 o'clock. |
| [ ] | **Rotary Encoder** (`32244` / `111020001`) | **M7 bushing length**, shaft Ø, knob height | `Ø7.4 mm` bore, `2.0 mm` counterbored hub; `23 mm` lid clearance | **Priority #1:** Verify M7 nut threads cleanly through `2.0 mm` hub + ring PCB, and knob clears `23 mm` lid interior. |
| [ ] | **12-Key Keypad** (`36630` / `101020636`) | Outer PCB `58 × 79 mm` & pad margins | `54.0 × 75.0 mm` window, `58.4 × 79.4 mm` cradle | Verify `2.0 mm` bezel lip doesn't mask or falsely trigger capacitive touch pads. |
| [ ] | **Simon Buttons** (`111020044/45/46`) | **Square cap `W × H`**, **cap offset** on `40 × 20 mm` PCB | `13.4 × 13.4 mm` cutouts, `20 × 0 mm` horizontal standoffs (`52.55 mm` pitch) | **Priority #2:** Verify cap size (`12` vs `13 mm`) and offset relative to the `20 mm` holes; horizontal orientation leaves `11+ mm` clearance above & below. |
| [ ] | **Morse Mech Keycap** (`111020049`) | Keycap `W × H`, total height (`~30 mm`) | `18.6 × 18.6 mm` cutout, `20.4 × 20.4 mm` cradle | Verify keycap clears `23 mm` lid interior when closed (`~21.5 mm` proud of faceplate). |
| [ ] | **Morse 8 mm RGB LED** (`35532` / `104020048`) | LED dome Ø & **`40 × 20 mm` vertical PCB** | `Ø8.4 mm` cutout, `20.4 × 40.4 mm` vertical cradle (`top` cable notch) | Test fit with translucent printed dome from `diffuser_inserts`. |
| [ ] | **4-Digit Clock** (`03986` / `104030003`) | Display block `30 × 14 mm`, **`42 × 24 mm` PCB** | `30.4 × 14.4 mm` cutout, `42.4 × 24.4 mm` cradle (`right` cable notch) | Confirm `5.0 mm` cradle seats the 7-segment face flush with top of `3 mm` faceplate. |
| [ ] | **10-LED Stick** (`31274` / `104020131`) | `80 × 10 mm` PCB (`8.0 mm` LED pitch, `75.5 mm` span) | `76.5 × 8.6 mm` window, `82.4 × 10.4 mm` cradle (`-X` cable notch) | Verify Grove input socket faces `-X` toward the 5-LED strip for the shortest daisy-chain wire. |
| [ ] | **5-LED ZIP Stick** (`03893` / `35129`) | `34.3 × 10.2 mm` PCB (`6.86 mm` LED pitch, `32.44 mm` span) | `33.0 × 8.6 mm` window, `34.6 × 10.4 mm` cradle (`±X` open notches) | Confirm `DIN` / `DOUT` pad orientation (`5V / GND / DIN / DOUT`) and chevron alignment (`6.86 mm` pitch). |
| [ ] | **CoreS3** (`K128` / `38353`) | Front body `54 × 54 mm`, `LTR-553` & dual mics | `52.0 × 52.0 mm` window, `54.6 × 54.6 mm` cradle | Confirm `52 × 52 mm` window leaves top `LTR-553` light sensor + camera and bottom dual MEMS mics unobstructed. |
| [ ] | **0.96" OLED** (`37348` / `104020249`) | **PCB revision (`40×20` vs `42×24`)**, **active glass offset** | `23.4 × 12.8 mm` bottom-corner window, `43.4 × 24.4 mm` floor cradle | **Priority #3:** Measure exact glass-to-PCB-edge offset (shim with tape/foam if `40 × 20` rev) so display centers cleanly in the bottom window. |
| [ ] | **Haptic Motor** (`34238` / `105020011`) | **`42 × 24 mm` PCB**, coin motor contact height | `42.4 × 24.4 mm` horizontal cradle at `[-12.5, 8.2]` (`right` notch) | Ensure ERM coin motor sits firmly against faceplate underside without shorting solder pads. |
| [ ] | **Reed Switch** (`31349` / `101020038`) | `20 × 20 mm` PCB, CT10 glass capsule position | Front-center shelf (`X = 0`, `21 mm` deep, `20 mm` pitch pins) | Verify CT10 glass capsule sits directly beneath the lid's `Ø8 × 3 mm` magnet boss (`~7 mm` vertical gap). |

---

## 2. Electrical, Bus & Mechanical Bring-Up Checks

- [ ] **Reprogram second `EXT.IO2` I2C address (`0x45` → `0x46`):** Both `U011-B` modules ship at default address `0x45`. Connect **only #2** first, run the M5Stack address-change sketch to set `0x46` (persists in flash), then connect both and run an I2C bus scanner on CoreS3 `Port A`.
- [ ] **Confirm full I2C scan on `Port A` (through both daisy-chained 6-port hubs):**
  - `0x3C` — Bottom 0.96" SSD1315 OLED
  - `0x45` — `EXT.IO2` #1
  - `0x46` — `EXT.IO2` #2
  - `0x5A` — `DRV2605L` Haptic Motor
- [ ] **Resolve `FH206` Patchboard Sensing Pins (Important!):** In the original Port Map, all 16 GPIO pins across `EXT.IO2` #1 & #2 are assigned to Encoder, Clock, 24-LED Ring, Morse LED, and 4× LED Buttons. Decide and bench-test how the 12 patch sockets (`TX-0..5` ↔ `RX-A..F`) will be read before final wiring—e.g.:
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
  - Play a test WAV from onboard LittleFS flash (`pio run -t uploadfs`) with the CoreS3 seated inside the closed box; if the speaker sounds muffled, add a small acoustic vent slot in the left/bottom wall near the speaker.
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
