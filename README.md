# Keep Talking Bomb — Physical Defusal Prop Enclosure

A physical, tactile **Keep Talking and Nobody Explodes**–style bomb defusal prop built around the **M5Stack CoreS3**, **M5Stack Cardputer Adv** (remote Expert / Game Master terminal over ESP-NOW), and the **Seeed Studio Grove** modular ecosystem.

This repository contains the parametric OpenSCAD enclosure ([`bomb_box.scad`](bomb_box.scad)) with a flush **VH96** Genos Bold multi-color logo, a ready-to-print Bambu dual-color test coupon ([`exports/vh96_bambu_dualcolor_test.3mf`](exports/vh96_bambu_dualcolor_test.3mf)), printable VH96 Expert field manuals per difficulty ([`EASY`](docs/VH96_MANUAL_EASY.pdf) / [`NORMAL`](docs/VH96_MANUAL_NORMAL.pdf) / [`HARD`](docs/VH96_MANUAL_HARD.pdf)), the M5Stack CoreS3 PlatformIO C++17 firmware ([`firmware/cores3/`](firmware/cores3/README.md)), an interactive browser hardware simulator ([`sim/index.html`](sim/index.html)), a hardware arrival & IMU calibration checklist ([`HARDWARE_CHECKLIST.md`](HARDWARE_CHECKLIST.md)), wiring architecture, BOM verification notes, and full CAD measurements.

agy --conversation=5e50a34e-b909-4ff5-a6b8-d790836c563e

![Open Assembly Preview](docs/images/assembly_open.png)

> **Quick Links:**
> - **Printable VH96 Expert Manuals (zero if/else clutter):** [`VH96_MANUAL_EASY.pdf`](docs/VH96_MANUAL_EASY.pdf) · [`VH96_MANUAL_NORMAL.pdf`](docs/VH96_MANUAL_NORMAL.pdf) · [`VH96_MANUAL_HARD.pdf`](docs/VH96_MANUAL_HARD.pdf) *(rebuilt via `python3 docs/build_manuals.py`)* — in-world ordnance terminology and non-linear subsystem sections.
> - **Bambu Dual-Color Test Prints (pre-flipped face-down):** [`vh96_bambu_dualcolor_test.3mf`](exports/vh96_bambu_dualcolor_test.3mf) (`54 × 24 × 2.0 mm` logo swatch) · [`vh96_mini_font_test.3mf`](exports/vh96_mini_font_test.3mf) (`72 × 36 × 1.6 mm` quick 3-row Arachne test) · [`vh96_small_font_tests.3mf`](exports/vh96_small_font_tests.3mf) (`78 × 66 × 2.0 mm` full 6-row swatch).
> - **M5Stack CoreS3 Firmware (PlatformIO C++17):** [`firmware/cores3/`](firmware/cores3/README.md) — bit-for-bit parity with the JS simulator (`src/core/` tested natively with `clang++` — 14,716 assertions passing) + M5GFX DMA display renderer & Grove/EXT.IO2/BMI270/ESP-NOW HAL.
> - **Interactive HTML Simulator:** Open [`sim/index.html`](sim/index.html) directly in any browser (no server or build step needed) to playtest all 7 sequential stages (incl. the IMU tilt Labyrinth & touchscreen Sliders) + optional NATO Voice PIN stage + Nitroglycerine motion guard overlaid pixel-accurately onto `docs/images/faceplate_top.png` — see [`sim/README.md`](sim/README.md) and run `node sim/test_engine.js`.

---

## 1. Purpose & Intended Gameplay Flow

Players split into two rooms: the **Defuser** physically handles the bomb prop while the **Expert** reads rules/manuals from a paired **M5Stack Cardputer Adv** (connected via ESP-NOW).

1. **Arming & Lid Trigger (`Reed Switch 31349` + `LTR-553` Light Sensor):**
   - Closing the lid brings a `Ø8 × 3 mm` neodymium magnet directly above the front-center magnetic reed switch (`Port B G9`) and darkens the CoreS3 `LTR-553` ambient light sensor, resetting/re-arming the unit.
   - Opening the lid wakes the CoreS3, starts the `MM:SS` countdown on the 4-digit display, plays vintage shortwave audio from onboard 16 MB LittleFS flash (no microSD card required), and pairs via **ESP-NOW** with the Cardputer Adv.
