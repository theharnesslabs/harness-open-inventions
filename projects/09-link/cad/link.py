# Link: Link Show Me block set
# Designed by Tinker AI (Harness Labs). Run 2027-01-01-engineer-037447.
# SPDX-FileCopyrightText: 2027 Harness Labs
# SPDX-License-Identifier: CERN-OHL-P-2.0
import cadquery as cq
import math

# LINK "Show Me": flip the TEACH paddle, act out the rule, flip again.
# Sizes are tagged [standard], [cited], [estimated] or [UNCONFIRMED].
# Every block keeps the same heading: +X and +Y faces carry N outward, -X and -Y carry S.

PARAMS = {
 "grid_mm": {"value": 40, "min": 40, "max": 40, "unit": "mm", "label": "Grid pitch", "group": "Size", "step": 1, "description": "Fixed by the Link standard. Changing it breaks compatibility."},
 "block_height_mm": {"value": 18, "min": 18, "max": 30, "unit": "mm", "label": "Block height", "group": "Size", "step": 6, "description": "Shell plus flat lid, in multiples of 6. Extra height becomes cable room."},
 "magnet_diameter_mm": {"value": 5.0, "min": 3.0, "max": 6.0, "unit": "mm", "label": "Magnet diameter", "group": "Fit", "step": 0.1, "description": "UNCONFIRMED: measure the diameter of your disc magnets with calipers."},
 "magnet_thickness_mm": {"value": 2.0, "min": 1.0, "max": 3.0, "unit": "mm", "label": "Magnet thickness", "group": "Fit", "step": 0.1, "description": "UNCONFIRMED: measure the thickness of one magnet, not a stack."},
 "magnet_cover_mm": {"value": 0.8, "min": 0.8, "max": 1.6, "unit": "mm", "label": "Magnet cover", "group": "Fit", "step": 0.1, "description": "Plastic between a magnet and the outside. Never below 0.8 mm."},
 "top_style": {"value": "blank", "choices": ["blank", "custom"], "unit": "", "label": "Blank block top", "group": "Style", "description": "Blank is a plain face. Custom adds a 20 mm opening and a ring of screw pilots for your own part."},
 "paddle_style": {"value": "sail", "choices": ["sail", "fin", "key", "leaf"], "unit": "", "label": "TEACH paddle shape", "group": "Style", "description": "Outline of the brain's paddle."},
 "paddle_height_mm": {"value": 34, "min": 28, "max": 42, "unit": "mm", "label": "Paddle height", "group": "Style", "step": 1, "description": "Height above the paddle deck. Taller needs less force."},
 "flex_strip_mm": {"value": 1.0, "min": 0.8, "max": 1.4, "unit": "mm", "label": "Flex strip thickness", "group": "Fit", "step": 0.1, "description": "Bending strip for the paddle and button. Thinner is softer, thicker is springier."},
 "encoder_shaft_mm": {"value": 6.0, "min": 5.8, "max": 6.4, "unit": "mm", "label": "Encoder shaft diameter", "group": "Fit", "step": 0.1, "description": "UNCONFIRMED: measure the round part of your encoder's D-shaped shaft."},
 "screw_mm": {"value": 2.5, "min": 2.0, "max": 3.0, "unit": "mm", "label": "Screw diameter", "group": "Fit", "step": 0.5, "description": "UNCONFIRMED: measure the thread of your plastic screws. Sets pilots, clearance and countersinks."},
 "print_gap_mm": {"value": 0.5, "min": 0.4, "max": 0.7, "unit": "mm", "label": "Knob running gap", "group": "Print", "step": 0.05, "description": "Gap around the knob that prints in place. Widen it if yours fuses."},
 "lantern_wall_mm": {"value": 1.2, "min": 1.0, "max": 1.6, "unit": "mm", "label": "Lantern window wall", "group": "Style", "step": 0.2, "description": "Thickness of the glowing windows. Thinner is brighter."},
 "base_cols": {"value": 3, "min": 3, "max": 5, "unit": "", "label": "Base plate columns", "group": "Size", "step": 1, "integer": True, "description": "Blocks per row on the two-row base plate."},
}

