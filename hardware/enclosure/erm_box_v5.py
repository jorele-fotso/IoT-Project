# Elderly Room Monitor - enclosure, VERSION 5 (CadQuery). All sizes in mm.
# New in v5: every cable-tie anchor has free space at both ends of its tunnel and a bigger tunnel,
#            so a cable tie is easy to push through. The old power-cable block is moved off the SPS30 rib.
# New in v4: cable management (3 cable-tie anchors, guard walls around the two keyholes)
#            and the PCB seat corrected to the real board size (29.3 x 16.0 mm).
# New in v3: better passive cooling (no fan): air slots in the lid, taller and wider chimney slots,
#            a third group of warm-air slots behind the radar. Everything else is the same as v2.
# Origin = inner floor corner of the box. X = width, Y = depth, Z = up (towards the lid).
# The -Y wall is the "DOWN" side when the box hangs on the wall bracket.
import math, os, sys
import cadquery as cq

OUT = sys.argv[1] if len(sys.argv) > 1 else "out"
os.makedirs(OUT, exist_ok=True)

# ---------------- parameters ----------------
W, D, H = 114.0, 88.0, 32.0        # inner cavity
T, TF, TL = 2.4, 2.4, 2.0          # wall, floor, lid thickness
R_OUT = 3.0                        # outer corner radius
M3_PILOT, M3_CLEAR = 2.5, 3.4      # M3 screw: self-tapping pilot / clearance
M25_PILOT = 2.1                    # M2.5 screw pilot

# SPS30 (Sensirion datasheet: 40.6 x 40.6 x 12.2)
SPS = dict(x=9.7, y=0.0, sx=40.6, sy=40.6, sz=12.2)
# Adafruit SCD-41 #5190 (Eagle file: 25.4 x 22.86, 4 x 3.0 mm holes, 2.54 from edges)
SCD = dict(x=87.0, y=9.3, sx=25.4, sy=22.86)
# Adafruit ESP32-S3 Feather #5477 (Eagle file: 50.8 x 22.86)
FEA = dict(x=1.8, y=55.0, sx=50.8, sy=22.86)
# Own PCB, turned 90 deg. v4: real board outline from the EasyEDA file of 16 Nov = 29.34 x 16.0 mm
# (v2/v3 used 34.4 x 20.8, too big: the board would not be held). Same centre as before (65.9, 41.5).
PCB = dict(x=57.9, y=26.83, sx=16.0, sy=29.34)
PCB_CLR = 0.3                      # clearance around the PCB on each side
# C1001 radar board (shop data: 22 x 22) - sits on the separate tower
RAD = dict(cx=96.5, cy=62.0, s=22.0)
TOWER_OUT = 26.4
STAND_H = 4.0                      # height of board standoffs
BOSS = [(3.5, 3.5), (W - 3.5, 3.5), (3.5, D - 3.5), (W - 3.5, D - 3.5)]
MOUNT = [(4.8, 50.0), (70.0, 82.5)]     # narrow end of the keyhole slots
KEY_LEN = 8.0                      # keyhole: 9 mm entry hole KEY_LEN below (-Y) the narrow end
REAR = (58.0, 4.5)                 # rear cable exit in the floor   # ceiling / bracket screw holes in the floor
CABLE = dict(x=58.0, z=8.0, d=6.0)

# ---- ventilation (v3) ----
VENT_W = 3.0                       # slot width (v2: 2.2)
VENT_Z0, VENT_Z1 = 2.0, 26.0       # slot from/to height above the inner floor (v2: 12 to 26)
VENT_IN_X = (66.0, 71.0, 76.0)     # cool-air slots in the -Y wall (the DOWN side on the wall bracket)
VENT_OUT_X = (23.5, 28.5, 33.5,    # warm-air slots in the +Y wall: behind the Feather,
              54.0, 59.0, 64.0,    #   behind the PCB / regulator,
              88.5, 93.5, 98.5)    #   behind the radar (new group)
