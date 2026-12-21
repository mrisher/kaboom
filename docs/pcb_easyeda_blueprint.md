# VH96 All-In-One Grove Carrier PCB Blueprint (EasyEDA Standard)

This blueprint defines a single **98 x 68 mm, 2-layer PCB** that sits flat on the open center-right floor of `bottom_box` (clear of CoreS3 on the left and Bottom OLED in the rear-right) and stays under JLCPCB's **100 x 100 mm ($2 for 5 boards)** pricing tier.

It replaces:
- The ESP32-C6 SuperMini Expansion Board and all Dupont jumpers
- The Grove 6-Port I2C Hub
- The breadboard and all `5V` / `3V3` / `GND` power-bus wires
- All `EXT.IO2` button/LED jumpers
- Any separate `MCP23017` / `PCF8575` patchboard breakout board (unified directly onto this PCB via a through-hole `MCP23017-E/SP` chip!)

---

## 1. Ordering Bare PCBs + Loose Parts in ONE Box (JLCPCB + LCSC Combined Shipping)

Skip Amazon for loose connectors and cables (where small packs cost 10-15 EUR). Because **EasyEDA, JLCPCB, and LCSC are sister companies**, you can bundle your bare PCBs and all loose components (sockets, headers, `MCP23017` chip, caps, and even spare Grove cables) into a **single shipment**:

1. **Use the exact same account login & currency** on EasyEDA, JLCPCB, and LCSC.
2. **Order the bare PCB on JLCPCB first** (from EasyEDA: `Fabrication -> PCB Fabrication File (Gerber) -> Order at JLCPCB`) and complete payment.
3. **Immediately click `Fabrication -> BOM -> Order Parts` in EasyEDA** to push all your schematic parts into an LCSC.com cart (add a few spare `HY2.0-4P` sockets, headers, and any extra `HY2.0-4P` Grove cables or 12-pin F-F Dupont ribbon cables you want at pennies each).
4. **At LCSC checkout**, select **"Combine with open JLCPCB order"** and pick your active PCB order number. LCSC recalculates shipping by combined weight and ships your loose parts in the exact same package as the PCBs.

*(Note: You must place the LCSC order before the PCB finishes fabrication and ships out.)*

---

## 2. Exact Parts to Place in EasyEDA Standard (All LCSC Stock Parts)

Search these exact LCSC part numbers or terms in EasyEDA Standard's **Library** panel:

| Ref | Qty | Component | EasyEDA / LCSC Search | Notes |
|---|---|---|---|---|
| `J1..J15` | 15 | Grove 4-pin Vertical Socket (`HY2.0-4P`) | **`C295747`** *(or Right-Angle `C160404`)* | **Verify Pin 1..4 in 3D View** (see Section 3!) |
| `U_C6_L`, `U_C6_R` | 2 | `1x10P` `2.54 mm` Female Header (ESP32-C6 SuperMini) | **`C2337`** (or `1x10P 2.54mm female`) | Place rows **`15.24 mm` (600 mil = 6 grid squares)** apart |
| `H_EXTIO` | 1 | `2x5P` `2.54 mm` Male Header (M5Stack `EXT.IO2`) | `HDR-TH_10P-P2.54-V-M-R2-C5` | Evens on Row 1, Odds on Row 2 (verify `GND`/`5V` pair!) |
| `U_MCP` | 1 | **`MCP23017-E/SP`** 16-bit I2C Expander (SPDIP-28) | **`C647352`** | Unified `FH206` patchboard scanner (`0x20`, runs at `3V3`) |
| *(Socket)* | 1 | 28-pin Narrow DIP Socket (`7.62 mm` / 300 mil) | `DIP-28 7.62mm socket` on LCSC | Optional in cart so you don't solder directly to `U_MCP` pins |
| `H_PATCH` | 1 | `2x6P` `2.54 mm` Male Header (`FH206` 12-pin ribbon) | `HDR-TH_12P-P2.54-V-M-R2-C6` | Connects directly to underside of `FH206` patchboard via F-F ribbon |
| `H_LED5` | 1 | `1x3P` `2.54 mm` Header (5-LED ZIP Stick direct wire-in) | `1x3P 2.54mm` | Parallel to `J11` (`5V`, `GND`, `G19`) |
| `C_MCP` | 1 | `100 nF` (`0.1 uF`) Ceramic Bypass Cap for `MCP23017` | `100nF 50V radial 2.54mm` | Place right next to `U_MCP` Pin 9 (`VDD`) & Pin 10 (`VSS`) |
| `C1`, `C2` | 2 | `100 uF` `16V` Electrolytic Bulk Decoupling Caps | `CP_Radial_D5.0mm_P2.00mm` | `5V -> GND` and `3V3 -> GND` for clean NeoPixel/haptic power |
| `R1`, `R2` | 2 | Optional I2C pull-up resistor footprints (`4.7 kOhm`) | `R_Axial_DIN0207` | `SDA -> 3V3`, `SCL -> 3V3` (optional; CoreS3 already has pull-ups) |
| `MH1..MH4` | 4 | Corner M3 mounting holes | `Hole` tool (`3.2 mm` diameter) | `5 mm` inset from each corner of the `98 x 68 mm` outline |

