# Tinker Pocket Pet: Tinker Pocket Pet: Hold My Paw
# Designed by Tinker AI (Harness Labs). Run 2027-01-01-engineer-b356ab.
# SPDX-FileCopyrightText: 2027 Harness Labs
# SPDX-License-Identifier: CERN-OHL-P-2.0
import cadquery as cq
import math

# TINKER POCKET PET - "Hold My Paw" (USB-powered version)
# Device axes: X = width (+X is the paw side), Y = length (-Y is the USB end), Z = depth (screen faces +Z).
# No board has been measured. Every board size below is estimated or an unconfirmed lead.


def num(v, lo, hi, step, unit, group, label, desc):
    return {"value": v, "min": lo, "max": hi, "step": step, "unit": unit, "group": group,
            "label": label, "description": desc}


PARAMS = {
    "board_length_mm": num(45.2, 42, 50, 0.1, "mm", "Fit", "Board length",
        "UNCONFIRMED: measure the longest outside edge of your V2 board, without buttons."),
    "board_width_mm": num(37.6, 35, 42, 0.1, "mm", "Fit", "Board width",
        "UNCONFIRMED: measure the short outside edge of your V2 board, without buttons."),
    "board_stack_mm": num(13.0, 12, 16, 0.1, "mm", "Fit", "Board thickness",
        "UNCONFIRMED: measure from the glass to the tallest point on the back."),
    "glass_gap_mm": num(0.3, 0.2, 0.6, 0.05, "mm", "Fit", "Gap around the glass",
        "Clearance between the glass and the faceplate, at each edge and in front."),
    "screen_length_mm": num(34.94, 30, 38, 0.1, "mm", "Fit", "Lit screen length",
        "UNCONFIRMED: measure the lit area along the long side."),
    "screen_width_mm": num(28.7, 24, 32, 0.1, "mm", "Fit", "Lit screen width",
        "UNCONFIRMED: measure the lit area along the short side."),
    "screen_shift_mm": num(0.0, -2, 2, 0.1, "mm", "Fit", "Lit screen offset",
        "UNCONFIRMED: measure how far the lit area sits from the board's centre, away from USB."),
    "button_offset_mm": num(6.0, -12, 12, 0.1, "mm", "Fit", "Button position",
        "UNCONFIRMED: measure from the board's centre to the BOOT button, plus is away from USB."),
    "button_proud_mm": num(0.6, 0.2, 1.2, 0.05, "mm", "Fit", "Button height",
        "UNCONFIRMED: measure how far the side button sticks out past the board edge."),
    "usb_offset_mm": num(0.0, -6, 6, 0.1, "mm", "Fit", "USB-C position",
        "UNCONFIRMED: measure from the board's centreline to the middle of the USB-C port."),
    "usb_depth_mm": num(8.0, 7, 10, 0.1, "mm", "Fit", "USB-C depth",
        "UNCONFIRMED: measure from the glass back to the middle of the USB-C port."),
    "insert_hole_mm": num(3.6, 3.2, 4.2, 0.1, "mm", "Print", "Insert hole",
        "UNCONFIRMED: measure or look up the hole your M2.5 heat-set inserts need."),
    "arm_thick_mm": num(1.8, 1.2, 2.2, 0.1, "mm", "Style", "Paw spring thickness",
        "Thicker makes the paw firmer to squeeze."),
    "wall_mm": num(2.0, 1.8, 3.0, 0.1, "mm", "Size", "Shell wall",
        "Wall thickness of the three shells."),
    "shell_style": {"value": "creature", "choices": ["round", "square", "creature"], "unit": "",
        "group": "Style", "label": "Shell shown", "description": "Which shell the assembled pet wears."},
    "paw_style": {"value": "mitten", "choices": ["mitten", "claw", "flipper", "robot"], "unit": "",
        "group": "Style", "label": "Paw", "description": "Whose hand you hold when you talk."},
    "name_text": {"value": "", "unit": "", "group": "Style", "label": "Name",
        "description": "Raised on the paw's wristband. Up to 5 letters print best."},
}

