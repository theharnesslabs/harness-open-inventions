# Open Handheld: Open Handheld with Game Masks
# Designed by Tinker AI (Harness Labs). Run 2027-01-01-engineer-389d1d.
# SPDX-FileCopyrightText: 2027 Harness Labs
# SPDX-License-Identifier: CERN-OHL-P-2.0
import cadquery as cq
import math

# OPEN HANDHELD - "Game Masks". The mask is the menu: pegs on its back press two hidden switches.
# Assembled axes: X across, Y up the screen, Z=0 outside of the back, Z=D front of the mask.
# No size here was measured. "cited" = published for a candidate part. "estimated" = check it first.

PARAMS = {
    "grip_depth_mm": {"value": 22, "min": 20, "max": 30, "unit": "mm", "label": "Grip depth", "group": "Size", "step": 0.5,
        "description": "Total depth with mask fitted. Never goes thinner than your parts need: 22 mm at the defaults, so lower values only work with thinner parts."},
    "button_height_mm": {"value": 1.5, "min": 1.0, "max": 2.5, "unit": "mm", "label": "Button height", "group": "Size", "step": 0.1,
        "description": "How far the D-pad and buttons stand above the mask."},
    "faceplate_style": {"value": "plain", "choices": ["plain", "split", "retro"], "unit": "", "label": "Faceplate style", "group": "Style",
        "description": "plain: one-piece game relief. split: a centre seam with two thin ties you can snip to mix two colours. retro: pinstripes and screen bars."},
    "handedness": {"value": "right", "choices": ["right", "left"], "unit": "", "label": "Handedness", "group": "Style",
        "description": "Which thumb gets the four action buttons. The D-pad, pegs and ports mirror with it."},
    "game_code": {"value": "maze", "choices": ["runner", "puzzle", "maze", "open"], "unit": "", "label": "Game mask", "group": "Style",
        "description": "Sets outline, relief and pegs. runner: inner peg. puzzle: outer peg. maze: both. open: no pegs, opens the menu."},
    "mask_overhang_mm": {"value": 5, "min": 2, "max": 7, "unit": "mm", "label": "Mask outline reach", "group": "Style", "step": 0.5,
        "description": "How far the game outline reaches past the 150 x 70 mm core."},
    "battery_length_mm": {"value": 60, "min": 45, "max": 63, "unit": "mm", "label": "Battery length", "group": "Fit", "step": 0.5,
        "description": "UNCONFIRMED: measure your protected battery, including its circuit end."},
    "battery_width_mm": {"value": 36, "min": 30, "max": 37, "unit": "mm", "label": "Battery width", "group": "Fit", "step": 0.5,
        "description": "UNCONFIRMED: measure your battery at its widest point."},
    "battery_thickness_mm": {"value": 7, "min": 5, "max": 10, "unit": "mm", "label": "Battery thickness", "group": "Fit", "step": 0.1,
        "description": "UNCONFIRMED: measure the thickest point. 1 mm of room is added on both faces."},
    "lcd_stack_mm": {"value": 6.2, "min": 4, "max": 10, "unit": "mm", "label": "Screen module depth", "group": "Fit", "step": 0.1,
        "description": "UNCONFIRMED: measure from the glass to the tallest part or solder joint on the back of the module."},
    "screen_offset_mm": {"value": 0, "min": -4, "max": 4, "unit": "mm", "label": "Screen offset", "group": "Fit", "step": 0.1,
        "description": "UNCONFIRMED: measure how far the lit area sits right (+) or left (-) of the board's centre."},
    "switch_stack_mm": {"value": 5.0, "min": 4, "max": 7, "unit": "mm", "label": "Switch plus pad height", "group": "Fit", "step": 0.1,
        "description": "UNCONFIRMED: measure from the prototype board's face to the top of switch plus silicone pad."},
    "peg_press_mm": {"value": 0.4, "min": 0.1, "max": 1.0, "unit": "mm", "label": "Code peg press", "group": "Fit", "step": 0.05,
        "description": "UNCONFIRMED: measure your switch travel. Pegs press this far, then the mask seats on the shell and stops."},
    "port_height_mm": {"value": 5.5, "min": 4.5, "max": 7, "unit": "mm", "label": "Port height", "group": "Fit", "step": 0.1,
        "description": "UNCONFIRMED: measure the USB-C and card slot centres above the outside of the back."},
    "screw_pilot_mm": {"value": 2.6, "min": 2.4, "max": 3.0, "unit": "mm", "label": "M3 pilot hole", "group": "Fit", "step": 0.05,
        "description": "UNCONFIRMED: test one screw in a scrap print. M3 screws cut their own thread in this hole."},
}

