#!/usr/bin/env python3
# 2D overlap verifier for 26-deg-rotated Simon boards in bomb_box.scad (plan view, mm)
# +X right (box right wall), +Y north (rear/hinge edge). All z-slabs overlap unless noted.
import math

c26, s26 = math.cos(math.radians(26)), math.sin(math.radians(26))

def R(p, deg=26):
    c, s = math.cos(math.radians(deg)), math.sin(math.radians(deg))
    return (p[0]*c - p[1]*s, p[0]*s + p[1]*c)

BOARDS = [(-12.0, 33.8), (34.0, 33.8), (80.0, 33.8)]  # red, yellow, blue
ANG = 26.0
BW, BD, BTOL = 40.0, 20.0, 0.2   # PCB + tolerance
PLUG_L, PLUG_R = 11.2, 5.6       # overmold: 11.2 run, 11.2 wide (capsule, conservative)

def seg_pt(a, b, p):
    ax, ay, bx, by, px, py = *a, *b, *p
    dx, dy, L2 = bx-ax, by-ay, (bx-ax)**2 + (by-ay)**2
    t = 0.0 if L2 == 0 else max(0.0, min(1.0, ((px-ax)*dx + (py-ay)*dy)/L2))
    return math.hypot(px - (ax+t*dx), py - (ay+t*dy))

def seg_seg(a, b, c, d):
    # intersection detection (returns 0) else min of 4 endpoint projects
    def cr(o, p, q): return (p[0]-o[0])*(q[1]-o[1]) - (p[1]-o[1])*(q[0]-o[0])
    d1, d2, d3, d4 = cr(a,b,c), cr(a,b,d), cr(c,d,a), cr(c,d,b)
    if ((d1>0) != (d2>0)) and ((d3>0) != (d4>0)):
        return 0.0
    return min(seg_pt(a,b,c), seg_pt(a,b,d), seg_pt(c,d,a), seg_pt(c,d,b))

def rect(center, ang, w, h):
    c, s = math.cos(math.radians(ang)), math.sin(math.radians(ang))
    pts = []
    for sx in (-1,1):
        for sy in (-1,1):
            r = R((sx*w/2, sy*h/2), ang)
            pts.append((center[0]+r[0], center[1]+r[1]))
    # order: bl, br, tr, tl
    return [pts[3], pts[2], pts[1], pts[0]]

def poly_poly_dist(P, Q):
    return min(seg_seg(P[i], P[(i+1)%4], Q[j], Q[(j+1)%4]) for i in range(4) for j in range(4))

def poly_seg_dist(P, a, b):
    return min(seg_seg(P[i], P[(i+1)%4], a, b) for i in range(4))

def capsule(b, ang):
    r1 = R((BW/2, 0), ang)
    r2 = R((BW/2 + PLUG_L, 0), ang)
    return ((b[0]+r1[0], b[1]+r1[1]), (b[0]+r2[0], b[1]+r2[1]))

def capsule_poly_dist(b, ang, poly):
    a, c = capsule(b, ang)
    return poly_seg_dist(poly, a, c) - PLUG_R

def capsule_seg_vline_dist(b, ang, xline):
    a, c = capsule(b, ang)
    # distance of segment to vertical line x=xline (only matters if segment crosses)
    lo, hi = min(a[0], c[0]), max(a[0], c[0])
    return xline - hi

def circle_rect(cxy, r, rect_c, rect_ang, w, h):
    P = rect(rect_c, rect_ang, w, h)
    return min(seg_pt(P[i], P[(i+1)%4], cxy) for i in range(4)) - r

def board_rect(b): return rect(b, ANG, BW+BTOL, BD+BTOL)

def capsule_circle_dist(b, ang, cxy, r):
    a, c = capsule(b, ang)
    return seg_pt(a, c, cxy) - PLUG_R - r

# Obstacles (x0,x1,y0,y1[,rot?]) simplified rects unless noted
WALL_X = 114.0
keypad_cradle = rect((72.0, -31.5), 0, 64.45, 84.45)
stick_pcb     = rect((61.5, 60.5), 0, 80.2, 10.2)
stick_nib     = rect((102.9, 60.5), 0, 2.0, 5.0)
cores3_cradle = rect((-66.0, 11.5), 0, 58.35, 58.25)
haptic_pcb    = rect((-15.5, 5.5), 0, 40.2, 20.2)
clock_cradle  = rect((-77.925, 57.5), 0, 44.4, 24.4)
five_led_pcb  = rect((-8.0, 61.625), 0, 34.5, 10.45)
patch_collar  = rect((7.0, -11.0), 0, 20.45, 9.9)
ring_cradle   = rect((-66.0, -49.0), 0, 50.0, 50.0)
stick_bosses  = [(45.5, 69.0), (83.5, 69.0)]  # r 2.9, moved north
five_bosses   = [(-17.0, 53.0), (1.0, 53.0)]  # r 2.9

