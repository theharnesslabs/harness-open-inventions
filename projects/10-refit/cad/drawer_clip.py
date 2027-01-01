# ReFit: Fit Key Drawer Clip
# Designed by Tinker AI (Harness Labs). Run 2027-01-01-engineer-39f2a8.
# SPDX-License-Identifier: CERN-OHL-P-2.0 (proposed)
# ReFit: Drawer Clip (sized with the Fit Key)
# Designed by Tinker AI (Harness Labs).
# SPDX-License-Identifier: CERN-OHL-P-2.0 (proposed)
import cadquery as cq

# Print the Fit Key first. Try its jaws on the real panel, count the dots on the best step,
# and enter that count here. The clip gets that same jaw and carries the same dots, recessed.
# The head shape tells you the feel, like the key's handle:
# round = easy, cut corners = snug, square = firm.

PARAMS = {
    "gap_mm": {"value": 3.0, "min": 1.0, "max": 12.0, "step": 0.05, "unit": "mm",
               "label": "Clip gap", "group": "Fit",
               "description": "UNCONFIRMED: measure the thickness of the panel or rail the clip grips"},
    "fit_dots": {"value": 3, "min": 1, "max": 5, "step": 1, "unit": "", "integer": True,
                 "label": "Dots on your best step", "group": "Fit",
                 "description": "UNCONFIRMED: count the dots on the Fit Key step that felt right; 3 is the middle step"},
    "clearance_mm": {"value": 0.3, "min": 0.0, "max": 0.8, "step": 0.05, "unit": "mm",
                     "label": "Middle clearance", "group": "Fit",
                     "description": "UNCONFIRMED: total clearance at the middle step; use the value your own Fit Key was printed with"},
    "step_mm": {"value": 0.1, "min": 0.05, "max": 0.2, "step": 0.05, "unit": "mm",
                "label": "Change per dot", "group": "Fit",
                "description": "UNCONFIRMED: clearance added per dot; use the value your own Fit Key was printed with"},
    "fit_feel": {"value": "snug", "choices": ["easy", "snug", "firm"], "unit": "",
                 "label": "Fit feel", "group": "Style",
                 "description": "Start with your key's feel. Easy is one step looser (round head), firm one step tighter (square head)"},
    "width_mm": {"value": 12.0, "min": 5.0, "max": 60.0, "step": 0.05, "unit": "mm",
                 "label": "Clip width", "group": "Size",
                 "description": "UNCONFIRMED: measure the old clip along the panel edge; this is the print height"},
    "hook_mm": {"value": 4.0, "min": 2.0, "max": 15.0, "step": 0.05, "unit": "mm",
                "label": "Hook depth", "group": "Size",
                "description": "UNCONFIRMED: measure how far the hook sticks out from the clip's outer face"},
    "catch_mm": {"value": 12.0, "min": 3.0, "max": 40.0, "step": 0.05, "unit": "mm",
                 "label": "Panel edge to hook", "group": "Size",
                 "description": "UNCONFIRMED: measure from the edge of the panel to the flat face of the hook"},
    "reach_mm": {"value": 23.0, "min": 14.0, "max": 40.0, "step": 0.5, "unit": "mm",
                 "label": "Grip depth", "group": "Size",
                 "description": "UNCONFIRMED: measure how far the old clip covers the panel; it grows if the hook needs more room"},
    "dot_end": {"value": "left", "choices": ["left", "right"], "unit": "",
                "label": "End with the dots", "group": "Style",
                "description": "Look at the hook with the head up, then pick the end nobody will see"},
}

# --- Shared with the Fit Key, so the feel carries over. All ESTIMATED (design choices) ---
STEPS = 5
DOT_PITCH = 3.4
DOT_R, DOT_TOP_R, DOT_H = 1.1, 0.7, 0.8
ARM = 5.0          # jaw arm width, same stiffness as the key's arms
LEAD = 0.5         # lead-in on both faces, also clears first-layer squash
CORNER = 1.2       # rounding of upright corners
# --- Clip only, all ESTIMATED ---
HEAD = 6.0         # solid plastic behind the panel edge
HEAD_CUT = 4.0     # corner cut of the snug head
TIP = 2.5          # thickness of the hook at its tip
MOUTH = 2.5        # least straight arm between the hook and the jaw mouth
RELIEF = 0.7       # round corner pockets: spread stress, let square edges seat
DOT_EASE = 0.2     # recessed dots are wider than raised ones, since small pits print tight

