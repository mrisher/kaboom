// ============================================================================
// Bomb Defusal Prop Enclosure — M5Stack CoreS3 + Grove Ecosystem
// Verified against GoTronic Order n°000696398 BOM
// Multi-color PLA ready for Bambu Lab X2D (face-down faceplate + inlays)
// ============================================================================

/* [Render Mode] */
// Choose what to render/export
part = "assembly"; // [assembly, faceplate_multicolor, top_faceplate, faceplate_inlays, faceplate_print_base, faceplate_print_inlay, bottom_box, power_plunger, bottom_oled_dryfit, bottom_oled_bay_dryfit, bottom_oled_dryfit_compare, clock_dryfit, lid, lid_print, lid_deboss_test, lid_deboss_test_base, lid_deboss_test_pattern, rotary_knob, knob_and_pins, hinge_pins, diffuser_inserts, hardware_clips, dial_spacer, din_base_mount_plate, mini_fit_test, 2d_fit_check, faceplate_dryfit_0.6mm, logo_test_preview, logo_test_base, logo_test_inlay, font_test_preview, font_test_base, font_test_inlay, mini_font_base, mini_font_inlay, simon_dryfit]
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
floor_t = 1.6;           // Thin bottom floor (8 layers @ 0.20 mm) so bottom OLED glass sits close to bottom face!
plate_t = 3.0;           // Faceplate thickness
corner_r = 8.0;
tol = 0.25;              // Printer fit tolerance

/* [Lid & Reed Switch Settings (mm)] */
lid_inner_h = 23.0;      // Internal clearance above faceplate (clears Morse keycap, knob & solid-core jumpers)
lid_wall_t = 3.0;        // Lid shell thickness
lid_step_h = 4.5;        // Stepped perimeter lip overlap height
lid_tol = 0.30;          // Slip-fit radial clearance for lid skirt (DO NOT change — keeps printed lid matching!)
box_rim_relief = 0.6;    // Extra radial relief on bottom_box lip only (0.90 mm/side gap to printed lid, no lid reprint)
lid_logo_enabled = true; // Deboss centered VH96 logo into top exterior of lid
lid_logo_depth = 0.4;    // 2 layers at 0.20 mm (clean support-free bridging on PEI, leaves 2.6 mm roof)
lid_logo_size = 56.0;    // Genos Bold text size (~185 x 51 mm mark centered on 236 x 172 mm lid)
magnet_d = 6.2;          // Lid magnet pocket diameter (standardized on Ø6x3 mm neodymium discs!)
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
// Column 1 (left-aligned at X = -91.05 mm): VH96 Logo -> 4-Digit Clock -> CoreS3 -> Safe Dial
logo_pos      = [-92.0,  72.5]; // Upper-left: VH96 Genos Bold badge (halign="left" at X = -92.0)
clock_pos     = [-75.725, 57.5]; // Below logo: 4-digit MM:SS display (104030003; left edge -91.05 flush w/ CoreS3 hole!)
clock_peg_d    = 4.20;            // Side registration peg dia -> 20.0 - 4.20 = 15.80 mm inner gap (measured!)
cores3_pos    = [-66.0,  11.5]; // Mid-left: M5Stack CoreS3 (50.1x50.0 R=3.0 window; left edge -91.05 mm)
dial_pos      = [-66.0, -49.0]; // Bottom-left: Encoder (111020001) + Ø45mm 24-LED Ring (104030013)

// Top instrument rail (5-LED shifted left to X=-8.0 -> 12 mm open bend gap before 10-LED stick!)
led5_pos      = [ -8.0,  60.5]; // 5-LED Kitronik ZIP Stick (35129: 33.0x5.6 mm window, 12 mm daisy-chain gap)
ledstick_pos  = [ 61.5,  60.5]; // 10-LED Grove Stick (104020131: 76.5x5.6 mm window matching 5-LED height)

// Horizontal Simon R/Y/B Buttons (40x20 Grove PCBs rotated +28° CCW so the Grove plug
// exits up-right, clearing the right wall).
//   VERIFIED SWEEP (overlap checker): 35°+ COLLIDES (red plug vs 5-LED strip PCB & its
//   clamp boss; yellow & blue plugs vs 10-LED stick PCB/nib); 32° barely passes; 28° is
//   best-balanced (all margins >= ~1.2 mm, plug-vs-stick PCB ~5 mm, wall ~6.5 mm).
//   Even 46 mm pitch; row raised +1.5 mm (Y 32.3 -> 33.8) so red's south M2 post clears the haptic PCB.
//   Z-stack unchanged: PCB top face at -2.0, straight plug runs 11.2 mm wide x 6.2 mm tall (user measured).
//   Cable routing: plugs exit up-right, cables hang into open box space below the PCB level.
//   DO NOT raise the angle toward 35°+ — the verified limits above are hard.
btn_red_pos   = [-12.0,  33.8]; // Simon Red LED button (111020044)
btn_yel_pos   = [ 34.0,  33.8]; // Simon Yellow LED button (111020045)
btn_blu_pos   = [ 80.0,  33.8]; // Simon Blue LED button (111020046)
simon_ang     =  28.0;          // Simon board rotation deg (CCW, Grove end up-right); max ~32 verified

// Column 2: FH206 Patch Panel (frame X=-19.5..+24.5, top=+4.0) -> Morse LED (left=-19.5) & TX (right=+24.5)
patch_pos     = [  7.0, -11.0]; // Single FH206 2x6 dual-row female header (15.7x5.2 mm)
morse_led_pos = [-15.3, -46.0]; // 8mm Chainable RGB LED V2.0 (104020048, 20x40 mm vertical PCB!)
morse_btn_pos = [ 15.2, -46.0]; // Grove Mech Keycap TX (111020049, 20x20 mm PCB w/ ±2 mm midpoint side ears)

// Underside Haptic Motor (Grove DRV2605L 105020011, verified 40x20 mm Grove PCB mounted flat against faceplate)
haptic_pos    = [-15.5,   5.5];

// Column 3: 12-Key Capacitive Touch Keypad (101020636, 60x80 mm PCB; 54x65 mm window shifted +5 mm Y -> Y=-59..+6, centered on Patch/Morse!)
keypad_pos    = [ 72.0, -31.5];

// CoreS3 Left-Side Power Button (BtnPWR) Mechanical Plunger Settings
// CoreS3 top edge = cores3_pos[1] + 27.0 = +38.5 mm; BtnPWR spans 10–17 mm below top edge (center = 13.5 mm -> Y = +25.0 mm)
cores3_btnpwr_y_from_top = 13.5; // mm down from CoreS3 top edge (user measured 10–17 mm)
cores3_btnpwr_z_from_top = 8.5;  // mm below CoreS3 front glass (Z_world = box_h - 8.5 = 41.5 mm, clears lid rim at 45.5!)
cores3_btnpwr_y = cores3_pos[1] + 27.0 - cores3_btnpwr_y_from_top;
cores3_btnpwr_z = box_h - cores3_btnpwr_z_from_top;

// CoreS3 Left-Side USB-C Cable Pass-Through Slot (through outer wall, below lid seam!)
// User measured: cable middle 75 mm from faceplate rear edge, 12 mm below front glass.
// BtnPWR calibration: same ruler reads 58 mm for the slot at model 61 mm -> -3 mm bias -> 78 mm -> Y = +8
//   -> 15 mm wide slot centered +9 (span 1.5..16.5, clears internal plunger guide boss at 18.8..31.2!)
cores3_usb_y = 9.0;           // Slot center Y (user-measured cable middle 75 mm from rear edge, calibrated)
cores3_usb_z = box_h - 9.5;   // 40.5: top at Z=44.0, flush w/ BtnPWR top & CoreS3 cradle skirt bottom (1.5 mm below lid seam at 45.5!)

// Blue Simon cable now routes INSIDE the box (26° rotated board: plug exits up-right at
// PCB level, cable drops after the ~10 mm overmold, ~3.5 mm clear of the right wall).
// The old right-wall pass-through notch was removed — straight-stock-plug left-shift layouts
// are geometrically impossible (2x 11.2 mm rigid overmolds force pitch >= 52.4 mm).

// Bottom ("Back") Plate Corner OLED Position (104020249, 0.96" I2C OLED, standard 40x20 mm Grove PCB)
bottom_oled_pos = [68, 56];          // Rear-right corner PCB center (clear of corner foot & M3 boss)
bottom_oled_grove_dir = -1;          // -1 = Grove connector on -X (left, toward center I2C hubs)
bottom_oled_spacer_h = 2.0;          // Standoff height above OLED bay floor (matches ~2 mm OLED glass height)
bottom_oled_floor_t = 1.0;           // Thinned local bay floor (5 layers @ 0.20 mm) so glass starts at Z = 1.0 mm!
bottom_oled_win_offset = [-4.5, 2.5]; // X: -4.5 (Grove-side glass); Y: +2.5 -> -4.5 (cropped 1 mm south/blue) to +9.5 (+2.0 mm north/yellow)
bottom_oled_win_w = 22.6;            // Option A: active-area window (21.74 mm lit pixels + margin)
bottom_oled_win_h = 14.0;            // 13.0 + 2.0 north (yellow) - 1.0 south (blue) = 14.0 mm
bottom_oled_peg_d = 4.13;            // Side registration peg dia -> 20.0 - 4.13 = 15.87 mm inner gap (measured!)
bottom_oled_post_clip_y = 8.5;       // Clip inward face of south Grove-side M2 post at Y = -8.5 mm to clear OLED glass edge
bottom_oled_skip_north_post = true;  // Remove north Grove-side M2 post completely (overlaps OLED screen/ribbon!)
bottom_oled_mount_rot = -0.8;        // CW in top-down CAD (= +0.8° CCW viewed from exterior bottom face): drops ext-NW (+X,+Y) ~0.28 mm south

// Front-Center Reed Switch Position (101020038, 20x20 mm PCB mounted flush to faceplate underside!)
// X = +6.0 clears Morse LED (-5.3) by 1.3 mm & places horizontal CT10 capsule at Y = -77.7 (0.2 mm from lid magnet lobe at -77.5!)
reed_x = 0;                 // Lid reed magnet X (keep centered for already-printed lid!)
reed_pos = [6.0, -72.0];    // Faceplate reed PCB center (Y = -82.2..-61.8, 3.8 mm clear of front wall, 2.9 mm below Morse TX rail!)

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

