// ============================================================================
// Bomb Defusal Prop Enclosure — M5Stack CoreS3 + Grove Ecosystem
// Verified against GoTronic Order n°000696398 BOM
// Multi-color PLA ready for Bambu Lab X2D (face-down faceplate + inlays)
// ============================================================================

/* [Render Mode] */
// Choose what to render/export
part = "assembly"; // [assembly, faceplate_multicolor, top_faceplate, faceplate_inlays, faceplate_print_base, faceplate_print_inlay, bottom_box, lid, lid_print, rotary_knob, knob_and_pins, diffuser_inserts, 2d_fit_check, logo_test_preview, logo_test_base, logo_test_inlay, font_test_preview, font_test_base, font_test_inlay, mini_font_base, mini_font_inlay]
// Show floating part names & ghost modules in F5 Preview (never exported to STL)
show_annotations = true;
// Lid mechanism: "hinged_m3" (3D-printed rear knuckles + 2x M3x30 screws) or "lift_off" (removable cover)
lid_style = "hinged_m3"; // [hinged_m3, lift_off]
// Lid preview opening angle in assembly mode (degrees: 0 = closed, 105 = open)
lid_open_angle = 105; // [0:5:135]
// Include optional category titles (off by default — only functional dial & patch indicators)
include_module_labels = false;

/* [Enclosure Dimensions (mm)] */
box_w = 236;
box_d = 172;
box_h = 50;
wall_t = 4.0;            // Outer wall thickness (supports 2.0 mm stepped lid rim)
floor_t = 3.0;           // Bottom floor thickness (recesses bottom OLED)
plate_t = 3.0;           // Faceplate thickness
corner_r = 8.0;
tol = 0.25;              // Printer fit tolerance

/* [Lid & Reed Switch Settings (mm)] */
lid_inner_h = 26.0;      // Internal clearance above faceplate (clears knob, keycap & jumpers)
lid_wall_t = 3.0;        // Lid shell thickness
lid_step_h = 4.5;        // Stepped perimeter lip overlap height
lid_tol = 0.30;          // Slip-fit radial clearance for lid skirt
magnet_d = 8.2;          // Lid magnet pocket diameter (fits Ø8x3 mm neodymium disc)
magnet_h = 3.2;          // Lid magnet pocket depth
catch_mag_d = 6.2;       // Optional front closure magnets (fits Ø6x3 mm discs)
catch_mag_h = 3.2;
hinge_pin_d = 3.3;       // Through-hole for M3x30 hinge bolt (or 1.75 mm filament pin)
hinge_x_offset = 65;     // Rear hinge X positions (±)

/* [Multi-Color PLA Inlay Settings (mm)] */
inlay_depth = 0.6;       // 3 layers at 0.20 mm layer height (print faceplate face-down)
inlay_font = "JetBrains Mono:style=Bold";
inlay_font_xb = "Genos ExtraBold:style=ExtraBold";
logo_font  = "Genos:style=Bold";

/* [Module X,Y Positions from Center (mm)] */
// --- STRICT 3-COLUMN SWISS GRID ---
// Column 1 (left-aligned at X = -92.0 mm): VH96 Logo -> 4-Digit Clock -> CoreS3 -> Safe Dial
logo_pos      = [-92.0,  72.5]; // Upper-left: VH96 Genos Bold badge (halign="left" at X = -92.0)
clock_pos     = [-66.0,  56.8]; // Below logo: 4-digit MM:SS display (104030003, centered on CoreS3)
cores3_pos    = [-66.0,  13.0]; // Mid-left: M5Stack CoreS3 (52x52 window: X=-92..-40, top=+39.0)
dial_pos      = [-66.0, -49.0]; // Bottom-left: Encoder (111020001) + Ø45mm 24-LED Ring (104030013)

// Top instrument rail (Column 2 left = -19.5 mm -> Column 3 right = +99.0 mm)
// Y = 60.5 aligns chevron bases (+66.3 mm) level with the VH96 underline bar (+66.15..+67.25 mm)
led5_pos      = [ -3.0,  60.5]; // 5-LED Kitronik ZIP Stick (35129: 33.0 mm window, left = -19.5)
ledstick_pos  = [ 60.75, 60.5]; // 10-LED Grove Stick (104020131: 76.5 mm window, right = +99.0)

// Horizontal Simon R/Y/B Buttons (top = +39.0 flush with CoreS3; left = -19.5, right = +99.0)
btn_red_pos   = [-12.8,  32.3]; // Simon Red LED button (111020044, 40x20 horizontal PCB)
btn_yel_pos   = [ 39.75, 32.3]; // Simon Yellow LED button (111020045, 40x20 horizontal PCB)
btn_blu_pos   = [ 92.3,  32.3]; // Simon Blue LED button (111020046, 40x20 horizontal PCB)

// Column 2: FH206 Patch Panel (frame X=-19.5..+24.5, top=+4.0) -> Morse LED (left=-19.5) & TX (right=+24.5)
patch_pos     = [  7.0, -11.0]; // Single FH206 2x6 dual-row female header (15.7x5.4 mm)
morse_led_pos = [-15.3, -46.0]; // 8mm Chainable RGB LED V2.0 (104020048, 20x40 mm vertical PCB!)
morse_btn_pos = [ 15.2, -46.0]; // Grove Mech Keycap TX (111020049, 20x20 mm PCB)

// Underside Haptic Motor (Grove DRV2605L 105020011, verified 42x24 mm PCB in open central bay)
haptic_pos    = [-12.5,   8.2];

// Column 3: 12-Key Capacitive Touch Keypad (101020636, 58x79 mm PCB; X=+45..+99, top=+4.0 flush w/ Patch!)
keypad_pos    = [ 72.0, -33.5];

// Bottom ("Back") Plate Corner OLED Position (104020249, 0.96" I2C OLED)
bottom_oled_pos = [68, 56]; // Rear-right corner of bottom plate, clear of corner foot & M3 boss

// Front-Center Reed Switch Position (101020038, 20x20 mm PCB inside front rim)
reed_x = 0;

$fn = 64;

// Derived geometry
rim_step_w = wall_t / 2;                    // 2.0 mm stepped rabbet width
plate_w = box_w - wall_t - 0.6;             // Sits inside stepped rim so lid glides cleanly
plate_d = box_d - wall_t - 0.6;
plate_r = corner_r - wall_t/2 - 0.3;
boss_x = box_w/2 - 8.5;
boss_y = box_d/2 - 8.5;
hinge_y = box_d/2 + 5.0;                    // Rear hinge axis Y (outside rear wall)
hinge_z = box_h - lid_step_h;               // Rear hinge axis Z (exact exterior seam line)
catch_mag_x = 32;                           // Front closure magnet lugs (±X, clear of reed & keypad)

// ============================================================================
// --- HELPER MODULES ---
// ============================================================================
module rounded_rect(w, d, h, r) {
    r_clamped = max(0.5, min(r, min(w, d)/2 - 0.1));
    hull() {
        for (sx = [-1, 1], sy = [-1, 1]) {
            translate([sx * (w/2 - r_clamped), sy * (d/2 - r_clamped), 0])
                cylinder(h = h, r = r_clamped);
        }
    }
}

module single_standoff(h = 6, od = 5.0, id = 1.9) {
    difference() {
        cylinder(h = h, d = od);
        translate([0, 0, -0.1]) cylinder(h = h + 0.2, d = id);
    }
}

