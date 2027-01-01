# Bloom: Bloom: Ghost Puddle planter
# Designed by Tinker AI (Harness Labs). Run 2027-01-01-engineer-bfa4a0.
# SPDX-FileCopyrightText: 2027 Harness Labs
# SPDX-License-Identifier: CERN-OHL-P-2.0
import cadquery as cq
import math

# BLOOM "Ghost Puddle": a mushroom planter whose brow casts a puddle of light on the table.
# Front is -Y, up is +Z. Sources for dimensions are tagged [cited], [estimated] or [design].


def _n(v, lo, hi, label, group, desc, step=0.5, unit="mm"):
    return {"value": v, "min": lo, "max": hi, "unit": unit, "label": label,
            "group": group, "step": step, "description": desc}


PARAMS = {
    "nursery_pot_diameter_mm": _n(115, 90, 140, "Nursery pot diameter", "Fit",
        "UNCONFIRMED: measure the outside of your pot's rim at its widest point.", 1),
    "nursery_pot_height_mm": _n(105, 85, 125, "Nursery pot height", "Fit",
        "UNCONFIRMED: measure your pot from base to rim. Sets the height of the stand inside the liner.", 1),
    "nursery_pot_base_mm": _n(85, 60, 100, "Nursery pot base diameter", "Fit",
        "UNCONFIRMED: measure across the pot's base. Limited to 80% of the rim diameter.", 1),
    "liner_wall_mm": _n(2.4, 2.0, 4.0, "Liner wall", "Print",
        "Wall of the watertight liner. Thicker is safer against seepage.", 0.2),
    "pod_height_above_overflow_mm": _n(20, 15, 40, "Pod height above overflow", "Fit",
        "From the top edge of the overflow slots to the lowest point of the pod. Never below 15.", 1),
    "surface_pattern": {"value": "plain", "choices": ["plain", "ripple", "facet"], "unit": "",
        "label": "Surface pattern", "group": "Style",
        "description": "Smooth cap, ripple rings or flat facets."},
    "puddle_shape": {"value": "puddle", "choices": ["puddle", "round", "drops", "stream"], "unit": "",
        "label": "Puddle shape", "group": "Style",
        "description": "Shape of the light on the table. Only the light diffuser needs reprinting."},
    "planter_height_mm": _n(170, 165, 200, "Overall height", "Size",
        "Table to the top of the liner lip.", 1),
    "device_width_mm": _n(48, 36, 60, "Display board width", "Fit",
        "UNCONFIRMED: measure the Waveshare board across its width.", 0.5),
    "device_height_mm": _n(50, 36, 56, "Display board height", "Fit",
        "UNCONFIRMED: measure the Waveshare board from bottom to top, screen upright.", 0.5),
    "device_depth_mm": _n(12, 6, 16, "Display board depth", "Fit",
        "UNCONFIRMED: measure from screen glass to the tallest part on the back.", 0.5),
    "screen_offset_up_mm": _n(0, -5, 5, "Screen offset", "Fit",
        "UNCONFIRMED: measure how far the screen's centre sits above the board's centre.", 0.5),
    "usb_cable_diameter_mm": _n(4.0, 3.0, 5.0, "USB cable diameter", "Fit",
        "UNCONFIRMED: measure your USB-C cable's jacket. Sizes the cable plug.", 0.1),
    "insert_hole_mm": _n(4.0, 3.6, 4.6, "Insert hole", "Fit",
        "UNCONFIRMED: use the hole size from your M3 heat-set insert's datasheet.", 0.1),
}

WT = 3.6          # [design] outer wall
GAP = 1.5         # [design] liner to outer, per side; also the overflow drain path
FLOOR = 3.0       # [design] outer and liner floors
SCREEN = 1.54 * 25.4 / math.sqrt(2)  # [cited 1.54 in diagonal, square 200 x 200] = 27.7
BACK = 2.4        # [design] pod back wall
PFL = 6.0         # [design] pod floor, thick enough for the diffuser drawer
PLATE_W, PLATE_T, SKIN = 24.0, 2.4, 1.0      # [design] diffuser plate and its clear skin
LED_D = 5.2       # [estimated] hole for a 5 mm LED
LED_W, LED_H = 8.9, 15.0   # [estimated] LED depth from pod back; light source above mask
MASK_V = 3.4      # [design] mask mid-plane above pod underside
AP_W = 13.4       # [design] mask centre; 4.5 forward of the LED, which throws the puddle forward
GASKET, BEAD = 2.0, 0.6    # [design] TPU sheet and its sealing bead
FLANGE = 2.5      # [design] cable plug flange, the lowest point of the pod
_cache = {}


