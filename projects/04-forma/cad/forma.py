# Forma: Forma Deck shuffled-leaf desk lamp
# Designed by Tinker AI (Harness Labs). Run 2027-01-01-engineer-335ae5.
# SPDX-FileCopyrightText: 2027 Harness Labs
# SPDX-License-Identifier: CERN-OHL-P-2.0
import cadquery as cq
import math

# FORMA / "Deck": every joint is a shuffled deck of loose leaves on one bolt.
# Comment tags: [cited] = datasheet, [estimated] = my choice, [UNCONFIRMED] = measure first.


def S(v, lo, hi, unit, label, group, step, desc, integer=False):
    return {"value": v, "min": lo, "max": hi, "unit": unit, "label": label, "group": group,
            "step": step, "integer": integer, "description": desc}


PARAMS = {
    "arm_length_mm": S(175, 120, 220, "mm", "Arm length, pivot to pivot", "Size", 5, "Length of each arm between its two bolts."),
    "arm_count": S(2, 1, 2, "", "Number of arms", "Size", 1, "One arm uses arm_lower only; two arms use both.", True),
    "bolt_diameter_mm": S(5, 4, 6, "mm", "Hinge bolt diameter", "Fit", 1, "Nominal bolt size; the hole is 0.4 mm larger."),
    "head_length_mm": S(160, 120, 210, "mm", "Lamp head length", "Size", 5, "Overall length of the light bar."),
    "base_diameter_mm": S(160, 150, 220, "mm", "Base diameter", "Size", 5, "Grows by itself if the tipping margin would fall below 1.5."),
    "leaf_count": S(5, 3, 9, "", "Leaves per joint", "Style", 2, "Odd number: 3 is lean, 9 is chunky. More leaves, more rubbing faces.", True),
    "leaf_thickness_mm": S(3.0, 2.4, 3.2, "mm", "Leaf thickness", "Style", 0.2, "Thickness of each card in the joint."),
    "fit_clearance_mm": S(0.3, 0.2, 0.5, "mm", "Fit clearance per side", "Fit", 0.05, "Side clearance that lets leaves float; slot height uses half of it."),
    "weight_diameter_mm": S(120, 118, 130, "mm", "Steel weight diameter", "Fit", 1, "UNCONFIRMED: measure the diameter of your steel disc."),
    "weight_thickness_mm": S(12, 11, 14, "mm", "Steel weight thickness", "Fit", 0.5, "UNCONFIRMED: measure the thickness of your steel disc."),
    "channel_width_mm": S(17.5, 12, 24, "mm", "LED channel width", "Fit", 0.1, "UNCONFIRMED: measure the outside width of the aluminum channel."),
    "channel_height_mm": S(8, 6, 14, "mm", "LED channel height", "Fit", 0.1, "UNCONFIRMED: measure the channel height with its diffuser fitted."),
    "encoder_hole_mm": S(7.3, 6.5, 9.5, "mm", "Encoder panel hole", "Fit", 0.1, "UNCONFIRMED: measure the encoder's threaded neck and add 0.3 mm."),
    "shaft_flat_mm": S(4.5, 4.0, 6.0, "mm", "Encoder shaft across the flat", "Fit", 0.1, "UNCONFIRMED: measure flat to round side; 6 means a plain round shaft."),
    "mosfet_length_mm": S(34, 20, 36, "mm", "MOSFET board length", "Fit", 0.5, "UNCONFIRMED: measure the longer side of the MOSFET board."),
    "mosfet_width_mm": S(17, 12, 24, "mm", "MOSFET board width", "Fit", 0.5, "UNCONFIRMED: measure the shorter side of the MOSFET board."),
    "usb_width_mm": S(20, 9, 24, "mm", "USB-C board width", "Fit", 0.5, "UNCONFIRMED: measure the board edge that carries the socket."),
    "usb_length_mm": S(20, 10, 26, "mm", "USB-C board length", "Fit", 0.5, "UNCONFIRMED: measure from the socket edge to the back edge."),
}