_cache = {}


def clearances(p):
    """Same table as the Fit Key. 1 dot is always the tightest, never below zero."""
    shift = {"easy": 1, "snug": 0, "firm": -1}[p["fit_feel"]] * p["step_mm"]
    first = p["clearance_mm"] + shift - (STEPS - 1) / 2.0 * p["step_mm"]
    first = max(0.0, first)
    return [first + i * p["step_mm"] for i in range(STEPS)]


def sizes(p):
    """Every derived size. The mouth is at y = 0, the panel edge stops at y = depth."""
    cl = clearances(p)[int(p["fit_dots"]) - 1]           # from the user's FIT KEY
    jaw = p["gap_mm"] + cl                               # gap: MEASURE
    base = TIP + 1.5 + 1.05 * p["hook_mm"]               # ESTIMATED: deeper hooks get a thicker root
    depth = max(p["reach_mm"], p["catch_mm"] + base + MOUTH)  # reach, catch: MEASURE
    return {"clearance": cl, "jaw": jaw, "half": jaw / 2 + ARM, "base": base,
            "depth": depth, "catch_y": depth - p["catch_mm"]}


def rounded(w, corner, sx, sy, r, start_x):
    """Quarter-round a square corner. sx, sy point from the corner into the plastic;
    start_x is True when the outline arrives along X."""
    (cx, cy), m = corner, r * (1 - 0.5 ** 0.5)
    on_x, on_y = (cx + sx * r, cy), (cx, cy + sy * r)
    a, b = (on_x, on_y) if start_x else (on_y, on_x)
    return w.lineTo(*a).threePointArc((cx + sx * m, cy + sy * m), b)


def feel_head(w, feel, h, top):
    """Draw the two head corners so the silhouette names the feel."""
    if feel == "snug":
        c = HEAD_CUT
        return w.lineTo(h, top - c).lineTo(h - c, top).lineTo(c - h, top).lineTo(-h, top - c)
    r = min(HEAD, h - 0.3) if feel == "easy" else CORNER
    return rounded(rounded(w, (h, top), -1, -1, r, False), (-h, top), 1, -1, r, True)


def grip_body(p, s):
    """Both arms and the head as one solid block; the jaw is cut later."""
    h = s["half"]
    w = rounded(cq.Workplane("XY").moveTo(0, 0), (h, 0), -1, 1, CORNER, True)
    w = feel_head(w, p["fit_feel"], h, s["depth"] + HEAD)
    w = rounded(w, (-h, 0), 1, 1, CORNER, False)
    return soften(w.close().extrude(p["width_mm"]))      # width: MEASURE


def fin_hook(p, s):
    """Fin-shaped hook, rooted 2 mm inside the arm. The flat catch face looks toward the head, so a pull
    on the hook presses the head onto the panel edge instead of sliding the clip off."""
    h, hook, yc = s["half"], p["hook_mm"], s["catch_y"]  # hook: MEASURE
    yb, yt = yc - s["base"], yc - TIP
    # Fin: an arc that leaves the tip straight down and lands on the arm at yb
    drop = yt - yb
    r = (hook ** 2 + drop ** 2) / (2 * hook)
    cx = h + hook - r
    ux, uy = (h + h + hook) / 2 - cx, (yb + yt) / 2 - yt
    n = r / (ux ** 2 + uy ** 2) ** 0.5
    w = cq.Workplane("XY").moveTo(h - 2, yb).lineTo(h, yb).threePointArc((cx + ux * n, yt + uy * n), (h + hook, yt))
    w = rounded(w, (h + hook, yc), -1, -1, min(CORNER, 0.4 * hook), False).lineTo(h - 2, yc)
    return soften(w.close().extrude(p["width_mm"]))


def soften(body):
    """Small chamfer on both faces (no support needed)."""
    return body.faces("<Z or >Z").edges().chamfer(LEAD)