# --- core form
L, W, R = 150.0, 70.0, 12.0      # mm, brief target for the core; corner radius is my choice
WALL, BACK_T = 2.4, 2.0          # design choice
BOARDS = 5.9                     # estimated height for the boards taped to the back, in the wings
DECK, LIP = 2.4, 1.2             # front deck; lip left in front of the glass
MASK_T, MASK_GAP = 2.0, 0.2      # mask plate; seating clearance
ZS = 11.0                        # split line above the outside of the back
# --- screen
PCB_L, PCB_W = 86.0, 50.0        # cited (lcdwiki MSP2807), not measured
AA_L, AA_W = 57.6, 43.2          # cited active area, not measured
GLASS_L, GLASS_W = 70.4, 51.2    # estimated glass pocket including clearance
# --- battery bay
BAY_WALL, BAY_FLOOR = 1.6, 1.4
ROOM_XY, ROOM_Z = 1.2, 1.0       # free room on every side for swelling
# --- controls (right-hand layout; mirrored by side())
CX, CY = 58.7, 7.0               # centre of D-pad / button cluster
SP, CAP_D = 8.5, 8.5             # button spacing from the centre, cap diameter
PILLS = [(52.9, -18.0), (64.5, -18.0)]   # Select/Start; mirrored = the code peg holes
FL, FREE = 1.2, 0.2              # flange thickness, free play under the deck
C_DECK, C_MASK = 0.35, 0.6       # clearance per side, in the deck and in the mask
PEG_D = 4.0
# --- fixings
CASE = [(65.5, 25.5), (65.5, -25.5)]                       # M3 case screws, both ends
POSTS = [(46.2, 17.6), (69.3, -11.0), (51.0, -28.5)]       # switch-board posts per wing
MASK_SCREW = (24.0, -29.2)
HOOK_X, HOOK_Y = 15.0, 28.6
EAR_LOW = (47.0, -11.0)
SH_X, SH_Z = 53.0, 7.2           # shoulder button centre
USB_X, CARD_X, SPK_X = 48.5, 17.0, -17.0                   # estimated positions

CACHE = {}


def dims(p):
    """Depth stack. The case grows rather than squeeze the battery."""
    zf0 = BACK_T + p["battery_thickness_mm"] + 2 * ROOM_Z
    zf1 = zf0 + BAY_FLOOR
    need = zf1 + p["lcd_stack_mm"] + LIP + MASK_GAP + MASK_T
    # wings: taped boards, 1.5 mm of solder, 1.6 mm switch board, then switch and button
    wing = BACK_T + BOARDS + 3.1 + p["switch_stack_mm"] + FL + FREE + DECK + MASK_GAP + MASK_T
    need = max(need, wing)
    D = max(float(p["grip_depth_mm"]), need)
    bx = p["battery_length_mm"] / 2 + ROOM_XY
    by1 = W / 2 - WALL - 2.6         # leaves a lane for the shoulder strap, outside the bay wall
    by0 = by1 - p["battery_width_mm"] - 2 * ROOM_XY - 2 * BAY_WALL
    top = D - MASK_T - MASK_GAP
    return {"D": D, "zf0": zf0, "zf1": zf1, "need": need, "bx": bx, "by0": by0, "by1": by1,
            "top": top, "under": top - DECK, "ear_hi": (bx + BAY_WALL + 3.8, 29.0),
            "s": 1 if p["handedness"] == "right" else -1}


def box(x0, x1, y0, y1, z0, z1):
    return cq.Workplane("XY").box(x1 - x0, y1 - y0, z1 - z0, centered=False).translate((x0, y0, z0))


def cyl(pts, d, z0, z1):
    return cq.Workplane("XY").workplane(offset=z0).pushPoints(pts).circle(d / 2).extrude(z1 - z0)


