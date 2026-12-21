#!/usr/bin/env python3
"""
Pack two aligned STLs (base + inlay) into a single valid 3MF Core 1.2.3
multi-part assembly ready to drop straight into Bambu Studio / OrcaSlicer.

Run:
  python3 exports/pack_3mf.py
"""
import os
import struct
import zipfile

DIR = os.path.dirname(os.path.abspath(__file__))


def parse_stl(path):
    """Parse ASCII or binary STL into (vertices_list, triangles_list)."""
    with open(path, "rb") as f:
        data = f.read()

    tris = []
    vert_map = {}
    verts = []

    def add_v(x, y, z):
        key = (round(x, 5), round(y, 5), round(z, 5))
        idx = vert_map.get(key)
        if idx is None:
            idx = len(verts)
            vert_map[key] = idx
            verts.append(key)
        return idx

    # Detect binary vs ASCII STL
    is_binary = False
    if len(data) >= 84:
        tri_count = struct.unpack("<I", data[80:84])[0]
        if 84 + tri_count * 50 == len(data):
            is_binary = True

    if is_binary:
        tri_count = struct.unpack("<I", data[80:84])[0]
        off = 84
        for _ in range(tri_count):
            _, _, _, x1, y1, z1, x2, y2, z2, x3, y3, z3, _ = struct.unpack("<12fH", data[off:off + 50])
            off += 50
            v1 = add_v(x1, y1, z1)
            v2 = add_v(x2, y2, z2)
            v3 = add_v(x3, y3, z3)
            if v1 != v2 and v2 != v3 and v1 != v3:
                tris.append((v1, v2, v3))
    else:
        cur = []
        for line in data.decode("utf-8", errors="ignore").splitlines():
            parts = line.strip().split()
            if len(parts) == 4 and parts[0] == "vertex":
                cur.append(add_v(float(parts[1]), float(parts[2]), float(parts[3])))
                if len(cur) == 3:
                    if cur[0] != cur[1] and cur[1] != cur[2] and cur[0] != cur[2]:
                        tris.append(tuple(cur))
                    cur = []

    return verts, tris


def mesh_xml(obj_id, name, pindex, verts, tris):
    v_lines = [f'          <vertex x="{x:.5f}" y="{y:.5f}" z="{z:.5f}"/>' for x, y, z in verts]
    t_lines = [f'          <triangle v1="{a}" v2="{b}" v3="{c}"/>' for a, b, c in tris]
    return (
        f'    <object id="{obj_id}" name="{name}" type="model" pid="1" pindex="{pindex}">\n'
        f'      <mesh>\n'
        f'        <vertices>\n' + "\n".join(v_lines) + '\n        </vertices>\n'
        f'        <triangles>\n' + "\n".join(t_lines) + '\n        </triangles>\n'
        f'      </mesh>\n'
        f'    </object>'
    )


def build_3mf(base_stl, inlay_stl, out_3mf, title="VH96 Dual-Color Bambu Test (Face-Down)", obj_name="VH96_DualColor_Test", same_filament=False):
    bv, bt = parse_stl(base_stl)
    iv, it = parse_stl(inlay_stl)
    base_name = os.path.splitext(os.path.basename(base_stl))[0]
    inlay_name = os.path.splitext(os.path.basename(inlay_stl))[0]
    inlay_pindex = 0 if same_filament else 1

    content_types = (
        '<?xml version="1.0" encoding="UTF-8"?>\n'
        '<Types xmlns="http://schemas.openxmlformats.org/package/2006/content-types">\n'
        '  <Default Extension="rels" ContentType="application/vnd.openxmlformats-package.relationships+xml"/>\n'
        '  <Default Extension="model" ContentType="application/vnd.ms-package.3dmanufacturing-3dmodel+xml"/>\n'
        '</Types>\n'
    )
    rels = (
        '<?xml version="1.0" encoding="UTF-8"?>\n'
        '<Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships">\n'
        '  <Relationship Target="/3D/3dmodel.model" Id="rel0" Type="http://schemas.microsoft.com/3dmanufacturing/2013/01/3dmodel"/>\n'
        '</Relationships>\n'
    )
    model = (
        '<?xml version="1.0" encoding="UTF-8"?>\n'
        '<model unit="millimeter" xml:lang="en-US" xmlns="http://schemas.microsoft.com/3dmanufacturing/core/2015/02">\n'
        f'  <metadata name="Title">{title}</metadata>\n'
        '  <resources>\n'
        '    <basematerials id="1">\n'
        '      <base name="Base_DarkGrey_PLA" displaycolor="#3F4856"/>\n'
        '      <base name="Inlay_Red_Aux_PLA" displaycolor="#DC2626"/>\n'
        '    </basematerials>\n'
        + mesh_xml(2, base_name, 0, bv, bt) + "\n"
        + mesh_xml(3, inlay_name, inlay_pindex, iv, it) + "\n"
        f'    <object id="4" name="{obj_name}" type="model">\n'
        '      <components>\n'
        '        <component objectid="2"/>\n'
        '        <component objectid="3"/>\n'
        '      </components>\n'
        '    </object>\n'
        '  </resources>\n'
        '  <build>\n'
        '    <item objectid="4" transform="1 0 0 0 1 0 0 0 1 128 128 0"/>\n'
        '  </build>\n'
        '</model>\n'
    )

    with zipfile.ZipFile(out_3mf, "w", compression=zipfile.ZIP_DEFLATED) as zf:
        zf.writestr("[Content_Types].xml", content_types)
        zf.writestr("_rels/.rels", rels)
        zf.writestr("3D/3dmodel.model", model)

    print(f"Packed {out_3mf} ({os.path.getsize(out_3mf)/1024:.1f} KB) | base={len(bt)} tris, inlay={len(it)} tris")


if __name__ == "__main__":
    pairs = [
        ("vh96_faceplate_base_facedown.stl", "vh96_faceplate_inlay_facedown.stl", "vh96_faceplate_dualcolor_facedown.3mf",
         "VH96 Dual-Color Faceplate (Pre-Flipped Face-Down)", "VH96_Faceplate_DualColor", False),
        ("vh96_test_base.stl", "vh96_test_inlay.stl", "vh96_bambu_dualcolor_test.3mf",
         "VH96 Dual-Color Bambu Test Coupon (Face-Down)", "VH96_DualColor_Test", False),
        ("vh96_font_test_base.stl", "vh96_font_test_inlay.stl", "vh96_small_font_tests.3mf",
         "VH96 6-Row Small Font Calibration Swatch (Face-Down)", "VH96_SmallFont_Tests", False),
        ("vh96_mini_font_base.stl", "vh96_mini_font_inlay.stl", "vh96_plabasic_font_test.3mf",
         "VH96 3-Row PLA Basic Font Test (Face-Down)", "VH96_PLABasic_FontTest", False),
        ("vh96_lid_deboss_test_base.stl", "vh96_lid_deboss_test_pattern.stl", "vh96_lid_deboss_test.3mf",
         "VH96 Micro Lid Tone-on-Tone Test (1-Spool, Face-Down)", "VH96_Lid_ToneOnTone_Test", True),
    ]
    for b, i, o, title, name, same_fil in pairs:
        bp, ip = os.path.join(DIR, b), os.path.join(DIR, i)
        if os.path.exists(bp) and os.path.exists(ip):
            build_3mf(bp, ip, os.path.join(DIR, o), title=title, obj_name=name, same_filament=same_fil)
