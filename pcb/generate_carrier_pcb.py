#!/usr/bin/env python3
"""
Generate a spec-compliant KiCad 7/8 PCB layout (.kicad_pcb) + EasyEDA-importable ZIP
and a 2D visual inspection PNG for the VH96 All-In-One Grove Carrier PCB (98 x 68 mm).

Outputs:
  - exports/pcb/VH96_Carrier.kicad_pcb
  - exports/VH96_Carrier_KiCad.zip   (Import into EasyEDA Standard: File -> Import -> KiCad)
  - docs/images/pcb_carrier_preview.png
"""
import math
import os
import uuid
import zipfile
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.patches import Rectangle, Circle, FancyBboxPatch

BOARD_W = 98.0
BOARD_H = 68.0

# Deterministic UUID generator so regenerated files stay clean in git
_uid_counter = 0
def uid():
    global _uid_counter
    _uid_counter += 1
    return str(uuid.uuid5(uuid.NAMESPACE_DNS, f"vh96.carrier.{_uid_counter}"))

# Master Net Table (index 0 = unconnected "")
NET_NAMES = [
    "",
    "GND",
    "5V",
    "3V3",
    "I2C_SDA",
    "I2C_SCL",
    "G0_ENC_A",
    "G1_ENC_B",
    "G2_CLK",
    "G3_DIO",
    "G4_RING_DCKI",
    "G5_RING_DI",
    "G16_MORSE_CLK",
    "G17_MORSE_DAT",
    "G18_REED",
    "G19_LED15",
    "G20_KEYPAD_RX",
    "IO0_SIM_R_BTN",
    "IO1_SIM_R_LED",
    "IO2_SIM_Y_BTN",
    "IO3_SIM_Y_LED",
    "IO4_SIM_B_BTN",
    "IO5_SIM_B_LED",
    "IO6_MORSE_BTN",
    "IO7_MORSE_RGB",
    "PATCH_TX0",
    "PATCH_TX1",
    "PATCH_TX2",
    "PATCH_TX3",
    "PATCH_TX4",
    "PATCH_TX5",
    "PATCH_RX0",
    "PATCH_RX1",
    "PATCH_RX2",
    "PATCH_RX3",
    "PATCH_RX4",
    "PATCH_RX5",
]
NET_ID = {name: i for i, name in enumerate(NET_NAMES)}


def rot_pt(x, y, deg):
    r = math.radians(deg)
    # KiCad footprint rotation is counter-clockwise in standard math,
    # while screen Y increases downward: (x*cos + y*sin, -x*sin + y*cos)
    c = math.cos(r)
    s = math.sin(r)
    return (x * c + y * s, -x * s + y * c)