def box(x0, x1, y0, y1, z0, z1):
    return cq.Workplane("XY").box(x1 - x0, y1 - y0, z1 - z0, centered=False).translate((x0, y0, z0))


def stadium(along_y, across_x, h):
    return cq.Workplane("XY").slot2D(along_y, across_x, 90).extrude(h)


def dims(p):
    """All derived sizes. Heights are in assembled coordinates unless marked local."""
    d = {}
    D, lw = p["nursery_pot_diameter_mm"], p["liner_wall_mm"]
    d["rim"] = p["planter_height_mm"] - 4.0              # outer planter's rim
    d["rf"] = min(p["nursery_pot_base_mm"], 0.8 * D) / 2 + 0.5   # liner inside, floor
    d["rt"] = D / 2 + 1.5                                # liner inside, top
    d["zl"] = FLOOR + 0.2                                # liner rests here
    d["pot_floor"] = max(d["rim"] - 6 - p["nursery_pot_height_mm"], d["zl"] + FLOOR + 8)
    d["zc"] = d["rim"] - 31                              # liner goes straight above here
    d["ropen"] = d["rt"] + lw + GAP
    d["rtop"] = d["ropen"] + WT
    d["rc"] = d["rtop"] + 13.5                           # widest radius of the cap
    # pod, local: x = width, v = height, w = depth from its back wall
    d["plug_w"] = p["usb_cable_diameter_mm"] + 4.0
    d["plug_l"] = 13.7                                   # [estimated] passes a 12.4 x 6.5 USB-C plug
    half = PLATE_W / 2 + 0.3 + 1.6                       # outside of the light box
    d["lbox"] = half
    d["xp"] = half + 0.8 + (d["plug_w"] + 0.3) / 2
    d["wi"] = max(p["device_width_mm"] + 1.0, 2 * (d["xp"] + (d["plug_w"] + 0.3) / 2 + 0.8))
    d["wp"] = d["wi"] + 18.0                             # 9 mm side columns take the inserts
    d["dp"] = BACK + max(20.0, p["device_depth_mm"] + 8.0)
    d["shelf"] = MASK_V + LED_H + 3.0
    d["vd"] = d["shelf"] + 4.0                           # bottom of display board
    d["hp"] = d["vd"] + p["device_height_mm"] + 1.0 + 3.0
    d["vs"] = d["vd"] + p["device_height_mm"] / 2 + p["screen_offset_up_mm"]
    d["sx"] = d["wi"] / 2 + 5.0
    d["pb"] = d["rim"] - 0.5 - d["hp"]                   # underside of pod
    d["pod_low"] = d["pb"] - FLANGE
    d["overflow"] = d["pod_low"] - max(15.0, p["pod_height_above_overflow_mm"])
    d["ypf"] = d["ropen"] + d["dp"] + GASKET + BEAD + 0.2   # inside of front panel
    d["yf"] = d["ypf"] + WT
    # 45 degree brow underside: z = r - k outside, raised by 1.42 x wall inside
    d["k"] = math.hypot(d["wp"] / 2 + 0.6, d["ypf"]) + 1.42 * WT - d["pb"] + 0.6
    d["ze"] = d["rc"] - d["k"]                          # brow's widest edge
    d["zs"] = d["ze"] + 5.0                              # dome starts curving in here
    return d


def check_pod_height(d):
    """BLOOM-A3: the build stops if the pod is too near the overflow."""
    if d["pod_low"] - d["overflow"] < 15.0 - 1e-6:
        raise ValueError("The pod sits less than 15 mm above the overflow slots.")


def liner_r(d, z):
    t = (z - d["zl"] - FLOOR) / (d["zc"] - d["zl"] - FLOOR)
    return d["rf"] + (d["rt"] - d["rf"]) * max(0.0, min(1.0, t))


def dome_r(d, z):
    u = max(0.0, min(1.0, (z - d["zs"]) / (d["rim"] - d["zs"])))
    return d["rc"] - (d["rc"] - d["rtop"]) * u ** 2.2