2. **Bottom-Plate Serial Inspection & IMU Guard (`0.96" OLED 37348` + `BMI270 IMU` + `5-LED / 10-LED Bars`):**
   - Players must physically pick up and carefully tilt the bomb (`< 45°/sec`) to read the randomized serial number and port glyphs on the recessed bottom-corner OLED. Jerking or shaking triggers haptic/audio warnings and strikes.
3. **Patchboard Wires (`FH206` 2×6 Header + `FCR60` Solid-Core Jumpers):**
   - Guided by the bottom-plate serial/ports, the Expert tells the Defuser which solid-core jumpers to patch between Row `TX` (`0–5`) and Row `RX` (`A–F`).
4. **Color Sequence / Simon (`3× Grove LED Buttons` — Red / Yellow / Blue):**
   - Three horizontally arrayed illuminated buttons flash a sequence; the Defuser inputs the rule-translated response.
5. **Safe Cracker (`Rotary Encoder 32244` + `Ø45 mm 24-LED Ring 32234` + `DRV2605L Haptic`):**
   - Dial clockwise/counter-clockwise to target positions (`0–23`, indexed with 24 radial ticks and `0, 3, 6, 9, 12, 15, 18, 21` markings) with tactile detent clicks coupled directly into the faceplate.
6. **IMU Tilt Labyrinth (diegetic CoreS3 screen, uses the onboard `BMI270` IMU):**
   - The CoreS3 shows a virtual 9-hole labyrinth; the Defuser must *physically tilt the whole bomb* to roll the ball slowly (< 45°/s — the nitro guard is watching!) into the target hole only the Expert can derive from the bottom-plate serial + flags (course table A–D + per-flag shifts).
7. **Brake Interlock / 3 Ping-Pong Sliders (diegetic CoreS3 capacitive touch screen):**
   - Three sliders sweep the 2" touch display between numbered zones 1–5; the Expert computes a 3-digit code from the bottom-plate serial (`LOT` digits + `MK` series + flag shifts) and the Defuser taps each track with its marker inside the target zone. Wrong zone = strike.
8. **Morse Code & Final PIN (`8 mm RGB LED 35532` + `Mech Keycap 111020049` + `12-Key Capacitive Keypad 36630`):**
   - Decode the flashing Morse beacon, tap back the reply on the mechanical TX switch, and enter the final 4-digit disarm code on the 12-key touch pad.
   - *(Bonus hardware capability: the CoreS3 includes **dual front-facing MEMS microphones** via an `ES7210` audio codec—unobstructed by the `52 × 52 mm` front window—enabling optional noise/voice-activated puzzles.)*

---

## 2. Confirmed Hardware BOM

Verified against GoTronic Order n°000696398 and component datasheets:

| Category | Item | Ref / Code | Qty | Physical Specs / Notes |
| :--- | :--- | :--- | :---: | :--- |
| **Controller** | M5Stack CoreS3 IoT Kit (`K128`) | `38353` | 1 | `54 × 54 × 15.5 mm` body (`31.5 mm` w/ DinBase + built-in `500 mAh` battery); 16 MB flash (LittleFS audio), 2" IPS touch, speaker, BMI270 IMU, LTR-553 light sensor, dual MEMS mics |
| **Remote** | M5Stack Cardputer Adv (`STAMP3`) | `39634` | 1 | Remote Expert / Game Master terminal (ESP-NOW) |
| **Bus & I/O** | Grove 6-Port I2C Hub (`103020272`) | `36652` | 2 | Daisy-chained on CoreS3 `Port A` (10 usable I2C ports) |
| **Bus & I/O** | M5Stack `EXT.IO2` (`U011-B`) | `37868` | 2 | 16 total I2C-expanded GPIO pins (`0x45`, `0x46`) |
| **Input** | Grove Rotary Encoder (`111020001`) | `32244` | 1 | `20 × 20 mm` PCB, `Ø6 mm` shaft, M7 threaded bushing |
| **Input** | Grove 12-Key Capacitive Touch Keypad (`101020636`) | `36630` | 1 | `58 × 79 mm` PCB (no screw holes; UART on `Port C`) |
| **Input** | Grove LED Buttons — Red / Yellow / Blue | `111020044/45/46` | 3 | `40 × 20 mm` PCB each, `~13 × 13 mm` square button cap |
| **Input** | Grove Mech Keycap / LED Switch (`111020049`) | `111020049` | 1 | `20 × 20 mm` PCB, `~18 × 18 mm` Cherry-MX translucent keycap |
| **Input** | Grove Magnetic Reed Switch (`101020038`) | `31349` | 1 | `20 × 20 mm` PCB, CT10 NO reed switch (`Port B G9`) |
| **Output** | Grove 4-Digit 7-Segment Display (`104030003`) | `03986` | 1 | `42 × 24 mm` PCB, `30 × 14 mm` display (`MM:SS` timer) |
| **Output** | Grove Circular LED — 24 White LEDs (`104030013`) | `32234` | 1 | `Ø45 mm` circular PCB, `10 × 10 mm` center cutout for encoder |
| **Output** | Kitronik 5-LED RGB ZIP Stick (`35129`) | `03893` | 1 | `34.3 × 10.2 mm` PCB, WS2812B with `DIN` + `DOUT` solder pads |
| **Output** | Grove 10-LED RGB Stick (`104020131`) | `31274` | 1 | `82 × 10 mm` PCB, WS2813 Mini (`72 mm` active span) |
| **Output** | Grove 8 mm RGB LED V2.0 (`104020048`) | `35532` | 1 | `20 × 20 mm` PCB behind translucent diffuser dome |
| **Output** | Grove 0.96" 128×64 I2C OLED (`104020249`) | `37348` | 1 | `43 × 24 mm` outline, `21.7 × 11.2 mm` active area (`0x3C`, no screw holes) |
| **Output** | Grove DRV2605L Haptic Motor (`105020011`) | `34238` | 1 | `20 × 20 mm` PCB, ERM coin motor (`0x5A`) |
| **Patch** | Dual-Row 2×6 Female Pin Header (`FH206`) + `FCR60` Wire | `FH206` / `08955` | 1+1 | Single 2×6 (12-socket) 2.54 mm pitch header (`15.7 × 5.4 × 8.4 mm` body) |

