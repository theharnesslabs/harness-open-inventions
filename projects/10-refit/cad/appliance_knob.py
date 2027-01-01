# ReFit: Fit Key Appliance Knob
# Designed by Tinker AI (Harness Labs). Run 2027-01-01-engineer-6b0fcb.
# SPDX-FileCopyrightText: 2027 Harness Labs
# SPDX-License-Identifier: CERN-OHL-P-2.0
# ReFit: Appliance Knob (works with the ReFit Fit Key)
# Designed by Tinker AI (Harness Labs).
# SPDX-License-Identifier: CERN-OHL-P-2.0 (proposed)
import cadquery as cq
import math

# The knob is a key you turn: a bow to grip and a blade that points at the setting.
# Bow shape tells you the feel, as on the Fit Key: round = easy, hexagon = snug, square = firm.
# Its socket is cut to the same size as the key hole you liked best, and the hidden back
# carries that dot count and the shaft size, so the knob can be reprinted without measuring.

PARAMS = {
    "fit_feel": {"value": "snug", "choices": ["easy", "snug", "firm"], "unit": "",
                 "label": "Fit feel", "group": "Style",
                 "description": "Same as on your key to copy that hole; easy is one step looser (round), firm one step tighter (square)"},
    "fit_dots": {"value": 3, "min": 1, "max": 5, "step": 1, "integer": True, "unit": "",
                 "label": "Best dot count", "group": "Fit",
                 "description": "UNCONFIRMED: try the Fit Key on the shaft and count the raised dots at the hole that feels right"},
    "clearance_mm": {"value": 0.3, "min": 0.0, "max": 0.8, "step": 0.05, "unit": "mm",
                     "label": "Middle clearance", "group": "Fit",
                     "description": "UNCONFIRMED: total clearance at 3 dots; use the same value your Fit Key was printed with"},
    "step_mm": {"value": 0.1, "min": 0.05, "max": 0.2, "step": 0.05, "unit": "mm",
                "label": "Change per dot", "group": "Fit",
                "description": "UNCONFIRMED: clearance added per dot; use the same value your Fit Key was printed with"},
    "shaft_diameter_mm": {"value": 6.0, "min": 3.0, "max": 12.0, "step": 0.05, "unit": "mm",
                          "label": "Knob shaft diameter", "group": "Size",
                          "description": "UNCONFIRMED: measure across the round part of the shaft"},
    "flat_mm": {"value": 4.5, "min": 1.5, "max": 12.0, "step": 0.05, "unit": "mm",
                "label": "Shaft size across the flat", "group": "Size",
                "description": "UNCONFIRMED: measure from the flat to the opposite side; enter the diameter if it is round"},
    "depth_mm": {"value": 12.0, "min": 5.0, "max": 30.0, "step": 0.1, "unit": "mm",
                 "label": "Socket depth", "group": "Size",
                 "description": "UNCONFIRMED: measure the hole depth in the old knob with the caliper's depth rod; drawn exactly"},
    "flat_angle_deg": {"value": 0, "min": 0, "max": 355, "step": 5, "unit": "deg",
                       "label": "Pointer to flat angle", "group": "Size",
                       "description": "UNCONFIRMED: on the old knob seen from the front, measure clockwise from the pointer to the shaft flat"},
    "knob_length_mm": {"value": 44.0, "min": 36.0, "max": 70.0, "step": 0.5, "unit": "mm",
                       "label": "Knob length", "group": "Size",
                       "description": "UNCONFIRMED: back of the grip to pointer tip; the tip sweeps up to 0.66 x this from the shaft, so check neighbours"},
    "knob_height_mm": {"value": 18.0, "min": 10.0, "max": 40.0, "step": 0.5, "unit": "mm",
                       "label": "Knob height", "group": "Size",
                       "description": "UNCONFIRMED: measure the old knob front to back; grows if needed to keep 3 mm in front of the socket"},
}

# --- Shared with the Fit Key, all ESTIMATED (design choices, not measured) ---
STEPS = 5          # holes on the key
DOT_PITCH = 3.4    # same dot spacing as the key
DOT_R, DOT_TOP_R, DOT_H = 1.1, 0.7, 0.8
LEAD = 0.5         # lead-in at the socket mouth, same as the key holes
ENGRAVE = 0.6      # depth of the size number