# ---- cable management (v4) ----
# cable-tie anchors: (x centre, y centre, direction the wires run). Same idea as the block for the power cable:
# lay the wires over the block, pass a small cable tie (2.5 mm) through the tunnel under it and close it.
# v5: anchors moved into open floor. 'X' = wires run along X (tunnel along Y), 'Y' = wires run along Y (tunnel along X).
# Each entry: x centre, y centre, direction, block length along the tunnel.
TIES = [(77.6, 43.0, 'X', 5.0),    # A: radar + SCD41 wires, right next to the PCB
        (57.3, 71.0, 'X', 5.0),    # B: Feather wires, on their way to the PCB
        (38.0, 47.8, 'X', 4.0),    # C: SPS30 cable, between the SPS30 and the Feather (short block: narrow place)
        (60.0, 12.0, 'Y', 5.0)]    # P: 5 V power cable (replaces the old block, which touched the SPS30 rib)
TIE_ALONG, TIE_H = 6.5, 6.0        # block size along the wires, block height
TUN_W, TUN_H = 4.5, 3.0            # tunnel for the cable tie (v4: 3.0 x 2.2)
GUARD_H, GUARD_T = 6.0, 1.2        # low walls around the keyholes: wires cannot get under the screw heads
LID_SLOT_LEN = 20.0                # air slots in the lid (the lid is the LOWEST face on the ceiling)
LID_SLOTS = [(x, 56.0) for x in (8.0, 14.0, 20.0, 26.0, 32.0, 38.0, 44.0)]   # (x centre, y start): over the Feather
LID_SLOTS += [(x, 30.0) for x in (60.0, 66.0, 72.0)]                          # over the PCB / regulator


def box(x0, y0, z0, x1, y1, z1):
    return cq.Workplane("XY").box(x1 - x0, y1 - y0, z1 - z0, centered=False).translate((x0, y0, z0))


def cyl(x, y, z0, z1, d):
    return cq.Workplane("XY").circle(d / 2).extrude(z1 - z0).translate((x, y, z0))


def cyl_y(x, z, y0, y1, d):   # cylinder along Y
    return cq.Workplane("XZ").circle(d / 2).extrude(-(y1 - y0)).translate((x, y0, z))