FIT = 0.35          # estimated: shell-to-frame clearance per side
BOARD_FIT = 0.35    # estimated: board-to-frame clearance per side
LIP = 2.0           # estimated: faceplate thickness over the glass border
FACE_D = 6.6        # LIP + room for a 5.0 mm insert hole with 1.6 mm closed in front
INSERT_D = 5.0      # estimated: hole depth for a 4 mm long insert
CLAMP = 7.4         # M2.5 x 12 screw: 7.4 mm clamped, 4.6 mm in the boss, 0.4 mm spare
SCREW_D, HEAD_D = 2.9, 5.2   # estimated: M2.5 clearance and head recess
CORNER = 4.0        # frame corner radius, concentric with the screws
TRAVEL = 0.8        # estimated: paw movement before the frame stops it
BTN_GAP = 0.4       # estimated: rest gap between paw nub and board button
STOP_WALL = 1.6     # frame wall that takes the squeeze
ARM_H, FOOT_H = 4.7, 5.0
PAW_W, BAND, HAND = 18.0, 5.0, 6.5
PAW_H = 9.6
USB_W, USB_H = 13.5, 7.4     # estimated: room for a USB-C plug's moulded grip
_CACHE = {}


def dims(p):
    """Every derived position, in device coordinates."""
    d = {}
    hx, hy = p["board_width_mm"] / 2, p["board_length_mm"] / 2
    d["hx"], d["hy"] = hx, hy
    d["zf0"] = p["wall_mm"] + 0.4                 # back of frame
    d["floor"] = d["zf0"] + 2.0
    glass = d["floor"] + 0.3 + p["board_stack_mm"]
    d["lip"] = glass + p["glass_gap_mm"]
    d["D"] = d["lip"] + LIP                       # front of device
    d["zp"] = d["D"] - FACE_D                     # faceplate / frame joint
    d["relief"] = hx + p["button_proud_mm"] + 0.3
    d["stop"] = d["relief"] + STOP_WALL           # hard-stop face
    d["ax0"] = d["stop"] + TRAVEL
    d["ax1"] = d["ax0"] + p["arm_thick_mm"]
    cx = d["ax1"] + 0.3
    d["cx"] = cx                                  # frame half width
    d["ys"] = hy + p["glass_gap_mm"] + 1.6 + p["insert_hole_mm"] / 2
    d["ys"] = max(d["ys"], hy + 0.4 + 3.2)
    d["xs"] = cx - CORNER
    d["cy"] = d["ys"] + CORNER
    d["za"] = d["zp"] - FOOT_H - 0.05             # underside of paw arm
    d["f"] = FIT + p["wall_mm"] / 2               # faceplate body offset from frame
    d["bump_out"] = d["f"] + 0.15 + 2.6           # bumper outside offset
    out = max(d["bump_out"], FIT + p["wall_mm"] + 0.2)
    d["px"] = cx + out + TRAVEL + 0.4             # paw starts here
    d["tip"] = d["px"] + BAND + HAND
    d["by"] = p["button_offset_mm"]
    d["s"] = -1 if d["by"] >= 0 else 1            # arm anchors at the far end: longer spring
    d["zu"] = glass - p["usb_depth_mm"]
    return d


def box(x0, x1, y0, y1, z0, z1):
    return cq.Workplane("XY").box(x1 - x0, y1 - y0, z1 - z0, centered=False).translate((x0, y0, z0))


def rrect(hx, hy, r, z0, z1):
    return cq.Workplane("XY").rect(2 * hx, 2 * hy).extrude(z1 - z0).edges("|Z").fillet(r).translate((0, 0, z0))


def cyl(x, y, r, z0, z1):
    return cq.Workplane("XY").center(x, y).circle(r).extrude(z1 - z0).translate((0, 0, z0))


def capsule(x1, y1, r1, x2, y2, r2, z0, z1, ch=0.0):
    """Tapered rounded limb: used for paws, ears, feet, tail and bumper guards."""
    L = math.hypot(x2 - x1, y2 - y1)
    if L <= abs(r1 - r2) + 0.01:
        w = cq.Workplane("XY").center(x1, y1).circle(max(r1, r2))
    else:
        t, a = math.atan2(y2 - y1, x2 - x1), math.acos((r1 - r2) / L)

        def pt(x, y, r, ang):
            return (x + r * math.cos(ang), y + r * math.sin(ang))
        w = (cq.Workplane("XY").moveTo(*pt(x1, y1, r1, t + a))
             .threePointArc(pt(x1, y1, r1, t + math.pi), pt(x1, y1, r1, t - a))
             .lineTo(*pt(x2, y2, r2, t - a))
             .threePointArc(pt(x2, y2, r2, t), pt(x2, y2, r2, t + a)).close())
    b = w.extrude(z1 - z0)
    if ch > 0:
        b = b.faces(">Z").edges().chamfer(min(ch, 0.7 * min(r1, r2)))
    return b.translate((0, 0, z0))


