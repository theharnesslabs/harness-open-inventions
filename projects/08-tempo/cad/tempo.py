# Tempo: Tempo Low Tide timer parts
# Designed by Tinker AI (Harness Labs). Run 2027-01-01-engineer-81baa6.
# SPDX-FileCopyrightText: 2027 Harness Labs
# SPDX-License-Identifier: CERN-OHL-P-2.0
# Tempo "Low Tide": a focus timer whose glow sinks down the wall. Remixed from Orbit "Shoreline".
# SPDX-License-Identifier: CERN-OHL-P-2.0 (proposed)
import cadquery as cq
import math

# Angles seen from above: 0 = right, 90 = back (cables), 180 = left, 270 = front.
# Tags on dimensions: [cited] published, [estimated] my choice or a guess to measure. Nothing here is measured.

PARAMS = {
    "diffuser_mm": {"value": 1.2, "min": 0.8, "max": 1.6, "step": 0.1, "unit": "mm", "label": "Diffuser middle thickness", "group": "Style",
        "description": "Wall thickness halfway up. The foot of the wall is 0.4 thinner and the top 0.4 thicker, held within 0.8-1.6."},
    "ring_outer_diameter_mm": {"value": 66.0, "min": 44.0, "max": 68.0, "step": 0.1, "unit": "mm", "label": "LED ring outer diameter", "group": "Fit",
        "description": "UNCONFIRMED: no ring is chosen yet and 66 is a placeholder. Measure across the outside of your ring's circuit board."},
    "mark_height_mm": {"value": 1.0, "min": 0.4, "max": 2.0, "step": 0.1, "unit": "mm", "label": "Tide mark height", "group": "Style",
        "description": "How far the tide lines stand up from the staff that carries them."},
    "base_style": {"value": "plain", "choices": ["plain", "ribbed"], "unit": "", "label": "Base style", "group": "Style",
        "description": "Plain leaves the glowing wall bare. Ribbed surrounds it with slim reeds that also protect it."},
    "overall_height_mm": {"value": 60.0, "min": 56.0, "max": 85.0, "step": 1.0, "unit": "mm", "label": "Overall height", "group": "Size",
        "description": "Desk to glass, with Orbit's foot ring fitted. It grows by itself if the parts inside need more room."},
    "case_diameter_mm": {"value": 66.0, "min": 64.0, "max": 70.0, "step": 0.1, "unit": "mm", "label": "Case diameter", "group": "Fit",
        "description": "UNCONFIRMED: 66 is a published figure. Measure the widest part of the dial, including the turning ring."},
    "case_height_mm": {"value": 22.0, "min": 18.0, "max": 26.0, "step": 0.1, "unit": "mm", "label": "Case height", "group": "Fit",
        "description": "UNCONFIRMED: 22 is a published figure. Measure from the underside to the glass."},
    "turning_ring_height_mm": {"value": 15.0, "min": 8.0, "max": 19.0, "step": 0.1, "unit": "mm", "label": "Turning part height", "group": "Fit",
        "description": "UNCONFIRMED: my estimate. Measure from the glass down to the lowest edge that turns; the rim stays below it."},
    "ring_clearance_mm": {"value": 0.4, "min": 0.2, "max": 1.0, "step": 0.05, "unit": "mm", "label": "Ring clearance", "group": "Fit",
        "description": "Gap per side around the case. The gap under the turning part is twice this."},
    "weight_pocket_diameter_mm": {"value": 60.0, "min": 40.0, "max": 62.0, "step": 0.5, "unit": "mm", "label": "Weight pocket diameter", "group": "Size",
        "description": "Size of the pocket itself; use steel about 1 mm smaller. Held 4 mm under the LED ring size so the ring has a shelf."},
    "weight_thickness_mm": {"value": 5.0, "min": 3.0, "max": 10.0, "step": 0.5, "unit": "mm", "label": "Steel thickness", "group": "Size",
        "description": "UNCONFIRMED: no disc is chosen yet. Measure your disc or washer stack."},
    "outer_diameter_mm": {"value": 82.0, "min": 80.0, "max": 96.0, "step": 1.0, "unit": "mm", "label": "Collar diameter", "group": "Size",
        "description": "Width of the collar, as on Orbit. The foot is 8 mm wider."},
    "rim_landmarks": {"value": "calm_waves", "choices": ["calm_waves", "sharp_peaks", "custom"], "unit": "", "label": "Rim landmarks", "group": "Style",
        "description": "Soft hills, crisp peaks, or your own layout from the next setting."},
    "custom_landmarks": {"value": "270:twin, 0:hill, 180:dip", "unit": "", "label": "Custom landmarks", "group": "Style",
        "description": "Used with custom. List angle:shape pairs; shapes are hill, twin and dip. 0 is right, 270 is front."},
    "landmark_height_mm": {"value": 3.0, "min": 1.0, "max": 5.0, "step": 0.1, "unit": "mm", "label": "Landmark height", "group": "Style",
        "description": "Height of the hills. Limited automatically so they stay below the turning part."},
    "usb_port_position": {"value": "side", "choices": ["side", "underside"], "unit": "", "label": "USB-C port position", "group": "Fit",
        "description": "UNCONFIRMED: check whether the port is on the case's side or underside. Underside adds a cable tunnel to the collar."},
    "usb_opening_width_mm": {"value": 14.0, "min": 10.0, "max": 20.0, "step": 0.5, "unit": "mm", "label": "Cable opening width", "group": "Fit",
        "description": "UNCONFIRMED: my estimate. Measure the widest part of your right-angle plug and add 1 mm."},
}

