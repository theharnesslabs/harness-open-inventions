# EchoNote: EchoNote Dog-Ear pocket voice journal
# Designed by Tinker AI (Harness Labs). Run 2027-01-01-engineer-98cb07.
# SPDX-FileCopyrightText: 2027 Harness Labs
# SPDX-License-Identifier: CERN-OHL-P-2.0
import cadquery as cq
import math

# EchoNote "Dog-Ear": a pocket page whose folded corner is the record button.
# Assembled axes: X = width, Y = length (fold at +X +Y), Z up towards the reader.
# MEASURED: nothing yet. CITED: 1.54 in square display (Waveshare page), M2 screws (brief).
# Everything else is ESTIMATED until you measure your own parts.


def num(v, lo, hi, label, group, desc, step=0.5, unit="mm"):
    return {"value": v, "min": lo, "max": hi, "unit": unit, "label": label,
            "group": group, "step": step, "description": desc}


PARAMS = {
    "board_length_mm": num(53.0, 45, 80, "Board length", "Fit",
        "UNCONFIRMED: placeholder. Measure the bare board's long side with calipers."),
    "board_width_mm": num(40.0, 34, 60, "Board width", "Fit",
        "UNCONFIRMED: placeholder. Measure the bare board's short side, buttons included."),
    "board_stack_mm": num(6.0, 4, 14, "Board stack depth", "Fit",
        "UNCONFIRMED: measure from the display glass to the tallest part on the back."),
    "battery_thickness_mm": num(4.0, 2, 10, "Battery thickness", "Fit",
        "UNCONFIRMED: measure the battery. The bay adds 1.0 clearance plus 1.0 for swelling."),
    "battery_length_mm": num(35.0, 20, 50, "Battery length", "Fit",
        "UNCONFIRMED: measure the battery without its leads. The bay adds 2.0."),
    "battery_width_mm": num(25.0, 15, 40, "Battery width", "Fit",
        "UNCONFIRMED: measure the battery. The bay adds 1.0 on each side."),
    "switch_height_mm": num(5.0, 4.3, 7, "Switch height", "Fit",
        "UNCONFIRMED: measure a 6 x 6 tactile switch from its base to the plunger top.", 0.1),
    "display_offset_mm": num(3.0, 0, 5, "Display offset", "Fit",
        "UNCONFIRMED: measure from board centre up to the centre of the active display area."),
    "mic_offset_mm": num(0.0, -8, 8, "Microphone offset", "Fit",
        "UNCONFIRMED: find the microphone and measure its sideways offset from board centre."),
    "usb_offset_mm": num(0.0, -8, 8, "USB-C offset", "Fit",
        "UNCONFIRMED: measure the USB-C centre sideways from board centre, on the bottom edge."),
    "side_port_offset_mm": num(0.0, -6, 6, "Side openings offset", "Fit",
        "UNCONFIRMED: measure the side buttons and card slot up or down from board centre."),
    "side_ports": {"value": "buttons_right", "choices": ["buttons_right", "buttons_left"],
        "unit": "", "label": "Power button side", "group": "Fit",
        "description": "UNCONFIRMED: check which long edge has PWR and BOOT. The card slot goes opposite."},
    "corner_fold": num(20.0, 18, 28, "Corner fold", "Style",
        "Leg of the folded corner: low is a crisp shallow crease, high is a big curled page."),
    "mic_hole_pattern": {"value": "grid", "choices": ["single", "slot", "grid"], "unit": "",
        "label": "Microphone holes", "group": "Style",
        "description": "Opening in front of the microphone. Print all three and compare recordings."},
    "clip": {"value": "no", "choices": ["yes", "no"], "unit": "", "label": "Notebook clip",
        "group": "Style",
        "description": "Adds a flat paper-clip finger to the back shell for a real notebook page."},
}