def revolve_pts(pts):
    return cq.Workplane("XZ").polyline(pts).close().revolve(360, (0, 0, 0), (0, 1, 0))


def above_cone(k, low=0.0):
    """Everything above the 45 degree underside. Used once per solid, so the surface is made once."""
    low = max(low, 0.5 - k)
    return revolve_pts([(0, low), (low + k, low), (170, 170 - k), (170, 330), (0, 330)])


def prismoid(rings):
    """Flat-faced solid through stacked rings of points."""
    def face(pts):
        return cq.Face.makeFromWires(cq.Wire.makePolygon([cq.Vector(*q) for q in pts], close=True))
    faces, n = [face(rings[0]), face(rings[-1])], len(rings[0])
    for a, b in zip(rings[:-1], rings[1:]):
        faces += [face((a[i], a[(i + 1) % n], b[(i + 1) % n], b[i])) for i in range(n)]
    return cq.Workplane(obj=cq.Solid.makeSolid(cq.Shell.makeShell(faces)).fix())


def dome(d, inset=0.0, wave=0.0, top=0.0):
    n = 34 if wave else 9
    pts = []
    for i in range(n + 1):
        z = d["zs"] + (d["rim"] - d["zs"]) * i / n
        dip = wave * (1 - math.cos(2 * math.pi * (z - d["zs"]) / 11.0)) / 2
        pts.append((dome_r(d, z) - inset - dip, z))
    s = cq.Workplane("XZ").moveTo(0, -5).lineTo(pts[0][0], -5).lineTo(*pts[0])
    s = s.spline(pts[1:], includeCurrent=True)
    if top:
        s = s.lineTo(pts[-1][0], d["rim"] + top)
    return s.lineTo(0, d["rim"] + top).close().revolve(360, (0, 0, 0), (0, 1, 0))


def facet_cap(d, n=18):
    rings = []
    for z in [-5.0] + [d["zs"] + (d["rim"] - d["zs"]) * u for u in (0, 0.35, 0.6, 0.8, 1.0)]:
        r = dome_r(d, z)
        rings.append([(r * math.cos(2 * math.pi * (i + 0.5) / n), r * math.sin(2 * math.pi * (i + 0.5) / n), z)
                      for i in range(n)])
    return prismoid(rings)


def brow_visor(d):
    """The cap leans forward to a flat face: tangent flanks from the round cap to the screen panel."""
    wf, yf = d["wp"] / 2 + 7.5, d["yf"]
    r = d["rtop"] - 2.0
    th = math.atan2(wf, yf) + math.acos(r / math.hypot(wf, yf))
    tx, ty = r * math.sin(th), -r * math.cos(th)
    v = cq.Workplane("XY", origin=(0, 0, -5)).polyline(
        [(-wf, -yf), (wf, -yf), (tx, ty), (-tx, ty)]).close().extrude(d["rim"] + 5)
    return v.edges("|Z").edges("<Y").fillet(9.0)


def light_cone(d, margin=1.2):
    """Rays from the LED through the mask, in assembled coordinates. Cutting it out clears the light path."""
    rings = []
    for t in (1.0, 4.4):
        z = d["pb"] + MASK_V + LED_H - LED_H * t
        x = 8.0 * t + margin
        y0 = -(d["ropen"] + LED_W - 0.6 * t - margin)
        y1 = -(d["ropen"] + LED_W + 9.5 * t + margin)
        rings.append([(-x, y0, z), (x, y0, z), (x, y1, z), (-x, y1, z)])
    return prismoid(rings)


def front_cuts(d):
    """Screen window, screw holes and the falling-drop mark that points at the light."""
    yi, yf, zs = -d["ypf"] + 1, -d["yf"], d["pb"] + d["vs"]
    a = SCREEN / 2 + 1.0
    cut = box(-a, a, yf - 1, yi, zs - a, zs + a)
    cut = cut.union(prismoid([[(-b, y, zs - b), (b, y, zs - b), (b, y, zs + b), (-b, y, zs + b)]
                              for y, b in ((yf - 0.5, a + 2.5), (yf + 2.0, a))]))
    face = cq.Workplane("XZ", origin=(0, yi, 0))
    cut = cut.union(face.pushPoints([(s * d["sx"], d["pb"] + v) for s in (-1, 1)
                                     for v in (7.0, d["hp"] - 7.0)]).circle(1.65).extrude(12))
    mark = cq.Workplane("XZ", origin=(0, yf + 0.8, 0))
    zr = d["pb"] + 6.5
    for rx, rz in ((8.0, 2.6), (15.5, 5.6)):
        cut = cut.union(mark.center(0, zr).ellipse(rx + 0.8, rz + 0.8).ellipse(rx - 0.8, rz - 0.8).extrude(3))
    cut = cut.union(mark.center(0, zr + 11.5).circle(3.2).extrude(3))
    return cut.union(mark.polyline([(-2.95, zr + 12.7), (2.95, zr + 12.7), (0, zr + 20.5)]).close().extrude(3))