class Footprint:
    def __init__(self, ref, value, lib_name, x, y, rot=0.0, label="", silk_box=None):
        self.ref = ref
        self.value = value
        self.lib_name = lib_name
        self.x = x
        self.y = y
        self.rot = rot
        self.label = label or value
        self.silk_box = silk_box  # (x0, y0, x1, y1) local coords
        self.pads = []   # list of dicts: num, lx, ly, w, h, drill, shape, net, ptype
        self.lines = []  # local silkscreen line segments: (x0, y0, x1, y1, width)
        self.texts = []  # local silkscreen texts: (txt, lx, ly, size)

    def add_pad(self, num, lx, ly, w, h, drill, net="", shape="circle", ptype="thru_hole"):
        assert net in NET_ID, f"Unknown net: {net}"
        self.pads.append(dict(
            num=str(num), lx=lx, ly=ly, w=w, h=h, drill=drill,
            shape=shape, net=net, ptype=ptype
        ))

    def add_line(self, x0, y0, x1, y1, width=0.15):
        self.lines.append((x0, y0, x1, y1, width))

    def add_rect(self, x0, y0, x1, y1, width=0.15):
        self.add_line(x0, y0, x1, y0, width)
        self.add_line(x1, y0, x1, y1, width)
        self.add_line(x1, y1, x0, y1, width)
        self.add_line(x0, y1, x0, y0, width)

    def add_text(self, txt, lx, ly, size=0.85):
        self.texts.append((txt, lx, ly, size))

    def world_pads(self):
        out = []
        for p in self.pads:
            rx, ry = rot_pt(p["lx"], p["ly"], self.rot)
            out.append((self.x + rx, self.y + ry, p))
        return out

    def to_kicad(self):
        lines = []
        rot_str = f" {self.rot:g}" if self.rot != 0 else ""
        lines.append(f'  (footprint "{self.lib_name}" (layer "F.Cu")')
        lines.append(f'    (tstamp {uid()})')
        lines.append(f'    (at {self.x:.3f} {self.y:.3f}{rot_str})')
        lines.append(f'    (fp_text reference "{self.ref}" (at 0 -4.8) (layer "F.SilkS")')
        lines.append(f'      (effects (font (size 0.9 0.9) (thickness 0.15))) (tstamp {uid()}))')
        lines.append(f'    (fp_text value "{self.value}" (at 0 4.8) (layer "F.Fab") hide')
        lines.append(f'      (effects (font (size 0.8 0.8) (thickness 0.12))) (tstamp {uid()}))')

        for x0, y0, x1, y1, w in self.lines:
            lines.append(
                f'    (fp_line (start {x0:.3f} {y0:.3f}) (end {x1:.3f} {y1:.3f}) '
                f'(stroke (width {w:.2f}) (type solid)) (layer "F.SilkS") (tstamp {uid()}))'
            )

        for txt, lx, ly, sz in self.texts:
            lines.append(
                f'    (fp_text user "{txt}" (at {lx:.3f} {ly:.3f}) (layer "F.SilkS") '
                f'(effects (font (size {sz:.2f} {sz:.2f}) (thickness 0.14))) (tstamp {uid()}))'
            )

        for p in self.pads:
            if p["ptype"] == "np_thru_hole":
                lines.append(
                    f'    (pad "" np_thru_hole circle (at {p["lx"]:.3f} {p["ly"]:.3f}) '
                    f'(size {p["w"]:.3f} {p["h"]:.3f}) (drill {p["drill"]:.3f}) '
                    f'(layers "*.Cu" "*.Mask") (tstamp {uid()}))'
                )
            else:
                net_s = f' (net {NET_ID[p["net"]]} "{p["net"]}")' if p["net"] else ""
                rr = " (roundrect_rratio 0.25)" if p["shape"] == "roundrect" else ""
                lines.append(
                    f'    (pad "{p["num"]}" thru_hole {p["shape"]} (at {p["lx"]:.3f} {p["ly"]:.3f}) '
                    f'(size {p["w"]:.3f} {p["h"]:.3f}) (drill {p["drill"]:.3f}) '
                    f'(layers "*.Cu" "*.Mask"){rr}{net_s} (tstamp {uid()}))'
                )
        lines.append("  )")
        return "\n".join(lines)


def make_grove_socket(ref, label, x, y, rot, net_yel, net_wht, net_red, net_blk):
    """
    HY2.0-4P vertical Grove socket (LCSC C295747):
      2.00 mm pitch, 0.85 mm drill, 1.45 mm pad.
      In local coords (rot=0, latch facing +Y / SOUTH):
        Pin 1 (-3.0, 0): Yellow (SIG1)
        Pin 2 (-1.0, 0): White  (SIG2)
        Pin 3 (+1.0, 0): Red    (VCC)
        Pin 4 (+3.0, 0): Black  (GND)
      Outer housing ~10.0 x 6.4 mm, latch opening drawn clearly on +Y face.
    """
    fp = Footprint(ref, label, "VH96:HY2.0-4P_Grove_V", x, y, rot, label=label,
                   silk_box=(-5.0, -3.2, 5.0, 3.2))
    nets = [net_yel, net_wht, net_red, net_blk]
    xs = [-3.0, -1.0, 1.0, 3.0]
    for i, (px, net) in enumerate(zip(xs, nets), start=1):
        fp.add_pad(i, px, 0.0, 1.45, 1.45, 0.85, net=net,
                   shape="roundrect" if i == 1 else "circle")

    # Silkscreen body outline with visible latch notch on +Y edge
    fp.add_line(-5.0, -3.2, 5.0, -3.2)   # back wall (-Y)
    fp.add_line(-5.0, -3.2, -5.0, 3.2)   # left wall
    fp.add_line(5.0, -3.2, 5.0, 3.2)     # right wall
    fp.add_line(-5.0, 3.2, -2.2, 3.2)    # front left of latch
    fp.add_line(2.2, 3.2, 5.0, 3.2)      # front right of latch
    fp.add_line(-2.2, 3.2, -2.2, 2.3)    # latch recess
    fp.add_line(2.2, 3.2, 2.2, 2.3)

    # Pin color indicators + functional label
    fp.add_text("Y", -3.0, -2.0, 0.65)
    fp.add_text("W", -1.0, -2.0, 0.65)
    fp.add_text("R",  1.0, -2.0, 0.65)
    fp.add_text("B",  3.0, -2.0, 0.65)
    fp.add_text(label, 0.0, 4.5, 0.90)
    return fp


