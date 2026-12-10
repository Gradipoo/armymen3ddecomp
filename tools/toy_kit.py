#!/usr/bin/env python3
"""Shared parts of the toy mods: models, a texture slot and the pack file.

A toy mod is one file, DATA/<NAME>.TOY. The host merges its models into
every multiplayer level's GLB and its texture into the level's TMS when
the disc mounts (components/recomp/toy_kit.cpp), and runs the toy. No
game data is in a pack. Formats: docs/research/re/glb-models.md and
docs/research/re/toy-kit.md.

Texture slots: each pack's texture is 64 by 31 texels, 4 bits a pixel,
at VRAM (256 + 16 * slot, 480), with its palette on the row below at
(256 + 16 * slot, 511). That strip was empty in a match on all five
maps. SLOTS gives each toy its own.
"""
from __future__ import annotations

import math
import struct
from dataclasses import dataclass, field

SLOTS = {"STAMPEDE": 0, "BOWLING": 1, "LAVA": 2, "LUNCHBOX": 3, "BEADS": 4, "JACKBOX": 5}
TEXTURE_SIZE = (64, 31)
WHITE = (0, 0)  # a texel every toy texture keeps white

Colour = tuple[int, int, int]


@dataclass
class Mesh:
    """Triangles over a shared vertex list. Each face has three texel
    UVs in the pack's texture, a colour per corner (0x80 is the texel's
    own colour, up to 0xff twice as bright) and the direction it faces,
    or None to draw both sides."""
    vertices: list[tuple[float, float, float]] = field(default_factory=list)
    faces: list = field(default_factory=list)

    def add(self, x: float, y: float, z: float) -> int:
        self.vertices.append((x, y, z))
        return len(self.vertices) - 1

    def face(self, a, b, c, colour: Colour | tuple[Colour, Colour, Colour] = (0x80, 0x80, 0x80),
             uv=(WHITE, WHITE, WHITE), outward=None):
        colours = colour if isinstance(colour[0], tuple) else (colour, colour, colour)
        self.faces.append((a, b, c, tuple(uv), tuple(colours), outward))

    def quad(self, a, b, c, d, colour=(0x80, 0x80, 0x80), uv=None, outward=None):
        """a b c d around the edge. uv holds the four corners' texels."""
        uv = uv or (WHITE,) * 4
        self.face(a, b, c, colour, (uv[0], uv[1], uv[2]), outward)
        self.face(a, c, d, colour, (uv[0], uv[2], uv[3]), outward)

    def merge(self, other: "Mesh", dx=0.0, dy=0.0, dz=0.0) -> None:
        base = len(self.vertices)
        self.vertices += [(x + dx, y + dy, z + dz) for x, y, z in other.vertices]
        for a, b, c, uv, colours, outward in other.faces:
            self.faces.append((a + base, b + base, c + base, uv, colours, outward))


def subdivide(mesh: Mesh, longest: float) -> Mesh:
    """The same surface in triangles with no edge longer than longest.

    The game puts each triangle of a model in the order table by the depth
    of one corner, so a long triangle can draw in front of a hill or a
    sarge that is nearer than most of it. Every edge longer than longest
    is cut in half, shared by the faces on both sides, so no crack opens;
    a face then splits into 2, 3 or 4. UVs and colours are averaged."""
    out = Mesh(list(mesh.vertices), list(mesh.faces))
    while True:
        def length(a, b):
            return math.dist(out.vertices[a], out.vertices[b])
        long_edges = {tuple(sorted((f[i], f[(i + 1) % 3]))) for f in out.faces for i in range(3)
                      if length(f[i], f[(i + 1) % 3]) > longest}
        if not long_edges:
            return out
        middles = {}
        for a, b in long_edges:
            pa, pb = out.vertices[a], out.vertices[b]
            middles[(a, b)] = out.add(*((pa[i] + pb[i]) / 2 for i in range(3)))
        faces = []
        for a, b, c, uv, colours, outward in out.faces:
            corners = [(a, uv[0], colours[0]), (b, uv[1], colours[1]), (c, uv[2], colours[2])]

            def middle(p, q):
                key = tuple(sorted((p[0], q[0])))
                if key not in middles:
                    return None
                return (middles[key], tuple((p[1][i] + q[1][i]) / 2 for i in range(2)),
                        tuple(round((p[2][i] + q[2][i]) / 2) for i in range(3)))
            cut = [middle(corners[i], corners[(i + 1) % 3]) for i in range(3)]
            count = sum(m is not None for m in cut)
            if count == 0:
                faces.append((a, b, c, uv, colours, outward))
                continue
            # Turn the corners so the cut edges come first: edge 0 is
            # corner 0 to 1, edge 1 is 1 to 2, edge 2 is 2 to 0.
            for turn in range(3):
                order = [(turn + i) % 3 for i in range(3)]
                cuts = [cut[i] for i in order]
                if count == 3 or (count == 1 and cuts[0]) or (count == 2 and cuts[0] and cuts[1]):
                    break
            p = [corners[i] for i in order]
            m01, m12, m20 = cuts
            if count == 1:
                tris = [(p[0], m01, p[2]), (m01, p[1], p[2])]
            elif count == 2:
                tris = [(m01, p[1], m12), (p[0], m01, m12), (p[0], m12, p[2])]
            else:
                tris = [(p[0], m01, m20), (m01, p[1], m12), (m20, m12, p[2]), (m01, m12, m20)]
            for t in tris:
                faces.append((t[0][0], t[1][0], t[2][0], tuple(x[1] for x in t), tuple(x[2] for x in t), outward))
        out.faces = faces