# Orbit settings that Tempo doesn't offer; the shared collar code still reads them.
ORBIT_FIXED = {"tilt_deg": 0.0, "insert_hole_diameter_mm": 4.0, "insert_hole_depth_mm": 6.0}

# ---- shared with Orbit, unchanged ----
COLLAR_FLOOR = 2.6     # [estimated] collar plate; takes an M3 countersunk head
TUNNEL_H = 9.0         # [estimated] room for a right-angle plug under the case
PAD_D, PAD_T = 44.0, 0.8   # [estimated] recess for a foam-tape pad that holds the case
SCREW_ANGLES = (35, 145, 215, 325)   # kept between the landmarks
SCREW_HOLE_R = 1.65    # M3 clearance, 3.3 mm hole
HEAD_R = 3.3           # [estimated] room around a 6 mm countersunk head
STEEL_GAP = 0.3        # [estimated]
MIN_SKIN = 1.6         # [estimated] thinnest solid floor under the steel
GROOVE_D = 1.8         # [estimated] foot groove depth
GROOVE_ROOF = 1.2      # thinnest plastic over the groove
GROOVE_W = 5.0         # [estimated] groove width at its mouth
UNDERCUT = 0.5         # groove is this much wider per side at its roof, so the TPU snaps in
LIP = 0.6              # [estimated] straight part of the groove mouth
GROOVE_SINK = 0.25     # Tempo's groove is Orbit's profile set this much deeper, so its lip is 0.85 thick, not 0.6
FOOT_PROUD = 1.0 - GROOVE_SINK   # [estimated] Orbit's foot ring then stands this far below the base
SEAM = 0.05            # gap drawn between the two screwed faces

# ---- new for Tempo ----
WALL_MIN, WALL_MAX = 0.8, 1.6   # brief: every part of the glowing wall stays in this range
STEP = 0.4             # [estimated] how much the wall thins below and thickens above its middle
RING_GAP = 0.4         # [estimated] gap per side around the LED ring
STEEL_AIR = 1.5        # [estimated] air between the steel and the ring's circuit board; add tape as well
LED_TOP = 3.0          # [estimated] board plus LED height; the beach hides the LEDs up to here
KERB = 1.2             # [estimated] lip that centres the LED ring
CABLE_W, CABLE_H = 10.0, 4.6   # [estimated] back exit for two cables of about 4 mm
POST_GAP, HEAD_GAP = 0.7, 0.5   # [estimated] gaps from the slim post and its wide head to the glowing wall
WALL_GAP = 0.3         # [estimated] gap per side between the glowing wall and the base
FOOT_EXTRA = 4.0       # [estimated] foot spreads this far past the collar: 82 + 8 = 90 mm
LIP_W = 2.3            # top of the beach, outside the wall
POST_W, HEAD_W = 4.5, 9.4   # [estimated] slim post for less shadow, wide head to hold the nut
HEAD_H = 8.5           # [estimated] height of the wide head
TRIM = 0.45            # post corners are cut back this far, so there's no sharp edge thinner than the nozzle can draw
NUT_W, NUT_H = 5.8, 2.8     # [estimated] slot for an M3 hex nut, nominally 5.5 wide and 2.4 thick
NUT_ROOF = 3.6         # plastic the nut pulls up against; suits an M3x10 countersunk screw
FLANGE_IN, FLANGE_T = 3.2, 1.6   # [estimated] inner rim the collar traps; it also stops stray light
REED_W, REED_T = 2.4, 2.0   # [estimated] reed width and depth
STAFF_W, STAFF_T = 12.0, 1.6    # [estimated] widest tide line, and staff thickness

