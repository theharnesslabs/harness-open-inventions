# Desktop Rover: Desktop Rover with Side-Eye Brow
# Designed by Tinker AI (Harness Labs). Run 2027-01-01-engineer-af4bbe.
# SPDX-FileCopyrightText: 2027 Harness Labs
# SPDX-License-Identifier: CERN-OHL-P-2.0
import cadquery as cq
import math

# DESKTOP ROVER "SIDE-EYE". World frame: +X forward, +Y left, Z up, table at z = 0.
# Tags: [cited] supplier page, [estimated] typical size - measure yours, [design] my choice.


def num(v, lo, hi, unit, label, group, step, desc):
    return {"value": v, "min": lo, "max": hi, "unit": unit, "label": label, "group": group,
            "step": step, "integer": False, "description": desc}


PARAMS = {
    "wheel_diameter_mm": num(40, 32, 50, "mm", "Wheel diameter", "Size", 1, "Rolling diameter over the TPU tire. The chassis stays at 8 mm; the motor cradle moves."),
    "track_width_mm": num(100, 96, 120, "mm", "Track width", "Size", 1, "Tire centre to tire centre. The body widens with it."),
    "motor_length_mm": num(34, 24, 40, "mm", "Motor length", "Fit", 0.5, "UNCONFIRMED: measure gearbox face to the back of the encoder, without the shaft. Two motors sit back to back, so track must be at least 2 x length + 25."),
    "sensor_height_mm": num(55, 50, 65, "mm", "Depth sensor height", "Size", 1, "Centre of the depth sensor above the table. Eye, brow and roof follow it."),
    "top_shell_style": {"value": "plain", "choices": ["plain", "rounded", "rugged"], "unit": "", "label": "Top shell style", "group": "Style",
                        "description": "Crisp edges, soft rounded back, or chamfered armour with rails. The face fits all three."},
    "brow_angle": num(6, -12, 18, "deg", "Brow angle", "Style", 1, "Below 0 is gentle, near 5 doubtful, above 12 stern. The sensor view stays clear over the whole range."),
    "battery_holder_length_mm": num(78, 74, 80, "mm", "Battery holder length", "Fit", 0.5, "UNCONFIRMED: measure the flat five-AA holder across the five cells."),
    "battery_holder_width_mm": num(58, 54, 60, "mm", "Battery holder width", "Fit", 0.5, "UNCONFIRMED: measure the holder along one cell, contacts included."),
    "caster_height_mm": num(14, 11, 20, "mm", "Caster height", "Fit", 0.5, "UNCONFIRMED: measure the caster from the table to its mounting face."),
    "oled_board_mm": num(27.8, 25, 30, "mm", "OLED board size", "Fit", 0.1, "UNCONFIRMED: measure the OLED board's longer side. It sets the screw holes and roof height."),
    "tof_hole_offset_mm": num(6, -7, 7, "mm", "Depth sensor hole offset", "Fit", 0.1, "UNCONFIRMED: measure from the board centre up to the line through its two holes."),
    "fit_clearance_mm": num(0.35, 0.2, 0.5, "mm", "Snap face clearance", "Fit", 0.05, "Gap per side between the face and the shell."),
}

WALL, FLOOR = 2.4, 3.0            # [design]
RIDE = 8.0                        # [design] underside above the table, also the edge sensor height
REAR, FRONT, FACE = -72.0, 38.0, 52.0   # [design] tub rear, tub front, shell face plane
AXLE_X = 12.0                     # [design]
TIRE_W, GAP = 12.0, 2.0           # [design] tire width, body to tire gap
MOTOR_W, MOTOR_H = 12.5, 10.0     # [estimated] N20 is about 12 x 10 mm, plus slide room
SHAFT_D, SHAFT_FLAT = 3.2, 2.7    # [estimated] 3 mm D shaft, 2.5 mm over the flat, plus 0.2
M3, PILOT = 3.3, 2.5              # [design] M3 clearance and self-tapping hole
PLATE_T, PLATE_X = 3.0, 48.0      # [design] face plate thickness and its back plane
TOF, TOF_PITCH = 19.0, 13.6       # [cited] Pimoroni PIM622 board and M2.5 hole spacing
EXCL = math.tan(math.radians(30.5))   # [cited] half of the 61 deg vertical exclusion zone
REACH = 14.0                      # [design] how far the brow stands out from the face
_cache = {}