def box(x0, y0, z0, x1, y1, z1, colour, uv=None, top=True, bottom=False, sides=True, inside=False) -> Mesh:
    """An axis box. inside draws the walls facing in, for a room."""
    m = Mesh()
    p = [m.add(x, y, z) for z in (z0, z1) for y in (y0, y1) for x in (x0, x1)]
    cx, cy, cz = (x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2
    s = -1 if inside else 1

    def side(a, b, c, d, normal):
        m.quad(p[a], p[b], p[c], p[d], colour, uv, tuple(s * n for n in normal))
    if top:
        side(4, 5, 7, 6, (0, 0, 1))
    if bottom:
        side(0, 2, 3, 1, (0, 0, -1))
    if sides:
        side(0, 1, 5, 4, (0, -1, 0))
        side(2, 6, 7, 3, (0, 1, 0))
        side(0, 4, 6, 2, (-1, 0, 0))
        side(1, 3, 7, 5, (1, 0, 0))
    return m


def cylinder(radius, z0, z1, colour, segments=12, top=True, uv=None, top_colour=None) -> Mesh:
    m = Mesh()
    ring0 = [m.add(radius * math.cos(2 * math.pi * k / segments), radius * math.sin(2 * math.pi * k / segments), z0)
             for k in range(segments)]
    ring1 = [m.add(radius * math.cos(2 * math.pi * k / segments), radius * math.sin(2 * math.pi * k / segments), z1)
             for k in range(segments)]
    for k in range(segments):
        n = (k + 1) % segments
        a = 2 * math.pi * (k + 0.5) / segments
        m.quad(ring0[k], ring0[n], ring1[n], ring1[k], colour, uv, (math.cos(a), math.sin(a), 0))
    if top:
        centre = m.add(0, 0, z1)
        for k in range(segments):
            m.face(centre, ring1[k], ring1[(k + 1) % segments], top_colour or colour, outward=(0, 0, 1))
    return m


def sphere(radius, colour, rings=5, segments=10, uv=None) -> Mesh:
    m = Mesh()
    top = m.add(0, 0, radius)
    bottom = m.add(0, 0, -radius)
    rows = []
    for r in range(1, rings):
        a = math.pi * r / rings
        rows.append([m.add(radius * math.sin(a) * math.cos(2 * math.pi * k / segments),
                           radius * math.sin(a) * math.sin(2 * math.pi * k / segments),
                           radius * math.cos(a)) for k in range(segments)])

    def colour_at(z):
        return colour(z / radius) if callable(colour) else colour

    corners = list(uv) if uv and isinstance(uv[0], tuple) else [uv or WHITE] * 4

    for k in range(segments):
        n = (k + 1) % segments
        first, last = rows[0], rows[-1]
        mid = [(m.vertices[first[k]][i] + m.vertices[first[n]][i]) / 2 for i in range(3)]
        m.face(top, first[k], first[n], colour_at(radius), tuple(corners[:3]), tuple(mid))
        mid = [(m.vertices[last[k]][i] + m.vertices[last[n]][i]) / 2 for i in range(3)]
        m.face(bottom, last[n], last[k], colour_at(-radius), tuple(corners[:3]), tuple(mid))
        for r in range(len(rows) - 1):
            a, b, c, d = rows[r][k], rows[r][n], rows[r + 1][n], rows[r + 1][k]
            mid = [sum(m.vertices[v][i] for v in (a, b, c, d)) / 4 for i in range(3)]
            m.quad(a, b, c, d, colour_at(mid[2]), tuple(corners), tuple(mid))
    return m


def lathe(profile: list[tuple[float, float]], colours, segments=8, uv=None) -> Mesh:
    """A shape turned about the up axis. profile holds (radius, z) from
    the bottom up; a radius of 0 closes that end. colours holds one
    colour a band between two profile points."""
    m = Mesh()
    rings = []
    for r, z in profile:
        if r <= 0:
            rings.append([m.add(0, 0, z)])
        else:
            rings.append([m.add(r * math.cos(2 * math.pi * k / segments), r * math.sin(2 * math.pi * k / segments), z)
                          for k in range(segments)])
    corners = list(uv) if uv else [WHITE] * 4
    for band in range(len(rings) - 1):
        lo, hi = rings[band], rings[band + 1]
        colour = colours[band] if isinstance(colours, list) else colours
        for k in range(segments):
            n = (k + 1) % segments
            a = 2 * math.pi * (k + 0.5) / segments
            out = (math.cos(a), math.sin(a), (profile[band][0] - profile[band + 1][0]) /
                   max(1.0, abs(profile[band + 1][1] - profile[band][1])))
            if len(lo) == 1:
                m.face(lo[0], hi[n], hi[k], colour, tuple(corners[:3]), out)
            elif len(hi) == 1:
                m.face(lo[k], lo[n], hi[0], colour, tuple(corners[:3]), out)
            else:
                m.quad(lo[k], lo[n], hi[n], hi[k], colour, tuple(corners), out)
    return m


def encode_model(mesh: Mesh, footprint: int | None = 64) -> bytes:
    """A 3MDL block with material 0, the pack's texture. Every face is a
    lit, textured, coloured triangle (kind 12). The stream keeps its state
    between faces, so a word that would not change it is left out."""
    verts = [tuple(int(round(c)) for c in v) for v in mesh.vertices]
    if len(verts) > 255 or len(mesh.faces) > 255:
        raise ValueError("a model holds at most 255 vertices and 255 faces here")
    body = bytearray()
    for k, (x, y, z) in enumerate(verts):
        body += struct.pack("<4h", x, y, z, -32768 if k == len(verts) - 1 else 0)
    words = [0x58, (12 << 28) | 0x5C]
    state: dict[int, int] = {}

    def put(word):
        if state.get(word & 0xFC) != word:
            state[word & 0xFC] = word
            words.append(word)

    for a, b, c, uv, colours, outward in mesh.faces:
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
            r, g, bl = colours[k]
            put((bl << 24) | (g << 16) | (r << 8) | (4 * k))
        for k in range(3):
            tu, tv = uv[k]
            put((int(tv) << 16) | (int(tu) << 8) | (0x20 + 4 * k))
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
    tail += bytes([0x14, 0x02, len(verts) & 0xFF, len(verts) & 0xFF, 0, len(mesh.faces) & 0xFF, 0, 0])
    # The four ground corners may be a footprint units keep out of. Kept
    # small, so the host decides who is blocked (glb-models.md).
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


def texture(name: str, palette: list[Colour], texel) -> bytes:
    """The pack's TIM: 64 by 31 texels, 4 bits a pixel, in its slot.
    Indexes 0 and 15 are see-through; palette gives indexes 1 to 14, 5
    bits a channel. texel(u, v) gives an index. Texel (0, 0) must be
    white. The game's loader rewrites every see-through texel to index 15
    (toy-kit.md), so 15 has to stay see-through as well."""
    slot = SLOTS[name]
    if len(palette) > 14:
        raise ValueError("a toy texture has 14 colours")
    colours = [None] + list(palette)
    colours += [(0, 0, 0)] * (15 - len(colours)) + [None]
    # Black is 0x8000, so it is drawn and not see-through.
    clut = b"".join(struct.pack("<H", 0 if p is None else (p[0] | p[1] << 5 | p[2] << 10) or 0x8000)
                    for p in colours[:16])
    width, height = TEXTURE_SIZE
    pixels = bytearray()
    for v in range(height):
        for u in range(0, width, 2):
            pixels.append(texel(u, v) | texel(u + 1, v) << 4)
    x = 256 + 16 * slot
    return (struct.pack("<II", 0x10, 8)
            + struct.pack("<IHHHH", 12 + len(clut), x, 511, 16, 1) + clut
            + struct.pack("<IHHHH", 12 + len(pixels), x, 480, width // 4, height) + bytes(pixels))


def write_pack(models: dict[str, Mesh | bytes], tim: bytes = b"", settings: str = "") -> bytes:
    """DATA/<NAME>.TOY: TOY1, counts, then each model's 8 byte name, size
    and 3MDL bytes, the TIM and the settings text, each padded to 4."""
    text = settings.encode("ascii")
    out = b"TOY1" + struct.pack("<III", len(models), len(tim), len(text))
    for name, model in models.items():
        data = model if isinstance(model, bytes) else encode_model(model)
        if len(name) > 8:
            raise ValueError(f"model name {name!r} is longer than 8")
        out += name.encode("ascii").ljust(8, b"\0") + struct.pack("<I", len(data)) + data
        out += b"\0" * (-len(out) % 4)
    out += tim + b"\0" * (-len(tim) % 4)
    return out + text


def settings_text(title: str, values: dict[str, int], notes: dict[str, str] | None = None) -> str:
    lines = [f"; {title}. Not part of the game. Times are milliseconds, distances",
             "; world units (1024 to a map cell). Delete a line for its default."]
    for key, value in values.items():
        note = (notes or {}).get(key)
        lines.append(f"{key} = {value}" + (f"  ; {note}" if note else ""))
    return "\r\n".join(lines) + "\r\n"