GAP = 0.3        # [estimated] total air gap between neighbouring blocks
LID = 2.4        # [estimated] lid plate
FLOOR = 2.4      # [estimated] shell floor
WALL = 2.0       # [estimated] side wall
SCR = 15.6       # [estimated] corner screw offset from block centre
SEAT_DROP = 7.1  # [estimated] board underside below shell rim; puts a USB-C plug above the magnet
PEGS = ((0, -9), (0, 5))  # [standard proposal] off-centre pair, so a reversed block won't seat
SLOT = 0.6       # [estimated] gap around the moving paddle and button
ROWS = 2
BRK = 0.6        # [estimated] break-away web thickness
_cache = {}


def dims(p):
    d = {}
    d["W"] = p["grid_mm"] - GAP
    d["H"] = p["block_height_mm"]
    d["Hs"] = d["H"] - LID
    d["cover"] = max(0.8, p["magnet_cover_mm"])          # [standard] LINK-A3 floor
    d["mw"] = p["magnet_diameter_mm"] + 0.3              # [estimated] drop-in clearance
    d["mt"] = p["magnet_thickness_mm"] + 0.3
    d["boss"] = 2 * d["cover"] + d["mt"]
    d["c0"] = math.ceil(max(1.2, d["cover"]) * 5 - 1e-6) / 5   # on 0.2 mm layers
    d["c1"] = d["c0"] + math.ceil(d["mw"] * 5 - 1e-6) / 5      # pocket top = pause height
    d["roof"] = d["c1"] + max(1.2, d["cover"])
    d["pilot"] = p["screw_mm"] * 0.84                    # [estimated] self-tapping pilot
    d["clear"] = p["screw_mm"] + 0.4
    d["head"] = p["screw_mm"] * 2.0 + 0.2                # [estimated] countersunk head
    return d


def bx(x0, x1, y0, y1, z0, z1):
    return cq.Workplane("XY").box(x1 - x0, y1 - y0, z1 - z0, centered=False).translate((x0, y0, z0))


def cyl(r, z0, z1, pts=((0, 0),)):
    return cq.Workplane("XY", origin=(0, 0, z0)).pushPoints(list(pts)).circle(r).extrude(z1 - z0)


def rev(pts):
    return cq.Workplane("XZ").polyline(pts).close().revolve(360, (0, 0, 0), (0, 1, 0))


def slab(w, h, r=4.0):
    return cq.Workplane("XY").rect(w, w).extrude(h).edges("|Z").fillet(r)


def corners():
    return [(sx * SCR, sy * SCR) for sx in (-1, 1) for sy in (-1, 1)]


def spin(s, a):
    return s.rotate((0, 0, 0), (0, 0, 1), a)


def plus_mark(x, y, z0, z1):
    return bx(x - 2, x + 2, y - 0.6, y + 0.6, z0, z1).union(bx(x - 0.6, x + 0.6, y - 2, y + 2, z0, z1))


def magnet_bosses(d, flipped):
    """Thick pads in all four walls and the fully enclosed pockets inside them."""
    half, outer = d["W"] / 2, d["W"] / 2 - 0.5
    hw = d["mw"] / 2 + 1.6
    inner = half - d["boss"]
    if flipped:
        # printed top-down: 45 degree ramp carries the pad
        z0, run = d["H"] - d["roof"], outer - inner
        pad = cq.Workplane("XZ").polyline([(inner, d["H"]), (inner, z0), (outer, z0 - run), (outer, d["H"])]).close().extrude(hw, both=True)
        lo, hi = d["H"] - d["c1"], d["H"] - d["c0"]
    else:
        pad = bx(inner, outer, -hw, hw, 0.8, d["roof"])
        lo, hi = d["c0"], d["c1"]
    x1 = half - d["cover"]
    pocket = bx(x1 - d["mt"], x1, -d["mw"] / 2, d["mw"] / 2, lo, hi)
    pads, pockets = pad, pocket
    for a in (90, 180, 270):
        pads = pads.union(spin(pad, a))
        pockets = pockets.union(spin(pocket, a))
    return pads, pockets