def box(x0, x1, y0, y1, z0, z1):
    return cq.Workplane("XY").box(x1 - x0, y1 - y0, z1 - z0, centered=False).translate((x0, y0, z0))


def cyl(x, y, z0, z1, d):
    return cq.Workplane("XY").circle(d / 2).extrude(z1 - z0).translate((x, y, z0))


def rrect(w, h, r, cy, z0, height, taper=0):
    """Rounded rectangle prism in the face frame; taper -45 flares outward at 45 deg."""
    sk = cq.Sketch().rect(w, h).vertices().fillet(r)
    s = cq.Workplane("XY").placeSketch(sk)
    s = s.extrude(height, taper=taper) if taper else s.extrude(height)
    return s.translate((0, cy, z0))


def to_face(s):
    """Face frame (x across, y up, z forward) to the world frame."""
    return s.rotate((0, 0, 0), (1, 1, 1), 120)


def offset_poly(pts, dist):
    """Move each edge of a convex CCW polygon inward by its own distance."""
    lines = []
    for i, a in enumerate(pts):
        b = pts[(i + 1) % len(pts)]
        dx, dz = b[0] - a[0], b[1] - a[1]
        n = math.hypot(dx, dz)
        lines.append((a[0] - dz / n * dist[i], a[1] + dx / n * dist[i], dx, dz))
    out = []
    for i in range(len(pts)):
        x1, z1, dx1, dz1 = lines[i - 1]
        x2, z2, dx2, dz2 = lines[i]
        t = ((x2 - x1) * dz2 - (z2 - z1) * dx2) / (dx1 * dz2 - dz1 * dx2)
        out.append((x1 + t * dx1, z1 + t * dz1))
    return out


def dims(p):
    d = {}
    d["r"] = r = p["wheel_diameter_mm"] / 2.0
    d["half"] = half = p["track_width_mm"] / 2.0 - TIRE_W / 2 - GAP
    d["ih"] = ih = half - WALL
    d["zs"] = zs = r + 7.0                    # tub rim, where the shell sits
    d["zb"] = zs + 0.15                       # shell bottom edge
    d["tray_z"] = r + 12.1                    # clears the clamp screw heads
    ml = min(p["motor_length_mm"], ih - 2.1)  # never lets the motors meet
    d["ystop"] = ih - 0.3 - ml
    d["ear_y"] = max(25.0, d["ystop"] + 10)
    s = p["sensor_height_mm"]
    d["eye"] = eye = s + 16.25                # OLED window centre, just above the sensor board
    # brow underside: above the window AND above the depth sensor's exclusion cone
    d["brow"] = max(eye + 6.9, s + REACH * EXCL + 4)
    d["ztop"] = eye + p["oled_board_mm"] / 2 + 3.2
    d["zf"] = s - 14.0
    d["zct"] = min(d["zf"] - 3, zs + 14)
    d["tl"] = max(78.0, p["battery_holder_length_mm"]) + 5   # short holders get a thicker front wall
    d["tcx"] = 38.5 - d["tl"] / 2
    d["post_x"] = (29.5, 38.5 - d["tl"] + 6.2)
    hw = p["battery_holder_width_mm"] + 5
    d["fuse_w"] = max(4.0, min(14.0, 2 * (ih - 1.2) - hw - 2))
    d["tw"] = hw + d["fuse_w"] + 2
    d["py"] = (d["zf"] + d["ztop"] - WALL) / 2   # face opening centre and height
    d["ph"] = d["ztop"] - WALL - d["zf"]
    return d


