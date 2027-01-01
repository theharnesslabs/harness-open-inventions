# ReFit: Fit Key Stepped Coupon
# Designed by Tinker AI (Harness Labs). Run 2027-01-01-engineer-180501.
# SPDX-License-Identifier: CERN-OHL-P-2.0 (proposed)
import cadquery as cq
import math

# ReFit "Fit Key": a small key that tries five fits in one print.
# The stepped edge IS the count: every step is one raised dot taller than the last.
# The bow (handle) shape tells you the feel: round = easy, hexagon = snug, square = firm.

PARAMS = {
    "template": {"value": "knob", "choices": ["knob", "clip", "cover"], "unit": "",
                 "label": "Part to replace", "group": "Style",
                 "description": "knob = shaft holes, clip = jaws, cover = tabs"},
    "fit_feel": {"value": "snug", "choices": ["easy", "snug", "firm"], "unit": "",
                 "label": "Fit feel", "group": "Style",
                 "description": "Easy tries one step looser (round handle), firm one step tighter (square handle)"},
    "clearance_mm": {"value": 0.3, "min": 0.0, "max": 0.8, "step": 0.05, "unit": "mm",
                     "label": "Middle clearance", "group": "Fit",
                     "description": "UNCONFIRMED: total clearance at the middle step; replace with the result from your own coupon"},
    "step_mm": {"value": 0.1, "min": 0.05, "max": 0.2, "step": 0.05, "unit": "mm",
                "label": "Change per dot", "group": "Fit",
                "description": "UNCONFIRMED: clearance added per dot; raise it if neighbouring steps feel the same"},
    "shaft_diameter_mm": {"value": 6.0, "min": 3.0, "max": 12.0, "step": 0.05, "unit": "mm",
                          "label": "Knob shaft diameter", "group": "Size",
                          "description": "UNCONFIRMED: measure across the round part of the shaft (knob only)"},
    "flat_mm": {"value": 4.5, "min": 1.5, "max": 12.0, "step": 0.05, "unit": "mm",
                "label": "Shaft size across the flat", "group": "Size",
                "description": "UNCONFIRMED: measure from the flat to the opposite side; enter the diameter if it is round (knob only)"},
    "gap_mm": {"value": 3.0, "min": 1.0, "max": 12.0, "step": 0.05, "unit": "mm",
               "label": "Clip gap", "group": "Size",
               "description": "UNCONFIRMED: measure the thickness of the panel or rail the clip grips (clip only)"},
    "tab_mm": {"value": 8.0, "min": 3.0, "max": 20.0, "step": 0.05, "unit": "mm",
               "label": "Cover tab slot width", "group": "Size",
               "description": "UNCONFIRMED: measure the width of the slot the cover tab enters (cover only)"},
    "tab_thick_mm": {"value": 1.6, "min": 1.2, "max": 3.0, "step": 0.1, "unit": "mm",
                     "label": "Cover tab thickness", "group": "Size",
                     "description": "UNCONFIRMED: measure the old tab thickness; the same on all five tabs (cover only)"},
    "thickness_mm": {"value": 5.0, "min": 4.0, "max": 8.0, "step": 0.5, "unit": "mm",
                     "label": "Key thickness", "group": "Print",
                     "description": "Thicker gives a truer feel of the grip but prints slower"},
}

# --- Fixed design values, all ESTIMATED (design choices, not measured) ---
STEPS = 5          # five is about the most dots you count quickly by touch
DOT_PITCH = 3.4    # dot spacing, also the height of each stair
DOT_R, DOT_TOP_R, DOT_H = 1.1, 0.7, 0.8
WALL = 4.0         # plastic between neighbouring holes
ARM = 5.0          # jaw arm width
JAW_REACH = 10.0   # how far a panel enters the jaw
TAB_REACH = 4.0    # how far a tab sticks out
LAND_W = 12.0      # neck is exactly 12 mm wide: caliper reference for as-printed error
LAND_L = 18.0      # free length of that neck
BOW_R = 14.0       # half-width of the handle
LEAD = 0.5         # lead-in on both faces, also clears first-layer squash
CORNER = 1.2       # rounding of upright corners
ENGRAVE = 0.6      # depth of the size number on the neck

_cache = {}


def clearances(p):
    """Total clearance for dots 1..5. 1 dot is always the tightest, never below zero."""
    shift = {"easy": 1, "snug": 0, "firm": -1}[p["fit_feel"]] * p["step_mm"]
    first = p["clearance_mm"] + shift - (STEPS - 1) / 2.0 * p["step_mm"]
    first = max(0.0, first)
    return [first + i * p["step_mm"] for i in range(STEPS)]