def make_shell(p):
    d = dims(p)
    half, Hs = d["W"] / 2, d["Hs"]
    s = slab(d["W"], Hs).faces("<Z").edges().chamfer(0.6)
    s = s.cut(slab(d["W"] - 2 * WALL, Hs, 2.0).translate((0, 0, FLOOR)))
    s = s.union(cyl(3.1, 1, Hs, corners()))
    pads, pockets = magnet_bosses(d, False)
    s = s.union(pads)
    # six short posts hold any board up to 25.6 x 25.3 mm [cited, encoder candidate]
    seat = Hs - SEAT_DROP
    for x in (-10.1, 10.1):
        for y in (-9, 2, 10.5):
            s = s.union(bx(x - 2.5, x + 2.5, y - 2, y + 2, 1, seat))
    s = s.cut(pockets)
    for a in (0, 90, 180):     # cable notches, 8 x 4.5 mm [estimated for JST-SH]
        s = s.cut(spin(bx(half - 8, half + 1, -4, 4, Hs - 4.5, Hs + 1), a))
    # front door, 13 mm wide [estimated USB-C plug body]
    s = s.cut(bx(-6.5, 6.5, -half - 1, -half + 8, max(Hs - 7.4, d["roof"]), Hs + 1))
    s = s.cut(cyl(3.3, -1, FLOOR + 0.01, PEGS))
    s = s.cut(cyl(d["pilot"] / 2, Hs - 9, Hs + 1, corners()))
    return s.cut(plus_mark(12.5, -3.5, FLOOR - 0.6, FLOOR + 0.01)).cut(plus_mark(0, 11.5, FLOOR - 0.6, FLOOR + 0.01))


def lid(p):
    """Shared lid plate with four countersunk screws."""
    d = dims(p)
    s = slab(d["W"], LID).faces(">Z").edges().chamfer(0.4)
    rc, rh = d["clear"] / 2, d["head"] / 2
    k = rev([(0, -1), (rc, -1), (rc, LID - (rh - rc)), (rh, LID), (rh, LID + 1), (0, LID + 1)])
    for x, y in corners():
        s = s.cut(k.translate((x, y, 0)))
    return s


def paddle_outline(style, h):
    """Paddle silhouette in X-Z; every lower edge flares at about 45 degrees."""
    w = cq.Workplane("XZ").moveTo(-9, 0).lineTo(9, 0)
    if style == "fin":
        w = w.lineTo(15, 6).threePointArc((9.5, 0.53 * h), (12, h)).threePointArc((-7, 0.64 * h), (-15, 6))
    elif style == "key":
        r = 14.0
        zc = h - r
        q = r * math.sqrt(0.5)
        # shoulders widen into the round bow
        w = w.lineTo(9, max(0.5, zc - q - 0.9)).lineTo(q, zc - q).threePointArc((r, zc), (0, h)).threePointArc((-r, zc), (-q, zc - q)).lineTo(-9, max(0.5, zc - q - 0.9))
    elif style == "leaf":
        w = w.lineTo(15, 7).threePointArc((11.5, 0.62 * h), (0, h)).threePointArc((-11.5, 0.62 * h), (-15, 7))
    else:
        w = w.lineTo(15.5, 6.5).threePointArc((8.5, 0.66 * h), (-7, h)).lineTo(-11, h - 2).lineTo(-14, 5)
    return w.close().extrude(20, both=True)