def outer_planter(p, d):
    pattern = p["surface_pattern"]
    cap = facet_cap(d) if pattern == "facet" else dome(d, 0.0, 1.3 if pattern == "ripple" else 0.0)
    cap = cap.union(brow_visor(d)).intersect(above_cone(d["k"]))
    lw = p["liner_wall_mm"]

    def env(z):
        return liner_r(d, z) + lw + GAP
    zt = d["ze"] + 3.0
    r0, r1 = env(0) + WT, env(zt) + WT
    stem = revolve_pts([(0, 0), (r0 - 0.8, 0), (r0, 0.8), (r1, zt), (0, zt)])
    body = stem.union(cap)
    # hollow: room for the liner, the cap cavity and the pod's pocket
    f = d["zl"] + FLOOR
    body = body.cut(revolve_pts([(0, FLOOR), (env(f), FLOOR), (env(f), f),
                                 (env(d["ze"] + 9), d["ze"] + 9), (0, d["ze"] + 9)]))
    hw = d["wp"] / 2 + 0.5
    ki = d["k"] - 1.42 * WT
    pocket = box(-hw, hw, -d["ypf"], 0, -5, d["rim"] + 2)
    body = body.cut(dome(d, WT, 0.0, 2.0).union(pocket).intersect(above_cone(ki, FLOOR)))
    body = body.cut(front_cuts(d)).cut(light_cone(d))
    # overflow leaves at the back of the foot, where it can be seen
    for a in (60, 90, 120):
        body = body.cut(box(r0 - 12, r0 + 8, -5, 5, FLOOR, FLOOR + 5).rotate((0, 0, 0), (0, 0, 1), a))
    # USB cable drops out of the brow's underside at the back (passes the plug)
    slot = cq.Workplane("XY").slot2D(15.5, 9.0).extrude(26)
    return body.cut(slot.translate((0, d["rc"] - 7.5, d["ze"] - 16)))


def inner_liner(p, d):
    lw, rf, rt, zl = p["liner_wall_mm"], d["rf"], d["rt"], d["zl"]
    ro, rim = rt + lw, d["rim"] - zl
    zc, top = d["zc"] - zl, rim + 4.0
    s = revolve_pts([(0, 0), (rf + lw, 0), (rf + lw, FLOOR), (ro, zc), (ro, rim + 0.6 - GAP),
                     (ro + GAP + 2.0, rim + 2.6), (ro + GAP + 2.0, top), (0, top)])
    s = s.cut(revolve_pts([(0, FLOOR), (rf, FLOOR), (rt, zc), (rt, top + 1), (0, top + 1)]))
    # three-legged stand keeps the pot's feet above the drained water
    h = d["pot_floor"] - zl
    for a in (30, 150, 270):
        s = s.union(box(-1.0, rf - 4, -1.5, 1.5, FLOOR - 1, h).rotate((0, 0, 0), (0, 0, 1), a))
    # overflow: the slots' top edge is the reference water level
    zo = d["overflow"] - zl
    for a in (60, 90, 120):
        s = s.cut(box(rf - 2, ro + 5, -7, 7, zo - 6, zo).rotate((0, 0, 0), (0, 0, 1), a))
    # sensor cable drops into this notch, far above the water
    return s.cut(box(rt - 3, ro + 10, -5, 5, top - 14, top + 1))