WALL = 2.2        # estimated: leaves 1.7 behind the page lines
FRONT = 2.0       # estimated: front wall
PLATE = 1.8       # estimated: back plate
ROOF = 1.2        # estimated: divider between battery and board
SLEEVE = 1.6      # estimated: battery bay walls
GAP = 0.3         # estimated: clearance per side between shells
BAY_ROOM = 2.0    # 1.0 clearance + 1.0 swelling, and 1.0 per side in plan
FLAP_H = 5.4      # estimated: flap depth below the front face
ANCHOR_T = 1.6    # estimated: TPU strip trapped under the light pipe
HINGE_T = 1.0     # estimated: living hinge, print a test piece first
HINGE_W = 1.7     # estimated: hinge ends here, measured from the crease
BAND = 5.2        # estimated: depth of the clamped band behind the crease
U_PEG = -2.75     # peg line behind the crease
U_LED = -2.3      # LED line behind the crease
ACTIVE = 1.54 * 25.4 / math.sqrt(2)  # derived from cited 1.54 in square display: 27.7
R2 = math.sqrt(2)
CACHE = {}


def dims(p):
    d = dict(p)
    d["wi"] = max(p["board_width_mm"] + 1.0,
                  p["battery_width_mm"] + BAY_ROOM + 2 * SLEEVE + 10.4)
    W = d["W"] = d["wi"] + 2 * WALL
    F = d["F"] = min(p["corner_fold"], W - 17)
    core = max(p["board_length_mm"] + 0.5, p["battery_length_mm"] + BAY_ROOM + SLEEVE + 0.2)
    L = d["L"] = WALL + core + F + 1.6      # the strip keeps the switch clear of the board
    d["bay"] = p["battery_thickness_mm"] + BAY_ROOM
    sh = p["switch_height_mm"]
    H = d["H"] = max(PLATE + d["bay"] + ROOF + 0.4 + p["board_stack_mm"] + FRONT,
                     FLAP_H + 0.2 + sh + 3.6 + PLATE)
    d["mx"], d["my"] = W / 2 - F / 2, L / 2 - F / 2   # middle of the crease
    d["T"] = F / R2                                   # crease to page tip
    d["curl"] = 1.6 + 0.2 * (F - 20)
    d["sx"], d["sy"] = W / 2 - 6.3, L / 2 - 5.6       # switch centre
    us = d["T"] - 11.9 / R2
    # the plunger needs 0.55 (0.2 gap + 0.25 click + 0.1 over), then the tip lands on the rim
    d["rim"] = H - FLAP_H - 0.55 * (d["T"] - 0.75) / (us - 0.75)
    d["v2"] = (F / 2 - 4.8) * R2 - U_PEG
    d["v1"] = -(d["v2"] - 2.0)
    d["vled"] = min(d["v2"] - 4.8, 5.5)
    d["vin"] = (F / 2 - WALL - GAP) * R2 + 3.0         # blunts the inner end of the crease band
    d["by0"] = -L / 2 + WALL + 0.5                    # board bottom edge
    d["by1"] = d["by0"] + p["board_length_mm"]
    d["byc"] = (d["by0"] + d["by1"]) / 2
    d["screws"] = [(-W / 2 + 6.1, L / 2 - 6.1), (W / 2 - 14.0, L / 2 - (F - 1.8))]
    return d


def box(x0, x1, y0, y1, z0, z1):
    return cq.Workplane("XY").box(x1 - x0, y1 - y0, z1 - z0, centered=False).translate((x0, y0, z0))


def cyl(x, y, r, z0, z1):
    return cq.Workplane("XY").circle(r).extrude(z1 - z0).translate((x, y, z0))


def page(d, inset, z0, z1):
    """Page outline: three soft corners and one crisp dog-ear corner."""
    w, l = d["W"] - 2 * inset, d["L"] - 2 * inset
    s = cq.Workplane("XY").rect(w, l).extrude(z1 - z0)
    s = s.edges("|Z").edges("<X or <Y").fillet(max(5.0 - inset, 0.6))
    if inset < 1:
        s = s.edges("|Z").edges(cq.selectors.NearestToPointSelector((w / 2, l / 2, 5))).fillet(1.5 - inset)
    return s.translate((0, 0, z0))


def fold_box(d, u0, u1, v0, v1, z0, z1):
    """Box in crease axes: u runs towards the page tip, v along the crease."""
    return box(u0, u1, v0, v1, z0, z1).rotate((0, 0, 0), (0, 0, 1), 45).translate((d["mx"], d["my"], 0))


def fold_xy(d, u, v):
    return d["mx"] + (u - v) / R2, d["my"] + (u + v) / R2


def board_zone(d):
    b = d["wi"] / 2 - 0.05          # full interior width, so side guides stay clear too
    return box(-b, b, d["by0"] - 0.45, d["by1"] + 0.45, PLATE, d["H"] + 20)


