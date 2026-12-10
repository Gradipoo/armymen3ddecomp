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
        models[f"SHADOW{k + 1}"] = shadow(full * (k + 1) / 4)
    settings = T.settings_text("Slipper Stampede, sudden death", STAMPEDE_SETTINGS, STAMPEDE_NOTES)
    return T.write_pack(models, stampede_texture(), settings)


# --- Bowling Ball ------------------------------------------------------------

BOWLING_SETTINGS = {
    "FirstPinMs": 40000, "PinGapMs": 45000, "Pickup": 450, "AimMs": 8000, "TurnSpeed": 1400,
    "Speed": 5200, "Range": 40000, "Climb": 450, "Start": 900, "HitEveryMs": 250,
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
        if u < 64 and v < 16:      # lane dashes
            return 6 if (u // 4) % 2 == 0 else 0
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


def bowling_lane(length=6000, width=260) -> T.Mesh:
    """Dashes along +y from the sarge, then an arrow head, a little above
    the ground."""
    m = T.Mesh()
    z = 60
    dash, gap = 600, 300
    y = 400
    while y + dash < length - 600:
        a, b = m.add(-width / 2, y, z), m.add(width / 2, y, z)
        c, d = m.add(width / 2, y + dash, z), m.add(-width / 2, y + dash, z)
        m.quad(a, b, c, d, (0xa0, 0xa0, 0xa0), DASH_UV)
        y += dash + gap
    tip = m.add(0, length, z)
    left, right = m.add(-width * 2, length - 900, z), m.add(width * 2, length - 900, z)
    m.face(left, right, tip, (0xc0, 0xa0, 0x40), (DASH_UV[0], DASH_UV[1], DASH_UV[2]))
    return m


def build_bowling() -> bytes:
    models = {"BALL": bowling_ball(BOWLING_SETTINGS["BallSize"]), "PIN": bowling_pin(), "LANE": bowling_lane()}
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
        low.append(m.add(radius * wobble * math.cos(a), radius * wobble * math.sin(a), -400))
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
    models = {f"PATCH{k + 1}": lava_patch(r) for k, r in enumerate(LAVA_RADII)}
    settings = T.settings_text("Lava", LAVA_SETTINGS, LAVA_NOTES)
    return T.write_pack(models, lava_texture(), settings)


BUILDERS = {"stampede": ("STAMPEDE", build_stampede), "bowling": ("BOWLING", build_bowling),
            "lava": ("LAVA", build_lava)}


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