---

## 3. Critical 10-Second Grove Orientation Check (Prevent Reversed Sockets!)

On a stock Seeed Grove cable (**Yellow, White, Red, Black**):
- Looking straight into the **cable plug** with the locking latch on **TOP** and wires pointing away from you:
  - **Far Left** = **Yellow** (`SIG1`)
  - **2nd from Left** = **White** (`SIG2`)
  - **3rd from Left** = **Red** (`VCC`)
  - **Far Right** = **Black** (`GND`)

Before ordering your PCB in EasyEDA:
1. Open **View -> 3D View**.
2. Hold a real Grove cable plug up to one `HY2.0-4P` socket on screen with the latch aligned to the socket's latch cutout.
3. Confirm whether **`Pin 1`** on your chosen EasyEDA `HY2.0-4P` footprint lands on the **Yellow** wire or the **Black** wire.
   - All net mappings below use wire color (`Yel`, `Wht`, `Red`, `Blk`) so you map each net to the exact physical pin that touches that wire color.

---

## 4. Complete Netlist (Use Net Labels in EasyEDA Schematic!)

In EasyEDA Schematic, **do not draw long crisscrossing wires**. Drop short wire stubs on every pin and attach these exact **Net Labels** (`N` key). Matching labels connect automatically.

### A. ESP32-C6 SuperMini (20-pin, `15.24 mm` row spacing)

**Side 1 (`U_C6_L`, 10 pins in physical order):**

| Pin # | SuperMini Silkscreen | Net Label |
|---|---|---|
| 1 | `TX` (`GPIO 16`) | `G16_MORSE_CLK` |
| 2 | `RX` (`GPIO 17`) | `G17_MORSE_DAT` |
| 3 | `0` | `G0_ENC_A` |
| 4 | `1` | `G1_ENC_B` |
| 5 | `2` | `G2_CLK` |
| 6 | `3` | `G3_DIO` |
| 7 | `4` | `G4_RING_DCKI` |
| 8 | `5` | `G5_RING_DI` |
| 9 | `6` | `I2C_SDA` |
| 10 | `7` | `I2C_SCL` |

**Side 2 (`U_C6_R`, 10 pins in physical order):**

| Pin # | SuperMini Silkscreen | Net Label |
|---|---|---|
| 1 | `5V` | `5V` |
| 2 | `GND` | `GND` |
| 3 | `3V3` | `3V3` |
| 4 | `20` | `G20_KEYPAD_RX` |
| 5 | `19` | `G19_LED15` |
| 6 | `18` | `G18_REED` |
| 7 | `15` | *(NC - spare)* |
| 8 | `14` | *(NC - Serial1 dummy TX)* |
| 9 | `9` | *(NC - strapping)* |
| 10 | `8` | *(NC - strapping)* |

### B. M5Stack `EXT.IO2` (`H_EXTIO`, `2x5` Male Header)
*(Confirmed evens on Row 1; glance at your `EXT.IO2` silkscreen once to confirm which of the first pair is `GND` vs `5V` before routing!)*

