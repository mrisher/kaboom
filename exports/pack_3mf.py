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


def build_3mf(base_stl, inlay_stl, out_3mf):
    bv, bt = parse_stl(base_stl)
    iv, it = parse_stl(inlay_stl)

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
        '  <metadata name="Title">VH96 Dual-Color Bambu Test Coupon (Face-Down)</metadata>\n'
        '  <resources>\n'
        '    <basematerials id="1">\n'
        '      <base name="Base_DarkGrey_PLA" displaycolor="#3F4856"/>\n'
        '      <base name="Inlay_White_PLA" displaycolor="#F8FAFC"/>\n'
        '    </basematerials>\n'
        + mesh_xml(2, "vh96_test_base", 0, bv, bt) + "\n"
        + mesh_xml(3, "vh96_test_inlay", 1, iv, it) + "\n"
        '    <object id="4" name="VH96_DualColor_Test" type="model">\n'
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
    build_3mf(
        os.path.join(DIR, "vh96_test_base.stl"),
        os.path.join(DIR, "vh96_test_inlay.stl"),
        os.path.join(DIR, "vh96_bambu_dualcolor_test.3mf"),
    )
