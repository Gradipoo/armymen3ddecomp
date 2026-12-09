# SPDX-License-Identifier: GPL-3.0-or-later
"""Disc-free checks of the Big Shoe mod generator. Every input is synthetic."""

import importlib.util
import re
import struct
import sys
import tempfile
import unittest
from pathlib import Path


def load_generator():
    path = Path(__file__).resolve().parents[1] / "tools" / "big_shoe_mod.py"
    spec = importlib.util.spec_from_file_location("am3d_big_shoe_mod", path)
    module = importlib.util.module_from_spec(spec)
    sys.modules[spec.name] = module
    spec.loader.exec_module(module)
    return module


MOD = load_generator()


def walk(model):
    """Header fields and the emit codes of a 3MDL model's command stream."""
    assert model[:4] == b"3MDL"
    _, nverts, nfaces, _, section = struct.unpack_from("<5I", model, 4)
    assert struct.unpack_from("<h", model, 0x18 + 8 * nverts - 2)[0] == -32768
    at, emits, slots = 0x18 + 8 * nverts, [], {}
    while True:
        word = struct.unpack_from("<I", model, at)[0]
        at += 4
        op, arg = word & 0xFC, word >> 8
        if op == 0x68:
            break
        if op == 0x40:
            slots[0], slots[1] = arg >> 12, arg & 0xFFF
        elif op == 0x38:
            slots[2] = arg
        if word & 3:
            emits.append((word & 3, slots[0], slots[1], slots[2]))
    return nverts, nfaces, section, at, emits


def synthetic_glb():
    table = [0] * 896
    out = bytearray(0xE00)
    for slot in (768, 770, 783, 790):
        table[slot] = len(out)
        out += MOD.encode_model(MOD.ring_mesh(100, 0, 50, "dark", segments=4))
    struct.pack_into("<896I", out, 0, *table)
    return bytes(out)