def make_esp32c6_supermini(x, y):
    """
    20-pin ESP32-C6 SuperMini (verified top view, USB-C at top -Y):
      2x10 female 2.54 mm headers spaced 15.24 mm (600 mil) apart!
      Left column (x = -7.62):  TX(16), RX(17), 0, 1, 2, 3, 4, 5, 6, 7
      Right column (x = +7.62): 5V, GND, 3V3, 20, 19, 18, 15, 14, 9, 8
    """
    fp = Footprint("U_C6", "ESP32-C6_SuperMini", "VH96:ESP32C6_SuperMini_20P",
                   x, y, 0.0, label="ESP32-C6 SuperMini",
                   silk_box=(-9.2, -13.0, 9.2, 13.0))
    left_pins = [
        (1,  "TX", "G16_MORSE_CLK"),
        (2,  "RX", "G17_MORSE_DAT"),
        (3,  "0",  "G0_ENC_A"),
        (4,  "1",  "G1_ENC_B"),
        (5,  "2",  "G2_CLK"),
        (6,  "3",  "G3_DIO"),
        (7,  "4",  "G4_RING_DCKI"),
        (8,  "5",  "G5_RING_DI"),
        (9,  "6",  "I2C_SDA"),
        (10, "7",  "I2C_SCL"),
    ]
    right_pins = [
        (20, "5V",  "5V"),
        (19, "GND", "GND"),
        (18, "3V3", "3V3"),
        (17, "20",  "G20_KEYPAD_RX"),
        (16, "19",  "G19_LED15"),
        (15, "18",  "G18_REED"),
        (14, "15",  ""),
        (13, "14",  ""),
        (12, "9",   ""),
        (11, "8",   ""),
    ]
    y0 = -4.5 * 2.54  # -11.43 mm -> +11.43 mm
    for idx, (pnum, plbl, net) in enumerate(left_pins):
        py = y0 + idx * 2.54
        fp.add_pad(pnum, -7.62, py, 1.75, 1.75, 1.0, net=net,
                   shape="roundrect" if pnum == 1 else "circle")
        fp.add_text(plbl, -5.2, py, 0.70)
    for idx, (pnum, plbl, net) in enumerate(right_pins):
        py = y0 + idx * 2.54
        fp.add_pad(pnum, +7.62, py, 1.75, 1.75, 1.0, net=net, shape="circle")
        fp.add_text(plbl, +4.9, py, 0.70)

    fp.add_rect(-9.1, -13.0, 9.1, 13.0, 0.18)
    # USB-C port marker at top edge (-Y)
    fp.add_rect(-4.5, -14.2, 4.5, -11.8, 0.18)
    fp.add_text("USB-C ^", 0.0, -9.8, 0.85)
    fp.add_text("ESP32-C6", 0.0, 0.0, 1.05)
    fp.add_text("15.24mm", 0.0, 2.5, 0.75)
    return fp