LEAF_R = 21.0       # [estimated] half-a disc radius; half-b is 1.5 smaller so the stripes step
GAP = 23.0          # [estimated] pivot to socket face: 2 mm clear of the leaf rim
ENGAGE = 22.0       # [estimated] depth of each keyed slot
END = 2.5           # [estimated] solid wall behind each slot
ARM_H = 20.0        # [estimated] socket height
TAIL_A, TAIL_B = 14.0, 11.0  # [estimated] different tail heights so a leaf can't go in the wrong side
PIN_D = 2.1         # [estimated] hole for a 1.75 mm filament pin
PIN_X = GAP + 12.0  # [estimated] retaining pin position from the pivot
LEAF_GAP = 0.1      # [estimated] modelled air between leaves before tightening
ESP_L, ESP_W = 21.0, 17.8    # [cited] Seeed XIAO ESP32C3
ENC_W, ENC_D = 11.7, 12.0    # [cited] Alps EC11E body
SHAFT_D, SHAFT_L = 6.0, 20.0  # [cited] Alps EC11E15244G1 shaft
TOP_T, WALL = 3.0, 3.4       # [estimated] base top plate and rim wall
SEAT_Z = TOP_T + GAP - 1.0   # [estimated] steel disc seat, clear of the 24.5 mm deep hinge socket
HEAD_G = 120.0      # [brief] heaviest allowed head, used for the tipping sum
RHO, STEEL = 1.24e-3, 7.85e-3  # [estimated] g/mm3: PLA printed solid, mild steel

_cache = {}


def memo(name, p, fn):
    key = (name, tuple(sorted(p.items())))
    if key not in _cache:
        _cache[key] = fn()
    return _cache[key]


def box(x0, x1, y0, y1, z0, z1):
    return cq.Workplane("XY").box(x1 - x0, y1 - y0, z1 - z0, centered=False).translate((x0, y0, z0))


