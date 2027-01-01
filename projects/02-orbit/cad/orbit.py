# Orbit: Orbit Shoreline Weighted Dial
# Designed by Tinker AI (Harness Labs). Run 2027-01-01-engineer-dc3854.
# SPDX-License-Identifier: CERN-OHL-P-2.0 (proposed)
import cadquery as cq
import math

# ORBIT "Shoreline": a weighted dial you can read with your fingertips.
# Angles seen from above: 0 = right, 90 = back (cable), 180 = left, 270 = front.
# Tags on dimensions: [cited] published, [estimated] my choice or a guess to measure. Nothing here is measured.

PARAMS = {
    "case_diameter_mm": {"value": 66.0, "min": 60.0, "max": 72.0, "step": 0.1, "unit": "mm", "label": "Case diameter", "group": "Fit",
        "description": "UNCONFIRMED: 66 is a published figure. Measure the widest part of the dial, including the turning ring."},
    "case_height_mm": {"value": 22.0, "min": 18.0, "max": 26.0, "step": 0.1, "unit": "mm", "label": "Case height", "group": "Fit",
        "description": "UNCONFIRMED: 22 is a published figure. Measure from the underside to the glass."},
    "turning_ring_height_mm": {"value": 15.0, "min": 8.0, "max": 19.0, "step": 0.1, "unit": "mm", "label": "Turning part height", "group": "Fit",
        "description": "UNCONFIRMED: my estimate. Measure from the glass down to the lowest edge that turns; the rim stays below it."},
    "ring_clearance_mm": {"value": 0.4, "min": 0.2, "max": 1.0, "step": 0.05, "unit": "mm", "label": "Ring clearance", "group": "Fit",
        "description": "Gap per side around the case. The gap under the turning part is twice this."},
    "tilt_deg": {"value": 15.0, "min": 0.0, "max": 25.0, "step": 1.0, "unit": "deg", "label": "Tilt", "group": "Size",
        "description": "How far the dial leans towards you."},
    "weight_pocket_diameter_mm": {"value": 60.0, "min": 40.0, "max": 62.0, "step": 0.5, "unit": "mm", "label": "Weight pocket diameter", "group": "Size",
        "description": "Size of the pocket itself. Use steel about 1 mm smaller, or set 61 for a 60 mm disc."},
    "weight_thickness_mm": {"value": 5.0, "min": 3.0, "max": 10.0, "step": 0.5, "unit": "mm", "label": "Steel thickness", "group": "Size",
        "description": "UNCONFIRMED: no disc is chosen yet. Measure your disc or washer stack."},
    "outer_diameter_mm": {"value": 82.0, "min": 80.0, "max": 96.0, "step": 1.0, "unit": "mm", "label": "Outer diameter", "group": "Size",
        "description": "Width of the base and collar. It grows by itself if the case or screws need more room."},
    "base_style": {"value": "smooth", "choices": ["smooth", "fluted"], "unit": "", "label": "Base style", "group": "Style",
        "description": "Plain pebble sides or upright flutes."},
    "rim_landmarks": {"value": "calm_waves", "choices": ["calm_waves", "sharp_peaks", "custom"], "unit": "", "label": "Rim landmarks", "group": "Style",
        "description": "Soft hills, crisp peaks, or your own layout from the next setting."},
    "custom_landmarks": {"value": "270:twin, 0:hill, 180:dip", "unit": "", "label": "Custom landmarks", "group": "Style",
        "description": "Used with custom. List angle:shape pairs; shapes are hill, twin and dip. 0 is right, 270 is front."},
    "landmark_height_mm": {"value": 3.0, "min": 1.0, "max": 5.0, "step": 0.1, "unit": "mm", "label": "Landmark height", "group": "Style",
        "description": "Height of the hills. Limited automatically so they stay below the turning part."},
    "usb_port_position": {"value": "side", "choices": ["side", "underside"], "unit": "", "label": "USB-C port position", "group": "Fit",
        "description": "UNCONFIRMED: check whether the port is on the case's side or underside. Underside adds a cable tunnel and 9 mm of height."},
    "usb_opening_width_mm": {"value": 14.0, "min": 10.0, "max": 20.0, "step": 0.5, "unit": "mm", "label": "Cable opening width", "group": "Fit",
        "description": "UNCONFIRMED: my estimate. Measure the widest part of your right-angle plug and add 1 mm."},
    "insert_hole_diameter_mm": {"value": 4.0, "min": 3.6, "max": 5.0, "step": 0.1, "unit": "mm", "label": "Insert hole diameter", "group": "Fit",
        "description": "UNCONFIRMED: check the hole size on your M3 heat-set insert's datasheet."},
    "insert_hole_depth_mm": {"value": 6.0, "min": 5.5, "max": 8.0, "step": 0.5, "unit": "mm", "label": "Insert hole depth", "group": "Fit",
        "description": "UNCONFIRMED: check your insert's length. An M3x8 countersunk screw reaches 5.4 mm into this hole."},
}