def page_lines(d, zs, depth=0.5):
    """Thin rings that engrave stacked-page lines around the sides."""
    ring = page(d, -1.0, 0, 0.8).cut(page(d, depth, 0, 0.8))
    out = ring.translate((0, 0, zs[0]))
    for z in zs[1:]:
        out = out.add(ring.translate((0, 0, z)))
    return out


def side_lines(d, s):
    z, zs = 4.0, []
    while z < d["H"] - 8.4:
        zs.append(z)
        z += 1.9
    for ring in page_lines(d, zs).vals():
        s = s.cut(cq.Workplane(obj=ring))
    return s


def mic_holes(d):
    y = (d["by0"] + d["byc"] + d["display_offset_mm"] - ACTIVE / 2 - 1.5) / 2
    w = cq.Workplane("XY").center(d["mic_offset_mm"], y)
    if d["mic_hole_pattern"] == "single":
        w = w.circle(1.0)
    elif d["mic_hole_pattern"] == "slot":
        w = w.slot2D(8.0, 1.6)
    else:
        w = w.rarray(2.8, 2.8, 3, 3).circle(0.7)
    return w.extrude(FRONT + 2).translate((0, 0, d["H"] - FRONT - 1))


def make_front(d):
    W, L, H, wi = d["W"], d["L"], d["H"], d["wi"]
    s = page(d, 0, PLATE, H).cut(page(d, WALL, PLATE - 1, H - FRONT))
    zi = H - FRONT + 0.5
    for x, y in d["screws"]:                       # M2 bosses, both outside the battery bay
        s = s.union(cyl(x, y, 2.8, PLATE + 1.6, zi))
    for x in (-d["board_width_mm"] / 2 + 3, -4.0):  # stops for the board's top edge
        s = s.union(box(x, x + 6, d["by1"] + 0.5, d["by1"] + 2.5, H - FRONT - 5, zi))
    g = (wi - d["board_width_mm"]) / 2 - 0.5
    if g > 0.3:                                     # side guides when the battery sets the width
        for sx in (-1, 1):
            for y in (d["by0"] + 1, d["by1"] - 5):
                xs = sorted((sx * (wi / 2 + 0.5), sx * (wi / 2 - g)))
                s = s.union(box(xs[0], xs[1], y, y + 4, H - FRONT - 5, zi))
    s = side_lines(d, s)
    # display window with a 45 degree bevel
    wy, a = d["byc"] + d["display_offset_mm"], ACTIVE + 1.0
    s = s.cut(box(-a / 2, a / 2, wy - a / 2, wy + a / 2, H - FRONT - 1, H + 1))
    s = s.cut(cq.Workplane("XY", origin=(0, wy, H)).rect(a + 2.4, a + 2.4)
              .workplane(offset=-1.2).rect(a, a).loft(combine=True))
    s = s.cut(mic_holes(d))
    for yo in (7.0, 11.5, 16.0):                    # notebook rules that run up to the fold
        s = s.cut(box(-W / 2 + 6, W / 2 - (d["F"] - yo) - 7.5, L / 2 - yo - 0.4, L / 2 - yo + 0.4,
                      H - 0.5, H + 1))
    # USB-C plug opening, above the battery bay
    zt = H - FRONT - 0.8
    zb = max(zt - 6.6, PLATE + d["bay"] + 0.2, 7.8)
    u = d["usb_offset_mm"]
    s = s.cut(box(u - 6.5, u + 6.5, -L / 2 - 1, -L / 2 + WALL + 0.2, zb, zt))
    # side openings: 20 long for PWR and BOOT, 14 long for the card
    k = 1 if d["side_ports"] == "buttons_right" else -1
    for sx, ln in ((k, 20.0), (-k, 14.0)):
        y = d["byc"] + d["side_port_offset_mm"]
        c = cq.Workplane("YZ").center(y, H - 6.1).slot2D(ln, 5.0).extrude(WALL + 1.2)
        s = s.cut(c.translate((W / 2 - WALL - 0.2 if sx > 0 else -W / 2 - 1, 0, 0)))
    for sx in (-1, 1):                              # slots for the back shell's two hooks
        xs = sorted((sx * (wi / 2 - 5.2), sx * (wi / 2 - 0.8)))
        s = s.cut(box(xs[0], xs[1], -L / 2 - 1, -L / 2 + WALL + 0.8, 3.5, 6.75))
    s = s.cut(fold_box(d, -2.55, 90, -90, 90, -1, H + 9))  # the corner is cut away
    for x, y in d["screws"]:                        # 1.7 pilot for M2 x 8, estimated
        s = s.cut(cyl(x, y, 0.85, PLATE, H - FRONT - 1.5))
    return s