- **Row 1 (Evens):** `GND` *(verify)*, `IO0_SIM_R_BTN`, `IO2_SIM_Y_BTN`, `IO4_SIM_B_BTN`, `IO6_MORSE_BTN`
- **Row 2 (Odds):** `5V` *(verify)*, `IO1_SIM_R_LED`, `IO3_SIM_Y_LED`, `IO5_SIM_B_LED`, `IO7_MORSE_RGB`
- Connect `EXT.IO2`'s Grove socket to **`J4`** with a short 4-pin Grove cable.

### C. Unified `MCP23017-E/SP` Patchboard Expander (`U_MCP`, LCSC `C647352`, I2C `0x20`)

| Chip Pin # | Pin Name | Net Label | Purpose |
|---|---|---|---|
| 1..6 | `GPB0..GPB5` | `PATCH_RX0 .. PATCH_RX5` | `FH206` RX row (`A..F`) |
| 7..8 | `GPB6..GPB7` | *(NC)* | Spare |
| **9** | **`VDD`** | **`3V3`** | Safe 3.3V I2C logic + `100 nF` cap `C_MCP` to `GND` |
| **10** | **`VSS`** | **`GND`** | Ground |
| 11 | `NC` | *(NC)* | Not connected |
| **12** | **`SCL`** | **`I2C_SCL`** | Port A I2C Clock |
| **13** | **`SDA`** | **`I2C_SDA`** | Port A I2C Data |
| 14 | `NC` | *(NC)* | Not connected |
| **15, 16, 17** | **`A0, A1, A2`** | **`GND`** | Sets I2C address to **`0x20`** |
| **18** | **`~RESET`** | **`3V3`** | **MUST tie to `3V3`** (active-LOW reset; never float!) |
| 19, 20 | `INTB, INTA` | *(NC)* | Not used |
| 21..26 | `GPA0..GPA5` | `PATCH_TX0 .. PATCH_TX5` | `FH206` TX row (`0..5`) |
| 27..28 | `GPA6..GPA7` | *(NC)* | Spare |

**`H_PATCH` (`2x6P` Male Header -> 12-wire F-F Dupont ribbon to `FH206` underside):**
- **Row 1 (6 pins):** `PATCH_TX0`, `PATCH_TX1`, `PATCH_TX2`, `PATCH_TX3`, `PATCH_TX4`, `PATCH_TX5`
- **Row 2 (6 pins):** `PATCH_RX0`, `PATCH_RX1`, `PATCH_RX2`, `PATCH_RX3`, `PATCH_RX4`, `PATCH_RX5`

### D. All 15 Grove Sockets (`J1..J15`)

| Socket | Module | Yellow Pin | White Pin | Red Pin | Black Pin |
|---|---|---|---|---|---|
| **J1** | **CoreS3 Port A IN** | `I2C_SCL` | `I2C_SDA` | `5V` | `GND` |
| **J2** | **Bottom OLED (`0x3C`)** | `I2C_SCL` | `I2C_SDA` | `5V` | `GND` |
| **J3** | **Haptic LRA (`0x5A`)** | `I2C_SCL` | `I2C_SDA` | `5V` | `GND` |
| **J4** | **`EXT.IO2` I2C (`0x45`)** | `I2C_SCL` | `I2C_SDA` | `5V` | `GND` |
| **J5** | **Rotary Encoder** | `G0_ENC_A` | `G1_ENC_B` | `3V3` | `GND` |
| **J6** | **4-Digit Clock** | `G2_CLK` | `G3_DIO` | `3V3` | `GND` |
| **J7** | **24-LED Ring** *(confirm Yel/Wht)* | `G4_RING_DCKI` | `G5_RING_DI` | `3V3` | `GND` |
| **J8** | **Morse 8 mm RGB (`IN`)** | `G16_MORSE_CLK` | `G17_MORSE_DAT` | `3V3` | `GND` |
| **J9** | **Magnetic Reed Switch** | `G18_REED` | *(NC)* | **`GND`** *(NO 5V!)* | *(NC)* |
| **J10** | **12-Key Touch Keypad** *(verified Yel)* | `G20_KEYPAD_RX` | *(NC)* | `3V3` | `GND` |
| **J11** | **10-LED / 5+10 Chain** | `G19_LED15` | *(NC)* | `5V` | `GND` |
| **J12** | **Simon RED Button** | `IO1_SIM_R_LED` | `IO0_SIM_R_BTN` | `5V` | `GND` |
| **J13** | **Simon YELLOW Button** | `IO3_SIM_Y_LED` | `IO2_SIM_Y_BTN` | `5V` | `GND` |
| **J14** | **Simon BLUE Button** | `IO5_SIM_B_LED` | `IO4_SIM_B_BTN` | `5V` | `GND` |
| **J15** | **Morse TX Keycap** | `IO7_MORSE_RGB` | `IO6_MORSE_BTN` | `5V` | `GND` |

