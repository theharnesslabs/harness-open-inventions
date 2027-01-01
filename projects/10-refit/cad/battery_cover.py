# ReFit: Battery Cover with Key Latch
# Designed by Tinker AI (Harness Labs). Run 2027-01-01-engineer-3afaeb.
# SPDX-FileCopyrightText: 2027 Harness Labs
# SPDX-License-Identifier: CERN-OHL-P-2.0
# ReFit: Battery Cover with Fit Key latch
# Designed by Tinker AI (Harness Labs).
# SPDX-License-Identifier: CERN-OHL-P-2.0 (proposed)
import cadquery as cq
import math

# The latch IS a little Fit Key lying in its own keyhole:
#   bow (handle) = finger pad, shank = spring, and its shape tells the feel like the coupon does
#   (round = easy, hexagon = snug, square = firm).
# The hidden face carries the same key as a stamp, with the dot count you picked on the coupon.
# Printed hidden face down, so the tabs lie on the bed exactly as they do on the coupon.

PARAMS = {
    "fit_feel": {"value": "snug", "choices": ["easy", "snug", "firm"], "unit": "",
                 "label": "Fit feel", "group": "Style",
                 "description": "Easy is one step looser (round latch), firm one step tighter (square latch)"},
    "best_dots": {"value": 3, "min": 1, "max": 5, "step": 1, "integer": True, "unit": "",
                  "label": "Best dot count", "group": "Fit",
                  "description": "UNCONFIRMED: count the dots beside the coupon tab that felt right; 3 is the middle step"},
    "clearance_mm": {"value": 0.3, "min": 0.0, "max": 0.8, "step": 0.05, "unit": "mm",
                     "label": "Middle clearance", "group": "Fit",
                     "description": "UNCONFIRMED: total clearance at the middle step; enter the same number your coupon was printed with"},
    "step_mm": {"value": 0.1, "min": 0.05, "max": 0.2, "step": 0.05, "unit": "mm",
                "label": "Change per dot", "group": "Fit",
                "description": "UNCONFIRMED: clearance added per dot; enter the same number your coupon was printed with"},
    "length_mm": {"value": 60.0, "min": 40.0, "max": 200.0, "step": 0.05, "unit": "mm",
                  "label": "Opening length", "group": "Size",
                  "description": "UNCONFIRMED: measure the opening from the tab end to the latch end"},
    "width_mm": {"value": 40.0, "min": 30.0, "max": 100.0, "step": 0.05, "unit": "mm",
                 "label": "Opening width", "group": "Size",
                 "description": "UNCONFIRMED: measure across the opening, side to side"},
    "cover_thick_mm": {"value": 3.2, "min": 2.4, "max": 6.0, "step": 0.1, "unit": "mm",
                       "label": "Cover thickness", "group": "Size",
                       "description": "UNCONFIRMED: measure the old cover from its outside face to the underside of a tab"},
    "corner_mm": {"value": 3.0, "min": 1.0, "max": 8.0, "step": 0.5, "unit": "mm",
                  "label": "Opening corner radius", "group": "Size",
                  "description": "UNCONFIRMED: measure a corner of the opening with a radius gauge"},
    "tab_mm": {"value": 8.0, "min": 3.0, "max": 20.0, "step": 0.05, "unit": "mm",
               "label": "Cover tab slot width", "group": "Size",
               "description": "UNCONFIRMED: measure the width of the slot the cover tab enters"},
    "tab_thick_mm": {"value": 1.6, "min": 1.2, "max": 3.0, "step": 0.1, "unit": "mm",
                     "label": "Cover tab thickness", "group": "Size",
                     "description": "UNCONFIRMED: measure the old tab thickness"},
    "tab_reach_mm": {"value": 4.0, "min": 2.0, "max": 8.0, "step": 0.1, "unit": "mm",
                     "label": "Tab length", "group": "Size",
                     "description": "UNCONFIRMED: measure how far the old tab sticks out past the cover edge"},
    "tab_count": {"value": 2, "min": 1, "max": 2, "step": 1, "integer": True, "unit": "",
                  "label": "Number of tabs", "group": "Size",
                  "description": "UNCONFIRMED: count the slots; one centred tab is used if two cannot fit"},
    "tab_spacing_mm": {"value": 20.0, "min": 6.0, "max": 80.0, "step": 0.05, "unit": "mm",
                       "label": "Tab spacing", "group": "Size",
                       "description": "UNCONFIRMED: measure from the left edge of one slot to the left edge of the other"},
    "latch_mm": {"value": 8.0, "min": 4.0, "max": 16.0, "step": 0.05, "unit": "mm",
                 "label": "Latch slot width", "group": "Size",
                 "description": "UNCONFIRMED: measure the width of the recess the latch clicks into (assumed centred)"},
    "latch_bite_mm": {"value": 0.8, "min": 0.5, "max": 1.5, "step": 0.1, "unit": "mm",
                      "label": "Latch bite", "group": "Fit",
                      "description": "UNCONFIRMED: measure the recess depth and stay below it; narrow covers limit it to protect the spring"},
}