module grove_standoffs(pitch_x, pitch_y, h = 6) {
    for (sx = [-1, 1], sy = [-1, 1]) {
        if (!((pitch_x == 0 && sx == 1) || (pitch_y == 0 && sy == 1))) {
            translate([sx * pitch_x/2, sy * pitch_y/2, -h])
                single_standoff(h);
        }
    }
}

module rect_cradle(inner_w, inner_d, wall = 2.0, h = 5.0, notch_side = "none", notch_w = 12) {
    difference() {
        translate([0, 0, -h/2])
            cube([inner_w + wall*2, inner_d + wall*2, h], center = true);
        translate([0, 0, -h/2])
            cube([inner_w, inner_d, h + 0.4], center = true);
        if (notch_side == "bottom") {
            translate([0, -(inner_d/2 + wall/2), -h/2])
                cube([notch_w, wall + 0.8, h + 0.4], center = true);
        } else if (notch_side == "top") {
            translate([0, (inner_d/2 + wall/2), -h/2])
                cube([notch_w, wall + 0.8, h + 0.4], center = true);
        } else if (notch_side == "left") {
            translate([-(inner_w/2 + wall/2), 0, -h/2])
                cube([wall + 0.8, notch_w, h + 0.4], center = true);
        } else if (notch_side == "right") {
            translate([(inner_w/2 + wall/2), 0, -h/2])
                cube([wall + 0.8, notch_w, h + 0.4], center = true);
        } else if (notch_side == "both_x") {
            translate([-(inner_w/2 + wall/2), 0, -h/2])
                cube([wall + 0.8, notch_w, h + 0.4], center = true);
            translate([(inner_w/2 + wall/2), 0, -h/2])
                cube([wall + 0.8, notch_w, h + 0.4], center = true);
        }
    }
}

module line_2d(p1, p2, w = 0.9) {
    hull() {
        translate(p1) circle(d = w);
        translate(p2) circle(d = w);
    }
}

// ============================================================================
// --- 2D MULTI-COLOR FACEPLATE INDICATORS (Dial Scale, Patch Labels, Titles) ---
// ============================================================================
module dial_indicators_2d() {
    translate(dial_pos) {
        // 24 radial tick marks aligned to 24 LEDs (0 = 12 o'clock, clockwise)
        for (i = [1 : 23]) {
            ang = 90 - i * 15; // 12 o'clock = 90°, clockwise
            is_major = (i % 3 == 0);
            r_in  = 23.0;
            r_out = is_major ? 26.6 : 25.0;
            tick_w = is_major ? 1.15 : 0.85;
            rotate([0, 0, ang])
                translate([(r_in + r_out)/2, 0])
                    square([r_out - r_in, tick_w], center = true);
        }

        // Bold 12 o'clock index pointer triangle (replaces tick 0 for crisp alignment)
        translate([0, 23.0])
            polygon([[-2.0, 3.8], [2.0, 3.8], [0, 0]]);

        // Major dial numbers (0, 3, 6, 9, 12, 15, 18, 21) at R = 30.4 mm (JetBrains Mono Bold)
        for (i = [0 : 3 : 21]) {
            ang = 90 - i * 15;
            r_txt = 30.4;
            translate([r_txt * cos(ang), r_txt * sin(ang)])
                text(str(i), size = 4.6, halign = "center", valign = "center", font = inlay_font);
        }
    }
}

module patch_indicators_2d() {
    translate(patch_pos) {
        // Outer framing box around FH206 patch panel (inner span 41.0 x 27.0 mm, flush with Morse LED/TX)
        translate([-4.5, 0])
            difference() {
                offset(r = 1.5) square([41.0, 27.0], center = true);
                offset(r = 0.5) square([41.0, 27.0], center = true);
            }

        // Fanned pin leaders + crisp 4.6 mm JetBrains Mono Bold labels
        // Top Row (TX): 0..5, Bottom Row (RX): A..F
        // FH206 pins are 2.54 mm pitch -> x = -6.35 .. +6.35
        // Labels shifted +1.6 mm right (pitch 4.3 mm -> x = -9.15 .. +12.35) to give TX/RX generous breathing room
        rx_labels = ["A", "B", "C", "D", "E", "F"];
        for (col = [0 : 5]) {
            pin_x = (col - 2.5) * 2.54;
            lbl_x = 1.6 + (col - 2.5) * 4.3;

            // Top Row (TX) leader tick + column digit 0..5
            line_2d([pin_x, 3.8], [lbl_x, 6.8], w = 0.85);
            translate([lbl_x, 10.3])
                text(str(col), size = 4.6, halign = "center", valign = "center", font = inlay_font);

            // Bottom Row (RX) leader tick + column letter A..F
            line_2d([pin_x, -3.8], [lbl_x, -6.8], w = 0.85);
            translate([lbl_x, -10.3])
                text(rx_labels[col], size = 4.6, halign = "center", valign = "center", font = inlay_font);
        }

        // "TX" in upper-left corner and "RX" in lower-left corner (JetBrains Mono Bold 4.6 mm)
        translate([-19.2, 10.3])
            text("TX", size = 4.6, halign = "center", valign = "center", font = inlay_font, spacing = 1.06);
        translate([-19.2, -10.3])
            text("RX", size = 4.6, halign = "center", valign = "center", font = inlay_font, spacing = 1.06);
    }
}

module led5_indicators_2d() {
    // 5 escalating slanted hazard bars above 5-LED Strike Counter (exact Kitronik 6.86 mm LED pitch!)
    translate(led5_pos) {
        for (i = [0 : 4]) {
            gx = (i - 2) * 6.86;
            bh = 1.6 + i * 0.9; // 1.6, 2.5, 3.4, 4.3, 5.2 mm
            bw = 3.2;
            skew = 0.30;        // Slanted hazard angle
            translate([gx, 5.8])
                polygon([
                    [-bw/2,              0],
                    [ bw/2,              0],
                    [ bw/2 + bh * skew,  bh],
                    [-bw/2 + bh * skew,  bh]
                ]);
        }
    }
}

module module_labels_2d() {
    // 10-LED Stick split labels: LEDs 0-2 = STRIKES (left 30%), LEDs 3-9 = LEVEL (right 70%)
    translate(ledstick_pos) {
        // Vertical split marker between LED 2 and LED 3 (at x = -36 + 3*7.2 = -14.4)
        translate([-14.4, 7.6]) square([1.0, 4.2], center = true);
        translate([-26.5, 8.2])
            text("STRIKES", size = 3.2, halign = "center", valign = "center", font = inlay_font);
        translate([11.0, 8.2])
            text("LEVEL", size = 3.2, halign = "center", valign = "center", font = inlay_font);
    }

    // Simon R / Y / B button labels
    translate([btn_red_pos[0], btn_red_pos[1] + 11.2])
        text("R", size = 3.6, halign = "center", valign = "center", font = inlay_font);
    translate([btn_yel_pos[0], btn_yel_pos[1] + 11.2])
        text("Y", size = 3.6, halign = "center", valign = "center", font = inlay_font);
    translate([btn_blu_pos[0], btn_blu_pos[1] + 11.2])
        text("B", size = 3.6, halign = "center", valign = "center", font = inlay_font);
    translate([btn_yel_pos[0], btn_yel_pos[1] - 11.5])
        text("SIMON", size = 3.4, halign = "center", valign = "center", font = inlay_font);