def make_tower(d):
    """Corner turret: clamps hinge and light pipe, holds LED and switch, stops the flap."""
    H, L = d["H"], d["L"]
    top = H - FLAP_H - 0.1
    e = d["T"] + 1.3                                 # blunt ends instead of knife edges
    t = page(d, 0, PLATE - 0.5, top).intersect(fold_box(d, -2.3, 90, -e, e, 0, H))
    t = t.cut(fold_box(d, 0.2, 90, -90, 90, d["rim"], H))
    t = side_lines(d, t)
    t = t.union(page(d, WALL + GAP, PLATE - 0.5, top).intersect(
        fold_box(d, -BAND, -1.5, -90, d["vin"], 0, H)))
    t = t.cut(board_zone(d))
    x, y, z = d["sx"], d["sy"], H - FLAP_H - 0.2 - d["switch_height_mm"]
    t = t.cut(box(x - 3.2, x + 3.2, y - 3.2, y + 3.2, z, H))      # 6 x 6 switch + 0.2 per side
    t = t.cut(box(x - 2.8, x + 2.8, y - 2.0, y + 2.0, PLATE, z + 1))
    for a in (-4.1, 2.7):                                         # room for the switch legs
        t = t.cut(box(x + a, x + a + 1.4, y - 3.2, y + 3.2, PLATE, z + 2.0))
    lx, ly = fold_xy(d, U_LED, d["vled"])
    t = t.cut(cyl(lx, ly, 2.05, H - 9.2, H)).cut(cyl(lx, ly, 1.5, PLATE, H))  # 3 mm LED, estimated
    t = t.cut(box(x - d["F"] - 2, x, y - 2, y + 2, PLATE, PLATE + 3.5))       # wire tunnels
    t = t.cut(box(lx - 14, lx, ly - 1.5, ly + 1.5, PLATE, PLATE + 3.5))
    for v in (d["v1"], d["v2"]):
        px, py = fold_xy(d, U_PEG, v)
        t = t.union(cyl(px, py, 1.2, top - 1, H - 2.2))
    return t


def make_sleeve(d):
    """Smooth battery bay: slides in from the bottom edge, closed by the front shell."""
    y0 = -d["L"] / 2 + WALL
    hw, ye = d["battery_width_mm"] / 2 + 1.0, y0 + d["battery_length_mm"] + BAY_ROOM
    zt = PLATE + d["bay"]
    s = box(-hw - SLEEVE, hw + SLEEVE, y0 + 0.6, ye + SLEEVE, PLATE - 0.5, zt + ROOF)
    s = s.cut(box(-hw, hw, y0 - 1, ye, PLATE - 1, zt))
    s = s.cut(box(-5, 5, ye - 1, ye + SLEEVE + 1, PLATE - 1, zt))   # push-out window and heat exit
    return s.cut(box(-6, 6, y0, y0 + 6.6, zt - 1, zt + ROOF + 1))   # lead and finger notch


def make_clip(d):
    """Flat paper-clip finger in the plane of the back plate."""
    x, y0, y1 = -d["W"] / 2, -d["L"] / 2 + 14, d["L"] / 2 - 10
    c = box(x - 6.6, x - 1.4, y0, y1, 0, PLATE).edges("|Z").fillet(2.0)
    return c.union(box(x - 4, x + 1, y1 - 11, y1 - 2.5, 0, PLATE))


# 3 x 5 block letters, one digit per row (bits 4-2-1): flat-sided, so they print cleanly
GLYPHS = {"A": "75755", "S": "74717", "K": "55655", "B": "65656", "E": "74647", "F": "74644",
          "O": "75557", "R": "75655", "C": "74447", "D": "65556", "I": "72227", "N": "75555",
          "G": "74557"}