def make_mcp23017_dip28(x, y):
    """
    Microchip MCP23017-E/SP (LCSC C647352), SPDIP-28 narrow (7.62 mm / 300 mil row span):
      Left (x = -3.81):  Pins 1..14 (top to bottom)
      Right (x = +3.81): Pins 28..15 (top to bottom)
    """
    fp = Footprint("U_MCP", "MCP23017-E/SP_0x20", "VH96:DIP-28_W7.62mm",
                   x, y, 0.0, label="MCP23017 (0x20)",
                   silk_box=(-5.2, -18.0, 5.2, 18.0))
    left_nets = [
        (1,  "PATCH_RX0"), (2,  "PATCH_RX1"), (3,  "PATCH_RX2"), (4,  "PATCH_RX3"),
        (5,  "PATCH_RX4"), (6,  "PATCH_RX5"), (7,  ""),          (8,  ""),
        (9,  "3V3"),       (10, "GND"),       (11, ""),          (12, "I2C_SCL"),
        (13, "I2C_SDA"),   (14, ""),
    ]
    right_nets = [
        (28, ""),          (27, ""),          (26, "PATCH_TX5"), (25, "PATCH_TX4"),
        (24, "PATCH_TX3"), (23, "PATCH_TX2"), (22, "PATCH_TX1"), (21, "PATCH_TX0"),
        (20, ""),          (19, ""),          (18, "3V3"),       (17, "GND"),
        (16, "GND"),       (15, "GND"),
    ]
    y0 = -6.5 * 2.54  # -16.51 mm -> +16.51 mm
    for idx, (pnum, net) in enumerate(left_nets):
        py = y0 + idx * 2.54
        fp.add_pad(pnum, -3.81, py, 1.65, 1.65, 0.9, net=net,
                   shape="roundrect" if pnum == 1 else "circle")
    for idx, (pnum, net) in enumerate(right_nets):
        py = y0 + idx * 2.54
        fp.add_pad(pnum, +3.81, py, 1.65, 1.65, 0.9, net=net, shape="circle")

    fp.add_rect(-5.0, -17.9, 5.0, 17.9, 0.18)
    # Pin-1 notch at top (-Y)
    fp.add_line(-1.2, -17.9, -1.2, -16.8, 0.18)
    fp.add_line(-1.2, -16.8,  1.2, -16.8, 0.18)
    fp.add_line( 1.2, -16.8,  1.2, -17.9, 0.18)
    fp.add_text("MCP23017", 0.0, -1.0, 0.85)
    fp.add_text("0x20", 0.0, 1.2, 0.80)
    return fp


def make_header_2xN(ref, label, x, y, rot, row1_nets, row2_nets, r1_lbl="R1", r2_lbl="R2"):
    n = len(row1_nets)
    assert len(row2_nets) == n
    span_x = (n - 1) * 2.54
    x0 = -span_x / 2.0
    fp = Footprint(ref, label, f"VH96:PinHeader_2x{n:02d}_P2.54mm", x, y, rot, label=label,
                   silk_box=(x0 - 1.5, -2.8, -x0 + 1.5, 2.8))
    for i in range(n):
        px = x0 + i * 2.54
        fp.add_pad(i * 2 + 1, px, -1.27, 1.70, 1.70, 1.0, net=row1_nets[i],
                   shape="roundrect" if i == 0 else "circle")
        fp.add_pad(i * 2 + 2, px, +1.27, 1.70, 1.70, 1.0, net=row2_nets[i], shape="circle")
    fp.add_rect(x0 - 1.4, -2.7, -x0 + 1.4, 2.7, 0.16)
    fp.add_text(label, 0.0, -4.0, 0.85)
    fp.add_text(r1_lbl, x0 - 2.6, -1.27, 0.65)
    fp.add_text(r2_lbl, x0 - 2.6, +1.27, 0.65)
    return fp


def make_header_1x3(ref, label, x, y, rot, nets):
    fp = Footprint(ref, label, "VH96:PinHeader_1x03_P2.54mm", x, y, rot, label=label,
                   silk_box=(-4.0, -1.5, 4.0, 1.5))
    for i, net in enumerate(nets):
        px = (i - 1) * 2.54
        fp.add_pad(i + 1, px, 0.0, 1.75, 1.75, 1.0, net=net,
                   shape="roundrect" if i == 0 else "circle")
    fp.add_rect(-3.9, -1.4, 3.9, 1.4, 0.16)
    fp.add_text(label, 0.0, -2.5, 0.80)
    return fp


def make_radial_cap(ref, value, x, y, pitch, diam, net_pos, net_neg):
    fp = Footprint(ref, value, f"VH96:CP_Radial_D{diam:g}mm_P{pitch:g}mm", x, y, 0.0, label=ref,
                   silk_box=(-diam/2, -diam/2, diam/2, diam/2))
    fp.add_pad(1, -pitch/2, 0.0, 1.65, 1.65, 0.85, net=net_pos, shape="roundrect")
    fp.add_pad(2, +pitch/2, 0.0, 1.65, 1.65, 0.85, net=net_neg, shape="circle")
    # Octagonal silkscreen circle approximation
    r = diam / 2.0
    pts = [(r * math.cos(a * math.pi / 4), r * math.sin(a * math.pi / 4)) for a in range(8)]
    for i in range(8):
        p0, p1 = pts[i], pts[(i + 1) % 8]
        fp.add_line(p0[0], p0[1], p1[0], p1[1], 0.15)
    fp.add_text("+", -pitch/2 - 1.2, -1.2, 0.80)
    return fp