*(Plus `H_LED5` 3-pin header wired in parallel to `J11`: `5V`, `GND`, `G19_LED15` so your 5-LED ZIP Stick solder pads connect directly without a Grove adapter.)*

---

## 5. Step-by-Step EasyEDA Standard Build Checklist

1. **Create Project:** Go to `easyeda.com` -> **EasyEDA Standard Edition** -> `File -> New -> Project` -> name it `VH96_Carrier`.
2. **Draw Schematic:**
   - Place `U_C6_L`, `U_C6_R`, `H_EXTIO`, `U_MCP` (`C647352`), `H_PATCH`, `H_LED5`, `J1..J15`, `C_MCP`, `C1/C2`, `R1/R2`.
   - Attach the Net Labels from Section 4 (`N` key). Double-check `U_MCP` Pin 18 (`~RESET`) is tied to `3V3` and Pins 15-17 (`A0..A2`) are tied to `GND`.
   - Add clear **TopSilkLayer** text next to every socket (`PORT A`, `OLED`, `HAPTIC`, `EXTIO`, `ENC`, `CLK`, `RING`, `MORSE`, `REED`, `KEYPAD`, `LED15`, `SIM_R`, `SIM_Y`, `SIM_B`, `TX_KEY`, `FH206 TX/RX`).
3. **Convert to PCB:** Click `Design -> Convert Schematic to PCB`.
   - Set **BoardOutline** layer (`Purple`) to a **`98 x 68 mm`** rectangle (set grid to `2.54 mm` while placing the C6 headers so `U_C6_L` and `U_C6_R` snap to **exactly 6 grid squares = `15.24 mm`** apart!).
   - Place `J1..J15` around the perimeter facing outward so cables never cross over the ESP32-C6.
   - Leave the ESP32-C6's **USB-C port facing an open edge** of the PCB so you can plug in USB-C anytime for firmware updates.
4. **Pour Ground Plane & Route Power:**
   - Select **BottomLayer (`Blue`)** -> click **Copper Area (`E`)** -> set Net = **`GND`** -> draw a rectangle around the whole board. Every `GND` pin connects automatically!
   - Open `Tools -> Design Rule` -> set trace width for **`5V` and `3V3` to `0.6 mm` (24 mil)**, and signals to **`0.25 mm` (10 mil)**.
   - Click **Route -> Auto Route** (finishes in seconds for a 2-layer carrier board).
   - Press **`Shift+B`** to rebuild the `GND` copper pour after routing.
5. **Final Checks & Combined JLCPCB + LCSC Order:**
   - Click `Design -> Check DRC` (verify **0 errors**).
   - Open `View -> 3D View` and verify:
     1. Every `HY2.0-4P` socket latch orientation matches `Yel / Wht / Red / Blk`.
     2. ESP32-C6 USB-C port is unobstructed and header spacing is `15.24 mm`.
     3. Silkscreen labels are readable and clear of solder pads.
   - Order bare PCBs via `Fabrication -> PCB Fabrication File (Gerber) -> Order at JLCPCB`, then immediately push your BOM to LCSC (`Fabrication -> BOM -> Order Parts`) and select **"Combine with open JLCPCB order"** at LCSC checkout!