    // Morse code section labels
    translate([(morse_led_pos[0] + morse_btn_pos[0])/2, morse_led_pos[1] + 13.5])
        text("MORSE", size = 3.5, halign = "center", valign = "center", font = inlay_font);
    translate([morse_led_pos[0], morse_led_pos[1] - 11.5])
        text("RX", size = 3.2, halign = "center", valign = "center", font = inlay_font);
    translate([morse_btn_pos[0], morse_btn_pos[1] - 13.2])
        text("TX", size = 3.2, halign = "center", valign = "center", font = inlay_font);

    // Timer label above 4-digit clock
    translate([clock_pos[0], clock_pos[1] + 10.5])
        text("TIMER", size = 3.2, halign = "center", valign = "center", font = inlay_font);
}

module vh96_logo_2d() {
    // Sleek "VH96" Google Font (Genos Bold) nameplate left-aligned with CoreS3 & Clock (X = -92.0)
    translate(logo_pos) {
        translate([0, 1.0])
            text("VH96", size = 11.5, halign = "left", valign = "center", font = logo_font, spacing = 1.06);
        // Clean 1.1 mm accent rule below text (aligned left at X = -92.0, Y = +66.7)
        translate([16.5, -5.8])
            square([33.0, 1.1], center = true);
    }
}

module all_inlays_2d() {
    vh96_logo_2d();
    dial_indicators_2d();
    patch_indicators_2d();
    led5_indicators_2d();
    if (include_module_labels) {
        module_labels_2d();
    }
}

// ============================================================================
// --- COMPACT DUAL-COLOR TEST COUPON (54x24x2.0 mm, pre-flipped face-down!) ---
// Drop both STLs (or the bundled .3mf) into Bambu Studio to test both the
// VH96 Genos logo and the smallest 3.1 mm Menlo patch labels in ~8 minutes.
// ============================================================================
module logo_test_inlays_2d() {
    // Mirrored in X so Z = 0 sits flush face-down on the textured PEI build plate!
    mirror([1, 0]) {
        translate([0, 3.6])
            text("VH96", size = 11.5, halign = "center", valign = "center", font = logo_font, spacing = 1.06);
        translate([0, -3.2])
            square([33.0, 1.1], center = true);
        // Fine-text stress test matching the exact 4.0-4.2 mm Genos patchboard labels
        translate([-11.5, -7.6])
            text("0xA", size = 4.0, halign = "center", valign = "center", font = inlay_font);
        for (i = [0 : 2]) {
            translate([1.5 + i * 4.6, -7.6])
                text(str(i + 1), size = 4.2, halign = "center", valign = "center", font = inlay_font);
        }
    }
}

module logo_test_base() {
    difference() {
        rounded_rect(54.0, 24.0, 2.0, 3.0);
        translate([0, 0, -0.05])
            linear_extrude(height = inlay_depth + 0.05)
                logo_test_inlays_2d();
    }
}

module logo_test_inlay() {
    linear_extrude(height = inlay_depth)
        logo_test_inlays_2d();
}

// ============================================================================
// --- 6-ROW SMALL-FONT CALIBRATION SWATCH (76x68x2.0 mm, pre-flipped!) ---
// Compares 6 variations of "0xA / 0xB / 1 2 3" side-by-side in one ~12 min
// dual-color Bambu test print so you can pick the sharpest 0.4 mm nozzle font!
//   Row 1: Genos Bold 4.2 mm, wide spacing (1.28)
//   Row 2: Genos Bold 5.0 mm, spacing 1.18
//   Row 3: Genos ExtraBold 4.6 mm, spacing 1.22
//   Row 4: Genos Bold 4.5 mm + 0.12 mm stroke thickening, spacing 1.28
//   Row 5: Genos Bold 4.6 mm, ALL-CAPS "0XA" / "0XB" (no tiny lowercase x)
//   Row 6: Menlo Bold 4.0 mm, spacing 1.12 (wide-aperture monospace baseline)
// ============================================================================
module font_test_inlays_2d() {
    row_ys = [25, 15, 5, -5, -15, -25];

    // Mirrored in X so Z = 0 sits flush face-down on textured PEI build plate!
    mirror([1, 0]) {
        // Row index numbers 1..6 on the left edge (big 5.2 mm Genos Bold)
        for (i = [0 : 5]) {
            translate([-32.5, row_ys[i]])
                text(str(i + 1), size = 5.2, halign = "center", valign = "center", font = logo_font);
        }

        // Row 1: Genos Bold 4.2 mm, wide kerning (spacing = 1.28)
        translate([-16, row_ys[0]])
            text("0xA  0xB", size = 4.2, halign = "left", valign = "center", font = inlay_font, spacing = 1.28);
        translate([18, row_ys[0]])
            text("1 2 3", size = 4.2, halign = "left", valign = "center", font = inlay_font, spacing = 1.15);

        // Row 2: Genos Bold 5.0 mm, spacing 1.18
        translate([-16, row_ys[1]])
            text("0xA  0xB", size = 5.0, halign = "left", valign = "center", font = inlay_font, spacing = 1.18);
        translate([18, row_ys[1]])
            text("1 2 3", size = 5.0, halign = "left", valign = "center", font = inlay_font, spacing = 1.10);

        // Row 3: Genos ExtraBold 4.6 mm, spacing 1.22
        translate([-16, row_ys[2]])
            text("0xA  0xB", size = 4.6, halign = "left", valign = "center", font = inlay_font_xb, spacing = 1.22);
        translate([18, row_ys[2]])
            text("1 2 3", size = 4.6, halign = "left", valign = "center", font = inlay_font_xb, spacing = 1.12);

        // Row 4: Genos Bold 4.5 mm + 0.12 mm stroke thickening, wide spacing 1.28
        offset(delta = 0.12) {
            translate([-16, row_ys[3]])
                text("0xA  0xB", size = 4.5, halign = "left", valign = "center", font = inlay_font, spacing = 1.28);
            translate([18, row_ys[3]])
                text("1 2 3", size = 4.5, halign = "left", valign = "center", font = inlay_font, spacing = 1.18);
        }

        // Row 5: Genos Bold 4.6 mm, ALL-CAPS "0XA  0XB" (eliminates cramped lowercase x)
        translate([-16, row_ys[4]])
            text("0XA  0XB", size = 4.6, halign = "left", valign = "center", font = inlay_font, spacing = 1.18);
        translate([18, row_ys[4]])
            text("1 2 3", size = 4.6, halign = "left", valign = "center", font = inlay_font, spacing = 1.12);

        // Row 6: Menlo Bold 4.0 mm (wide-aperture monospace baseline)
        translate([-16, row_ys[5]])
            text("0xA  0xB", size = 4.0, halign = "left", valign = "center", font = "Menlo:style=Bold", spacing = 1.12);
        translate([18, row_ys[5]])
            text("1 2 3", size = 4.0, halign = "left", valign = "center", font = "Menlo:style=Bold", spacing = 1.05);
    }
}

module font_test_base() {
    difference() {
        rounded_rect(78.0, 66.0, 2.0, 3.5);
        translate([0, 0, -0.05])
            linear_extrude(height = inlay_depth + 0.05)
                font_test_inlays_2d();
    }
}