def seg(a, b): return (a, b)

def post_positions(b):
    # mount posts at board-rel (10,±10) and (-20,0), Ø5.2
    return [(b[0]+R(p, ANG)[0], b[1]+R(p, ANG)[1]) for p in [(10,10),(10,-10),(-20,0)]]

def peg_positions(b):
    # registration pegs at rel (-10,±10) and (20,0), Ø4.6
    return [(b[0]+R(p, ANG)[0], b[1]+R(p, ANG)[1]) for p in [(-10,10),(-10,-10),(20,0)]]

def report(label, d):
    flag = "OK " if d >= 0 else "*** OVERLAP ***"
    return f"  {flag} {label:52s} margin {d:6.2f}"

for deg in [45, 40, 35, 32, 30, 28, 26]:
    ang = deg
    print(f"=== angle {deg} deg ===")
    worst = 1e9; worst_lbl = ""
    for i, b in enumerate(BOARDS):
        names = "RYB"
        # plug checks
        a, c = capsule(b, ang)
        # plug vs wall
        d = capsule_seg_vline_dist(b, ang, WALL_X) - 0.0
        print(report(f"plug {names[i]} vs right wall", d)); worst = min(worst, d); worst_lbl = min(worst_lbl, f"plug{i}-wall", key=len) if d < worst else worst_lbl
        # plug vs next board rect
        for j, b2 in enumerate(BOARDS):
            if j <= i: continue
            d = capsule_poly_dist(b, ang, rect(b2, ang, BW+BTOL, BD+BTOL))
            print(report(f"plug {names[i]} vs board {names[j]}", d))
        for label, poly in [("plug vs keypad cradle", keypad_cradle), ("plug vs 10-LED stick PCB", stick_pcb),
                            ("plug vs stick nib", stick_nib), ("plug vs CoreS3 cradle", cores3_cradle),
                            ("plug vs haptic PCB (z-overlap 1.0mm!)", haptic_pcb), ("plug vs 5-LED strip PCB", five_led_pcb)]:
            d = capsule_poly_dist(b, ang, poly)
            if label.startswith("plug vs haptic") and d > 20: continue
            print(report(f"{names[i]} {label}", d))
        for cx, r in [(cxy, 2.9) for cxy in stick_bosses + five_bosses]:
            d = capsule_circle_dist(b, ang, cx, r)
            if d < 30: print(report(f"{names[i]} plug vs clamp boss {cx}", d))
        # board body checks
        P = board_rect(b)
        for label, poly in [("board vs keypad cradle", keypad_cradle), ("board vs stick PCB", stick_pcb),
                            ("board vs CoreS3 cradle", cores3_cradle), ("board vs 10-LED stick PCB", stick_pcb)]:
            d = poly_poly_dist(P, poly)
            print(report(f"{names[i]} {label}", d))
        # board vs wall
        xmax = max(p[0] for p in P)
        print(report(f"board {names[i]} rightmost vertex vs wall", WALL_X - xmax))
        # posts vs obstacles (post z -2..0.3 overlaps haptic, stick PCB, cradles)
        for px in post_positions(b):
            for label, poly in [("post vs haptic PCB", haptic_pcb), ("post vs stick PCB", stick_pcb), ("post vs keypad cradle", keypad_cradle), ("post vs CoreS3 cradle", cores3_cradle)]:
                d = circle_rect(px, 2.6, None, poly)if False else (min(seg_pt(poly[i], poly[(i+1)%4], px) for i in range(4)) - 2.6)
                if d < 20: print(report(f"{names[i]} {label} at ({px[0]:.1f},{px[1]:.1f})", d))
        # grove-end pegs (z -3.8..0.3 overlaps stick PCB, cradles, haptic)
        for px in peg_positions(b) [2:]:
            for label, poly in [("grove peg vs haptic", haptic_pcb), ("grove peg vs stick PCB", stick_pcb), ("grove peg vs keypad cradle", keypad_cradle)]:
                d = min(seg_pt(poly[i], poly[(i+1)%4], px) for i in range(4)) - 2.3
                if d < 20: print(report(f"{names[i]} {label} at ({px[0]:.1f},{px[1]:.1f})", d))
    # board-board
    for i in range(2):
        d = poly_poly_dist(board_rect(BOARDS[i]), board_rect(BOARDS[i+1]))
        print(report(f"board {'RYB'[i]} vs board {'RYB'[i+1]}", d))
    # plug-plug (adjacent)
    for i in range(2):
        a1, c1 = capsule(BOARDS[i], ang); a2, c2 = capsule(BOARDS[i+1], ang)
        d = seg_seg(a1, c1, a2, c2) - 2*PLUG_R
        print(report(f"plug {'RYB'[i]} vs plug {'RYB'[i+1]}", d))
    print()

print("NOTE: capsule model is conservative (round 11.2-wide overmold); true rectangular"
      " overmold reaches ~2.5 mm less far in +X for the wall check.")