### Additional Mechanical Hardware Required (Not in GoTronic BOM)
- **4× M3 × 12 mm** countersunk screws (faceplate → corner bosses)
- **2× M3 × 30 mm** screws + nuts *(or 1.75 mm PLA filament pins)* for the rear 3D-printed hinges (only when `lid_style = "hinged_m3"`)
- **1× `Ø8 × 3 mm` neodymium magnet** (lid front-center pocket → triggers reed switch)
- **4× `Ø6 × 3 mm` neodymium magnets** *(optional)* — 2 in box front catch lugs + 2 in lid front catch lugs for magnetic lid closure
- **4× `Ø10–12 mm` stick-on rubber bumper feet** *(or glue in the 4 printable corner feet from `diffuser_inserts`)*
- **M2 × 6 mm** self-tapping screws (or hot glue / Kapton tape) for securing Grove PCBs onto standoffs and cradles

---

## 3. Port, I2C & LED Daisy-Chain Wiring Map

- **CoreS3 `Port A` (I2C `G1`/`G2`) → 2× Daisy-Chained 6-Port Hubs:**
  - `0x45` (`EXT.IO2` #1): Rotary Encoder (`IO0–1`), 4-Digit Clock (`IO2–3`), 24-LED Circular Ring (`IO4–5`), 8 mm RGB Morse LED (`IO6–7`).
  - `0x46` (`EXT.IO2` #2): 4× LED Button switches (`IO0–3`), 4× LED Button LEDs (`IO4–7`).
  - `0x3C`: Bottom-corner 0.96" OLED.
  - `0x5A`: Underside DRV2605L Haptic Motor.
- **CoreS3 `Port B` (Native GPIO):**
  - `G8` → **Single-Pin Daisy-Chained LED Bars (15 LEDs total, zero extra IO pins!):**
    1. Connect `Port B` (`5V`, `GND`, `G8`) via a Grove→Male Dupont cable to the **input end** of the **5-LED ZIP Stick (`35129`)** (`5V`, `GND`, `DIN`).
    2. Solder 3 short wires (~15–20 mm, using `FCR60`) from the **output end** of the **5-LED ZIP Stick** (`5V`, `GND`, `DOUT`) to a Grove pigtail plugged into the **10-LED Grove Stick (`31274`)** (`5V`, `GND`, `SIG`).
    3. Drive all 15 pixels as a single WS2812/NeoPixel strip on `G8`: **pixels `0–4`** = 5-LED bar (**5-Strike Hazard Counter** under 5 escalating slanted hazard bars; 5th strike detonates), **pixels `5–14`** = 10-LED bar (**angle-independent Nitroglycerine motion/agitation guard**—reacts only to angular speed `> 45°/s` so you can safely flip the box 180° to read the bottom OLED).
  - `G9` → Front-center Magnetic Reed Switch (`31349`).
- **CoreS3 `Port C` (UART `G17`/`G18`):** 12-Key Capacitive Touch Keypad (`36630`).

---

## 4. How to Use `bomb_box.scad` & 3D Printing Guide

Open [`bomb_box.scad`](bomb_box.scad) in OpenSCAD (Customizer panel or edit the top variables directly).

### Configurable Top-Level Parameters
| Parameter | Default | Options / Description |
| :--- | :--- | :--- |
| `part` | `"assembly"` | `"assembly"`, `"faceplate_multicolor"`, `"top_faceplate"`, `"faceplate_inlays"`, `"bottom_box"`, `"lid"`, `"rotary_knob"`, `"diffuser_inserts"`, `"2d_fit_check"` |
| `lid_style` | `"hinged_m3"` | `"hinged_m3"` (built-in 3D-printed rear knuckle hinges using M3×30 bolts) or `"lift_off"` (removable slip-fit cover) |
| `lid_open_angle` | `105` | `0`–`135°` preview opening angle in `"assembly"` mode |
| `show_annotations` | `true` | Shows non-printing `%` ghost module mockups in F5 preview (ignored on F6/STL export) |
| `include_module_labels` | `false` | Keeps only functional dial & patch markings by default; set `true` to add category titles |
| `tol` | `0.25` | General printer fit tolerance (mm) |

### Bambu Lab X2D Slicing & Export Workflow

1. **Multi-Color Faceplate (Flush Face-Down Print):**
   - Render (`F6`) and export STL for `part = "top_faceplate"`.
   - Render (`F6`) and export STL for `part = "faceplate_inlays"`.
   - Drag **both STLs into Bambu Studio at once** and click **Yes** when prompted *"Load these files as a single object with multiple parts?"*.
   - Assign your base filament (e.g., matte dark grey/black PLA) to `top_faceplate` and a contrasting filament (e.g., white or yellow PLA) to `faceplate_inlays`.
   - **Flip the combined object 180° face-down** onto the textured PEI sheet (`0.20 mm` layer height = exact 3 layers for the `0.6 mm` inlay depth; use Arachne wall generator; no supports needed).
2. **Bottom Enclosure (`part = "bottom_box"`):**
   - Print right-side-up (100% flat bottom on build plate, zero supports required—rear hinge knuckles, front catch lugs, and reed switch shelf all have 45° printable gussets).
3. **Lid (`part = "lid"`):**
   - **Flip 180° top-down** on the build plate (zero supports required—internal magnet bosses and rear hinge knuckles are gusseted for top-down printing).
4. **Knurled Safe-Dial Rotary Knob (`part = "rotary_knob"`):**
   - Already oriented top-face-down for 100% support-free printing (`Ø22 × 15 mm`, 24 perimeter grip flutes, recessed 12 o'clock pointer groove, `Ø6 mm` D-shaft bore, and M7 nut clearance skirt).
5. **Diffusers & Optional Feet (`part = "diffuser_inserts"`):**
   - Print in **White PETG** (or White PLA) at `0.20 mm` layers: thin **`0.6 mm` (3-layer)** 10-LED bar, 5-LED bar, 24-LED underside ring, and a hollow `0.6 mm`-wall Morse beacon dome for even, zero-color-shift RGB diffusion, plus 4 optional printable corner feet.

### Visual Previews

| Top Faceplate & Multi-Color Inlays | Faceplate Underside Cradles |
| :---: | :---: |
| ![Faceplate Top](docs/images/faceplate_top.png) | ![Faceplate Underside](docs/images/faceplate_under_iso.png) |

| Bottom Box Interior (Corner OLED & Reed Shelf) | Bottom Plate Exterior (OLED Window & Foot Recesses) |
| :---: | :---: |
| ![Bottom Box Interior](docs/images/bottom_box.png) | ![Bottom Box Exterior](docs/images/bottom_under.png) |

| Lid Interior (Magnet Bosses & Hinges) | Closed Rear Hinge Alignment |
| :---: | :---: |
| ![Lid Interior](docs/images/lid_inside.png) | ![Closed Rear Hinges](docs/images/assembly_closed_rear.png) |

---

## 5. Complete CAD Measurements & Coordinate Reference

All dimensions are in **millimeters (mm)**. Coordinates `[X, Y]` are measured from the center of the enclosure (`+X` = right, `+Y` = rear/hinge side, `-Y` = front/player side, `+Z` = up).

### Enclosure Envelope & Shell Dimensions

| Feature | Value (mm) | Notes |
| :--- | :---: | :--- |
| Outer Footprint (`box_w × box_d`) | `236.0 × 172.0` | Corner radius `corner_r = 8.0` |
| Bottom Box Height (`box_h`) | `50.0` | Closed total height (box + faceplate + lid) = `79.0` |
| Outer Wall Thickness (`wall_t`) | `4.0` | Stepped at top `4.5 mm` to a `2.0 mm` rabbet rim |
| Bottom Floor Thickness (`floor_t`) | `3.0` | Recesses bottom OLED glass `3.0 mm` above table |
| Top Faceplate Size (`plate_w × plate_d × plate_t`) | `231.4 × 167.4 × 3.0` | Corner radius `5.7`; sits cleanly inside stepped rim |
| Internal Usable Cavity (`X × Y × Z`) | `228.0 × 164.0 × 47.0` | `X ∈ [-114, +114]`, `Y ∈ [-82, +82]` |
| Corner M3 Screw Bosses (`±boss_x, ±boss_y`) | `[±109.5, ±77.5]` | Boss `Ø8.4`, pilot `Ø2.8`; faceplate c'sink `Ø3.3 / Ø6.2` |
| Bottom Corner Foot Recesses | `[±104.0, ±72.0]` | `Ø12.4 × 1.0` deep (for stick-on rubber feet or printed `Ø11.8 × 3.5` pucks) |
| Lid Shell & Clearance | `lid_wall_t = 3.0`, `lid_inner_h = 23.0` | Clears rotary knob, Mech Keycap, and solid-core jumpers; skirt clears both `4.5 mm` rim & `3.0 mm` faceplate; centered `0.4 mm` debossed `VH96` top logo (`186 × 52 mm`) |
| Rear Hinges (`hinged_m3`) | `X = ±65.0`, `Y = 91.0`, `Z = 45.5` | Pivot on exterior seam line (`box_h - lid_step_h`); 2× `8.0 mm` box knuckles + 1× `12.0 mm` lid knuckle, `Ø9.0` barrel, `Ø3.3` bore (M3×35 bolt + nyloc) |
| Reed Switch Mount & Lid Magnet | `X = 0`, `Y_shelf = -82..-61`, `Z_shelf = 41.5` | `20 × 20 mm` PCB shelf (`20 mm` pitch pins); lid magnet pocket `Ø8.2 × 3.2` at `Z_world = 53.5` (`+0.5 mm` above faceplate, `~7 mm` above reed capsule) |
| Front Catch Magnet Lugs | `X = ±32.0`, `Y ≈ -77.5` | `Ø6.2 × 3.2` pockets in both box and lid (`32 mm` away from center reed switch) |
| Multi-Color Inlay Depth (`inlay_depth`) | `0.6` | Flush with top surface (`Z = 2.4..3.0` on faceplate); `VH96` logo in `Genos:style=Bold`, dial/patch labels in `JetBrains Mono:style=Bold` |

### Module Positions, Cutouts & Underside Retention Geometry

*(All through-cutouts include `+ tol` = `+0.25 mm` printer tolerance in [`bomb_box.scad`](bomb_box.scad).)*

| Module (Part #) | Position `[X, Y]` (mm) | Through-Cutout (mm) | Underside Cradle / Standoffs (mm) |
| :--- | :---: | :--- | :--- |
| **VH96 Faceplate Logo** (Genos Bold) | `[-92.0, 72.5]` *(left)* | *(flush `0.6 mm` inlay)* | `11.5 mm` Genos Bold + `33 × 1.1 mm` rule, left-aligned w/ CoreS3 |
| **4-Digit Clock** (`104030003`) | `[-66.0, 56.8]` | `30.4 × 14.4` | Cradle `42.4 × 24.4`, `h = 5.0`, right cable notch (`14 mm`) |
| **M5Stack CoreS3** (`K128`) | `[-66.0, 13.0]` | `52.0 × 52.0` | Cradle `54.6 × 54.6`, `h = 6.0`, bottom cable notch (`24 mm`) |
| **Rotary Dial + 24-LED Ring** (`111020001` + `104030013`) | `[-66.0, -49.0]` | Center `Ø7.4` (underside `Ø14.5` c'bore to `2.0 mm` wall) + 24 radial slots (`2.6 × 6.0` at `R = 19.0`, every `15°`) | Circular collar `Ø45.4` ID / `Ø49.6` OD, `h = 5.0`, `+X` cable exit (`14 mm`) |
| **5-LED RGB Strip** (`35129` / `03893`) | `[-3.0, 60.5]` | `33.0 × 8.6` | Cradle `34.6 × 10.4`, `h = 4.0`, open notches both `±X` ends (`6.86 mm` LED pitch) |
| **10-LED RGB Stick** (`104020131`) | `[60.75, 60.5]` | `76.5 × 8.6` | Cradle `82.4 × 10.4`, `h = 4.0`, `-X` cable notch (`8.0 mm` LED pitch) |
| **Simon Red / Yellow / Blue** (`111020044/45/46`) | `[-12.8, 32.3]`, `[39.75, 32.3]`, `[92.3, 32.3]` | `13.4 × 13.4` each | Horizontal `40 × 20` PCBs (`20 × 0` standoffs, `h = 6.0`); top flush w/ CoreS3 |
| **FH206 2×6 Patch Panel** (`FH206`) | `[7.0, -11.0]` | `15.8 × 5.5` | Tight friction collar `15.8 × 5.5`, `wall = 2.2`, `h = 6.5` |
| **Morse 8 mm RGB LED** (`104020048`) | `[-15.3, -46.0]` | `Ø8.4` | Vertical `20.4 × 40.4` cradle, `h = 5.0`, top cable notch (`12 mm`) |
| **Morse TX Mech Keycap** (`111020049`) | `[15.2, -46.0]` | `18.6 × 18.6` | Cradle `20.4 × 20.4`, `h = 5.5`, bottom cable notch (`12 mm`) |
| **DRV2605L Haptic Motor** (`105020011`) | `[-12.5, 8.2]` | *(underside only)* | Horizontal `42.4 × 24.4` cradle, `h = 5.0`, right cable notch (`14 mm`) |
| **12-Key Touch Keypad** (`101020636`) | `[72.0, -33.5]` | `54.0 × 75.0` | Cradle `58.4 × 79.4`, `h = 5.5`, top cable notch (`16 mm`) |
| **Bottom-Corner 0.96" OLED** (`104020249`) | `[68.0, 56.0]` *(bottom floor)* | `23.4 × 12.8` (`+1.0 mm` 45° outer viewing chamfer) | Interior floor cradle `43.4 × 24.4`, `h = 5.5`, `-X` cable notch (`14 mm`) |
| **Interior Hub / EXT.IO2 Floor Mounts** | `[-66, -46]`, `[-22, -46]`, `[22, -46]`, `[66, -46]` | *(bottom floor)* | 4× Grove standoffs (`20 × 0` pitch, `h = 5.0`) |

### Multi-Color Inlay Geometry Details
- **Rotary Dial (`dial_pos = [-66, -49]`):**
  - 12 o'clock pointer triangle at `R = 23.0..26.8 mm` (`0` index).
  - 23 remaining radial ticks every `15°`: major ticks (every 3rd LED) `R = 23.0..26.6 mm` (`1.15 mm` wide); minor ticks `R = 23.0..25.0 mm` (`0.85 mm` wide).
  - Numbers `0, 3, 6, 9, 12, 15, 18, 21` at `R = 30.4 mm` (`4.6 mm` JetBrains Mono Bold).
- **5-LED Strike Hazard Bar (`led5_pos = [-3.0, 60.5]`):**
  - 5 escalating slanted hazard bars (`3.2 mm` wide, heights `1.6 → 5.2 mm`, `+17°` slant) inlaid above the 5-LED window at `6.86 mm` center-to-center pitch (bases at `Y = +66.3 mm`, aligned with the `VH96` underline bar).
- **Patch Panel (`patch_pos = [7.0, -11.0]`):**
  - Outer rounded frame centered at `[2.5, -11.0]` (`44.0 × 30.0 mm` outer / `42.0 × 28.0 mm` inner, `1.0 mm` stroke width — aligned flush with Morse LED & Morse TX).
  - **`TX`** in upper-left corner and **`RX`** in lower-left corner (`JetBrains Mono:style=Bold`, `4.6 mm`).
  - Fanned leader lines (`0.85 mm` wide) expanding exact `2.54 mm` pin pitch (`±6.35 mm`) to `4.3 mm` label spacing (shifted `+1.6 mm` right) for crisp top-row **`0–5`** and bottom-row **`A–F`** pin labels (`4.6 mm` JetBrains Mono Bold).