def electronics_pod(p, d):
    """Printed on its back. Coordinates: x, v (up in use), w (towards the screen)."""
    wp, hp, dp, wi, lb = d["wp"], d["hp"], d["dp"], d["wi"], d["lbox"]
    s = box(-wp / 2, wp / 2, 0, hp, 0, dp).edges("|Z").fillet(2.5)
    s = s.cut(box(-wi / 2, wi / 2, PFL, hp - 3, BACK, dp + 1))
    for sx in (-1, 1):
        x = sx * (lb - 0.8)
        s = s.union(box(x - 0.8, x + 0.8, PFL - 1, d["shelf"], BACK - 1, dp))   # light box sides
        e = sorted((sx * (p["device_width_mm"] / 2 - 4), sx * (wi / 2 + 1)))
        s = s.union(box(e[0], e[1], d["vd"] - 2, d["vd"], BACK - 1, dp))        # board ledges
        for v in (d["vd"] + 4, d["vd"] + p["device_height_mm"] - 4):            # push board to gasket
            c = sx * (p["device_width_mm"] / 2 - 4)
            s = s.union(box(c - 3, c + 3, v - 3, v + 3, BACK - 1, dp - p["device_depth_mm"]))
    s = s.union(box(-lb, lb, d["shelf"] - 2, d["shelf"], BACK - 1, dp))
    s = s.cut(cq.Workplane("XZ", origin=(0, d["shelf"] + 1, 0)).center(0, LED_W).circle(LED_D / 2).extrude(4))
    # drawer for the diffuser, open at the front so the gasket closes it
    s = s.cut(box(-PLATE_W / 2 - 0.2, PLATE_W / 2 + 0.2, 1.6, 1.6 + PLATE_T + 0.4, 2.8, dp + 1))
    s = s.cut(box(-PLATE_W / 2 + 2, PLATE_W / 2 - 2, -1, PFL + 0.1, 5.0, dp - 2.5))
    # cable opening, and downward breathing holes for the air sensor
    plug = stadium(d["plug_l"] + 0.3, d["plug_w"] + 0.3, PFL + 2).rotate((0, 0, 0), (1, 0, 0), -90)
    s = s.cut(plug.translate((d["xp"], -1, BACK + 10)))
    vents = [(-d["xp"] + a, BACK + b) for a, b in ((-2.5, 5), (2.5, 5), (0, 10), (-2.5, 15), (2.5, 15))]
    s = s.cut(cq.Workplane("XZ", origin=(0, PFL + 1, 0)).pushPoints(vents).circle(1.1).extrude(PFL + 2))
    pts = [(a * d["sx"], v) for a in (-1, 1) for v in (7.0, hp - 7.0)]
    return s.cut(cq.Workplane("XY", origin=(0, 0, dp - 8)).pushPoints(pts)
                 .circle(p["insert_hole_mm"] / 2).extrude(9))


def pod_gasket(p, d):
    """One TPU sheet, two seals: a bead round the pod's rim and a bead round the screen."""
    wp, hp, wi = d["wp"], d["hp"], d["wi"]
    a = SCREEN / 2 + 1.5
    s = box(-wp / 2, wp / 2, 0, hp, 0, GASKET).edges("|Z").fillet(2.5)

    def loop(x, v0, v1):
        return box(-x - 0.8, x + 0.8, v0 - 0.8, v1 + 0.8, GASKET - 0.2, GASKET + BEAD).cut(
            box(-x + 0.8, x - 0.8, v0 + 0.8, v1 - 0.8, 0, GASKET + 2))
    s = s.union(loop(wi / 2 + 1.6, 3.0, hp - 1.5))
    s = s.union(loop(a + 1.8, d["vs"] - a - 1.8, d["vs"] + a + 1.8))
    s = s.cut(box(-a, a, d["vs"] - a, d["vs"] + a, -1, 5))
    pts = [(q * d["sx"], v) for q in (-1, 1) for v in (7.0, hp - 7.0)]
    return s.cut(cq.Workplane("XY", origin=(0, 0, -1)).pushPoints(pts).circle(1.7).extrude(6))


