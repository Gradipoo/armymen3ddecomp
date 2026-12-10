#!/usr/bin/env python3
"""Build the Big Shoe mod from the owner's extracted disc.

The mod is two-player only: it changes Cabin Fever (map 2) and nothing
else. Picking up a radio lets that player aim a giant shoe. The host
runs the aiming and the fall (components/recomp/big_shoe.cpp); this
tool writes the files it needs, each made from the disc's own file:

- DATA/MUL2.GLB: four models of ours in the slots of inert items
  (subtype 0 aim ring, 20 shadow, 150 shoe, and a new 200 reach ring)
- DATA/MUL2.TMS: one more texture, SNEAKER.TIM
- DATA/MUL2.OBJ: the three inert items out of sight, one new item, and
  their names
- DATA/MUL2.TXT: rules that park the pieces and drop the radios
- DATA/BIGSHOE.INI: switches the host on and holds the numbers

No game file is in the tree. Formats: docs/research/re/glb-models.md.

    python3 tools/big_shoe_mod.py [--disc build/disc] [--out build/mods/big-shoe]
"""
from __future__ import annotations

import argparse
import math
import struct
import sys
from dataclasses import dataclass, field
from pathlib import Path

RADIO_CELL = (126, 185)  # mortar2's drop cell, halfway between the bases
PARK_CELL = (20, 253)    # beside the parked weapon drops, out of the play area

# The numbers the host reads (components/recomp/big_shoe.hpp). World units
# are 1024 to a map cell. Times are milliseconds of the game's clock.
SETTINGS = {
    "AimRadius": 6144,    # how far from the caller the shoe can be aimed
    "ShoeRadius": 2000,   # blast reach; full damage within half of it
    "ShoeDamage": 200,    # at the centre; a sarge has 110
    "FallMs": 2000,       # shadow to impact
    "DropHeight": 5000,   # where the shoe starts above the ground
    "AimMs": 12000,       # aiming ends with a drop at the cursor after this
    "CursorSpeed": 4096,  # cursor movement a second while the D-pad is held
    "LandMs": 1500,       # the shoe stays on the ground this long
}

# Item subtypes (class 25) whose pickup does nothing (FUN_80042b04 has no
# case for them), and the GLB slot each one draws with: 768 + subtype/10.
SHOE, SHADOW, AIM, REACH = 150, 20, 0, 200
GALLERY = {AIM: 33, SHADOW: 35, SHOE: 48}  # their one object in MUL2.OBJ
NAMES = {SHOE: "shoe", SHADOW: "shadow", AIM: "aim", REACH: "reach"}
TEXTURE_INDEX = 71                          # MUL2.TMS has 71 textures
TEXTURE_VRAM = (864, 64)                    # free in a Cabin Fever match
TEXTURE_CLUT = (512, 480)

# Texture regions (u, v, width, height) in the 64 by 64 SNEAKER.TIM.
REGIONS = {
    "soleside": (0, 0, 32, 16), "tread": (32, 0, 32, 16),
    "upper": (0, 16, 32, 24), "laces": (32, 16, 32, 24),
    "toe": (0, 40, 32, 8), "collar": (32, 40, 16, 8), "orange": (48, 40, 16, 8),
    "dither": (0, 48, 32, 8), "dashes": (32, 48, 32, 8),
    "dark": (0, 56, 32, 8), "hazard": (32, 56, 32, 8),
}


@dataclass
class Mesh:
    """Triangles over a shared vertex list, each with a texture region."""
    vertices: list[tuple[float, float, float]] = field(default_factory=list)
    faces: list[tuple[int, int, int, str, list[tuple[float, float]], tuple[float, float, float]]] = \
        field(default_factory=list)

    def add(self, x: float, y: float, z: float) -> int:
        self.vertices.append((x, y, z))
        return len(self.vertices) - 1

    def face(self, a, b, c, region, uv, outward):
        """uv holds three 0..1 pairs inside the region. outward is the
        direction the face looks along, used for its normal and winding.
        None draws both sides."""
        self.faces.append((a, b, c, region, uv, outward))


def _uv(region: str, p: tuple[float, float]) -> tuple[int, int]:
    u0, v0, w, h = REGIONS[region]
    u = u0 + min(w - 1, max(0, round(p[0] * (w - 1))))
    v = v0 + min(h - 1, max(0, round(p[1] * (h - 1))))
    return u, v