def teach_paddle(p):
    """Billowed paddle on a moving deck. Pull it forward and the deck front dips."""
    h = p["paddle_height_mm"]
    # deck side view: the 45 degree front lip lands on the lid after about 1.2 mm of travel
    deck = cq.Workplane("YZ").polyline([(4, 0), (-13, 0), (-13, 3), (-15, 5), (-15, 5.8), (-13.5, 5.8), (-12.7, 5), (4, 5)]).close().extrude(10, both=True)
    R = 40.0
    shape = paddle_outline(p["paddle_style"], h + 0.5).translate((0, 0, 4.5))
    band = cyl(R, 4.5, h + 6).cut(cyl(R - 3.0, 4, h + 7)).translate((0, R - 5, 0))
    blade = band.intersect(shape)
    zt = 5 + (h - 14 - 5.5 if p["paddle_style"] == "key" else 10.5)
    word = cq.Workplane("XZ", origin=(0, 0, zt)).text("TEACH", 6.2, 8, kind="bold")
    skin = cyl(R + 1, 4.5, h + 6).cut(cyl(R - 0.6, 4, h + 7)).translate((0, R - 5, 0))
    blade = blade.cut(word.intersect(skin))
    if p["paddle_style"] == "key":
        blade = blade.cut(cq.Workplane("XZ", origin=(0, 0, 5 + h - 7.5)).circle(3.5).extrude(20, both=True))
    return deck.union(blade)


def make_brain(p):
    d = dims(p)
    s = lid(p).cut(bx(-10 - SLOT, 10 + SLOT, -13 - SLOT, 9.5, -1, LID + 1))
    s = s.union(teach_paddle(p)).union(bx(-10, 10, 3, 11, 0, p["flex_strip_mm"]))
    # pick the pilot over the board button; its screw head is the adjustable plunger
    spots = [(x, y) for x in (-6, 0, 6) for y in (-10, -5, 0)]
    return s.cut(cyl(d["pilot"] / 2, -1, 3.8, spots))


def make_button(p):
    d = dims(p)
    s = lid(p).cut(cyl(12 + SLOT, -1, LID + 1)).cut(bx(-7.6, 7.6, 0, 16.6, -1, LID + 1))
    # scooped fingertip dish, 2.2 mm deep; same 45 degree stop lip as the paddle
    R = (12.8 ** 2 + 2.2 ** 2) / 4.4
    zm = 4.8 + R - math.sqrt(R * R - 6.4 ** 2)
    pad = (cq.Workplane("XZ").moveTo(0, 0).lineTo(12, 0).lineTo(12, 3).lineTo(14, 5).lineTo(14, 6.4)
           .lineTo(13.4, 7).lineTo(12.8, 7).threePointArc((6.4, zm), (1, 4.8)).lineTo(0, 4.8).close()
           .revolve(360, (0, 0, 0), (0, 1, 0)))
    s = s.union(pad).union(bx(-7, 7, 9, 18, 0, p["flex_strip_mm"]))
    return s.cut(cyl(d["pilot"] / 2, -1, 3.4, ((0, 0), (5, 0), (-5, 0), (0, 5), (0, -5))))


def captive_knob(p):
    """Scalloped knob whose wide foot is trapped under the lid."""
    kh = 25.0                                  # [estimated] for a 20 mm encoder shaft
    k = rev([(0, 0), (14.2, 0), (14.5, 0.3), (14.5, 0.8), (13, 2.3), (13, kh - 1), (12, kh), (0, kh)])
    # hollow clears the encoder body and bushing [estimated]
    k = k.cut(rev([(0, -1), (10.2, -1), (10.2, 3), (3.8, 9.4), (3.8, 10), (0, 10)]))
    for i in range(6):
        k = k.cut(spin(cyl(5, 4, kh + 1, ((16.5, 0),)), 30 + 60 * i))
    rs = p["encoder_shaft_mm"] / 2 + 0.1
    flat = rs - p["encoder_shaft_mm"] * 0.25 + 0.05   # [estimated] 4.5 mm across the flat
    bore = cyl(rs, 9.5, 22.5).cut(bx(flat - (rs - p["encoder_shaft_mm"] / 2), 9, -9, 9, 9, 23))
    return k.cut(bore).cut(bx(3, 14, -0.8, 0.8, kh - 0.8, kh + 1))