def slab(l, w, r, z0, z1):
    return cq.Workplane("XY").box(l, w, z1 - z0, centered=(True, True, False)).edges("|Z").fillet(r).translate((0, 0, z0))


def both(pts):
    return [(k * x, y) for x, y in pts for k in (1, -1)]


def side(pts, s):
    return [(s * x, y) for x, y in pts]


def diamond():
    return [(CX + SP, CY), (CX, CY + SP), (CX - SP, CY), (CX, CY - SP)]


def cross(c, z0, z1, s):
    a, b = 11.0 + c, 3.8 + c
    body = box(-a, a, -b, b, z0, z1).union(box(-b, b, -a, a, z0, z1))
    return body.translate((s * CX, CY, 0))


def pill(pts, l, w, z0, z1):
    return cq.Workplane("XY").workplane(offset=z0).pushPoints(pts).slot2D(l, w).extrude(z1 - z0)


def control_cuts(wp, c, z0, z1, s):
    """Openings for every control, shared by shell and mask so they always line up."""
    wp = wp.cut(cross(c, z0, z1, -s))
    wp = wp.cut(cyl(side(diamond(), s), CAP_D + 2 * c, z0, z1))
    return wp.cut(pill(side(PILLS, s), 8 + 2 * c, 5 + 2 * c, z0, z1))


def make_front(p, d):
    s, top, und, off = d["s"], d["top"], d["under"], p["screen_offset_mm"]
    z0 = ZS + 0.1
    b = slab(L, W, R, z0, top).cut(slab(L - 2 * WALL, W - 2 * WALL, R - WALL, z0 - 1, und))
    # corner ribs locate the cited 86 x 50 board with 0.4 mm per side
    px, py = PCB_L / 2 + 0.4, PCB_W / 2 + 0.4
    rib = min(3.4, und - d["zf1"] - 0.2)     # stops short of the battery bay
    for kx in (1, -1):
        for ky in (1, -1):
            for x0, x1, y0, y1 in ((px - 6, px + 1.6, py, py + 1.6), (px, px + 1.6, py - 7, py + 1.6)):
                xs, ys = sorted((kx * x0, kx * x1)), sorted((ky * y0, ky * y1))
                b = b.union(box(xs[0], xs[1], ys[0], ys[1], und - rib, und + 0.5))
    ears = both([d["ear_hi"], EAR_LOW])
    zp = und - FREE - FL - p["switch_stack_mm"]
    b = b.union(cyl(both(CASE), 7.0, z0, und + 0.5))
    b = b.union(cyl(ears, 6.5, d["zf1"], und + 0.5))
    b = b.union(cyl(both(POSTS), 5.6, zp, und + 0.5))
    b = b.union(cyl(both([MASK_SCREW]), 6.5, top - 9.5, und + 0.5))
    # blind pilots leave 1.2 mm of deck in front of them
    dp = p["screw_pilot_mm"]
    b = b.cut(cyl(both(CASE), dp, z0 - 1, top - 1.2))
    b = b.cut(cyl(ears, dp, d["zf1"] - 1, top - 1.2))
    b = b.cut(cyl(both(POSTS), 2.0, zp - 1, top - 1.2))     # small M2.5 screws, estimated
    b = b.cut(cyl(both([MASK_SCREW]), dp, top - 8.3, top + 1))
    # screen window and glass pocket
    b = b.cut(box(off - AA_L / 2 - 1, off + AA_L / 2 + 1, -AA_W / 2 - 1, AA_W / 2 + 1, und - 1, top + 1))
    b = b.cut(box(off - GLASS_L / 2, off + GLASS_L / 2, -GLASS_W / 2, GLASS_W / 2, und - 1, top - LIP))
    b = control_cuts(b, C_DECK, und - 1, top + 1, s)
    b = b.cut(cyl(side(PILLS, -s), PEG_D + 0.8, und - 1, top + 1))      # the two code peg holes
    for k in (1, -1):
        b = b.cut(box(k * HOOK_X - 5.5, k * HOOK_X + 5.5, HOOK_Y - 1.6, HOOK_Y + 2.2, und - 1, top + 1))
    return b