module font_test_inlay() {
    linear_extrude(height = inlay_depth)
        font_test_inlays_2d();
}

// ============================================================================
// --- QUICK 3-ROW PLA-BASIC MINI SWATCH (78x38x1.6 mm, ~5-min face-down!) ---
// Optimized for 0.4 mm nozzle + Arachne + PLA Basic (open counters, >=4.6 mm):
//   Row 1: Chakra Petch Bold 4.6 mm, spacing 1.12 (chamfered sci-fi, fits frame)
//   Row 2: JetBrains Mono Bold (700) 4.6 mm, spacing 1.08 (lighter than ExtraBold)
//   Row 3: Space Mono Bold (700) 4.6 mm, spacing 1.06 (militaristic, open 0)
// ============================================================================
module mini_font_inlays_2d() {
    row_ys = [10.5, 0, -10.5];
    mirror([1, 0]) {
        for (i = [0 : 2]) {
            translate([-32.5, row_ys[i]])
                text(str(i + 1), size = 5.0, halign = "center", valign = "center", font = logo_font);
        }
        // Row 1: Chakra Petch Bold 4.6 mm (chamfered corners matching VH96 logo)
        translate([-21, row_ys[0]])
            text("0xA  0xB", size = 4.6, halign = "left", valign = "center", font = "Chakra Petch:style=Bold", spacing = 1.12);
        translate([13.5, row_ys[0]])
            text("1 2 3", size = 4.6, halign = "left", valign = "center", font = "Chakra Petch:style=Bold", spacing = 1.08);

        // Row 2: JetBrains Mono Bold (700) 4.6 mm (open counters vs ExtraBold)
        translate([-21, row_ys[1]])
            text("0xA  0xB", size = 4.6, halign = "left", valign = "center", font = "JetBrains Mono:style=Bold", spacing = 1.08);
        translate([13.5, row_ys[1]])
            text("1 2 3", size = 4.6, halign = "left", valign = "center", font = "JetBrains Mono:style=Bold", spacing = 1.05);

        // Row 3: Space Mono Bold (700) 4.6 mm (militaristic retro-tech mono)
        translate([-21, row_ys[2]])
            text("0xA  0xB", size = 4.6, halign = "left", valign = "center", font = "Space Mono:style=Bold", spacing = 1.06);
        translate([13.5, row_ys[2]])
            text("1 2 3", size = 4.6, halign = "left", valign = "center", font = "Space Mono:style=Bold", spacing = 1.04);
    }
}

module mini_font_base() {
    difference() {
        rounded_rect(78.0, 38.0, 1.6, 3.0);
        translate([0, 0, -0.05])
            linear_extrude(height = inlay_depth + 0.05)
                mini_font_inlays_2d();
    }
}

module mini_font_inlay() {
    linear_extrude(height = inlay_depth)
        mini_font_inlays_2d();
}

// Exportable companion STL for Bambu Studio multi-color assembly
module faceplate_inlays() {
    translate([0, 0, plate_t - inlay_depth])
        linear_extrude(height = inlay_depth)
            all_inlays_2d();
}

// ============================================================================
// --- TOP FACEPLATE CUTOUTS & ASSEMBLY ---
// ============================================================================
module faceplate_cutouts() {
    // 1. M5Stack CoreS3 (52x52 window exposes touch + top LTR-553 light sensor)
    translate(cores3_pos) {
        cube([52.0 + tol, 52.0 + tol, plate_t * 3], center = true);
    }

    // 2. 4-Digit Clock (104030003)
    translate(clock_pos)
        cube([30.4 + tol, 14.4 + tol, plate_t * 3], center = true);

    // 3a. 5-LED RGB Strip (Kitronik 35129: 34.3x10.2 mm PCB, 6.86 mm LED pitch -> 33.0x8.6 mm window)
    translate(led5_pos)
        cube([33.0 + tol, 8.6 + tol, plate_t * 3], center = true);

    // 3b. 10-LED RGB Stick (104020131: 80x10 mm PCB, 8.0 mm LED pitch -> 76.5x8.6 mm window)
    translate(ledstick_pos)
        cube([76.5 + tol, 8.6 + tol, plate_t * 3], center = true);

    // 4. Single FH206 Dual-Row 2x6 Female Header (15.7 x 5.4 mm body)
    translate(patch_pos)
        cube([15.8 + tol, 5.5 + tol, plate_t * 3], center = true);

    // 5. Rotary Encoder (111020001) + Ø45mm 24-LED Circular Ring (104030013)
    translate(dial_pos) {
        // Center Ø7.4 mm shaft hole
        cylinder(h = plate_t * 3, d = 7.4 + tol, center = true);
        // Underside counterbore (thins center hub to 2.0 mm so M7 encoder nut threads cleanly)
        translate([0, 0, -plate_t/2 + 0.5])
            cylinder(h = 1.2, d = 14.5, center = true);
        // 24 individual radial LED aperture slots (R = 16.5..21.5 mm, every 15°)
        // Bridges between slots keep central encoder hub solid & isolate each LED
        for (i = [0 : 23]) {
            ang = 90 - i * 15;
            rotate([0, 0, ang])
                hull() {
                    translate([17.3, 0, 0]) cylinder(h = plate_t * 3, d = 2.6, center = true);
                    translate([20.7, 0, 0]) cylinder(h = plate_t * 3, d = 2.6, center = true);
                }
        }
    }

    // 6. 3x Horizontal Simon LED Buttons (111020044/45/46, 13.4x13.4 mm square caps)
    for (b = [btn_red_pos, btn_yel_pos, btn_blu_pos]) {
        translate(b)
            cube([13.4 + tol, 13.4 + tol, plate_t * 3], center = true);
    }

    // 7. Morse 8mm RGB LED (104020048)
    translate(morse_led_pos)
        cylinder(h = plate_t * 3, d = 8.4 + tol, center = true);

    // 8. Morse TX Grove Mech Keycap (111020049, ~18 mm Cherry-MX keycap)
    translate(morse_btn_pos)
        cube([18.6 + tol, 18.6 + tol, plate_t * 3], center = true);

    // 9. 12-Key Capacitive Touch Keypad (101020636, 58x79 mm PCB -> 54x75 mm window)
    translate(keypad_pos)
        cube([54.0 + tol, 75.0 + tol, plate_t * 3], center = true);

    // 10. 4x Corner True 90° M3 Countersunk Mounting Holes (ISO 10642 / DIN 965 M3x12 flathead)
    // 45° cone prints 100% support-free face-down and seats black M3 flatheads dead flush!
    for (sx = [-1, 1], sy = [-1, 1]) {
        translate([sx * boss_x, sy * boss_y, 0]) {
            cylinder(h = plate_t * 3, d = 3.3, center = true);
            translate([0, 0, plate_t/2 - 1.55])
                cylinder(h = 1.65, d1 = 3.3, d2 = 6.6);
        }
    }
}