def puddle_mask(shape):
    """The cut-out the light passes through: 16 x 10 mm at most, about 7x larger on the table."""
    w = cq.Workplane("XY")
    if shape == "round":
        return w.circle(4.9).extrude(5)
    if shape == "drops":
        s = w.center(-3.6, -1.0).circle(3.3).extrude(5)
        for x, y, r in ((2.6, 2.4, 2.0), (4.3, -2.6, 1.5), (-0.2, 3.8, 0.9), (7.0, 0.9, 0.9)):
            s = s.union(cq.Workplane("XY").center(x, y).circle(r).extrude(5))
        return s
    if shape == "stream":
        up, dn = [], []
        for i in range(25):
            x = -7.8 + 15.6 * i / 24
            y = 2.9 * math.sin(x * 0.62)
            t = 1.3 + 0.5 * i / 24
            up.append((x, y + t))
            dn.append((x, y - t))
        return w.polyline(up + dn[::-1]).close().extrude(5)
    pts = []                                   # soft-edged spill, drawn as short flats for a clean mesh
    for i in range(40):
        a = 2 * math.pi * i / 40
        f = 1 + 0.10 * math.cos(3 * a + 0.6) + 0.06 * math.cos(5 * a - 1.0)
        pts.append((6.9 * f * math.cos(a), 4.1 * f * math.sin(a)))
    return w.polyline(pts).close().extrude(5)


def light_diffuser(p, d):
    """1.0 mm clear skin first, then a filament change to an opaque colour for the mask."""
    length = d["dp"] - 3.2
    s = box(-PLATE_W / 2, PLATE_W / 2, 0, length, 0, PLATE_T)
    return s.cut(puddle_mask(p["puddle_shape"]).translate((0, AP_W - 3.0, SKIN)))


def cable_plug(p, d):
    """Split TPU plug, printed flange down. Slits let it wrap round cables that already have plugs on."""
    w, l, ud = d["plug_w"], d["plug_l"], p["usb_cable_diameter_mm"]
    s = stadium(l + 3, w + 3, FLANGE).union(stadium(l, w, FLANGE + PFL - 0.3))
    sd = 3.4                                   # [estimated] bundle of four JST-PH wires
    pitch = (ud + sd) / 2 + 1.7
    for y, dia in ((-pitch / 2 - (sd - ud) / 4, ud), (pitch / 2 - (sd - ud) / 4, sd)):
        s = s.cut(cq.Workplane("XY").center(0, y).circle(dia / 2).extrude(20))
        s = s.cut(box(0, 20, y - 0.25, y + 0.25, -1, 20))
    return s


HELPERS = {"outer_planter": outer_planter, "inner_liner": inner_liner, "electronics_pod": electronics_pod,
           "pod_gasket": pod_gasket, "cable_plug": cable_plug, "light_diffuser": light_diffuser}


def raw(p):
    key = tuple(sorted(p.items()))
    if key not in _cache:
        d = dims(p)
        check_pod_height(d)
        _cache[key] = (d, {n: f(p, d) for n, f in HELPERS.items()})
    return _cache[key]


def parts(p):
    out = {}
    for n, s in raw(p)[1].items():
        b = s.val().BoundingBox()
        # every helper already starts at exactly z = 0, so only centre it on the bed
        out[n] = s.translate((-(b.xmin + b.xmax) / 2, -(b.ymin + b.ymax) / 2, 0))
    return out


def build(p):
    ps = parts(p)
    rows = (("outer_planter", "inner_liner"), ("electronics_pod", "pod_gasket", "light_diffuser", "cable_plug"))
    placed, y = [], 0.0
    for row in rows:
        bbs = [ps[n].val().BoundingBox() for n in row]
        depth, x = max(b.ylen for b in bbs), -(sum(b.xlen for b in bbs) + 8 * (len(row) - 1)) / 2
        for n, b in zip(row, bbs):
            placed.append(ps[n].translate((x + b.xlen / 2, y - depth / 2, 0)).val())
            x += b.xlen + 8
        y -= depth + 8
    return cq.Workplane(obj=cq.Compound.makeCompound(placed)).translate((0, -y / 2, 0))


def assembled(p):
    d, s = raw(p)
    yb, pb = -d["ropen"], d["pb"]

    def stand(part, w):                        # pod coordinates to standing in the brow
        return part.rotate((0, 0, 0), (1, 0, 0), 90).translate((0, yb - w, pb))
    return {
        "outer_planter": s["outer_planter"],
        "inner_liner": s["inner_liner"].translate((0, 0, d["zl"])),
        "electronics_pod": stand(s["electronics_pod"], 0.05),
        "pod_gasket": stand(s["pod_gasket"], d["dp"] + 0.1),
        "cable_plug": s["cable_plug"].translate((d["xp"], yb - BACK - 10.05, pb - FLANGE - 0.05)),
        "light_diffuser": s["light_diffuser"].rotate((0, 0, 0), (0, 0, 1), 180).translate(
            (0, yb - 3.05, pb + 1.8)),
    }