# ---------------- BASE ----------------
def make_base():
    b = box(-T, -T, -TF, W + T, D + T, H).edges("|Z").fillet(R_OUT).faces("<Z").chamfer(0.6)
    b = b.cut(box(0, 0, 0, W, D, H + 1))

    add = []
    # lid screw bosses in the 4 corners
    for (x, y) in BOSS:
        add.append(cyl(x, y, 0, H, 9.0))
        add.append(box(min(x, 0 if x < W / 2 else W), min(y, 0 if y < D / 2 else D),
                       0, max(x, 0 if x < W / 2 else W), max(y, 0 if y < D / 2 else D), H))
    # SPS30 guide ribs + back stops
    sx0, sx1 = SPS["x"] - 0.2, SPS["x"] + SPS["sx"] + 0.2
    add.append(box(sx0 - 1.5, 3, 0, sx0, 30, 7))
    add.append(box(sx1, 3, 0, sx1 + 1.5, 30, 7))
    ys = SPS["sy"] + 0.3
    add.append(box(sx0, ys, 0, sx0 + 3.5, ys + 1.5, 7))
    add.append(box(sx1 - 3.5, ys, 0, sx1, ys + 1.5, 7))
    # SCD41 chamber in the corner far from the SPS30, double wall with an air gap against heat
    hw = H - 0.2
    ci, co, cy_i, cy_o = 82.9, 79.7, 33.0, 36.6
    add.append(box(ci, 0, 0, ci + 1.6, cy_i + 1.6, hw))
    add.append(box(ci, cy_i, 0, W, cy_i + 1.6, hw))
    add.append(box(co, 0, 0, co + 1.2, cy_o + 1.2, hw))
    add.append(box(co, cy_o, 0, W, cy_o + 1.2, hw))
    for (hx, hy) in scd_holes():
        add.append(cyl(hx, hy, 0, STAND_H, 6.5))
    # Feather standoffs (2 screw posts at the USB end, 2 peg posts at the antenna end)
    for (hx, hy) in fea_screw():
        add.append(cyl(hx, hy, 0, STAND_H, 6.0))
    for (hx, hy) in fea_peg():
        add.append(cyl(hx, hy, 0, STAND_H, 4.4))
        add.append(cyl(hx, hy, STAND_H, STAND_H + 2.5, 1.9))
    # PCB corner posts (ledge at STAND_H, guide walls above) + 2 clamp bosses
    px0, px1 = PCB["x"] - PCB_CLR, PCB["x"] + PCB["sx"] + PCB_CLR
    py0, py1 = PCB["y"] - PCB_CLR, PCB["y"] + PCB["sy"] + PCB_CLR
    for (x, sxn) in ((px0, 1), (px1, -1)):
        for (y, syn) in ((py0, 1), (py1, -1)):
            xa, xb = sorted((x - sxn * 1.5, x + sxn * 4.0))
            ya, yb = sorted((y - syn * 1.5, y + syn * 4.0))
            add.append(box(xa, ya, 0, xb, yb, STAND_H + 4.0))
    for (x, y) in pcb_clamp_pos():
        add.append(cyl(x, y, 0, STAND_H + 1.6, 7.0))
    # radar tower corner guides
    g0, g1 = TOWER_OUT / 2 + 0.25, TOWER_OUT / 2 + 0.25 + 1.5
    for sxn in (1, -1):
        for syn in (1, -1):
            cxn, cyn = RAD["cx"] + sxn * g0, RAD["cy"] + syn * g0
            xa, xb = sorted((cxn - sxn * 6.0, cxn + sxn * 1.5))
            ya, yb = sorted((cyn - syn * 6.0, cyn + syn * 1.5))
            add.append(box(xa, ya, 0, xb, yb, 4.0))
    # cable-tie anchors (strain relief for the power cable + the wire bundles inside the box)
    for (cx, cy, d, across) in TIES:
        a, c = TIE_ALONG / 2, across / 2
        if d == 'Y':
            add.append(box(cx - c, cy - a, 0, cx + c, cy + a, TIE_H))
        else:
            add.append(box(cx - a, cy - c, 0, cx + a, cy + c, TIE_H))
    # v4: guard walls around the keyholes (the ceiling / bracket screw heads sit inside the box here)
    g = GUARD_T
    kx, ky = MOUNT[1]                                   # keyhole in the middle of the back: U-shaped wall, open to the top
    x0, x1, y0, y1 = kx - 4.5 - 1.9, kx + 4.5 + 1.9, ky - KEY_LEN - 4.5 - 1.8, ky + 3.0
    add.append(box(x0 - g, y0 - g, 0, x0, y1, GUARD_H))
    add.append(box(x1, y0 - g, 0, x1 + g, y1, GUARD_H))
    add.append(box(x0 - g, y0 - g, 0, x1 + g, y0, GUARD_H))
    kx, ky = MOUNT[0]                                   # keyhole at the left wall: L-shaped wall
    add.append(box(kx + 4.5 + 1.0, ky - KEY_LEN + 0.4, 0, kx + 4.5 + 1.0 + g, ky + 4.0, GUARD_H))
    add.append(box(0, ky + 4.0 - g, 0, kx + 4.5 + 1.0 + g, ky + 4.0, GUARD_H))
    for a in add:
        b = b.union(a)

    cut = []
    # tower footprint must stay free inside its guides
    cut.append(box(RAD["cx"] - g0, RAD["cy"] - g0, 0, RAD["cx"] + g0, RAD["cy"] + g0, H))
    # PCB pocket above the ledges
    cut.append(box(px0, py0, STAND_H, px1, py1, H))
    # screw pilots
    for (x, y) in BOSS:
        cut.append(cyl(x, y, H - 14, H + 1, M3_PILOT))
    for (hx, hy) in scd_holes():
        cut.append(cyl(hx, hy, -1.4, STAND_H + 1, M3_PILOT))
    for (hx, hy) in fea_screw():
        cut.append(cyl(hx, hy, -1.4, STAND_H + 1, M25_PILOT))
    for (x, y) in pcb_clamp_pos():
        cut.append(cyl(x, y, -1.4, STAND_H + 3, M3_PILOT))
    # keyhole slots in the floor (ceiling screws / wall bracket screws)
    for (x, y) in MOUNT:
        cut.append(cyl(x, y - KEY_LEN, -TF - 1, 1, 9.0))
        cut.append(cyl(x, y, -TF - 1, 1, 4.2))
        cut.append(box(x - 2.1, y - KEY_LEN, -TF - 1, x + 2.1, y, 1))
    # SPS30 air window in the -Y wall (sensor face sits flush behind it)
    cut.append(box(SPS["x"] + 1.8, -T - 1, 1.4, SPS["x"] + SPS["sx"] - 1.8, 0.01, 10.9))
    # SCD41 cross-flow: slots in two different walls of its chamber
    for x in (88.5, 93.0, 97.5, 102.0):
        cut.append(box(x - 1.1, -T - 1, 7, x + 1.1, 0.01, 21))
    for y in (13.5, 18.0, 22.5, 27.0):
        cut.append(box(W - 0.01, y - 1.1, 7, W + T + 1, y + 1.1, 21))
    # wire notch through both chamber walls
    cut.append(box(93, cy_i - 0.5, 12, 105, cy_o + 1.7, H + 1))
    # chimney for the regulator / ESP32 heat: intake low (-Y wall), exhaust high (+Y wall)
    # v3: slots are wider and start 2 mm above the floor. On the ceiling the floor is the HIGHEST part,
    # so the warm air that collects there can now leave instead of staying trapped.
    hv = VENT_W / 2
    for x in VENT_IN_X:
        cut.append(box(x - hv, -T - 1, VENT_Z0, x + hv, 0.01, VENT_Z1))
    for x in VENT_OUT_X:
        cut.append(box(x - hv, D - 0.01, VENT_Z0, x + hv, D + T + 1, VENT_Z1))
    # cable: side hole, rear exit in the floor, cable-tie tunnel
    cut.append(cyl_y(CABLE["x"], CABLE["z"], -T - 1, 0.5, CABLE["d"]))
    cut.append(cyl(REAR[0], REAR[1], -TF - 1, 1, 7.0))
    for (x, y) in pcb_clamp_pos():                      # v4: room for the clamp discs next to the (now closer) corner posts
        cut.append(cyl(x, y, STAND_H + 1.6, STAND_H + 4.1, 11.6))
    for (cx, cy, d, across) in TIES:                    # tunnels for the cable ties
        c, t = across / 2 + 1, TUN_W / 2
        if d == 'Y':
            cut.append(box(cx - c, cy - t, 0, cx + c, cy + t, TUN_H))
        else:
            cut.append(box(cx - t, cy - c, 0, cx + t, cy + c, TUN_H))
    # USB-C service hole for the Feather (-X wall)
    uy, uz = FEA["y"] + FEA["sy"] / 2, STAND_H + 1.6 + 1.6
    cut.append(box(-T - 1, uy - 6.75, uz - 4.0, 0.01, uy + 6.75, uz + 4.0).edges("|X").fillet(2.0))
    # engraved labels on the inside floor and the mounting note on the back
    for (txt, x, y, sz, rot) in (("SPS30", 30, 22, 6, 0), ("SCD41", 99.5, 20.5, 4.5, 0), ("PCB", 66, 41, 5, 90),
                                 ("ESP32", 27, 66.5, 6, 0), ("RADAR", RAD["cx"], RAD["cy"], 4, 0)):
        t = cq.Workplane("XY").text(txt, sz, 0.6, halign="center", valign="center")
        cut.append(t.rotate((0, 0, 0), (0, 0, 1), rot).translate((x, y, -0.5)))
    t = cq.Workplane("XY").text("WALL: THIS SIDE DOWN", 4, 0.6, halign="center", valign="center")
    cut.append(t.mirror("YZ").translate((30, 8, -TF - 0.1)))
    for c in cut:
        b = b.cut(c)
    return b