module top_faceplate() {
    difference() {
        union() {
            // Main plate (100% flat top face at z = plate_t for face-down Bambu printing)
            rounded_rect(plate_w, plate_d, plate_t, plate_r);

            // CoreS3 underside retention cradle (54.6x54.6 mm inner cavity)
            translate([cores3_pos[0], cores3_pos[1], 0])
                rect_cradle(54.6 + tol, 54.6 + tol, wall = 2.0, h = 6.0, notch_side = "bottom", notch_w = 24);

            // 4-Digit Clock retention cradle (104030003: verified 42x24 mm PCB, no corner screw holes)
            translate([clock_pos[0], clock_pos[1], 0])
                rect_cradle(42.4 + tol, 24.4 + tol, wall = 1.6, h = 5.0, notch_side = "right", notch_w = 14);

            // 5-LED Strip underside retention cradle (Kitronik 35129, 34.3x10.2 mm PCB, open ends for DIN/DOUT wires)
            translate([led5_pos[0], led5_pos[1], 0])
                rect_cradle(34.6 + tol, 10.4 + tol, wall = 1.8, h = 4.0, notch_side = "both_x", notch_w = 8);

            // 10-LED Stick underside retention cradle (104020131: 80x10 mm PCB + connector -> 82.4x10.4 mm)
            translate([ledstick_pos[0], ledstick_pos[1], 0])
                rect_cradle(82.4 + tol, 10.4 + tol, wall = 1.8, h = 4.0, notch_side = "left", notch_w = 8);

            // Simon 3x LED Buttons: horizontal 40x20 mm PCBs (20 mm X-pitch standoffs; leaves wide central bay)
            for (b = [btn_red_pos, btn_yel_pos, btn_blu_pos]) {
                translate([b[0], b[1], 0]) {
                    grove_standoffs(20, 0, 6);
                }
            }

            // 24-LED Circular Ring (Ø45 mm PCB) concentric underside cradle with cable exit gap
            translate([dial_pos[0], dial_pos[1], 0]) {
                difference() {
                    translate([0, 0, -5.0]) cylinder(h = 5.0, d = 49.6 + tol);
                    translate([0, 0, -5.2]) cylinder(h = 5.4, d = 45.4 + tol);
                    // Cable exit slot toward right (+X)
                    translate([23, 0, -2.5]) cube([10, 14, 5.6], center = true);
                }
            }

            // FH206 Patch Header friction-fit underside collar (holds 8.4 mm header rigid during pulls)
            translate([patch_pos[0], patch_pos[1], 0])
                rect_cradle(15.8 + tol, 5.5 + tol, wall = 2.2, h = 6.5, notch_side = "none");

            // Morse 8mm Chainable RGB LED V2.0 (104020048: verified 40x20 mm PCB, oriented VERTICALLY!)
            translate([morse_led_pos[0], morse_led_pos[1], 0])
                rect_cradle(20.4 + tol, 40.4 + tol, wall = 1.6, h = 5.0, notch_side = "top", notch_w = 12);

            // Morse TX Mech Keycap cradle (20x20 mm PCB)
            translate([morse_btn_pos[0], morse_btn_pos[1], 0]) {
                rect_cradle(20.4 + tol, 20.4 + tol, wall = 1.8, h = 5.5, notch_side = "bottom", notch_w = 12);
            }

            // Grove DRV2605L Haptic Motor underside mount (105020011: verified 42x24 mm PCB!)
            // Snug horizontal cradle in open central bay tightly couples ERM motor to faceplate
            translate([haptic_pos[0], haptic_pos[1], 0]) {
                rect_cradle(42.4 + tol, 24.4 + tol, wall = 1.4, h = 5.0, notch_side = "right", notch_w = 14);
            }

            // 12-Key Keypad underside retention cradle (58x79 mm PCB)
            translate([keypad_pos[0], keypad_pos[1], 0])
                rect_cradle(58.4 + tol, 79.4 + tol, wall = 2.0, h = 5.5, notch_side = "top", notch_w = 16);
        }

        // Through-cutouts
        translate([0, 0, plate_t/2]) faceplate_cutouts();

        // Subtract flush multi-color PLA inlay pockets from top surface
        translate([0, 0, plate_t - inlay_depth])
            linear_extrude(height = inlay_depth + 0.1)
                all_inlays_2d();
    }
}

// ============================================================================
// --- HINGE KNUCKLE HELPERS (M3x30 bolt or 1.75 mm filament pin) ---
// ============================================================================
module hinge_knuckle(width, arm_len, is_lid = false) {
    // Centered at X=0, pivot axis at Y=0, Z=0 (exact exterior box/lid seam line)
    difference() {
        union() {
            // Barrel
            rotate([0, 90, 0])
                cylinder(h = width, d = 9.0, center = true);
            // Connecting web strictly below seam for box (z <= 0) and strictly above seam for lid (z >= 0)
            hull() {
                rotate([0, 90, 0])
                    cylinder(h = width, d = 9.0, center = true);
                translate([0, -arm_len, is_lid ? 4.5 : -4.5])
                    cube([width, 1.5, 9.0], center = true);
                // 45° printable support gusset
                translate([0, -arm_len, is_lid ? 11.5 : -11.5])
                    cube([width, 1.5, 1.5], center = true);
            }
        }
        // Pin bore
        rotate([0, 90, 0])
            cylinder(h = width + 0.6, d = hinge_pin_d, center = true);
    }
}

// ============================================================================
// --- BOTTOM ENCLOSURE (Bottom OLED + Reed Switch Mount + Stepped Lid Rim) ---
// ============================================================================
module bottom_box() {
    difference() {
        union() {
            // Main outer body
            rounded_rect(box_w, box_d, box_h, corner_r);

            // Rear M3 hinge outer knuckles (2 pairs: 2x 8mm wide knuckles flanking 12mm lid knuckle)
            if (lid_style == "hinged_m3") {
                for (sx = [-1, 1]) {
                    for (kx = [-10.4, 10.4]) {
                        translate([sx * hinge_x_offset + kx, hinge_y, hinge_z])
                            hinge_knuckle(width = 8.0, arm_len = 5.5, is_lid = false);
                    }
                }
            }
        }

        // Main interior cavity
        translate([0, 0, floor_t])
            rounded_rect(box_w - wall_t*2, box_d - wall_t*2, box_h, corner_r - wall_t);

        // Stepped outer rabbet rim around top of box (for flush-fitting lid skirt)
        translate([0, 0, box_h - lid_step_h])
            difference() {
                rounded_rect(box_w + 2, box_d + 2, lid_step_h + 1, corner_r + 1);
                rounded_rect(box_w - rim_step_w*2, box_d - rim_step_w*2, lid_step_h + 2, corner_r - rim_step_w);
            }

        // Bottom-mounted 0.96" OLED window (104020249, centered at bottom_oled_pos)
        translate([bottom_oled_pos[0], bottom_oled_pos[1], 0]) {
            // Active screen window (23.4 x 12.8 mm)
            translate([0, 0, floor_t/2])
                cube([23.4 + tol, 12.8 + tol, floor_t * 3], center = true);
            // Exterior 45° chamfered bezel for wide viewing angle (z = 0..1.0)
            hull() {
                translate([0, 0, -0.05])
                    cube([25.4 + tol, 14.8 + tol, 0.1], center = true);
                translate([0, 0, 1.0])
                    cube([23.4 + tol, 12.8 + tol, 0.1], center = true);
            }
        }

        // 4x Bottom Corner Recesses for stick-on rubber bumper feet (or printed feet)
        // Keeps bottom_box 100% flat on build plate (zero supports) while protecting OLED glass!
        for (sx = [-1, 1], sy = [-1, 1]) {
            translate([sx * (box_w/2 - 14), sy * (box_d/2 - 14), -0.1])
                cylinder(h = 1.1, d = 12.4);
        }
    }

