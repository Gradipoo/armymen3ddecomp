#!/usr/bin/env python3
"""Build the toy mods. Each is one file, DATA/<NAME>.TOY, made only of
our own models, texture and settings, so a mod archive holds no game
data. The host merges packs into every multiplayer level and runs the
toys (components/recomp/toys.cpp). See docs/mods/toy-kit.md.

    python3 tools/toy_mods.py [--out build/mods] [stampede ...]
"""
from __future__ import annotations

import argparse
import math
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import toy_kit as T  # noqa: E402

GREY = (0x60, 0x60, 0x68)



# A flat toy on the ground is drawn by the nearest corner of each
# triangle, so it stays over the ground under it (FUN_80026934 in
# docs/research/re/toy-kit.md). Long triangles would then also show
# through a hill in front, so flat toys are cut into pieces about the size
# of a ground cell. 1100 keeps the largest under 255 faces.
FLAT_LONGEST = 1100


def flat(mesh: T.Mesh) -> T.Mesh:
    return T.subdivide(mesh, FLAT_LONGEST)

def scaled(mesh: T.Mesh, sx: float, sy: float, sz: float, dz: float = 0.0) -> T.Mesh:
    out = T.Mesh()
    out.vertices = [(x * sx, y * sy, z * sz + dz) for x, y, z in mesh.vertices]
    out.faces = [(a, b, c, uv, colours, None if o is None else (o[0] / max(sx, 1e-6), o[1] / max(sy, 1e-6), o[2] / max(sz, 1e-6)))
                 for a, b, c, uv, colours, o in mesh.faces]
    return out


def region(u0, v0, u1, v1):
    """The four corner texels of a texture region."""
    return [(u0, v0), (u1, v0), (u1, v1), (u0, v1)]


# --- Slipper Stampede -------------------------------------------------------

STAMPEDE_SETTINGS = {
    "StartMs": 180000, "FirstGapMs": 6000, "LastGapMs": 1500, "RampMs": 120000,
    "WarnMs": 1600, "FallMs": 350, "RestMs": 700, "RiseMs": 600, "DropHeight": 6000,
    "Near": 2500, "Radius": 1400, "Damage": 150,
}
STAMPEDE_NOTES = {
    "StartMs": "match time before sudden death",
    "FirstGapMs": "between stomps at first",
    "LastGapMs": "between stomps at the end of the ramp",
    "Near": "how far from a sarge a foot lands",
    "Damage": "at the centre; a sarge has 110",
}