def paw_icon(x, y, k, z0, z1):
    """Little paw print: 'hold here to talk' on the face, sound vents on the back."""
    b = capsule(x, y - 1.3 * k, 1.5 * k, x, y - 0.9 * k, 1.7 * k, z0, z1)
    for a in (-60, -20, 20, 60):
        b = b.union(cyl(x + 3.3 * k * math.sin(math.radians(a)),
                        y - 1.0 * k + 3.3 * k * math.cos(math.radians(a)), 0.75 * k, z0, z1))
    return b


def snap_wedge(d, sx, grow):
    """45-degree bump on the frame's spring tongue, or the matching dimple in the shell."""
    c, e, z = d["cx"], FIT + 0.55, d["zf0"] + 2.75
    h = e + 0.3 + 0.4
    w = (cq.Workplane("XZ").polyline([(c - 0.4, z - h - grow), (c + e + grow, z - 0.3),
         (c + e + grow, z + 0.3), (c - 0.4, z + h + grow)]).close().extrude(-(6 + 2 * grow))
         .translate((0, 2 - grow, 0)))
    return w if sx > 0 else w.mirror("YZ")


def usb_cut(d, p, y_in):
    u = p["usb_offset_mm"]
    z1 = d["zu"] + USB_H / 2
    top = z1 if z1 > d["zp"] + 0.2 else d["zp"]
    return box(u - USB_W / 2, u + USB_W / 2, -d["cy"] - 20, y_in, d["zu"] - USB_H / 2, top)


def make_frame(d, p):
    f = rrect(d["cx"], d["cy"], CORNER, d["zf0"], d["zp"])
    f = f.cut(box(-d["hx"] - BOARD_FIT, d["hx"] + BOARD_FIT, -d["hy"] - BOARD_FIT, d["hy"] + BOARD_FIT,
                  d["floor"], d["zp"] + 1))
    # open back: lets the speaker and heat reach the paw-print vents
    f = f.cut(rrect(d["hx"] - 4, d["hy"] - 4, 4, d["zf0"] - 1, d["floor"] + 1))
    # the proud side buttons pass this relief as the board drops in
    f = f.cut(box(d["hx"], d["relief"], -17, 17, d["floor"], d["zp"] + 1))
    # layer-aligned spring tongues hold the shell
    slot = max(0.9, d["cx"] - d["stop"] - 2.0)
    ztop = d["za"] - 0.3
    for sx in (1, -1):
        cuts = (box(d["stop"], d["stop"] + slot, -15, 11, d["zf0"] - 1, d["zp"] + 1)
                .union(box(d["stop"], d["cx"] + 1, 10, 11, d["zf0"] - 1, d["zp"] + 1))
                .union(box(d["stop"], d["cx"] + 1, -15, 11, ztop, d["zp"] + 1)))
        f = f.cut(cuts if sx > 0 else cuts.mirror("YZ"))
        f = f.union(snap_wedge(d, sx, 0))
    # paw-arm channel and its seat around one corner screw
    s, yin = d["s"], d["ys"] - 3.4
    a, b = sorted((s * yin, d["by"] - s * 5.3))
    f = f.cut(box(d["stop"], d["cx"] + 1, a, b, ztop, d["zp"] + 1))
    a, b = sorted((s * yin, s * (d["cy"] + 1)))
    f = f.cut(box(d["xs"], d["cx"] + 1, a, b, d["za"], d["zp"] + 1))
    f = f.cut(cyl(d["xs"], s * d["ys"], 3.4, d["za"], d["zp"] + 1))
    # nub window: wall either side is the hard stop
    f = f.cut(box(d["hx"], d["stop"] + 1, d["by"] - 2.7, d["by"] + 2.7, ztop, d["zp"] + 1))
    for sx in (1, -1):
        for sy in (1, -1):
            f = f.cut(cyl(sx * d["xs"], sy * d["ys"], SCREW_D / 2, d["zf0"] - 1, d["zp"] + 1))
            f = f.cut(cyl(sx * d["xs"], sy * d["ys"], HEAD_D / 2, d["zf0"] - 1, d["zp"] - CLAMP))
    return f.cut(usb_cut(d, p, -d["hy"] + 1))


