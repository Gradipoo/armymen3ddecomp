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


BUILDERS = {"stampede": ("STAMPEDE", build_stampede)}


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