_cache = {}


def dims(p):
    """Orbit's derived sizes, unchanged, so the collar comes out the same."""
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
    d["cable_y"] = max(d["pocket_r"] + 2.0, d["bore"] - 0.8)
    d["g_out"] = d["R"] - 3.5          # groove mouth, outer radius
    d["g_in"] = d["g_out"] - GROOVE_W
    return d


def landmark_list(p):
    """(angle, shape) pairs; the firmware's touch zones use the same angles."""
    default = [(270.0, "twin"), (0.0, "hill"), (180.0, "dip")]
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
    """Orbit's collar, unchanged."""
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


def foot_groove(d):
    """Orbit's snap groove, set slightly deeper, so Orbit's tpu_ring fits Tempo too."""
    lip, top = LIP + GROOVE_SINK, GROOVE_D + GROOVE_SINK
    gi, go, u, z1 = d["g_in"], d["g_out"], UNDERCUT, top - 0.5
    return spin([(gi, -1), (go, -1), (go, lip), (go + u, z1), (go + u, top),
                 (gi - u, top), (gi - u, z1), (gi, lip)])


# ---------------- Tempo ----------------

def tide_dims(p):
    """Tempo's own sizes, stacked upwards from the desk and outwards from the LED ring."""
    d = dims(p)
    ring_r = p["ring_outer_diameter_mm"] / 2.0 + RING_GAP
    d["recess"] = ring_r
    d["steel_r"] = min(d["pocket_r"], ring_r - RING_GAP - 2.0)
    d["ledge"] = max(MIN_SKIN + p["weight_thickness_mm"] + STEEL_AIR, GROOVE_D + GROOVE_SINK + GROOVE_ROOF + CABLE_H + 0.2)
    d["beach"] = d["ledge"] + LED_TOP          # where the visible glow starts
    d["deck"] = max(p["overall_height_mm"] - FOOT_PROUD - p["case_height_mm"] - d["seat"], d["beach"] + 20.0)
    d["zb"], d["zt"] = d["ledge"] + 0.1, d["deck"] - 0.2   # bottom and top of the glowing wall
    d["face"] = max(ring_r + 0.15, d["screw_r"] - 3.5)     # inner face of the posts: the ring drops straight past
    # the waist hugs the LEDs; the flare then carries the wall away from them, so light falls off with height
    d["waist"] = d["face"] + 2.3 + POST_GAP
    d["brim"] = max(d["screw_r"] + 6.2, d["R"] - 1.0, d["waist"] + 2.0)
    slope = (d["brim"] - d["waist"]) / (d["zt"] - d["zb"])
    d["slope"] = slope
    d["sec"] = math.sqrt(1.0 + slope * slope)
    m = p["diffuser_mm"]
    d["tide"] = [max(WALL_MIN, min(WALL_MAX, m + k * STEP)) for k in (-1, 0, 1)]   # bottom, middle, top
    d["zm"] = (d["zb"] + d["zt"]) / 2.0
    d["sock_out"] = wall_out(d, d["beach"]) + WALL_GAP
    d["foot_r"] = max(d["R"] + FOOT_EXTRA, d["sock_out"] + LIP_W + 3.0)
    return d


def wall_in(d, z):
    return d["waist"] + d["slope"] * (z - d["zb"])