# --- Knob only, all ESTIMATED ---
FACE = 3.0         # least plastic between the socket end and the front face
FACE_CHAMFER = 1.5 # front edge; 45 degrees, prints on the bed without support
MARK_W = 1.8       # front groove width, a short bridge
MARK_H = 0.8       # front groove depth
BOW = 0.38         # bow radius as a share of the knob length

_cache = {}


def clearances(p):
    """Same rule as the Fit Key: total clearance for dots 1..5, never below zero."""
    shift = {"easy": 1, "snug": 0, "firm": -1}[p["fit_feel"]] * p["step_mm"]
    first = p["clearance_mm"] + shift - (STEPS - 1) / 2.0 * p["step_mm"]
    first = max(0.0, first)
    return [first + i * p["step_mm"] for i in range(STEPS)]


def sizes(p):
    """Every derived size in one place. Shaft axis is x = y = 0, pointer is +Y."""
    dots = int(round(min(max(p["fit_dots"], 1), STEPS)))
    cl = clearances(p)[dots - 1]                         # from the user's own key
    d = p["shaft_diameter_mm"]                           # MEASURE
    flat = min(max(p["flat_mm"], 0.55 * d), d)           # MEASURE (kept to a real D shape)
    depth = p["depth_mm"]                                # MEASURE
    height = max(p["knob_height_mm"], depth + FACE)      # MEASURE, never thinner than FACE
    r = BOW * p["knob_length_mm"]                        # ESTIMATED proportion
    corner = {"easy": 0.0, "snug": 0.30, "firm": 0.28}[p["fit_feel"]] * r
    # distance from the axis to the back of the grip, after rounding the corners
    back = {"easy": r, "snug": r - corner * (2 / math.sqrt(3) - 1), "firm": 0.9 * r}[p["fit_feel"]]
    return {"dots": dots, "cl": cl, "d": d, "flat": flat, "depth": depth, "h": height,
            "r": r, "corner": corner, "tip": p["knob_length_mm"] - back}


def bow_profile(feel, r):
    """Same three shapes as the key's handle."""
    w = cq.Workplane("XY")
    if feel == "easy":
        return w.circle(r)
    if feel == "snug":
        return w.polygon(6, 2 * r)
    return w.rect(1.8 * r, 1.8 * r)


def key_body(p, s):
    """Bow plus tapering blade, corners rounded and the joint blended for fingers."""
    r, tip, h = s["r"], s["tip"], s["h"]
    w0, w1 = 0.42 * r, 0.20 * r                          # blade half-widths at axis and tip
    bow = bow_profile(p["fit_feel"], r).extrude(h).rotate((0, 0, 0), (0, 0, 1), 90)
    blade = cq.Workplane("XY").polyline([(-w0, 0), (w0, 0), (w1, tip), (-w1, tip)]).close().extrude(h)
    solid = bow.union(blade).val()
    if solid.ShapeType() == "Compound":
        solid = solid.Solids()[0]

    def pick(s_, kind):
        out = []
        for e in cq.Workplane(obj=s_).edges("|Z").vals():
            c = e.Center()
            on_side = c.y > 0.3 * r and abs(abs(c.x) - (w0 + (w1 - w0) * c.y / tip)) < 0.01
            this = "tip" if c.y > tip - 0.01 else ("joint" if on_side else "corner")
            if this == kind:
                out.append(e)
        return out

    solid = solid.fillet(0.9 * w1, pick(solid, "tip"))
    joint = [e for e in pick(solid, "joint") if e.Center().y < 1.1 * r]
    solid = solid.fillet((0.26 if p["fit_feel"] == "firm" else 0.4) * r, joint)
    if s["corner"] > 0:
        edges = [e for e in cq.Workplane(obj=solid).edges("|Z").vals()
                 if e.Center().y < 0.95 * r and math.hypot(e.Center().x, e.Center().y) > 0.99 * r]
        solid = solid.fillet(s["corner"], edges)
    body = cq.Workplane(obj=solid)
    body = body.faces("<Z").edges().chamfer(FACE_CHAMFER)
    return body.faces(">Z").edges().chamfer(LEAD)