def make_mounting_hole(ref, x, y, drill=3.2):
    fp = Footprint(ref, "M3_Hole", "VH96:MountingHole_3.2mm_M3", x, y, 0.0, label=ref,
                   silk_box=(-2.8, -2.8, 2.8, 2.8))
    fp.add_pad("", 0.0, 0.0, drill, drill, drill, net="", shape="circle", ptype="np_thru_hole")
    r = 2.8
    pts = [(r * math.cos(a * math.pi / 4), r * math.sin(a * math.pi / 4)) for a in range(8)]
    for i in range(8):
        p0, p1 = pts[i], pts[(i + 1) % 8]
        fp.add_line(p0[0], p0[1], p1[0], p1[1], 0.15)
    return fp


def build_board():
    fps = []

    # 4x M3 corner mounting holes (5 mm inset)
    for idx, (mx, my) in enumerate([(5, 5), (BOARD_W - 5, 5), (5, BOARD_H - 5), (BOARD_W - 5, BOARD_H - 5)], 1):
        fps.append(make_mounting_hole(f"MH{idx}", mx, my))

    # --- CORE MODULES IN CENTER ---
    # ESP32-C6 SuperMini (top-left center, USB-C port facing open top edge!)
    fps.append(make_esp32c6_supermini(24.0, 26.0))

    # MCP23017-E/SP (0x20) DIP-28 + 2x6 FH206 Patchboard Header on right-center
    fps.append(make_mcp23017_dip28(72.0, 32.0))
    fps.append(make_header_2xN(
        "H_PATCH", "FH206 2x6", 88.5, 32.0, 90.0,
        ["PATCH_TX0", "PATCH_TX1", "PATCH_TX2", "PATCH_TX3", "PATCH_TX4", "PATCH_TX5"],
        ["PATCH_RX0", "PATCH_RX1", "PATCH_RX2", "PATCH_RX3", "PATCH_RX4", "PATCH_RX5"],
        r1_lbl="TX", r2_lbl="RX"
    ))

    # M5Stack EXT.IO2 2x5 male header (center-lower, right above Simon/Morse sockets!)
    # Evens on Row 1 (GND, IO0, IO2, IO4, IO6), Odds on Row 2 (5V, IO1, IO3, IO5, IO7)
    fps.append(make_header_2xN(
        "H_EXTIO", "EXT.IO2 2x5", 49.0, 44.0, 0.0,
        ["GND", "IO0_SIM_R_BTN", "IO2_SIM_Y_BTN", "IO4_SIM_B_BTN", "IO6_MORSE_BTN"],
        ["5V",  "IO1_SIM_R_LED", "IO3_SIM_Y_LED", "IO5_SIM_B_LED", "IO7_MORSE_RGB"],
        r1_lbl="EV", r2_lbl="OD"
    ))

    # 3-pin direct 5-LED ZIP stick wire-in header (parallel to J11)
    fps.append(make_header_1x3("H_LED5", "5LED", 49.0, 29.0, 0.0, ["5V", "GND", "G19_LED15"]))

    # Bulk decoupling capacitors + MCP23017 bypass cap
    fps.append(make_radial_cap("C1", "100uF_5V",  44.0, 19.0, 2.0, 5.2, "5V",  "GND"))
    fps.append(make_radial_cap("C2", "100uF_3V3", 52.0, 19.0, 2.0, 5.2, "3V3", "GND"))
    fps.append(make_radial_cap("C_MCP", "100nF",  61.5, 36.0, 2.54, 4.0, "3V3", "GND"))

    # --- 15 GROVE SOCKETS AROUND PERIMETER (all latches facing OUTWARD!) ---
    # TOP EDGE (y = 6.5, rot = 180 so latch faces -Y / TOP edge):
    #   Leave x = 15..33 open for ESP32-C6 USB-C cable access!
    top_sockets = [
        ("J1",  "PORT A",   41.0, "I2C_SCL",       "I2C_SDA",       "5V",  "GND"),
        ("J2",  "OLED 3C",  53.5, "I2C_SCL",       "I2C_SDA",       "5V",  "GND"),
        ("J3",  "HAPTIC",   66.0, "I2C_SCL",       "I2C_SDA",       "5V",  "GND"),
        ("J4",  "EXTIO I2", 78.5, "I2C_SCL",       "I2C_SDA",       "5V",  "GND"),
    ]
    for ref, lbl, sx, ny, nw, nr, nb in top_sockets:
        fps.append(make_grove_socket(ref, lbl, sx, 6.5, 180.0, ny, nw, nr, nb))

    # LEFT EDGE (x = 6.5, rot = 270 so latch faces -X / LEFT edge, clear of MH1 & MH3 screw heads!):
    left_sockets = [
        ("J5",  "ENC",    16.0, "G0_ENC_A",      "G1_ENC_B",      "3V3", "GND"),
        ("J6",  "CLK",    28.0, "G2_CLK",        "G3_DIO",        "3V3", "GND"),
        ("J7",  "RING",   40.0, "G4_RING_DCKI",  "G5_RING_DI",    "3V3", "GND"),
        ("J8",  "MORSE",  52.0, "G16_MORSE_CLK", "G17_MORSE_DAT", "3V3", "GND"),
    ]
    for ref, lbl, sy, ny, nw, nr, nb in left_sockets:
        fps.append(make_grove_socket(ref, lbl, 6.5, sy, 270.0, ny, nw, nr, nb))

    # BOTTOM EDGE (y = 61.5, rot = 0 so latch faces +Y / BOTTOM edge):
    bottom_sockets = [
        ("J9",  "REED",   17.5, "G18_REED",      "",              "GND", ""),
        ("J10", "KEYPAD", 30.0, "G20_KEYPAD_RX", "",              "3V3", "GND"),
        ("J11", "LED15",  42.5, "G19_LED15",     "",              "5V",  "GND"),
        ("J12", "SIM R",  55.0, "IO1_SIM_R_LED", "IO0_SIM_R_BTN", "5V",  "GND"),
        ("J13", "SIM Y",  67.5, "IO3_SIM_Y_LED", "IO2_SIM_Y_BTN", "5V",  "GND"),
        ("J14", "SIM B",  80.0, "IO5_SIM_B_LED", "IO4_SIM_B_BTN", "5V",  "GND"),
    ]
    for ref, lbl, sx, ny, nw, nr, nb in bottom_sockets:
        fps.append(make_grove_socket(ref, lbl, sx, BOARD_H - 6.5, 0.0, ny, nw, nr, nb))

    # RIGHT EDGE (x = 91.5, rot = 90 so latch faces +X / RIGHT edge, clear of MH4 screw head!):
    fps.append(make_grove_socket("J15", "TX KEY", BOARD_W - 6.5, 51.0, 90.0,
                                 "IO7_MORSE_RGB", "IO6_MORSE_BTN", "5V", "GND"))

    # Automated sanity check: verify no pads from DIFFERENT footprints collide (< 1.8 mm)
    all_pads = []
    for fp in fps:
        for wx, wy, p in fp.world_pads():
            assert 1.5 <= wx <= BOARD_W - 1.5, f"Pad {fp.ref}.{p['num']} out of X bounds: {wx}"
            assert 1.5 <= wy <= BOARD_H - 1.5, f"Pad {fp.ref}.{p['num']} out of Y bounds: {wy}"
            all_pads.append((fp.ref, p["num"], wx, wy, max(p["w"], p["h"]) / 2.0))
    for i in range(len(all_pads)):
        r1, n1, x1, y1, rad1 = all_pads[i]
        for j in range(i + 1, len(all_pads)):
            r2, n2, x2, y2, rad2 = all_pads[j]
            if r1 == r2:
                continue
            dist = math.hypot(x1 - x2, y1 - y2)
            min_clear = rad1 + rad2 + 0.35
            assert dist >= min_clear, (
                f"PAD COLLISION: {r1}.{n1} ({x1:.1f},{y1:.1f}) vs {r2}.{n2} ({x2:.1f},{y2:.1f}) dist={dist:.2f}mm"
            )
    return fps