def make_face(d, p):
    g = p["glass_gap_mm"]
    fx, fy = d["cx"] + d["f"], d["cy"] + d["f"]
    r = CORNER + d["f"]
    f = rrect(fx, fy, r, d["zp"], d["D"] - 1)
    f = f.union(rrect(fx + 1.2, fy + 1.2, r + 1.2, d["D"] - LIP, d["D"]).faces(">Z").edges().chamfer(0.7))
    f = f.cut(box(-d["hx"] - g, d["hx"] + g, -d["hy"] - g, d["hy"] + g, d["zp"] - 1, d["lip"]))
    # window: lit area + 0.5 mm each side, always leaving a lip over the glass
    wx = min(p["screen_width_mm"] / 2 + 0.5, d["hx"] - 2.0)
    wy = min(p["screen_length_mm"] / 2 + 0.5, d["hy"] - 2.0)
    room = d["hy"] - 2.0 - wy
    sh = max(-room, min(room, p["screen_shift_mm"]))
    f = f.cut(rrect(wx, wy, 1.5, d["lip"] - 1, d["D"] + 1).translate((0, sh, 0)))
    bevel = (cq.Workplane("XY").rect(2 * wx, 2 * wy).workplane(offset=1.2)
             .rect(2 * wx + 2.4, 2 * wy + 2.4).loft(combine=True).translate((0, sh, d["D"] - 1.2)))
    f = f.cut(bevel)
    for sx in (1, -1):
        for sy in (1, -1):   # closed bosses: screw tips never come out
            f = f.cut(cyl(sx * d["xs"], sy * d["ys"], p["insert_hole_mm"] / 2, d["zp"] - 1, d["zp"] + INSERT_D))
    f = f.cut(paw_icon((wx + 1.2 + fx + 0.5) / 2, d["by"], 0.95, d["D"] - 0.6, d["D"] + 1))
    return f.cut(usb_cut(d, p, -d["hy"] + 0.5))


def make_shell(d, p, style):
    w, top = p["wall_mm"], d["zp"] - 0.15
    ix, iy, ir = d["cx"] + FIT, d["cy"] + FIT, CORNER + FIT
    ox, oy = ix + w, iy + w
    if style == "round":      # pebble: sides bulge 3 mm past the flat body
        a, b, n, pts = ox + 3, oy + 3, 4.5, []
        for i in range(40):
            t = 2 * math.pi * i / 40
            q = (abs(math.cos(t) / a) ** n + abs(math.sin(t) / b) ** n) ** (-1 / n)
            pts.append((q * math.cos(t), q * math.sin(t)))
        o = cq.Workplane("XY").spline(pts, periodic=True).close().extrude(top)
        o = o.faces("<Z").edges().chamfer(2.6)
    elif style == "square":   # building block: tight corners, faceted back, grip grooves
        o = rrect(ox + 1.2, oy + 1.2, 2.4, 0, top).faces("<Z").edges().chamfer(1.6)
        for y in (-22, -18, -14, 14, 18, 22):
            o = o.cut(box(-ox - 3, -ox - 0.2, y - 0.7, y + 0.7, -1, top + 1))
    else:                     # creature: ears, feet and a tail break the outline
        o = rrect(ox, oy, ir + w, 0, top).faces("<Z").edges().chamfer(1.2)
        for sx in (1, -1):
            ex = ox - 10.5
            o = o.union(capsule(sx * ex, oy - 4, 8.5, sx * (ex + 5), oy + 13, 2.6, 0, 9, 1.2))
            o = o.cut(capsule(sx * (ex + 1.5), oy + 5, 2.8, sx * (ex + 4.2), oy + 11, 1.2, 7.4, 12))
            o = o.union(capsule(sx * (ox - 6), -oy + 3, 5.5, sx * (ox - 5), -oy - 2.5, 5.0, 0, 10, 1.2))
        trail = [(-ox + 3, -19, 4.5), (-ox - 6, -17, 3.8), (-ox - 10, -10, 3.3), (-ox - 8, -4, 2.6)]
        for u, v in zip(trail[:-1], trail[1:]):
            o = o.union(capsule(u[0], u[1], u[2], v[0], v[1], v[2], 0, 8, 1.0))
    o = o.cut(rrect(ix, iy, ir, w, top + 5))
    for sx in (1, -1):
        o = o.cut(snap_wedge(d, sx, 0.2))
    # slot for the wrist, open at the front so the shell slides on from behind
    o = o.cut(box(d["cx"] - 2, d["cx"] + 20, d["by"] - 5, d["by"] + 5, d["za"] - 0.4, top + 5))
    # cradle so the plump paw never rubs a bulging shell
    o = o.cut(box(ox + 0.2, ox + 20, d["by"] - 10.2, d["by"] + 10.2, d["za"] - 0.5, top + 5))
    o = o.cut(paw_icon(0, 0, 3.4, -1, w + 1))
    return o.cut(usb_cut(d, p, -d["hy"] - 1))