# ---------------------------------------------------------------- chassis
def make_chassis(p):
    d = dims(p)
    half, ih, r, zs = d["half"], d["ih"], d["r"], d["zs"]
    zi = RIDE + FLOOR
    b = box(REAR, FRONT, -half, half, RIDE, zs).edges("|Z and <X").fillet(5)
    b = b.cut(box(REAR + WALL, FRONT - WALL, -ih, ih, zi, zs + 1).edges("|Z and <X").fillet(2.6))
    # back-to-back motor cradle; its height follows the wheel radius
    cr = box(AXLE_X - 9.5, AXLE_X + 9.5, -ih - 0.5, ih + 0.5, zi - 0.5, r + 4.6)
    cr = cr.cut(box(AXLE_X - MOTOR_W / 2, AXLE_X + MOTOR_W / 2, -ih, ih, r - MOTOR_H / 2, zs + 1))
    b = b.union(cr)
    ys = d["ystop"]
    b = b.union(box(AXLE_X - 7, AXLE_X + 7, -(ys - 0.3), ys - 0.3, zi - 0.5, r + 3))   # motor end stop
    caster = p["caster_height_mm"]
    b = b.union(box(-69.4, -42.6, -19.4, 19.4, RIDE, caster + 3))
    b = b.cut(box(-67, -45, -17, 17, RIDE - 1, caster))      # roof of this pocket is the caster mount
    for sy in (-1, 1):
        # encoder cable exit
        b = b.cut(box(AXLE_X - 10, AXLE_X - 6, min(sy * (ys + .5), sy * (ys + 5.5)), max(sy * (ys + .5), sy * (ys + 5.5)), r - 3, zs + 1))
        # shaft slot, open at the top so the motors drop in
        b = b.cut(box(AXLE_X - 4, AXLE_X + 4, min(sy * (ih - 1), sy * (half + 1)), max(sy * (ih - 1), sy * (half + 1)), r - 4, zs + 1))
        for sx in (-1, 1):
            x = AXLE_X + sx * 13.2
            b = b.union(cyl(x, sy * d["ear_y"], zi - 0.5, r + 4.6, 7.5)).cut(cyl(x, sy * d["ear_y"], zi + 0.5, r + 6, PILOT))
        for x in d["post_x"]:
            b = b.union(cyl(x, sy * 14, zi - 0.5, d["tray_z"], 8)).cut(cyl(x, sy * 14, d["tray_z"] - 10, d["tray_z"] + 1, PILOT))
        for x in (32.0, -64.0):                              # shell screws, M3 x 10 from below
            y = sy * (ih - 3.7)
            b = b.union(cyl(x, y, zi - 0.5, zs, 10).intersect(box(REAR, FRONT, -half, half, 0, 90)))
            b = b.cut(cyl(x, y, RIDE - 1, zs + 1, M3)).cut(cyl(x, y, RIDE - 1, zs - 5, 6.6))
        b = b.cut(box(-57.65, -54.35, min(sy * 5, sy * 15), max(sy * 5, sy * 15), caster - 1, caster + 4))
        # ESP32-S3 rests on two rails across the tub; cable-tie slots at both ends
        b = b.union(box(-32, -10, sy * 24 - 2, sy * 24 + 2, zi - 0.5, zi + 3))
        for x in (-35.5, -6.5, -50, -60):
            b = b.cut(box(x - 1.25, x + 1.25, sy * 25 - 2.5, sy * 25 + 2.5, RIDE - 1, zi + 1))
        # bumper bolts
        b = b.cut(cq.Workplane("YZ").center(sy * 24, 15.5).circle(M3 / 2).extrude(20).translate((FRONT - 8, 0, 0)))
    b = b.cut(box(FRONT - 4, FRONT + 1, -6, 6, 13, 20))                    # edge sensor wires
    b = b.cut(box(-27.5, -14.5, ih - 1, half + 1, 12.5, 20.5))             # USB [estimated position]
    zm = (zi + zs) / 2
    b = b.cut(box(-56.75, -43.25, -half - 1, -ih + 1, zm - 4.4, zm + 4.4))  # rocker switch 13.5 x 8.8 [estimated]
    return b


# ---------------------------------------------------------------- motor clamp, tray
def make_clamp(p):
    ey = dims(p)["ear_y"]
    b = box(-9.5, 9.5, -ey - 4.5, ey + 4.5, 0, 3.5)
    for s in (-1, 1):
        b = b.union(box(-17.5, 17.5, s * ey - 4.5, s * ey + 4.5, 0, 3.5))
    b = b.edges("|Z").fillet(2.5)
    b = b.faces(">Z").edges().chamfer(0.6)
    for s in (-1, 1):
        for x in (-13.2, 13.2):
            b = b.cut(cyl(x, s * ey, -1, 5, M3))
    return b.cut(box(-3, 3, -6, 6, -1, 5))


