#!/usr/bin/env python3
"""
Bake editable SVG artwork in firmware/cores3/assets/svg/ into compact 1-bit
PROGMEM bitmaps (src/hal/glyph_bitmaps.h) for M5GFX canvas.drawBitmap().

Why 1-bit bitmaps instead of runtime SVG parsing?
  - Zero runtime SVG parser library or heap allocations
  - 120x120 px = 1,800 bytes per glyph (10.8 KB total in 16 MB Flash, 0 B SRAM)
  - Tintable to any RGB565 color at runtime with a single drawBitmap() call
  - 100% identical vector artwork to the printed VH96 manuals

Run:
  python3 firmware/cores3/assets/build_assets.py
"""
import os
import subprocess
import tempfile
from PIL import Image

ASSETS_DIR = os.path.dirname(os.path.abspath(__file__))
SVG_DIR = os.path.join(ASSETS_DIR, "svg")
OUT_H = os.path.normpath(os.path.join(ASSETS_DIR, "..", "src", "hal", "glyph_bitmaps.h"))

GLYPH_W = 120  # Must be a multiple of 8 (15 bytes per row)
GLYPH_H = 120

GLYPHS = [
    ("glyph_0_reticle.svg",   "GLYPH_BMP_RETICLE"),
    ("glyph_1_prism.svg",     "GLYPH_BMP_PRISM"),
    ("glyph_2_trident.svg",   "GLYPH_BMP_TRIDENT"),
    ("glyph_3_hourglass.svg", "GLYPH_BMP_HOURGLASS"),
    ("glyph_4_coil.svg",      "GLYPH_BMP_COIL"),
    ("glyph_5_orbit.svg",     "GLYPH_BMP_ORBIT"),
    ("glyph_6_anvil.svg",     "GLYPH_BMP_ANVIL"),
    ("glyph_7_radar.svg",     "GLYPH_BMP_RADAR"),
    ("glyph_8_shield.svg",    "GLYPH_BMP_SHIELD"),
    ("glyph_9_crown.svg",     "GLYPH_BMP_CROWN"),
    ("glyph_10_anchor.svg",   "GLYPH_BMP_ANCHOR"),
    ("glyph_11_eye.svg",      "GLYPH_BMP_EYE"),
    ("glyph_12_keyhole.svg",  "GLYPH_BMP_KEYHOLE"),
    ("glyph_13_bolt.svg",     "GLYPH_BMP_BOLT"),
    ("glyph_14_compass.svg",  "GLYPH_BMP_COMPASS"),
    ("glyph_15_tuning.svg",   "GLYPH_BMP_TUNING"),
    # NORMAL pool (20 glyphs from game-icons abstract set, indices 16..35)
    ("glyph_16_abstract_019.svg", "GLYPH_BMP_ABSTRACT_019"),
    ("glyph_17_abstract_008.svg", "GLYPH_BMP_ABSTRACT_008"),
    ("glyph_18_abstract_009.svg", "GLYPH_BMP_ABSTRACT_009"),
    ("glyph_19_abstract_042.svg", "GLYPH_BMP_ABSTRACT_042"),
    ("glyph_20_abstract_041.svg", "GLYPH_BMP_ABSTRACT_041"),
    ("glyph_21_abstract_030.svg", "GLYPH_BMP_ABSTRACT_030"),
    ("glyph_22_abstract_031.svg", "GLYPH_BMP_ABSTRACT_031"),
    ("glyph_23_abstract_033.svg", "GLYPH_BMP_ABSTRACT_033"),
    ("glyph_24_abstract_034.svg", "GLYPH_BMP_ABSTRACT_034"),
    ("glyph_25_abstract_023.svg", "GLYPH_BMP_ABSTRACT_023"),
    ("glyph_26_abstract_024.svg", "GLYPH_BMP_ABSTRACT_024"),
    ("glyph_27_abstract_010.svg", "GLYPH_BMP_ABSTRACT_010"),
    ("glyph_28_abstract_016.svg", "GLYPH_BMP_ABSTRACT_016"),
    ("glyph_29_abstract_083.svg", "GLYPH_BMP_ABSTRACT_083"),
    ("glyph_30_abstract_058.svg", "GLYPH_BMP_ABSTRACT_058"),
    ("glyph_31_abstract_043.svg", "GLYPH_BMP_ABSTRACT_043"),
    ("glyph_32_abstract_001.svg", "GLYPH_BMP_ABSTRACT_001"),
    ("glyph_33_abstract_003.svg", "GLYPH_BMP_ABSTRACT_003"),
    ("glyph_34_abstract_053.svg", "GLYPH_BMP_ABSTRACT_053"),
    ("glyph_35_abstract_095.svg", "GLYPH_BMP_ABSTRACT_095"),
    # HARD extension pool (20 glyphs from game-icons, indices 36..55)
    ("glyph_36_clover.svg",             "GLYPH_BMP_CLOVER"),
    ("glyph_37_clover_spiked.svg",      "GLYPH_BMP_CLOVER_SPIKED"),
    ("glyph_38_convergence_target.svg", "GLYPH_BMP_CONVERGENCE_TARGET"),
    ("glyph_39_contract.svg",           "GLYPH_BMP_CONTRACT"),
    ("glyph_40_death_juice.svg",        "GLYPH_BMP_DEATH_JUICE"),
    ("glyph_41_death_skull.svg",        "GLYPH_BMP_DEATH_SKULL"),
    ("glyph_42_diamonds_smile.svg",     "GLYPH_BMP_DIAMONDS_SMILE"),
    ("glyph_43_devil_mask.svg",         "GLYPH_BMP_DEVIL_MASK"),
    ("glyph_44_dead_head.svg",          "GLYPH_BMP_DEAD_HEAD"),
    ("glyph_45_diablo_skull.svg",       "GLYPH_BMP_DIABLO_SKULL"),
    ("glyph_46_desert_skull.svg",       "GLYPH_BMP_DESERT_SKULL"),
    ("glyph_47_dripping_blade.svg",     "GLYPH_BMP_DRIPPING_BLADE"),
    ("glyph_48_dripping_goo.svg",       "GLYPH_BMP_DRIPPING_GOO"),
    ("glyph_49_dripping_honey.svg",     "GLYPH_BMP_DRIPPING_HONEY"),
    ("glyph_50_dripping_knife.svg",     "GLYPH_BMP_DRIPPING_KNIFE"),
    ("glyph_51_dripping_star.svg",      "GLYPH_BMP_DRIPPING_STAR"),
    ("glyph_52_dripping_stone.svg",     "GLYPH_BMP_DRIPPING_STONE"),
    ("glyph_53_droplets.svg",           "GLYPH_BMP_DROPLETS"),
    ("glyph_54_fireflake.svg",          "GLYPH_BMP_FIREFLAKE"),
    ("glyph_55_flower_emblem.svg",      "GLYPH_BMP_FLOWER_EMBLEM"),
]