def nominal_size(p):
    """The one size this key was made for (MEASURE it on the real thing)."""
    return {"knob": p["shaft_diameter_mm"], "clip": p["gap_mm"], "cover": p["tab_mm"]}[p["template"]]


def poly(pts, h):
    return cq.Workplane("XY").polyline(pts).close().extrude(h)


def dot(x, y, t):
    """One raised, tapered dot sunk 0.2 mm into the top face so it fuses."""
    base = cq.Workplane("XY").circle(DOT_R).extrude(0.2)
    cone = cq.Workplane(obj=cq.Solid.makeCone(DOT_R, DOT_TOP_R, DOT_H, pnt=cq.Vector(0, 0, 0.2)))
    return base.union(cone).translate((x, y, t - 0.2))


def bow_profile(feel, r):
    w = cq.Workplane("XY")
    if feel == "easy":
        return w.circle(r)
    if feel == "snug":
        return w.polygon(6, 2 * r)
    return w.rect(1.8 * r, 1.8 * r)


def handle(p, x_end, yc):
    """Neck (caliper land) running left from x_end, then the feel-shaped bow.
    Returns the grip, its hanging hole and the size number to engrave."""
    t, feel, h = p["thickness_mm"], p["fit_feel"], LAND_W / 2
    reach = {"easy": math.sqrt(BOW_R ** 2 - h ** 2),
             "snug": BOW_R - h / math.sqrt(3), "firm": 0.9 * BOW_R}[feel]
    xb = x_end - LAND_L - reach
    bow = bow_profile(feel, BOW_R).extrude(t).translate((xb, yc, 0))
    neck = cq.Workplane("XY").box(x_end - xb + 1, LAND_W, t, centered=(False, True, False)).translate((xb, yc, 0))
    hole = bow_profile(feel, 5.0).extrude(t + 2).translate((xb, yc, -1))
    label = ("%.2f" % nominal_size(p)).rstrip("0").rstrip(".")
    size = min(7.0, 24.0 / len(label))
    number = (cq.Workplane("XY").text(label, size, ENGRAVE + 1, kind="bold")
              .translate((x_end - LAND_L / 2, yc, t - ENGRAVE)))
    return bow.union(neck), hole, number


def soften(body):
    """Round upright corners, then a small chamfer on both faces (no support needed)."""
    try:
        body = body.edges("|Z").fillet(CORNER)
    except Exception:
        pass
    try:
        body = body.faces("<Z or >Z").edges().chamfer(LEAD)
    except Exception:
        pass
    return body


def side_profile(edge, far, t):
    """Y-Z outline of a cutter wall at y = edge that opens by LEAD at both faces."""
    o = edge + LEAD + 1
    return [(far, -1), (o, -1), (edge, LEAD), (edge, t - LEAD), (o, t + 1), (far, t + 1)]


def shaft_hole(d, across, t):
    """D-shaped (or round) hole. d and across already include clearance."""
    r = d / 2
    o = r + LEAD + 1
    pin = (cq.Workplane("XZ").polyline([(0, -1), (o, -1), (r, LEAD), (r, t - LEAD), (o, t + 1), (0, t + 1)])
           .close().revolve(360, (0, 0, 0), (0, 1, 0)))
    edge = -r + across
    if edge > 0.97 * r:
        return pin
    keep = cq.Workplane("YZ").polyline(side_profile(edge, -2 * o, t)).close().extrude(2 * o, both=True)
    return pin.intersect(keep)


def jaw_slot(w, t):
    """Slot open at y = 0 with a 1 mm flared mouth. w already includes clearance."""
    a = w / 2
    o = a + LEAD + 1
    sides = cq.Workplane("XZ", origin=(0, -1, 0)).polyline(
        [(-o, -1), (o, -1), (a, LEAD), (a, t - LEAD), (o, t + 1), (-o, t + 1), (-a, t - LEAD), (-a, LEAD)]
    ).close().extrude(-(JAW_REACH + 4))
    wide = cq.Workplane("YZ").polyline(side_profile(JAW_REACH, -1, t)).close().extrude(o + 1, both=True)
    mouth = poly([(-a - 2, -1), (a + 2, -1), (a - 0.1, 1.1), (-a + 0.1, 1.1)], t + 2).translate((0, 0, -1))
    return sides.intersect(wide).union(mouth)