def make_tray(p):
    d = dims(p)
    tl, tw, fw = d["tl"], d["tw"], d["fuse_w"]
    hw = p["battery_holder_width_mm"] + 1
    y0, y1 = -tw / 2, tw / 2
    x0, x1 = -tl / 2, tl / 2
    b = box(x0, x1, y0, y0 + hw + 4, 0, 13).edges("|Z").fillet(2)
    # fuse berth shares a wall with the battery bay, so the fuse is next to the holder
    b = b.union(box(x0, x0 + 46, y0 + hw + 2, y1, 0, 13).edges("|Z and >Y").fillet(2))
    xe = x0 + 3 + p["battery_holder_length_mm"]
    b = b.cut(box(x0 + 2, xe, y0 + 2, y0 + 2 + hw, 3, 20))
    b = b.cut(box(x0 + 2, x0 + 44, y0 + hw + 4, y0 + hw + 4 + fw, 3, 20))
    b = b.cut(box(-12, 12, y0 - 1, y0 + 3, 6, 20))                 # finger notch
    b = b.cut(box(x0 + 30, x0 + 38, y0 + hw, y0 + hw + 5, 6, 20))  # battery lead to fuse
    b = b.cut(box(xe - 1, x1 + 1, -6, 6, 6, 20)).cut(box(x0 - 1, x0 + 3, -6, 6, 6, 20))
    b = b.cut(box(-16, 16, -8, 8, -1, 4))
    for x in (x0 + 12, x0 + 30):
        b = b.cut(box(x - 2, x + 2, y1 - 4.2, y1 - 2.2, -1, 4))    # fuse cable ties
    for px in d["post_x"]:
        for s in (-1, 1):                                          # M3 countersunk, heads below the cells
            x = px - d["tcx"]
            cone = cq.Workplane("XY").circle(1.7).workplane(offset=1.7).circle(3.4).loft().translate((x, s * 14, 1.35))
            b = b.cut(cyl(x, s * 14, -1, 4, 3.4)).cut(cone)
    return b


# ---------------------------------------------------------------- wheel and tire
def tire_keys(r, deep, wide, h):
    """Six keys, wider toward the outside so the rim has no feather edges."""
    k, a, c = None, wide / 2, wide / 2 + (deep + 1) * 0.7
    for i in range(6):
        t = cq.Workplane("XY").polyline([(r - deep, -a), (r + 1, -c), (r + 1, c), (r - deep, a)]).close().extrude(h)
        t = t.rotate((0, 0, 0), (0, 0, 1), 60 * i)
        k = t if k is None else k.union(t)
    return k


def make_wheel(p):
    ro = p["wheel_diameter_mm"] / 2.0 - 3.0        # rim radius under a 3 mm tire
    b = cyl(0, 0, 0, TIRE_W, 2 * ro).union(cyl(0, 0, 0, 1.4, 2 * ro + 2.4))
    b = b.cut(cyl(0, 0, 3, TIRE_W + 1, 2 * (ro - 3)))
    b = b.cut(tire_keys(ro, 1.3, 3.4, TIRE_W).translate((0, 0, 1.4)))
    b = b.union(cyl(0, 0, 0, TIRE_W + 1.6, 9))     # stub reaches in so the D shaft engages 6 mm or more
    ann = ro - 3 - 4.5
    hole = min(8.0, ann - 3.2)
    for i in range(5):
        a = math.radians(72 * i)
        q = 4.5 + ann / 2
        b = b.cut(cyl(q * math.cos(a), q * math.sin(a), -1, 4, hole))
    bore = cyl(0, 0, 3, TIRE_W + 3, SHAFT_D).cut(box(SHAFT_FLAT - SHAFT_D / 2, 5, -5, 5, 0, 20))
    return b.cut(bore)


def make_tire(p):
    ro = p["wheel_diameter_mm"] / 2.0 - 3.0
    w = TIRE_W - 1.6
    b = cyl(0, 0, 0, w, 2 * ro + 6).faces("<Z or >Z").edges().chamfer(0.6)
    b = b.cut(cyl(0, 0, -1, w + 1, 2 * ro + 0.2))
    b = b.union(tire_keys(ro, 1.0, 3.0, w).cut(cyl(0, 0, -1, w + 1, 2 * (ro - 1))))
    n = 20
    for i in range(n):
        g = box(ro + 2.1, ro + 5, -0.8, 0.8, -1, w + 1).rotate((0, 0, 0), (0, 0, 1), 360.0 * i / n + 9)
        b = b.cut(g)
    return b