def paw_shape(style):
    """The hand you hold. Local axes: x = 0 at the wrist, y centred on the button, z = 0 on the bed."""
    R, h = BAND + HAND, PAW_H
    if style == "claw":
        b = capsule(3.5, -3.5, 5.5, 3.5, 3.5, 5.5, 0, h, 1.0)
        for y in (-6, 0, 6):
            b = b.union(capsule(6.0, y, 2.5, R - 1.1, y * 1.12, 1.1, 0, h - 1, 0.8))
    elif style == "flipper":
        b = capsule(2, -1.5, 5.5, R - 6.5, 2.5, 6.5, 0, h, 1.0)
        for y in (-0.6, 2.5, 5.6):
            b = b.cut(box(BAND + 1.2, R - 1.6, y - 0.6, y + 0.6, h - 1.2, h + 1))
    elif style == "robot":
        b = box(0, 7.5, -8, 8, 0, h)
        for s in (1, -1):
            a, c = sorted((s * 4.2, s * 9))
            b = b.union(box(4, R, a, c, 0, h).edges("|Z").chamfer(1.2))
    else:                     # mitten: one big lobe, a thumb, and two toe creases
        b = capsule(3.5, -2.2, 6.6, R - 6.8, -2.2, 6.8, 0, h, 1.2)
        b = b.union(capsule(2, 5.0, 3.6, 7.2, 6.5, 2.5, 0, h - 1, 1.0))
        for y in (-4.6, 0.2):
            b = b.cut(box(R - 3.4, R + 1, y - 0.6, y + 0.6, h - 2.4, h + 1))
    b = b.intersect(box(0, R, -PAW_W / 2, PAW_W / 2, 0, h))
    band = box(0, BAND, -PAW_W / 2, PAW_W / 2, 0, h + 0.8).edges("|Z").chamfer(0.6)
    return b.union(band)


def add_name(b, text):
    """Raised name along the wristband, shrunk only if it would overrun the band."""
    text = str(text).strip()
    if not text:
        return b
    size = 4.4
    for _ in range(2):
        t = cq.Workplane("XY").text(text, size, 0.9, kind="bold")
        bb = t.val().BoundingBox()
        k = min(1.0, (PAW_W - 1.6) / max(bb.xlen, 0.1), (BAND - 0.8) / max(bb.ylen, 0.1))
        if k > 0.995:
            break
        size *= k * 0.99
    t = t.translate((-(bb.xmin + bb.xmax) / 2, -(bb.ymin + bb.ymax) / 2, 0))
    t = t.rotate((0, 0, 0), (0, 0, 1), 90).translate((BAND / 2, 0, PAW_H + 0.8 - 0.3))
    return b.union(t)