def make_back(p, d):
    s, zc = d["s"], p["port_height_mm"]
    iy = W / 2 - WALL
    # one straight 0.2 mm first layer, then a 45 degree bevel
    b = slab(L, W, R, 0.2, ZS).faces("<Z").edges().chamfer(1.8).union(slab(L - 3.6, W - 3.6, R - 1.8, 0, 0.2))
    b = b.cut(slab(L - 2 * WALL, W - 2 * WALL, R - WALL, BACK_T, ZS + 1))
    # board stands behind the shoulder buttons: a 1.6 mm prototype board drops into the slots
    yb = iy - FREE - 1.6 - p["switch_stack_mm"]
    for k in (1, -1):
        for x in (46.4, 59.6):
            b = b.union(box(k * x - 2, k * x + 2, yb - 3.4, yb + 1.2, 1.5, ZS - 0.5))
        b = b.cut(box(k * SH_X - 7.4, k * SH_X + 7.4, yb - 1.9, yb + 0.1, BACK_T, ZS + 1))
        # shoulder notches are open at the split line, so nothing needs support
        b = b.cut(box(k * SH_X - 9.4, k * SH_X + 9.4, iy - 1, W / 2 + 1, SH_Z - 3.6, ZS + 1))
        # alignment tabs, 0.3 mm inside the front wall
        xs = sorted((k * 70.7, k * 72.3))
        b = b.union(box(xs[0], xs[1], -6, 6, 1.5, ZS + 3))
        xs = sorted((k * 71.5, k * 73.0))
        b = b.union(box(xs[0], xs[1], -6, 6, 1.5, ZS))
    b = b.union(box(4 * s - 2.5, 4 * s + 2.5, -iy + 0.3, -iy + 1.9, 1.5, ZS + 3))
    b = b.union(box(4 * s - 2.5, 4 * s + 2.5, -iy - 0.5, -iy + 1.0, 1.5, ZS))
    # case screws sit 20 mm or more from the battery and point away from it
    b = b.union(cyl(both(CASE), 7.0, 1.5, ZS)).union(cyl(both(CASE), 9.6, 1.5, 5.4))
    b = b.cut(cyl(both(CASE), 3.3, -1, ZS + 1)).cut(cyl(both(CASE), 6.4, -1, 3.2))
    # USB-C openings: power board on the D-pad side, game board on the button side
    for k in (1, -1):
        x = k * USB_X
        b = b.cut(box(x - 5, x + 5, -W / 2 - 1, -iy + 1, zc - 2.1, zc + 2.1))
        b = b.cut(box(x - 6.75, x + 6.75, -W / 2 - 1, -W / 2 + 1.0, max(2.2, zc - 3.75), zc + 3.75))
    x = s * CARD_X
    b = b.cut(box(x - 6.5, x + 6.5, -W / 2 - 1, -iy + 1, zc - 1.3, zc + 1.3))
    b = b.cut(cq.Workplane("XZ").center(x, zc).circle(3.2).extrude(W).intersect(box(-75, 75, -W / 2 - 1, -W / 2 + 1, 0, ZS)))
    # speaker grille and side ribs for an estimated 30 x 20 mm speaker
    sx, sy = s * SPK_X, -21.8
    dots = [(sx + 4.2 * (i + 0.5 * (j % 2)) - 1, sy + 3.7 * j) for j in (-2, -1, 0, 1, 2) for i in (-2, -1, 0, 1, 2)]
    b = b.cut(cyl(dots, 2.4, -1, BACK_T + 1))
    for k in (1, -1):
        b = b.union(box(sx + k * 16.2 - 0.8, sx + k * 16.2 + 0.8, -iy - 0.5, -14, 1.5, BACK_T + 3))
    # warm-air slots beside the battery, never over it
    vents = both([(38.2, 15), (41.6, 15)])
    b = b.cut(cq.Workplane("XY").workplane(offset=-1).pushPoints(vents).slot2D(20, 1.8, 90).extrude(BACK_T + 2))
    # engraved port marks: a bolt by the charging port, up and down arrows by the data port
    bolt = [(0.7, 4), (-2.8, -0.6), (-0.4, -0.6), (-0.7, -4), (2.8, 0.6), (0.4, 0.6)]
    arrow = [(0, 3.5), (2, 0.8), (0.7, 0.8), (0.7, -3.5), (-0.7, -3.5), (-0.7, 0.8), (-2, 0.8)]
    marks = [(-s * USB_X, bolt), (s * USB_X - 3, arrow), (s * USB_X + 3, [(-u, -v) for u, v in arrow])]
    for x, shape in marks:
        b = b.cut(cq.Workplane("XY").polyline(shape).close().extrude(0.5).translate((x, -26, 0)))
    return b