def lettering(d):
    """Consent reminder, 0.4 deep, mirrored so it reads from the back."""
    c, out = 0.9, []                                 # 0.9 strokes, estimated for a 0.4 nozzle
    for i, word in enumerate(("ASK BEFORE", "RECORDING")):
        x0, y0 = (4 * len(word) - 1) * c / 2, d["byc"] + 5 - 7 * i
        for n, ch in enumerate(word):
            for r, bits in enumerate(GLYPHS.get(ch, "00000")):
                row = int(bits)
                runs = {7: [(0, 3)], 6: [(0, 2)], 5: [(0, 1), (2, 3)], 4: [(0, 1)],
                        2: [(1, 2)], 1: [(2, 3)]}.get(row, [])
                for a, b in runs:
                    out.append(box(x0 - (4 * n + b) * c - 0.02, x0 - (4 * n + a) * c + 0.02,
                                   y0 - (r + 1) * c - 0.02, y0 - r * c + 0.02, -1, 0.4).val())
    return out


def make_back(d):
    W, L, wi = d["W"], d["L"], d["wi"]
    s = page(d, 0, 0, PLATE)
    lip = page(d, WALL + GAP, PLATE - 0.5, PLATE + 1.4).cut(page(d, WALL + GAP + 1.4, 0, PLATE + 2))
    lip = lip.cut(fold_box(d, -BAND, 90, -90, 90, 0, 9)).cut(box(-W, W, -L, -L / 2 + 9, 0, 9))
    s = s.union(lip)
    for x, y in d["screws"]:
        s = s.union(cyl(x, y, 3.75, PLATE - 0.5, PLATE + 1.5))
    s = s.union(make_sleeve(d)).union(make_tower(d))
    yi = -L / 2 + WALL + GAP
    hook = (cq.Workplane("YZ").polyline([(yi + 2, PLATE - 0.5), (yi, PLATE - 0.5), (yi, 3.35),
            (yi - 2.1, 5.45), (yi - 2.1, 6.45), (yi + 2, 6.45)]).close().extrude(3.6))
    guard = page(d, 0.3, 3.6, 9).union(page(d, WALL + GAP, 0, 3.7))
    for x in (wi / 2 - 4.8, -wi / 2 + 1.2):
        s = s.union(hook.translate((x, 0, 0)).intersect(guard))
    for i in range(3):                               # heat slots, outside the battery bay
        s = s.cut(cq.Workplane("XY").center(-W / 2 + 12 + 3.4 * i, L / 2 - d["F"] / 2 - 5)
                  .slot2D(8, 1.6, 90).extrude(PLATE))
    for x, y in d["screws"]:                         # M2 clearance and 4.4 head recess, estimated
        s = s.cut(cyl(x, y, 1.2, -1, 6)).cut(cyl(x, y, 2.2, -1, 1.6))
    if d["clip"] == "yes":
        s = s.union(make_clip(d))
    s = cq.Workplane(obj=s.val().cut(*lettering(d)))
    return s


def crease_clip(d, s, u_out):
    """Keep crease parts inside the shell, letting them reach the sides at the fold."""
    outer = page(d, 0, 0, d["H"] + 9).intersect(
        fold_box(d, u_out, 90, -d["T"] - 0.3, d["T"] + 0.3, 0, d["H"] + 9))
    inner = page(d, WALL + GAP, 0, d["H"] + 9).intersect(
        fold_box(d, -BAND - 1, 90, -90, d["vin"], 0, d["H"] + 9))
    return s.intersect(outer.union(inner)).cut(board_zone(d).intersect(
        fold_box(d, -90, u_out, -90, 90, 0, d["H"] + 20)))


def soft_edge(d, flap):
    """Bevel the curled rim, so the page edge is never a knife edge in TPU."""
    rim = []
    for e in flap.edges("not |Z").vals():
        c = e.positionAt(0.5)
        edge = max(c.x - d["W"] / 2, c.y - d["L"] / 2)
        if c.z > d["H"] - 1.8 and edge > -0.6 and (e.startPoint() - e.endPoint()).Length > 0.5:
            u = (c.x - d["mx"] + c.y - d["my"]) / R2
            if u > 3.0:
                rim.append(e)
    return flap.newObject(rim).chamfer(0.7)