def wall_out(d, z):
    """Outside of the glowing wall: thin at low tide, thick at high tide."""
    lo, mid, hi = d["tide"]
    f = (z - d["zb"]) / (d["zt"] - d["zb"])
    t = lo + (mid - lo) * 2 * f if f < 0.5 else mid + (hi - mid) * (2 * f - 1)
    return wall_in(d, z) + t * d["sec"]


def turn(shape, deg):
    return shape.rotate(cq.Vector(0, 0, 0), cq.Vector(0, 0, 1), deg)


def beach_foot(p, d):
    """Weighted foot: steel pocket, LED shelf, and a beach that rises to the glowing wall."""
    F, zt = d["foot_r"], d["beach"]
    lip = d["sock_out"] + LIP_W
    sock_in = d["waist"] - WALL_GAP
    mid = ((F + lip) / 2 - 0.9, (3.0 + zt) / 2 - 0.6)
    foot = (cq.Workplane("XZ").moveTo(0, 0).lineTo(F - 0.6, 0).lineTo(F, 0.6).lineTo(F, 3.0)
            .threePointArc(mid, (lip, zt)).lineTo(d["sock_out"], zt).lineTo(d["sock_out"], d["ledge"])
            .lineTo(sock_in, d["ledge"]).lineTo(sock_in, d["ledge"] + KERB).lineTo(d["recess"], d["ledge"] + KERB)
            .lineTo(d["recess"], d["ledge"]).lineTo(d["steel_r"], d["ledge"]).lineTo(d["steel_r"], MIN_SKIN)
            .lineTo(0, MIN_SKIN).close().revolve(360, (0, 0, 0), (0, 1, 0)))
    return foot.val()


def trimmed_box(x0, x1, b, deg):
    """Corners of a post's cross-section. Each corner gets a small flat that lines up with X or Y once the post is turned by deg."""
    box = [(x0, -b), (x1, -b), (x1, b), (x0, b)]
    out = []
    for i, (cx, cy) in enumerate(box):
        legs = []
        for ox, oy in (box[i - 1], box[(i + 1) % 4]):
            n = math.hypot(ox - cx, oy - cy)
            legs.append(((ox - cx) / n, (oy - cy) / n))
        for k in range(4):
            nx, ny = polar(1.0, 90.0 * k - deg)
            dots = [u * nx + v * ny for u, v in legs]
            if max(dots) < 0:
                out += [(cx - u * TRIM / t, cy - v * TRIM / t) for (u, v), t in zip(legs, dots)]
    return out


def stacked(rings):
    """Flat-sided solid through matching outlines, given as (z, points) from the bottom up."""
    R = [[cq.Vector(x, y, z) for x, y in pts] for z, pts in rings]
    loops = [R[0][::-1], R[-1]]
    for lo, hi in zip(R, R[1:]):
        n = len(lo)
        loops += [[lo[i], lo[(i + 1) % n], hi[(i + 1) % n], hi[i]] for i in range(n)]
    faces = [cq.Face.makeFromWires(cq.Wire.makePolygon(pts, close=True)) for pts in loops]
    return cq.Solid.makeSolid(cq.Shell.makeShell(faces))


def mooring_posts(d):
    """Four posts carry the collar, so the thin wall carries nothing. Nuts slide in from the middle."""
    one, two = mooring_post(d, SCREW_ANGLES[0]), mooring_post(d, SCREW_ANGLES[1])
    return [turn(one, SCREW_ANGLES[0]), turn(two, SCREW_ANGLES[1]), turn(one, SCREW_ANGLES[2]), turn(two, SCREW_ANGLES[3])]


def mooring_post(d, deg):
    """One post, drawn along X and shaped for the angle it will be turned to."""
    deck, zb = d["deck"], d["ledge"] + 0.4
    zh, g = deck - HEAD_H, (HEAD_W - POST_W) / 2
    a, b = POST_W / 2, HEAD_W / 2

    def ring(z, half, gap):
        reach = math.sqrt((wall_in(d, z) - gap) ** 2 - half ** 2)   # the corners stay clear of the round wall
        return (z, trimmed_box(d["face"], reach, half, deg))

    post = stacked([ring(zb, a, POST_GAP), ring(zh - g, a, POST_GAP), ring(zh, b, HEAD_GAP), ring(deck, b, HEAD_GAP)])
    s, zn = d["screw_r"], deck - NUT_ROOF - NUT_H
    cuts = [cq.Solid.makeCylinder(SCREW_HOLE_R, HEAD_H, cq.Vector(s, 0, deck - 8.0)),
            cq.Workplane("XY").box(10, 2 * SCREW_HOLE_R, HEAD_H, centered=(False, True, False)).translate((s - 10, 0, deck - 8.0)).val(),
            cq.Workplane("XY").polygon(6, NUT_W / math.cos(math.pi / 6)).extrude(NUT_H).translate((s, 0, zn)).val(),
            cq.Workplane("XY").box(10, NUT_W, NUT_H, centered=(False, True, False)).translate((s - 10, 0, zn)).val()]
    return post.cut(*cuts)