def make_knob(p):
    g = p["print_gap_mm"]
    s = lid(p).cut(rev([(0, -1), (14.5 + g, -1), (14.5 + g, 1.0), (13 + g, 2.5), (13 + g, 4), (0, 4)]))
    for i in range(8):   # dial marks
        s = s.cut(spin(bx(15.6, 18.3, -0.5, 0.5, LID - 0.5, LID + 1), 45 * i))
    s = s.union(captive_knob(p))
    for i in range(3):   # break-away webs: the first firm twist frees the knob
        s = s.union(spin(bx(13.5, 15.2 + g, -0.6, 0.6, 0, BRK), 30 + 120 * i))
    return s


def octa(a0, a1, z0, z1):
    k = 2 / math.cos(math.pi / 8)
    f = cq.Workplane("XY", origin=(0, 0, z0)).polygon(8, a0 * k)
    s = f.extrude(z1 - z0) if a0 == a1 else f.workplane(offset=z1 - z0).polygon(8, a1 * k).loft(ruled=True)
    return spin(s, 22.5)


def arch_outline(t):
    """Pointed window outline grown by t with sharp mitred corners."""
    y, z = 3.4 + t, 11.8 + 0.3977 * t
    return [(-y, 4.6 - t), (y, 4.6 - t), (y, z), (0, 15.4 + 1.4565 * t), (-y, z)]


def make_light(p):
    """Raised lantern: thick frame, eight thin arched windows, self-supporting roof."""
    s = lid(p).union(octa(14, 14, 0, 18)).union(octa(14, 4, 18, 28)).union(octa(4, 4, 28, 31))
    # windows are 0.8 mm deep with 45 degree splayed edges, so every edge backs onto
    # the thick frame; the wall behind each window is lantern_wall_mm
    x0 = 14 - 0.8
    a = x0 - p["lantern_wall_mm"]
    zr = 18 - (a - 11.4)          # keeps the 45 degree roof 1.8 mm thick
    s = s.cut(octa(a, a, -1, zr)).cut(octa(a, 1.4, zr, zr + a - 1.4))
    arch = (cq.Workplane("YZ", origin=(x0, 0, 0)).polyline(arch_outline(0)).close()
            .workplane(offset=1.2).polyline(arch_outline(1.2)).close().loft(ruled=True))
    for i in range(8):
        s = s.cut(spin(arch, 45 * i))
    return s


def make_sensor(p):
    """Listening horn: low in front for a hand, high at the back, open hole for the sensor."""
    s = lid(p).union(rev([(0, 0), (9.5, 0), (9.5, LID), (18.5, 11.4), (18.5, 21), (0, 21)]))
    s = s.cut(rev([(0, -1), (5, -1), (5, 1.3), (16, 12.3), (16, 25), (0, 25)]))
    # flat rims front and back, sloping only along the sides, so no edge thins to a knife
    return s.cut(cq.Workplane("YZ").polyline([(-20, 13), (-7, 13), (7, 21), (7, 30), (-20, 30)]).close().extrude(25, both=True))


def make_base(p):
    """Stage for the blocks: keyed pegs, low rim and the teaching steps on the front apron."""
    w = p["base_cols"] * p["grid_mm"] + 0.8
    dy = ROWS * p["grid_mm"] + 0.8
    rim, apron = 2.4, 12.0
    ow, od = w + 2 * rim, dy + 2 * rim
    s = bx(-ow / 2, ow / 2, -od / 2 - apron, od / 2, 0, 2.4).edges("|Z").fillet(4)
    ring = bx(-ow / 2, ow / 2, -od / 2, od / 2, 1, 4.8).edges("|Z").fillet(4).cut(bx(-w / 2, w / 2, -dy / 2, dy / 2, 0, 6).edges("|Z").fillet(3.2))
    s = s.union(ring)
    peg = rev([(0, 2), (3, 2), (3, 3.7), (2.4, 4.3), (0, 4.3)])   # 0.3 mm per side in the shell
    for cx, cy in cells(p):
        for x, y in PEGS:
            s = s.union(peg.translate((cx + x, cy + y, 0)))
    word = cq.Workplane("XY", origin=(0, -od / 2 - apron / 2, 1.8)).text("FLIP > DO > SET > FLIP", 6.5, 2, kind="bold")
    return s.cut(word)