def scd_holes():
    x, y, sx, sy = SCD["x"], SCD["y"], SCD["sx"], SCD["sy"]
    return [(x + 2.54, y + 2.54), (x + sx - 2.54, y + 2.54), (x + 2.54, y + sy - 2.54), (x + sx - 2.54, y + sy - 2.54)]


def fea_screw():   # USB end is on the left (-X wall, service hole); 2.5 mm holes
    x, y, sx, sy = FEA["x"], FEA["y"], FEA["sx"], FEA["sy"]
    return [(x + 2.54, y + 2.54), (x + 2.54, y + sy - 2.54)]


def fea_peg():     # antenna end on the left; 2.2 mm holes
    x, y, sx, sy = FEA["x"], FEA["y"], FEA["sx"], FEA["sy"]
    return [(x + 48.26, y + 1.8415), (x + 48.26, y + 20.955)]


def pcb_clamp_pos():
    xc = PCB["x"] + PCB["sx"] / 2
    return [(xc, PCB["y"] - PCB_CLR - 3.9), (xc, PCB["y"] + PCB["sy"] + PCB_CLR + 3.9)]


# ---------------- LID ----------------
def make_lid():
    l = box(-T, -T, H, W + T, D + T, H + TL).edges("|Z").fillet(R_OUT).faces(">Z").chamfer(0.8)
    # hold-down pillars for the SPS30
    for (x, y) in ((20.0, 20.0), (40.0, 20.0)):
        l = l.union(cyl(x, y, SPS["sz"] + 0.4, H, 5.0))
    for (x, y) in BOSS:
        l = l.cut(cyl(x, y, H - 1, H + TL + 1, M3_CLEAR))
    # thin radar window (1 mm of plastic in front of the antenna)
    l = l.cut(box(RAD["cx"] - 15.5, RAD["cy"] - 15.5, H - 0.01, RAD["cx"] + 15.5, RAD["cy"] + 15.5, H + 1.0))
    # v3: cool-air slots through the lid, over the Feather and over the PCB (not over the radar window,
    # the SPS30 or the SCD41 chamber)
    hv = VENT_W / 2
    for (x, y0) in LID_SLOTS:
        l = l.cut(box(x - hv, y0, H - 1, x + hv, y0 + LID_SLOT_LEN, H + TL + 1).edges("|Z").fillet(hv - 0.1))
    return l