def write_kicad_pcb(fps, out_path):
    lines = []
    lines.append('(kicad_pcb (version 20221018) (generator vh96_carrier_gen)')
    lines.append('  (general (thickness 1.6))')
    lines.append('  (paper "A4")')
    lines.append('  (title_block')
    lines.append('    (title "VH96 All-In-One Grove Carrier PCB")')
    lines.append('    (rev "1.0")')
    lines.append('    (comment 1 "98x68mm 2-Layer | ESP32-C6 (0x30) + EXT.IO2 (0x45) + MCP23017 (0x20)")')
    lines.append('  )')
    lines.append('  (layers')
    lines.append('    (0 "F.Cu" signal)')
    lines.append('    (31 "B.Cu" signal)')
    lines.append('    (36 "B.SilkS" user "B.Silkscreen")')
    lines.append('    (37 "F.SilkS" user "F.Silkscreen")')
    lines.append('    (38 "B.Mask" user)')
    lines.append('    (39 "F.Mask" user)')
    lines.append('    (44 "Edge.Cuts" user)')
    lines.append('    (46 "B.CrtYd" user)')
    lines.append('    (47 "F.CrtYd" user)')
    lines.append('    (48 "B.Fab" user)')
    lines.append('    (49 "F.Fab" user)')
    lines.append('  )')
    lines.append('  (setup')
    lines.append('    (pad_to_mask_clearance 0.05)')
    lines.append('    (pcbplotparams (layerselection 0x00010fc_ffffffff) (plot_on_all_layers_selection 0x0000000_00000000))')
    lines.append('  )')

    # Nets
    for idx, name in enumerate(NET_NAMES):
        lines.append(f'  (net {idx} "{name}")')

    # Board outline (98 x 68 mm on Edge.Cuts)
    corners = [(0, 0), (BOARD_W, 0), (BOARD_W, BOARD_H), (0, BOARD_H)]
    for i in range(4):
        x0, y0 = corners[i]
        x1, y1 = corners[(i + 1) % 4]
        lines.append(
            f'  (gr_line (start {x0:.3f} {y0:.3f}) (end {x1:.3f} {y1:.3f}) '
            f'(stroke (width 0.15) (type solid)) (layer "Edge.Cuts") (tstamp {uid()}))'
        )

    # Board title silkscreen
    lines.append(
        f'  (gr_text "VH96 CARRIER v1.0 (98x68)" (at 24.0 4.5) (layer "F.SilkS") '
        f'(effects (font (size 1.2 1.2) (thickness 0.18))) (tstamp {uid()}))'
    )

    # Footprints
    for fp in fps:
        lines.append(fp.to_kicad())

    # Bottom layer GND copper pour zone (auto-connects every GND pin!)
    lines.append(f'  (zone (net {NET_ID["GND"]}) (net_name "GND") (layer "B.Cu") (tstamp {uid()}) (hatch edge 0.5)')
    lines.append('    (connect_pads (clearance 0.3))')
    lines.append('    (min_thickness 0.25)')
    lines.append('    (fill yes (thermal_gap 0.35) (thermal_bridge_width 0.4))')
    lines.append('    (polygon (pts')
    lines.append(f'      (xy 0.5 0.5) (xy {BOARD_W - 0.5:.2f} 0.5) '
                 f'(xy {BOARD_W - 0.5:.2f} {BOARD_H - 0.5:.2f}) (xy 0.5 {BOARD_H - 0.5:.2f})')
    lines.append('    ))')
    lines.append('  )')
    lines.append(')')

    os.makedirs(os.path.dirname(out_path), exist_ok=True)
    with open(out_path, "w", encoding="utf-8") as f:
        f.write("\n".join(lines) + "\n")