def cells(p):
    g, n = p["grid_mm"], p["base_cols"]
    return [((i - (n - 1) / 2) * g, (j - 0.5) * g) for j in range(ROWS) for i in range(n)]


def make_blank(p):
    """One-piece remix block, printed face down, open underneath."""
    d = dims(p)
    half = d["W"] / 2
    s = slab(d["W"], d["H"]).faces("<Z").edges().chamfer(0.6)
    s = s.cut(slab(d["W"] - 2 * WALL, d["H"], 2.0).translate((0, 0, LID)))
    s = s.union(cyl(3.1, 1, d["H"], corners()))
    pads, pockets = magnet_bosses(d, True)
    s = s.union(pads)
    for a in (0, 90, 180, 270):
        s = s.cut(spin(bx(half - 8, half + 1, -4, 4, LID, LID + 4.5), a))
    s = s.cut(pockets).cut(cyl(d["pilot"] / 2, d["H"] - 9, d["H"] + 1, corners()))
    # N marks: +X, and -Y here because the block turns over about X
    s = s.cut(plus_mark(12.8, 0, LID - 0.6, LID + 0.01)).cut(plus_mark(0, -12.8, LID - 0.6, LID + 0.01))
    if p["top_style"] == "custom":
        s = s.cut(cyl(10, -1, LID + 1))
        ring = [(13.4 * math.cos(math.radians(a)), 13.4 * math.sin(math.radians(a))) for a in (30, 60, 120, 150, 210, 240, 300, 330)]
        s = s.cut(cyl(d["pilot"] / 2, -1, LID + 1, ring))
    return s


def parts(p):
    key = tuple(sorted(p.items()))
    if key not in _cache:
        _cache[key] = {
            "block_shell": make_shell(p), "top_brain": make_brain(p), "top_button": make_button(p),
            "top_knob": make_knob(p), "top_light": make_light(p), "top_sensor": make_sensor(p),
            "base_plate": make_base(p), "blank_block": make_blank(p)}
    return _cache[key]


def build(p):
    q = parts(p)
    pitch = p["grid_mm"] + 6
    vals = [q["base_plate"].translate((0, -46, 0)).val()]
    names = ["top_brain", "top_button", "top_knob", "top_light", "block_shell", "blank_block", "top_sensor"]
    for i, n in enumerate(names):
        row = i // 4
        x = (i % 4 - (1.5 if row == 0 else 1.0)) * pitch
        vals.append(q[n].translate((x, 26 + row * pitch, 0)).val())
    return cq.Workplane("XY").newObject([cq.Compound.makeCompound(vals)])


def assembled(p):
    q, d = parts(p), dims(p)
    c, n = cells(p), p["base_cols"]
    spots = {"top_brain": c[0], "top_button": c[1], "top_knob": c[2], "top_light": c[n], "top_sensor": c[n + 1]}
    out = {"base_plate": q["base_plate"]}
    # the one shell file is printed five times
    out["block_shell"] = cq.Workplane("XY").newObject([cq.Compound.makeCompound(
        [q["block_shell"].translate((x, y, 2.4)).val() for x, y in spots.values()])])
    for name, (x, y) in spots.items():
        out[name] = q[name].translate((x, y, 2.4 + d["Hs"]))
    bx0, by0 = c[n + 2]
    out["blank_block"] = q["blank_block"].rotate((0, 0, 0), (1, 0, 0), 180).translate((bx0, by0, 2.4 + d["H"]))
    return out


_p = {k: v["value"] for k, v in PARAMS.items()}
_d = dims(_p)
print("magnet pause: shell z", round(_d["c1"], 2), " blank z", round(_d["H"] - _d["c0"], 2), " cover", _d["cover"])