def encode_model(mesh: Mesh, material: int = TEXTURE_INDEX, footprint: int | None = 64) -> bytes:
    """A 3MDL model: header, vertices, the command stream, the bounds.

    Every face is one lit, textured triangle (kind 12) with full state:
    three UVs (0x20 to 0x28) and three normals (0x10 to 0x18) where they
    change, then its vertices (0x40, 0x38). The colours (0x00 to 0x08)
    are set once. The emit code in the low bits of the last word is 1
    when the triangle's cross product points out, 2 when it points in and
    3 for both sides. Normals are stored pointing in.
    """
    verts = [tuple(int(round(c)) for c in v) for v in mesh.vertices]
    if len(verts) > 255 or len(mesh.faces) > 255:
        raise ValueError("a model holds at most 255 vertices and 255 faces here")
    body = bytearray()
    for k, (x, y, z) in enumerate(verts):
        body += struct.pack("<4h", x, y, z, -32768 if k == len(verts) - 1 else 0)
    words = [(material << 24) | 0x58, (12 << 28) | 0x5C]
    words += [(0x80 << 24) | (0x80 << 16) | (0x80 << 8) | (4 * k) for k in range(3)]
    state: dict[int, int] = {}

    def put(word):
        # The stream keeps its state, so a word that would not change it is
        # left out, as the disc's models do.
        if state.get(word & 0xFC) != word:
            state[word & 0xFC] = word
            words.append(word)

    for a, b, c, region, uv, outward in mesh.faces:
        pa, pb, pc = verts[a], verts[b], verts[c]
        u = [pb[i] - pa[i] for i in range(3)]
        v = [pc[i] - pa[i] for i in range(3)]
        cross = [u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]]
        length = math.sqrt(sum(x * x for x in cross)) or 1.0
        normal = [x / length for x in cross]
        if outward is None:
            code = 3
        else:
            code = 1
            if sum(normal[i] * outward[i] for i in range(3)) < 0:
                normal = [-x for x in normal]
                code = 2
        stored = [max(-127, min(127, round(-x * 127))) & 0xFF for x in normal]
        packed = (stored[0] << 16) | (stored[1] << 8) | stored[2]
        for k in range(3):
            tu, tv = _uv(region, uv[k])
            put((tv << 16) | (tu << 8) | (0x20 + 4 * k))
        for k in range(3):
            put((packed << 8) | (0x10 + 4 * k))
        words.append((((a << 12) | b) << 8) | 0x40)
        words.append((c << 8) | 0x38 | code)
    words.append(0x68)
    body += b"".join(struct.pack("<I", w) for w in words)
    section = 0x18 + len(body)
    xs, ys, zs = zip(*verts)
    lo = (min(xs), min(ys), min(zs))
    hi = (max(xs), max(ys), max(zs))

    def corner(x, y, z):
        return struct.pack("<3hH", x, y, z, 0xCDCD)

    tail = struct.pack("<HH", 0, 0xAA)
    tail += bytes([0x14, 0x02, len(verts), len(verts), 0, len(mesh.faces), 0, 0])
    # The four ground corners may be a footprint units keep out of. Keep
    # them small so the rings never block anyone (glb-models.md).
    fx0, fy0, fx1, fy1 = (lo[0], lo[1], hi[0], hi[1]) if footprint is None else \
        (-footprint, -footprint, footprint, footprint)
    tail += corner(fx0, fy1, lo[2]) + corner(fx1, fy1, lo[2])
    tail += corner(fx0, fy0, lo[2]) + corner(fx1, fy0, lo[2])
    for z in (lo[2], hi[2]):
        tail += corner(lo[0], hi[1], z) + corner(hi[0], hi[1], z)
        tail += corner(lo[0], lo[1], z) + corner(hi[0], lo[1], z)
    radius = round(math.dist(lo, hi) / 2)
    tail += corner(*((lo[i] + hi[i]) // 2 for i in range(3))) + struct.pack("<hh", min(radius, 32767), 0)
    header = b"3MDL" + struct.pack("<5I", 1, len(verts), len(mesh.faces), 0x1000, section)
    return header + bytes(body) + tail


def shoe_mesh(length=3200, width=1250, sole=240, points=12) -> Mesh:
    """A kid's sneaker, toe along +x: a sole slab, a red upper that rises
    to the heel, a toe cap, laces on top and a dark collar at the back."""
    mesh = Mesh()
    outline = []
    for i in range(points):
        t = 2 * math.pi * i / points
        c, s = math.cos(t), math.sin(t)
        x = length / 2 * math.copysign(abs(c) ** 0.8, c)
        y = width / 2 * math.copysign(abs(s) ** 0.8, s) * (0.78 + 0.22 * x / (length / 2))
        outline.append((x, y))

    def upper(x):
        heel = (1 - x / (length / 2)) / 2
        return sole + 300 + 490 * heel ** 1.4

    def ring(scale, height, shift=0.0):
        return [mesh.add(x * scale + shift, y * scale, height(x)) for x, y in outline]

    rings = [ring(1.0, lambda x: 0), ring(1.0, lambda x: sole),
             ring(0.82, upper), ring(0.52, lambda x: upper(x) + 100, -length * 0.03)]
    bottom = mesh.add(0, 0, 0)
    top = mesh.add(length * 0.02, 0, upper(0) + 70)
    centre = (0.0, 0.0, upper(0) / 2)

    def toe(i):
        return min(outline[i][0], outline[(i + 1) % points][0]) > length * 0.15

    def out(*ids):
        p = [sum(mesh.vertices[k][i] for k in ids) / len(ids) for i in range(3)]
        return tuple(p[i] - centre[i] for i in range(3))

    for ra, rb, region in ((0, 1, lambda i: "soleside"),
                           (1, 2, lambda i: "toe" if toe(i) else "upper"),
                           (2, 3, lambda i: "toe" if toe(i) else "upper")):
        for i in range(points):
            j = (i + 1) % points
            a0, a1, b0, b1 = rings[ra][i], rings[ra][j], rings[rb][i], rings[rb][j]
            t0, t1 = (2 * i / points) % 1, (2 * (i + 1) / points) % 1 or 1.0
            mesh.face(a0, a1, b1, region(i), [(t0, 1), (t1, 1), (t1, 0)], out(a0, a1, b1))
            mesh.face(a0, b1, b0, region(i), [(t0, 1), (t1, 0), (t0, 0)], out(a0, b1, b0))

    def flat(k):
        return (mesh.vertices[k][0] / length + 0.5, mesh.vertices[k][1] / width + 0.5)

    for i in range(points):
        j = (i + 1) % points
        a, b = rings[0][i], rings[0][j]
        mesh.face(bottom, a, b, "tread", [flat(bottom), flat(a), flat(b)], (0, 0, -1))
        a, b = rings[3][i], rings[3][j]
        region = "collar" if outline[i][0] < -length * 0.1 else "laces"
        mesh.face(top, a, b, region, [flat(top), flat(a), flat(b)], (0, 0, 1))
    return mesh


def ring_mesh(radius, low, high, region, segments=16, disc=None) -> Mesh:
    """A ring wall around the origin from low to high, drawn from both
    sides. With disc, also a flat disc on top of the wall."""
    mesh = Mesh()

    def circle(height):
        return [mesh.add(radius * math.cos(2 * math.pi * i / segments),
                         radius * math.sin(2 * math.pi * i / segments), height) for i in range(segments)]

    lows, highs = circle(low), circle(high)
    for i in range(segments):
        j = (i + 1) % segments
        t0, t1 = (i % 4) / 4, (i % 4 + 1) / 4
        mesh.face(lows[i], lows[j], highs[j], region, [(t0, 1), (t1, 1), (t1, 0)], None)
        mesh.face(lows[i], highs[j], highs[i], region, [(t0, 1), (t1, 0), (t0, 0)], None)
    if disc is not None:
        centre = mesh.add(0, 0, high)
        for i in range(segments):
            j = (i + 1) % segments
            mesh.face(centre, highs[i], highs[j], disc, [(0.5, 0.5), (0, 0), (1, 0)], (0, 0, 1))
    return mesh


def aim_mesh(radius) -> Mesh:
    """The cursor: an orange ring the size of the blast and a cross."""
    mesh = ring_mesh(radius, -150, 150, "orange")
    for angle in (0, math.pi / 2):
        c, s = math.cos(angle), math.sin(angle)
        ids = [mesh.add(c * dx - s * dy, s * dx + c * dy, 60) for dx, dy in
               ((-500, -60), (500, -60), (500, 60), (-500, 60))]
        mesh.face(ids[0], ids[1], ids[2], "hazard", [(0, 0), (1, 0), (1, 1)], (0, 0, 1))
        mesh.face(ids[0], ids[2], ids[3], "hazard", [(0, 0), (1, 1), (0, 1)], (0, 0, 1))
    return mesh


def sneaker_tim() -> bytes:
    """SNEAKER.TIM: 64 by 64, 4 bits a pixel. Colour 0 is see-through,
    which makes the shadow a dither without semi-transparency."""
    palette = [None, (31, 31, 31), (22, 22, 23), (7, 7, 8), (27, 3, 4), (17, 1, 2), (3, 5, 15),
               (30, 25, 4), (2, 2, 3), (12, 12, 13), (31, 15, 0), (20, 31, 20)]
    palette += [(1, 1, 1)] * (16 - len(palette))
    clut = b"".join(struct.pack("<H", 0 if p is None else (p[0] | p[1] << 5 | p[2] << 10)) for p in palette)

    def colour(u, v):
        def inside(name):
            u0, v0, w, h = REGIONS[name]
            return u0 <= u < u0 + w and v0 <= v < v0 + h
        if inside("soleside"):
            return 3 if v >= 13 and u % 4 < 2 else (2 if v in (9, 10) else 1)
        if inside("tread"):
            return 9 if (u + v) % 6 < 3 else 3
        if inside("upper"):
            r = math.hypot(u - 16, v - 28)
            star = r < 3 + 4 * (0.5 + 0.5 * math.cos(5 * math.atan2(v - 28, u - 16)))
            return 7 if star else (5 if (v - 16) % 8 == 0 and u % 3 == 0 else 4)
        if inside("laces"):
            row = (v - 16) % 8
            return 1 if (row in (3, 4) and abs(u - 48) < 12) else 6
        if inside("toe"):
            return 1 if v < 46 else 2
        if inside("collar"):
            return 8
        if inside("orange"):
            return 10
        if inside("dither"):
            return 8 if (u + v) % 2 == 0 else 0
        if inside("dashes"):
            return 11 if (u // 4) % 2 == 0 else 0
        if inside("dark"):
            return 8
        return 7 if ((u + v) // 4) % 2 == 0 else 8   # hazard stripes

    pixels = bytearray()
    for v in range(64):
        for u in range(0, 64, 2):
            pixels.append(colour(u, v) | colour(u + 1, v) << 4)
    return (struct.pack("<II", 0x10, 8)
            + struct.pack("<IHHHH", 12 + len(clut), *TEXTURE_CLUT, 16, 1) + clut
            + struct.pack("<IHHHH", 12 + len(pixels), *TEXTURE_VRAM, 16, 64) + bytes(pixels))


def patch_glb(glb: bytes, models: dict[int, bytes]) -> bytes:
    """The GLB with these slots replaced or added. It starts with 896
    offset words (one per model id, 0 for none), then the models."""
    table = list(struct.unpack_from("<896I", glb, 0))
    order = sorted((offset, slot) for slot, offset in enumerate(table) if offset)
    blobs = {}
    for k, (offset, slot) in enumerate(order):
        end = order[k + 1][0] if k + 1 < len(order) else len(glb)
        blobs[slot] = glb[offset:end]
    for slot, model in models.items():
        blobs[slot] = model + b"\0" * (-len(model) % 4)
    out = bytearray(0xE00)
    new_table = [0] * 896
    for slot in sorted(blobs, key=lambda s: (table[s] == 0, table[s], s)):
        new_table[slot] = len(out)
        out += blobs[slot]
    struct.pack_into("<896I", out, 0, *new_table)
    return bytes(out)


def patch_tms(tms: bytes, name: str, tim: bytes) -> bytes:
    """The TMS with one more texture: a count, 16-byte names, then each
    texture as a size word and a TIM."""
    count = struct.unpack_from("<I", tms, 0)[0]
    names, data = tms[4:4 + 16 * count], tms[4 + 16 * count:]
    return (struct.pack("<I", count + 1) + names + name.encode("ascii").ljust(16, b"\0")
            + data + struct.pack("<I", len(tim)) + tim)


def cell_to_world(cell):
    """A script cell (x, y) to world units, as PLACEOBJECT puts it."""
    return round((cell[0] + 0.5) * 1024), round((255.5 - cell[1]) * 1024)


def patch_obj(obj: bytes) -> bytes:
    """Move the inert items out of sight, add the reach ring item, and name
    all four. MODL holds a count and 20-byte records (class, subtype, x,
    y, z); OATT holds a count and (index, 0, length, name) entries."""
    assert obj[:4] == b"MODL"
    count = struct.unpack_from("<I", obj, 4)[0]
    records = [list(struct.unpack_from("<IIiii", obj, 8 + 20 * i)) for i in range(count)]
    park_x, park_y = cell_to_world(PARK_CELL)
    for subtype, index in GALLERY.items():
        assert records[index][:2] == [25, subtype], (index, records[index])
        records[index][2:] = [park_x, park_y, 0]
    records.append([25, REACH, park_x, park_y, 0])
    index_of = {**GALLERY, REACH: count}
    attrs = 8 + 20 * count
    assert obj[attrs:attrs + 4] == b"OATT"
    names = struct.unpack_from("<I", obj, attrs + 4)[0]
    end = attrs + 8
    for _ in range(names):
        end += 12 + struct.unpack_from("<I", obj, end + 8)[0]
    added = b"".join(struct.pack("<III", index_of[s], 0, 8) + NAMES[s].encode().ljust(8, b"\0")
                     for s in (SHOE, SHADOW, AIM, REACH))
    return (b"MODL" + struct.pack("<I", count + 1) + b"".join(struct.pack("<IIiii", *r) for r in records)
            + b"OATT" + struct.pack("<I", names + 4) + obj[attrs + 8:end] + added + obj[end:])


RULES = """
//  Big Shoe mod. Not part of the game. See docs/mods/big-shoe.md.
//  The host aims and drops the shoe (DATA/BIGSHOE.INI). These rules park
//  its pieces and drop the radios. Delays are in seconds.
IF TIMEABSOLUTE 1 THEN
\tPLACEOBJECT shoe ({px},{py}),
\tPLACEOBJECT shadow ({px},{py}),
\tPLACEOBJECT aim ({px},{py}),
\tPLACEOBJECT reach ({px},{py})
IF TIMEABSOLUTE 30 THEN
\tPLACEOBJECT note ({x},{y})
IF get_GreenSarge_note THEN
\tTRIGGERDELAY 60 radiog
IF get_TanSarge1_note THEN
\tTRIGGERDELAY 60 radiot
IF ONEOF radiog radiot THEN
\tPLACEOBJECT key ({x},{y})
"""


def big_shoe_script(disc_text: bytes, cell=RADIO_CELL, first_drop: int = 30) -> bytes:
    """The disc's MUL2.TXT with the Big Shoe rules after it, in CRLF lines."""
    rules = RULES.format(x=cell[0], y=cell[1], px=PARK_CELL[0], py=PARK_CELL[1])
    rules = rules.replace("TIMEABSOLUTE 30", f"TIMEABSOLUTE {first_drop}")
    return disc_text.rstrip(b"\r\n\t \x1a") + rules.replace("\n", "\r\n").encode("ascii")


def settings_ini(settings=SETTINGS) -> bytes:
    lines = ["; Big Shoe. The host reads this when the mod is on. See docs/mods/big-shoe.md.",
             "; World units are 1024 to a map cell. Times are milliseconds."]
    lines += [f"{key} = {value}" for key, value in settings.items()]
    return ("\r\n".join(lines) + "\r\n").encode("ascii")


def build(disc: Path, out: Path, cell=RADIO_CELL, first_drop: int = 30, stem: str = "MUL2") -> None:
    data = out / "DATA"
    data.mkdir(parents=True, exist_ok=True)
    read = lambda ext: (disc / "DATA" / f"MUL2.{ext}").read_bytes()
    radius, reach = SETTINGS["ShoeRadius"], SETTINGS["AimRadius"]
    models = {
        768 + SHOE // 10: encode_model(shoe_mesh()),
        768 + SHADOW // 10: encode_model(ring_mesh(radius, -150, 40, "dark", disc="dither")),
        768 + AIM // 10: encode_model(aim_mesh(radius)),
        768 + REACH // 10: encode_model(ring_mesh(reach, -100, 100, "dashes", segments=20)),
    }
    files = {"GLB": patch_glb(read("GLB"), models),
             "TMS": patch_tms(read("TMS"), "SNEAKER.TIM", sneaker_tim()),
             "OBJ": patch_obj(read("OBJ"))}
    for ext, data_bytes in files.items():
        (data / f"{stem}.{ext}").write_bytes(data_bytes)
    (data / f"{stem}.TXT").write_bytes(big_shoe_script(read("TXT"), cell, first_drop))
    (data / "BIGSHOE.INI").write_bytes(settings_ini())


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--disc", type=Path, default=Path("build/disc"), help="extracted disc folder")
    parser.add_argument("--out", type=Path, default=Path("build/mods/big-shoe"), help="mods folder to write")
    parser.add_argument("--radio", type=int, nargs=2, metavar=("X", "Y"), default=RADIO_CELL,
                        help="cell where the radios drop")
    parser.add_argument("--first-drop", type=int, default=30, help="seconds before the first radio")
    parser.add_argument("--stem", default="MUL2", help=argparse.SUPPRESS)
    args = parser.parse_args()
    for ext in ("GLB", "TMS", "OBJ", "TXT"):
        if not (args.disc / "DATA" / f"MUL2.{ext}").is_file():
            print(f"error: {args.disc}/DATA/MUL2.{ext} not found; extract the disc with tools/disc.py",
                  file=sys.stderr)
            return 1
    build(args.disc, args.out, tuple(args.radio), args.first_drop, args.stem)
    print(f"wrote {args.out}/DATA. Run with AM3D_MODS={args.out.resolve()} and pick Cabin Fever.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