def stampede_texture() -> bytes:
    palette = [(31, 31, 31), (31, 24, 27), (26, 18, 22), (3, 3, 4), (20, 20, 21), (8, 12, 26)]

    def texel(u, v):
        if u < 8 and v < 8:
            return 1
        if v < 16 and u < 32:      # fuzz
            return 2 if (u * 7 + v * 13) % 5 else 3
        if v < 16 and u < 48:      # tread
            return 5 if (v // 2) % 2 else 4
        if v < 16:                 # laces
            return 1 if v % 4 < 2 and 50 < u < 62 else 6
        if u < 32:                 # shadow, a dither
            return 4 if (u + v) % 2 == 0 else 0
        return 1
    return T.texture("STAMPEDE", palette, texel)


FUZZ_UV = region(10, 2, 30, 14)
TREAD_UV = region(34, 2, 46, 14)
LACES_UV = region(49, 1, 62, 14)
SHADOW_UV = region(2, 18, 30, 29)


def slipper() -> T.Mesh:
    """A fuzzy bunny slipper, toe along +y, about 2800 long. Kept near
    100 faces: every face drawn costs primitive buffer (toy-kit.md)."""
    pink = (0xc0, 0x80, 0xa0)
    m = T.Mesh()
    m.merge(scaled(T.cylinder(1, 0, 1, (0x70, 0x60, 0x68), segments=8, top=False, uv=TREAD_UV), 560, 1400, 160))
    m.merge(scaled(T.sphere(1, pink, rings=4, segments=8, uv=FUZZ_UV), 600, 1300, 520, dz=200))
    m.merge(scaled(T.sphere(1, pink, rings=3, segments=6, uv=FUZZ_UV), 420, 380, 360), 0, 1100, 520)
    for side in (-1, 1):
        m.merge(scaled(T.sphere(1, (0xe0, 0xa0, 0xb8), rings=2, segments=4, uv=FUZZ_UV), 110, 70, 420),
                side * 170, 1000, 1050)
    m.merge(scaled(T.sphere(1, (0xff, 0x50, 0x70), rings=2, segments=4), 80, 60, 60), 0, 1480, 520)
    return m


def sneaker() -> T.Mesh:
    """A high top sneaker, toe along +y, about 3000 long."""
    m = T.Mesh()
    m.merge(scaled(T.cylinder(1, 0, 1, (0xa0, 0xa0, 0xa0), segments=8, top=True, uv=TREAD_UV,
                              top_colour=(0xf0, 0xf0, 0xf0)), 620, 1500, 230))
    m.merge(scaled(T.sphere(1, (0x60, 0x70, 0xe0), rings=4, segments=8, uv=LACES_UV), 560, 1300, 600, dz=230),
            0, 100, 0)
    m.merge(scaled(T.cylinder(1, 0, 1, (0x50, 0x60, 0xd0), segments=8, top=True, uv=LACES_UV,
                              top_colour=(0x18, 0x18, 0x20)), 480, 520, 900), 0, -650, 230)
    return m


def shadow(radius: float) -> T.Mesh:
    """A dithered dark disc a little above the ground, with a skirt into
    it for slopes."""
    m = T.Mesh()
    segments = 10
    centre = m.add(0, 0, 40)
    rim = [m.add(radius * math.cos(2 * math.pi * k / segments), radius * math.sin(2 * math.pi * k / segments), 40)
           for k in range(segments)]
    low = [m.add(radius * math.cos(2 * math.pi * k / segments), radius * math.sin(2 * math.pi * k / segments), -200)
           for k in range(segments)]
    dark = (0x80, 0x80, 0x80)
    for k in range(segments):
        n = (k + 1) % segments
        m.face(centre, rim[k], rim[n], dark, (SHADOW_UV[0], SHADOW_UV[1], SHADOW_UV[2]), (0, 0, 1))
        m.quad(low[k], low[n], rim[n], rim[k], dark, SHADOW_UV, (math.cos(2 * math.pi * (k + 0.5) / segments),
                                                             math.sin(2 * math.pi * (k + 0.5) / segments), 0))
    return m


def build_stampede() -> bytes:
    full = 1500
    models = {"SLIPPER": slipper(), "SNEAKER": sneaker()}
    for k in range(4):
        models[f"SHADOW{k + 1}"] = flat(shadow(full * (k + 1) / 4))
    settings = T.settings_text("Slipper Stampede, sudden death", STAMPEDE_SETTINGS, STAMPEDE_NOTES)
    return T.write_pack(models, stampede_texture(), settings)


# --- Bowling Ball ------------------------------------------------------------

BOWLING_SETTINGS = {
    "FirstPinMs": 40000, "PinGapMs": 45000, "Pickup": 450, "AimMs": 8000, "TurnSpeed": 1400,
    "Speed": 5200, "Range": 70000, "Climb": 450, "Start": 900, "HitEveryMs": 250,
    "Radius": 900, "Damage": 45, "RestMs": 1200, "BallSize": 650,
}
BOWLING_NOTES = {
    "FirstPinMs": "match time before the first pin",
    "PinGapMs": "after a roll, before the next pin",
    "TurnSpeed": "aim turn a second, 4096 to a circle",
    "Climb": "a rise this steep in one step stops the ball",
    "Damage": "each hit near the ball; a sarge has 110",
    "BallSize": "the ball's radius; the model is built at this size",
}


def bowling_texture() -> bytes:
    palette = [(31, 31, 31), (4, 6, 18), (8, 10, 26), (14, 6, 24), (28, 4, 4), (31, 28, 6)]

    def texel(u, v):
        if u < 8 and v < 8:
            return 1
        if u < 32 and v < 16:      # marbled ball
            swirl = int(4 * math.sin(u * 0.45 + 2.5 * math.sin(v * 0.6)) + 4 * math.cos(v * 0.35 + u * 0.1))
            return 2 if swirl > 2 else (4 if swirl < -3 else 3)
        if u < 64 and v < 16:      # lane dashes, solid yellow with a red edge
            return 4 if v in (2, 13) else 5
        return 1
    return T.texture("BOWLING", palette, texel)


MARBLE_UV = region(9, 1, 30, 14)
DASH_UV = region(32, 2, 63, 13)


BALL_RADIUS = 650


def bowling_ball(radius=BALL_RADIUS) -> T.Mesh:
    """Centred on the origin, so it spins about its middle; the host lifts
    it by its radius (Radius in the settings is the hit reach). Three
    finger holes on top."""
    m = scaled(T.sphere(1, (0x90, 0x90, 0xb0), rings=6, segments=10, uv=MARBLE_UV), radius, radius, radius)
    # The faces round the top vertex become the holes' dark rim.
    holes = {0, 3, 6}
    faces = []
    for index, (a, b, c, uv, colours, outward) in enumerate(m.faces):
        if index < 20 and (index // 2) in holes:
            colours = ((0x10, 0x10, 0x14),) * 3
        faces.append((a, b, c, uv, colours, outward))
    m.faces = faces
    return m


def bowling_pin() -> T.Mesh:
    """A white pin with two red stripes, about 1100 tall."""
    white, red = (0xe8, 0xe8, 0xe8), (0xff, 0x30, 0x30)
    profile = [(0, 0), (160, 0), (260, 200), (290, 380), (220, 560), (130, 680), (120, 760),
               (150, 840), (170, 940), (130, 1060), (0, 1110)]
    colours = [white, white, white, white, white, red, red, white, white, white]
    return T.lathe(profile, colours, segments=8)


LANE_DASH, LANE_WIDTH, LANE_LIFT = 800, 420, 90


def bowling_dash() -> T.Mesh:
    """One dash of the aim lane, along +y. The host lays several, each on
    the ground under it, so the lane follows the hills."""
    m = T.Mesh()
    w, h, z = LANE_WIDTH / 2, LANE_DASH / 2, LANE_LIFT
    a, b, c, d = m.add(-w, -h, z), m.add(w, -h, z), m.add(w, h, z), m.add(-w, h, z)
    m.quad(a, b, c, d, (0xff, 0xff, 0xff), DASH_UV)
    return m


def bowling_arrow() -> T.Mesh:
    """The lane's end: an arrow head pointing along +y."""
    m = T.Mesh()
    w, h, z = LANE_WIDTH * 1.5, LANE_DASH / 2, LANE_LIFT
    m.face(m.add(-w, -h, z), m.add(w, -h, z), m.add(0, h + 300, z), (0xff, 0xff, 0xff),
           (DASH_UV[0], DASH_UV[1], DASH_UV[2]))
    return m


def build_bowling() -> bytes:
    models = {"BALL": bowling_ball(BOWLING_SETTINGS["BallSize"]), "PIN": bowling_pin(), "DASH": bowling_dash(),
              "ARROW": bowling_arrow()}
    settings = T.settings_text("Bowling Ball", BOWLING_SETTINGS, BOWLING_NOTES)
    return T.write_pack(models, bowling_texture(), settings)


# --- Lava -------------------------------------------------------------------

LAVA_RADII = [600, 1000, 1500, 2000, 2600, 3200]
LAVA_SETTINGS = {
    "FirstMs": 30000, "GapMs": 25000, "GrowMs": 12000, "Most": 6, "KeepAway": 2500,
    "BurnEveryMs": 500, "Damage": 10,
    **{f"Radius{k + 1}": r for k, r in enumerate(LAVA_RADII)},
}
LAVA_NOTES = {
    "FirstMs": "match time before the first patch",
    "GapMs": "between new patches",
    "GrowMs": "between sizes of one patch",
    "Most": "patches at once, up to 8",
    "KeepAway": "a new patch opens this far from every sarge",
    "Damage": "each burn at a patch's middle; a sarge has 110",
    "Radius1": "burn reach of each size; the models are built at these sizes",
}


def lava_texture() -> bytes:
    palette = [(31, 31, 31), (31, 30, 12), (31, 22, 4), (31, 13, 2), (24, 5, 2), (9, 3, 2)]

    def texel(u, v):
        if u < 8 and v < 8:
            return 1
        if u < 40 and v < 30:
            heat = (math.sin(u * 0.55 + math.sin(v * 0.4) * 2.2) + math.sin(v * 0.47 - u * 0.21)
                    + 0.6 * math.sin((u + v) * 1.3))
            if heat > 1.3:
                return 2
            if heat > 0.4:
                return 3
            if heat > -0.6:
                return 4
            if heat > -1.4:
                return 5
            return 6
        return 1
    return T.texture("LAVA", palette, texel)


def lava_patch(radius: float) -> T.Mesh:
    """A glowing disc a little above the ground and a skirt into it, so a
    tilted patch on a bumpy slope has no gap. About 36 faces."""
    m = T.Mesh()
    segments = 12
    centre = m.add(0, 0, 30)
    rim, low = [], []
    for k in range(segments):
        a = 2 * math.pi * k / segments
        wobble = 1 + 0.12 * math.sin(3 * a + radius) + 0.06 * math.cos(5 * a)
        rim.append(m.add(radius * wobble * math.cos(a), radius * wobble * math.sin(a), 12))
        low.append(m.add(radius * wobble * math.cos(a), radius * wobble * math.sin(a), -200))
    hot, edge = (0xff, 0xf0, 0xc0), (0xd0, 0x90, 0x60)

    def uv(index):
        x, y, _ = m.vertices[index]
        return (round(20 + 18 * x / (radius * 1.2)), round(15 + 13 * y / (radius * 1.2)))
    for k in range(segments):
        n = (k + 1) % segments
        m.face(centre, rim[k], rim[n], (hot, edge, edge), (uv(centre), uv(rim[k]), uv(rim[n])), (0, 0, 1))
        a = 2 * math.pi * (k + 0.5) / segments
        m.quad(low[k], low[n], rim[n], rim[k], (0x90, 0x40, 0x30), [(30, 25), (36, 25), (36, 28), (30, 28)],
               (math.cos(a), math.sin(a), 0))
    return m


def build_lava() -> bytes:
    models = {f"PATCH{k + 1}": flat(lava_patch(r)) for k, r in enumerate(LAVA_RADII)}
    settings = T.settings_text("Lava", LAVA_SETTINGS, LAVA_NOTES)
    return T.write_pack(models, lava_texture(), settings)


# --- Lunchbox Drop ---------------------------------------------------------

LUNCHBOX_SETTINGS = {
    "FirstMs": 60000, "GapMs": 90000, "WarnMs": 2500, "FallMs": 700, "DropHeight": 9000,
    "StandMs": 60000, "AfterPrizeMs": 8000, "LeaveMs": 1500, "Damage": 120, "Radius": 3000,
    "OpenMs": 5000, "UnfoldMs": 1500, "Step": 320, "ScaleUp": 1300, "ScaleUpMs": 1000, "KeepAway": 4000, "Flat": 400, "Prize": 6, "Ammo": 10, "Pickup": 450,
}
LUNCHBOX_NOTES = {
    "FirstMs": "match time before the first drop",
    "GapMs": "from one lunchbox leaving to the next drop",
    "StandMs": "the lunchbox stays this long at most",
    "AfterPrizeMs": "and this long after the weapon is taken",
    "Damage": "under the lunchbox as it lands; a sarge has 110",
    "OpenMs": "it lands shut; the lid swings open this long",
    "UnfoldMs": "then the dollhouse pops up; the floors and the weapon after",
    "HingeY": "the lid's hinge in the lunchbox's frame; rebuild the pack to change it",
    "Step": "the highest step a sarge can climb",
    "ScaleUp": "pushing against a ledge this high or lower",
    "ScaleUpMs": "this long climbs it",
    "KeepAway": "it falls this far from every sarge",
    "Flat": "the ground under it may vary this much",
    "Prize": "4 mortar, 5 bazooka, 6 flamethrower, 7 rifle, 8 explosives, 9 grenades, 12 mines",
    "Ammo": "shots in the prize",
    "Pickup": "how near the prize a sarge takes it",
}
# The floors: (x0, y0, x1, y1, low, high, rise) in the lunchbox's frame,
# the front to -y. They make the models below as well, so the two agree.
TRAY = (-2600, -1800, 2600, 1800)
WALL, WALL_TOP, TRAY_FLOOR = 150, 700, 120
# The dollhouse stands against the back of the tray, over its back wall,
# so no slot is left behind it to fall into.
STORY1 = (-2200, -300, 2200, TRAY[3], 1300)
STAIRS1 = (1300, -1500, 2200, -300, TRAY_FLOOR, 1300, 1)
STORY2 = (-2200, 300, 600, TRAY[3], 2500)
STAIRS2 = (600, 700, 2000, TRAY[3], 1300, 2500, 4)
CHIMNEY = (-2000, 1150, -1550, 1550, 3100)
# The lid: hinged on the back rim, as deep as the tray, a shallow cover
# with a carry handle and a latch. Open, it lies at 190 degrees, a ramp
# from the rim down to the ground behind.
LID_RIM, LID_TOP = 200, 260
LID_OPEN = math.radians(190)
LID_FAR = (TRAY[3] - TRAY[1]) * -math.cos(LID_OPEN)      # how far behind the hinge it reaches
LID_LOW = WALL_TOP + (TRAY[3] - TRAY[1]) * math.sin(LID_OPEN)  # the far edge's height
RULER = (1350, -4400, 2150, TRAY[1], -700, WALL_TOP, 1)
PRIZE_AT = (-900, 950)
LUNCHBOX_FLOORS = [
    (*TRAY, 0, TRAY_FLOOR, 0),
    (TRAY[0], TRAY[1], TRAY[2], TRAY[1] + WALL, 0, WALL_TOP, 0),
    (TRAY[0], TRAY[3] - WALL, TRAY[2], TRAY[3], 0, WALL_TOP, 0),
    (TRAY[0], TRAY[1], TRAY[0] + WALL, TRAY[3], 0, WALL_TOP, 0),
    (TRAY[2] - WALL, TRAY[1], TRAY[2], TRAY[3], 0, WALL_TOP, 0),
    (TRAY[0], TRAY[3], TRAY[2], TRAY[3] + round(LID_FAR), round(LID_LOW), WALL_TOP, 2),
    RULER,
    (*STORY1[:4], 0, STORY1[4], 0),
    STAIRS1,
    (*STORY2[:4], 0, STORY2[4], 0),
    STAIRS2,
    (*CHIMNEY[:4], 0, CHIMNEY[4], 0),
]


def lunchbox_texture() -> bytes:
    palette = [(31, 31, 31), (27, 5, 5), (17, 2, 3), (31, 27, 6), (31, 20, 24), (14, 22, 31), (8, 10, 24),
               (24, 17, 8), (15, 9, 4), (6, 22, 8), (3, 3, 4), (18, 18, 20), (30, 28, 22), (24, 12, 18)]
    white, red, dark_red, yellow, pink, glass, blue, wood, dark_wood, green, black, grey, cream, plum = range(1, 15)

    def star(u, v, cu, cv):
        du, dv = abs(u - cu), abs(v - cv)
        return du + dv <= 3 or (du <= 4 and dv == 0) or (dv <= 4 and du == 0)

    def texel(u, v):
        if u < 8 and v < 8:
            return white
        if u < 24 and v < 16:                       # lunchbox paint with stars
            if star(u, v, 12, 4) or star(u, v, 19, 11):
                return yellow
            return dark_red if v == 15 else red
        if u < 40 and v < 16:                       # wallpaper with a window
            w = u - 24
            if 3 <= w <= 12 and 3 <= v <= 11:
                return white if w in (3, 7, 8, 12) or v in (3, 7, 11) else glass
            return plum if (w + v) % 6 == 0 else pink
        if u < 56 and v < 16:                       # door, cream with a knob
            w = u - 40
            if 4 <= w <= 11 and v >= 3:
                return yellow if (w, v) == (10, 10) else (dark_wood if w in (4, 11) or v == 3 else wood)
            return pink
        if v < 16:
            return grey
        if v < 24 and u < 32:                       # ruler
            return dark_wood if (u % 4 == 0 and v < 18 + (u % 16 == 0) * 3) else yellow
        if v < 24 and u < 48:                       # stairs
            return dark_wood if v % 4 == 0 else wood
        if u < 32:                                  # floor boards
            return dark_wood if v % 3 == 0 or (u + 7 * (v // 3)) % 11 == 0 else wood
        if u < 48:                                  # present, green with a red ribbon
            return red if 38 <= u <= 41 or 26 <= v <= 27 else green
        return black if (u + v) % 2 == 0 else 0     # shadow
    return T.texture("LUNCHBOX", palette, texel)


PAINT_UV = region(9, 1, 23, 14)
PAINT_EDGE_UV = region(9, 14, 23, 15)
WALLPAPER_UV = region(24, 0, 39, 15)
DOOR_UV = region(40, 0, 55, 15)
METAL_UV = region(57, 2, 62, 13)
RULER_UV = region(0, 16, 31, 23)
STAIRS_UV = region(32, 16, 47, 23)
BOARDS_UV = region(0, 24, 31, 30)
PRESENT_UV = region(32, 24, 47, 30)
LUNCH_SHADOW_UV = region(49, 17, 62, 30)
PLAIN = (0x80, 0x80, 0x80)


def panel(m: T.Mesh, corners, uv, outward, colour=PLAIN):
    m.quad(*[m.add(*p) for p in corners], colour, uv, outward)


def solid(m: T.Mesh, x0, y0, x1, y1, z0, z1, side_uv, top_uv, front_uv=None, front_panels=1):
    """A block with a top, four sides and, on its front (-y), panels side
    by side so a window does not stretch."""
    panel(m, [(x0, y0, z1), (x1, y0, z1), (x1, y1, z1), (x0, y1, z1)], top_uv, (0, 0, 1))
    step = (x1 - x0) / front_panels
    for k in range(front_panels):
        a, b = x0 + k * step, x0 + (k + 1) * step
        panel(m, [(a, y0, z1), (b, y0, z1), (b, y0, z0), (a, y0, z0)], front_uv or side_uv, (0, -1, 0))
    panel(m, [(x1, y0, z1), (x1, y1, z1), (x1, y1, z0), (x1, y0, z0)], side_uv, (1, 0, 0))
    panel(m, [(x0, y1, z1), (x0, y0, z1), (x0, y0, z0), (x0, y1, z0)], side_uv, (-1, 0, 0))
    panel(m, [(x1, y1, z1), (x0, y1, z1), (x0, y1, z0), (x1, y1, z0)], side_uv, (0, 1, 0))


def ramp(m: T.Mesh, x0, y0, x1, y1, low, high, rise, uv, thick=80, bottom=0):
    """A slope as the floor list gives it, with its two sides down to
    bottom."""
    def z(x, y):
        if rise == 1:
            return low + (high - low) * (y - y0) / (y1 - y0)
        if rise == 2:
            return low + (high - low) * (y1 - y) / (y1 - y0)
        if rise == 3:
            return low + (high - low) * (x - x0) / (x1 - x0)
        return low + (high - low) * (x1 - x) / (x1 - x0)
    top = [(x0, y0), (x1, y0), (x1, y1), (x0, y1)]
    panel(m, [(x, y, z(x, y) + thick) for x, y in top], uv, (0, 0, 1))
    for (ax, ay), (bx, by) in zip(top, top[1:] + top[:1]):
        za, zb = z(ax, ay) + thick, z(bx, by) + thick
        if max(za, zb) <= bottom + 1:
            continue
        outward = (by - ay, -(bx - ax), 0)
        panel(m, [(ax, ay, za), (bx, by, zb), (bx, by, bottom), (ax, ay, bottom)], STAIRS_UV, outward,
              (0x60, 0x60, 0x60))


def lunchbox() -> T.Mesh:
    m = T.Mesh()
    x0, y0, x1, y1 = TRAY
    # The tray: outside walls into the ground, inside walls, rims, floor.
    for a, b, out in (((x0, y0), (x1, y0), (0, -1, 0)), ((x1, y0), (x1, y1), (1, 0, 0)),
                      ((x1, y1), (x0, y1), (0, 1, 0)), ((x0, y1), (x0, y0), (-1, 0, 0))):
        panel(m, [(*a, WALL_TOP), (*b, WALL_TOP), (*b, -500), (*a, -500)], PAINT_UV, out)
    i0, j0, i1, j1 = x0 + WALL, y0 + WALL, x1 - WALL, y1 - WALL
    # Inside, where sarges walk beside them, the walls and floor are cut
    # finer, as the dollhouse is. Cutting the whole box so would not fit
    # the draw buffer on map 4.
    inside = T.Mesh()
    for a, b, out in (((i0, j0), (i1, j0), (0, 1, 0)), ((i1, j0), (i1, j1), (-1, 0, 0)),
                      ((i1, j1), (i0, j1), (0, -1, 0)), ((i0, j1), (i0, j0), (1, 0, 0))):
        panel(inside, [(*a, WALL_TOP), (*b, WALL_TOP), (*b, TRAY_FLOOR), (*a, TRAY_FLOOR)], METAL_UV, out)
    for corners in (((x0, y0), (x1, y0), (i1, j0), (i0, j0)), ((x1, y0), (x1, y1), (i1, j1), (i1, j0)),
                    ((x1, y1), (x0, y1), (i0, j1), (i1, j1)), ((x0, y1), (x0, y0), (i0, j0), (i0, j1))):
        panel(m, [(*p, WALL_TOP) for p in corners], PAINT_EDGE_UV, (0, 0, 1))
    panel(inside, [(i0, j0, TRAY_FLOOR), (i1, j0, TRAY_FLOOR), (i1, j1, TRAY_FLOOR), (i0, j1, TRAY_FLOOR)],
          BOARDS_UV, (0, 0, 1))
    m.merge(T.subdivide(inside, HOUSE_LONGEST))
    # A ruler leant on the front wall to climb in.
    ramp(m, *RULER[:6], RULER[6], RULER_UV, thick=60, bottom=-700)
    return m


# The dollhouse's walls are cut into pieces no longer than this, so a
# sarge beside a wall sorts nearer the right side of it (each triangle
# goes in the order table by its farthest corner). 108 faces.
HOUSE_LONGEST = 2000


def lid() -> T.Mesh:
    """The lid, shut, with its hinge at the origin: it reaches forward
    along -y, its rim from z 0 to LID_RIM. The host turns it open."""
    m = T.Mesh()
    x0, x1, y0, y1 = TRAY[0], TRAY[2], -(TRAY[3] - TRAY[1]), 0
    w = 40
    # Painted outside, plain metal inside.
    panel(m, [(x0, y0, LID_TOP), (x1, y0, LID_TOP), (x1, y1, LID_TOP), (x0, y1, LID_TOP)], PAINT_UV, (0, 0, 1))
    panel(m, [(x0 + w, y1 - w, LID_RIM), (x1 - w, y1 - w, LID_RIM), (x1 - w, y0 + w, LID_RIM), (x0 + w, y0 + w, LID_RIM)],
          METAL_UV, (0, 0, -1))
    for a, b, out in (((x0, y0), (x1, y0), (0, -1, 0)), ((x1, y0), (x1, y1), (1, 0, 0)),
                      ((x1, y1), (x0, y1), (0, 1, 0)), ((x0, y1), (x0, y0), (-1, 0, 0))):
        panel(m, [(*a, LID_TOP), (*b, LID_TOP), (*b, 0), (*a, 0)], PAINT_UV, out)
    i0, j0, i1, j1 = x0 + w, y0 + w, x1 - w, y1 - w
    for a, b, out in (((i1, j0), (i0, j0), (0, 1, 0)), ((i1, j1), (i1, j0), (-1, 0, 0)),
                      ((i0, j1), (i1, j1), (0, -1, 0)), ((i0, j0), (i0, j1), (1, 0, 0))):
        panel(m, [(*a, 0), (*b, 0), (*b, LID_RIM), (*a, LID_RIM)], METAL_UV, out)
    # The carry handle across the middle of the top.
    middle = (y0 + y1) / 2
    for x in (-650, 570):
        solid(m, x, middle - 50, x + 80, middle + 50, LID_TOP, LID_TOP + 320, METAL_UV, METAL_UV)
    solid(m, -650, middle - 60, 650, middle + 60, LID_TOP + 320, LID_TOP + 400, METAL_UV, METAL_UV)
    # The latch at the front, over the tray's front wall when shut.
    panel(m, [(-260, y0 - 20, 120), (260, y0 - 20, 120), (260, y0 - 20, -260), (-260, y0 - 20, -260)],
          METAL_UV, (0, -1, 0))
    panel(m, [(260, y0 - 20, 120), (-260, y0 - 20, 120), (-260, y0 - 20, -260), (260, y0 - 20, -260)],
          METAL_UV, (0, 1, 0))
    return m


def dollhouse() -> T.Mesh:
    m = T.Mesh()
    sx0, sy0, sx1, sy1, top1 = STORY1
    solid(m, sx0, sy0, sx1, sy1, TRAY_FLOOR, top1, WALLPAPER_UV, BOARDS_UV, WALLPAPER_UV, 3)
    # A door in the middle of the ground floor.
    panel(m, [(-350, sy0 - 4, 1000), (350, sy0 - 4, 1000), (350, sy0 - 4, TRAY_FLOOR), (-350, sy0 - 4, TRAY_FLOOR)],
          DOOR_UV, (0, -1, 0))
    tx0, ty0, tx1, ty1, top2 = STORY2
    solid(m, tx0, ty0, tx1, ty1, top1, top2, WALLPAPER_UV, BOARDS_UV, WALLPAPER_UV, 2)
    ramp(m, *STAIRS1[:6], STAIRS1[6], STAIRS_UV, bottom=TRAY_FLOOR)
    ramp(m, *STAIRS2[:6], STAIRS2[6], STAIRS_UV, bottom=top1)
    cx0, cy0, cx1, cy1, ctop = CHIMNEY
    solid(m, cx0, cy0, cx1, cy1, top2, ctop, PAINT_UV, METAL_UV)
    return m


def present(size=420) -> T.Mesh:
    m = T.Mesh()
    h = size / 2
    solid(m, -h, -h, h, h, 0, size, PRESENT_UV, PRESENT_UV)
    bow = (0xff, 0x60, 0x60)
    for a in (0, math.pi / 2):
        c, s = math.cos(a) * h * 0.8, math.sin(a) * h * 0.8
        m.quad(m.add(-c, -s, size), m.add(c, s, size), m.add(c * 0.4, s * 0.4, size + 260),
               m.add(-c * 0.4, -s * 0.4, size + 260), bow)
    return m


def lunch_shadow() -> T.Mesh:
    m = T.Mesh()
    x0, y0, x1, y1 = TRAY[0] - 100, TRAY[1] - 100, TRAY[2] + 100, TRAY[3] + 100
    # Tiles, so the dither stays fine on a shadow this wide.
    across, down = 6, 4
    for i in range(across):
        for j in range(down):
            a, b = x0 + (x1 - x0) * i / across, x0 + (x1 - x0) * (i + 1) / across
            c, d = y0 + (y1 - y0) * j / down, y0 + (y1 - y0) * (j + 1) / down
            panel(m, [(a, c, 40), (b, c, 40), (b, d, 40), (a, d, 40)], LUNCH_SHADOW_UV, (0, 0, 1))
    for a, b, out in (((x0, y0), (x1, y0), (0, -1, 0)), ((x1, y0), (x1, y1), (1, 0, 0)),
                      ((x1, y1), (x0, y1), (0, 1, 0)), ((x0, y1), (x0, y0), (-1, 0, 0))):
        panel(m, [(*a, 40), (*b, 40), (*b, -200), (*a, -200)], LUNCH_SHADOW_UV, out)
    return m


def build_lunchbox() -> bytes:
    models = {"LUNCHBOX": lunchbox(), "LID": lid(), "HOUSE": T.subdivide(dollhouse(), HOUSE_LONGEST), "PRESENT": present(), "LSHADOW": flat(lunch_shadow())}
    settings = T.settings_text("Lunchbox Drop", {**LUNCHBOX_SETTINGS, "PrizeX": PRIZE_AT[0], "PrizeY": PRIZE_AT[1],
                                                "HingeY": TRAY[3], "HingeZ": WALL_TOP},
                               LUNCHBOX_NOTES)
    settings += "; Floors to climb, in the lunchbox's frame: x0, y0, x1, y1, low, high, rise.\r\n"
    settings += "".join(f"Floor = {', '.join(str(v) for v in floor)}\r\n" for floor in LUNCHBOX_FLOORS)
    return T.write_pack(models, lunchbox_texture(), settings)


# --- Bead Maze --------------------------------------------------------------

BEAD_SETTINGS = {
    "FirstMs": 20000, "Stops": 8, "High": 2600, "Low": 300, "Clear": 700, "Piece": 8000, "Beads": 6,
    "Slow": 1500, "PauseMs": 4000, "RebuildMs": 90000, "Fast": 4200, "Board": 700, "Reach": 900, "HopMs": 2000, "RideMs": 20000, "BeadSize": 280,
}
BEAD_NOTES = {
    "FirstMs": "match time before the wire appears",
    "Stops": "where the wire dips to the ground, 3 to 8",
    "High": "the wire above the ground between stops",
    "Low": "the wire above the ground at a stop",
    "Clear": "and at least this elsewhere",
    "Piece": "the longest straight piece, 1000 to 12000",
    "Beads": "1 to 8",
    "Slow": "an empty bead, a second",
    "PauseMs": "an empty bead waits this long at each stop",
    "RebuildMs": "then the wire moves to where the sarges have been since; 0 never",
    "Fast": "a bead with a rider, a second",
    "Board": "how near a bead a sarge gets on",
    "Reach": "the highest a bead can be above a sarge's feet to get on",
    "HopMs": "after letting go, before riding again",
    "RideMs": "after this, the bead lets its rider off at the next stop",
    "BeadSize": "the bead's radius; rebuild the pack to change the models",
}
BEAD_PAINTS = ["red", "yellow", "blue", "green"]


def beads_texture() -> bytes:
    palette = [(31, 31, 31), (29, 5, 5), (21, 3, 3), (31, 27, 5), (25, 20, 3), (6, 12, 30), (4, 8, 22),
               (6, 25, 8), (4, 18, 5), (28, 8, 6)]
    white, wire_red = 1, 10
    paint = {"red": (2, 3), "yellow": (4, 5), "blue": (6, 7), "green": (8, 9)}

    def texel(u, v):
        if u < 8 and v < 8:
            return white
        if v < 16:                       # painted wood, a soft grain
            light, dark = paint[BEAD_PAINTS[min(3, (u - 8) // 12)]] if u < 56 else (white, white)
            return dark if (u + 2 * (v // 3)) % 7 == 0 else light
        return wire_red
    return T.texture("BEADS", palette, texel)


def paint_uv(k):
    return region(9 + 12 * k, 1, 18 + 12 * k, 14)


WIRE_UV = region(4, 18, 20, 28)


def bead(k, radius=280) -> T.Mesh:
    """A fat wooden bead, round in the middle and flat where the wire
    goes through, its hole along y, so the model's y runs along the wire."""
    profile = [(radius * 0.35, -radius * 0.95), (radius * 0.75, -radius * 0.8), (radius, -radius * 0.35),
               (radius, radius * 0.35), (radius * 0.75, radius * 0.8), (radius * 0.35, radius * 0.95)]
    m = T.lathe(profile, [PLAIN] * len(profile), segments=8, uv=paint_uv(k))
    # The lathe turns round z; lay it on its side so the hole runs along y.
    m.vertices = [(x, z, y) for x, y, z in m.vertices]
    m.faces = [(a, c, b, (uv[0], uv[2], uv[1]), (cl[0], cl[2], cl[1]),
                None if o is None else (o[0], o[2], o[1])) for a, b, c, uv, cl, o in m.faces]
    return m


def wire(length=4096, radius=45) -> T.Mesh:
    """A thin three-sided wire from y 0 to y 4096. The host stretches it
    to each piece. Two loose points widen its bounds, so a piece up to
    three times as long is not dropped when its start is off screen."""
    m = T.Mesh()
    ring = [(radius * math.cos(a), radius * math.sin(a)) for a in (math.pi / 2, math.pi * 7 / 6, math.pi * 11 / 6)]
    near = [m.add(x, 0, z) for x, z in ring]
    far = [m.add(x, length, z) for x, z in ring]
    for k in range(3):
        n = (k + 1) % 3
        mid = (ring[k][0] + ring[n][0]) / 2, (ring[k][1] + ring[n][1]) / 2
        m.quad(near[k], near[n], far[n], far[k], PLAIN, WIRE_UV, (mid[0], 0, mid[1]))
    m.add(0, -length, 0)
    m.add(0, 2 * length, 0)
    return m


def build_beads() -> bytes:
    models = {"WIRE": wire()}
    for k in range(len(BEAD_PAINTS)):
        models[f"BEAD{k + 1}"] = bead(k, BEAD_SETTINGS["BeadSize"])
    settings = T.settings_text("Bead Maze", BEAD_SETTINGS, BEAD_NOTES)
    return T.write_pack(models, beads_texture(), settings)


# --- Letter Block (the Jack-in-the-Box mode) -------------------------------

JACK_SETTINGS = {
    "Lives": 3, "StartMs": 15000, "FuseMs": 40000, "PassReach": 700, "PassBackMs": 3000, "PopMs": 3000, "FallMs": 400, "Hover": 1700,
    "Damage": 300, "EventGapMs": 12000, "EventReach": 600, "BonusMs": 8000, "ComboLength": 5, "ComboMs": 7000,
    "SimonLength": 3, "SimonMs": 15000, "SimonSpread": 1500, "TileSize": 450, "ScrambleMs": 12000,
}
JACK_NOTES = {
    "Lives": "each player's, 1 to 9",
    "StartMs": "match time before the first box",
    "FuseMs": "a new box",
    "PassReach": "how near the other sarge the box passes",
    "PassBackMs": "the box cannot come straight back",
    "PopMs": "after a pop, before the next box",
    "FallMs": "the block's drop onto its holder",
    "Hover": "the block hangs this high over its holder, and sinks to half in the last 10 seconds",
    "Damage": "the pop, at the holder; a sarge has 110",
    "EventGapMs": "between events",
    "BonusMs": "a won event takes this off the fuse",
    "ComboMs": "time for a combo",
    "SimonMs": "time for Simon Says",
    "TileSize": "half a tile's width; rebuild the pack to change the models",
    "ScrambleMs": "a lost event mixes up the controls this long",
}


# The letters on the block, 5 by 6.
LETTERS = [
    [" ### ", "#   #", "#   #", "#####", "#   #", "#   #"],
    ["#### ", "#   #", "#### ", "#   #", "#   #", "#### "],
    [" ####", "#    ", "#    ", "#    ", "#    ", " ####"],
]
JACK_BLOCK = 1100


def jack_texture() -> bytes:
    palette = [(31, 31, 31), (29, 4, 4), (18, 2, 2), (5, 10, 29), (3, 5, 18), (31, 27, 4), (22, 16, 2),
               (5, 24, 7), (3, 15, 4), (30, 25, 22), (2, 2, 3), (31, 16, 3), (18, 6, 24), (16, 26, 31)]
    white, red, dark_red, blue, dark_blue, yellow, gold, green, dark_green, skin, black, orange, purple, sky = \
        range(1, 15)

    def texel(u, v):
        if u < 8 and v < 8:
            return white
        if v < 16 and 8 <= u < 56:                  # letter block faces: A, B, C
            face, w = (u - 8) // 16, (u - 8) % 16
            if w in (0, 15) or v in (0, 15):
                return gold                         # the wooden edge
            ground = (red, blue, green)[face]
            row, col = (v - 2) // 2, (w - 3) // 2   # a 5 by 6 letter, doubled
            if 0 <= row < 6 and 0 <= col < 5 and 3 <= w < 13 and LETTERS[face][row][col] == "#":
                return white
            return ground
        if v < 16:                                  # spring stripes
            return red if v % 4 < 2 else white
        if u < 16:                                  # star
            return gold if u in (0, 15) or v in (16, 30) else yellow
        tile = (u - 16) // 12
        light, dark = ((red, dark_red), (blue, dark_blue), (green, dark_green), (yellow, gold))[min(3, tile)]
        w = (u - 16) % 12
        return dark if w in (0, 11) or v in (16, 30) else light
    return T.texture("JACKBOX", palette, texel)


STAR_UV = region(1, 17, 14, 29)


def tile_uv(k):
    return region(16 + 12 * k, 16, 27 + 12 * k, 30)


def letter_block(size=JACK_BLOCK) -> T.Mesh:
    """A child's wooden letter block, A, B and C on its faces, its bottom
    at z 0."""
    m = T.Mesh()
    h = size / 2
    a, b, c = (region(8 + 16 * k, 0, 23 + 16 * k, 15) for k in range(3))
    panel(m, [(-h, -h, size), (h, -h, size), (h, h, size), (-h, h, size)], b, (0, 0, 1))
    panel(m, [(-h, -h, size), (h, -h, size), (h, -h, 0), (-h, -h, 0)], a, (0, -1, 0))
    panel(m, [(h, -h, size), (h, h, size), (h, h, 0), (h, -h, 0)], c, (1, 0, 0))
    panel(m, [(h, h, size), (-h, h, size), (-h, h, 0), (h, h, 0)], a, (0, 1, 0))
    panel(m, [(-h, h, size), (-h, -h, size), (-h, -h, 0), (-h, h, 0)], b, (-1, 0, 0))
    panel(m, [(-h, h, 0), (h, h, 0), (h, -h, 0), (-h, -h, 0)], c, (0, 0, -1))
    return m


def jack_star(radius=450, thick=120) -> T.Mesh:
    """A gold star standing up, to spin over an event."""
    m = T.Mesh()
    points = []
    for k in range(10):
        a = math.pi / 2 + math.pi * k / 5
        r = radius if k % 2 == 0 else radius * 0.45
        points.append((r * math.cos(a), r * math.sin(a)))
    for side, y in ((-1, -thick / 2), (1, thick / 2)):
        centre = m.add(0, y, 0)
        ring = [m.add(x, y, z) for x, z in points]
        for k in range(10):
            n = (k + 1) % 10
            m.face(centre, ring[k], ring[n], PLAIN, tuple(STAR_UV[:3]), (0, side, 0))
    front = [m.add(x, -thick / 2, z) for x, z in points]
    back = [m.add(x, thick / 2, z) for x, z in points]
    for k in range(10):
        n = (k + 1) % 10
        mx, mz = (points[k][0] + points[n][0]) / 2, (points[k][1] + points[n][1]) / 2
        m.quad(front[k], front[n], back[n], back[k], PLAIN, STAR_UV, (mx, 0, mz))
    return m


def jack_tile(k, half=450) -> T.Mesh:
    m = T.Mesh()
    panel(m, [(-half, -half, 25), (half, -half, 25), (half, half, 25), (-half, half, 25)], tile_uv(k), (0, 0, 1))
    for a, b, out in (((-half, -half), (half, -half), (0, -1, 0)), ((half, -half), (half, half), (1, 0, 0)),
                      ((half, half), (-half, half), (0, 1, 0)), ((-half, half), (-half, -half), (-1, 0, 0))):
        panel(m, [(*a, 25), (*b, 25), (*b, -200), (*a, -200)], tile_uv(k), out)
    return m


def build_jackbox() -> bytes:
    models = {"BLOCK": letter_block(), "STAR": jack_star()}
    for k in range(4):
        models[f"TILE{k + 1}"] = flat(jack_tile(k, JACK_SETTINGS["TileSize"]))
    settings = T.settings_text("Letter Block", JACK_SETTINGS, JACK_NOTES)
    return T.write_pack(models, jack_texture(), settings)


BUILDERS = {"stampede": ("STAMPEDE", build_stampede), "bowling": ("BOWLING", build_bowling),
            "lava": ("LAVA", build_lava), "lunchbox": ("LUNCHBOX", build_lunchbox),
            "beads": ("BEADS", build_beads), "jackbox": ("JACKBOX", build_jackbox)}


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--out", type=Path, default=Path("build/mods"))
    parser.add_argument("toys", nargs="*", choices=sorted(BUILDERS), help="default: all")
    args = parser.parse_args()
    for key in args.toys or sorted(BUILDERS):
        name, build = BUILDERS[key]
        folder = args.out / key.replace("_", "-") / "DATA"
        folder.mkdir(parents=True, exist_ok=True)
        data = build()
        (folder / f"{name}.TOY").write_bytes(data)
        print(f"{folder / (name + '.TOY')}: {len(data)} bytes")
    return 0


if __name__ == "__main__":
    sys.exit(main())
