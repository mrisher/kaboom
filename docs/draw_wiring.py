#!/usr/bin/env python3
"""
Generate a clean schematic-style wiring diagram (PNG + SVG) for the VH96
Keep Talking Bomb (M5Stack CoreS3 + EXT.IO2 #1/#2 + Port B/C + FH206).
"""
import os
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.patches import FancyBboxPatch, Circle, Rectangle

OUT_DIR = os.path.join(os.path.dirname(os.path.abspath(__file__)), "images")
os.makedirs(OUT_DIR, exist_ok=True)


def draw_box(ax, x, y, w, h, title, subtitle="", facecolor="#FFFFFF",
             edgecolor="#1E293B", header_color="#1E293B", title_color="#FFFFFF",
             lw=1.8, header_h=0.52, title_size=9.5, sub_size=7.5):
    # Outer body
    body = FancyBboxPatch(
        (x, y), w, h, boxstyle="round,pad=0.04,rounding_size=0.14",
        facecolor=facecolor, edgecolor=edgecolor, linewidth=lw, zorder=2
    )
    ax.add_patch(body)
    # Header strip
    if title:
        hdr = FancyBboxPatch(
            (x, y + h - header_h), w, header_h,
            boxstyle="round,pad=0.04,rounding_size=0.14",
            facecolor=header_color, edgecolor=edgecolor, linewidth=lw, zorder=3
        )
        ax.add_patch(hdr)
        # Flatten bottom corners of header
        rect = Rectangle((x - 0.03, y + h - header_h - 0.04), w + 0.06, 0.16,
                         facecolor=header_color, edgecolor="none", zorder=3)
        ax.add_patch(rect)
        ty = y + h - header_h * (0.36 if subtitle else 0.52)
        ax.text(x + w / 2, ty, title, color=title_color, fontsize=title_size,
                fontweight="bold", ha="center", va="center", zorder=4, family="sans-serif")
        if subtitle:
            ax.text(x + w / 2, y + h - header_h * 0.78, subtitle, color="#CBD5E1",
                    fontsize=sub_size, ha="center", va="center", zorder=4, family="sans-serif")


def draw_pin(ax, x, y, label, side="right", color="#334155", fill="#F1F5F9", fontsize=7.5):
    c = Circle((x, y), 0.11, facecolor=fill, edgecolor=color, linewidth=1.3, zorder=6)
    ax.add_patch(c)
    if side == "right":
        ax.text(x - 0.18, y, label, fontsize=fontsize, ha="right", va="center",
                color="#0F172A", fontweight="bold", zorder=6, family="monospace")
    elif side == "left":
        ax.text(x + 0.18, y, label, fontsize=fontsize, ha="left", va="center",
                color="#0F172A", fontweight="bold", zorder=6, family="monospace")
    elif side == "top":
        ax.text(x, y - 0.22, label, fontsize=fontsize, ha="center", va="top",
                color="#0F172A", fontweight="bold", zorder=6, family="monospace")
    elif side == "bottom":
        ax.text(x, y + 0.22, label, fontsize=fontsize, ha="center", va="bottom",
                color="#0F172A", fontweight="bold", zorder=6, family="monospace")


def draw_wire(ax, pts, color="#D97706", lw=2.2, outline=None, ls="-", zorder=4):
    xs = [p[0] for p in pts]
    ys = [p[1] for p in pts]
    if outline:
        ax.plot(xs, ys, color=outline, linewidth=lw + 1.8, linestyle=ls,
                solid_capstyle="round", solid_joinstyle="round", zorder=zorder - 0.1)
    ax.plot(xs, ys, color=color, linewidth=lw, linestyle=ls,
            solid_capstyle="round", solid_joinstyle="round", zorder=zorder)


def draw_dot(ax, x, y, color="#111827", r=0.09, zorder=7):
    ax.add_patch(Circle((x, y), r, facecolor=color, edgecolor="none", zorder=zorder))


def draw_tag(ax, x, y, text, bg="#FEF3C7", fg="#92400E", border="#D97706", fontsize=7.0):
    ax.text(
        x, y, text, fontsize=fontsize, fontweight="bold", color=fg,
        ha="center", va="center", zorder=8, family="monospace",
        bbox=dict(boxstyle="round,pad=0.18", facecolor=bg, edgecolor=border, linewidth=0.9)
    )