def leaves_n(p):
    return max(3, min(9, int(p["leaf_count"]) // 2 * 2 + 1))


def leaf_ys(p, half):
    n, pitch = leaves_n(p), p["leaf_thickness_mm"] + LEAF_GAP
    return [(i - (n - 1) / 2.0) * pitch for i in range(0 if half == "a" else 1, n, 2)]


def socket_w(p, half):
    ys = leaf_ys(p, half)
    return max(14.0, ys[-1] - ys[0] + p["leaf_thickness_mm"] + 2 * p["fit_clearance_mm"] + 4.8)


# ---------- the deck: leaves and the slots that key them ----------
def make_leaf(p, half):
    """One card: round friction disc + keyed tail. Prints flat (FORMA-A3)."""
    t = p["leaf_thickness_mm"]
    r, h = (LEAF_R, TAIL_A) if half == "a" else (LEAF_R - 1.5, TAIL_B)
    w = cq.Workplane("XY").circle(r).extrude(t)
    w = w.union(box(0, GAP + ENGAGE - 0.5, -h / 2, h / 2, 0, t))
    w = w.faces("<Z or >Z").edges().chamfer(0.45)  # shadow line between cards
    w = w.cut(cq.Workplane("XY").circle(p["bolt_diameter_mm"] / 2 + 0.2).extrude(t))
    return w.cut(cq.Workplane("XY").center(PIN_X, 0).circle(PIN_D / 2).extrude(t))


def deck_slots(p, half, cross):
    """Cutter: pivot at the origin, slots run along +X, leaves stack along Y."""
    sw = p["leaf_thickness_mm"] / 2 + p["fit_clearance_mm"]
    h = (TAIL_A if half == "a" else TAIL_B) / 2 + p["fit_clearance_mm"] / 2
    c = cq.Workplane("XZ").center(PIN_X, 0).circle(PIN_D / 2).extrude(cross / 2 + 2, both=True)
    for y in leaf_ys(p, half):
        c = c.union(box(GAP - 1, GAP + ENGAGE, y - sw, y + sw, -h, h))
    return c


# ---------- arms ----------
def make_arm(p, upper):
    """Plain stick between two sockets: b-side at x=0, a-side at x=L. Prints flat."""
    L = p["arm_length_mm"]
    wb, wa = socket_w(p, "b") / 2, socket_w(p, "a") / 2
    waist = (12.0 if upper else 14.0) / 2   # [estimated] upper arm is slimmer
    top = 16.0 if upper else ARM_H          # [estimated] upper waist is shallower too
    x1, x4 = GAP + ENGAGE + END, L - GAP - ENGAGE - END
    tp = min(12.0, (x4 - x1) / 3)
    half = [(GAP, wb), (x1, wb), (x1 + tp, waist), (x4 - tp, waist), (x4, wa), (L - GAP, wa)]
    a = cq.Workplane("XY").polyline(half + [(x, -y) for x, y in reversed(half)]).close().extrude(ARM_H)
    a = a.faces("<Z or >Z").edges().chamfer(0.8)
    if upper:
        d = ARM_H - top
        scoop = (cq.Workplane("XZ").polyline([(x1 + 1, ARM_H + 1), (x1 + 1 + d, top), (x4 - 1 - d, top),
                                              (x4 - 1, ARM_H + 1)]).close().extrude(30, both=True))
        a = a.cut(scoop)
    # open wire groove with short bridged straps (wire goes under, 3.4 mm clear)
    g0, g1 = x1 + 1.5, x4 - 1.5
    a = a.cut(box(g0, g1, -2.5, 2.5, top - 5, ARM_H + 1))
    s0, s1 = g0 + 7, g1 - 7
    for i in range(3 if s1 - s0 > 40 else 1):
        xc = (s0 + s1) / 2 if s1 - s0 <= 40 else s0 + i * (s1 - s0) / 2
        a = a.union(box(xc - 2, xc + 2, -3.2, 3.2, top - 1.6, top))
    z = ARM_H / 2
    a = a.cut(deck_slots(p, "b", 2 * wb).translate((0, 0, z)))
    a = a.cut(deck_slots(p, "a", 2 * wa).rotate((0, 0, 0), (0, 0, 1), 180).translate((L, 0, z)))
    for i in range(2 if upper else 1):  # one dot = lower, two = upper, always at the a-side
        a = a.cut(cq.Workplane("XY").workplane(offset=ARM_H - 0.8).center(L - GAP - 6 - 6 * i, 0).circle(1.5).extrude(2))
    return a


# ---------- tipping sum (FORMA-A2) ----------
def knuckle_g(p):
    n = leaves_n(p)
    na, nb = (n + 1) // 2, (n - 1) // 2
    return RHO * (na * get("hinge_half_a", p).val().Volume() + nb * get("hinge_half_b", p).val().Volume()) + 10.0


def load_table(p):
    """(grams, mm from the base axis) with everything straight out and arms 100 % solid."""
    L, k, rows = p["arm_length_mm"], knuckle_g(p), []
    for i in range(int(p["arm_count"])):
        m = RHO * get("arm_upper" if i else "arm_lower", p).val().Volume()
        rows += [(m, (i + 0.5) * L), (k, (i + 1) * L)]
    return rows + [(HEAD_G, int(p["arm_count"]) * L + 55.0)]


def base_mass_g(p):
    return math.pi / 4 * p["weight_diameter_mm"] ** 2 * p["weight_thickness_mm"] * STEEL + 150.0


def tipping_margin(p, dia):
    r = dia / 2.0
    over = sum(m * (x - r) for m, x in load_table(p) if x > r)
    under = sum(m * (r - x) for m, x in load_table(p) if x <= r)
    return (base_mass_g(p) * r + under) / over


def base_dia(p):
    d = max(p["base_diameter_mm"], p["weight_diameter_mm"] + 24)
    while d < 248 and tipping_margin(p, d) < 1.5:
        d += 1
    return min(d, 248.0)


# ---------- base ----------
def base_h(p):
    return SEAT_Z + p["weight_thickness_mm"] + 0.5 + 4.4  # [estimated] 4.4 mm rim below the disc for the pins


def encoder_xy(p):
    r, a = base_dia(p) / 2 - WALL - 25, math.radians(-60)
    return r * math.cos(a), r * math.sin(a)


def tray(l, w, floor):
    """Shallow board corral on the inside of the top plate; returns (solid, cutter)."""
    z = TOP_T + floor
    return (box(-l / 2 - 1.9, l / 2 + 1.9, -w / 2 - 1.9, w / 2 + 1.9, TOP_T - 0.5, z + 2),
            box(-l / 2 - 0.3, l / 2 + 0.3, -w / 2 - 0.3, w / 2 + 0.3, z, z + 9))


def make_base(p):
    """Prints top face down. The steel disc drops in last and closes the electronics bay."""
    R, H = base_dia(p) / 2, base_h(p)
    Ri, rw = R - WALL, p["weight_diameter_mm"] / 2 + 0.5
    # rim: a stack of card edges, 45-degree V grooves
    pts, n = [(0, 0), (R - 2, 0), (R, 2)], int((H - 5) // 5)
    for i in range(n):
        z = 2 + (i + 1) * (H - 4) / (n + 1)  # last groove stays clear of the pin holes
        pts += [(R, z - 1.1), (R - 1.1, z), (R, z + 1.1)]
    b = cq.Workplane("XZ").polyline(pts + [(R, H), (0, H)]).close().revolve(360, (0, 0, 0), (0, 1, 0))
    b = b.cut(cq.Workplane("XY").workplane(offset=TOP_T).circle(Ri).extrude(H))
    # six spokes: stiffen the top plate, seat and centre the disc
    seat = rw - 6
    spoke = (cq.Workplane("XZ").polyline([(0, 1), (Ri + 1, 1), (Ri + 1, H - 0.6), (rw, H - 0.6), (rw, SEAT_Z),
                                          (seat, SEAT_Z), (seat - 14, 10), (0, 10)]).close().extrude(2.8, both=True))
    for i in range(6):
        b = b.union(spoke.rotate((0, 0, 0), (0, 0, 1), 30 + 60 * i))
    # a-side hinge socket, sunk into the base
    w, sx = socket_w(p, "a") / 2, TAIL_A / 2 + 3.5
    b = b.union(box(-sx, sx, -w, w, 1, ENGAGE + END))
    b = b.cut(deck_slots(p, "a", 2 * w).rotate((0, 0, 0), (0, 1, 0), -90).translate((0, 0, -GAP)))
    # board corrals
    rb = Ri - 25
    ul, uw = p["usb_length_mm"], p["usb_width_mm"]
    front = math.sqrt(Ri ** 2 - (uw / 2 + 1) ** 2) - 0.3
    spots = [(tray(ESP_W, ESP_L, 1.0), rb, 0),
             (tray(p["mosfet_width_mm"], p["mosfet_length_mm"], 1.0), rb, 120),
             (tray(ul, uw, 3.0), front - ul / 2, 180)]
    for (solid, cutter), r, ang in spots:
        solid = solid.translate((r, 0, 0)).rotate((0, 0, 0), (0, 0, 1), ang)
        cutter = cutter.translate((r, 0, 0)).rotate((0, 0, 0), (0, 0, 1), ang)
        b = b.union(solid).cut(cutter)
    # USB-C plug opening, 13 x 8 for the plug's grip [estimated]
    b = b.cut(box(-R - 1, -Ri + 2, -6.5, 6.5, TOP_T + 2.2, TOP_T + 10.2))
    # encoder: body pocket stops it turning and thins the plate to 2 mm
    ex, ey = encoder_xy(p)
    enc = box(-ENC_D / 2 - 0.3, ENC_D / 2 + 0.3, -ENC_W / 2 - 0.3, ENC_W / 2 + 0.3, 2.0, 9)
    enc = enc.union(cq.Workplane("XY").workplane(offset=-1).circle(p["encoder_hole_mm"] / 2).extrude(5))
    b = b.cut(enc.translate((ex, ey, 0)))
    # wire exit behind the hinge
    b = b.cut(cq.Workplane("XY").workplane(offset=-1).center(-sx - 6, 0).circle(3).extrude(14))
    # filament pins through the rim hold the disc in
    zp = SEAT_Z + p["weight_thickness_mm"] + 0.5 + 1.1
    pin = cq.Workplane("YZ").workplane(offset=rw - 2).center(0, zp).circle(PIN_D / 2).extrude(R - rw + 4)
    for i in range(6):
        b = b.cut(pin.rotate((0, 0, 0), (0, 0, 1), 30 + 60 * i))
    return b


# ---------- lamp head ----------
def head_sizes(p):
    cw, ch = p["channel_width_mm"] + 0.8, p["channel_height_mm"] + 0.4
    x0 = GAP + ENGAGE
    return cw, ch, x0, x0 + cw + 4.8, 3 + ch + 2.2


def channel_cut_length(p):
    return p["head_length_mm"] - 3 - 6 - 4 - PIN_D - 1.0


def make_head(p):
    """Crosswise light bar, pivot at x=0. Prints vents down, channel pocket up (ABS/ASA)."""
    L, (cw, ch, x0, x1, hb) = p["head_length_mm"], head_sizes(p)
    b = box(x0, x1, -L / 2, L / 2, 0, hb).edges("|Z").fillet(2.0)
    w = socket_w(p, "b") / 2
    s = box(GAP, x0 + 1.5, -w, w, 0, ARM_H).faces("<X").edges().chamfer(0.8)
    b = b.union(s)
    # channel pocket: slides in from one end under two 1.2 mm lips with 45-degree undersides
    xc, zt = (x0 + x1) / 2, 3 + ch
    sec = [(xc - cw / 2, 3), (xc + cw / 2, 3), (xc + cw / 2, zt), (xc + cw / 2 - 1.2, zt + 1.2), (xc + cw / 2 - 1.2, 40),
           (xc - cw / 2 + 1.2, 40), (xc - cw / 2 + 1.2, zt + 1.2), (xc - cw / 2, zt)]
    b = b.cut(cq.Workplane("XZ").polyline(sec).close().extrude(L - 3 + 5).translate((0, L / 2 + 5, 0)))
    # card-like slats: the aluminum back breathes through every gap
    n = int((L - 16) // 8)
    b = b.cut(cq.Workplane("XY").center(xc, 0).rarray(1, 8, 1, n).rect(cw - 4, 4.5).extrude(4))
    for y in (-L / 2 + 9, L / 2 - 4):  # filament pins stop the channel at both ends
        b = b.cut(cq.Workplane("YZ").workplane(offset=x0 - 1).center(y, 3 + ch / 2).circle(PIN_D / 2).extrude(x1 - x0 + 2))
    return b.cut(deck_slots(p, "b", 2 * w).translate((0, 0, ARM_H / 2)))


# ---------- knob ----------
KNOB_GAP = 2.2                      # [estimated] room for the press stroke
KNOB_H = SHAFT_L - 2.0 - KNOB_GAP + 0.3 + 2.5


def make_knob(p):
    """A fanned deck of ten-sided cards. Prints top face down."""
    n = 6
    t = KNOB_H / n
    k = cq.Workplane("XY").circle(13.5).extrude(KNOB_H)
    for i in range(n):
        card = cq.Workplane("XY").polygon(10, 31).extrude(t).faces("<Z or >Z").edges().chamfer(0.5)
        k = k.union(card.rotate((0, 0, 0), (0, 0, 1), 18 * (i % 2)).translate((0, 0, i * t)))
    bore = cq.Workplane("XY").circle(SHAFT_D / 2 + 0.1).extrude(KNOB_H)
    bore = bore.intersect(box(-4, p["shaft_flat_mm"] + 0.1 - SHAFT_D / 2, -4, 4, 0, KNOB_H))
    k = k.cut(bore.translate((0, 0, 2.5)))
    return k.cut(cq.Workplane("XY").workplane(offset=KNOB_H - 5).circle(7.5).extrude(6))  # nut room


MAKERS = {
    "base": make_base,
    "arm_lower": lambda p: make_arm(p, False),
    "arm_upper": lambda p: make_arm(p, True),
    "hinge_half_a": lambda p: make_leaf(p, "a"),
    "hinge_half_b": lambda p: make_leaf(p, "b"),
    "lamp_head": make_head,
    "control_knob": make_knob,
}


def get(name, p):
    return memo(name, p, lambda: MAKERS[name](p))


def quantities(p):
    """How many of each file to print for one lamp."""
    joints, n = int(p["arm_count"]) + 1, leaves_n(p)
    q = {k: 1 for k in MAKERS}
    q.update(hinge_half_a=joints * (n + 1) // 2, hinge_half_b=joints * (n - 1) // 2,
             arm_upper=int(p["arm_count"]) - 1)
    return q


def parts(p):
    return {k: get(k, p) for k in MAKERS}


def report(p):
    n, d = leaves_n(p), base_dia(p)
    stack = n * p["leaf_thickness_mm"] + 2 + p["bolt_diameter_mm"] + 2
    bolt = [b for b in (16, 20, 25, 30, 35, 40, 45, 50) if b >= stack][0]
    nm = sum(m * x for m, x in load_table(p)) * 9.81e-6
    print("Print quantities:", quantities(p))
    print("Base diameter used %.0f mm, tipping margin %.2f (needs 1.5)" % (d, tipping_margin(p, d)))
    if tipping_margin(p, d) < 1.5:
        print("WARNING: tipping margin is below 1.5. Shorten the arms or use a heavier disc.")
    print("Bolt M%g x %d, LED channel cut to %.0f mm" % (p["bolt_diameter_mm"], bolt, channel_cut_length(p)))
    print("Base joint load %.2f Nm; est. bolt tension %.0f N (friction 0.2, 13 mm radius assumed)"
          % (nm, nm / (0.2 * (n - 1) * 0.013)))
    print("Solid grams:", {k: round(RHO * get(k, p).val().Volume(), 1) for k in MAKERS})


def build(p):
    report(p)
    items = []
    for k in ("base", "lamp_head", "arm_lower", "arm_upper", "control_knob", "hinge_half_a", "hinge_half_b"):
        o = get(k, p)
        if k not in ("base", "lamp_head", "control_knob"):
            o = o.rotate((0, 0, 0), (0, 0, 1), 90)
        items.append(o)  # one of each file; quantities() says how many leaves to print
    out, x, y, row, width = [], 0.0, 0.0, 0.0, 330.0 + max(0.0, base_dia(p) - 160)
    for o in items:
        bb = o.val().BoundingBox()
        if x > 0 and x + bb.xlen > width:
            x, y, row = 0.0, y + row + 6, 0.0
        out.append(o.translate((x - bb.xmin, y - bb.ymin, 0)).val())
        x, row = x + bb.xlen + 6, max(row, bb.ylen)
    c = cq.Compound.makeCompound(out)
    bb = c.BoundingBox()
    return cq.Workplane(obj=c.translate(cq.Vector(-bb.center.x, -bb.center.y, 0)))


def place(o, ang, at):
    """Swing a part lying along +X up to `ang` degrees and move its pivot to `at`."""
    return o.rotate((0, 0, 0), (0, 1, 0), -ang).translate(at)


def assembled(p):
    Hb, L, two = base_h(p), p["arm_length_mm"], int(p["arm_count"]) == 2
    angles = [108, 12] if two else [62]   # display pose
    flip = lambda o: o.rotate((0, 0, 0), (1, 0, 0), 180)
    out = {"base": flip(get("base", p)).translate((0, 0, Hb))}
    ex, ey = encoder_xy(p)
    out["control_knob"] = flip(get("control_knob", p)).translate((ex, -ey, Hb + KNOB_GAP + KNOB_H))
    decks, at, back = {"a": [], "b": []}, (0.0, 0.0, Hb + GAP), -90

    def deck(point, ang_a, ang_b):
        for half, ang in (("a", ang_a), ("b", ang_b)):
            one = get("hinge_half_" + half, p).rotate((0, 0, 0), (1, 0, 0), 90)
            for yy in leaf_ys(p, half):
                card = one.translate((0, yy + p["leaf_thickness_mm"] / 2, 0))
                decks[half].append(place(card, ang, point).val())

    for name, ang in zip(("arm_lower", "arm_upper"), angles):
        deck(at, back, ang)
        out[name] = place(get(name, p).translate((0, 0, -ARM_H / 2)), ang, at)
        a = math.radians(ang)
        at, back = (at[0] + L * math.cos(a), 0.0, at[2] + L * math.sin(a)), ang + 180
    deck(at, back, 0)
    out["lamp_head"] = flip(get("lamp_head", p).translate((0, 0, -ARM_H / 2))).translate(at)
    for half in ("a", "b"):
        out["hinge_half_" + half] = cq.Workplane(obj=cq.Compound.makeCompound(decks[half]))
    return out