def side_profile(edge, far, t):
    """Y-Z outline of a cutter wall at y = edge that opens by LEAD at both faces."""
    o = edge + LEAD + 1
    return [(far, -1), (o, -1), (edge, LEAD), (edge, t - LEAD), (o, t + 1), (far, t + 1)]


def jaw_slot(w, reach, t):
    """The Fit Key's jaw, made deeper. Open at y = 0; w already includes clearance."""
    a = w / 2
    o = a + LEAD + 1
    sides = cq.Workplane("XZ", origin=(0, -1, 0)).polyline(
        [(-o, -1), (o, -1), (a, LEAD), (a, t - LEAD), (o, t + 1), (-o, t + 1), (-a, t - LEAD), (-a, LEAD)]
    ).close().extrude(-(reach + 4))
    wide = cq.Workplane("YZ").polyline(side_profile(reach, -1, t)).close().extrude(o + 1, both=True)
    mouth = (cq.Workplane("XY", origin=(0, 0, -1))
             .polyline([(-a - 2, -1), (a + 2, -1), (a - 0.1, 1.1), (-a + 0.1, 1.1)]).close().extrude(t + 2))
    return sides.intersect(wide).union(mouth)


def corner_reliefs(p, s):
    """Round pockets at the two jaw corners and the hook root."""
    a, h = s["jaw"] / 2, s["half"]
    r = min(RELIEF, 0.45 * s["jaw"])                     # the two pockets never meet
    sink = 0.2                                           # how far a pocket dips into the seat
    tall = p["width_mm"] + 2
    floor = cq.Workplane("XY", origin=(0, 0, -1))
    jaw = floor.pushPoints([(-a, s["depth"] + sink - r), (a, s["depth"] + sink - r)]).circle(r).extrude(tall)
    root = floor.pushPoints([(h, s["catch_y"] - sink + RELIEF)]).circle(RELIEF).extrude(tall)
    return jaw.union(root)


def recessed_dots(p, s):
    """The chosen step's dots, sunk into the arm without the hook, counted from the head."""
    x = -(s["jaw"] / 2 + ARM / 2)
    t, left = p["width_mm"], p["dot_end"] == "left"
    z, up = (t - DOT_H, 1) if left else (DOT_H, -1)
    pits = None
    for i in range(int(p["fit_dots"])):
        y = s["depth"] + 1.5 - i * DOT_PITCH
        pit = cq.Workplane(obj=cq.Solid.makeCone(DOT_TOP_R + DOT_EASE, DOT_R + DOT_EASE, DOT_H,
                                                 pnt=cq.Vector(x, y, z), dir=cq.Vector(0, 0, up)))
        pits = pit if pits is None else pits.add(pit)
    return pits


def drawer_clip(p):
    """The finished clip on its side and centred, so the layers follow the hook."""
    key = tuple(sorted(p.items()))
    if key not in _cache:
        s = sizes(p)
        body = grip_body(p, s).union(fin_hook(p, s))
        body = body.cut(jaw_slot(s["jaw"], s["depth"], p["width_mm"])).cut(corner_reliefs(p, s))
        for pit in recessed_dots(p, s).vals():
            body = body.cut(cq.Workplane(obj=pit))
        b = body.val().BoundingBox()
        _cache[key] = body.translate((-(b.xmin + b.xmax) / 2, -(b.ymin + b.ymax) / 2, -b.zmin))
        print("%d dots, %s: clearance %.2f, jaw drawn %.2f mm, grip depth %.2f mm"
              % (p["fit_dots"], p["fit_feel"], s["clearance"], s["jaw"], s["depth"]))
        print("Overall %.2f x %.2f x %.2f mm" % (b.xlen, b.ylen, b.zlen))
    return _cache[key]


def parts(p):
    return {"drawer_clip": drawer_clip(p)}


def build(p):
    return drawer_clip(p)


def assembled(p):
    """In use: head up, sitting over the top edge of a panel, hook facing +X."""
    up = drawer_clip(p).rotate((0, 0, 0), (1, 0, 0), 90)
    return {"drawer_clip": up.translate((0, 0, -up.val().BoundingBox().zmin))}