def shaft_socket(s, angle):
    """Blind D hole, same outline and upright print direction as the key's holes."""
    r = (s["d"] + s["cl"]) / 2
    z0, h = s["h"] - s["depth"], s["h"]
    o = r + LEAD + 1
    pin = (cq.Workplane("XZ").polyline([(0, z0), (r, z0), (r, h - LEAD), (o, h + 1), (0, h + 1)])
           .close().revolve(360, (0, 0, 0), (0, 1, 0)))
    edge = -r + s["flat"] + s["cl"]
    if edge <= 0.97 * r:
        keep = (cq.Workplane("YZ").polyline([(-2 * o, z0 - 1), (edge, z0 - 1), (edge, h - LEAD),
                                             (edge + LEAD + 1, h + 1), (-2 * o, h + 1)])
                .close().extrude(2 * o, both=True))
        pin = pin.intersect(keep)
    # seen from the back (print view), clockwise from the front becomes anticlockwise
    return pin.rotate((0, 0, 0), (0, 0, 1), angle)


def front_mark(p, s):
    """A small key drawn in the front face: bow outline plus the pointer line."""
    ro = 0.46 * s["r"]
    ring = bow_profile(p["fit_feel"], ro).extrude(MARK_H + 1)
    ring = ring.cut(bow_profile(p["fit_feel"], ro - 1.1 * MARK_W).extrude(MARK_H + 1))
    ring = ring.rotate((0, 0, 0), (0, 0, 1), 90)
    y0 = {"easy": 1.0, "snug": 1.0, "firm": 0.9}[p["fit_feel"]] * ro - 1.2
    line = cq.Workplane("XY").box(MARK_W, s["tip"] - 3.0 - y0, MARK_H + 1,
                                  centered=(True, False, False)).translate((0, y0, 0))
    return ring.union(line).translate((0, 0, -1))


def fit_record(s):
    """Hidden back: recessed dots to count by touch, then the shaft size on the blade."""
    h = s["h"]
    mouth = (s["d"] + s["cl"]) / 2 + LEAD
    rd = (mouth + 0.866 * s["r"] - LEAD) / 2             # midway between socket and edge
    tools = []
    for i in range(s["dots"]):
        a = (i - (s["dots"] - 1) / 2.0) * 2 * math.asin(DOT_PITCH / 2 / rd)
        tools.append(cq.Solid.makeCone(DOT_TOP_R, DOT_R, DOT_H,
                                       pnt=cq.Vector(rd * math.sin(a), rd * math.cos(a), h - DOT_H)))
    label = "%.2f" % s["d"]
    if label.endswith("0"):
        label = label[:-1]                               # keep one decimal so 6.0 can't be read as 9
    y0, y1 = rd + DOT_R + 1.0, s["tip"] - 2.5
    size = max(3.0, min(5.5, 0.30 * s["r"], (y1 - y0) / (0.72 * len(label))))
    number = (cq.Workplane("XY").text(label, size, ENGRAVE + 1, kind="bold")
              .rotate((0, 0, 0), (0, 0, 1), 90).translate((0, (y0 + y1) / 2, h - ENGRAVE)))
    return tools, number


def knob_on_axis(p):
    """Finished knob, front face down, shaft axis at the origin. Prints the inspection sizes once."""
    key = tuple(sorted(p.items()))
    if key not in _cache:
        s = sizes(p)
        body = key_body(p, s).cut(shaft_socket(s, p["flat_angle_deg"])).cut(front_mark(p, s))
        dots, number = fit_record(s)
        for c in dots:
            body = body.cut(cq.Workplane(obj=c))
        _cache[key] = body.cut(number)
        print("Socket for %d dots: clearance %.2f, diameter %.2f, across flat %.2f, depth %.2f mm"
              % (s["dots"], s["cl"], s["d"] + s["cl"], s["flat"] + s["cl"], s["depth"]))
        print("Knob: length %.2f, height %.2f, pointer sweep radius %.2f mm"
              % (p["knob_length_mm"], s["h"], s["tip"]))
        if s["h"] > p["knob_height_mm"]:
            print("Height raised from %.2f mm to keep %.1f mm in front of the socket" % (p["knob_height_mm"], FACE))
    return _cache[key]


def appliance_knob(p):
    """Print position: front face on the bed, socket up, centred."""
    body = knob_on_axis(p)
    b = body.val().BoundingBox()
    return body.translate((-(b.xmin + b.xmax) / 2, -(b.ymin + b.ymax) / 2, -b.zmin))


def parts(p):
    return {"appliance_knob": appliance_knob(p)}


def build(p):
    return appliance_knob(p)


def assembled(p):
    """In use: hidden back at z = 0, front face up, shaft axis at x = y = 0."""
    return {"appliance_knob": knob_on_axis(p).rotate((0, 0, 0), (0, 1, 0), 180)
            .translate((0, 0, sizes(p)["h"]))}