def make_paw(d, p):
    s, by = d["s"], d["by"]
    paw = add_name(paw_shape(p["paw_style"]), p["name_text"]).translate((d["px"], by, 0))
    y0, y1 = sorted((s * d["ys"], by - s * 4.5))
    arm = box(d["ax0"], d["ax1"], y0, y1, 0, ARM_H)                          # leaf spring, bends in-layer
    arm = arm.union(box(d["ax1"] - 0.5, d["px"] + 2, by - 4.5, by + 4.5, 0, ARM_H))  # wrist
    tip = d["relief"] - 0.3 + BTN_GAP                                         # rest gap to the button
    arm = arm.union(box(tip, d["ax0"] + 0.5, by - 2, by + 2, 0, ARM_H))       # nub that presses BOOT
    y0, y1 = sorted((s * d["ys"], s * (d["ys"] - 3.2)))
    foot = cyl(d["xs"], s * d["ys"], 3.2, 0, FOOT_H).union(box(d["xs"], d["ax1"], y0, y1, 0, FOOT_H))
    b = arm.union(foot).union(paw).cut(cyl(d["xs"], s * d["ys"], SCREW_D / 2, -1, FOOT_H + 1))
    return b.translate((0, 0, d["za"]))


def make_bumper(d, p):
    z0, z1 = d["zp"] + 0.15, d["D"] - LIP - 0.15
    i, o = d["f"] + 0.15, d["bump_out"]
    b = rrect(d["cx"] + o, d["cy"] + o, CORNER + o, z0, z1)
    # paw guards end 0.3 mm short of the paw tip: a flat pocket squeeze stops before the button clicks
    for s in (1, -1):
        yi = d["by"] + s * (PAW_W / 2 + 1.2)
        b = b.union(capsule(d["cx"] + o - 1, yi + s * 5, 5, d["tip"] - 0.3 - 2, yi + s * 2, 2, z0, z1))
    # lanyard loop on the far corner
    q = (CORNER + o + 3.4) * math.sqrt(0.5)
    lx, ly = -d["xs"] - q, d["ys"] + q
    b = b.union(capsule(lx + 3, ly - 3, 4.6, lx, ly, 4.6, z0, z1)).cut(cyl(lx, ly, 2.2, z0 - 1, z1 + 1))
    b = b.cut(rrect(d["cx"] + i, d["cy"] + i, CORNER + i, z0 - 1, z1 + 1))
    return b.cut(usb_cut(d, p, -d["hy"] - 1))


def models(p):
    key = tuple(sorted(p.items()))
    if key not in _CACHE:
        d = dims(p)
        _CACHE[key] = {
            "inner_frame": make_frame(d, p), "front_faceplate": make_face(d, p),
            "shell_round": make_shell(d, p, "round"), "shell_square": make_shell(d, p, "square"),
            "shell_creature": make_shell(d, p, "creature"),
            "button_cap": make_paw(d, p), "bumper": make_bumper(d, p)}
    return _CACHE[key]


def parts(p):
    out = {}
    d = dims(p)
    low = {"inner_frame": d["zf0"], "front_faceplate": -d["D"], "button_cap": d["za"],
           "bumper": d["zp"] + 0.15}      # shells already sit at z = 0
    for k, w in models(p).items():
        if k == "front_faceplate":     # prints face down for a smooth front
            w = w.rotate((0, 0, 0), (0, 1, 0), 180)
        out[k] = w.translate((0, 0, -low.get(k, 0.0)))
    return out


def assembled(p):
    m = models(p)
    use = ["inner_frame", "front_faceplate", "button_cap", "bumper", "shell_" + p["shell_style"]]
    return {k: m[k] for k in use}


def build(p):
    ps, gap = parts(p), 6.0
    rows = [["shell_round", "shell_square", "bumper"],
            ["inner_frame", "front_faceplate", "button_cap", "shell_creature"]]
    solids, y = [], 0.0
    for row in rows:
        x, hmax, placed = 0.0, 0.0, []
        for k in row:
            bb = ps[k].val().BoundingBox()
            placed.append(ps[k].translate((x - bb.xmin, y - bb.ymin, 0)))
            x += bb.xlen + gap
            hmax = max(hmax, bb.ylen)
        solids += [w.translate((-(x - gap) / 2, 0, 0)).val() for w in placed]
        y += hmax + gap
    return cq.Workplane(obj=cq.Compound.makeCompound(solids).translate(cq.Vector(0, -(y - gap) / 2, 0)))