# ---------------------------------------------------------------- the face: eye, nose cup and brow
def make_brow(p, d):
    """Chevron brow: brow_angle lifts or drops both ends, one end stays cocked 2.5 mm."""
    hb, v0 = d["half"] + 4, d["brow"]
    rise = (hb - 7) * math.tan(math.radians(p["brow_angle"]))
    a, c = v0 + rise + 2.5, v0 + rise
    pts = [(-hb, a), (-7, v0), (7, v0), (hb, c), (hb, c + 4.5), (7, v0 + 8.5), (-7, v0 + 8.5), (-hb, a + 4.5)]
    z0 = PLATE_T - 0.5
    h = REACH + 0.5
    wire = cq.Wire.makePolygon([cq.Vector(x, y, z0) for x, y in pts], close=True)
    # swept upward 15 deg so the eye can still be read from above
    b = cq.Workplane(obj=cq.Solid.extrudeLinear(wire, [], cq.Vector(0, h * math.tan(math.radians(15)), h)))
    w, ph = d["ih"] - p["fit_clearance_mm"], d["ph"] / 2 - p["fit_clearance_mm"]

    def octagon(g, z):
        """Face outline grown by g, corners cut 4 mm so it stays inside the 6 mm corner radius."""
        m, n, k = w + g, ph + g, 4 + g * (2 - math.sqrt(2))
        q = [(-m, k - n), (k - m, -n), (m - k, -n), (m, k - n), (m, n - k), (m - k, n), (k - m, n), (-m, n - k)]
        return cq.Wire.makePolygon([cq.Vector(x, d["py"] + y, z) for x, y in q], close=True)
    # leaves the shell opening straight, then flares at 45 deg: no support needed
    env = cq.Workplane(obj=cq.Solid.makeLoft([octagon(0, z0 - 1), octagon(0, z0 + 2)], True))
    env = env.union(cq.Workplane(obj=cq.Solid.makeLoft([octagon(0, z0 + 2), octagon(h, z0 + 2 + h)], True)))
    b = b.intersect(env)
    try:
        c = b.faces(">Z").edges().chamfer(1.0)
        if c.val().isValid():
            b = c
    except Exception:
        pass
    return b


def make_eye_rim(eye):
    def lens(a, b):
        return cq.Workplane("XY").moveTo(-a, 0).threePointArc((0, b), (a, 0)).threePointArc((0, -b), (-a, 0)).close().extrude(1.9)
    return lens(32, 12.5).cut(lens(27.5, 10)).translate((0, eye, PLATE_T - 0.3))


def make_sensor_mount(p):
    d = dims(p)
    f, s, eye = p["fit_clearance_mm"], p["sensor_height_mm"], d["eye"]
    b = rrect(2 * (d["ih"] - f), d["ph"] - 2 * f, 6.0, d["py"], 0, PLATE_T)
    b = b.faces("<Z").edges().chamfer(1.6)
    b = b.union(make_eye_rim(eye))
    b = b.cut(rrect(24, 11.5, 4, eye, -1, 6))             # OLED window, active area about 22 x 11 [estimated]
    b = b.cut(rrect(24, 11.5, 4, eye, PLATE_T - 1, 1.1, -45))
    # nose cup: board sits in front of the face, so nothing shades its view
    ci, t = TOF / 2 + 0.3, 2.0
    cup = box(-ci - t, ci + t, s - ci - t, s + ci - 1, PLATE_T - 0.5, PLATE_T + 6).edges("|Z and <Y").fillet(2)
    b = b.cut(box(-ci, ci, s - ci, s + ci - 1, PLATE_T, 12))
    b = b.union(cup.cut(box(-ci, ci, s - ci, s + 20, PLATE_T, 20)))
    oy = p["tof_hole_offset_mm"]
    for sx in (-1, 1):
        x = sx * TOF_PITCH / 2
        b = b.union(cyl(x, s + oy, PLATE_T - 0.5, PLATE_T + 3.5, 5))      # 3.5 mm room for the rear Qw/ST plug
        b = b.union(cyl(sx * 7.5, s + (-7.5 if oy >= 0 else 7.5), PLATE_T - 0.5, PLATE_T + 3.5, 3.6))
    for sx in (-1, 1):
        b = b.cut(cyl(sx * TOF_PITCH / 2, s + oy, 1.0, 8, 2.1))           # M2.5 self-tapping
        q = p["oled_board_mm"] / 2 - 2.2
        for sy in (-1, 1):
            b = b.cut(cyl(sx * q, eye + sy * q, -1, 2.2, 1.7))            # M2 pilots [estimated]
    b = b.cut(box(-4.2, 4.2, s - 9, s - 2, -1, 4))                        # sensor cable
    return b.union(make_brow(p, d))