def make_bay(p, d):
    """Smooth open tray. It hangs from the front shell, so lifting the back frees the battery."""
    bx, y0, y1, zf0, zf1 = d["bx"], d["by0"], d["by1"], d["zf0"], d["zf1"]
    ox, cy = bx + BAY_WALL, (y0 + y1) / 2
    b = slab(2 * ox, y1 - y0, 3.0, BACK_T + 0.5, zf1).translate((0, cy, 0))
    ylo = max(-7.4, y0 + 4)
    b = b.union(box(-ox, ox, -14.6, ylo, zf0, zf1))
    b = b.union(slab(2 * EAR_LOW[0] + 7.2, 7.2, 3.5, zf1 - 2.4, zf1).translate((0, EAR_LOW[1], 0)))
    ex, ey = d["ear_hi"]
    for k in (1, -1):
        b = b.union(cyl([(k * ex, ey - 0.4)], 7.0, zf1 - 2.4, zf1))
        xs = sorted((k * (ox - 0.8), k * ex))
        b = b.union(box(xs[0], xs[1], ey - 9, ey + 3.1, zf1 - 2.4, zf1))
    b = b.cut(slab(2 * bx, y1 - y0 - 2 * BAY_WALL, 2.0, 0, zf0).translate((0, cy, 0)))
    # rounded side openings let heat and the lead out
    for x in (-15, 15):
        n = cq.Workplane("XY").box(15, 8, 10).edges("|Y").fillet(2.5).translate((x, y0, zf0 - 7.5))
        b = b.cut(n)
    n = cq.Workplane("XY").box(4 * ox, 16, 10).edges("|X").fillet(2.5).translate((0, cy, zf0 - 7.5))
    b = b.cut(n)
    return b.cut(cyl(both([d["ear_hi"], EAR_LOW]), 3.3, zf1 - 6, zf1 + 1))


def skirts(game, ov):
    """Outline blocks: (edge, start, end, share of reach). They skip the shoulders and all ports."""
    low = [(-40, -26), (-8, 8), (26, 40)]
    if game == "runner":      # rising steps, with pits in the ground
        out = [("t", -40 + 16 * k, 40, (k + 1) / 5.0) for k in range(5)] + [("b", a, e, 0.6) for a, e in low]
    elif game == "puzzle":    # stacked blocks: L, T, J
        out = [("t", -40, -20, 0.5), ("t", -40, -30, 1), ("t", -15, 15, 0.5), ("t", -5, 5, 1), ("t", 20, 40, 0.5), ("t", 30, 40, 1)]
        out += [("b", a, e, 0.5) for a, e in low] + [("b", -33, -26, 1), ("b", -4, 4, 1), ("b", 26, 33, 1)]
        out += [(k, -24, -4, 0.5) for k in "lr"] + [("l", -14, -4, 1), ("r", -24, -14, 1)]
    elif game == "maze":      # broken wall all the way round
        out = [("t", -41, -24, 1), ("t", -19, -3, 1), ("t", 2, 12, 1), ("t", 17, 41, 1)] + [("b", a, e, 1) for a, e in low]
        out += [("l", -21, -9, 1), ("l", -4, 17, 1), ("r", -21, 3, 1), ("r", 8, 17, 1)]
    else:
        out = []
    res = []
    for e, a, c, f in out:
        h = ov * f
        if e in "tb":
            q = (a, c, W / 2 - 6, W / 2 + h) if e == "t" else (a, c, -W / 2 - h, -W / 2 + 6)
        else:
            q = (L / 2 - 5, L / 2 + h, a, c) if e == "r" else (-L / 2 - h, -L / 2 + 5, a, c)
        res.append(q)
    return res