def reeds(d):
    """Ribbed style: slim uprights outside the wall that split the glow, tied by a hoop at the top."""
    def skin(z, out):
        return (wall_out(d, z) + WALL_GAP + out, z)
    z0, zm, z1 = d["beach"] - 0.8, d["zm"], d["zt"]
    a, b = 0.15, REED_T - 0.15   # reeds sit just inside the hoop's faces, so no slivers stick out
    side = [(skin(d["beach"], a)[0], z0), skin(d["beach"], a), skin(zm, a), skin(z1 - 0.4, a), skin(z1 - 0.4, b), skin(zm, b), skin(d["beach"], b), (skin(d["beach"], b)[0], z0)]
    reed = cq.Workplane("XZ").workplane(offset=-REED_W / 2).polyline(side).close().extrude(REED_W).val()
    zh = z1 - 2.6
    hoop = spin([skin(zh, 0), skin(z1, 0), skin(z1, REED_T), skin(zh, REED_T)]).val()
    # one reed is left out at the front for the tide staff and one at the back for the cables
    return [hoop] + [turn(reed, i * 12.0 + 270.0) for i in range(30) if i not in (0, 15)]


def make_tall_base(p):
    d = tide_dims(p)
    extra = mooring_posts(d)
    if p["base_style"] == "ribbed":
        extra = extra + reeds(d)
    body = beach_foot(p, d).fuse(*extra)
    # cable exit under the glowing wall at the back; lay the cables in before the wall goes on
    floor = d["ledge"] - CABLE_H
    # past the wall its sides run radially, so the beach ends in square corners
    h, y0, y1, y2 = CABLE_W / 2, d["steel_r"] - 4, d["sock_out"], d["foot_r"] + 5
    exit_cut = (cq.Workplane("XY").workplane(offset=floor).polyline([(-h, y0), (h, y0), (h, y1), (h * y2 / y1, y2), (-h * y2 / y1, y2), (-h, y1)])
                .close().extrude(d["beach"] + 1 - floor).val())
    return cq.Workplane(obj=body.cut(foot_groove(d).val()).cut(exit_cut))


def make_diffuser(p):
    """The tide wall: one upright sleeve, thin at the foot and thick at the top."""
    d = tide_dims(p)
    zb, zm, zt = d["zb"], d["zm"], d["zt"]
    wall = spin([(wall_in(d, zb), zb), (wall_out(d, zb), zb), (wall_out(d, zm), zm), (wall_out(d, zt - 0.6), zt - 0.6),
                 (wall_out(d, zt) - 0.6, zt), (wall_in(d, zt), zt)]).val()
    # inner rim under the collar, with a 45 degree underside; its four gaps key onto the posts
    r0, z0 = d["brim"] - FLANGE_IN, zt - FLANGE_T
    r1 = d["brim"] + 0.2
    z1 = z0 - (wall_in(d, z0) - r0) - 0.3
    rim = spin([(r0, zt), (r0, z0), (wall_in(d, z1) + 0.2, z1), (r1, zt)]).val()
    gap = cq.Workplane("XY").box(40, HEAD_W + 2 * WALL_GAP, 20, centered=(False, True, True)).translate((20, 0, zt)).val()
    rim = rim.cut(*[turn(gap, a) for a in SCREW_ANGLES])
    return cq.Workplane(obj=wall.fuse(rim).translate(cq.Vector(0, 0, -zb)))


def staff_span(d):
    """Where the tide staff sits on the wall: start, end and lean angle."""
    z0, z1 = d["beach"] + 1.2, d["zt"] - 3.2
    lean = math.atan((wall_out(d, z1) - wall_out(d, z0)) / (z1 - z0))
    return z0, z1, lean