# ---------------------------------------------------------------- bumper (lower jaw, holds edge sensors)
def make_bumper(p):
    d = dims(p)
    half, bh = d["half"], p["track_width_mm"] / 2.0 + 10
    x0 = FRONT + 0.2

    def jaw(i, h, r):
        """Jaw outline pulled in by i: notched at the back to clear the wheels."""
        s = (cq.Workplane("XY").moveTo(x0 + i, -half + i).lineTo(42 + i, -half + i).lineTo(42 + i, -bh + i).lineTo(58 - i * 0.8, -bh + i)
             .threePointArc((70 - i, 0), (58 - i * 0.8, bh - i)).lineTo(42 + i, bh - i).lineTo(42 + i, half - i).lineTo(x0 + i, half - i).close())
        s = s.extrude(h)
        return s.edges(cq.selectors.BoxSelector((54, -bh - 1, -1), (59, bh + 1, h + 1))).edges("|Z").fillet(r)
    b = jaw(0, 14, 4).cut(jaw(2.4, 20, 1.6).translate((0, 0, 2.4)))
    for s in (-1, 1):
        y = s * (p["track_width_mm"] / 2.0 - 9)
        b = b.cut(box(52, 60, y - 6, y + 6, -1, 5))        # sensor looks down 44 mm ahead of the axle
        for o in (-9.5, 9.5):
            b = b.cut(box(52.5, 57.5, y + o - 1.65, y + o + 1.65, -1, 5))
        b = b.cut(cq.Workplane("YZ").center(s * 24, 7.5).circle(M3 / 2).extrude(10).translate((x0 - 3, 0, 0)))
    return b.cut(box(x0 - 1, x0 + 4, -6, 6, 5, 12))


# ---------------------------------------------------------------- top shell
def roof_edges(solid, y):
    return [e for e in solid.Edges() if abs(abs(e.Center().y) - y) < 0.02 and e.Center().x < 37
            and e.Center().z > e.BoundingBox().zmin + 0.2]


def make_shell(p):
    d = dims(p)
    half, ih, zb, ztop = d["half"], d["ih"], d["zb"], d["ztop"]
    style = p["top_shell_style"]
    xk, zk = -36.0, zb + 36.0
    prof = [(REAR, zb), (FRONT, zb), (FACE, d["zct"]), (FACE, ztop), (xk, zk)]

    def slab(dist, hw, knee):
        s = cq.Workplane("XZ").polyline(offset_poly(prof, dist)).close().extrude(hw, both=True)
        if knee:
            s = s.edges(cq.selectors.BoxSelector((xk - 6, -1, zk - 8), (xk + 6, 1, zk + 4))).fillet(knee)
        return s
    rounded = style == "rounded"
    o = slab([0] * 5, half, 20 if rounded else 0).val().Solids()[0]
    edges = roof_edges(o, half)
    o = o.chamfer(6, None, edges) if style == "rugged" else o.fillet(9 if rounded else 3, edges)
    outer = cq.Workplane(obj=o)
    body = outer
    if style == "rugged":                     # rails run along the print direction, so no overhang
        for y in (-27, -13, 13, 27):
            body = body.union(slab([0, 0, 0, -1.8, -1.8], 2.5, 0).translate((0, y, 0)))
    i = slab([-1, WALL, 6.5, WALL, WALL], ih, 18 if rounded else 0).val().Solids()[0]
    i = i.fillet(6, roof_edges(i, ih))
    body = body.cut(cq.Workplane(obj=i))
    body = body.cut(box(-40, 34.6, -ih, ih, zb - 1, zb + 3))
    # face opening: straight recess, then a 45 deg seat the face centres on
    w, h, py = 2 * ih, d["ph"], d["py"]
    op = rrect(w, h, 6.35, py, 49.4, 4).union(rrect(w - 5, h - 5, 3.85, py, 46.9, 2.5, -45))
    op = op.union(rrect(w - 5, h - 5, 3.85, py, 44, 3))
    body = body.cut(to_face(op)).cut(box(44, 50, -16, 16, d["eye"], ztop - WALL))
    for s in (-1, 1):
        # click ridges, 0.6 mm, just in front of the seated face
        rp = [(51.15, s * ih), (51.55, s * (ih - 0.6)), (51.95, s * ih), (51.95, s * (ih + 0.4)), (51.15, s * (ih + 0.4))]
        sh = p["sensor_height_mm"]
        body = body.union(cq.Workplane("XY").polyline(rp).close().extrude(14).translate((0, 0, sh - 4)))
        y = s * (ih - 3.7)
        bf = box(27.5, 46, min(s * (ih - 8), s * (ih + .5)), max(s * (ih - 8), s * (ih + .5)), zb, zb + 4.5)
        br = cq.Workplane("XY").polyline([(REAR, s * (ih + .5)), (REAR, s * (ih - 8)), (-60, s * (ih - 8)), (-51.5, s * (ih + .5))]).close().extrude(12).translate((0, 0, zb))
        body = body.union(bf.intersect(outer)).union(br.intersect(outer))
        body = body.cut(cyl(32, y, zb - 1, zb + 5, PILOT)).cut(cyl(-64, y, zb - 1, zb + 5.5, PILOT))
    # Start button (12 mm panel type [estimated]) and buzzer holes, square to the roof
    a = math.atan2(ztop - zk, FACE - xk)
    for x, y, dia in [(20, 0, 12.2)] + [(-8, k * 4.5, 2.4) for k in (-1, 0, 1)]:
        zr = zk + (x - xk) * math.tan(a)
        body = body.cut(cyl(0, 0, -8, 8, dia).rotate((0, 0, 0), (0, 1, 0), -math.degrees(a)).translate((x, y, zr)))
    return body