def relief_lines(game, retro):
    """Grooves that leave the pattern standing. Returns pitch x, pitch y, horizontal and vertical steps."""
    H, V = set(), set()
    if retro:
        for i in range(-25, 25):
            for j in range(-10, 11):
                H.add((i, j))
        return 3.0, 3.2, H, V
    if game == "maze":
        for i in range(-14, 15):
            for j in range(-7, 8):
                if (i * i * 3 + j * 7 + i * j * 5 + i // 2) % 7 < 4:
                    H.add((i, j))
                else:
                    V.add((i, j))
        return 5.0, 4.6, H, V
    if game == "puzzle":      # 4 x 4 tile filled by four-square pieces
        T = ["AAAB", "ACBB", "CCDB", "CDDD"]
        for i in range(-12, 13):
            for j in range(-6, 7):
                me = T[j % 4][i % 4]
                if T[(j - 1) % 4][i % 4] != me:
                    H.add((i, j))
                if T[j % 4][(i - 1) % 4] != me:
                    V.add((i, j))
        return 6.2, 5.6, H, V
    if game == "runner":      # staircases climbing to the right
        for i in range(-12, 13):
            for j in range(-8, 9):
                if (j - i) % 2 == 0:
                    H.add((i, j))
                    V.add((i + 1, j))
        return 7.0, 4.4, H, V
    return 5.0, 5.0, H, V


def make_relief(p, d, z):
    s, off, style = d["s"], p["screen_offset_mm"], p["faceplate_style"]
    retro = style == "retro"
    gw = 1.4 if retro else 2.0          # groove width: short enough to bridge on the bed side
    px, py, H, V = relief_lines(p["game_code"], retro)
    m = gw / 2 + 1.6
    rx, ry = AA_L / 2 + 3.2 + m + (7 if retro else 0), AA_W / 2 + 3.2 + m
    rounds = [(x, y, CAP_D / 2 + C_MASK + m) for x, y in side(diamond(), s)]
    rounds += [(s * (x + k), y, 3.1 + m) for x, y in PILLS for k in (-1.5, 1.5)]
    rounds += [(k * MASK_SCREW[0], MASK_SCREW[1], 3.3 + m) for k in (1, -1)]

    def free(x, y):
        if abs(x) > L / 2 - m or abs(y) > W / 2 - m or (style == "split" and abs(x) < m):
            return False
        ax, ay = abs(x) - (L / 2 - R), abs(y) - (W / 2 - R)
        if ax > 0 and ay > 0 and math.hypot(ax, ay) > R - m:
            return False
        if abs(x - off) < rx and abs(y) < ry:
            return False
        ux, uy = abs(x + s * CX), abs(y - CY)
        if (ux < 11.6 + m and uy < 4.4 + m) or (uy < 11.6 + m and ux < 4.4 + m):
            return False
        return all(math.hypot(x - a, y - b) > r for a, b, r in rounds)

    def runs(cells, horizontal):
        rows = {}
        for i, j in cells:
            a, b = (i, j) if horizontal else (j, i)
            pts = [((i + t) * px, j * py) if horizontal else (i * px, (j + t) * py) for t in (0, 0.25, 0.5, 0.75, 1)]
            if all(free(x, y) for x, y in pts):
                rows.setdefault(b, []).append(a)
        for b in sorted(rows):
            row = sorted(rows[b])
            start = prev = row[0]
            for a in row[1:] + [10 ** 6]:
                if a != prev + 1:
                    yield b, start, prev + 1
                    start = a
                prev = a

    g, tools = gw / 2, []
    for j, a, b in runs(H, True):
        tools.append(box(a * px - g, b * px + g, j * py - g, j * py + g, z - 0.6, z + 1).val())
    for i, a, b in runs(V, False):
        tools.append(box(i * px - g, i * px + g, a * py - g, b * py + g, z - 0.6, z + 1).val())
    if retro:
        for x in (-38.4, -35.2, 35.2, 38.4):
            tools.append(box(off + x - 0.8, off + x + 0.8, -21, 21, z - 0.6, z + 1).val())
    return tools


def make_mask(p, d):
    s, D, und, off = d["s"], d["D"], d["under"], p["screen_offset_mm"]
    zb, game = D - MASK_T, p["game_code"]
    b = slab(L, W, R, zb, D)
    for x0, x1, y0, y1 in skirts(game, p["mask_overhang_mm"]):
        b = b.union(box(x0, x1, y0, y1, zb, D).edges("|Z").fillet(0.9))
    wx, wy = AA_L / 2 + 2, AA_W / 2 + 2
    b = b.cut(box(off - wx, off + wx, -wy, wy, zb - 1, D + 1))
    bev = cq.Workplane("XY").workplane(offset=D - 1.2).center(off, 0).rect(2 * wx, 2 * wy)
    b = b.cut(bev.workplane(offset=1.2).rect(2 * wx + 2.4, 2 * wy + 2.4).loft(combine=True))
    b = control_cuts(b, C_MASK, zb - 1, D + 1, s)
    for k in (1, -1):        # M3 countersunk holes at the bottom edge
        x, y = k * MASK_SCREW[0], MASK_SCREW[1]
        b = b.cut(cyl([(x, y)], 3.4, zb - 1, D + 1))
        b = b.cut(cq.Workplane("XY").workplane(offset=D - 1.5).center(x, y).circle(1.7).workplane(offset=1.5).circle(3.2).loft(combine=True))
    tools = make_relief(p, d, D)
    if tools:
        b = cq.Workplane("XY").newObject([b.val().cut(*tools)])
    # hooks at the top edge: 45 degree catches print without support
    y, z = HOOK_Y, und
    prof = [(y, zb + 0.5), (y + 1.8, zb + 0.5), (y + 1.8, z - 0.2), (y + 3.2, z - 1.6), (y + 3.2, z - 2.3), (y, z - 2.3)]
    for k in (1, -1):
        b = b.union(cq.Workplane("YZ").polyline(prof).close().extrude(10).translate((k * HOOK_X - 5, 0, 0)))
    # the creative job: code pegs reach the two hidden switches
    pegs = {"runner": [PILLS[0]], "puzzle": [PILLS[1]], "maze": PILLS, "open": []}[game]
    if pegs:
        tip = und - FREE - FL - p["peg_press_mm"]
        b = b.union(cyl(side(pegs, -s), PEG_D, tip, zb + 0.5).faces("<Z").chamfer(0.5))
    if p["faceplate_style"] == "split":
        # open seam; two ties at the back keep it one print. Each half has its own hook and screw.
        seam = box(-0.6, 0.6, -60, 60, 0, D + 1)
        for y in (-29.5, 29.5):
            seam = seam.cut(box(-2, 2, y - 2, y + 2, zb, zb + 1.2))
        b = b.cut(seam)
    return b


def cap_height(p):
    return FL + FREE + DECK + MASK_GAP + MASK_T + p["button_height_mm"]


def make_dpad(p, d):
    h = cap_height(p)
    c = cross(0, 0, h, 1).translate((-CX, -CY, 0)).edges("|Z").fillet(0.8).faces(">Z").edges().chamfer(0.5)
    b = cq.Workplane("XY").circle(12.8).extrude(FL).union(c)
    for a in (0, 90, 180, 270):     # engraved arrows
        t = cq.Workplane("XY").workplane(offset=h - 0.5).polyline([(9.2, 0), (6.4, 2), (6.4, -2)]).close().extrude(2)
        b = b.cut(t.rotate((0, 0, 0), (0, 0, 1), a))
    return b.cut(cyl([(0, 0)], 4.5, h - 0.5, h + 1))


def make_buttons(p, d):
    """Six caps on one 0.9 mm spring web. The corner bends let each cap move on its own."""
    h, s = cap_height(p), d["s"]
    web, t = 0.9, 1.6       # thin enough to flex, thick enough to print
    a = SP + 1
    f = box(CX - a, CX + a, CY - a, CY + a, 0, web).cut(box(CX - a + t, CX + a - t, CY - a + t, CY + a - t, -1, 2))
    f = f.union(box(CX - t / 2, CX + t / 2, -12, CY - SP, 0, web))
    f = f.union(box(PILLS[0][0] - t / 2, PILLS[1][0] + t / 2, -12 - t / 2, -12 + t / 2, 0, web))
    for x, y in PILLS:
        f = f.union(box(x - t / 2, x + t / 2, y, -12, 0, web))
    f = f.union(cyl(diamond(), CAP_D + 1.7, 0, FL)).union(pill(PILLS, 9.4, 6.4, 0, FL))
    f = f.union(cyl(diamond(), CAP_D, 0, h).faces(">Z").edges().chamfer(0.6))
    f = f.union(pill(PILLS, 8, 5, 0, h).faces(">Z").edges().chamfer(0.5))
    # 1-2-3-4 pips, so each button can be told apart by touch
    pips = [[(0, 0)], [(-1.4, 0), (1.4, 0)], [(-1.5, -1), (1.5, -1), (0, 1.5)], [(-1.3, -1.3), (1.3, -1.3), (-1.3, 1.3), (1.3, 1.3)]]
    pts = [(x + u, y + v) for (x, y), q in zip(diamond(), pips) for u, v in q]
    f = f.cut(cyl(pts, 1.6, h - 0.5, h + 1))
    f = f.translate((-CX, 0, 0))
    return f if s > 0 else f.mirror("YZ")


def make_shoulder(p, d):
    """Both shoulder buttons on one springy strap. It runs along the top wall, outside the battery bay."""
    c = cq.Workplane("XY").box(18, 6.4, 7.2, centered=(True, True, False)).edges("|Z").fillet(1.2)
    one = box(-10.5, 10.5, -4.6, 4.6, 0, 1.6).union(c.faces(">Z").edges().chamfer(1.0))
    f = box(-SH_X, SH_X, 0.7, 4.2, 0, 1.2)
    return f.union(one.translate((SH_X, 0, 0))).union(one.translate((-SH_X, 0, 0)))


def made(p):
    key = tuple(sorted(p.items()))
    if key not in CACHE:
        d = dims(p)
        CACHE[key] = (d, {"front": make_front(p, d), "back": make_back(p, d), "mask": make_mask(p, d), "bay": make_bay(p, d),
                          "dpad": make_dpad(p, d), "buttons": make_buttons(p, d), "shoulder": make_shoulder(p, d)})
    return CACHE[key]


def pack(wps):
    solids = [x for w in wps for x in w.solids().vals()]
    return cq.Workplane("XY").newObject([cq.Compound.makeCompound(solids)])


def floor(wp):
    return wp.translate((0, 0, -wp.val().BoundingBox().zmin))


def flip(wp):
    return floor(wp.rotate((0, 0, 0), (1, 0, 0), 180))


def parts(p):
    d, m = made(p)
    return {
        "front_shell": flip(m["front"]),
        "back_shell": m["back"],
        "faceplate": flip(m["mask"]),
        "dpad": m["dpad"],
        "face_buttons": m["buttons"],
        "shoulder_buttons": m["shoulder"],
        "battery_bay": flip(m["bay"]),
    }


def build(p):
    q = parts(p)
    spots = {"front_shell": (0, 80, 0), "back_shell": (0, 0, 0), "faceplate": (0, -86, 0), "battery_bay": (0, 154, 0),
             "dpad": (105, 80, 0), "face_buttons": (105, 42, 0), "shoulder_buttons": (0, -139, 0)}
    return pack([q[k].translate(v) for k, v in spots.items()])


def assembled(p):
    d, m = made(p)
    s = d["s"]
    zc = d["under"] - FREE - FL
    sh = m["shoulder"].rotate((0, 0, 0), (1, 0, 0), -90)
    y = W / 2 - WALL - FREE - 1.6
    return {
        "front_shell": m["front"],
        "back_shell": m["back"],
        "faceplate": m["mask"],
        "dpad": m["dpad"].translate((-s * CX, CY, zc)),
        "face_buttons": m["buttons"].translate((s * CX, 0, zc)),
        "shoulder_buttons": sh.translate((0, y, SH_Z)),
        "battery_bay": m["bay"],
    }


_d = dims({k: v["value"] for k, v in PARAMS.items()})
print("Depth with mask:", round(_d["D"], 2), "mm. Your parts need:", round(_d["need"], 2), "mm.")