def synthetic_obj():
    records = [(1, 0, 0, 0, 0)] * 60
    for subtype, index in MOD.GALLERY.items():
        records[index] = (25, subtype, 5000, 6000, 0)
    names = [(10, b"note"), (11, b"GreenSarge")]
    body = b"MODL" + struct.pack("<I", len(records)) + b"".join(struct.pack("<IIiii", *r) for r in records)
    body += b"OATT" + struct.pack("<I", len(names))
    for index, name in names:
        padded = name.ljust((len(name) + 3) // 4 * 4, b"\0")
        body += struct.pack("<III", index, 0, len(padded)) + padded
    return body + b"tail"


class Models(unittest.TestCase):
    def test_each_face_emits_once_and_the_stream_ends_at_the_bounds(self):
        for mesh in (MOD.shoe_mesh(), MOD.ring_mesh(2000, -150, 40, "dark", disc="dither"),
                     MOD.aim_mesh(2000), MOD.ring_mesh(6144, -100, 100, "dashes", segments=20)):
            model = MOD.encode_model(mesh)
            nverts, nfaces, section, end, emits = walk(model)
            self.assertEqual((nverts, nfaces), (len(mesh.vertices), len(mesh.faces)))
            self.assertEqual(len(emits), nfaces)
            self.assertEqual(end, section)
            self.assertEqual(len(model) - section, 0x78)
            self.assertTrue(all(max(e[1:]) < nverts for e in emits))

    def test_faces_wind_by_their_outward_direction(self):
        mesh = MOD.Mesh()
        a, b, c = mesh.add(0, 0, 0), mesh.add(100, 0, 0), mesh.add(0, 100, 0)
        mesh.face(a, b, c, "dark", [(0, 0)] * 3, (0, 0, 1))
        mesh.face(a, b, c, "dark", [(0, 0)] * 3, (0, 0, -1))
        mesh.face(a, b, c, "dark", [(0, 0)] * 3, None)
        self.assertEqual([e[0] for e in walk(MOD.encode_model(mesh))[4]], [1, 2, 3])

    def test_a_small_footprint_keeps_the_ground_free(self):
        model = MOD.encode_model(MOD.ring_mesh(6144, -100, 100, "dashes"))
        section = struct.unpack_from("<I", model, 0x14)[0]
        x, y = struct.unpack_from("<2h", model, section + 12)
        self.assertEqual((abs(x), abs(y)), (64, 64))

    def test_the_texture_is_a_4bit_tim_at_its_place(self):
        tim = MOD.sneaker_tim()
        self.assertEqual(struct.unpack_from("<II", tim, 0), (0x10, 8))
        self.assertEqual(struct.unpack_from("<4H", tim, 12), (*MOD.TEXTURE_CLUT, 16, 1))
        self.assertEqual(struct.unpack_from("<H", tim, 16 + 4)[0], 0)  # colour 0 is see-through
        image = 8 + 12 + 32
        self.assertEqual(struct.unpack_from("<4H", tim, image + 4), (*MOD.TEXTURE_VRAM, 16, 64))
        self.assertEqual(len(tim), image + 12 + 64 * 32)


class Files(unittest.TestCase):
    def test_glb_keeps_other_models_and_points_at_the_new_ones(self):
        glb = synthetic_glb()
        new = {783: b"3MDL" + b"\1" * 30, 788: b"3MDL" + b"\2" * 8}
        out = MOD.patch_glb(glb, new)
        table = struct.unpack_from("<896I", out, 0)
        old = struct.unpack_from("<896I", glb, 0)
        self.assertEqual(out[table[783]:table[783] + 34], new[783])
        self.assertEqual(out[table[788]:table[788] + 12], new[788])
        self.assertEqual(table[783] % 4, 0)
        length = old[770] - old[768]
        self.assertEqual(out[table[790]:table[790] + length], glb[old[790]:old[790] + length])
        self.assertEqual(sum(1 for t in table if t), 5)

    def test_tms_appends_one_named_texture(self):
        tms = struct.pack("<I", 1) + b"A.TIM".ljust(16, b"\0") + struct.pack("<I", 4) + b"abcd"
        out = MOD.patch_tms(tms, "SNEAKER.TIM", b"tim!")
        self.assertEqual(struct.unpack_from("<I", out, 0)[0], 2)
        self.assertEqual(out[20:36], b"SNEAKER.TIM".ljust(16, b"\0"))
        self.assertEqual(out[36:], struct.pack("<I", 4) + b"abcd" + struct.pack("<I", 4) + b"tim!")

    def test_obj_parks_the_pieces_and_names_them(self):
        obj = synthetic_obj()
        out = MOD.patch_obj(obj)
        count = struct.unpack_from("<I", out, 4)[0]
        self.assertEqual(count, 61)
        park = MOD.cell_to_world(MOD.PARK_CELL)
        for index in MOD.GALLERY.values():
            self.assertEqual(struct.unpack_from("<2i", out, 8 + 20 * index + 8), park)
        self.assertEqual(struct.unpack_from("<2I", out, 8 + 20 * 60), (25, MOD.REACH))
        attrs = 8 + 20 * count
        self.assertEqual(out[attrs:attrs + 4], b"OATT")
        self.assertEqual(struct.unpack_from("<I", out, attrs + 4)[0], 6)
        for name in (b"shoe\0", b"shadow", b"aim\0", b"reach"):
            self.assertIn(name, out)
        self.assertTrue(out.endswith(b"tail"))

    def test_build_writes_every_file(self):
        with tempfile.TemporaryDirectory() as folder:
            disc, out = Path(folder) / "disc", Path(folder) / "out"
            (disc / "DATA").mkdir(parents=True)
            tms = struct.pack("<I", 1) + b"A.TIM".ljust(16, b"\0") + struct.pack("<I", 4) + b"abcd"
            for ext, data in (("GLB", synthetic_glb()), ("TMS", tms), ("OBJ", synthetic_obj()),
                              ("TXT", b"IF startup THEN\r\n\tTRIGGER x\r\n")):
                (disc / "DATA" / f"MUL2.{ext}").write_bytes(data)
            MOD.build(disc, out)
            written = sorted(p.name for p in (out / "DATA").iterdir())
            self.assertEqual(written, ["BIGSHOE.INI", "MUL2.GLB", "MUL2.OBJ", "MUL2.TMS", "MUL2.TXT"])
            ini = (out / "DATA" / "BIGSHOE.INI").read_text()
            for key, value in MOD.SETTINGS.items():
                self.assertIn(f"{key} = {value}", ini)


class Script(unittest.TestCase):
    def setUp(self):
        self.disc = b"PAD power 2 GREEN\r\nIF startup THEN\r\n\tTRIGGER x\r\n\t//last line\x1a"
        self.text = MOD.big_shoe_script(self.disc, (12, 34))

    def test_keeps_the_disc_text_and_crlf_lines(self):
        self.assertTrue(self.text.startswith(b"PAD power 2 GREEN\r\nIF startup THEN\r\n\tTRIGGER x\r\n\t//last line\r\n"))
        self.assertNotIn(b"\x1a", self.text)
        self.assertNotRegex(self.text, rb"[^\r]\n")

    def test_radios_drop_at_the_cell_and_pieces_start_parked(self):
        self.assertIn(b"PLACEOBJECT note (12,34)", self.text)
        self.assertIn(b"PLACEOBJECT key (12,34)", self.text)
        for name in MOD.NAMES.values():
            self.assertIn(f"PLACEOBJECT {name} ({MOD.PARK_CELL[0]},{MOD.PARK_CELL[1]})".encode(), self.text)

    def test_each_trigger_has_one_source_and_one_rule(self):
        # The game drops a rule whose trigger has no source or two
        # (docs/research/re/mod-explode.md#script-rules).
        text = self.text.decode("ascii")
        sources = re.findall(r"TRIGGERDELAY \d+ (\w+)", text)
        for name in sources:
            self.assertEqual(sources.count(name), 1, name)
            self.assertEqual(len(re.findall(r"^IF (?:ONEOF )?(?:\w+ )*%s\b" % name, text, re.M)), 1, name)
        for rule in re.findall(r"^IF (\w+) THEN", text, re.M):
            if not rule.startswith(("get_", "startup")) and rule not in ("TIMEABSOLUTE",):
                self.assertIn(rule, sources)


if __name__ == "__main__":
    unittest.main()