def render_preview(fps, png_path):
    fig, ax = plt.subplots(figsize=(13.5, 9.4), dpi=170)
    fig.patch.set_facecolor("#0F172A")
    ax.set_facecolor("#0F172A")

    # PCB substrate (classic green soldermask)
    pcb = FancyBboxPatch((0, 0), BOARD_W, BOARD_H, boxstyle="round,pad=0,rounding_size=1.2",
                         facecolor="#14532D", edgecolor="#86EFAC", linewidth=2.0, zorder=1)
    ax.add_patch(pcb)

    # Subtle 2.54 mm grid dots
    for gx in [i * 5.0 for i in range(1, int(BOARD_W // 5))]:
        ax.plot([gx, gx], [0.5, BOARD_H - 0.5], color="#166534", lw=0.4, zorder=1)
    for gy in [i * 5.0 for i in range(1, int(BOARD_H // 5))]:
        ax.plot([0.5, BOARD_W - 0.5], [gy, gy], color="#166534", lw=0.4, zorder=1)

    # Color code pads by power/signal net for instant visual review
    def pad_color(net):
        if net == "5V": return "#EF4444"
        if net == "3V3": return "#F97316"
        if net == "GND": return "#38BDF8"
        if net in ("I2C_SDA", "I2C_SCL"): return "#A855F7"
        if net: return "#FACC15"
        return "#94A3B8"

    for fp in fps:
        # Draw silkscreen lines
        for x0, y0, x1, y1, w in fp.lines:
            rx0, ry0 = rot_pt(x0, y0, fp.rot)
            rx1, ry1 = rot_pt(x1, y1, fp.rot)
            ax.plot([fp.x + rx0, fp.x + rx1], [fp.y + ry0, fp.y + ry1],
                    color="#E2E8F0", lw=1.2, zorder=3)

        # Draw pads
        for wx, wy, p in fp.world_pads():
            if p["ptype"] == "np_thru_hole":
                ax.add_patch(Circle((wx, wy), p["drill"] / 2.0, facecolor="#0F172A",
                                    edgecolor="#F8FAFC", lw=1.2, zorder=4))
            else:
                col = pad_color(p["net"])
                r_out = p["w"] / 2.0
                if p["shape"] == "roundrect":
                    ax.add_patch(Rectangle((wx - r_out, wy - r_out), p["w"], p["h"],
                                           facecolor=col, edgecolor="#1E293B", lw=0.6, zorder=4))
                else:
                    ax.add_patch(Circle((wx, wy), r_out, facecolor=col, edgecolor="#1E293B", lw=0.6, zorder=4))
                ax.add_patch(Circle((wx, wy), p["drill"] / 2.0, facecolor="#0F172A", lw=0, zorder=5))

        # Component label
        ax.text(fp.x, fp.y, f"{fp.ref}\n{fp.label}", color="#FFFFFF",
                fontsize=7.0 if fp.ref.startswith("J") else 7.6,
                fontweight="bold", ha="center", va="center", zorder=6,
                bbox=dict(boxstyle="round,pad=0.14", facecolor="#064E3B", edgecolor="none", alpha=0.78))

    # USB-C clearance callout at top-left
    ax.text(24.0, 2.6, "OPEN EDGE FOR ESP32-C6 USB-C", color="#FDE047",
            fontsize=8.2, fontweight="bold", ha="center", va="center", zorder=6)

    # Legend at bottom outside PCB
    ax.set_xlim(-4, BOARD_W + 4)
    ax.set_ylim(BOARD_H + 7, -6)  # KiCad Y-down orientation!
    ax.set_aspect("equal")
    ax.axis("off")

    ax.set_title("VH96 All-In-One Grove Carrier PCB (98 x 68 mm) - Top View (KiCad / EasyEDA Import Preview)",
                 color="#F8FAFC", fontsize=13, fontweight="bold", pad=12)

    legend_items = [
        ("#EF4444", "5V Rail"),
        ("#F97316", "3V3 Rail"),
        ("#38BDF8", "GND (Bottom Pour)"),
        ("#A855F7", "I2C (SDA/SCL)"),
        ("#FACC15", "GPIO / Patch Signals"),
        ("#94A3B8", "NC / Spare"),
    ]
    lx = 2.0
    for col, txt in legend_items:
        ax.add_patch(Circle((lx, BOARD_H + 3.8), 1.1, facecolor=col, edgecolor="#FFFFFF", lw=0.6))
        ax.text(lx + 2.0, BOARD_H + 3.8, txt, color="#E2E8F0", fontsize=8.5, va="center", ha="left")
        lx += 16.5

    os.makedirs(os.path.dirname(png_path), exist_ok=True)
    plt.tight_layout()
    plt.savefig(png_path, dpi=170, facecolor=fig.get_facecolor())
    plt.close(fig)


def main():
    fps = build_board()
    pcb_path = "exports/pcb/VH96_Carrier.kicad_pcb"
    zip_path = "exports/VH96_Carrier_KiCad.zip"
    png_path = "docs/images/pcb_carrier_preview.png"

    write_kicad_pcb(fps, pcb_path)
    with zipfile.ZipFile(zip_path, "w", zipfile.ZIP_DEFLATED) as zf:
        zf.write(pcb_path, arcname="VH96_Carrier.kicad_pcb")
    render_preview(fps, png_path)

    print(f"Generated {len(fps)} footprints with 0 pad collisions.")
    print(f"  PCB: {pcb_path}")
    print(f"  ZIP: {zip_path}  (Import into EasyEDA Standard: File -> Import -> KiCad)")
    print(f"  PNG: {png_path}")


if __name__ == "__main__":
    main()