    // 4x Corner M3 Screw Bosses (flush with box_h)
    for (sx = [-1, 1], sy = [-1, 1]) {
        translate([sx * boss_x, sy * boss_y, floor_t - 0.2])
            difference() {
                cylinder(h = box_h - floor_t + 0.1, d = 8.4);
                translate([0, 0, box_h - floor_t - 15]) cylinder(h = 16, d = 2.8);
            }
    }

    // Optional Front Closure Magnet Lugs (35° self-supporting gusset flush to wall — zero supports!)
    for (sx = [-1, 1]) {
        translate([sx * catch_mag_x, -(box_d/2 - wall_t), box_h]) {
            difference() {
                hull() {
                    translate([0, 4.5, -2.5]) cube([9.5, 9.0, 5.0], center = true);
                    translate([0, 0.5, -18.0]) cube([9.5, 1.0, 2.0], center = true);
                }
                translate([0, 4.5, -catch_mag_h + 0.1])
                    cylinder(h = catch_mag_h + 0.2, d = catch_mag_d);
            }
        }
    }

    // Bottom OLED Internal Retention Cradle (104020249, 43x24 mm PCB footprint)
    // Positioned in rear-right corner of bottom plate; open notch on -X side toward center I2C hubs
    translate([bottom_oled_pos[0], bottom_oled_pos[1], floor_t + 5.5])
        rect_cradle(43.4 + tol, 24.4 + tol, wall = 2.0, h = 5.7, notch_side = "left", notch_w = 14);

    // Internal Grove Hub / EXT.IO2 / DRV2605L Floor Standoffs (clear of bottom OLED!)
    for (i = [0 : 3]) {
        translate([-66 + i * 44, -46, floor_t + 5])
            grove_standoffs(20, 0, 5.2);
    }

    // Front-Center Reed Switch Bracket (Grove Magnetic Switch 101020038, 20x20 mm PCB)
    // Positions the CT10 glass reed capsule directly under front-center faceplate (~7 mm from lid magnet)
    translate([reed_x, -(box_d/2 - wall_t), box_h - 8.5]) {
        difference() {
            union() {
                // Horizontal mounting shelf (21 mm deep -> y = -82 .. -61, clear of Morse TX cradle)
                translate([0, 10.5, 0])
                    cube([24.5, 21.0, 3.0], center = true);
                // 38° self-supporting gusset flush into front wall (zero supports needed!)
                hull() {
                    translate([0, 0.5, -1.5]) cube([24.5, 1.0, 0.5], center = true);
                    translate([0, 20.5, -1.5]) cube([24.5, 1.0, 0.5], center = true);
                    translate([0, 0.5, -28.0]) cube([24.5, 1.0, 0.5], center = true);
                }
                // Two alignment/retaining pins (20 mm Grove pitch)
                translate([-10, 10.5, 1.5]) cylinder(h = 4.0, d = 2.0);
                translate([ 10, 10.5, 1.5]) cylinder(h = 4.0, d = 2.0);
                // Side guide walls for 20x20 PCB
                for (sx = [-1, 1]) {
                    translate([sx * 11.25, 10.5, 4.0])
                        cube([2.0, 20.5, 5.0], center = true);
                }
            }
            // Central cable relief notch at back of shelf
            translate([0, 20.5, 3.0])
                cube([12.0, 4.0, 7.0], center = true);
        }
    }
}

// ============================================================================
// --- LID (Clears Knob/Jumpers + Lid Magnet Pocket for Reed Switch + Hinges) ---
// ============================================================================
module lid() {
    // Local origin: Z = 0 is bottom edge of lid skirt (sits at box_h - lid_step_h in assembly)
    total_lid_h = lid_step_h + plate_t + lid_inner_h + lid_wall_t;
    skirt_inner_w = box_w - rim_step_w*2 + lid_tol*2;
    skirt_inner_d = box_d - rim_step_w*2 + lid_tol*2;
    skirt_inner_r = corner_r - rim_step_w + lid_tol;

    difference() {
        union() {
            // Outer tactical shell (flush with bottom_box outer dimensions!)
            rounded_rect(box_w, box_d, total_lid_h, corner_r);

            // Rear center hinge knuckles (12 mm wide, pivot at Z = 0 = exact seam line!)
            if (lid_style == "hinged_m3") {
                for (sx = [-1, 1]) {
                    translate([sx * hinge_x_offset, hinge_y, 0])
                        hinge_knuckle(width = 12.0, arm_len = 5.5, is_lid = true);
                }
            }
        }

        // Lower skirt cavity (slips cleanly over bottom_box stepped rim)
        translate([0, 0, -0.1])
            rounded_rect(skirt_inner_w, skirt_inner_d, lid_step_h + 0.2, skirt_inner_r);

        // Main upper lid interior cavity (26 mm clearance above faceplate)
        translate([0, 0, lid_step_h])
            rounded_rect(box_w - lid_wall_t*2, box_d - lid_wall_t*2, plate_t + lid_inner_h, corner_r - lid_wall_t);

        // Front-center finger-lift notch on exterior bottom edge
        translate([0, -box_d/2, 0])
            hull() {
                translate([-14, 0, 0]) sphere(r = 3.0);
                translate([ 14, 0, 0]) sphere(r = 3.0);
            }
    }

    // Internal Front-Center Reed Trigger Magnet Boss
    // Sits at z = lid_step_h + plate_t + 0.5 (clears top_faceplate by 0.5 mm!) directly over front reed switch
    translate([reed_x, -(box_d/2 - lid_wall_t - 5.5), lid_step_h + plate_t + 0.5]) {
        difference() {
            // 36° self-supporting gusset attached to inside front wall of lid (prints support-free upside down!)
            hull() {
                translate([0, 0, 2.5]) cube([14.0, 12.0, 5.0], center = true);
                translate([0, -5.5, 20.0]) cube([14.0, 1.0, 2.0], center = true);
            }
            // Drop-in magnet pocket facing down toward reed switch
            translate([0, 0.5, -0.1])
                cylinder(h = magnet_h + 0.2, d = magnet_d);
        }
    }

    // Internal Front Closure Catch Magnet Lugs (aligned with box lugs at x = ±32, clears faceplate!)
    for (sx = [-1, 1]) {
        translate([sx * catch_mag_x, -(box_d/2 - lid_wall_t - 4.5), lid_step_h + plate_t + 0.5]) {
            difference() {
                hull() {
                    translate([0, 0, 2.5]) cube([9.5, 9.5, 5.0], center = true);
                    translate([0, -4.5, 18.0]) cube([9.5, 1.0, 2.0], center = true);
                }
                translate([0, 0.5, -0.1])
                    cylinder(h = catch_mag_h + 0.2, d = catch_mag_d);
            }
        }
    }
}

// ============================================================================
// --- KNURLED SAFE-DIAL ROTARY KNOB (Ø22x15 mm, Ø6 mm D-Shaft, Support-Free) ---
// ============================================================================
module rotary_knob(print_orientation = false) {
    // Upright local coordinates: Z=0 is bottom skirt (sits ~1.5 mm above faceplate), Z=15 is top face
    // Fits Grove Rotary Encoder (111020001) Ø6.0 mm D-shaft (4.5 mm flat-to-back) & clears M7 nut
    knob_d  = 22.0;
    knob_h  = 15.0;
    bevel_h = 1.6;
    shaft_d = 6.0 + tol;          // 6.25 mm snug press-fit on Ø6.0 mm metal shaft
    flat_x  = 1.5 + tol * 0.6;    // D-flat plane (4.5 - 3.0 = 1.5 mm + 0.15 mm clearance)