# --- Fixed design values, all ESTIMATED (design choices, not measured) ---
STEPS = 5               # same five steps as the coupon
DOT_PITCH = 3.4         # same dot spacing as the coupon
DOT_R, DOT_IN_R, DOT_DEEP = 1.25, 0.8, 0.8   # recessed dots, narrowing upward so they print clean
MARK_R = 3.4            # stamped bow, half-width
EDGE = 0.4              # chamfer on both faces, clears first-layer squash
BOW_MIN_R = 7.0         # latch pad big enough for a fingertip
SHANK_MAX = 22.0        # longest spring, keeps key proportions on wide covers
ROOT_WALL = 2.8         # solid plate between the spring root and the side edge
MAX_STRAIN = 0.012      # estimated safe repeated bend for PLA
CATCH_GAP = 0.2         # hook sits this far under the case lip so it can click

_cache = {}


def clearances(p):
    """Same rule as the coupon: total clearance for dots 1..5, 1 dot is tightest."""
    shift = {"easy": 1, "snug": 0, "firm": -1}[p["fit_feel"]] * p["step_mm"]
    first = max(0.0, p["clearance_mm"] + shift - (STEPS - 1) / 2.0 * p["step_mm"])
    return [first + i * p["step_mm"] for i in range(STEPS)]


def sizes(p):
    """Every drawn size, from the measured ones."""
    s = {}
    n = s["dots"] = int(min(max(round(p["best_dots"]), 1), STEPS))
    cl = s["cl"] = clearances(p)[n - 1]                      # from the user's COUPON
    s["L"] = p["length_mm"] - cl                             # MEASURE
    W = s["W"] = p["width_mm"] - cl                          # MEASURE
    T = s["T"] = p["cover_thick_mm"]                         # MEASURE
    s["r"] = max(0.5, p["corner_mm"] - cl / 2)               # MEASURE (radius gauge)
    s["tt"] = min(p["tab_thick_mm"], T - 0.8)                # MEASURE, leaves room for the case lip
    s["tw"] = min(p["tab_mm"] - cl, W - 4)                   # MEASURE
    tw = s["tw"]
    two = int(round(p["tab_count"])) == 2 and 2 * tw + 7 <= W
    gap = min(max(p["tab_spacing_mm"], tw + 3), W - tw - 4)  # MEASURE
    s["tab_y"] = [-gap / 2, gap / 2] if two else [0.0]
    # latch key
    hw = max(2.6, p["latch_mm"] - cl)                        # MEASURE
    R = s["R"] = min(max(BOW_MIN_R, hw / 2 + 2.5), W / 2 - 7.5)
    s["hw"] = min(hw, 2 * R - 4)
    a = s["shank"] = min(SHANK_MAX, W / 2 - ROOT_WALL - R)   # estimated
    t = s["st"] = min(max(0.1 * (a + R), 1.6), 2.6)          # estimated, about 3 N to pull
    # cantilever with a stiff bow on its end: bending strain at the root per mm of travel
    s["strain"] = (a + R) * t / 2 / (a ** 3 / 3 + a * a * R + a * R * R)
    s["bite"] = max(0.5, min(p["latch_bite_mm"], MAX_STRAIN / s["strain"]))
    s["gap"] = 1.5 * s["bite"] + 0.6                         # room to move, then the plate stops it
    s["hx"] = R * {"easy": 1.0, "snug": math.sqrt(3) / 2, "firm": 0.9}[p["fit_feel"]]
    s["xc"] = -s["L"] / 2 + s["hx"]
    return s


def block(x0, x1, y0, y1, h):
    return cq.Workplane("XY").box(x1 - x0, y1 - y0, h, centered=False).translate((x0, y0, 0))


def bow(feel, r, h):
    """Coupon handle shape, turned so its shank points to -Y. r is measured as on the coupon."""
    w = cq.Workplane("XY")
    if feel == "easy":
        return w.circle(r).extrude(h)
    if feel == "snug":
        return w.polygon(6, 2 * r).extrude(h).rotate((0, 0, 0), (0, 0, 1), 90)
    return w.rect(1.8 * r, 1.8 * r).extrude(h)


def latch_key(p, s):
    """The moving key: bow + square nose behind the hook + spring shank running into the plate."""
    xe, xc, T = -s["L"] / 2, s["xc"], s["T"]
    root = -(s["R"] + s["shank"])
    key = bow(p["fit_feel"], s["R"], T).translate((xc, 0, 0))
    key = key.union(block(xe, xc, -s["hw"] / 2, s["hw"] / 2, T))
    return key.union(block(xc - s["st"] / 2, xc + s["st"] / 2, root - 1, 0, T))