def make_button(d):
    """The folded page corner: anchor strip, living hinge and curled flap in one TPU print."""
    H, T, zb = d["H"], d["T"], d["H"] - FLAP_H
    s = crease_clip(d, fold_box(d, -BAND, 0.25, -90, 90, zb, zb + ANCHOR_T), -2.3)
    hinge = fold_box(d, -0.5, HINGE_W + 0.5, 2 - T, T - 2, zb, zb + HINGE_T)
    # the page curls up, then ends in a 3.2 flat so the tip stays thick enough to print
    a, b = (HINGE_W, H - 0.8), (T - 3.2, H + d["curl"])
    mid = ((a[0] + b[0]) / 2, (a[1] + b[1]) / 2 - 0.22 * (b[1] - a[1]))
    flap = (cq.Workplane("XZ").moveTo(HINGE_W, zb).lineTo(T, zb).lineTo(T, b[1]).lineTo(*b)
            .threePointArc(mid, a).close().extrude(60, both=True)
            .rotate((0, 0, 0), (0, 0, 1), 45).translate((d["mx"], d["my"], 0)))
    end = T - 3.7                                    # flap ends stay 2.0 wide, never a sliver
    flap = flap.intersect(fold_box(d, 0, 90, -end, end, 0, H + 9))
    s = s.union(hinge).union(soft_edge(d, flap.intersect(page(d, 0, 0, H + 9))))
    s = s.intersect(page(d, 0, 0, H + 9))
    for ring in page_lines(d, [H - 3.6], 0.4).vals():
        s = s.cut(cq.Workplane(obj=ring).intersect(fold_box(d, 3, 90, -90, 90, 0, H + 9)))
    for v, r, u in ((d["v1"], 1.45, U_PEG), (d["v2"], 1.45, U_PEG), (d["vled"], 1.65, U_LED)):
        x, y = fold_xy(d, u, v)
        s = s.cut(cyl(x, y, r, zb - 1, zb + 3))
    return s


def make_pipe(d):
    """Glowing crease: a raised ridge that also guards the flap against flat surfaces."""
    H, zb = d["H"], d["H"] - 3.7
    ridge = fold_box(d, -2.3, -0.3, -90, 90, zb, H + d["curl"] + 0.5)
    ridge = ridge.edges(">Z").chamfer(0.5)
    s = ridge.union(fold_box(d, -BAND, -0.3, -90, 90, zb, H - FRONT - 0.1))
    s = crease_clip(d, s, -2.35)
    for v in (d["v1"], d["v2"]):
        x, y = fold_xy(d, U_PEG, v)
        s = s.cut(cyl(x, y, 1.4, zb - 1, zb + 1.8))
    return s


def solids(p):
    key = tuple(sorted(p.items()))
    if key not in CACHE:
        d = dims(p)
        CACHE[key] = (d, {"front_shell": make_front(d), "back_shell": make_back(d),
                          "record_button": make_button(d), "light_pipe": make_pipe(d)})
    return CACHE[key]


def parts(p):
    d, a = solids(p)
    o, z = (0, 0, 0), (0, 0, 1)
    pipe = (a["light_pipe"].translate((-d["mx"], -d["my"], 0)).rotate(o, z, -45)
            .rotate(o, (0, 1, 0), 90))
    b = pipe.val().BoundingBox()
    return {"front_shell": a["front_shell"].rotate(o, (1, 0, 0), 180).translate((0, 0, d["H"])),
            "back_shell": a["back_shell"],
            # crease square to the bed, so the perimeters cross the hinge cleanly
            "record_button": a["record_button"].translate((-d["mx"], -d["my"], FLAP_H - d["H"]))
            .rotate(o, z, -45),
            "light_pipe": pipe.translate((-(b.xmin + b.xmax) / 2, 0, -b.zmin))}


def build(p):
    q = parts(p)
    d = dims(p)
    w, l = d["W"], d["L"]
    places = {"front_shell": (-w / 2 - 8, 0), "back_shell": (w / 2 + 8, 0),
              "record_button": (-w / 2 - 8, l / 2 + d["F"] / 2 + 14),
              "light_pipe": (w / 2 + 8, l / 2 + d["F"] + 12)}
    out = [q[k].translate((x, y, 0)).val() for k, (x, y) in places.items()]
    return cq.Workplane(obj=cq.Compound.makeCompound(out))


def assembled(p):
    return dict(solids(p)[1])