def rasterize_1bit(svg_path: str) -> bytes:
    with tempfile.NamedTemporaryFile(suffix=".png", delete=False) as tmp:
        png_path = tmp.name
    try:
        subprocess.run(
            ["/opt/homebrew/bin/rsvg-convert", "-w", str(GLYPH_W), "-h", str(GLYPH_H), "-o", png_path, svg_path],
            check=True,
        )
        img = Image.open(png_path).convert("RGBA")
        # Use alpha channel threshold (white stroke on transparent background)
        alpha = img.split()[3]
        px = alpha.load()
        out = bytearray()
        for y in range(GLYPH_H):
            for bx in range(0, GLYPH_W, 8):
                byte = 0
                for bit in range(8):
                    if px[bx + bit, y] >= 128:
                        byte |= (0x80 >> bit)
                out.append(byte)
        return bytes(out)
    finally:
        if os.path.exists(png_path):
            os.remove(png_path)


def main():
    lines = [
        "// ============================================================================",
        "// AUTO-GENERATED by firmware/cores3/assets/build_assets.py — DO NOT EDIT!",
        "// Edit the source SVGs in firmware/cores3/assets/svg/ and re-run the script.",
        "// ============================================================================",
        "#pragma once",
        "#include <cstdint>",
        "#ifdef ARDUINO",
        "#include <pgmspace.h>",
        "#else",
        "#ifndef PROGMEM",
        "#define PROGMEM",
        "#endif",
        "#endif",
        "",
        "namespace bomb {",
        f"constexpr int GLYPH_BMP_W = {GLYPH_W};",
        f"constexpr int GLYPH_BMP_H = {GLYPH_H};",
        "",
    ]

    for filename, sym in GLYPHS:
        data = rasterize_1bit(os.path.join(SVG_DIR, filename))
        lines.append(f"alignas(4) constexpr uint8_t {sym}[{len(data)}] PROGMEM = {{")
        for i in range(0, len(data), 15):
            chunk = ", ".join(f"0x{b:02X}" for b in data[i:i + 15])
            lines.append(f"  {chunk},")
        lines.append("};")
        lines.append("")

    lines.append(f"constexpr uint8_t GLYPH_BMP_COUNT = {len(GLYPHS)};")
    lines.append(f"constexpr const uint8_t* GLYPH_BITMAPS[{len(GLYPHS)}] = {{")
    for _, sym in GLYPHS:
        lines.append(f"  {sym},")
    lines.append("};")
    lines.append("")
    lines.append("} // namespace bomb")
    lines.append("")

    with open(OUT_H, "w", encoding="utf-8") as f:
        f.write("\n".join(lines))
    total = len(GLYPHS) * (GLYPH_W * GLYPH_H // 8)
    print(f"Generated {OUT_H} ({len(GLYPHS)} glyphs, {total} bytes total in Flash)")


if __name__ == "__main__":
    main()