    rotate([print_orientation ? 180 : 0, 0, 0])
    translate([0, 0, print_orientation ? -knob_h : 0])
    difference() {
        union() {
            // Main cylindrical body with chamfered top & subtle bottom edge relief
            cylinder(h = knob_h - bevel_h, d = knob_d);
            translate([0, 0, knob_h - bevel_h])
                cylinder(h = bevel_h, d1 = knob_d, d2 = knob_d - bevel_h * 2);
        }

        // 24 crisp perimeter grip flutes (aligned to the 24 detents of the safe dial)
        for (i = [0 : 23]) {
            rotate([0, 0, i * 15])
                translate([knob_d/2 + 0.35, 0, -0.5])
                    cylinder(h = knob_h + 1.0, d = 1.8, $fn = 16);
        }

        // Recessed top index pointer groove toward 12 o'clock (+Y)
        translate([0, 5.8, knob_h - 0.75])
            hull() {
                translate([0, -2.2, 0]) cylinder(h = 1.0, d = 1.4, $fn = 16);
                translate([0,  3.0, 0]) cylinder(h = 1.0, d = 1.4, $fn = 16);
            }

        // Underside M7 panel-nut clearance skirt (Ø14.2 x 3.0 mm + 45° support-free ceiling taper)
        translate([0, 0, -0.1])
            cylinder(h = 3.1, d = 14.2);
        translate([0, 0, 2.95])
            cylinder(h = 2.05, d1 = 14.2, d2 = 10.2);

        // Ø6 mm D-shaft press-fit bore (11.5 mm deep from underside)
        translate([0, 0, -0.1])
            linear_extrude(height = 11.6)
                intersection() {
                    circle(d = shaft_d);
                    translate([-shaft_d/2, -shaft_d/2])
                        square([shaft_d/2 + flat_x, shaft_d]);
                }
    }
}

// ============================================================================
// --- PRINTABLE HORIZONTAL HINGE PINS + KEEPER CAPS (2x, Fits Ø3.3 mm Bore) ---
// Printed lying flat on Z=0 with a 0.25 mm flat bottom so filaments run full
// length (10x stronger than vertical pins!) — fits 28.8 mm hinge stack!
// ============================================================================
module single_hinge_pin() {
    pin_d = 3.05;
    pin_l = 31.2; // Clears 28.8 mm knuckle stack + 2.4 mm for press-fit keeper cap
    head_d = 6.4;
    head_t = 2.2;
    flat_cut = 0.25;

    // Orient along +X, flat bottom resting cleanly on Z = 0
    intersection() {
        translate([0, 0, pin_d/2 - flat_cut]) {
            // Flat-sided end flange (same Z=0 flat as pin shaft so zero overhang!)
            translate([0, 0, 0])
                rotate([0, 90, 0])
                    cylinder(h = head_t, d = head_d, $fn = 32);
            // Main pin shaft
            translate([head_t - 0.1, 0, 0])
                rotate([0, 90, 0])
                    cylinder(h = pin_l - 0.5, d = pin_d, $fn = 32);
            // Chamfered lead-in tip
            translate([head_t + pin_l - 0.6, 0, 0])
                rotate([0, 90, 0])
                    cylinder(h = 0.6, d1 = pin_d, d2 = pin_d - 0.8, $fn = 32);
        }
        // Clip cleanly at Z = 0
        translate([-2, -10, 0]) cube([head_t + pin_l + 4, 20, 12]);
    }
}

module single_hinge_cap() {
    // Press-fit / CA-glue keeper cap for protruding 2.4 mm pin tip
    difference() {
        cylinder(h = 3.0, d = 6.4, $fn = 32);
        translate([0, 0, 0.9])
            cylinder(h = 2.3, d = 3.05, $fn = 32);
    }
}

module knob_and_pins() {
    // Rotary knob (top-down at origin) + 2x horizontal hinge pins + 2x keeper caps
    rotary_knob(true);
    translate([-16, 18, 0]) single_hinge_pin();
    translate([-16, 28, 0]) single_hinge_pin();
    translate([22, 18, 0])  single_hinge_cap();
    translate([22, 28, 0])  single_hinge_cap();
}

// ============================================================================
// --- DIFFUSER INSERTS & PRINTED ACCESSORIES (All Flush on Z=0, White PETG) ---
// Tuned for opaque White PETG printed thin (0.6 mm = 3 layers at 0.20 mm)
// for even, zero-color-shift RGB diffusion without needing clear filament!
// ============================================================================
module diffuser_inserts() {
    diff_t = 0.6; // 3 layers at 0.20 mm -> bright, even RGB diffusion in White PETG

    // 1a. 10-LED Stick diffuser bar (fits 76.5x8.6 mm window, 0.6 mm thin)
    translate([0, 0, diff_t/2])
        cube([76.1, 8.2, diff_t], center = true);

    // 1b. 5-LED Strip diffuser bar (Kitronik 35129, fits 33.0x8.6 mm window, 0.6 mm thin)
    translate([-22, 16, diff_t/2])
        cube([32.6, 8.2, diff_t], center = true);

    // 2. Morse 8mm LED hollow jewel diffuser dome (0.6 mm uniform White PETG shell!)
    // Flange glues to faceplate underside; hollow dome pokes ~2.8 mm proud of Ø8.4 mm hole
    translate([16, 20, 0]) {
        difference() {
            union() {
                cylinder(h = 0.8, d = 10.5);             // Underside glue flange
                cylinder(h = 2.6, d = 8.1);              // Collar through 3.0 mm faceplate
                translate([0, 0, 2.6]) sphere(d = 8.1);  // Proud beacon dome
            }
            // Hollow interior leaving crisp 0.6 mm diffusing wall everywhere
            translate([0, 0, -0.1]) cylinder(h = 2.75, d = 6.9);
            translate([0, 0, 2.6]) sphere(d = 6.9);
            // Guarantee flat Z=0 bottom
            translate([0, 0, -5.0]) cube([14, 14, 10.0], center = true);
        }
    }

    // 3. 24-LED Ring diffuser (0.6 mm thin White PETG, sits between faceplate & 24-LED PCB)
    translate([0, 62, 0])
        difference() {
            cylinder(h = diff_t, d = 44.6);
            translate([0, 0, -0.2]) cylinder(h = diff_t + 0.4, d = 32.0);
        }

    // 4. 4x Optional Printable Corner Feet pucks (glue into bottom_box corner recesses)
    for (i = [0 : 3]) {
        translate([-24 + i * 16, -20, 0])
            cylinder(h = 3.5, d = 11.8);
    }
}

// ============================================================================
// --- NON-PRINTING GHOST ANNOTATIONS (% = Preview Only, Ignored on F6/STL) ---
// ============================================================================
module label_tag(pos, label_str, z_lift = 8, sz = 3.4) {
    translate([pos[0], pos[1], z_lift])
        color("cyan")
            linear_extrude(0.4)
                text(label_str, size = sz, halign = "center", valign = "center", font = inlay_font);
}