module grove_40x20_mount(spacer_h = 1.5, grove_dir = 1, peg_d = 4.6, side_post_clip_y = 0, skip_north_post = false) {
    // Verified 6-point Seeed 40x20 mm Grove PCB mount (Simon LED buttons & DRV2605L Haptic):
    //   grove_dir = +1: Grove end at +20 mm, far end at -20 mm
    //   grove_dir = -1: Grove end at -20 mm, far end at +20 mm
    //   3x hollow M2 screw posts (pilot holes subtracted in top_faceplate): [grove_dir*10, ±10] & [-grove_dir*20, 0]
    //   3x half-circle registration pegs: [-grove_dir*10, ±10] & [grove_dir*20, 0] (inward half-round)
    //   peg_d: registration peg diameter (default 4.6 mm -> 15.40 mm gap; OLED uses 4.13 mm -> 15.87 mm gap)
    //   side_post_clip_y: if > 0, clips inward face of the side M2 posts at |Y| = side_post_clip_y
    //   skip_north_post: if true, omits the +Y (north) Grove-side M2 post
    side_pts = skip_north_post
        ? [[grove_dir * 10.0, -10.0]]
        : [
            [grove_dir * 10.0,  10.0],
            [grove_dir * 10.0, -10.0]
        ];
    far_pt = [-grove_dir * 20.0, 0.0];
    if (spacer_h > 0) {
        for (p = side_pts) {
            if (side_post_clip_y > 0) {
                sy = sign(p[1]);
                intersection() {
                    translate([p[0], p[1], -spacer_h])
                        cylinder(h = spacer_h + 0.3, d = 5.2, $fn = 24);
                    translate([p[0], sy * (side_post_clip_y + 4.0), -spacer_h/2 + 0.15])
                        cube([8.0, 8.0, spacer_h + 1.0], center = true);
                }
            } else {
                translate([p[0], p[1], -spacer_h])
                    cylinder(h = spacer_h + 0.3, d = 5.2, $fn = 24);
            }
        }
        translate([far_pt[0], far_pt[1], -spacer_h])
            cylinder(h = spacer_h + 0.3, d = 5.2, $fn = 24);
    }
    // Side registration half-circle pegs (30 mm from Grove end; extends 2.2 mm past spacer_h to fully engage 1.6 mm PCB!)
    for (sy = [-1, 1]) {
        translate([-grove_dir * 10.0, sy * 10.0, -(spacer_h + 2.2)])
            cylinder(h = spacer_h + 2.5, d = peg_d, $fn = 24);
    }
    // Grove-end registration half-circle peg (clipped flush to ±20.0 mm outer edge; extends +0.3 into plate!)
    intersection() {
        translate([grove_dir * 20.0, 0, -(spacer_h + 1.8)])
            cylinder(h = spacer_h + 2.1, d = peg_d, $fn = 24);
        translate([0, 0, -4.0])
            cube([40.0, 20.0, 12.0], center = true);
    }
}