# ---------------------------------------------------------------- assembly and layout
def world(p):
    """Parts whose model frame is the world frame, or local frame for the rest."""
    key = tuple(sorted(p.items()))
    if key not in _cache:
        _cache.clear()
        _cache[key] = {"chassis": make_chassis(p), "motor_clamp": make_clamp(p), "battery_tray": make_tray(p),
                       "wheel": make_wheel(p), "tire_tpu": make_tire(p), "sensor_mount": make_sensor_mount(p),
                       "bumper": make_bumper(p), "top_shell": make_shell(p)}
    return _cache[key]


def parts(p):
    out = dict(world(p))
    out["top_shell"] = out["top_shell"].rotate((0, 0, 0), (0, 1, 0), 90)   # prints face down, no support
    for k, s in out.items():
        bb = s.val().BoundingBox()
        out[k] = s.translate((-(bb.xmin + bb.xmax) / 2, -(bb.ymin + bb.ymax) / 2, -round(bb.zmin, 1)))
    return out


def build(p):
    ps = parts(p)
    sh, x, y, row = [], 0.0, 0.0, 0.0
    for k in ["chassis", "top_shell", "battery_tray", "sensor_mount", "bumper", "motor_clamp", "wheel", "tire_tpu"]:
        bb = ps[k].val().BoundingBox()
        if x + bb.xlen > 215:
            x, y, row = 0.0, y + row + 8, 0.0
        sh.append(ps[k].translate((x + bb.xlen / 2 - 105, y + bb.ylen / 2 - 130, 0)).val())
        x, row = x + bb.xlen + 8, max(row, bb.ylen)
    return cq.Workplane(obj=cq.Compound.makeCompound(sh))


def both_sides(s, p, face):
    yo, r = p["track_width_mm"] / 2.0 + TIRE_W / 2 - face, p["wheel_diameter_mm"] / 2.0
    l = s.rotate((0, 0, 0), (1, 0, 0), 90).translate((AXLE_X, yo, r)).val()
    q = s.rotate((0, 0, 0), (1, 0, 0), -90).translate((AXLE_X, -yo, r)).val()
    return cq.Workplane(obj=cq.Compound.makeCompound([l, q]))


def assembled(p):
    w, d = world(p), dims(p)
    return {"chassis": w["chassis"],
            "motor_clamp": w["motor_clamp"].translate((AXLE_X, 0, d["r"] + 5.1)),
            "battery_tray": w["battery_tray"].translate((d["tcx"], 0, d["tray_z"])),
            "wheel": both_sides(w["wheel"], p, 0),
            "tire_tpu": both_sides(w["tire_tpu"], p, 1.5),
            "sensor_mount": to_face(w["sensor_mount"]).translate((PLATE_X, 0, 0)),
            "bumper": w["bumper"].translate((0, 0, RIDE)),
            "top_shell": w["top_shell"]}