module ghost_mockups(z_base) {
    // CoreS3 Screen
    translate([cores3_pos[0], cores3_pos[1], z_base])
        color("#111111", 0.55) cube([52.0, 52.0, 2.0], center = true);
    label_tag(cores3_pos, "CORES3", z_base + 5);

    // 4-Digit Clock
    translate([clock_pos[0], clock_pos[1], z_base])
        color("#e74c3c", 0.65) cube([30.0, 14.0, 2.0], center = true);
    label_tag(clock_pos, "4-DIGIT CLOCK", z_base + 5, 2.8);

    // 5-LED Strip
    translate([led5_pos[0], led5_pos[1], z_base])
        color("#1abc9c", 0.65) cube([30.8, 8.6, 2.0], center = true);

    // 10-LED Stick
    translate([ledstick_pos[0], ledstick_pos[1], z_base])
        color("#2ecc71", 0.65) cube([72.0, 10.0, 2.0], center = true);

    // Simon 3x Horizontal LED Buttons
    translate([btn_red_pos[0], btn_red_pos[1], z_base + 3]) color("red", 0.75) cube([13, 13, 6], center = true);
    translate([btn_yel_pos[0], btn_yel_pos[1], z_base + 3]) color("yellow", 0.75) cube([13, 13, 6], center = true);
    translate([btn_blu_pos[0], btn_blu_pos[1], z_base + 3]) color("dodgerblue", 0.75) cube([13, 13, 6], center = true);

    // FH206 2x6 Patch Header
    translate([patch_pos[0], patch_pos[1], z_base + 1])
        color("#f1c40f", 0.8) cube([15.7, 5.4, 3.0], center = true);

    // Ø45mm 24-LED Ring + Rotary Knob
    translate([dial_pos[0], dial_pos[1], z_base + 0.5]) {
        color("#ecf0f1", 0.6) difference() {
            cylinder(h = 1.6, d = 45.0, center = true);
            cylinder(h = 2.0, d = 31.0, center = true);
        }
        color("#bdc3c7", 0.75) translate([0, 0, 2]) cylinder(h = 14, d = 22);
    }

    // Morse LED & Mech Keycap
    translate([morse_led_pos[0], morse_led_pos[1], z_base + 2]) color("orange", 0.8) sphere(d = 8);
    translate([morse_btn_pos[0], morse_btn_pos[1], z_base + 5]) color("white", 0.75) cube([18, 18, 10], center = true);

    // 12-Key Keypad (58x79 mm PCB)
    translate([keypad_pos[0], keypad_pos[1], z_base])
        color("#9b59b6", 0.55) cube([54.0, 75.0, 1.5], center = true);
    label_tag(keypad_pos, "12-KEY PAD", z_base + 5, 3.2);

    // Bottom 0.96" OLED ghost (under bottom floor)
    translate([bottom_oled_pos[0], bottom_oled_pos[1], -1.5])
        color("#00bcd4", 0.75) cube([23.4, 12.8, 1.5], center = true);
    translate([bottom_oled_pos[0], bottom_oled_pos[1], -5])
        mirror([1, 0, 0])
            color("cyan")
                linear_extrude(0.4)
                    text("BOTTOM 0.96\" OLED", size = 3.2, halign = "center", valign = "center", font = inlay_font);

    // Front Reed Switch ghost (inside front rim)
    translate([reed_x, -(box_d/2 - wall_t - 10.5), box_h - 4.5])
        color("#e67e22", 0.8) cube([20, 20, 4], center = true);
}

// ============================================================================
// --- RENDER DISPATCH ---
// ============================================================================
if (part == "assembly") {
    color("#2c3e50") bottom_box();
    color("#4a5568") translate([0, 0, box_h]) top_faceplate();
    color("#f8fafc") translate([0, 0, box_h]) faceplate_inlays();
    color("#1f2937") translate([dial_pos[0], dial_pos[1], box_h + plate_t + 1.5]) rotary_knob(false);

    // Lid positioned in assembly (pivots cleanly UPWARD around rear seam hinge if hinged_m3)
    if (lid_style == "hinged_m3") {
        color("#1e293b", 0.85)
            translate([0, hinge_y, hinge_z])
                rotate([-lid_open_angle, 0, 0])
                    translate([0, -hinge_y, 0])
                        lid();
    } else {
        color("#1e293b", 0.85)
            translate([0, 0, box_h - lid_step_h + (lid_open_angle > 0 ? 45 : 0)])
                lid();
    }

    if (show_annotations) %ghost_mockups(box_h + plate_t);
} else if (part == "faceplate_multicolor") {
    color("#4a5568") top_faceplate();
    color("#f8fafc") faceplate_inlays();
    if (show_annotations) %ghost_mockups(plate_t);
} else if (part == "top_faceplate") {
    top_faceplate();
    if (show_annotations) %ghost_mockups(plate_t);
} else if (part == "faceplate_inlays") {
    faceplate_inlays();
} else if (part == "faceplate_print_base") {
    // Pre-flipped 180° face-down (cosmetic face & inlay pockets flush at Z=0 on PEI plate!)
    translate([0, 0, plate_t]) rotate([180, 0, 0]) top_faceplate();
} else if (part == "faceplate_print_inlay") {
    // Pre-flipped 180° face-down (matches faceplate_print_base at Z=0..0.6 mm!)
    translate([0, 0, plate_t]) rotate([180, 0, 0]) faceplate_inlays();
} else if (part == "bottom_box") {
    bottom_box();
} else if (part == "lid") {
    lid();
} else if (part == "lid_print") {
    // Pre-flipped 180° top-down (flat roof flush at Z=0, 100% support-free!)
    translate([0, 0, lid_step_h + plate_t + lid_inner_h + lid_wall_t])
        rotate([180, 0, 0]) lid();
} else if (part == "rotary_knob") {
    // Exported top-face-down for 100% support-free printing on Bambu PEI plate
    rotary_knob(true);
} else if (part == "knob_and_pins") {
    // Rotary knob + 2x horizontal hinge pins + 2x keeper caps (all flat on Z=0)
    knob_and_pins();
} else if (part == "diffuser_inserts") {
    diffuser_inserts();
} else if (part == "2d_fit_check") {
    projection(cut = true) translate([0, 0, -plate_t/2]) top_faceplate();
} else if (part == "logo_test_preview") {
    color("#4a5568") logo_test_base();
    color("#f8fafc") logo_test_inlay();
} else if (part == "logo_test_base") {
    logo_test_base();
} else if (part == "logo_test_inlay") {
    logo_test_inlay();
} else if (part == "font_test_preview") {
    // Un-mirrored top-down visual preview of the 6 test rows
    color("#4a5568") rounded_rect(78.0, 66.0, 1.4, 3.5);
    color("#f8fafc") translate([0, 0, 1.4]) linear_extrude(0.6) mirror([1, 0]) font_test_inlays_2d();
} else if (part == "font_test_base") {
    font_test_base();
} else if (part == "font_test_inlay") {
    font_test_inlay();
} else if (part == "mini_font_base") {
    mini_font_base();
} else if (part == "mini_font_inlay") {
    mini_font_inlay();
} else if (part == "mini_font_preview") {
    color("#3f4856") rounded_rect(78.0, 38.0, 1.0, 3.0);
    color("#dc2626") translate([0, 0, 1.0]) linear_extrude(0.6) mirror([1, 0]) mini_font_inlays_2d();
}