# ---------------- RADAR TOWER (separate, easy to reprint) ----------------
TOWER_H = H - 0.3
POCKET_Z = 29.0


def make_tower():
    o, s = TOWER_OUT / 2, (RAD["s"] + 0.4) / 2
    t = box(-o, -o, 0, o, o, TOWER_H)
    c = 3.0  # corner supports for the board
    pts = [(-s + c, -s), (s - c, -s), (s, -s + c), (s, s - c), (s - c, s), (-s + c, s), (-s, s - c), (-s, -s + c)]
    t = t.cut(cq.Workplane("XY").polyline(pts).close().extrude(POCKET_Z + 0.01).translate((0, 0, -0.005)))
    t = t.cut(box(-s, -s, POCKET_Z, s, s, TOWER_H + 1))
    t = t.cut(box(-6, -o - 1, 6, 6, -s + 1, 24))    # wire slot (-Y side, free floor area)
    return t.translate((RAD["cx"], RAD["cy"], 0))


def make_clamp():
    return cq.Workplane("XY").circle(5.5).circle(M3_CLEAR / 2).extrude(2.0)


# ---------------- WALL BRACKET (tilts the box 35 deg down, for sleep mode) ----------------
TILT = 35.0
BR_W, BR_L, BR_T = 110.0, 100.0, 3.0
BR_XOFF = 2.0           # bracket x=0 is at box x=10
BR_S0 = TF + 1.0 + T    # slant position of box y=0  (box lower edge 1 mm above the wall corner)