def keyhole(p, s):
    """The opening the key moves in, open at the latch end, with rounded spring roots."""
    feel, R, g, xe, xc = p["fit_feel"], s["R"], s["gap"], -s["L"] / 2, s["xc"]
    hx, h, root = s["hx"], s["T"] + 2, -(R + s["shank"])
    big = R + g * R / hx                                     # same gap on every side of the bow
    # widen the mouth until the plate beside it is 2 mm thick (no knife edges)
    lip = 2.0
    mouth = {"easy": math.sqrt(max(0.0, big ** 2 - (hx - lip) ** 2)),
             "snug": big - (hx - lip) / math.sqrt(3), "firm": 0.9 * big}[feel]
    mouth = max(mouth, s["hw"] / 2 + 1.0)
    half = s["st"] / 2 + g
    slot = block(xc - half, xc + half, root, 0, h)
    try:
        slot = slot.edges("|Z and <Y").fillet(0.45 * g)
    except Exception:
        pass
    hole = bow(feel, big, h).translate((xc, 0, 0)).union(slot)
    return hole.union(block(xe - g - 3, xc, -mouth, mouth, h)).translate((0, 0, -1))


def hook(p, s):
    """Catch under the case lip. Sloped on the hidden side: clicks in, and prints without support."""
    xe = -s["L"] / 2
    tip = -p["length_mm"] / 2 - s["bite"]
    top = s["tt"] - CATCH_GAP
    rise = max(0.5, top - 0.4)
    run = min(xe - tip + 0.1, rise)
    pts = [(xe + 2, 0), (tip + run, 0), (tip, rise), (tip, top), (xe + 2, top)]
    return (cq.Workplane("XZ").polyline(pts).close().extrude(s["hw"] / 2, both=True))


def tab(p, s, y):
    """Same tab as on the coupon: same lead-in, same side on the bed."""
    reach = p["tab_reach_mm"]                                # MEASURE
    return (cq.Workplane("XY").box(reach + 3, s["tw"], s["tt"], centered=(False, True, False))
            .edges("|Z and >X").chamfer(0.6).faces("<Z").edges().chamfer(0.3)
            .translate((s["L"] / 2 - 3, y, 0)))


def stamp(p, s):
    """Recess for the hidden face: a small key whose shank is the dot count."""
    n, feel = s["dots"], p["fit_feel"]
    first = MARK_R + 2.2
    span = MARK_R + first + (n - 1) * DOT_PITCH + DOT_R
    y = span / 2 - MARK_R
    x = (s["xc"] + s["hx"] + s["gap"] + s["L"] / 2) / 2
    cut = bow(feel, MARK_R, DOT_DEEP + 1).cut(bow(feel, 1.4, DOT_DEEP + 1)).translate((x, y, -1))
    for i in range(n):
        c = cq.Solid.makeCone(DOT_R, DOT_IN_R, DOT_DEEP, pnt=cq.Vector(x, y - first - i * DOT_PITCH, 0))
        cut = cut.union(cq.Workplane(obj=c))
    return cut


def report(p, s):
    print("Dots %d, %s: total clearance %.2f mm" % (s["dots"], p["fit_feel"], s["cl"]))
    print("Drawn sizes to check with calipers (inputs still UNCONFIRMED):")
    print("  plate %.2f x %.2f x %.2f" % (s["L"], s["W"], s["T"]))
    print("  %d tab(s) %.2f wide, %.2f thick" % (len(s["tab_y"]), s["tw"], s["tt"]))
    print("  latch hook %.2f wide, bite %.2f past the opening" % (s["hw"], s["bite"]))
    print("  estimated spring strain %.2f %%, shank %.1f x %.1f" % (100 * s["strain"] * s["bite"], s["shank"], s["st"]))


def battery_cover(p):
    """One solid piece, hidden face on the bed, plate centred on the origin."""
    k = tuple(sorted(p.items()))
    if k not in _cache:
        s = sizes(p)
        body = (cq.Workplane("XY").box(s["L"], s["W"], s["T"], centered=(True, True, False))
                .edges("|Z").fillet(s["r"]))
        body = body.cut(keyhole(p, s)).union(latch_key(p, s))
        try:
            body = body.faces("<Z or >Z").edges().chamfer(EDGE)
        except Exception:
            print("Edge chamfer skipped at this size")
        deep = min(1.2, 0.4 * s["T"])
        body = body.cut(bow(p["fit_feel"], 0.66 * s["R"], deep + 1).translate((s["xc"], 0, s["T"] - deep)))
        body = body.union(hook(p, s))
        for y in s["tab_y"]:
            body = body.union(tab(p, s, y))
        _cache[k] = body.cut(stamp(p, s))
        report(p, s)
    return _cache[k]


def parts(p):
    return {"battery_cover": battery_cover(p)}


def build(p):
    return battery_cover(p)


def assembled(p):
    """Finished position: outside face up, hidden face at z = 0, opening centred on the origin."""
    return {"battery_cover": battery_cover(p)}