module grove_40x20_pilots(spacer_h = 1.5, grove_dir = 1, blind_in_plate = 1.5, skip_north_post = false) {
    // Subtracted inside top_faceplate() difference() so Ø1.9 mm M2 pilot bores cleanly into both post & faceplate
    pin_pts = skip_north_post
        ? [
            [ grove_dir * 10.0, -10.0],
            [-grove_dir * 20.0,   0.0]
        ]
        : [
            [ grove_dir * 10.0,  10.0],
            [ grove_dir * 10.0, -10.0],
            [-grove_dir * 20.0,   0.0]
        ];
    for (p = pin_pts) {
        translate([p[0], p[1], -(spacer_h + 0.2)])
            cylinder(h = spacer_h + blind_in_plate + 0.2, d = 1.9, $fn = 24);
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

module lid_logo_2d() {
    // Centered large VH96 debossed emblem for the top of the lid (matches faceplate Genos Bold style)
    bar_w = lid_logo_size * 3.297; // Exact rendered width of "VH96" at spacing = 1.06
    bar_h = lid_logo_size * 0.093; // ~5.2 mm thick rule at size = 56
    translate([0, lid_logo_size * 0.135])
        text("VH96", size = lid_logo_size, halign = "center", valign = "center", font = logo_font, spacing = 1.06);
    translate([0, -lid_logo_size * 0.41])
        square([bar_w, bar_h], center = true);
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
    // 1. M5Stack CoreS3 (verified 54.1x54.0 mm body -> 50.1x50.0 R=3.0 window = clean 2.0 mm bezel, exposes sensors & mics)
    translate([cores3_pos[0], cores3_pos[1], -plate_t * 1.5]) {
        rounded_rect(50.1, 50.0, plate_t * 3, 3.0);
    }

    // 2. 4-Digit Clock (104030003; widened 30.4x14.4 -> 30.8x14.6 -> 31.2x15.0 mm after dry-fit too tight)
    translate(clock_pos)
        cube([31.2 + tol, 15.0 + tol, plate_t * 3], center = true);

    // 3a. 5-LED RGB Strip (Kitronik 35129: 34.3x10.25 mm PCB, 5.0 mm LEDs -> 33.0x5.6 mm window)
    translate(led5_pos)
        cube([33.0 + tol, 5.6 + tol, plate_t * 3], center = true);

    // 3b. 10-LED RGB Stick (104020131: 80x10 mm PCB, 3.5 mm LEDs -> 76.5x5.6 mm window matching 5-LED bar w/ diffuser)
    translate(ledstick_pos)
        cube([76.5 + tol, 5.6 + tol, plate_t * 3], center = true);

    // 4. Single FH206 Dual-Row 2x6 Female Header (verified 15.7 x 5.2 mm body)
    translate(patch_pos)
        cube([15.8 + tol, 5.25 + tol, plate_t * 3], center = true);

    // 5. Rotary Encoder (111020001) + Ø45mm 24-LED Circular Ring (104030013)
    // Uniform 1.8 mm deep circular recess across the ENTIRE Ø45.65 mm ring -> leaves 1.2 mm (6-layer) front face!
    //   - 1.5 mm proud LEDs sit right at/slightly proud (+0.3 mm) of the front surface inside the 24 radial slots (no diffuser!)
    //   - 2x true 90° M2 countersunk through-holes on North/South (90/270 deg, 20.0 mm C-C) for M2x12 flatheads + M2 nuts
    //     clamping faceplate (1.2) + ring PCB (1.6) + 4.5 mm dial spacer + encoder PCB (1.6) = 8.9 mm -> 3.1 mm for steel nut!
    translate(dial_pos) {
        // Center Ø7.4 mm shaft hole
        cylinder(h = plate_t * 3, d = 7.4 + tol, center = true);
        // Step 1: Full Ø45.65 mm uniform recess 1.8 mm deep (Z = -0.1..+1.8 -> leaves 1.2 mm front wall everywhere!)
        translate([0, 0, -plate_t/2 + 0.85])
            cylinder(h = 1.9, d = 45.4 + tol, center = true);
        // Step 2: Snug rectangular anti-rotation pocket for 12.0x15.5 mm encoder base (Z = +1.7..+2.2 -> 0.8 mm hub, 4.2 mm M7 thread!)
        translate([0, 0, -plate_t/2 + 1.95])
            cube([12.15 + tol, 15.65 + tol, 0.5], center = true);
        // Step 3: Anti-rotation tooth slot for encoder's 1 mm-wide bottom-center tooth (Y = -5.8, hidden under Ø22 mm knob!)
        translate([0, -5.8, -plate_t/2 + 2.5])
            cube([2.0, 2.4, 1.4], center = true);
        // 2x M2 countersunk through-holes on North/South (90/270 deg, 20.0 mm C-C; 45° cone prints support-free face-down!)
        for (ang = [90, 270]) {
            translate([10.0 * cos(ang), 10.0 * sin(ang), 0]) {
                cylinder(h = plate_t * 3, d = 2.3, center = true, $fn = 24);
                translate([0, 0, plate_t/2 - 0.95])
                    cylinder(h = 1.05, d1 = 2.3, d2 = 4.4, $fn = 24);
            }
        }
        // 24 individual radial LED aperture slots (R = 16.0..22.0 mm, every 15°)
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

    // 6. 3x Horizontal Simon LED Buttons (111020044/45/46, Ø7.0 cap / Ø8.5 bezel, 15x12 mm wider switch base!)
    // Verified from official Seeed Eagle .brd (Grove - Red LED Button.brd):
    //   40x20 PCB spans [-20.635..+19.365] around switch U2(0,0) -> switch is offset 0.635 mm (25 mil) AWAY from Grove end!
    //   With grove_dir = +1 rotated +simon_ang, switch sits at board-rel X = -0.635 along the board axis!
    // Underside 15.85x12.85 mm pocket recessed 2.0 mm deep (leaves 1.0 mm front bezel) so button pops +2.5 mm proud (+1.0 mm pressed)!
    for (b = [btn_red_pos, btn_yel_pos, btn_blu_pos]) {
        translate([b[0], b[1], 0])
            rotate([0, 0, simon_ang])
                translate([-0.635, 0, 0]) {
                    cylinder(h = plate_t * 3, d = 8.9 + tol, center = true);
                    translate([0, 0, -plate_t/2 + 0.95])
                        cube([15.6 + tol, 12.6 + tol, 2.1], center = true);
                }
    }

    // 7. Morse 8mm RGB LED (104020048, verified Ø9.15 mm collar -> Ø9.40 mm clearance bore)
    translate(morse_led_pos)
        cylinder(h = plate_t * 3, d = 9.15 + tol, center = true);

    // 8. Morse TX Grove Mech Keycap (111020049: verified 16x16 mm switch opening; 1 mm from PCB top, 3 mm from PCB bottom)
    translate(morse_btn_pos)
        cube([16.0 + tol, 16.0 + tol, plate_t * 3], center = true);

    // 9. 12-Key Capacitive Touch Keypad (101020636, 60x80 mm PCB):
    //   - 54x65 mm window (10 mm shorter at bottom -> covers blank area below 12 keys, shifted +5.0 mm Y relative to PCB!)
    //   - 2.0 mm deep underside PCB recess (Z = -0.1..+2.0 -> leaves 1.0 mm front bezel skin!)
    //   - Bottom-center Grove connector & cable-bend pocket (18 mm wide, 8.5 mm past PCB bottom -> Z = -0.1..+2.0, 1.0 mm front skin!)
    //   - 4x corner clamp-tab seat pockets (0.4 mm deep to Z = +0.4 = flush with 1.6 mm PCB back!)
    translate(keypad_pos) {
        // Through-window for the 12 capacitive keys (shifted +5.0 mm Y -> world Y = -59.0..+6.0)
        translate([0, 5.0, 0])
            cube([54.0 + tol, 65.0 + tol, plate_t * 3], center = true);
        // Underside PCB recess (60.45 x 80.45 mm, 2.0 mm deep -> Z = -0.1..+2.0, leaves 1.0 mm front skin!)
        translate([0, 0, -plate_t/2 + 0.95])
            cube([60.2 + tol, 80.2 + tol, 2.1], center = true);
        // Bottom-center Grove connector & cable-bend clearance pocket (18 mm wide, extends 8.5 mm below PCB bottom edge, cuts cradle & plate to Z = +2.0!)
        translate([0, -(40.2 + 8.5/2 - 1.0), -plate_t/2 - 1.5])
            cube([18.0, 10.5, 7.0], center = true);
        // 4x corner clamp-tab seat pockets (cuts cradle wall & 0.4 mm into plate -> flat seat at Z = +0.4, flush with 1.6 mm PCB back!)
        for (sx = [-1, 1], sy = [-1, 1]) {
            translate([sx * 24.0, sy * 44.0, -plate_t/2 - 2.3])
                cube([8.2, 8.8, 5.4], center = true);
        }
    }

    // 9b. Front-Center Reed Switch (101020038, 20x20 mm PCB mounted flush at Z = 0, Grove J1 at +6.35 mm Y):
    //   1.2 mm deep underside solder-pin relief pocket for the 4x through-hole Grove header pins (±3.0 mm X, leaves 1.8 mm front skin!)
    translate([reed_pos[0], reed_pos[1] + 6.35, -plate_t/2 + 0.55])
        cube([10.0, 2.8, 1.3], center = true);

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

            // CoreS3 underside retention cradle (verified 54.1x54.0 mm body, R=4.2 mm rounded corners!)
            translate([cores3_pos[0], cores3_pos[1], -6.0]) {
                difference() {
                    rounded_rect(54.1 + tol + 4.0, 54.0 + tol + 4.0, 6.0, 6.2);
                    translate([0, 0, -0.2])
                        rounded_rect(54.1 + tol, 54.0 + tol, 6.4, 4.2);
                    // Bottom cable/port exit notch
                    translate([0, -28.0, 3.0]) cube([24, 5.0, 6.6], center = true);
                }
            }

            // CoreS3 DinBase 4x Hanging-Ear Standoff Pillars (30 mm L/R x 62 mm T/B, 26.0 mm from screen glass, Ø2.8 mm M3 pilot!)
            // Top two pillars (Y=+42.5) get a clean 45°-chamfered flat along the clock PCB cavity (Y <= +45.2) for Z = 0..-5 mm!
            difference() {
                for (sx = [-1, 1], sy = [-1, 1]) {
                    translate([cores3_pos[0] + sx * 15.0, cores3_pos[1] + sy * 31.0, -26.0]) {
                        difference() {
                            cylinder(h = 26.3, d = 7.0);
                            // M3 self-tapping pilot hole (12 mm deep at tip)
                            translate([0, 0, -0.2])
                                cylinder(h = 12.2, d = 2.8);
                        }
                    }
                }
                // Keep 4-Digit Clock 40x20 PCB + back solder pins 100% clear down to Z = -8.5 mm
                translate([clock_pos[0] - 2.2, clock_pos[1], -4.25])
                    cube([40.4 + tol, 20.4 + tol, 8.7], center = true);
                hull() {
                    translate([clock_pos[0] - 2.2, clock_pos[1], -8.5])
                        cube([40.4 + tol, 20.4 + tol, 0.2], center = true);
                    translate([clock_pos[0] - 2.2, clock_pos[1] + 1.2, -9.7])
                        cube([40.4 + tol, 20.4 + tol, 0.2], center = true);
                }
            }

            // 4-Digit Clock mount (104030003: 40x20 Grove PCB, Grove on right/+X, 7.0 mm display -> 4.0 mm standoffs = flush front!)
            // Display is 2.8 mm from Grove end / 7.2 mm other end -> PCB center shifted -2.2 mm X; NO cage!
            translate([clock_pos[0] - 2.2, clock_pos[1], 0])
                grove_40x20_mount(spacer_h = 4.0, grove_dir = 1, peg_d = clock_peg_d);

            // 5-LED Strip mount (Kitronik 35129: 34.3x10.25 mm PCB shifted +1.125 mm Y -> Y = 56.5..66.75; NO cage!)
            // Keeps 2x Ø1.7 mm top locating pins + adds 2x 1.6 mm M2 clamp bosses along bottom edge (reuses extra 7x12.5 mm clamp tabs!)
            translate([led5_pos[0], led5_pos[1] + 1.125, 0]) {
                for (sx = [-1, 1]) {
                    translate([sx * 8.575, 10.25/2 - 2.0, -3.2])
                        cylinder(h = 3.5, d = 1.7, $fn = 24);
                    // Bottom-edge M2 clamp bosses (Y_rel = -8.625 -> world Y = 53.0, 3.5 mm past PCB edge; tongue clears locating pins!)
                    translate([sx * 9.0, -(10.25/2 + 3.5), -1.6])
                        cylinder(h = 1.9, d = 5.8, $fn = 24);
                }
            }

            // 10-LED Stick mount (104020131: 80x10 mm PCB, rear Grove plug at left/-X end; NO cage!)
            // 2x staggered 1.6 mm M2 clamp bosses (top-left clear of Grove plug, top-right) + right-end alignment stop nib!
            // (top-right moved from the bottom/south edge to clear blue Simon's 26°-rotated plug route)
            translate([ledstick_pos[0], ledstick_pos[1], 0]) {
                // Top-left clamp boss (X_rel = -16 -> 24 mm from left edge, clear of rear Grove plug!)
                translate([-16.0,  (10.0/2 + 3.5), -1.6])
                    cylinder(h = 1.9, d = 5.8, $fn = 24);
                // Top-right clamp boss (X_rel = +22 -> 18 mm from right edge; moved from south edge!)
                translate([ 22.0,  (10.0/2 + 3.5), -1.6])
                    cylinder(h = 1.9, d = 5.8, $fn = 24);
                // Right-end alignment stop nib (butts cleanly against right PCB edge at +40.2 mm)
                translate([40.0 + tol/2 + 1.1, 0, -1.0])
                    cube([2.0, 5.0, 2.3], center = true);
            }

            // Simon 3x LED Buttons: 15x12 mm switch base seats 2.0 mm into faceplate pocket -> PCB sits at -2.0 mm!
            // 2.0 mm hollow M2 screw posts (+ 1.6 mm blind = 3.6 mm thread -> M2x5 screws, zero sleeves!)
            // Buttons sit +2.5 mm proud unpressed / +1.0 mm pressed; Ø4.6 mm pegs extend 2.2 mm past posts to engage PCB!
            for (b = [btn_red_pos, btn_yel_pos, btn_blu_pos]) {
                translate([b[0], b[1], 0])
                    rotate([0, 0, simon_ang])
                        grove_40x20_mount(spacer_h = 2.0, grove_dir = 1);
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

            // FH206 Patch Header friction-fit underside collar + keypad-side (+X) M2 set-screw boss
            // Thickens +X wall to 5.5 mm for a horizontal Ø1.9 mm M2 set screw (M2x6 or M2x8) pinching the 2x6 header body!
            translate([patch_pos[0], patch_pos[1], 0]) {
                difference() {
                    union() {
                        rect_cradle(15.8 + tol, 5.25 + tol, wall = 2.2, h = 6.5, notch_side = "none");
                        // Extended keypad-side (+X) set-screw boss (X_rel = +8.0..+13.5 -> 5.5 mm total thread length!)
                        translate([(15.8 + tol)/2 + 5.5/2, 0, -6.5/2])
                            cube([5.5, 5.25 + tol + 4.4, 6.5], center = true);
                    }
                    // Horizontal M2 set-screw pilot hole from keypad side (+X) at Z = -3.0 mm (prints support-free!)
                    translate([(15.8 + tol)/2 + 2.75, 0, -3.0])
                        rotate([0, 90, 0])
                            cylinder(h = 7.0, d = 1.9, center = true, $fn = 24);
                }
            }

            // Morse 8mm Chainable RGB LED V2.0 (104020048: 20x40 mm vertical PCB, flush at Z=0, NO cage!)
            // 4-point side mount (both ends have rear IN/OUT Grove sockets; IN at top):
            //   - Top 2x M2 blind screw pilots at [±10, +10] (subtracted below)
            //   - Bottom 2x Ø4.6 mm registration half-circle pegs at [±10, -10] (extend 2.2 mm below Z=0 to engage 1.6 mm PCB)
            translate([morse_led_pos[0], morse_led_pos[1], 0]) {
                for (sx = [-1, 1]) {
                    translate([sx * 10.0, -10.0, -2.2])
                        cylinder(h = 2.5, d = 4.6, $fn = 24);
                }
            }

            // Morse TX Mech Keycap mount (20x20 mm PCB shifted -1.0 mm Y: 1 mm top / 3 mm bottom around 16x16 opening)
            // 2x hollow Ø5.4 mm M2 screw posts at 20.0 mm centers (1.8 mm spacer + 1.6 mm blind = 3.4 mm -> M2x5 screws exact!)
            translate([morse_btn_pos[0], morse_btn_pos[1] - 1.0, 0]) {
                for (sx = [-1, 1]) {
                    translate([sx * 10.0, 0, -1.8]) cylinder(h = 2.1, d = 5.4, $fn = 24);
                }
                // Low top/bottom guide rails keep PCB aligned while starting M2 screws
                translate([0,  11.0, -1.8]) cube([14.0, 1.6, 3.6], center = true);
                translate([0, -11.0, -1.8]) cube([14.0, 1.6, 3.6], center = true);
            }

            // Grove DRV2605L Haptic Motor underside mount (105020011: verified 40x20 mm Grove PCB, flat at 0.0 mm -> M2x8 + 4.5 mm sleeves!)
            translate([haptic_pos[0], haptic_pos[1], 0])
                grove_40x20_mount(spacer_h = 0.0, grove_dir = -1);

            // Front-Center Reed Switch mount (101020038: 20x20 mm PCB flush at Z = 0, CT10 & Grove facing down!)
            // 2x M2 screw ears on left/right ([±10, 0], pilots subtracted below) + 2x Ø4.6 mm top/bottom half-circle pegs clipped to 20x20 footprint
            translate([reed_pos[0], reed_pos[1], 0]) {
                intersection() {
                    union() {
                        for (sy = [-1, 1]) {
                            translate([0, sy * 10.0, -2.2])
                                cylinder(h = 2.5, d = 4.6, $fn = 24);
                        }
                    }
                    translate([0, 0, -2.0])
                        cube([20.0, 20.0, 6.0], center = true);
                }
            }

            // 12-Key Keypad underside retention cradle (60x80 mm PCB recessed 2.0 mm into faceplate -> PCB back at Z = +0.4 mm!)
            // Bottom 18 mm Grove connector notch & 4x corner clamp-tab channels are cleanly carved through cradle & plate in faceplate_cutouts()
            translate([keypad_pos[0], keypad_pos[1], 0])
                rect_cradle(60.2 + tol, 80.2 + tol, wall = 2.0, h = 4.0, notch_side = "none");
        }

        // Through-cutouts
        translate([0, 0, plate_t/2]) faceplate_cutouts();

        // Blind Ø1.9 mm M2 screw pilot holes (safe >=1.0-1.4 mm front faceplate skin untouched!)
        // 1) Simon 3x LED Buttons (2.0 mm post + 1.6 mm blind = 3.6 mm thread -> M2x5 mm screws exact!)
        for (b = [btn_red_pos, btn_yel_pos, btn_blu_pos]) {
            translate([b[0], b[1], 0])
                rotate([0, 0, simon_ang])
                    grove_40x20_pilots(spacer_h = 2.0, grove_dir = 1, blind_in_plate = 1.6);
        }
        // 2) Morse TX 2x M2 screw posts at 20 mm centers (1.8 mm post + 1.6 mm blind = 3.4 mm thread -> M2x5 mm screws exact!)
        for (sx = [-1, 1]) {
            translate([morse_btn_pos[0] + sx * 10.0, morse_btn_pos[1] - 1.0, -2.0])
                cylinder(h = 3.6, d = 1.9, $fn = 24);
        }
        // 3) Haptic Motor 3x M2 screw holes (0.0 mm flat + 2.1 mm blind -> M2x4 mm w/ washer or M2x3 mm!)
        translate([haptic_pos[0], haptic_pos[1], 0])
            grove_40x20_pilots(spacer_h = 0.0, grove_dir = -1, blind_in_plate = 2.1);
        // 4) Keypad 4x corner M2 clamp bosses (seat at Z = +0.4 -> 1.8 mm blind thread to Z = +2.2, leaves 0.8 mm front skin!)
        //    Fasten w/ 2.2 mm clamp tabs + M2x4 mm screws (or 3.2 mm clamp tabs + M2x5 mm screws exact!)
        for (sx = [-1, 1], sy = [-1, 1]) {
            translate([keypad_pos[0] + sx * 24.0, keypad_pos[1] + sy * 43.8, 0.2])
                cylinder(h = 2.0, d = 1.9, $fn = 24);
        }
        // 5) Morse 8mm RGB LED top 2x M2 screw eyes at [±10, +10] (flush PCB at Z = 0 -> 2.1 mm blind thread, M2x3 or M2x4 w/ washer!)
        for (sx = [-1, 1]) {
            translate([morse_led_pos[0] + sx * 10.0, morse_led_pos[1] + 10.0, -0.2])
                cylinder(h = 2.3, d = 1.9, $fn = 24);
        }
        // 6) 4-Digit Clock 3x M2 screw posts (4.0 mm post + 1.6 mm blind = 5.6 mm thread -> M2x6 or M2x8 w/ washer; 0.8 mm clear of VH96 inlay!)
        translate([clock_pos[0] - 2.2, clock_pos[1], 0])
            grove_40x20_pilots(spacer_h = 4.0, grove_dir = 1, blind_in_plate = 1.6);
        // 7) 5-LED Strip 2x bottom-edge M2 clamp bosses (1.6 mm boss + 1.6 mm blind = 3.2 mm thread -> M2x5 w/ 2.2 mm tabs or M2x6 w/ 3.2 mm tabs!)
        for (sx = [-1, 1]) {
            translate([led5_pos[0] + sx * 9.0, led5_pos[1] + 1.125 - (10.25/2 + 3.5), -1.8])
                cylinder(h = 3.4, d = 1.9, $fn = 24);
        }
        // 8) 10-LED Stick 2x staggered M2 clamp bosses (1.6 mm boss + 1.6 mm blind = 3.2 mm thread -> M2x5 w/ 2.2 mm tabs or M2x6 w/ 3.2 mm tabs!)
        translate([ledstick_pos[0] - 16.0, ledstick_pos[1] + (10.0/2 + 3.5), -1.8])
            cylinder(h = 3.4, d = 1.9, $fn = 24);
        translate([ledstick_pos[0] + 22.0, ledstick_pos[1] + (10.0/2 + 3.5), -1.8])
            cylinder(h = 3.4, d = 1.9, $fn = 24);
        // 9) Front-Center Reed Switch 2x left/right M2 screw ears at [±10, 0] (flush PCB at Z = 0 -> 2.1 mm blind thread, M2x3 or M2x4 w/ washer!)
        for (sx = [-1, 1]) {
            translate([reed_pos[0] + sx * 10.0, reed_pos[1], -0.2])
                cylinder(h = 2.3, d = 1.9, $fn = 24);
        }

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
// --- BOTTOM ENCLOSURE (Bottom OLED + CoreS3 Power Plunger + Relieved Lid Rim) ---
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

        // Stepped outer rabbet rim around top of box (extra box_rim_relief keeps existing lid from binding!)
        translate([0, 0, box_h - lid_step_h])
            difference() {
                rounded_rect(box_w + 2, box_d + 2, lid_step_h + 1, corner_r + 1);
                rounded_rect(box_w - rim_step_w*2 - box_rim_relief*2, box_d - rim_step_w*2 - box_rim_relief*2, lid_step_h + 2, corner_r - rim_step_w - box_rim_relief);
            }
        // 0.8 mm 45° lead-in bevel at top of stepped rim so lid self-centers cleanly
        hull() {
            translate([0, 0, box_h - 0.8])
                difference() {
                    rounded_rect(box_w + 2, box_d + 2, 0.1, corner_r + 1);
                    rounded_rect(box_w - rim_step_w*2 - box_rim_relief*2, box_d - rim_step_w*2 - box_rim_relief*2, 0.2, corner_r - rim_step_w - box_rim_relief);
                }
            translate([0, 0, box_h + 0.05])
                difference() {
                    rounded_rect(box_w + 2, box_d + 2, 0.1, corner_r + 1);
                    rounded_rect(box_w - rim_step_w*2 - box_rim_relief*2 - 1.6, box_d - rim_step_w*2 - box_rim_relief*2 - 1.6, 0.2, corner_r - rim_step_w - box_rim_relief - 0.8);
                }
        }

        // Bottom-mounted 0.96" OLED bay pocket (42 x 24 mm, drops floor from 1.6 -> 1.0 mm so glass starts at Z = 1.0 mm!)
        translate([bottom_oled_pos[0], bottom_oled_pos[1], bottom_oled_floor_t])
            rounded_rect(42.0, 24.0, 2.0, 2.0);
        // Bottom-mounted 0.96" OLED window (Option A: active-area bezel 22.6 x 12.0 mm, glass seats at Z = 1.0 mm)
        translate([bottom_oled_pos[0] + bottom_oled_win_offset[0], bottom_oled_pos[1] + bottom_oled_win_offset[1], 0]) {
            // Active-area viewing window
            translate([0, 0, floor_t/2])
                cube([bottom_oled_win_w + tol, bottom_oled_win_h + tol, floor_t * 3], center = true);
            // Exterior 45° chamfered bezel (z = 0..0.4 -> 0.6 mm straight lip up to glass at Z = 1.0)
            hull() {
                translate([0, 0, -0.05])
                    cube([bottom_oled_win_w + 0.8 + tol, bottom_oled_win_h + 0.8 + tol, 0.1], center = true);
                translate([0, 0, 0.4])
                    cube([bottom_oled_win_w + tol, bottom_oled_win_h + tol, 0.1], center = true);
            }
        }

        // 4x Bottom Corner Recesses for stick-on rubber bumper feet (0.6 mm deep -> leaves 1.0 mm solid floor under feet!)
        // Keeps bottom_box 100% flat on build plate (zero supports) while protecting OLED glass!
        for (sx = [-1, 1], sy = [-1, 1]) {
            translate([sx * (box_w/2 - 14), sy * (box_d/2 - 14), -0.1])
                cylinder(h = 0.7, d = 12.4);
        }

        // CoreS3 left-side BtnPWR plunger slot (7.2 mm Y x 5.0 mm Z through outer wall)
        translate([-box_w/2 + wall_t/2, cores3_btnpwr_y, cores3_btnpwr_z])
            rotate([0, 90, 0])
                linear_extrude(height = wall_t + 2.0, center = true)
                    offset(r = 1.2) square([5.0 - 2.4, 7.2 - 2.4], center = true);

        // CoreS3 left-side USB-C cable pass-through slot (15 mm Y x 7 mm Z through outer wall;
        //   Z = 34.5..41.5 sits fully below the lid seam at 45.5 so the printed lid needs no notch!)
        translate([-box_w/2 + wall_t/2, cores3_usb_y, cores3_usb_z])
            rotate([0, 90, 0])
                linear_extrude(height = wall_t + 2.0, center = true)
                    offset(r = 1.2) square([7.0 - 2.4, 15.0 - 2.4], center = true);

        // Bottom OLED standard 40x20 Grove PCB M2 pilot holes (stop at Z = 1.0 mm bay floor -> 1.0 mm solid skin!)
        translate([bottom_oled_pos[0], bottom_oled_pos[1], bottom_oled_floor_t])
            rotate([0, 0, bottom_oled_mount_rot])
                mirror([0, 0, 1])
                    grove_40x20_pilots(spacer_h = bottom_oled_spacer_h, grove_dir = bottom_oled_grove_dir, blind_in_plate = 0.0, skip_north_post = bottom_oled_skip_north_post);
    }

    // Internal CoreS3 BtnPWR plunger guide boss (10 mm deep, 45° self-supporting gusset underneath — zero supports!)
    translate([-box_w/2 + wall_t, cores3_btnpwr_y, cores3_btnpwr_z]) {
        difference() {
            hull() {
                translate([5.0, 0, 0])
                    cube([10.0, 12.4, 9.6], center = true);
                translate([0.2, 0, -10.5])
                    cube([0.4, 12.4, 1.0], center = true);
            }
            // Matching anti-rotation slot (7.2 mm Y x 5.0 mm Z)
            translate([5.0, 0, 0])
                rotate([0, 90, 0])
                    linear_extrude(height = 12.0, center = true)
                        offset(r = 1.2) square([5.0 - 2.4, 7.2 - 2.4], center = true);
        }
    }

    // 4x Corner M3 Screw Bosses (top-anchored brackets w/ 45° support-free gusset into walls, flush with box_h)
    for (sx = [-1, 1], sy = [-1, 1]) {
        translate([sx * boss_x, sy * boss_y, 0])
            difference() {
                hull() {
                    translate([0, 0, box_h - 17.0])
                        cylinder(h = 16.9, d = 8.4);
                    translate([sx * 4.0, sy * 4.0, box_h - 28.0])
                        cylinder(h = 1.0, d = 2.0);
                }
                translate([0, 0, box_h - 15.0])
                    cylinder(h = 16.0, d = 2.8);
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

    // Bottom OLED standard 40x20 mm Grove PCB mount (no cage! 2x M2 posts — north removed — + 3x Ø4.13 mm registration pegs -> 15.87 mm gap)
    // Own difference() after cavity cut so posts rise cleanly from bay floor Z=1.0 AND pilots drill 2.0 mm deep (to Z=1.0)!
    translate([bottom_oled_pos[0], bottom_oled_pos[1], bottom_oled_floor_t])
        rotate([0, 0, bottom_oled_mount_rot])
            mirror([0, 0, 1])
                difference() {
                    grove_40x20_mount(spacer_h = bottom_oled_spacer_h, grove_dir = bottom_oled_grove_dir, peg_d = bottom_oled_peg_d, side_post_clip_y = bottom_oled_post_clip_y, skip_north_post = bottom_oled_skip_north_post);
                    grove_40x20_pilots(spacer_h = bottom_oled_spacer_h, grove_dir = bottom_oled_grove_dir, blind_in_plate = 0.2, skip_north_post = bottom_oled_skip_north_post);
                }

    // Internal Grove Hub / EXT.IO2 / DRV2605L Floor Standoffs (restored; clear of bottom OLED!)
    for (i = [0 : 3]) {
        translate([-66 + i * 44, -46, floor_t + 5])
            grove_standoffs(20, 0, 5.2);
    }
}

// ============================================================================
// --- CORES3 LEFT-SIDE POWER BUTTON PLUNGER (Support-Free, Captive Flange) ---
// ============================================================================
module power_plunger(print_orientation = false) {
    // World X span when seated in bottom_box:
    //   outer cap tip: -120.5 mm (2.5 mm proud of left wall at -118.0 mm)
    //   retaining flange: -103.5..-101.5 mm (just inside guide boss at -104.0 mm, prevents falling out!)
    //   pusher pad face: -93.8 mm (~0.75 mm clear of CoreS3 left wall at -93.05 mm)
    // Bottom face (Z_local = -2.2) is flat across shaft, retaining flange, and pusher pad so it prints 100% flat & support-free!
    total_len = 26.7;
    if (print_orientation) {
        // Already flat on Z_local = -2.2 (wide 6.6 mm face down on PEI bed!)
        translate([-total_len/2, 0, 2.2])
            power_plunger(false);
    } else {
        union() {
            // Outer button cap + main anti-rotation shaft (6.6 mm Y x 4.4 mm Z rounded rect)
            translate([0, 0, 0])
                rotate([0, 90, 0])
                    linear_extrude(height = total_len)
                        offset(r = 1.0) square([4.4 - 2.0, 6.6 - 2.0], center = true);
            // Captive internal retaining flange (11.0 mm Y x 6.4 mm Z, flush bottom at Z=-2.2 -> protrudes +2.0 top, ±2.2 sides!)
            translate([17.0, 0, 1.0])
                rotate([0, 90, 0])
                    linear_extrude(height = 2.0)
                        offset(r = 1.0) square([6.4 - 2.0, 11.0 - 2.0], center = true);
            // Slightly broader inner pusher pad face (7.0 mm Y x 4.8 mm Z, flush bottom at Z=-2.2, covers BtnPWR 10–17 mm span)
            translate([25.2, 0, 0.2])
                rotate([0, 90, 0])
                    linear_extrude(height = 1.5)
                        offset(r = 0.8) square([4.8 - 1.6, 7.0 - 1.6], center = true);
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

        // Lower skirt cavity (slips cleanly over BOTH bottom_box stepped rim AND 3 mm faceplate!)
        translate([0, 0, -0.1])
            rounded_rect(skirt_inner_w, skirt_inner_d, lid_step_h + plate_t + 0.4, skirt_inner_r);

        // Main upper lid interior cavity (lid_inner_h clearance above top of faceplate)
        translate([0, 0, lid_step_h + plate_t])
            rounded_rect(box_w - lid_wall_t*2, box_d - lid_wall_t*2, lid_inner_h, corner_r - lid_wall_t);

        // Centered debossed VH96 logo on top exterior face (prints top-down with clean 0.8 mm bridging)
        if (lid_logo_enabled) {
            translate([0, 0, total_lid_h - lid_logo_depth])
                linear_extrude(height = lid_logo_depth + 0.1)
                    lid_logo_2d();
        }

        // Front-center finger-lift notch on exterior bottom edge
        translate([0, -box_d/2, 0])
            hull() {
                translate([-14, 0, 0]) sphere(r = 3.0);
                translate([ 14, 0, 0]) sphere(r = 3.0);
            }
    }

    // Internal Front-Center Reed Trigger Magnet Boss
    // Sits at z = lid_step_h + plate_t + 0.5 (clears top_faceplate by 0.5 mm!) directly over front reed switch
    reed_gusset_z = min(20.0, lid_inner_h - 2.0);
    translate([reed_x, -(box_d/2 - lid_wall_t - 5.5), lid_step_h + plate_t + 0.5]) {
        difference() {
            // 36° self-supporting gusset attached to inside front wall of lid (prints support-free upside down!)
            hull() {
                translate([0, 0, 2.5]) cube([14.0, 12.0, 5.0], center = true);
                translate([0, -5.5, reed_gusset_z]) cube([14.0, 1.0, 2.0], center = true);
            }
            // Drop-in magnet pocket facing down toward reed switch
            translate([0, 0.5, -0.1])
                cylinder(h = magnet_h + 0.2, d = magnet_d);
        }
    }

    // Internal Front Closure Catch Magnet Lugs (aligned with box lugs at x = ±32, clears faceplate!)
    catch_gusset_z = min(18.0, lid_inner_h - 2.0);
    for (sx = [-1, 1]) {
        translate([sx * catch_mag_x, -(box_d/2 - lid_wall_t - 4.5), lid_step_h + plate_t + 0.5]) {
            difference() {
                hull() {
                    translate([0, 0, 2.5]) cube([9.5, 9.5, 5.0], center = true);
                    translate([0, -4.5, catch_gusset_z]) cube([9.5, 1.0, 2.0], center = true);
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
    // Smooth top face (no index line since 20-detent encoder does not align to 24-LED dial)
    knob_d  = 22.0;
    knob_h  = 15.0;
    bevel_h = 1.6;
    shaft_d = 6.04;               // Tight press-fit on Ø6.0 mm metal shaft (was 6.25 mm)
    flat_x  = 1.48;               // Tight 4.50 mm flat-to-back press-fit (was 4.78 mm)

    rotate([print_orientation ? 180 : 0, 0, 0])
    translate([0, 0, print_orientation ? -knob_h : 0])
    difference() {
        union() {
            // Main cylindrical body with chamfered top & subtle bottom edge relief
            cylinder(h = knob_h - bevel_h, d = knob_d);
            translate([0, 0, knob_h - bevel_h])
                cylinder(h = bevel_h, d1 = knob_d, d2 = knob_d - bevel_h * 2);
        }

        // 24 crisp perimeter grip flutes
        for (i = [0 : 23]) {
            rotate([0, 0, i * 15])
                translate([knob_d/2 + 0.35, 0, -0.5])
                    cylinder(h = knob_h + 1.0, d = 1.8, $fn = 16);
        }

        // Underside M7 panel-nut clearance skirt (Ø14.2 x 3.0 mm + 45° support-free ceiling taper)
        translate([0, 0, -0.1])
            cylinder(h = 3.1, d = 14.2);
        translate([0, 0, 2.95])
            cylinder(h = 2.05, d1 = 14.2, d2 = 10.2);

        // Lead-in chamfer into D-shaft bore for clean press-fit start
        translate([0, 0, 4.95])
            cylinder(h = 0.7, d1 = 7.2, d2 = shaft_d);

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
    pin_d = 2.65; // Reduced from 3.05 -> free-pivoting inside horizontal Ø3.3 mm FDM bores
    pin_l = 31.2; // Clears 28.8 mm knuckle stack + 2.4 mm for press-fit keeper cap
    head_d = 6.4;
    head_t = 2.2;
    flat_cut = 0.20;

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
            cylinder(h = 2.3, d = 2.65, $fn = 32);
    }
}

module lid_deboss_test_base() {
    // Micro ~1.3g lid tone-on-tone swatch (32x44x0.8 mm, 4 layers at 0.20 mm, pre-flipped face-down!)
    // Tests exact 11.5 mm width of the "H" vertical bar across 3 zero-support single-filament styles:
    //   Row 1: 0.2 mm (1-layer) solid micro-deboss
    //   Row 2: 0.4 mm (2-layer) solid shallow deboss
    //   Row 3: Flush 0.4 mm alternate-surface-pattern insert (zero bridging — override bottom pattern in slicer!)
    difference() {
        rounded_rect(32.0, 44.0, 0.8, 2.5);

        // Row labels "1", "2", "3" (0.2 mm deep, mirrored in Y so upright when flipped off PEI)
        translate([0, 0, -0.05])
            linear_extrude(height = 0.25)
                mirror([0, 1]) {
                    translate([-11.0,  13.5]) text("1", size = 5.0, halign = "center", valign = "center", font = logo_font);
                    translate([-11.0,   0.0]) text("2", size = 5.0, halign = "center", valign = "center", font = logo_font);
                    translate([-11.0, -13.5]) text("3", size = 5.0, halign = "center", valign = "center", font = logo_font);
                }

        // Row 1: 0.2 mm (1 layer) solid deboss (11.5 mm span = exact H vertical stroke)
        translate([0, 0, -0.05])
            linear_extrude(height = 0.25)
                mirror([0, 1])
                    translate([3.5, 13.5])
                        square([18.0, 11.5], center = true);

        // Row 2: 0.4 mm (2 layers) solid deboss (11.5 mm span = exact H vertical stroke)
        translate([0, 0, -0.05])
            linear_extrude(height = 0.45)
                mirror([0, 1])
                    translate([3.5, 0.0])
                        square([18.0, 11.5], center = true);

        // Row 3: 0.4 mm pocket for flush alternate-surface-pattern part (paired in vh96_lid_deboss_test.3mf)
        translate([0, 0, -0.05])
            linear_extrude(height = 0.45)
                mirror([0, 1])
                    translate([3.5, -13.5])
                        square([18.0, 11.5], center = true);
    }
}

module lid_deboss_test_pattern() {
    // Companion 0.4 mm flush insert for Row 3 (assign same filament, change Bottom Surface Pattern in slicer!)
    linear_extrude(height = 0.4)
        mirror([0, 1])
            translate([3.5, -13.5])
                square([18.0, 11.5], center = true);
}

module lid_deboss_test() {
    lid_deboss_test_base();
}

module knob_and_pins() {
    // Rotary knob (top-down at origin) + 2x horizontal hinge pins + 2x keeper caps + mini deboss swatch
    rotary_knob(true);
    translate([-16, 18, 0]) single_hinge_pin();
    translate([-16, 28, 0]) single_hinge_pin();
    translate([22, 18, 0])  single_hinge_cap();
    translate([22, 28, 0])  single_hinge_cap();
    translate([0, -40, 0])  lid_deboss_test();
}

module hinge_pins() {
    // Standalone 2x horizontal hinge pins (Ø2.65 mm) + 2x keeper caps (~5 min print)
    translate([-16,  5, 0]) single_hinge_pin();
    translate([-16, -5, 0]) single_hinge_pin();
    translate([ 22,  5, 0]) single_hinge_cap();
    translate([ 22, -5, 0]) single_hinge_cap();
}

// ============================================================================
// --- PRINTABLE HARDWARE CLIPS & M2x8 SPACER SLEEVES (~2.5g PLA, Support-Free) ---
// Lets you fasten EVERY faceplate PCB with your existing M2x8 mm metal screws
// without buying short screws or poking through the 3.0 mm faceplate!
//   - 4x Keypad Corner Clamp Tabs (12.5x7.0x3.5 mm): M2x8 -> 3.5 clip + 1.6 boss + 2.9 thread
//   - 14x 3.5 mm Sleeves (Ø5.2 OD): 3x Simon buttons (9) + Morse TX (2) + 3 spares
//   - 5x  4.5 mm Sleeves (Ø5.6 OD): Haptic motor (3) + 2 spares (wider & taller so easy to spot)
// ============================================================================
module hardware_clips() {
    // 4x Keypad corner clamp tabs (2.2 mm thick for M2x5 mm screws: 2.2 clip + 2.8 thread in 3.2 mm boss/plate!)
    for (i = [0 : 3]) {
        translate([-18 + i * 12, 16, 0]) {
            difference() {
                rounded_rect(7.0, 12.5, 2.2, 1.5);
                translate([0, -2.75, -0.1])
                    cylinder(h = 2.4, d = 2.3, $fn = 24);
            }
        }
    }
    // 4x Optional 3.2 mm thick keypad clamp tabs (if using M2x6 mm screws instead of M2x5 mm!)
    for (i = [0 : 3]) {
        translate([-18 + i * 12, 0, 0]) {
            difference() {
                rounded_rect(7.0, 12.5, 3.2, 1.5);
                translate([0, -2.75, -0.1])
                    cylinder(h = 3.4, d = 2.3, $fn = 24);
            }
        }
    }
}

// ============================================================================
// --- 24-LED RING TO ENCODER 4.5 mm DIAL SPACER (Ø26 mm OD, Support-Free) ---
// Sits between the back of the 24-LED Ring PCB (104030013) and the Rotary
// Encoder PCB (111020001). Stays inside R = 13 mm to clear rear MY9221 ICs;
// 15.9x15.9 mm center cutout clears the 15 mm encoder body in any orientation.
// 4x Ø2.3 mm M2 holes at 20 mm C-C (0/90/180/270 deg):
//   - Encoder axis: M2x10 + M2 washer through encoder PCB + spacer + ring PCB
//   - Ring-only axis: M2x8 + M2 washer through spacer + ring PCB
// ============================================================================
module dial_spacer() {
    spacer_t = 4.5;
    difference() {
        cylinder(h = spacer_t, d = 26.0, $fn = 64);
        // Center cutout accommodating 15+ mm encoder body in either 0° or 90° orientation
        translate([0, 0, -0.2])
            rounded_rect(15.65 + tol, 15.65 + tol, spacer_t + 0.4, 1.0);
        // 4x M2 clearance holes at 20.0 mm C-C (0/90/180/270 deg)
        for (ang = [0, 90, 180, 270]) {
            translate([10.0 * cos(ang), 10.0 * sin(ang), -0.2])
                cylinder(h = spacer_t + 0.4, d = 2.3, $fn = 24);
        }
    }
}

// ============================================================================
// --- M5STACK DINBASE BOTTOM FLAT-BASE SPACER (40x25x3 mm, Support-Free) ---
// Countersunk-screw spacer that turns the DinBase's uneven underside (rail
// feet, hanging ears, recessed nut pockets) into one flat breadboard face.
// Mounts to the CoreS3 DinBase (K128) via the 2 embedded M3 copper nuts
// (24 mm C-C per official drawing + user measurement):
//   - Top face (z = 3.0): contacts the DinBase nut bosses
//   - Bottom face (z = 0): the flat base — 2x countersinks bury M3 flat
//     heads ISO 7046 flush (Ø6.6 x 90-deg, 1.7 mm), leaving a clean surface
//     for adhesive-mounted or screwed-down breadboard
//     -> Needs M3x20 (or 22) FLAT-HEAD screws, not the kit's cap heads
//   - 2x Ø3.2 mm M3 clearance holes at 24.0 mm C-C along the 40 mm axis
// ============================================================================
module din_base_mount_plate(din_slot = false) {
    plate_l = 40.0;
    plate_w = 25.0;
    plate_h = 3.0;
    hole_cc = 24.0;   // DinBase bottom copper-nut spacing
    hole_d  = 3.2;    // M3 clearance per official DinBase drawing
    csk_d   = 6.6;    // ISO 7046 M3 flat head Ø5.6..6.0 + fit margin
    csk_h   = csk_d/2 - hole_d/2;   // 45-deg half-angle -> 1.7 mm deep at 90-deg
    difference() {
        rounded_rect(plate_l, plate_w, plate_h, 2.5);
        for (sx = [-1, 1]) {
            // Through clearance (spans full height)
            translate([sx * hole_cc/2, 0, -0.1])
                cylinder(h = plate_h + 0.2, d = hole_d, $fn = 32);
            // Countersink cone from the flat breadboard face (z = 0)
            translate([sx * hole_cc/2, 0, -0.01])
                cylinder(h = csk_h + 0.01, d1 = csk_d, d2 = hole_d, $fn = 48);
        }
        if (din_slot) {
            // Clear the base's 35 mm DIN rail slot so the base stays rail-compatible
            translate([0, 0, -0.1])
                cube([27.4, 8.2, plate_h + 0.2], center = true);
        }
    }
}

module mini_fit_test() {
    // Ultra-tiny ~4g 2-piece FULL-THICKNESS (3.0 mm) dry-fit test (pre-flipped face-down at Z=0!)
    //   Piece 1 (Left, 24x24x3.0 mm):  Encoder 1.6 mm thinned hub + Ø7.65 shaft + 1 mm bottom tooth notch
    //   Piece 2 (Right, 46x24x3.0 mm): Simon Ø9.15 hole + 15.85x12.85x2.0 mm pocket + 2.0 mm M2 posts + pegs
    translate([0, 0, plate_t]) rotate([180, 0, 0]) {
        // Piece 1: Encoder 12.4x15.9 mm rectangular pocket + 1 mm bottom tooth notch (centered at X = -24)
        translate([-24.0, 0, 0])
        difference() {
            rounded_rect(24.0, 24.0, plate_t, 2.5);
            translate([0, 0, plate_t/2]) {
                cylinder(h = plate_t * 3, d = 7.4 + tol, center = true);
                // Step 1: 1.2 mm underside recess matching Ø45.65 mm LED ring depth (leaves 1.8 mm wall)
                translate([0, 0, -plate_t/2 + 0.55])
                    cylinder(h = 1.3, d = 21.5, center = true);
                // Step 2: Snug rectangular 12.4x15.9 mm pocket for 12.0x15.5 mm encoder base (0.5 mm deeper -> 1.3 mm hub)
                translate([0, 0, -plate_t/2 + 1.4])
                    cube([12.15 + tol, 15.65 + tol, 0.6], center = true);
                // Step 3: Blind 0.9 mm anti-rotation notch for 1 mm tooth (~5.6 mm from shaft center -> Y = -7.0..-4.6, 0.4 mm front skin)
                translate([0, -5.8, -plate_t/2 + 2.1])
                    cube([2.0, 2.4, 1.0], center = true);
            }
        }

        // Piece 2: Simon button recess + 2.0 mm M2 posts + taller pegs (centered at X = +18)
        translate([18.0, 0, 0])
        difference() {
            union() {
                rounded_rect(46.0, 24.0, plate_t, 2.5);
                grove_40x20_mount(spacer_h = 2.0, grove_dir = 1);
            }
            translate([0, 0, plate_t/2]) {
                cylinder(h = plate_t * 3, d = 8.9 + tol, center = true);
                translate([0, 0, -plate_t/2 + 0.95])
                    cube([15.6 + tol, 12.6 + tol, 2.1], center = true);
            }
            grove_40x20_pilots(spacer_h = 2.0, grove_dir = 1, blind_in_plate = 1.6);
        }
    }
}

// ============================================================================
// --- DIFFUSER INSERTS & PRINTED ACCESSORIES (All Flush on Z=0, White PETG) ---
// Tuned for opaque White PETG printed thin (0.6 mm = 3 layers at 0.20 mm)
// for even, zero-color-shift RGB diffusion without needing clear filament!
// ============================================================================
module diffuser_inserts() {
    diff_t = 0.6; // 3 layers at 0.20 mm -> bright, even RGB diffusion in White PETG

    // 1a. 10-LED Stick diffuser bar (fits 76.5x5.6 mm window, 0.6 mm thin)
    translate([0, 0, diff_t/2])
        cube([76.1, 5.3, diff_t], center = true);

    // 1b. 5-LED Strip diffuser bar (Kitronik 35129, fits 33.0x5.6 mm window, 0.6 mm thin)
    translate([-22, 16, diff_t/2])
        cube([32.6, 5.3, diff_t], center = true);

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
// --- SIMON 28° DRY-FIT PANEL (full-thickness: rotated boards, plugs, neighbors,
//     CoreS3 / plunger / USB alignment rig with debossed expect-markers) ---
// ============================================================================
module simon_dryfit() {
    // EXPLICIT dry-fit rig in PRINT coordinates (bed at z=0, cosmetic face up at 0.6;
    //   print x = local x, print y = -local y, print z = 3 - local z). No top_faceplate()
    //   clipping: every feature is written directly -> no stray pieces, no floating slivers.
    // All wall/boss openings are U-shaped to the bed: zero bridges, zero cantilevers.
    // Tests: 3x 28-rotated Simon islands (bores, posts, pegs, M2), plug clearances vs
    //   stick rail/5-LED pads/wall bands, plunger drop-in, USB-C plug pass, crosshairs.
    skin_t = 0.6;   // cosmetic skin on the bed (z 0..0.6)
    r28 = -28;      // board rotation: print Y mirrors local -> CCW 28 becomes CW
    // ---- skin slab ----
    difference() {
        translate([0.0, -24.75, skin_t/2])
            cube([236.0, 65.5, skin_t], center = true);       // print Y -57.5..8 (mirror of local)              // X -118..118, Y -8..57.5
        union() {
            // CoreS3 window (rounded, through)
            translate([-66.0, -11.5, -0.05])
                rounded_rect(50.1 + tol, 50.0 + tol, 1.2, 3.0);
            // Simon bores (bezel 8.9+tol) rotated r28, switch offset 0.635 along board +X' (print keeps x)
            for (b = [btn_red_pos, btn_yel_pos, btn_blu_pos])
                translate([b[0], -b[1], -0.05])
                    rotate([0, 0, r28])
                        translate([-0.635, 0, 0])
                            cylinder(h = 1.2, d = 8.9 + tol, $fn = 48);
            // M2 through-pilots
            for (b = [btn_red_pos, btn_yel_pos, btn_blu_pos])
                translate([b[0], -b[1], -0.05])
                    rotate([0, 0, r28])
                        for (p = [[10, 10], [10, -10], [-20, 0]])
                            translate([p[0], p[1], 0]) cylinder(h = 1.2, d = 1.9, $fn = 24);
            // PWR / USB crosshair markers (0.55 deep)
            translate([-93.8, -25.0, 0.325]) { cube([7.0, 0.8, 0.55], center = true); cube([0.8, 7.0, 0.55], center = true); }
            translate([-93.8, -9.0, 0.325]) { cube([7.0, 0.8, 0.55], center = true); cube([0.8, 6.0, 0.55], center = true); }
        }
    }
    // ---- Simon islands: posts (board top plane at print z 5.0) + pegs + pilots ----
    for (b = [btn_red_pos, btn_yel_pos, btn_blu_pos])
        translate([b[0], -b[1], 0]) rotate([0, 0, r28]) {
            for (p = [[10, 10], [10, -10], [-20, 0]]) {
                translate([p[0], p[1], 0]) cylinder(h = 5.05, d = 5.2, $fn = 24);
                translate([p[0], p[1], 0]) cylinder(h = 5.05, d = 1.9, $fn = 24);
            }
            for (q = [[-10, 10], [-10, -10]]) {
                translate([q[0], q[1], 0]) cylinder(h = 7.2, d = 4.6, $fn = 24);
            }
            // grove-end half-round peg, clipped to board footprint (z to board underside -1.6-0.2)
            intersection() {
                translate([20.0, 0, 0]) cylinder(h = 7.2, d = 4.6, $fn = 24);
                translate([0, 0, 3.6]) cube([40.2, 20.2, 7.2], center = true);
            }
        }
    // ---- CoreS3 cradle ring (seats module; glass rim = skin plane) ----
    translate([-66.0, -11.5, 0])
        difference() {
            rounded_rect(54.1 + tol + 4.0, 54.0 + tol + 4.0, 9.05, 6.2);
            translate([0, 0, 0.2]) rounded_rect(54.1 + tol, 54.0 + tol, 9.05, 4.2);
        }
    // ---- 5-LED clamp pads (red plug clearance reference) ----
    translate([-17.0, -53.0, 0]) cylinder(h = 2.7, d = 5.8, $fn = 24);
    translate([1.0, -53.0, 0]) cylinder(h = 2.7, d = 5.8, $fn = 24);
    // ---- keypad cradle north wall (real wall at print Y -9.7, 7.05 tall) ----
    translate([72.0, -9.7, 3.525]) cube([64.45, 2.0, 7.05], center = true);
    // ---- North-edge rail: stand-in for the 10-LED stick PCB underside ----
    translate([61.5, -56.5, 2.3]) cube([80.2, 2.0, 4.6], center = true);

    // ---- East: right box-wall band replica with blue plug pass-through (U open to bed) ----
    difference() {
        translate([116.25, -12.1, 4.6]) cube([4.5, 65.2, 9.2], center = true);
        translate([116.0, -9.0, 9.25])
            rotate([0, 90, 0]) linear_extrude(height = 6.0, center = true)
                offset(r = 1.2) square([16.1, 13.2], center = true);
    }
    // ---- West: left box-wall band replica with REAL BtnPWR + USB-C U-openings ----
    difference() {
        translate([-116.25, -12.1, 9.75]) cube([4.0, 65.2, 19.5], center = true);
        union() {
            translate([-116.0, -25.0, 7.25])
                rotate([0, 90, 0]) linear_extrude(height = 6.0, center = true)
                    offset(r = 1.2) square([12.1, 4.8], center = true);
            translate([-116.0, -9.0, 9.25])
                rotate([0, 90, 0]) linear_extrude(height = 6.0, center = true)
                    offset(r = 1.2) square([16.1, 13.2], center = true);
        }
    }
    // ---- BtnPWR plunger guide boss (plunger drops in from the cosmetic side) ----
    difference() {
        translate([-109.0, -25.0, 8.125]) cube([10.0, 12.4, 16.25], center = true);
        translate([-109.0, -25.0, 8.05])
            rotate([0, 90, 0]) linear_extrude(height = 12.0, center = true)
                offset(r = 1.2) square([13.7, 4.8], center = true);
    }
}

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

    // Simon 3x Horizontal LED Buttons (26°-rotated 40x20 PCBs)
    translate([btn_red_pos[0], btn_red_pos[1], z_base + 3])
        rotate([0, 0, simon_ang]) color("red", 0.75) cube([13, 13, 6], center = true);
    translate([btn_yel_pos[0], btn_yel_pos[1], z_base + 3])
        rotate([0, 0, simon_ang]) color("yellow", 0.75) cube([13, 13, 6], center = true);
    translate([btn_blu_pos[0], btn_blu_pos[1], z_base + 3])
        rotate([0, 0, simon_ang]) color("dodgerblue", 0.75) cube([13, 13, 6], center = true);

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

    // 12-Key Keypad (60x80 mm PCB, 54x65 mm window shifted +5 mm Y)
    translate([keypad_pos[0], keypad_pos[1] + 5.0, z_base])
        color("#9b59b6", 0.55) cube([54.0, 65.0, 1.5], center = true);
    label_tag([keypad_pos[0], keypad_pos[1] + 5.0], "12-KEY PAD", z_base + 5, 3.2);

    // Bottom 0.96" OLED ghost (40x20 PCB inside bottom_box + offset active screen visible underneath)
    translate([bottom_oled_pos[0], bottom_oled_pos[1], bottom_oled_floor_t + bottom_oled_spacer_h + 0.8])
        color("#16a34a", 0.35) cube([40.0, 20.0, 1.6], center = true);
    translate([bottom_oled_pos[0] + bottom_oled_win_offset[0], bottom_oled_pos[1] + bottom_oled_win_offset[1], -1.5])
        color("#00bcd4", 0.75) cube([bottom_oled_win_w, bottom_oled_win_h, 1.5], center = true);
    translate([bottom_oled_pos[0] + bottom_oled_win_offset[0], bottom_oled_pos[1] + bottom_oled_win_offset[1], -5])
        mirror([1, 0, 0])
            color("cyan")
                linear_extrude(0.4)
                    text("BOTTOM 0.96\" OLED", size = 3.2, halign = "center", valign = "center", font = inlay_font);

    // Front Reed Switch ghost (mounted flush to faceplate underside at reed_pos)
    translate([reed_pos[0], reed_pos[1], z_base - plate_t - 1.5])
        color("#e67e22", 0.8) cube([20, 20, 3], center = true);
}

// ============================================================================
// --- RENDER DISPATCH ---
// ============================================================================
if (part == "assembly") {
    color("#2c3e50") bottom_box();
    color("#ef4444") translate([-box_w/2 - 2.5, cores3_btnpwr_y, cores3_btnpwr_z]) power_plunger(false);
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
} else if (part == "power_plunger") {
    power_plunger(true);
} else if (part == "bottom_oled_dryfit") {
    // 1-layer (0.20 mm) dry-fit sheet reusing exact bottom_box OLED window, offset & 40x20 Grove hole/peg positions
    // Grove end (-X) marked with a small edge notch on the left!
    linear_extrude(height = 0.2)
        difference() {
            offset(r = 2.0) square([46.0, 26.0], center = true);
            // Exact OLED active-area window cutout (Option A: 22.6 x 12.0 + tol at bottom_oled_win_offset)
            translate(bottom_oled_win_offset)
                square([bottom_oled_win_w + tol, bottom_oled_win_h + tol], center = true);
            // 3x M2 screw hole centers (Ø1.9 mm)
            for (p = [
                [ bottom_oled_grove_dir * 10.0,  10.0],
                [ bottom_oled_grove_dir * 10.0, -10.0],
                [-bottom_oled_grove_dir * 20.0,   0.0]
            ]) translate(p) circle(d = 1.9, $fn = 24);
            // 2x side Ø4.6 mm registration half-circle peg locations
            for (sy = [-1, 1])
                translate([-bottom_oled_grove_dir * 10.0, sy * 10.0])
                    circle(d = 4.6, $fn = 24);
            // Grove-end Ø4.6 mm half-circle peg (clipped to ±20.0 mm PCB edge)
            intersection() {
                translate([bottom_oled_grove_dir * 20.0, 0])
                    circle(d = 4.6, $fn = 24);
                square([40.0, 20.0], center = true);
            }
            // Orientation arrow cutout on Grove end edge (cleanly inset from outer edge -> watertight manifold!)
            translate([bottom_oled_grove_dir * 23.2, 0])
                polygon([[0, 0], [bottom_oled_grove_dir * -2.0, 2.2], [bottom_oled_grove_dir * -2.0, -2.2]]);
        }
} else if (part == "bottom_oled_bay_dryfit") {
    // Exact 3D dry-fit coupon cropped directly from bottom_box() around the OLED bay:
    //   50 x 32 mm footprint, flat exterior face at Z = 0 (prints support-free!).
    //   Matches the exact 1.0 mm bay floor, 22.6 x 12.0 mm active-area window,
    //   45° exterior chamfered bezel (z = 0..0.4 mm), and 40x20 Grove M2 posts + pegs.
    intersection() {
        translate([-bottom_oled_pos[0], -bottom_oled_pos[1], 0])
            bottom_box();
        translate([0, 0, -0.5])
            rounded_rect(50.0, 32.0, 10.0, 2.5);
    }
} else if (part == "clock_dryfit") {
    // Exact 3D dry-fit coupon matching top_faceplate() 4-Digit Clock (104030003) mount & window:
    //   52 x 32 mm footprint, flipped face-down (flat cosmetic face at Z = 0, prints support-free!).
    //   PCB center at origin (so Grove end is +X); window shifted +2.2 mm X (31.2 + tol x 15.0 + tol).
    //   Uses the exact grove_40x20_mount(spacer_h = 4.0, grove_dir = 1) posts & Ø4.6 mm registration pegs.
    translate([0, 0, plate_t]) rotate([180, 0, 0]) {
        difference() {
            union() {
                rounded_rect(52.0, 32.0, plate_t, 2.5);
                grove_40x20_mount(spacer_h = 4.0, grove_dir = 1, peg_d = clock_peg_d);
            }
            // Clock viewing window (shifted +2.2 mm X from PCB center)
            translate([2.2, 0, plate_t/2])
                cube([31.2 + tol, 15.0 + tol, plate_t * 3], center = true);
            // 3x M2 screw pilot holes (4.0 mm post + 1.6 mm blind into plate)
            grove_40x20_pilots(spacer_h = 4.0, grove_dir = 1, blind_in_plate = 1.6);
        }
    }
} else if (part == "bottom_oled_dryfit_compare") {
    // Side-by-side 1-layer (0.20 mm) OLED dry-fit coupons:
    //   Left  (X = -29, 1 notch on +X edge): 22.6 x 12.0 mm (Option A active-area estimate)
    //   Right (X = +29, 2 notches on +X edge): 25.0 x 17.0 mm (user glass measurement)
    // Both share exact 40x20 Grove holes/pegs + bottom_oled_win_offset + Grove arrow on -X edge!
    specs = [
        [-29.0, 22.6, 12.0, 1],
        [ 29.0, 25.0, 17.0, 2]
    ];
    for (s = specs) {
        translate([s[0], 0, 0])
            linear_extrude(height = 0.2)
                difference() {
                    offset(r = 2.0) square([46.0, 26.0], center = true);
                    translate(bottom_oled_win_offset)
                        square([s[1] + tol, s[2] + tol], center = true);
                    // 3x M2 screw hole centers (Ø1.9 mm)
                    for (p = [
                        [ bottom_oled_grove_dir * 10.0,  10.0],
                        [ bottom_oled_grove_dir * 10.0, -10.0],
                        [-bottom_oled_grove_dir * 20.0,   0.0]
                    ]) translate(p) circle(d = 1.9, $fn = 24);
                    // 2x side Ø4.6 mm registration peg locations
                    for (sy = [-1, 1])
                        translate([-bottom_oled_grove_dir * 10.0, sy * 10.0])
                            circle(d = 4.6, $fn = 24);
                    // Grove-end Ø4.6 mm half-circle peg (clipped to ±20.0 mm PCB edge)
                    intersection() {
                        translate([bottom_oled_grove_dir * 20.0, 0])
                            circle(d = 4.6, $fn = 24);
                        square([40.0, 20.0], center = true);
                    }
                    // Orientation arrow cutout on Grove end edge (-X)
                    translate([bottom_oled_grove_dir * 23.2, 0])
                        polygon([[0, 0], [bottom_oled_grove_dir * -2.0, 2.2], [bottom_oled_grove_dir * -2.0, -2.2]]);
                    // ID dots near far edge (+X): 1 dot = 22.6x12.0, 2 dots = 25.0x17.0
                    for (k = [0 : s[3] - 1])
                        translate([22.5, (k - (s[3] - 1) / 2) * 5.0])
                            circle(d = 2.2, $fn = 20);
                }
    }
} else if (part == "lid") {
    lid();
} else if (part == "lid_print") {
    // Pre-flipped 180° top-down (flat roof flush at Z=0, 100% support-free!)
    translate([0, 0, lid_step_h + plate_t + lid_inner_h + lid_wall_t])
        rotate([180, 0, 0]) lid();
} else if (part == "lid_deboss_test") {
    // Preview both base + Row 3 alternate-pattern insert
    color("#3f4856") lid_deboss_test_base();
    color("#1f2937") lid_deboss_test_pattern();
} else if (part == "lid_deboss_test_base") {
    lid_deboss_test_base();
} else if (part == "lid_deboss_test_pattern") {
    lid_deboss_test_pattern();
} else if (part == "rotary_knob") {
    // Exported top-face-down for 100% support-free printing on Bambu PEI plate
    rotary_knob(true);
} else if (part == "knob_and_pins") {
    // Rotary knob + 2x horizontal hinge pins + 2x keeper caps (all flat on Z=0)
    knob_and_pins();
} else if (part == "hinge_pins") {
    hinge_pins();
} else if (part == "diffuser_inserts") {
    diffuser_inserts();
} else if (part == "hardware_clips") {
    hardware_clips();
} else if (part == "dial_spacer") {
    dial_spacer();
} else if (part == "din_base_mount_plate") {
    din_base_mount_plate();
} else if (part == "mini_fit_test") {
    mini_fit_test();
} else if (part == "2d_fit_check") {
    projection(cut = true) translate([0, 0, -plate_t/2]) top_faceplate();
} else if (part == "faceplate_dryfit_0.6mm") {
    // 0.6 mm (3-layer) thin dry-fit sheet + 0.8 mm spacer pads + 1.4 mm locating pins & cradle walls
    // + 4x Ø2.8 mm raised center marker pins on the CoreS3 DinBase 30x62 mm ear stubs!
    // + etched port-position lines at the plunger axis & USB cable axis (west edge)
    difference() {
        union() {
            linear_extrude(height = 0.6)
                projection(cut = true)
                    translate([0, 0, -1.5])
                        translate([0, 0, plate_t]) rotate([180, 0, 0]) top_faceplate();
            translate([0, 0, 0.6])
                linear_extrude(height = 0.8)
                    projection(cut = true)
                        translate([0, 0, -3.5])
                            translate([0, 0, plate_t]) rotate([180, 0, 0]) top_faceplate();
            translate([0, 0, 1.4])
                linear_extrude(height = 1.4)
                    projection(cut = true)
                        translate([0, 0, -4.6])
                            translate([0, 0, plate_t]) rotate([180, 0, 0]) top_faceplate();
        }
        // Etched port-position lines: projected onto the plate plane (dryfit frame: y = -local y;
        //   ports pass through the LEFT WALL at x = -114, so the axis lines run from the west edge
        //   to the CoreS3 edge). Cut 0.18 mm into the printed top face (marker-pen catchable).
        translate([0, 0, 0.42])
            linear_extrude(height = 0.2) {
                // BtnPWR plunger axis (local Y = +25.0, slot span 21.4..28.6)
                translate([-103.35, -25.0]) square([21.3, 0.8], center = true);
                translate([-114.0, -25.0]) square([0.8, 8.8], center = true);
                // USB cable axis (local Y = +9.0, slot span 1.5..16.5)
                translate([-103.35, -9.0]) square([21.3, 0.8], center = true);
                translate([-114.0, -9.0]) square([0.8, 16.6], center = true);
            }
    }
    // 4x Ø2.8 mm center marker pins on CoreS3 DinBase ear stubs (note Y flipped by rotate([180,0,0]))
    for (sx = [-1, 1], sy = [-1, 1]) {
        translate([cores3_pos[0] + sx * 15.0, -(cores3_pos[1] + sy * 31.0), 2.6])
            cylinder(h = 2.0, d = 2.8);
    }
} else if (part == "simon_dryfit") {
    // v4 module is ALREADY in print coordinates (bed at z=0, cosmetic face up at 0.6)
    simon_dryfit();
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
