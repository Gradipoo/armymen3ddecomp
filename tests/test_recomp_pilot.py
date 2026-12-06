# SPDX-License-Identifier: GPL-3.0-or-later
"""Synthetic run of the static recompilation pilot.

The retail executable is optional. A missing file skips that case.
"""

import importlib.util
import io
import struct
import sys
import tempfile
import unittest
from contextlib import redirect_stderr, redirect_stdout
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
EXE = ROOT / "build" / "disc" / "SLUS_004.91"


def load_pilot():
    path = ROOT / "tools" / "recomp_pilot.py"
    spec = importlib.util.spec_from_file_location("am3d_recomp_pilot", path)
    module = importlib.util.module_from_spec(spec)
    sys.modules[spec.name] = module
    spec.loader.exec_module(module)
    return module


PILOT = load_pilot()


def make_exe(path: Path) -> None:
    text = struct.pack("<4I", 0xAC850018, 0xAC86001C, 0x03E00008, 0xAC870020)
    blob = bytearray(0x800 + len(text))
    blob[0:8] = b"PS-X EXE"
    struct.pack_into("<IIII", blob, 0x10, 0x80010000, 0, 0x80010000, len(text))
    blob[0x800:] = text
    path.write_bytes(blob)


class RecompPilotTests(unittest.TestCase):
    def test_override_catalog_is_a_table(self):
        rows = PILOT.host_catalog()
        self.assertIn(0x8008ACAC, rows)
        self.assertIn(0x8008AD7C, rows)
        self.assertNotIn(0x8007AB9C, rows)
        self.assertNotIn(0x8007B170, rows)
        self.assertNotIn(0x8007C2C4, rows)
        self.assertGreater(len(rows), 2)

    def test_resume_enters_the_caller_tail(self):
        translator = PILOT.load_translator()
        caller = PILOT.enclosing_lead(translator, 0x80035F68)
        self.assertEqual(caller, (0x80035E8C, 0x80035F80))
        outer = PILOT.enclosing_lead(translator, 0x80024984)
        self.assertIsNotNone(outer)
        self.assertEqual(outer[0], 0x80023C18)
        self.assertLess(0x80024984, outer[1])
        body = (
            "void F_80035e8c(CPU *c) {\n"
            "  c->pc = 0x80035e8cu;\n"
            "  uint32_t dest;\n"
            "  uint32_t taken;\n"
            "L_80035e8c:\n"
            "  am3d_step(c, 0x80035e8cu);\n"
            "  am3d_step(c, 0x80035f68u);\n"
            "  c->r[31] = (uint32_t)(am3d_lw(c, (c->r[29] + 76)));\n"
            "}\n"
        )
        out = PILOT.inject_resume(body, [0x80035F68])
        self.assertIn("if (c->resume == 0x80035f68u)", out)
        self.assertIn("goto L_80035f68;", out)
        self.assertEqual(out.count("L_80035f68:"), 1)
        self.assertLess(out.index("goto L_80035f68;"), out.index("am3d_step(c, 0x80035e8cu);"))
        self.assertNotIn("0x80024984", out)

    def test_load_return_stays_out_of_the_override_table(self):
        if not EXE.is_file():
            self.skipTest("EXE absent")
        translator = PILOT.load_translator()
        pc, load, size, text = translator.read_exe(EXE)
        image = translator.Image(pc, load, text)
        catalog = PILOT.host_catalog()
        self.assertFalse(PILOT.use_host_override(translator, image, catalog, 0x8007C2A8))
        self.assertFalse(PILOT.use_host_override(translator, image, catalog, 0x8007E198))
        self.assertFalse(PILOT.use_host_override(translator, image, catalog, 0x8007D234))
        self.assertFalse(PILOT.use_host_override(translator, image, catalog, 0x8007CC18))
        self.assertTrue(PILOT.use_host_override(translator, image, catalog, 0x80085820))
        self.assertTrue(PILOT.use_host_override(translator, image, catalog, 0x8008ACAC))
        rows = PILOT.override_rows(translator, image, [(0x80021FAC, 0x80021FB0)])
        self.assertEqual([row.addr for row in rows], [])

    def test_add_does_not_wrap(self):
        translator = PILOT.load_translator()
        text = translator.emit_alu(0x00508820)
        self.assertEqual(text, "am3d_add(c, 17, c->r[2], c->r[16]);")
        wrapped = translator.emit_alu(0x00508821)
        self.assertNotIn("am3d_add", wrapped)
        self.assertIn("c->r[17]", wrapped)

    def test_direct_branch_into_delay_slot(self):
        translator = PILOT.load_translator()
        start = 0x80010000
        words = (
            0x10800004,  # beq a0, zero, +0x14
            0x24020001,  # addiu v0, zero, 1
            0, 0,
            0x10A00004,  # beq a1, zero, +0x24
            0x24420002,  # addiu v0, v0, 2 (also direct target)
            0x24420004,  # addiu v0, v0, 4
            0x03E00008, 0,
            0x24420008,  # addiu v0, v0, 8
            0x03E00008, 0,
        )
        data = struct.pack(f"<{len(words)}I", *words)
        image = translator.Image(start, start, data)
        body = translator.translate_function(
            image, start, start + len(data), {start}, set(), [], [], [],
        )
        directory = PILOT.prepare_dir("direct-delay-slot")
        source = PILOT.write_fn(directory, start, PILOT.inject_resume(body, (start + 0x14,)))
        main = """
int main() {
  CPU direct = {};
  F_80010000(&direct);
  if (direct.r[2] != 7) return 1;
  CPU taken = {};
  taken.r[4] = 1;
  F_80010000(&taken);
  if (taken.r[2] != 11) return 2;
  CPU untaken = {};
  untaken.r[4] = untaken.r[5] = 1;
  F_80010000(&untaken);
  if (untaken.r[2] != 7) return 3;
  CPU resumed = {};
  resumed.resume = 0x80010014u;
  resumed.r[2] = 1;
  F_80010000(&resumed);
  return resumed.r[2] == 7 ? 0 : 4;
}
"""
        binary = PILOT.compile_driver(
            directory, "direct-delay-slot", PILOT.render_runtime([], [start], ""),
            main, [source], [],
        )
        self.assertIsNotNone(binary)
        result = PILOT.run_bin(binary, [])
        self.assertEqual(result.returncode, 0, result.stderr)

    def test_taken_backward_branch_polls_after_the_delay_slot(self):
        translator = PILOT.load_translator()
        start = 0x80010000
        words = (
            0x8C820000,  # lw v0, 0(a0)
            0x1040FFFE,  # beq v0, zero, start
            0x24A50001,  # addiu a1, a1, 1
            0x03E00008, 0,
        )
        data = struct.pack(f"<{len(words)}I", *words)
        image = translator.Image(start, start, data)
        body = translator.translate_function(
            image, start, start + len(data), {start}, set(), [], [], [],
        )
        self.assertIn(
            "am3d_step(c, 0x80010008u);\n"
            "  c->r[5] = (uint32_t)(c->r[5] + 1);\n"
            "  if (taken) {\n"
            "    am3d_poll_interrupts(c);\n"
            "    goto L_80010000;\n"
            "  }",
            body,
        )

    def test_split_chunk_falls_through(self):
        translator = PILOT.load_translator()
        start = 0x80010000
        nxt = 0x80010008
        words = (
            0x27BDFFE8,  # addiu sp, sp, -24
            0x24020001,  # addiu v0, zero, 1
            0x27BD0018,  # addiu sp, sp, 24
            0x03E00008,  # jr ra
            0,
        )
        data = struct.pack(f"<{len(words)}I", *words)
        image = translator.Image(start, start, data)
        starts = {start, nxt}
        first = translator.translate_function(
            image, start, nxt, starts, set(), [], [], [],
        )
        second = translator.translate_function(
            image, nxt, start + len(data), starts, set(), [], [], [],
        )
        self.assertIn("am3d_dispatch(c, 0x80010008u);", first)
        self.assertNotIn("am3d_dispatch(c, 0x80010008u);", second)
        directory = PILOT.prepare_dir("split-fallthrough")
        sources = [
            PILOT.write_fn(directory, start, first),
            PILOT.write_fn(directory, nxt, second),
        ]
        main = """
int main() {
  CPU cpu = {};
  cpu.r[29] = 0x80010c64u;
  cpu.r[31] = 0x800252acu;
  F_80010000(&cpu);
  if (cpu.r[2] != 1) return 1;
  if (cpu.r[29] != 0x80010c64u) return 2;
  return cpu.r[31] == 0x800252acu ? 0 : 3;
}
"""
        binary = PILOT.compile_driver(
            directory, "split-fallthrough", PILOT.render_runtime([], [start, nxt], ""),
            main, sources, [],
        )
        self.assertIsNotNone(binary)
        result = PILOT.run_bin(binary, [])
        self.assertEqual(result.returncode, 0, result.stderr)

    def test_driver_directories_differ(self):
        first = PILOT.driver_dir("probe")
        second = PILOT.driver_dir("probe")
        self.assertNotEqual(first, second)
        self.assertNotEqual(first / "probe", second / "probe")
        self.assertIn(PILOT.OUT, first.parents)
        self.assertIn(PILOT.OUT, second.parents)

    def test_boundary_watch_filters_before_the_entry_limit(self):
        directory = PILOT.prepare_dir("boundary-watch")
        watch = directory / "watch.txt"
        watch.write_text("# Watch one entry\n0x80010000\n", encoding="utf-8")
        runtime = PILOT.render_runtime([], [], "", PILOT.read_boundary_watch(watch))
        main = """
int main() {
  CPU cpu = {};
  active_cpu = &cpu;
  boundary_fp = stdout;
  for (int i = 0; i < 500; i++) log_boundary(0x80020000u);
  log_boundary(0x80010000u);
  return boundary_lines == 1 ? 0 : 1;
}
"""
        binary = PILOT.compile_driver(directory, "boundary-watch", runtime, main, [], [])
        self.assertIsNotNone(binary)
        result = PILOT.run_bin(binary, [])
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertIn("addr=0x80010000", result.stdout)

    def test_linked_dma_delivers_gp0_words_in_order(self):
        directory = PILOT.prepare_dir("linked-dma")
        runtime = PILOT.render_runtime([], [], "")
        main = """
int main() {
  store_bytes(0x1f801810u, 4, 0xe1000000u, "sw");
  store_bytes(0x80000100u, 4, 0x02000110u, "sw");
  store_bytes(0x80000104u, 4, 0x02010203u, "sw");
  store_bytes(0x80000108u, 4, 0x00010002u, "sw");
  store_bytes(0x80000110u, 4, 0x01ffffffu, "sw");
  store_bytes(0x80000114u, 4, 0x00300040u, "sw");
  store_bytes(0x1f8010a0u, 4, 0x80000100u, "sw");
  store_bytes(0x1f8010a8u, 4, 0x01000401u, "sw");
  const std::vector<uint32_t> expected{0xe1000000u, 0x02010203u, 0x00010002u, 0x00300040u};
  if (dma2_chcr != 0x00000401u || gpu_data_words != expected) return 1;

  store_bytes(0x80000110u, 4, 0x01000100u, "sw");
  store_bytes(0x1f8010a8u, 4, 0x01000401u, "sw");
  return dma2_chcr == 0x01000401u && gpu_data_words == expected ? 0 : 2;
}
"""
        binary = PILOT.compile_driver(directory, "linked-dma", runtime, main, [], [])
        self.assertIsNotNone(binary)
        result = PILOT.run_bin(binary, [])
        self.assertEqual(result.returncode, 0, result.stderr)

    def test_unchanged_source_reuses_object(self):
        first = PILOT.driver_dir("reuse")
        second = PILOT.driver_dir("reuse")
        src = first / "tiny.cpp"
        src.write_text("int reuse_marker(){return 7;}\n")
        obj_a = first / "tiny.o"
        self.assertEqual(PILOT.cc_obj(src, obj_a, first), 0)
        key = PILOT.object_key(src, first)
        cached = PILOT.OUT / "obj-cache" / f"{key}.o"
        stamp = cached.stat().st_mtime_ns
        src_b = second / "tiny.cpp"
        src_b.write_text(src.read_text())
        obj_b = second / "tiny.o"
        self.assertEqual(PILOT.cc_obj(src_b, obj_b, second), 0)
        self.assertEqual(cached.stat().st_mtime_ns, stamp)
        self.assertTrue(obj_b.is_file())
        src_b.write_text("int reuse_marker(){return 8;}\n")
        self.assertEqual(PILOT.cc_obj(src_b, obj_b, second), 0)
        self.assertNotEqual(PILOT.object_key(src_b, second), key)
        self.assertTrue((PILOT.OUT / "obj-cache" / f"{PILOT.object_key(src_b, second)}.o").is_file())

    def test_cut_off_callee_restore_stays_in_the_span(self):
        if not EXE.is_file():
            self.skipTest("EXE absent")
        translator = PILOT.load_translator()
        _pc, _load, _size, text = translator.read_exe(EXE)
        image = translator.Image(_pc, _load, text)
        leads = translator.read_lead_sizes(translator.TSV)
        starts = translator.discover(
            image, [start for start, _size in leads], translator.tsv_bodies(image, leads),
        )
        self.assertEqual(PILOT.function_end(translator, image, starts, 0x80072000), 0x80073100)
        self.assertEqual(PILOT.lead_size(translator, 0x80072000), 4288)
        self.assertEqual(PILOT.function_end(translator, image, starts, 0x8001D8CC), 0x8001D9F0)
        self.assertEqual(PILOT.function_end(translator, image, starts, 0x8006F19C), 0x80070D78)
        self.assertEqual(PILOT.function_end(translator, image, starts, 0x80071624), 0x80071F54)
        self.assertEqual(PILOT.function_end(translator, image, starts, 0x8007D9E8), 0x8007E09C)
        self.assertEqual(PILOT.function_end(translator, image, starts, 0x800946C4), 0x80094CBC)
        self.assertEqual(PILOT.leads_still_early(translator, image, starts), [0x800251F8])

    def test_submit_capture_window(self):
        words = PILOT.capture_window()
        self.assertEqual(len(words), 64)
        self.assertEqual(words[0], 0)
        self.assertEqual(words[7], 0x80139F54)
        self.assertEqual(words[63], 0x00000DE9)
        self.assertTrue(PILOT.load_from_a0_offset_zero(0x8C820000))
        self.assertTrue(PILOT.load_from_a0_offset_zero(0x8C830000))
        self.assertFalse(PILOT.load_from_a0_offset_zero(0x8C820004))
        self.assertFalse(PILOT.load_from_a0_offset_zero(0x8C620000))
        live, obj, a0_words = PILOT.global_capture()
        self.assertEqual(live, 0x80137E2C)
        self.assertEqual(
            obj,
            [
                0x00000000, 0x00001000, 0x00000000, 0x0F90FC68,
                0xF0700000, 0x0000FC68, 0x0003B640, 0x0001EBAF,
                0x00000CF2, 0x00000000, 0x00000000, 0x00000000,
                0x00000000, 0x0000FF01, 0xFFFFFFFF, 0xFFFFFFFF,
            ],
        )
        self.assertEqual(
            a0_words,
            [
                0x8013A48C, 0x00580270, 0x00080028, 0x001D0000,
                0xB1860000, 0x0040026C, 0x00080018, 0x00190005,
            ],
        )
        planted = PILOT.submit_main(words, 0x801FFFF0, live, obj, a0_words)
        self.assertIn("0x800a8468u", planted)
        self.assertIn("0x80137e2cu", planted)
        self.assertIn("0xb1860000u", planted)
        self.assertIn("obj_words[16]", planted)
        self.assertNotIn("capture-ptr", planted)
        if PILOT.GLOBAL_JSONL.is_file():
            wide = PILOT.global_ptr_window()
            self.assertEqual(len(wide), 80)
            self.assertEqual(wide[:16], obj)
            self.assertEqual(wide[0xC0 // 4], 0)
            wide_planted = PILOT.submit_main(words, 0x801FFFF0, live, wide, a0_words)
            self.assertIn("obj_words[80]", wide_planted)
            self.assertIn("mark_covered(0x80137e2cu, 320u);", wide_planted)
            self.assertNotIn("320uu", wide_planted)
            self.assertIn("0x80137e20u", wide_planted)
        if PILOT.ACTOR_JSONL.is_file():
            actor = PILOT.actor_window()
            self.assertEqual(len(actor), 128)
            self.assertEqual(actor[0], 0x801393B4)
            self.assertEqual(actor[0x1B8 // 4], 0)
            self.assertEqual(actor[127], 0x80139240)
            self.assertNotIn(0x8013A10C, actor)
            actor_planted = PILOT.submit_main(words, 0x801FFFF0, live, wide if PILOT.GLOBAL_JSONL.is_file() else obj, a0_words, actor)
            self.assertIn("actor_words[128]", actor_planted)
            self.assertIn("mark_covered(0x80139f54u, 512u);", actor_planted)
            self.assertIn("0x801393b4u", actor_planted)
            self.assertNotIn("0x8013a10cu", actor_planted)
            self.assertIn("obj_words[80]" if PILOT.GLOBAL_JSONL.is_file() else "obj_words[16]", actor_planted)

    def test_full_image_fixture_does_not_plant(self):
        if not PILOT.FULL_RAM.is_file():
            self.skipTest("full image absent")
        state = PILOT.full_state()
        self.assertEqual(state["pc"], 0x800216E0)
        self.assertEqual(state["gpr"][4], 0x80139078)
        self.assertEqual(state["gpr"][29], 0x80010B4C)
        self.assertEqual(state["known"][30], 1)
        self.assertEqual(state["gpr"][30], 0x800A0000)
        self.assertEqual(len(state["cop2"]), 32)
        self.assertEqual(len(state["cop2c"]), 32)
        self.assertEqual(state["live"], 0x80137E2C)
        body = (
            "  c->r[2] = (uint32_t)(c->hi);\n"
            "  c->hi = c->r[4];\n"
            "  c->lo = c->r[5];\n"
            "  c->r[3] = (uint32_t)(c->lo);\n"
            "  am3d_sw(c, (c->r[29] + 160), c->r[30]);\n"
            "  c->r[30] = (uint32_t)(c->r[30] + c->r[4]);\n"
            "  taken = (uint32_t)(c->r[30] == c->r[4]);\n"
        )
        guarded = PILOT.guard_uncaptured(body)
        self.assertIn("am3d_get_hi(c)", guarded)
        self.assertIn("am3d_set_hi(c, c->r[4]);", guarded)
        self.assertIn("am3d_get_lo(c)", guarded)
        self.assertNotIn("(c->hi)", guarded)
        self.assertNotIn("(c->lo)", guarded)
        self.assertIn("am3d_sw(c, (c->r[29] + 160), am3d_get_fp(c));", guarded)
        self.assertIn("am3d_set_fp(c, (uint32_t)(am3d_get_fp(c) + c->r[4]));", guarded)
        self.assertIn("am3d_get_fp(c) == c->r[4]", guarded)
        main = PILOT.submit_full_main(state)
        self.assertIn("0x80010b4cu", main)
        self.assertIn("map_image", main)
        self.assertIn("gpr_known[30]", main)
        self.assertIn("resume_call", main)
        self.assertIn("0x80035f68u", main)
        self.assertNotIn("0x80024984", main)
        self.assertNotIn("0x801fff48", main)
        self.assertNotIn("window[64]", main)
        self.assertNotIn("capture-obj", main)
        self.assertNotIn("0x801ffff0", main)

    def test_gpr_alias_alone_loads(self):
        frame, known = PILOT.gpr_from_capture({"s8": "0x800a0000"})
        self.assertEqual(known[30], 1)
        self.assertEqual(frame[30], 0x800A0000)
        self.assertEqual(known[1], 0)
        same, known = PILOT.gpr_from_capture({"fp": "0x800a0000"})
        self.assertEqual(same[30], 0x800A0000)
        temp, known = PILOT.gpr_from_capture({"r1": "0x000000ab"})
        self.assertEqual(known[1], 1)
        self.assertEqual(temp[1], 0xAB)
        named, known = PILOT.gpr_from_capture({"at": "0x000000ab"})
        self.assertEqual(named[1], 0xAB)
        with self.assertRaises(ValueError):
            PILOT.gpr_from_capture({"fp": "0x1", "s8": "0x2"})
        with self.assertRaises(ValueError):
            PILOT.gpr_from_capture({"at": "0x1", "r1": "0x2"})

    def test_scratchpad_store_and_unknown_load(self):
        rc, out, err = PILOT.run_scratch_probe()
        self.assertEqual(rc, 0, err + out)
        self.assertIn(
            "scratch match=0xaabbccdd kseg0=0xaabbccdd kseg1=0xaabbccdd "
            "byte=0x11 half=0x2233 captured=0xab written=0xcd kind=2 cop=0x89abcdef",
            out,
        )
        self.assertIn(
            "scratch stop kind=lbu why=scratchpad target=0x1f800020 byte=0x5a",
            out,
        )
        self.assertIn("scratch partial kind=lw why=scratchpad target=0x1f80001a", out)
        self.assertIn("scratch misaligned kind=sw why=fail target=0x1f800001 low=0xdd mid=0xcc", out)
        self.assertIn("scratch span kind=sw why=fail target=0x1f8003fe byte0=0xdd tail=0x5a", out)
        self.assertIn("scratch probe pass", out)

    def test_unaligned_word_merges_bytes(self):
        rc, out, err = PILOT.run_unaligned_probe()
        self.assertEqual(rc, 0, err + out)
        self.assertIn("unaligned pair lwl=0xa1b2c3d4 lwr=0xa1b2c3d4 both=0xa1b2c3d4", out)
        self.assertIn("unaligned kseg=0xa1b2c3d4", out)
        self.assertIn("unaligned store swl=0xa1b2c3d4 swr=0xa1b2c3d4", out)
        self.assertIn("unaligned fullmark=4 outside=0", out)
        self.assertIn(
            "unaligned span lwl1=0xc3d4ffff lwr1=0xffa1b2c3 swl1=0x1122a1b2 swr1=0xb2c3d444",
            out,
        )
        self.assertIn("unaligned mark b0=0xa1 b3=0xd4 c0=1 c1=0 c3=1 c4=0", out)
        self.assertIn("unaligned keep lwl=0x11b2c3d4 lwr=0xa1b2c311", out)
        self.assertIn("unaligned neighbor=0xa1000000", out)
        self.assertIn(
            "unaligned uncovered kind=lwr why=uncovered target=0x80010040 "
            "reg=0x11223344 byte=0xab",
            out,
        )
        self.assertIn("unaligned scratch pair=0xa1b2c3d4", out)
        self.assertIn("unaligned scratch merge=0xa1000000 kind=2,0", out)
        self.assertIn("unaligned scratch mark=2,0,0,2", out)
        self.assertIn(
            "unaligned scratch stop kind=lwr why=scratchpad target=0x1f800012 "
            "reg=0x11223344 byte=0x5a",
            out,
        )
        self.assertIn("unaligned probe pass", out)

    def test_hardware_page_ports(self):
        rc, out, err = PILOT.run_io_probe()
        self.assertEqual(rc, 0, err + out)
        self.assertIn(
            "io stat=0x84000000 kseg=0x84000000 after=0x80000000 ready=0x84000000 "
            "t=0,0,1,1,2,2,3,3 reads=8 count=0x00000004 gpu_data=1 gpu_ctrl=1 stores=2",
            out,
        )
        self.assertIn("io cap kind=lw why=timer-cap target=0x1f801110 reads=8", out)
        self.assertIn(
            "io chcr=0x00000000 kseg=0x00000000 idle=0x00000401 "
            "busy=0x01000201 reads=8",
            out,
        )
        self.assertIn("io dma cap kind=lw why=dma-cap target=0x1f8010a8 reads=8", out)
        self.assertIn(
            "io dma regs first_madr=0x00000000 first_bcr=0x00000000 kseg=0x00000000 "
            "madr=0x800e160c bcr=0x00000000 again_madr=0x800e160c again_bcr=0x00000010 "
            "chcr=0x00000401 header=0x00ffffff copied=0 gpu_data=1",
            out,
        )
        self.assertIn(
            "io dma list sync=0x01000201 kseg=0x00000401 outside=0x01000401 "
            "odd=0x01000401 header=0x00ffffff gpu_data=1",
            out,
        )
        self.assertIn("io madr byte kind=lbu why=unimplemented target=0x1f8010a0", out)
        self.assertIn("io madr half kind=lhu why=unimplemented target=0x1f8010a0", out)
        self.assertIn(
            "io madr byte store kind=sb why=unimplemented target=0x1f8010a0 still=0x800e160c",
            out,
        )
        self.assertIn(
            "io madr half store kind=sh why=unimplemented target=0x1f8010a0 still=0x800e160c",
            out,
        )
        self.assertIn("io bcr byte kind=lbu why=unimplemented target=0x1f8010a4", out)
        self.assertIn("io bcr half kind=lhu why=unimplemented target=0x1f8010a4", out)
        self.assertIn(
            "io bcr byte store kind=sb why=unimplemented target=0x1f8010a4 still=0x00000010",
            out,
        )
        self.assertIn(
            "io bcr half store kind=sh why=unimplemented target=0x1f8010a4 still=0x00000010",
            out,
        )
        self.assertIn("io dma other kind=lw why=unimplemented target=0x1f80109c", out)
        self.assertIn(
            "io store kind=sw why=unimplemented target=0x1f801000 gpu_data=1 gpu_ctrl=1",
            out,
        )
        self.assertIn(
            "io mask first=0x00000000 kseg=0x00000000 stored=0x00000012 "
            "again=0x00008001 signed=0xffff8001 reads=5 stores=2 gpu_data=1 gpu_ctrl=1",
            out,
        )
        self.assertIn("io mask word=0x00008001", out)
        self.assertIn("io mask byte kind=lbu why=unimplemented target=0x1f801074", out)
        self.assertIn("io mask word store still=0x0000ffff", out)
        self.assertIn(
            "io mask byte store kind=sb why=unimplemented target=0x1f801074 still=0x0000ffff",
            out,
        )
        self.assertIn("io mask other kind=lhu why=unimplemented target=0x1f801070", out)
        self.assertIn(
            "io dicr first=0x00000000 kseg=0x00000000 stored=0x08000000 "
            "again=0xffffffff gpu_data=1 gpu_ctrl=1",
            out,
        )
        self.assertIn("io dicr half kind=lhu why=unimplemented target=0x1f8010f0", out)
        self.assertIn("io dicr byte kind=lbu why=unimplemented target=0x1f8010f0", out)
        self.assertIn(
            "io dicr half store kind=sh why=unimplemented target=0x1f8010f0 still=0xffffffff",
            out,
        )
        self.assertIn(
            "io dicr byte store kind=sb why=unimplemented target=0x1f8010f0 still=0xffffffff",
            out,
        )
        self.assertIn("io dicr other kind=lw why=unimplemented target=0x1f8010f4", out)
        self.assertIn(
            "io otc first_madr=0x00000000 first_bcr=0x00000000 first_chcr=0x00000000 "
            "kseg=0x00000000 zero=0x00000000 madr=0x800c8518 bcr=0x00000010 "
            "start=0x11000002 chcr=0x10000002 mirror=0x10000002 cleared=1 ram=16 gpu_data=1",
            out,
        )
        self.assertIn(
            "io otc zero=0x00000000 start=0x11000002 cleared=1 ram_writes=16",
            out,
        )
        self.assertIn("io otc chcr byte kind=lbu why=unimplemented target=0x1f8010e8", out)
        self.assertIn("io otc chcr half kind=lhu why=unimplemented target=0x1f8010e8", out)
        self.assertIn(
            "io otc chcr byte store kind=sb why=unimplemented target=0x1f8010e8 still=0x10000002",
            out,
        )
        self.assertIn(
            "io otc chcr half store kind=sh why=unimplemented target=0x1f8010e8 still=0x10000002",
            out,
        )
        self.assertIn("io otc madr byte kind=lbu why=unimplemented target=0x1f8010e0", out)
        self.assertIn(
            "io otc madr half store kind=sh why=unimplemented target=0x1f8010e0 still=0x800c8518",
            out,
        )
        self.assertIn("io otc bcr half kind=lhu why=unimplemented target=0x1f8010e4", out)
        self.assertIn(
            "io otc bcr byte store kind=sb why=unimplemented target=0x1f8010e4 still=0x00000010",
            out,
        )
        self.assertIn("io otc other kind=lw why=unimplemented target=0x1f8010ec", out)
        self.assertIn(
            "io vsync reset pair=0,0 next=1,1 reads=2 returns=1",
            out,
        )
        self.assertIn(
            "io vsync cap kind=lw why=timer-cap target=0x1f801110 reads=8",
            out,
        )
        self.assertIn(
            "io vsync loop kind=return why=vsync-loop target=0x80088b30 returns=4",
            out,
        )
        self.assertIn("io probe pass", out)
        self.assertNotIn("io cap continued", out)
        self.assertNotIn("io dma continued", out)
        self.assertNotIn("io madr byte continued", out)
        self.assertNotIn("io madr half continued", out)
        self.assertNotIn("io madr byte store continued", out)
        self.assertNotIn("io madr half store continued", out)
        self.assertNotIn("io bcr byte continued", out)
        self.assertNotIn("io bcr half continued", out)
        self.assertNotIn("io bcr byte store continued", out)
        self.assertNotIn("io bcr half store continued", out)
        self.assertNotIn("io dma other continued", out)
        self.assertNotIn("io store continued", out)
        self.assertNotIn("io mask byte continued", out)
        self.assertNotIn("io mask byte store continued", out)
        self.assertNotIn("io mask other continued", out)
        self.assertNotIn("io dicr half continued", out)
        self.assertNotIn("io dicr byte continued", out)
        self.assertNotIn("io dicr half store continued", out)
        self.assertNotIn("io dicr byte store continued", out)
        self.assertNotIn("io dicr other continued", out)
        self.assertNotIn("io otc chcr byte continued", out)
        self.assertNotIn("io otc chcr half continued", out)
        self.assertNotIn("io otc chcr byte store continued", out)
        self.assertNotIn("io otc chcr half store continued", out)
        self.assertNotIn("io otc madr byte continued", out)
        self.assertNotIn("io otc madr half store continued", out)
        self.assertNotIn("io otc bcr half continued", out)
        self.assertNotIn("io otc bcr byte store continued", out)
        self.assertNotIn("io otc other continued", out)
        self.assertNotIn("io vsync cap continued", out)
        self.assertNotIn("io vsync loop continued", out)

    def test_div_by_zero_sets_hi_and_lo(self):
        rc, out, err = PILOT.run_div_probe()
        self.assertEqual(rc, 0, err + out)
        self.assertIn("div zero hi=0x00000000 lo=0xffffffff fail=0", out)
        self.assertIn("div neg hi=0x80000000 lo=0x00000001 fail=0", out)
        self.assertIn("divu zero hi=0x0000002a lo=0xffffffff fail=0", out)
        self.assertIn("div min hi=0x00000000 lo=0x80000000 fail=0", out)
        self.assertIn(
            "div break kind=break why=fail target=0x00001c00 pc=0x8001f6b4",
            out,
        )
        self.assertIn("div probe pass", out)
        self.assertNotIn("div break continued", out)
        self.assertNotIn("add overflow continued", out)
        self.assertIn(
            "add overflow s1=0x11111111 kind=add why=fail "
            "target=0x80072060 pc=0x80072060",
            out,
        )
        self.assertIn("add small s1=0x00000003 fail=0", out)
        self.assertNotIn("s1=0x7ffb0408", out)
        self.assertNotIn("s1=0x80080000", out)

    def test_synthetic_leaf_matches_native(self):
        stdout = io.StringIO()
        stderr = io.StringIO()
        with redirect_stdout(stdout), redirect_stderr(stderr):
            rc = PILOT.main(["--synthetic", "--output-dir", str(ROOT / "build" / "recomp-pilot")])
        self.assertEqual(rc, 0, stderr.getvalue())
        text = stdout.getvalue()
        self.assertIn("step3 execute pass", text)
        self.assertIn("step4 compare pass", text)
        self.assertIn("step5 native pass", text)
        self.assertIn("leaf compare pass", text)
        self.assertIn("gte pass", text)
        self.assertIn("rtpt pass", text)
        self.assertIn("epc=0x00000000", text)
        self.assertIn("mvmva_mac1=0x00000009", text)
        self.assertIn("ncs=opcode-0x1e", text)
        self.assertIn("gpf=opcode-0x3d", text)
        self.assertIn("gpl=opcode-0x3e", text)
        self.assertIn("op=opcode-0x0c", text)
        self.assertIn("sqr=opcode-0x28", text)
        self.assertIn("ncs_mac1=0x00000018", text)
        self.assertIn("ncs_ir1=0x00000018", text)
        self.assertIn("ncs_rgb2=0x3a000001", text)
        self.assertIn("ncs_clamp_mac=0xffffffff", text)
        self.assertIn("ncs_clamp_ir=0x00000000", text)
        self.assertIn("ncs_open_ir=0xffffffff", text)
        self.assertIn("ncs_sat_rgb=0x000000ff", text)
        self.assertIn("ncs_sf0_mac=0x01000000", text)
        self.assertIn("gpf_mac1=0x00000020", text)
        self.assertIn("gpf_ir1=0x00000020", text)
        self.assertIn("gpf_rgb2=0x3a000102", text)
        self.assertIn("gpf_sf0_mac=0x00020000", text)
        self.assertIn("gpf_clamp_ir=0x00007fff", text)
        self.assertIn("gpf_neg_ir=0x00000000", text)
        self.assertIn("gpf_open_ir=0xffffffff", text)
        self.assertIn("gpf_sat_rgb=0x000000ff", text)
        self.assertIn("gpl_mac1=0x00000030", text)
        self.assertIn("gpl_ir1=0x00000030", text)
        self.assertIn("gpl_rgb2=0x3a000103", text)
        self.assertIn("gpl_sf0_mac=0x00000012", text)
        self.assertIn("gpl_clamp_mac=0x00008000", text)
        self.assertIn("gpl_clamp_ir=0x00007fff", text)
        self.assertIn("gpl_neg_mac=0xfffffffe", text)
        self.assertIn("gpl_neg_ir=0x00000000", text)
        self.assertIn("gpl_open_ir=0xfffffffe", text)
        self.assertIn("op_sf0_mac1=0x00000003", text)
        self.assertIn("op_sf0_mac2=0xfffffffa", text)
        self.assertIn("op_sf0_mac3=0x00000003", text)
        self.assertIn("op_sf0_ir2=0xfffffffa", text)
        self.assertIn("op_mac1=0x00003000", text)
        self.assertIn("op_mac2=0xffffa000", text)
        self.assertIn("op_mac3=0x00003000", text)
        self.assertIn("op_clamp_mac=0x00008006", text)
        self.assertIn("op_clamp_ir=0x00007fff", text)
        self.assertIn("op_lm_mac=0xfffffffa", text)
        self.assertIn("op_lm_ir=0x00000000", text)
        self.assertIn("sqr_sf0_mac1=0x00000004", text)
        self.assertIn("sqr_sf0_mac2=0x00000009", text)
        self.assertIn("sqr_sf0_mac3=0x00000010", text)
        self.assertIn("sqr_sf0_ir1=0x00000004", text)
        self.assertIn("sqr_sf1_mac1=0x00001000", text)
        self.assertIn("sqr_sf1_mac2=0x00000400", text)
        self.assertIn("sqr_sf1_mac3=0x00000100", text)
        self.assertIn("sqr_clamp_mac=0x00010000", text)
        self.assertIn("sqr_clamp_ir=0x00007fff", text)
        self.assertIn("sqr_neg_mac=0x00000004", text)
        self.assertIn("sqr_neg_ir=0x00000004", text)
        self.assertIn("z=0x00000003", text)

    def test_missing_exe_fails(self):
        stderr = io.StringIO()
        with redirect_stdout(io.StringIO()), redirect_stderr(stderr):
            rc = PILOT.main(["--exe", str(ROOT / "build" / "recomp-pilot" / "missing.exe")])
        self.assertNotEqual(rc, 0)
        self.assertIn("not found", stderr.getvalue())

    def test_wrong_hash_fails(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "SLUS"
            make_exe(path)
            stderr = io.StringIO()
            with redirect_stdout(io.StringIO()), redirect_stderr(stderr):
                rc = PILOT.main(["--exe", str(path)])
        self.assertNotEqual(rc, 0)
        self.assertIn("hash", stderr.getvalue())

    def test_retail_exe_when_present(self):
        if not EXE.is_file():
            self.skipTest("EXE absent")
        stdout = io.StringIO()
        stderr = io.StringIO()
        with redirect_stdout(stdout), redirect_stderr(stderr):
            rc = PILOT.main([
                "--exe", str(EXE),
                "--output-dir", "build/recomp-pilot",
                "--boundary-watch", "tools/pcsx/boundary_watch.txt",
            ])
        self.assertEqual(rc, 0, stderr.getvalue())
        text = stdout.getvalue()
        self.assertIn("hash=ok", text)
        self.assertIn("step5 native pass", text)
        self.assertIn("gte pass", text)
        self.assertIn("epc=0x00000000", text)
        self.assertIn("rsin compare pass", text)
        self.assertIn("step6 caller pass", text)
        self.assertIn("entered_before=1", text)
        self.assertIn("unresolved_before=1", text)
        self.assertIn("unresolved_after=0", text)
        self.assertIn("entered_after=9", text)
        self.assertIn("stop_kind=none", text)
        self.assertIn("mvmva_mac1=0x00000009", text)
        self.assertIn("mvmva=opcode-0x12", text)
        self.assertIn("ncs=opcode-0x1e", text)
        self.assertIn("gpf=opcode-0x3d", text)
        self.assertIn("gpl=opcode-0x3e", text)
        self.assertIn("op=opcode-0x0c", text)
        self.assertIn("sqr=opcode-0x28", text)
        self.assertIn("ncs_mac1=0x00000018", text)
        self.assertIn("ncs_rgb2=0x3a000001", text)
        self.assertIn("ncs_clamp_ir=0x00000000", text)
        self.assertIn("ncs_open_ir=0xffffffff", text)
        self.assertIn("ncs_sat_rgb=0x000000ff", text)
        self.assertIn("gpf_mac1=0x00000020", text)
        self.assertIn("gpf_ir1=0x00000020", text)
        self.assertIn("gpf_rgb2=0x3a000102", text)
        self.assertIn("gpf_sf0_mac=0x00020000", text)
        self.assertIn("gpf_clamp_ir=0x00007fff", text)
        self.assertIn("gpf_open_ir=0xffffffff", text)
        self.assertIn("gpf_sat_rgb=0x000000ff", text)
        self.assertIn("gpl_mac1=0x00000030", text)
        self.assertIn("gpl_ir1=0x00000030", text)
        self.assertIn("gpl_rgb2=0x3a000103", text)
        self.assertIn("gpl_sf0_mac=0x00000012", text)
        self.assertIn("gpl_clamp_mac=0x00008000", text)
        self.assertIn("gpl_clamp_ir=0x00007fff", text)
        self.assertIn("gpl_neg_mac=0xfffffffe", text)
        self.assertIn("gpl_neg_ir=0x00000000", text)
        self.assertIn("gpl_open_ir=0xfffffffe", text)
        self.assertIn("op_sf0_mac1=0x00000003", text)
        self.assertIn("op_sf0_mac2=0xfffffffa", text)
        self.assertIn("op_sf0_mac3=0x00000003", text)
        self.assertIn("op_sf0_ir2=0xfffffffa", text)
        self.assertIn("op_mac1=0x00003000", text)
        self.assertIn("op_mac2=0xffffa000", text)
        self.assertIn("op_mac3=0x00003000", text)
        self.assertIn("op_clamp_mac=0x00008006", text)
        self.assertIn("op_clamp_ir=0x00007fff", text)
        self.assertIn("op_lm_mac=0xfffffffa", text)
        self.assertIn("op_lm_ir=0x00000000", text)
        self.assertIn("sqr_sf0_mac1=0x00000004", text)
        self.assertIn("sqr_sf0_mac2=0x00000009", text)
        self.assertIn("sqr_sf0_mac3=0x00000010", text)
        self.assertIn("sqr_sf0_ir1=0x00000004", text)
        self.assertIn("sqr_sf1_mac1=0x00001000", text)
        self.assertIn("sqr_sf1_mac2=0x00000400", text)
        self.assertIn("sqr_sf1_mac3=0x00000100", text)
        self.assertIn("sqr_clamp_mac=0x00010000", text)
        self.assertIn("sqr_clamp_ir=0x00007fff", text)
        self.assertIn("sqr_neg_mac=0x00000004", text)
        self.assertIn("sqr_neg_ir=0x00000004", text)
        self.assertIn("rtps_sxy2=0x00200011", text)
        self.assertIn("step screen pass", text)
        self.assertIn(
            "matrix first=0x00001000,0x00000000,0xf6c3fc2c,0x0ec80000,0xfffff9e1 "
            "second=0x00000aaa,0x00000000,0x000006aa,0x00000000,0x00000aaa",
            text,
        )
        self.assertIn("step matrix pass", text)
        self.assertIn("screen model=0x8006946c", text)
        self.assertIn("a0_reg=sp", text)
        self.assertIn("a3=0x00000032", text)
        self.assertIn("vxy0=0xfffeffd5", text)
        self.assertIn("vz0=0x00000002", text)
        self.assertIn("screen model=0x8006d530", text)
        self.assertIn("a3=0x00000024", text)
        self.assertIn("vxy0=0xffff0018", text)
        # VZ0 is a signed halfword. -2 reads back sign extended (psx-spx).
        self.assertIn("vz0=0xfffffffe", text)
        self.assertIn("rot0=0", text)
        self.assertIn("tr0=0", text)
        self.assertIn("of0=0", text)
        self.assertIn("c0=0x00001000", text)
        self.assertIn("c0=0x00000aaa", text)
        self.assertIn("c4=0xfffff9e1", text)
        self.assertIn("c4=0x00000aaa", text)
        self.assertIn("c7=0x00000200", text)
        self.assertIn("h=0x00000200", text)
        self.assertIn("ofx=0x00800000", text)
        self.assertIn("ofy=0x00d20000", text)
        self.assertIn("ofx=0x00c80000", text)
        self.assertIn("ofy=0x00db0000", text)
        self.assertIn("sxy2_0=0x00d00054", text)
        self.assertIn("sxy2_2=0x00d3006c", text)
        self.assertIn("sxy2_3=0x00d4006e", text)
        self.assertIn("sxy2_0=0x00d900d7", text)
        self.assertIn("sxy2_2=0x00d900c5", text)
        self.assertIn("sxy2_3=0x00db00c5", text)
        self.assertIn("returned=1", text)
        self.assertIn("mac0=-18", text)
        self.assertIn("blez=1", text)
        self.assertIn("mac0=36", text)
        self.assertIn("blez=0", text)
        self.assertIn("setup=seeded", text)
        self.assertIn("retail_frame=0", text)
        self.assertNotIn("matrix0=1", text)
        self.assertNotIn("h=0x00000000", text)
        self.assertNotIn("sxy=0", text)
        self.assertNotIn("vxy0=0x00000000", text)
        self.assertIn("0x8008acac", text)
        self.assertIn("0x8001910c", text)
        self.assertIn("unresolved_file=build/recomp-pilot/unresolved.txt", text)
        self.assertNotIn("stop_target=0x8008acac", text)

        def newest(pattern: str) -> Path:
            matches = list((ROOT / "build" / "recomp-pilot").glob(pattern))
            self.assertTrue(matches, pattern)
            return max(matches, key=lambda path: path.stat().st_mtime)

        runtime = newest("caller-*/caller_after.cpp").read_text(encoding="utf-8")
        self.assertIn("kOverrides", runtime)
        self.assertIn("0x8008acacu", runtime)
        self.assertIn("0x8008ad7cu", runtime)
        self.assertNotIn("0x8006f7bc", runtime)
        lines = (ROOT / "build" / "recomp-pilot" / "unresolved.txt").read_text(encoding="utf-8").splitlines()
        self.assertTrue(any(line.endswith(" jal") and "0x8008acac" in line for line in lines))
        self.assertTrue(any(line == "0x80018f58 0x800272a4 jal" for line in lines))
        self.assertFalse(any("0x4a41e012" in line for line in lines))
        self.assertGreaterEqual(len(lines), 7)
        self.assertIn(
            "step submit pass entered=2 returned=0 uncovered=0x801fff9a",
            text,
        )
        self.assertIn("planted=1", text)
        self.assertIn("init=0", text)
        self.assertIn("fixture=capture", text)
        self.assertIn("obj=80", text)
        self.assertIn("actor=128", text)
        self.assertIn("kind=lw", text)
        self.assertIn("pc=0x8008c47c", text)
        self.assertIn("0x8008c46c", text)
        self.assertTrue(any(line == "0x8008c47c 0x801fff9a lw" for line in lines))
        self.assertFalse(any(line == "0x80021740 0x8013a10c lw" for line in lines))
        self.assertFalse(any(line == "0x80021718 0x80137eec lw" for line in lines))
        self.assertIn("header=0x06ffffff", text)
        self.assertIn("chcr=0x00000401 madr=0x800e160c", text)
        self.assertIn(
            "step image pass entered=239 returned=1 stop=step-limit why=fail target=0x8008c8f4 "
            "pc=0x8008c8f4 planted=0 init=0 bytes=2097152 entry=0x80010b4c sp=0x80010a5c "
            "stores=87677 store=0x80010b48 last=0x80010a7e scratch=1 back=15346 bug=0 "
            "gpu_data=17973 gpu_ctrl=12 timer_reads=0 timer=0x0000000a chcr=0x00000401 "
            "madr=0x800ca914 bcr=0x00000000 header=0x00105ff4 dicr=0x08000000 otc_madr=0x800ccd14 "
            "otc_bcr=0x00000900 otc_chcr=0x10000002 otc_start=0x11000002 otc_cleared=1 otc_ram=4608 "
            "busy_reads=0 mask_read=0x00000000 mask_write=0x00000000 mask=0x00000000 mask_reads=12 "
            "mask_stores=12 reload_seen=1 reload=0x80139f54 after=0x80024984 reached=1 "
            "cb_slot=0x800b7518 cb=0x8007cc18 "
            "addrs=0x800216e0,0x8008c46c,0x8007abf8,0x8007acb0,0x8008c7bc,0x8008bfcc,"
            "0x8007b128,0x8007e130,0x8008c4dc,0x8007afa0,0x8008b87c,0x8008b98c,0x8008c43c,"
            "0x8006444c,0x8007f3c8,0x8007e198,0x8007e1a8,0x8006f19c,0x8007c2a8,0x8007c2c4,"
            "0x800644d4,0x800644f0,0x80064518,0x8006f598,0x8006f5a0,0x8006f4e8,0x8006f4f0,"
            "0x8006f4f8,0x8006f528,0x8006f530,0x8006f538,0x8006f508,0x8006f510,0x8006f518,"
            "0x8006f568,0x8006f558,0x8006f500,0x8006f540,0x8006f520,0x8006f580,0x8006f560,"
            "0x8006f578,0x8006f570,0x8006f548,0x8006f550,0x8006f5b8,0x800644e4,0x80064500,"
            "0x8007c2b8,0x8007af74,0x8008c2cc,0x8008ac7c,0x8007c35c,0x80035f68,0x80024984,"
            "0x8007c17c,0x800865c8,0x800889c0,0x80088afc,0x8008549c,0x8007d40c,0x8007d234,"
            "0x8007cc18,0x80022c1c,0x8006ed3c,0x8007a750,0x80077878,0x8007ea1c,0x8007f0b8,"
            "0x8006eeb8,0x80076164,0x8008abbc,0x80086df8,0x8008824c,0x80086230,0x8007f598,"
            "0x8008aafc,0x80086c2c,0x8008760c,0x8008789c,0x80087934,0x800879cc,0x8008787c,"
            "0x800879e8,0x80088360,0x80085848,0x800882c4,0x8007c19c,0x8007c11c,0x800864d0,"
            "0x80086bbc,0x8008572c,0x80086148,0x80088610,0x8007c00c,0x80022dc0,0x8007c03c,"
            "0x80086ab4,0x80087a80,0x8007c25c,0x800644a8,0x80064d6c,0x80094fe0,0x80097c04,"
            "0x8006471c,0x800645a8,0x80057794,0x8003291c,0x80034050,0x8004232c,0x80012318,"
            "0x8006eaac,0x800163d8,0x8008c1ec,0x8008ae1c,0x8008aeec,0x8001f5c4,0x8007a3fc,"
            "0x80079124,0x80043d18,0x8008d85c,0x8008b53c,0x8008b5b8,0x80043cdc,0x80043574,"
            "0x80011da0,0x80011cd4,0x8004a1b8,0x8008d44c,0x8008c23c,0x80044220,0x80030fc8,"
            "0x8007f920,0x8008b78c,0x8008b6cc,0x8004391c,0x80044608,0x80018aec,0x80030680,"
            "0x800421ac,0x8002f008,0x80027010,0x8008c650,0x8008b66c,0x8004a06c,0x8003107c,"
            "0x800272a4,0x80031354,0x800304fc,0x8001312c,0x80018c28,0x80031fd8,0x8007fdcc,"
            "0x8001f42c,0x80032be4,0x800228d4,0x800799f8,0x8002b6e0,0x80037f10,0x8002b4a0,"
            "0x80079e1c,0x80078db4,0x80073df8,0x80073d8c,0x800793d4,0x80079510,0x80078d70,"
            "0x80073d54,0x80078ddc,0x8007a250,0x8007a2b0,0x80030678,0x80042324,0x8002f5f8,"
            "0x800430a8,0x80030a3c,0x8004b68c,0x8002c520,0x8004626c,0x80065294,0x8005e380,"
            "0x80029050,0x80061950,0x80029864,0x800285d0,0x80060b7c,0x80061ec4,0x8008c4bc,"
            "0x80071f54,0x80076020,0x8007630c,0x80057848,0x80018b7c,0x8008c77c,0x8008bc3c,"
            "0x8008bd7c,0x8004ef40,0x8008acac,0x8008ad7c,0x8004f2d4,0x8008c29c,0x80072000,"
            "0x80030608,0x800278ec,0x8007b150,0x8006eba4,0x8006ebb0,0x800274fc,0x80026934,"
            "0x8006eb60,0x8004285c,0x80026918,0x80011500,0x800115a0,0x8008baec,0x8008bb90,"
            "0x80066b7c,0x80066bdc,0x80066b84,0x8008c74c,0x80035e8c,0x80034464,0x80032bec,"
            "0x80071500,0x8007100c,0x8007103c,0x8007106c,0x800710cc,0x800710dc,0x800710ec,"
            "0x80071624,0x8007109c,0x800710fc,0x80071294,0x8007110c,0x80071134,0x8007115c,"
            "0x80071184,0x80020364 fixture=ram",
            text,
        )
        self.assertIn("fixture=ram", text)
        boundaries = (ROOT / "build" / "recomp-pilot" / "boundaries.txt").read_text(encoding="utf-8")
        self.assertIn(
            "enter addr=0x8008c46c depth=5 n=20 a0=0x80010b0c a1=0x00000250 "
            "a2=0x00000250 a3=0x00000136 sp=0x80010a0c ra=0x80027ae0",
            boundaries.splitlines(),
        )
        self.assertIn(
            "enter addr=0x8007abf8 depth=5 n=45 a0=0x80010a3c a1=0x00001000 "
            "a2=0x00000a00 a3=0x00001000 sp=0x80010a0c ra=0x8002793c",
            boundaries.splitlines(),
        )
        self.assertIn("0x8007f3c8", text)
        self.assertFalse(any(line == "0x80022388 0x01010d00 outside" for line in lines))
        self.assertFalse(any(line == "0x800854bc 0x1f801814 outside" for line in lines))
        self.assertFalse(any(line == "0x80088a38 0x1f8010a8 lw" for line in lines))
        self.assertFalse(any(line == "0x800854c0 0x1f801110 lw" for line in lines))
        self.assertFalse(any(line == "0x8006eaf0 0x4b98003d cop" for line in lines))
        self.assertFalse(any(line == "0x8006eb28 0x4ba8003e cop" for line in lines))
        self.assertFalse(any(line == "0x8008b7cc 0x4b78000c cop" for line in lines))
        self.assertFalse(any(line == "0x8008b6dc 0x4aa00428 cop" for line in lines))
        self.assertFalse(any(line == "0x80042204 0x8013a0f3 lwl" for line in lines))
        self.assertFalse(any(line == "0x8004f3ec 0x7ffafdb0 outside" for line in lines))
        self.assertFalse(any(line == "0x8007d45c 0x8007d45c same-sample" for line in lines))
        self.assertNotIn("0x80072060 0x80072060 add", lines)
        self.assertNotIn("0x80072884 0x4a280030 cop", lines)
        self.assertIn("0x8008c8f4 0x8008c8f4 step-limit", lines)
        self.assertFalse(any(line == "0x8001f6a8 0x8001f6a8 div" for line in lines))
        self.assertFalse(any(line == "0x80087ab8 0x1f8010e8 sw" for line in lines))
        self.assertFalse(any(line == "0x80087a9c 0x1f8010f0 lw" for line in lines))
        self.assertFalse(any(line == "0x8007d460 0x8007d460 step-limit" for line in lines))
        self.assertFalse(any(line == "0x8006ed44 0x00000000 mfc0" for line in lines))
        self.assertFalse(any(line == "0x80085854 0x1f801074 lhu" for line in lines))
        self.assertFalse(any(line == "0x800882e4 0x1f8010a0 sw" for line in lines))
        image = newest("image-*/image.cpp").read_text(encoding="utf-8")
        self.assertIn("case 0x8007c2a8u:", image)
        self.assertIn("case 0x8007c2c4u:", image)
        self.assertIn("case 0x80035f68u:", image)
        self.assertIn("case 0x8007d234u:", image)
        self.assertIn("case 0x8007cc18u:", image)
        self.assertIn("case 0x800882c4u:", image)
        self.assertIn("case 0x8007c19cu:", image)
        self.assertIn("case 0x8007c11cu:", image)
        self.assertIn("case 0x80086bbcu:", image)
        self.assertIn("case 0x80087a80u:", image)
        self.assertIn("case 0x8006eaacu:", image)
        self.assertIn("case 0x8008b78cu:", image)
        self.assertIn("case 0x8008b6ccu:", image)
        self.assertIn("case 0x8004391cu:", image)
        self.assertIn("case 0x80044608u:", image)
        self.assertIn("case 0x80018aecu:", image)
        self.assertIn("case 0x80030680u:", image)
        self.assertIn("case 0x800421acu:", image)
        self.assertIn("case 0x80073df8u:", image)
        self.assertNotIn("case 0x80073e08u:", image)
        for addr in (
            0x8002F008, 0x80027010, 0x8008C650, 0x8008B66C, 0x8004A06C, 0x8003107C,
            0x800272A4, 0x80031354, 0x800304FC, 0x8001312C, 0x80018C28, 0x80031FD8,
            0x8001F42C, 0x80032BE4, 0x800228D4, 0x800799F8, 0x8002B6E0, 0x80037F10,
            0x8002B4A0, 0x80079E1C, 0x80078DB4, 0x80073DF8, 0x800793D4, 0x80079510,
            0x80078D70, 0x80078DDC, 0x8007A250, 0x8007A2B0, 0x80030678, 0x8002F5F8,
            0x8004626C, 0x80065294, 0x8005E380, 0x80029050, 0x80061950, 0x80029864,
            0x800285D0, 0x80060B7C, 0x80061EC4, 0x8008C4BC, 0x80071F54, 0x80076020,
            0x8007630C, 0x80057848, 0x80018B7C, 0x8008C77C, 0x8008BC3C, 0x8008BD7C,
            0x8004EF40, 0x8004F2D4, 0x8008C29C, 0x80072000,
        ):
            self.assertIn(f"case 0x{addr:08x}u:", image)
        self.assertNotIn("case 0x8007fdccu:", image)
        self.assertNotIn("case 0x80088b30u:", image)
        self.assertNotIn("ov_8007c2a8", image)
        self.assertNotIn("ov_8007c2c4", image)
        self.assertNotIn("ov_8007d234", image)
        self.assertNotIn("ov_8007cc18", image)
        added = newest("image-*/F_80072000.cpp").read_text(encoding="utf-8")
        self.assertIn("am3d_add(c, 17, c->r[2], c->r[16]);", added)
        self.assertFalse(any(line == "0x8006f860 0x4ac8041e cop" for line in lines))
        self.assertFalse(any(line == "0x8007f48c 0x1f800000 scratch" for line in lines))
        self.assertFalse(any(line.endswith(" 0x801fff9a fp") for line in lines))