def wave_bar(width, y, height):
    """One tide line: a short wavy ridge."""
    n, half, run = int(4 * width), 1.1, width / 2 - 1.0   # the last 1 mm each side runs straight, so the ends are square
    period = 2 * run / max(1, round(2 * run / 5.0))
    xs = [-width / 2 + width * i / n for i in range(n + 1)]
    # clipped cosine: broad, flat crests print cleanly and feel smooth
    mid = [(x, y + 0.4 * max(-1.0, min(1.0, 1.6 * math.cos(2 * math.pi * max(-run, min(run, x)) / period)))) for x in xs]
    pts = [(x, v - half) for x, v in mid] + [(x, v + half) for x, v in reversed(mid)]
    return cq.Workplane("XY").polyline(pts).close().extrude(height).val()


def make_raised_marks(p):
    """A tide staff, printed flat. Four wavy lines get shorter as the tide goes out, so a fingertip can tell them apart."""
    d = tide_dims(p)
    z0, z1, lean = staff_span(d)
    length = (z1 - z0) / math.cos(lean)
    spine = cq.Workplane("XY").box(5.0, length, STAFF_T, centered=(True, False, False)).edges("|Z").fillet(1.0).val()
    top = STAFF_T + p["mark_height_mm"]
    bars = [wave_bar(w, 1.9 + k * (length - 3.8) / 3.0, top) for k, w in enumerate((6.0, 8.0, 10.0, STAFF_W))]
    return cq.Workplane(obj=spine.fuse(*bars))


def parts(p):
    q = dict(ORBIT_FIXED)
    q.update(p)
    rim = ("rim_landmarks", "custom_landmarks", "landmark_height_mm", "turning_ring_height_mm", "usb_opening_width_mm")
    # each maker with the settings it ignores, so changing one setting only redraws the parts it touches
    makers = {
        "collar": (make_collar, ("diffuser_mm", "ring_outer_diameter_mm", "mark_height_mm", "base_style", "overall_height_mm", "weight_thickness_mm")),
        "tall_base": (make_tall_base, rim + ("mark_height_mm",)),
        "diffuser": (make_diffuser, rim + ("mark_height_mm", "base_style")),
        "raised_marks": (make_raised_marks, rim + ("base_style",)),
    }
    out = {}
    for name, (make, ignored) in makers.items():
        key = (name,) + tuple(sorted((k, v) for k, v in q.items() if k not in ignored))
        if key not in _cache:
            _cache[key] = make(q)
        # hand out a fresh copy, so a viewer's mesh never sticks to the exact shape kept here
        out[name] = cq.Workplane(obj=_cache[key].val().copy())
    return out


def all_dims(p):
    q = dict(ORBIT_FIXED)
    q.update(p)
    return tide_dims(q)


def build(p):
    q, d = parts(p), all_dims(p)


    s = 2 * max(d["foot_r"], wall_out(d, d["zt"]) + WALL_GAP + REED_T) + 6.0
    y = s * 0.87
    placed = [q["tall_base"].translate((-s / 2, -y / 2, 0)), q["collar"].translate((s / 2, -y / 2, 0)),
              q["diffuser"].translate((0, y / 2, 0)), q["raised_marks"].translate((s / 2 + 12, y / 2, 0))]
    return cq.Workplane(obj=cq.Compound.makeCompound([w.val() for w in placed]))


def assembled(p):
    q, d = parts(p), all_dims(p)
    z0, z1, lean = staff_span(d)
    # the staff's flat back stands just off the round wall; glue fills the gap
    bulge = max(0.0, d["tide"][1] - (d["tide"][0] + d["tide"][2]) / 2) * d["sec"]
    staff = q["raised_marks"].rotate((0, 0, 0), (1, 0, 0), 90 + math.degrees(lean))
    return {
        "collar": q["collar"].translate((0, 0, d["deck"] + SEAM)),
        "tall_base": q["tall_base"],
        "diffuser": q["diffuser"].translate((0, 0, d["zb"])),
        "raised_marks": staff.translate((0, -(wall_out(d, z0) + bulge + 0.1), z0)),
    }