def stair_key(p):
    """Knob and clip keys: features on the straight edge, dots climbing the stairs."""
    t, cl = p["thickness_mm"], clearances(p)
    knob = p["template"] == "knob"
    if knob:
        d = p["shaft_diameter_mm"]                       # MEASURE
        flat = min(max(p["flat_mm"], 0.55 * d), d)       # MEASURE (kept to a real D shape)
        big = d + cl[-1]
        pitch = max(big + WALL, 9.0)
        y_hole = 3.5 + big / 2
        y0 = 3.5 + big + 1.4
        end = WALL / 2                                   # full wall at both blade ends
    else:
        g = p["gap_mm"]                                  # MEASURE
        pitch = max(g + cl[-1] + ARM, 9.0)
        y0 = JAW_REACH + 4.0
        end = ARM / 2                                    # outer arms as stiff as inner ones
    top = [y0 + (k + 1) * DOT_PITCH + 0.8 for k in range(STEPS)]
    # 5 dots (tallest) sits by the handle, 1 dot at the tip
    length = STEPS * pitch + 2 * end
    pts = [(0, 0), (length, 0)]
    for k in range(STEPS):
        right = length if k == 0 else end + (STEPS - k) * pitch
        left = 0 if k == STEPS - 1 else end + (STEPS - k - 1) * pitch
        pts += [(right, top[k]), (left, top[k])]
    grip, hang, number = handle(p, 0, max(top[-1] / 2, BOW_R + 1))
    body = soften(poly(pts, t).union(grip).cut(hang)).cut(number)
    for k in range(STEPS):
        x = end + (STEPS - k - 0.5) * pitch
        if knob:
            body = body.cut(shaft_hole(d + cl[k], flat + cl[k], t).translate((x, y_hole, 0)))
        else:
            body = body.cut(jaw_slot(g + cl[k], t).translate((x, 0, 0)))
        for i in range(k + 1):
            body = body.union(dot(x, y0 + (i + 0.5) * DOT_PITCH, t))
    return body


def fan_key(p):
    """Cover key: tabs fan out so neighbours stay behind the wall of the slot being tried."""
    t, cl = p["thickness_mm"], clearances(p)
    slot = p["tab_mm"]                                   # MEASURE
    th = 180.0 / (STEPS - 1)
    a, half = math.radians(th), math.radians(th / 2)
    inset = 2.8
    r = max((TAB_REACH * math.cos(a) + slot / 2 * math.sin(a) + 0.5) / (1 - math.cos(a)),
            (slot / 2 + 1.5) / math.tan(half),
            STEPS * DOT_PITCH / 2 / math.tan(half) + inset,
            BOW_R + 1)
    back = r * math.tan(half)
    neck_x = -back - (r - LAND_W / 2)
    pts = [(neck_x, -LAND_W / 2), (-back, -r)]
    for k in range(STEPS - 1):
        v = math.radians(-90 + (k + 0.5) * th)
        pts.append((r / math.cos(half) * math.cos(v), r / math.cos(half) * math.sin(v)))
    pts += [(-back, r), (neck_x, LAND_W / 2)]
    grip, hang, number = handle(p, neck_x, 0)
    window = cq.Workplane("XY").circle(0.42 * r).extrude(t + 2).translate((0, 0, -1))
    body = soften(poly(pts, t).union(grip).cut(hang)).cut(window).cut(number)
    for k in range(STEPS):
        w = slot - cl[k]
        tab = (cq.Workplane("XY").box(TAB_REACH + 3, w, p["tab_thick_mm"], centered=(False, True, False))
               .edges("|Z and >X").chamfer(0.6).faces("<Z").edges().chamfer(0.3).translate((r - 3, 0, 0)))
        ang = 90 - k * th
        body = body.union(tab.rotate((0, 0, 0), (0, 0, 1), ang))
        for i in range(k + 1):
            body = body.union(dot(r - inset, (i - k / 2.0) * DOT_PITCH, t).rotate((0, 0, 0), (0, 0, 1), ang))
    return body


def fit_coupon(p):
    """The finished key, flat on the bed and centred. Prints the dot table once."""
    key = tuple(sorted(p.items()))
    if key not in _cache:
        body = fan_key(p) if p["template"] == "cover" else stair_key(p)
        b = body.val().BoundingBox()
        _cache[key] = body.translate((-(b.xmin + b.xmax) / 2, -(b.ymin + b.ymax) / 2, 0))
        sign = -1 if p["template"] == "cover" else 1
        print("Dots: total clearance -> drawn size")
        for i, c in enumerate(clearances(p)):
            print("%d: %.2f -> %.2f mm" % (i + 1, c, nominal_size(p) + sign * c))
    return _cache[key]


def parts(p):
    return {"fit_coupon": fit_coupon(p)}


def build(p):
    return fit_coupon(p)


def assembled(p):
    return {"fit_coupon": fit_coupon(p)}