COLLAR_FLOOR = 2.6     # [estimated] plate that traps the steel; takes an M3 countersunk head
TUNNEL_H = 9.0         # [estimated] room for a right-angle plug under the case
PAD_D, PAD_T = 44.0, 0.8   # [estimated] recess for a foam-tape pad that holds the case
SCREW_ANGLES = (35, 145, 215, 325)   # kept between the landmarks
SCREW_HOLE_R = 1.65    # M3 clearance, 3.3 mm hole
HEAD_R = 3.3           # [estimated] room around a 6 mm countersunk head
STEEL_GAP = 0.3        # [estimated] so the collar seats before it touches the steel
MIN_SKIN = 1.6         # [estimated] thinnest solid floor under the steel
GROOVE_D = 1.8         # [estimated] foot groove depth
GROOVE_ROOF = 1.2      # thinnest plastic over the groove
GROOVE_W = 5.0         # [estimated] groove width at its mouth
UNDERCUT = 0.5         # groove is this much wider per side at its roof, so the TPU snaps in
LIP = 0.6              # [estimated] straight part of the groove mouth, so the snap lip isn't a knife edge
RING_LAND = 0.55       # [estimated] straight edge of the ring's wide side
FOOT_PROUD = 1.0       # [estimated] foot stands this far below the base
FOOT_GAP = 0.15        # per-side gap in the groove
ROOF_GAP = 0.1         # gap above the ring in the groove
SEAM = 0.05            # gap drawn between the two screwed faces

_cache = {}


def dims(p):
    """Everything derived from the settings, in one place."""
    d = {}
    t = math.radians(p["tilt_deg"])
    s, c = math.sin(t), math.cos(t)
    rc = p["ring_clearance_mm"]
    d["bore"] = p["case_diameter_mm"] / 2.0 + rc
    d["pocket_r"] = p["weight_pocket_diameter_mm"] / 2.0
    d["ins_r"] = p["insert_hole_diameter_mm"] / 2.0
    d["screw_r"] = max(d["bore"] + 2.2, d["pocket_r"] + d["ins_r"] + 1.8)
    d["R"] = max(p["outer_diameter_mm"] / 2.0, d["screw_r"] + HEAD_R + 2.0)
    d["under"] = p["usb_port_position"] == "underside"
    d["seat"] = COLLAR_FLOOR + (TUNNEL_H if d["under"] else 0.0)   # case underside above collar base
    # room for a rim beside the still part of the case
    still = max(2.5, p["case_height_mm"] - p["turning_ring_height_mm"])
    room = max(0.5, still - 2.0 * rc)
    d["wave"] = min(0.3, 0.06 * room) if p["rim_landmarks"] == "calm_waves" else 0.0
    d["shore"] = min(4.5, 0.5 * room)
    d["hill"] = min(p["landmark_height_mm"], room - d["shore"] - d["wave"])
    d["dip"] = max(0.0, min(0.8 * p["landmark_height_mm"], d["shore"] - d["wave"] - 0.8))
    d["cup"] = d["seat"] + d["shore"] + d["hill"] + d["wave"] + 0.5   # blank height before the rim is cut
    # deck height at the centre: the tightest of four needs wins
    depth = p["weight_thickness_mm"] + STEEL_GAP
    hole = p["insert_hole_depth_mm"]
    front_screw = d["screw_r"] * math.sin(math.radians(35))
    R = d["R"]
    d["deck"] = max(
        MIN_SKIN + d["pocket_r"] * s + depth * c,
        GROOVE_D + GROOVE_ROOF + (front_screw + d["ins_r"]) * s + hole * c,
        GROOVE_D + GROOVE_ROOF + (R - 3.0) * s / c,
        R * s + 3.2)
    d["depth"] = depth
    d["cable_y"] = max(d["pocket_r"] + 2.0, d["bore"] - 0.8)
    d["cable_d"] = max(1.0, min(6.0, (d["deck"] + d["cable_y"] * s - GROOVE_D - 1.4) / c))
    d["g_out"] = R - 3.5          # groove mouth, outer radius
    d["g_in"] = d["g_out"] - GROOVE_W
    return d


def landmark_list(p):
    """(angle, shape) pairs; the firmware's touch zones use the same angles."""
    default = [(270.0, "twin"), (0.0, "hill"), (180.0, "dip")]   # play, next, previous
    if p["rim_landmarks"] != "custom":
        return default
    found = []
    for item in str(p["custom_landmarks"]).split(","):
        bits = item.split(":")
        try:
            angle = float(bits[0]) % 360.0
            shape = bits[1].strip().lower()
        except (ValueError, IndexError):
            continue
        if shape in ("hill", "twin", "dip"):
            found.append((angle, shape))
    return found or default