def main():
    fig, ax = plt.subplots(figsize=(20, 12.6), dpi=200)
    fig.patch.set_facecolor("#F8FAFC")
    ax.set_facecolor("#F8FAFC")
    ax.set_xlim(0, 20)
    ax.set_ylim(0, 12.6)
    ax.axis("off")

    # Subtle engineering schematic grid
    for gx in [i * 0.5 for i in range(41)]:
        ax.axvline(gx, color="#E2E8F0", linewidth=0.4, zorder=0)
    for gy in [i * 0.5 for i in range(26)]:
        ax.axhline(gy, color="#E2E8F0", linewidth=0.4, zorder=0)

    # Title banner
    banner = FancyBboxPatch((0.25, 11.75), 19.5, 0.65, boxstyle="round,pad=0.02,rounding_size=0.12",
                            facecolor="#0F172A", edgecolor="#0F172A", zorder=2)
    ax.add_patch(banner)
    ax.text(0.55, 12.16, "VH96 KEEP TALKING BOMB  |  COMPLETE GPIO & GROVE WIRING SCHEMATIC",
            color="#F8FAFC", fontsize=14, fontweight="bold", va="center", family="sans-serif", zorder=3)
    ax.text(0.55, 11.90, "M5Stack CoreS3 (K128) + ESP32-C6 SuperMini (0x30) + EXT.IO2 (0x45) + Port B/C + FH206 Expander",
            color="#94A3B8", fontsize=9.2, va="center", family="sans-serif", zorder=3)
    ax.text(19.45, 12.06, "WIRE COLORS:  RED=5V  |  BLK=GND  |  YEL=GROVE PIN1  |  WHT=GROVE PIN2",
            color="#FDE047", fontsize=8.8, fontweight="bold", ha="right", va="center", family="monospace", zorder=3)

    # Color palette for wires
    C_RED = "#DC2626"      # 5V
    C_BLK = "#1E293B"      # GND
    C_YEL = "#EAB308"      # Grove Pin 1 (Yellow) - outlined dark gold
    C_YEL_OUT = "#854D0E"
    C_WHT = "#FFFFFF"      # Grove Pin 2 (White) - outlined slate
    C_WHT_OUT = "#475569"
    C_I2C = "#2563EB"      # 4-wire I2C Grove cable
    C_UART = "#0891B2"     # 4-wire UART Grove cable

    # =========================================================================
    # ZONE 1 (LEFT TOP): M5Stack CoreS3 + Port A I2C Hub
    # =========================================================================
    zone1 = FancyBboxPatch((0.3, 6.25), 8.2, 5.25, boxstyle="round,pad=0.05,rounding_size=0.18",
                           facecolor="#EFF6FF", edgecolor="#93C5FD", linewidth=1.3, linestyle="--", zorder=1)
    ax.add_patch(zone1)
    ax.text(0.5, 11.33, "ZONE A: M5STACK CORES3 + PORT A I2C BUS (DIRECT 4-PIN GROVE CABLES)",
            fontsize=8.8, fontweight="bold", color="#1D4ED8", va="center", zorder=2)

    # CoreS3 box
    draw_box(ax, 0.55, 7.2, 2.75, 3.8, "M5Stack CoreS3", "ESP32-S3 + DinBase (USB-C 5V)",
             facecolor="#FFFFFF", header_color="#1E3A8A", header_h=0.65)
    ax.text(1.925, 10.12, "Internal: BMI270 IMU,\nSpeaker, LTR-553, Flash",
            fontsize=7.3, ha="center", va="center", color="#475569", zorder=4)

    # CoreS3 ports (right side) - ONLY Port A is used! Port B & C stay empty (no standoffs cut!)
    draw_pin(ax, 3.30, 9.45, "Port A (Red) I2C ONLY!", side="right", color="#DC2626", fill="#FEE2E2", fontsize=7.0)
    draw_pin(ax, 3.30, 8.55, "Port B (EMPTY - blocked)", side="right", color="#94A3B8", fill="#F1F5F9", fontsize=6.6)
    draw_pin(ax, 3.30, 7.65, "Port C (EMPTY - blocked)", side="right", color="#94A3B8", fill="#F1F5F9", fontsize=6.6)

    # Port A I2C Hub box (1x 6-port Grove I2C Hub = 1 IN + 5 downstream slots -> fits ALL 5 I2C devices!)
    draw_box(ax, 4.35, 8.15, 3.85, 2.85, "1x Grove 6-Port I2C Hub", "1 IN + 5 Slots on Port A (ALL I2C Devices)",
             facecolor="#FFFFFF", header_color="#1D4ED8", header_h=0.60)

    # CoreS3 Port A -> I2C Hub cable
    draw_wire(ax, [(3.30, 9.45), (4.35, 9.45)], color=C_I2C, lw=3.8)
    draw_tag(ax, 3.83, 9.72, "Grove 4p", bg="#DBEAFE", fg="#1E40AF", border="#3B82F6", fontsize=6.6)

    # Hub outputs (all 5 downstream slots!)
    draw_pin(ax, 4.35, 9.45, "IN", side="left", color=C_I2C, fill="#DBEAFE", fontsize=7.2)
    draw_pin(ax, 8.20, 10.12, "Slot 1 -> ESP32-C6 IO (0x30)", side="right", color=C_I2C, fill="#DBEAFE", fontsize=6.9)
    draw_pin(ax, 8.20, 9.68,  "Slot 2 -> 1x EXT.IO2 (0x45)", side="right", color=C_I2C, fill="#DBEAFE", fontsize=6.9)
    draw_pin(ax, 8.20, 9.24,  "Slot 3 -> Bottom OLED (0x3C)", side="right", color="#16A34A", fill="#DCFCE7", fontsize=6.9)
    draw_pin(ax, 8.20, 8.80,  "Slot 4 -> Haptic LRA (0x5A)", side="right", color="#16A34A", fill="#DCFCE7", fontsize=6.9)
    draw_pin(ax, 8.20, 8.36,  "Slot 5 -> FH206 Board (0x20)", side="right", color="#D97706", fill="#FEF3C7", fontsize=6.9)

    # Small OLED & Haptic verified cards inside Zone A bottom
    draw_box(ax, 4.35, 6.45, 1.80, 1.25, "0.96\" OLED", "0x3C  [OK]", facecolor="#F0FDF4",
             edgecolor="#16A34A", header_color="#15803D", header_h=0.52, title_size=8.5, sub_size=7.0)
    ax.text(5.25, 6.67, "Direct Grove\nI2C cable", fontsize=7.0, ha="center", va="center", color="#166534", zorder=4)

    draw_box(ax, 6.40, 6.45, 1.80, 1.25, "Haptic LRA", "0x5A  [OK]", facecolor="#F0FDF4",
             edgecolor="#16A34A", header_color="#15803D", header_h=0.52, title_size=8.5, sub_size=7.0)
    ax.text(7.30, 6.67, "Direct Grove\nI2C (220Hz LRA)", fontsize=7.0, ha="center", va="center", color="#166534", zorder=4)

    # Hub -> OLED & Haptic cables
    draw_wire(ax, [(8.20, 9.24), (8.34, 9.24), (8.34, 7.98), (5.25, 7.98), (5.25, 7.70)], color="#16A34A", lw=2.5)
    draw_wire(ax, [(8.20, 8.80), (8.42, 8.80), (8.42, 7.88), (7.30, 7.88), (7.30, 7.70)], color="#16A34A", lw=2.5)
    # Hub Slot 5 -> FH206 Patchboard expander (runs cleanly down Zone A/B right margin)
    draw_wire(ax, [(8.20, 8.36), (8.49, 8.36), (8.49, 2.06), (8.30, 2.06)], color="#D97706", lw=2.2)

    # =========================================================================
    # ZONE 2 (LEFT BOTTOM): ESP32-C6 Side 2 (G18/G19/G20) + FH206 Patchboard
    # =========================================================================
    zone2 = FancyBboxPatch((0.3, 1.25), 8.2, 4.75, boxstyle="round,pad=0.05,rounding_size=0.18",
                           facecolor="#F0FDFA", edgecolor="#5EEAD4", linewidth=1.3, linestyle="--", zorder=1)
    ax.add_patch(zone2)
    ax.text(0.5, 5.82, "ZONE B: ESP32-C6 SIDE 2 (G18 REED, G19 LED15, G20 KEYPAD) + FH206",
            fontsize=8.6, fontweight="bold", color="#0F766E", va="center", zorder=2)

    # ESP32-C6 Side 2 header breakout (replaces blocked CoreS3 Port B & Port C!)
    draw_box(ax, 0.55, 3.25, 2.02, 2.22, "ESP32-C6 Side 2", "5V, 3V3, GND, 18..20", facecolor="#FFFFFF",
             header_color="#CA8A04", header_h=0.48, title_size=8.2, sub_size=6.6)
    draw_pin(ax, 2.57, 4.86, "5V Rail",  side="right", color=C_RED, fill="#FEE2E2", fontsize=6.5)
    draw_pin(ax, 2.57, 4.62, "3V3 Rail", side="right", color="#EA580C", fill="#FFEDD5", fontsize=6.5)
    draw_pin(ax, 2.57, 4.38, "GND Rail", side="right", color=C_BLK, fill="#E2E8F0", fontsize=6.5)
    draw_pin(ax, 2.57, 4.10, "G19 (LED15)", side="right", color=C_YEL_OUT, fill="#FEF9C3", fontsize=6.5)
    draw_pin(ax, 2.57, 3.82, "G18 (Reed)",  side="right", color=C_WHT_OUT, fill="#FFFFFF", fontsize=6.5)
    draw_pin(ax, 2.57, 3.54, "G20 (KeyRX)", side="right", color=C_UART, fill="#E0F2FE", fontsize=6.5)

    # 5-LED ZIP Stick (solder pads) + 10-LED Grove Stick (Grove IN) Daisy Chain
    draw_box(ax, 3.25, 4.25, 2.25, 1.25, "5-LED ZIP Stick", "35129 (Solder Pads 0..4)", facecolor="#FFFFFF",
             header_color="#B45309", header_h=0.45, title_size=8.0, sub_size=6.4)
    draw_pin(ax, 3.25, 4.86, "5V", side="left", color=C_RED, fill="#FEE2E2", fontsize=6.7)
    draw_pin(ax, 3.25, 4.63, "GND", side="left", color=C_BLK, fill="#E2E8F0", fontsize=6.7)
    draw_pin(ax, 3.25, 4.40, "DIN", side="left", color=C_YEL_OUT, fill="#FEF9C3", fontsize=6.7)
    draw_pin(ax, 5.50, 4.86, "5V", side="right", color=C_RED, fill="#FEE2E2", fontsize=6.7)
    draw_pin(ax, 5.50, 4.63, "GND", side="right", color=C_BLK, fill="#E2E8F0", fontsize=6.7)
    draw_pin(ax, 5.50, 4.40, "DOUT", side="right", color=C_YEL_OUT, fill="#FEF9C3", fontsize=6.7)

    draw_box(ax, 6.20, 4.25, 2.10, 1.25, "10-LED Grove Bar", "104020131 (Grove IN 5..14)", facecolor="#FFFFFF",
             header_color="#B45309", header_h=0.45, title_size=8.0, sub_size=6.4)
    draw_pin(ax, 6.20, 4.86, "5V", side="left", color=C_RED, fill="#FEE2E2", fontsize=6.7)
    draw_pin(ax, 6.20, 4.63, "GND", side="left", color=C_BLK, fill="#E2E8F0", fontsize=6.7)
    draw_pin(ax, 6.20, 4.40, "SIG", side="left", color=C_YEL_OUT, fill="#FEF9C3", fontsize=6.7)

    # Wires C6 Side 2 -> 5-LED -> 10-LED
    draw_wire(ax, [(2.57, 4.86), (3.25, 4.86)], color=C_RED, lw=2.0)
    draw_wire(ax, [(2.57, 4.38), (2.82, 4.38), (2.82, 4.63), (3.25, 4.63)], color=C_BLK, lw=2.0)
    draw_wire(ax, [(2.57, 4.10), (3.00, 4.10), (3.00, 4.40), (3.25, 4.40)], color=C_YEL, outline=C_YEL_OUT, lw=2.0)

    draw_wire(ax, [(5.50, 4.86), (6.20, 4.86)], color=C_RED, lw=2.0)
    draw_wire(ax, [(5.50, 4.63), (6.20, 4.63)], color=C_BLK, lw=2.0)
    draw_wire(ax, [(5.50, 4.40), (6.20, 4.40)], color=C_YEL, outline=C_YEL_OUT, lw=2.0)
    draw_tag(ax, 5.85, 5.15, "3 wires", bg="#FEF3C7", fg="#92400E", border="#D97706", fontsize=6.2)

    # Reed Switch box (NO 5V! Wire Reed VCC(Red)->C6 GND and SIG(Yel)->C6 G18!)
    draw_box(ax, 3.25, 2.82, 3.15, 1.22, "Magnetic Reed Sw (3.3V SAFE!)", "101020038 - NO 5V on G18!", facecolor="#FFFFFF",
             header_color="#334155", header_h=0.45, title_size=7.7, sub_size=6.5)
    draw_pin(ax, 3.25, 3.41, "VCC (Red->C6 GND)", side="left", color=C_BLK, fill="#E2E8F0", fontsize=6.2)
    draw_pin(ax, 3.25, 3.19, "GND (Leave NC!)", side="left", color="#94A3B8", fill="#F8FAFC", fontsize=6.2)
    draw_pin(ax, 3.25, 2.97, "SIG (Yel->C6 G18)", side="left", color=C_WHT_OUT, fill="#FFFFFF", fontsize=6.2)
    draw_dot(ax, 2.82, 4.38, C_BLK)
    draw_wire(ax, [(2.82, 4.38), (2.82, 3.41), (3.25, 3.41)], color=C_BLK, lw=1.9)
    draw_wire(ax, [(2.57, 3.82), (2.70, 3.82), (2.70, 2.97), (3.25, 2.97)], color=C_WHT, outline=C_WHT_OUT, lw=2.0)

    # 12-Key Keypad box (now wired to C6 Side 2: 3V3, GND, G20 RX!)
    draw_box(ax, 0.55, 1.45, 2.92, 1.22, "12-Key Touch Keypad", "101020636 (C6 G20 RX, 3V3)", facecolor="#FFFFFF",
             header_color="#0369A1", header_h=0.46, title_size=8.0, sub_size=6.5)
    ax.text(2.01, 1.82, "3 wires to C6 Side 2:\nRed->3V3, Blk->GND\nKeypad TX -> C6 G20",
            fontsize=6.6, ha="center", va="center", color="#0C4A6E", zorder=4)
    # Route G20 (UART RX) neatly down to Keypad box
    draw_wire(ax, [(2.57, 3.54), (2.63, 3.54), (2.63, 2.67)], color=C_UART, lw=2.2)

    # FH206 Patchboard Missing-Hardware Callout Box
    draw_box(ax, 3.72, 1.45, 4.58, 1.22, "FH206 2x6 Patchboard (NEEDS EXPANDER!)",
             "TX 0..5 <-> RX A..F  (12 raw underside pins)", facecolor="#FFFBEB",
             edgecolor="#D97706", header_color="#B45309", header_h=0.48, title_size=8.1, sub_size=6.7)
    ax.text(6.01, 1.81, "Top side: FCR60 solid-core wire (in order) or M-M jumpers\n"
                        "Underside: Add 1x MCP23017 / PCF8575 I2C 16-IO board\n"
                        "on free Port A Hub slot (0x20) + 12x F-F Dupont wires",
            fontsize=6.8, ha="center", va="center", color="#78350F", fontweight="bold", zorder=4)

    # =========================================================================
    # ZONE 3 (RIGHT TOP): ESP32-C6 SuperMini (0x30) -> Encoder, Clock, 24-Ring, Morse LED
    # =========================================================================
    zone3 = FancyBboxPatch((8.85, 6.25), 10.85, 5.25, boxstyle="round,pad=0.05,rounding_size=0.18",
                           facecolor="#FEFCE8", edgecolor="#FACC15", linewidth=1.3, linestyle="--", zorder=1)
    ax.add_patch(zone3)
    ax.text(9.05, 11.33, "ZONE C: ESP32-C6 SUPERMINI (I2C 0x30, SDA=6 SCL=7) -> 4 OFFICIAL-LIBRARY MODULES",
            fontsize=8.6, fontweight="bold", color="#854D0E", va="center", zorder=2)

    # I2C cable from Hub Slot 1 -> ESP32-C6 (Red=5V, Blk=GND, Wht=G6 SDA, Yel=G7 SCL)
    draw_wire(ax, [(8.20, 10.12), (9.15, 10.12)], color=C_I2C, lw=3.6)

    # ESP32-C6 SuperMini Box
    draw_box(ax, 9.15, 6.75, 2.55, 4.25, "ESP32-C6 SuperMini", "I2C 0x30 (G6=SDA G7=SCL)", facecolor="#FFFFFF",
             header_color="#CA8A04", header_h=0.62, title_size=9.1, sub_size=6.8)
    draw_pin(ax, 9.15, 10.12, "I2C", side="left", color=C_I2C, fill="#DBEAFE", fontsize=7.0)
    ax.text(9.26, 8.85, "Hub Slot 1\n4 wires:\nRed -> 5V*\nBlk -> GND\nWht -> G6\nYel -> G7\n\n*5V feeds\nC6 LDO ->\n3V3 rail!",
            fontsize=6.3, ha="left", va="center", color="#1E3A8A",
            bbox=dict(boxstyle="round,pad=0.22", facecolor="#EFF6FF", edgecolor="#93C5FD", lw=0.8), zorder=4)

    # Header strip pins on right edge of ESP32-C6 SuperMini (all on TX/RX/0..7 side!)
    io1_y = {
        "5V":  10.12,
        "GND":  9.78,
        "IO0":  9.38,
        "IO1":  9.04,
        "IO2":  8.64,
        "IO3":  8.30,
        "IO4":  7.90,
        "IO5":  7.56,
        "IO6":  7.16,
        "IO7":  6.88,
    }
    c6_labels = {
        "5V": "3V3 Rail", "GND": "GND Rail",
        "IO0": "G0 (PCNT)", "IO1": "G1 (PCNT)",
        "IO2": "G2 (CLK)",  "IO3": "G3 (DIO)",
        "IO4": "G4 (DCKI)", "IO5": "G5 (DI)",
        "IO6": "TX (G16)",  "IO7": "RX (G17)",
    }
    for name, py in io1_y.items():
        if name == "5V":
            draw_pin(ax, 11.70, py, c6_labels[name], side="right", color=C_RED, fill="#FEE2E2", fontsize=6.9)
        elif name == "GND":
            draw_pin(ax, 11.70, py, c6_labels[name], side="right", color=C_BLK, fill="#E2E8F0", fontsize=6.9)
        else:
            draw_pin(ax, 11.70, py, c6_labels[name], side="right", color="#334155", fill="#FEF9C3", fontsize=6.8)

    # Shared 5V & GND vertical power bus bars for ESP32-C6 Expansion Board
    bus1_5v_x = 12.25
    bus1_gnd_x = 12.55
    draw_wire(ax, [(11.70, io1_y["5V"]), (bus1_5v_x, io1_y["5V"])], color=C_RED, lw=2.3)
    draw_wire(ax, [(bus1_5v_x, 10.48), (bus1_5v_x, 6.86)], color=C_RED, lw=2.3)
    draw_dot(ax, bus1_5v_x, io1_y["5V"], C_RED, r=0.07)
    draw_wire(ax, [(11.70, io1_y["GND"]), (bus1_gnd_x, io1_y["GND"])], color=C_BLK, lw=2.3)
    draw_wire(ax, [(bus1_gnd_x, 10.34), (bus1_gnd_x, 6.72)], color=C_BLK, lw=2.3)
    draw_dot(ax, bus1_gnd_x, io1_y["GND"], C_BLK, r=0.07)
    draw_tag(ax, 12.40, 10.86, "Exp. 3V3 & GND", bg="#FFEDD5", fg="#9A3412", border="#EA580C", fontsize=6.1)

    # 4 Modules on ESP32-C6 SuperMini (stacked cleanly on right)
    mod1_specs = [
        ("Rotary Encoder (PCNT)", "111020001 [VERIFIED OK]", 9.95, "#0F766E",
         "NC / 3V3 (No 5V!)", ("IO0", "SIGA (Yel)", "YEL"), ("IO1", "SIGB (Wht)", "WHT"), ""),
        ("4-Digit Clock (TM1637)", "104030003 (Official Lib - OK)", 8.75, "#1D4ED8",
         "3V3 (Red)", ("IO2", "CLK (Yel)", "YEL"), ("IO3", "DIO (Wht)", "WHT"), "3V3 rail"),
        ("24-LED Ring (MY9221)", "104030013 (Grove_LED_Bar - OK)", 7.55, "#7C3AED",
         "3V3 (Red)", ("IO4", "DCKI", "WHT"), ("IO5", "DI", "YEL"), "3V3 rail"),
        ("Morse 8mm RGB (P9813)", "104020048 (ChainableLED - OK)", 6.38, "#BE185D",
         "3V3 (Red)", ("IO6", "CI/CLK (Yel)", "YEL"), ("IO7", "DI/DATA (Wht)", "WHT"), "IN socket + 3V3"),
    ]

    mod_x = 15.10
    mod_w = 4.35
    mod_h = 1.06
    for idx, (mtitle, msub, my, mcol, vcc_lbl, p1, p2, note) in enumerate(mod1_specs):
        draw_box(ax, mod_x, my, mod_w, mod_h, mtitle, msub, facecolor="#FFFFFF",
                 header_color=mcol, header_h=0.40, title_size=8.3, sub_size=6.7)
        # 4 pins spaced cleanly below header (header ends at my + 0.66)
        ys_m = [my + 0.53, my + 0.39, my + 0.25, my + 0.11]
        vcc_col = "#94A3B8" if idx == 0 else C_RED
        vcc_fill = "#F8FAFC" if idx == 0 else ("#FFEDD5" if "3V3" in vcc_lbl else "#FEE2E2")
        draw_pin(ax, mod_x, ys_m[0], vcc_lbl, side="left", color=vcc_col, fill=vcc_fill, fontsize=6.5)
        draw_pin(ax, mod_x, ys_m[1], "GND (Blk)", side="left", color=C_BLK, fill="#E2E8F0", fontsize=6.6)
        c1_col = C_YEL_OUT if p1[2] == "YEL" else C_WHT_OUT
        c1_fill = "#FEF9C3" if p1[2] == "YEL" else "#FFFFFF"
        c2_col = C_YEL_OUT if p2[2] == "YEL" else C_WHT_OUT
        c2_fill = "#FEF9C3" if p2[2] == "YEL" else "#FFFFFF"
        draw_pin(ax, mod_x, ys_m[2], p1[1], side="left", color=c1_col, fill=c1_fill, fontsize=6.6)
        draw_pin(ax, mod_x, ys_m[3], p2[1], side="left", color=c2_col, fill=c2_fill, fontsize=6.6)

        if note:
            draw_tag(ax, mod_x + mod_w - 0.95, my + 0.22, note, bg="#FEF3C7", fg="#92400E", border="#D97706", fontsize=6.2)

        # Tap Power & GND from bus (leave Encoder Red disconnected from 5V!)
        if idx != 0:
            draw_dot(ax, bus1_5v_x, ys_m[0], C_RED, r=0.06)
            draw_wire(ax, [(bus1_5v_x, ys_m[0]), (mod_x, ys_m[0])], color=C_RED, lw=1.5)
        draw_dot(ax, bus1_gnd_x, ys_m[1], C_BLK, r=0.06)
        draw_wire(ax, [(bus1_gnd_x, ys_m[1]), (mod_x, ys_m[1])], color=C_BLK, lw=1.5)

        # Route IO signals neatly with staggered vertical lanes
        lane1 = 13.05 + idx * 0.45
        lane2 = 13.25 + idx * 0.45
        y_src1 = io1_y[p1[0]]
        y_src2 = io1_y[p2[0]]
        if p1[2] == "YEL":
            draw_wire(ax, [(11.70, y_src1), (lane1, y_src1), (lane1, ys_m[2]), (mod_x, ys_m[2])],
                      color=C_YEL, outline=C_YEL_OUT, lw=2.0)
        else:
            draw_wire(ax, [(11.70, y_src1), (lane1, y_src1), (lane1, ys_m[2]), (mod_x, ys_m[2])],
                      color=C_WHT, outline=C_WHT_OUT, lw=2.0)

        if p2[2] == "YEL":
            draw_wire(ax, [(11.70, y_src2), (lane2, y_src2), (lane2, ys_m[3]), (mod_x, ys_m[3])],
                      color=C_YEL, outline=C_YEL_OUT, lw=2.0)
        else:
            draw_wire(ax, [(11.70, y_src2), (lane2, y_src2), (lane2, ys_m[3]), (mod_x, ys_m[3])],
                      color=C_WHT, outline=C_WHT_OUT, lw=2.0)

    # =========================================================================
    # ZONE 4 (RIGHT BOTTOM): EXT.IO2 #2 (0x46) -> Simon R/Y/B + Morse TX Keycap
    # =========================================================================
    zone4 = FancyBboxPatch((8.85, 1.25), 10.85, 4.75, boxstyle="round,pad=0.05,rounding_size=0.18",
                           facecolor="#FDF2F8", edgecolor="#F472B6", linewidth=1.3, linestyle="--", zorder=1)
    ax.add_patch(zone4)
    ax.text(9.05, 5.82, "ZONE D: SINGLE EXT.IO2 (DEFAULT 0x45 - NO SETIO2 NEEDED!) -> 4 ILLUMINATED BUTTONS",
            fontsize=8.6, fontweight="bold", color="#9D174D", va="center", zorder=2)

    # I2C cable from Hub Slot 2 -> EXT.IO2
    draw_wire(ax, [(8.20, 9.68), (8.62, 9.68), (8.62, 4.78), (9.15, 4.78)], color=C_I2C, lw=3.6)

    # EXT.IO2 Box
    draw_box(ax, 9.15, 1.48, 2.55, 4.12, "EXT.IO2 (Buttons)", "Addr: 0x45 (or 0x46)", facecolor="#FFFFFF",
             header_color="#BE185D", header_h=0.58, title_size=9.2, sub_size=7.2)
    draw_pin(ax, 9.15, 4.78, "I2C", side="left", color=C_I2C, fill="#DBEAFE", fontsize=7.0)

    io2_y = {
        "5V":  4.72,
        "GND": 4.40,
        "IO0": 4.02,
        "IO1": 3.70,
        "IO2": 3.38,
        "IO3": 3.06,
        "IO4": 2.66,
        "IO5": 2.34,
        "IO6": 2.02,
        "IO7": 1.70,
    }
    for name, py in io2_y.items():
        if name == "5V":
            draw_pin(ax, 11.70, py, "5V", side="right", color=C_RED, fill="#FEE2E2", fontsize=7.2)
        elif name == "GND":
            draw_pin(ax, 11.70, py, "GND", side="right", color=C_BLK, fill="#E2E8F0", fontsize=7.2)
        elif name in ("IO0", "IO2", "IO4", "IO6"):
            draw_pin(ax, 11.70, py, f"{name} (Btn)", side="right", color="#334155", fill="#FFFFFF", fontsize=6.9)
        else:
            lbl = f"{name} (RGB)" if name == "IO7" else f"{name} (LED)"
            draw_pin(ax, 11.70, py, lbl, side="right", color="#9D174D", fill="#FEF9C3", fontsize=6.9)

    # Shared 5V & GND bus for EXT.IO2 #2 (full vertical span across all 4 buttons)
    bus2_5v_x = 12.25
    bus2_gnd_x = 12.55
    draw_wire(ax, [(11.70, io2_y["5V"]), (bus2_5v_x, io2_y["5V"])], color=C_RED, lw=2.3)
    draw_wire(ax, [(bus2_5v_x, 5.12), (bus2_5v_x, 1.82)], color=C_RED, lw=2.3)
    draw_dot(ax, bus2_5v_x, io2_y["5V"], C_RED, r=0.07)
    draw_wire(ax, [(11.70, io2_y["GND"]), (bus2_gnd_x, io2_y["GND"])], color=C_BLK, lw=2.3)
    draw_wire(ax, [(bus2_gnd_x, 4.99), (bus2_gnd_x, 1.69)], color=C_BLK, lw=2.3)
    draw_dot(ax, bus2_gnd_x, io2_y["GND"], C_BLK, r=0.07)
    draw_tag(ax, 12.40, 5.44, "Shared 5V/GND Bus", bg="#FEE2E2", fg="#991B1B", border="#DC2626", fontsize=6.4)

    mod2_specs = [
        ("Simon RED Button", "111020044 (IO0 Btn / IO1 LED)", 4.65, "#DC2626",
         ("IO0", "SIG2 Btn (Wht)", "WHT"), ("IO1", "SIG1 LED (Yel)", "YEL")),
        ("Simon YELLOW Button", "111020045 (IO2 Btn / IO3 LED)", 3.55, "#CA8A04",
         ("IO2", "SIG2 Btn (Wht)", "WHT"), ("IO3", "SIG1 LED (Yel)", "YEL")),
        ("Simon BLUE Button", "111020046 (IO4 Btn / IO5 LED)", 2.45, "#2563EB",
         ("IO4", "SIG2 Btn (Wht)", "WHT"), ("IO5", "SIG1 LED (Yel)", "YEL")),
        ("Morse TX Keycap", "111020049 (IO6 Btn / IO7 RGB)", 1.35, "#4F46E5",
         ("IO6", "SIG1 Btn (Wht)", "WHT"), ("IO7", "SIG2 RGB (Yel)", "YEL")),
    ]

    mod2_h = 0.99
    for idx, (mtitle, msub, my, mcol, p1, p2) in enumerate(mod2_specs):
        draw_box(ax, mod_x, my, mod_w, mod2_h, mtitle, msub, facecolor="#FFFFFF",
                 header_color=mcol, header_h=0.38, title_size=8.2, sub_size=6.6)
        ys_m = [my + 0.47, my + 0.34, my + 0.21, my + 0.08]
        draw_pin(ax, mod_x, ys_m[0], "5V (Red)", side="left", color=C_RED, fill="#FEE2E2", fontsize=6.5)
        draw_pin(ax, mod_x, ys_m[1], "GND (Blk)", side="left", color=C_BLK, fill="#E2E8F0", fontsize=6.5)
        draw_pin(ax, mod_x, ys_m[2], p1[1], side="left", color=C_WHT_OUT, fill="#FFFFFF", fontsize=6.5)
        draw_pin(ax, mod_x, ys_m[3], p2[1], side="left", color=C_YEL_OUT, fill="#FEF9C3", fontsize=6.5)

        draw_dot(ax, bus2_5v_x, ys_m[0], C_RED, r=0.06)
        draw_wire(ax, [(bus2_5v_x, ys_m[0]), (mod_x, ys_m[0])], color=C_RED, lw=1.5)
        draw_dot(ax, bus2_gnd_x, ys_m[1], C_BLK, r=0.06)
        draw_wire(ax, [(bus2_gnd_x, ys_m[1]), (mod_x, ys_m[1])], color=C_BLK, lw=1.5)

        lane1 = 13.00 + idx * 0.48
        lane2 = 13.22 + idx * 0.48
        draw_wire(ax, [(11.70, io2_y[p1[0]]), (lane1, io2_y[p1[0]]), (lane1, ys_m[2]), (mod_x, ys_m[2])],
                  color=C_WHT, outline=C_WHT_OUT, lw=2.0)
        draw_wire(ax, [(11.70, io2_y[p2[0]]), (lane2, io2_y[p2[0]]), (lane2, ys_m[3]), (mod_x, ys_m[3])],
                  color=C_YEL, outline=C_YEL_OUT, lw=2.0)

    # =========================================================================
    # BOTTOM LEGEND BAR
    # =========================================================================
    leg = FancyBboxPatch((0.3, 0.20), 19.4, 0.82, boxstyle="round,pad=0.03,rounding_size=0.12",
                         facecolor="#FFFFFF", edgecolor="#CBD5E1", linewidth=1.2, zorder=2)
    ax.add_patch(leg)
    ax.text(0.55, 0.78, "LEGEND & GROVE STANDARD PINOUT", fontsize=8.5, fontweight="bold",
            color="#0F172A", va="center", zorder=3)

    # Legend wire swatches
    items = [
        (0.55, 0.42, C_I2C, None, 3.5, "Direct 4-pin Grove I2C Cable"),
        (3.85, 0.42, C_UART, None, 3.2, "Direct 4-pin Grove UART Cable"),
        (7.15, 0.42, C_RED, None, 2.4, "5V Power (Grove Pin 3 - Red)"),
        (10.35, 0.42, C_BLK, None, 2.4, "GND (Grove Pin 4 - Black)"),
        (13.20, 0.42, C_YEL, C_YEL_OUT, 2.4, "SIG1 (Grove Pin 1 - Yellow)"),
        (16.35, 0.42, C_WHT, C_WHT_OUT, 2.4, "SIG2 (Grove Pin 2 - White)"),
    ]
    for lx, ly, col, out, lw, txt in items:
        draw_wire(ax, [(lx, ly), (lx + 0.55, ly)], color=col, outline=out, lw=lw, zorder=4)
        ax.text(lx + 0.68, ly, txt, fontsize=7.6, va="center", color="#1E293B", fontweight="bold", zorder=4)

    ax.text(19.45, 0.78, "Note: All 5V/GND pins on each EXT.IO2 share a common power bus (breadboard strip, splitter, or spliced rail).",
            fontsize=7.6, ha="right", va="center", color="#475569", zorder=3)

    png_path = os.path.join(OUT_DIR, "gpio_wiring_diagram.png")
    svg_path = os.path.join(OUT_DIR, "gpio_wiring_diagram.svg")
    fig.savefig(png_path, dpi=200, bbox_inches="tight", pad_inches=0.15)
    fig.savefig(svg_path, bbox_inches="tight", pad_inches=0.15)
    plt.close(fig)
    print(f"Saved: {png_path}")
    print(f"Saved: {svg_path}")


if __name__ == "__main__":
    main()