def make_bracket():
    a = math.radians(TILT)
    C = (BR_L * math.sin(a), BR_L * math.cos(a))
    # profile in (u = distance from wall, v = height); extruded along the width
    prof = cq.Workplane("XY").polyline([(0, 0), C, (0, C[1])]).close()
    solid = prof.extrude(BR_W)
    inner = cq.Workplane("XY").polyline([(0, 0), C, (0, C[1])]).close().offset2D(-BR_T).extrude(BR_W)
    br = solid.cut(inner)
    # ribs under the two screw positions (full width, so it prints without support)
    n = (math.cos(a), -math.sin(a))          # outward normal of the slanted plate
    d = (math.sin(a), math.cos(a))           # direction along the slant
    for (mx, my) in MOUNT:
        s = my + BR_S0
        rib = cq.Workplane("XY").polyline([
            (d[0] * (s - 5), d[1] * (s - 5)), (d[0] * (s + 5), d[1] * (s + 5)),
            (d[0] * (s + 5) - n[0] * 7, d[1] * (s + 5) - n[1] * 7),
            (d[0] * (s - 5) - n[0] * 7, d[1] * (s - 5) - n[1] * 7)]).close().extrude(BR_W)
        br = br.union(rib.intersect(solid))
    for (mx, my) in MOUNT:
        s = my + BR_S0
        p = (d[0] * s, d[1] * s)
        hole = (cq.Workplane("XY").circle(M3_PILOT / 2).extrude(9.0)
                .rotate((0, 0, 0), (0, 1, 0), 90)            # axis along +u
                .rotate((0, 0, 0), (0, 0, 1), -TILT)         # axis along the plate normal
                .translate((p[0] + n[0] * 1 - n[0] * 9, p[1] + n[1] * 1 - n[1] * 9, BR_XOFF + BR_W - mx)))
        br = br.cut(hole)
    # wall screws (4.5 mm) + screwdriver windows through the slanted plate
    for zx in (25.0, 80.0):
        v = 45.0
        br = br.cut(cq.Workplane("YZ").circle(2.25).extrude(BR_T + 2).translate((-1, v, zx)))
        br = br.cut(cq.Workplane("YZ").circle(6.0).extrude(80).translate((BR_T + 0.5, v, zx)))
    # cable from the rear exit of the box into the hollow bracket, and on into the wall
    sr = REAR[1] + BR_S0
    wr = BR_XOFF + BR_W - REAR[0]
    pr = (d[0] * sr, d[1] * sr)
    ch = (cq.Workplane('XY').circle(4.5).extrude(8.0).rotate((0, 0, 0), (0, 1, 0), 90).rotate((0, 0, 0), (0, 0, 1), -TILT)
          .translate((pr[0] - n[0] * 6, pr[1] - n[1] * 6, wr)))
    br = br.cut(ch)
    br = br.cut(cq.Workplane('YZ').circle(5.0).extrude(BR_T + 2).translate((-1, 22.0, wr)))
    return br   # local frame: x=u, y=v, z=width


def bracket_in_box_frame(br):
    # bracket local (u, v, w) -> box frame, slanted plate against the box floor (z = -TF)
    a = math.radians(TILT)
    m = cq.Matrix([[0, 0, -1, BR_XOFF + BR_W],
                   [math.sin(a), math.cos(a), 0, -BR_S0],
                   [math.cos(a), -math.sin(a), 0, -TF]])
    return cq.Workplane("XY").add(br.val().transformGeometry(m))


if __name__ == "__main__":
    base, lid, tower, clamp, bracket = make_base(), make_lid(), make_tower(), make_clamp(), make_bracket()
    parts = dict(base=base, lid=lid, radar_tower=tower, pcb_clamp=clamp, wall_bracket=bracket)
    for k, v in parts.items():
        s = v.val()
        print(f"{k:13s} valid={s.isValid()} solids={len(v.solids().vals())} vol={s.Volume()/1000:.1f} cm3 "
              f"bbox={s.BoundingBox().xlen:.1f} x {s.BoundingBox().ylen:.1f} x {s.BoundingBox().zlen:.1f}")

    # ---- export: only the base and the lid changed since v2 ----
    def to_origin(w):
        bb = w.val().BoundingBox()
        return w.translate((-bb.xmin, -bb.ymin, -bb.zmin))
    base_print = to_origin(base)                                              # floor on the bed
    lid_print = to_origin(lid.rotate((0, 0, 0), (1, 0, 0), 180))              # outside face on the bed, pillars up
    for name, w in (("base", base_print), ("lid", lid_print)):
        cq.exporters.export(w, os.path.join(OUT, name + ".stl"), tolerance=0.01, angularTolerance=0.1)
        cq.exporters.export(w, os.path.join(OUT, name + ".step"))
    asm = cq.Assembly(name="ERM_box_v5")
    asm.add(base, name="base", color=cq.Color(0.85, 0.85, 0.85))
    asm.add(lid, name="lid", color=cq.Color(0.6, 0.75, 0.95))
    asm.add(tower, name="radar_tower", color=cq.Color(0.95, 0.7, 0.7))
    for i, (x, y) in enumerate(pcb_clamp_pos()):
        asm.add(clamp.translate((x, y, STAND_H + 1.6)), name="pcb_clamp_%d" % (i + 1), color=cq.Color(0.5, 0.75, 0.95))
    asm.add(bracket_in_box_frame(bracket), name="wall_bracket_35deg", color=cq.Color(0.8, 0.8, 0.6))
    asm.save(os.path.join(OUT, "ERM_box_v5_assembly.step"))
    print("exported to", OUT)