def shoreline_height(a, p, d, marks):
    """Rim height above the case seat at angle a, in degrees."""
    sharp = p["rim_landmarks"] == "sharp_peaks"

    def bump(x, w):
        x = abs((x + 180.0) % 360.0 - 180.0)
        if x >= w:
            return 0.0
        return (1.0 - x / w) if sharp else 0.5 * (1.0 + math.cos(math.pi * x / w))

    up = down = 0.0
    for angle, shape in marks:
        x = a - angle
        if shape == "hill":
            up = max(up, bump(x, 10.0 if sharp else 17.0))
        elif shape == "twin":
            w = 8.0 if sharp else 10.0
            up = max(up, bump(x - 9.0, w), bump(x + 9.0, w))
        else:
            down = max(down, bump(x, 11.0 if sharp else 18.0))
    return d["shore"] + d["wave"] * math.cos(math.radians(8 * a)) + d["hill"] * up - d["dip"] * down


def sky_cutter(p, d):
    """Solid above the shoreline. Cutting it away leaves the rounded, wavy rim.
    Built in 16 sectors with matched tangents: short edges keep the kernel's volume accurate."""
    R, rb = d["R"], d["bore"]
    marks = landmark_list(p)
    count, per = 80, 5
    hs = [(math.radians(i * 4.5), d["seat"] + shoreline_height(i * 4.5, p, d, marks)) for i in range(count)]
    top = d["cup"] + 2.0
    # (radius, drop below the crest); None = flat top of the cutter
    prof = [(R + 1.0, 3.6), (R - 0.8, 0.7), (R - 2.4, 0.0), (rb - 1.0, 0.0), (rb - 1.0, None), (R + 1.0, None)]
    curves = []
    for r, drop in prof:
        pts = [cq.Vector(r * math.cos(t), r * math.sin(t), top if drop is None else h - drop) for t, h in hs]
        tan = [(pts[(i + 1) % count] - pts[i - 1]) * 0.5 for i in range(count)]
        arcs = []
        for k in range(0, count, per):
            run = [pts[(k + j) % count] for j in range(per + 1)]
            arcs.append(cq.Edge.makeSpline(run, tangents=[tan[k], tan[(k + per) % count]],
                                           parameters=[float(j) for j in range(per + 1)], scale=False))
        curves.append(arcs)
    n = len(curves)
    faces = [cq.Face.makeRuledSurface(curves[i][k], curves[(i + 1) % n][k]) for i in range(n) for k in range(count // per)]
    return cq.Solid.makeSolid(cq.Shell.makeShell(faces))


def polar(r, deg):
    return (r * math.cos(math.radians(deg)), r * math.sin(math.radians(deg)))


def spin(points):
    """Solid of revolution about Z from (radius, z) points."""
    return cq.Workplane("XZ").polyline(points).close().revolve(360, (0, 0, 0), (0, 1, 0))


def harbour_outline(p, d):
    """Cable opening at the back. It flares outwards so its outer corners are square, not sharp."""
    x, y, run = p["usb_opening_width_mm"] / 2.0, d["cable_y"], 18.0
    far = x * (1.0 + 1.1 * run / y)
    return [(-x, y), (x, y), (far, y + run), (-far, y + run)]


def make_collar(p):
    d = dims(p)
    R, seat, rb, cup_h = d["R"], d["seat"], d["bore"], d["cup"]
    # cup with a foam-tape recess in its floor
    cup = spin([(0, 0), (R - 0.5, 0), (R, 0.5), (R, cup_h), (rb, cup_h), (rb, seat),
                (PAD_D / 2, seat), (PAD_D / 2, seat - PAD_T), (0, seat - PAD_T)])
    body = cup.val().cut(sky_cutter(p, d))
    # screw coves with countersinks; the seated case overlaps the heads, so they can't work out
    tool = spin([(0, -1), (SCREW_HOLE_R, -1), (SCREW_HOLE_R, COLLAR_FLOOR - 1.65), (HEAD_R, COLLAR_FLOOR),
                 (HEAD_R, seat + 12), (0, seat + 12)]).val()
    # opens each cove squarely to the bore, so no thin cusps are left
    gate = cq.Workplane("XY").box(5, 2 * HEAD_R, 12, centered=(False, True, False)).translate((d["screw_r"] - 5, 0, seat)).val()
    tools = []
    for a in SCREW_ANGLES:
        tools.append(tool.translate(cq.Vector(*polar(d["screw_r"], a), 0)))
        tools.append(gate.rotate(cq.Vector(0, 0, 0), cq.Vector(0, 0, 1), a))
    # harbour mouth: cable gap at the back
    tools.append(cq.Workplane("XY").workplane(offset=-2).polyline(harbour_outline(p, d)).close().extrude(seat + 20).val())
    if d["under"]:
        w = p["usb_opening_width_mm"]
        tools.append(cq.Workplane("XY").box(w, d["cable_y"] + 13, seat + 10, centered=(True, False, False)).translate((0, -12, 1.6)).val())
    return cq.Workplane(obj=body.cut(*tools))


def deck_plane(p, d, offset=0.0):
    """The tilted face the collar screws down to."""
    t = math.radians(p["tilt_deg"])
    n = (0, -math.sin(t), math.cos(t))
    return cq.Plane(origin=(0, n[1] * offset, d["deck"] + n[2] * offset), xDir=(1, 0, 0), normal=n)


def make_tilted_base(p):
    d = dims(p)
    R = d["R"]

    def hoop(plane, r):
        return cq.Workplane(plane).circle(r).wires().val()

    flat = [cq.Plane(origin=(0, 0, z), xDir=(1, 0, 0), normal=(0, 0, 1)) for z in (0.0, 0.6)]
    wires = [hoop(flat[0], R - 0.6), hoop(flat[1], R), hoop(deck_plane(p, d, -0.6), R), hoop(deck_plane(p, d), R - 0.5)]
    body = cq.Solid.makeLoft(wires, True)
    top = cq.Workplane(deck_plane(p, d))
    # steel pocket: open at the top, solid floor below
    tools = [top.circle(d["pocket_r"]).extrude(-d["depth"]).val()]
    for a in SCREW_ANGLES:
        x, y = polar(d["screw_r"], a)
        tools.append(top.center(x, y).circle(d["ins_r"]).extrude(-p["insert_hole_depth_mm"]).val())
    # space for the plug and cable bend at the back
    tools.append(top.polyline(harbour_outline(p, d)).close().extrude(-d["cable_d"]).val())
    tools.append(foot_groove(d).val())
    if p["base_style"] == "fluted":
        # the first flute sits on the loft's seam and removes it
        for i in range(36):
            x, y = polar(R + 1.9, i * 10.0)
            tools.append(cq.Solid.makeCylinder(3.1, d["deck"] + R, cq.Vector(x, y, -1)))
    return cq.Workplane(obj=body.cut(*tools))


def foot_groove(d):
    """Groove that is wider inside than at its mouth."""
    gi, go, u, z1 = d["g_in"], d["g_out"], UNDERCUT, GROOVE_D - 0.5
    return spin([(gi, -1), (go, -1), (go, LIP), (go + u, z1), (go + u, GROOVE_D),
                 (gi - u, GROOVE_D), (gi - u, z1), (gi, LIP)])


def make_tpu_ring(p):
    """Prints wide side down; flips over to snap into the groove."""
    d = dims(p)
    gi, go = d["g_in"] + FOOT_GAP, d["g_out"] - FOOT_GAP
    neck = GROOVE_D - ROOF_GAP - LIP
    top = GROOVE_D - ROOF_GAP + FOOT_PROUD
    u = UNDERCUT - 0.04
    return spin([(gi - u, 0), (go + u, 0), (go + u, RING_LAND), (go, neck), (go, top - 0.3), (go - 0.3, top),
                 (gi + 0.3, top), (gi, top - 0.3), (gi, neck), (gi - u, RING_LAND)])


def parts(p):
    key = tuple(sorted(p.items()))
    if key not in _cache:
        _cache[key] = {"collar": make_collar(p), "tilted_base": make_tilted_base(p), "tpu_ring": make_tpu_ring(p)}
    return dict(_cache[key])


def build(p):
    q = parts(p)
    s = 2 * dims(p)["R"] + 8.0
    y = s * 0.87
    placed = [q["tilted_base"].translate((-s / 2, -y / 2, 0)), q["collar"].translate((s / 2, -y / 2, 0)),
              q["tpu_ring"].translate((0, y / 2, 0))]
    return cq.Workplane(obj=cq.Compound.makeCompound([w.val() for w in placed]))


def assembled(p):
    q, d = parts(p), dims(p)
    collar = q["collar"].translate((0, 0, SEAM)).rotate((0, 0, 0), (1, 0, 0), p["tilt_deg"])
    return {
        "collar": collar.translate((0, 0, d["deck"] + FOOT_PROUD)),
        "tilted_base": q["tilted_base"].translate((0, 0, FOOT_PROUD)),
        "tpu_ring": q["tpu_ring"].rotate((0, 0, 0), (1, 0, 0), 180).translate((0, 0, FOOT_PROUD + GROOVE_D - ROOF_GAP)),
    }
