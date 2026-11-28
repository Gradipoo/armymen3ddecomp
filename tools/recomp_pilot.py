#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Run one translated leaf and compare it with the verified native function.

The generated C is host code. Guest addresses index a byte array. They
are not cast to host pointers. BIOS and a MIPS interpreter are not linked.

    python3 tools/recomp_pilot.py
    python3 tools/recomp_pilot.py --synthetic
"""

from __future__ import annotations

import argparse
import hashlib
import importlib.util
import platform
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
USA_SHA256 = "21a82128237e0da39a7ecbdb2ac85623ca535f94e4f825456699c83dd1ba46a4"
DEFAULT_EXE = ROOT / "build" / "disc" / "SLUS_004.91"
OUT = ROOT / "build" / "recomp-pilot"
LEAF = 0x80030DAC
CALLER = 0x80018C28
OBJECT = 0x80100000
RAM_BYTES = 2 * 1024 * 1024


def load_translator():
    path = Path(__file__).resolve().parent / "recomp_translate.py"
    spec = importlib.util.spec_from_file_location("am3d_recomp_translate", path)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def sha256(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as handle:
        for chunk in iter(lambda: handle.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def sdk_name(addr: int) -> str:
    path = ROOT / "tools" / "sdk_names.txt"
    if not path.is_file():
        return ""
    token = f"0x{addr:08x}"
    for line in path.read_text(encoding="utf-8").splitlines():
        parts = line.split()
        if len(parts) >= 2 and parts[0].lower() == token:
            return parts[1]
    return ""


def lead_size(translator, addr: int) -> int | None:
    for start, size in translator.read_lead_sizes(translator.TSV):
        if start == addr:
            return size
    return None


def make_synthetic(path: Path) -> None:
    words = (0xAC850018, 0xAC86001C, 0x03E00008, 0xAC870020)
    text = struct.pack("<4I", *words)
    blob = bytearray(0x800 + len(text))
    blob[0:8] = b"PS-X EXE"
    struct.pack_into("<IIII", blob, 0x10, 0x80010000, 0, 0x80010000, len(text))
    blob[0x800:] = text
    path.write_bytes(blob)


def cpu_header() -> str:
    return """#ifndef AM3D_RECOMP_PILOT_CPU_H
#define AM3D_RECOMP_PILOT_CPU_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef struct CPU {
  uint32_t r[32];
  uint32_t hi;
  uint32_t lo;
  uint32_t pc;
} CPU;
void am3d_step(CPU *c, uint32_t pc);
void am3d_dispatch(CPU *c, uint32_t addr);
void am3d_bios(CPU *c, uint32_t table);
void am3d_mult(CPU *c, uint32_t rs, uint32_t rt);
void am3d_multu(CPU *c, uint32_t rs, uint32_t rt);
void am3d_div(CPU *c, uint32_t rs, uint32_t rt);
void am3d_divu(CPU *c, uint32_t rs, uint32_t rt);
void am3d_syscall(CPU *c, uint32_t code);
void am3d_break(CPU *c, uint32_t code);
void am3d_cop(CPU *c, uint32_t word);
uint32_t am3d_lb(CPU *c, uint32_t addr);
uint32_t am3d_lbu(CPU *c, uint32_t addr);
uint32_t am3d_lh(CPU *c, uint32_t addr);
uint32_t am3d_lhu(CPU *c, uint32_t addr);
uint32_t am3d_lw(CPU *c, uint32_t addr);
void am3d_lwl(CPU *c, int rt, uint32_t addr);
void am3d_lwr(CPU *c, int rt, uint32_t addr);
void am3d_sb(CPU *c, uint32_t addr, uint32_t value);
void am3d_sh(CPU *c, uint32_t addr, uint32_t value);
void am3d_sw(CPU *c, uint32_t addr, uint32_t value);
void am3d_swl(CPU *c, int rt, uint32_t addr);
void am3d_swr(CPU *c, int rt, uint32_t addr);
uint32_t am3d_mfc0(CPU *c, int rd);
void am3d_mtc0(CPU *c, int rd, uint32_t value);
void am3d_rfe(CPU *c);
#ifdef __cplusplus
}
#endif
#endif
"""


def runtime_cpp(stop_on_dispatch: bool) -> str:
    stop = "1" if stop_on_dispatch else "0"
    return f"""#include "cpu.h"
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <setjmp.h>

enum {{ AM3D_RAM = {RAM_BYTES} }};
static uint8_t ram[AM3D_RAM];
static int failures;
static int steps;
static uint32_t first_dispatch;
static int stop_on_dispatch = {stop};
static jmp_buf stop_jump;
static int have_jump;

static void note_fail(const char *kind, uint32_t addr) {{
  fprintf(stderr, "diagnostic %s 0x%08x\\n", kind, addr);
  failures++;
  if (have_jump) longjmp(stop_jump, 1);
}}

static int phys_of(uint32_t addr, uint32_t size, const char *op) {{
  uint32_t phys = addr & 0x1fffffffu;
  if ((size == 4 && (addr & 3u)) || (size == 2 && (addr & 1u)) || phys > AM3D_RAM - size) {{
    note_fail(op, addr);
    return -1;
  }}
  return (int)phys;
}}

static uint32_t load_bytes(uint32_t addr, uint32_t size, int sign, const char *op) {{
  int off = phys_of(addr, size, op);
  if (off < 0) return 0;
  uint32_t value = 0;
  for (uint32_t i = 0; i < size; i++) value |= (uint32_t)ram[off + i] << (8u * i);
  if (sign && size < 4 && (value & (1u << (size * 8 - 1))))
    value |= 0xffffffffu << (size * 8);
  return value;
}}

static void store_bytes(uint32_t addr, uint32_t size, uint32_t value, const char *op) {{
  int off = phys_of(addr, size, op);
  if (off < 0) return;
  for (uint32_t i = 0; i < size; i++) ram[off + i] = (uint8_t)(value >> (8u * i));
}}

extern "C" void am3d_step(CPU *c, uint32_t pc) {{
  c->pc = pc;
  steps++;
  if (steps > 1000000) note_fail("step-limit", pc);
}}
extern "C" void am3d_dispatch(CPU *c, uint32_t addr) {{
  (void)c;
  if (first_dispatch == 0) first_dispatch = addr;
  note_fail("unresolved", addr);
}}
extern "C" void am3d_bios(CPU *c, uint32_t table) {{ (void)c; note_fail("bios", table); }}
extern "C" void am3d_mult(CPU *c, uint32_t rs, uint32_t rt) {{ (void)rs; (void)rt; note_fail("mult", c->pc); }}
extern "C" void am3d_multu(CPU *c, uint32_t rs, uint32_t rt) {{ (void)rs; (void)rt; note_fail("multu", c->pc); }}
extern "C" void am3d_div(CPU *c, uint32_t rs, uint32_t rt) {{ (void)rs; (void)rt; note_fail("div", c->pc); }}
extern "C" void am3d_divu(CPU *c, uint32_t rs, uint32_t rt) {{ (void)rs; (void)rt; note_fail("divu", c->pc); }}
extern "C" void am3d_syscall(CPU *c, uint32_t code) {{ (void)c; note_fail("syscall", code); }}
extern "C" void am3d_break(CPU *c, uint32_t code) {{ (void)c; note_fail("break", code); }}
extern "C" void am3d_cop(CPU *c, uint32_t word) {{ (void)c; note_fail("cop", word); }}
extern "C" uint32_t am3d_lb(CPU *c, uint32_t addr) {{ (void)c; return load_bytes(addr, 1, 1, "lb"); }}
extern "C" uint32_t am3d_lbu(CPU *c, uint32_t addr) {{ (void)c; return load_bytes(addr, 1, 0, "lbu"); }}
extern "C" uint32_t am3d_lh(CPU *c, uint32_t addr) {{ (void)c; return load_bytes(addr, 2, 1, "lh"); }}
extern "C" uint32_t am3d_lhu(CPU *c, uint32_t addr) {{ (void)c; return load_bytes(addr, 2, 0, "lhu"); }}
extern "C" uint32_t am3d_lw(CPU *c, uint32_t addr) {{ (void)c; return load_bytes(addr, 4, 0, "lw"); }}
extern "C" void am3d_lwl(CPU *c, int rt, uint32_t addr) {{ (void)c; (void)rt; note_fail("lwl", addr); }}
extern "C" void am3d_lwr(CPU *c, int rt, uint32_t addr) {{ (void)c; (void)rt; note_fail("lwr", addr); }}
extern "C" void am3d_sb(CPU *c, uint32_t addr, uint32_t value) {{ (void)c; store_bytes(addr, 1, value, "sb"); }}
extern "C" void am3d_sh(CPU *c, uint32_t addr, uint32_t value) {{ (void)c; store_bytes(addr, 2, value, "sh"); }}
extern "C" void am3d_sw(CPU *c, uint32_t addr, uint32_t value) {{ (void)c; store_bytes(addr, 4, value, "sw"); }}
extern "C" void am3d_swl(CPU *c, int rt, uint32_t addr) {{ (void)c; (void)rt; note_fail("swl", addr); }}
extern "C" void am3d_swr(CPU *c, int rt, uint32_t addr) {{ (void)c; (void)rt; note_fail("swr", addr); }}
extern "C" uint32_t am3d_mfc0(CPU *c, int rd) {{ (void)c; (void)rd; note_fail("mfc0", 0); return 0; }}
extern "C" void am3d_mtc0(CPU *c, int rd, uint32_t value) {{ (void)c; (void)rd; note_fail("mtc0", value); }}
extern "C" void am3d_rfe(CPU *c) {{ (void)c; note_fail("rfe", 0); }}

static uint32_t read32(uint32_t addr) {{
  int off = phys_of(addr, 4, "read");
  if (off < 0) return 0;
  return (uint32_t)ram[off] | ((uint32_t)ram[off + 1] << 8) |
         ((uint32_t)ram[off + 2] << 16) | ((uint32_t)ram[off + 3] << 24);
}}

static int map_exe(const char *path, uint32_t load, uint32_t size) {{
  FILE *file = fopen(path, "rb");
  if (!file) return 1;
  if (fseek(file, 0x800, SEEK_SET) != 0) {{ fclose(file); return 1; }}
  int off = phys_of(load, size, "image");
  if (off < 0) {{ fclose(file); return 1; }}
  size_t got = fread(ram + off, 1, size, file);
  fclose(file);
  return got == size ? 0 : 1;
}}
"""


def leaf_main(fn: str, leaf: int) -> str:
    return f"""
#include "call_80030dac.hpp"

static void run_generated(uint32_t a1, uint32_t a2, uint32_t a3, uint32_t *x, uint32_t *y, uint32_t *z, uint32_t *v0, int *ran) {{
  CPU c;
  memset(&c, 0, sizeof c);
  memset(ram, 0, sizeof ram);
  failures = 0;
  steps = 0;
  c.r[4] = {OBJECT}u;
  c.r[5] = a1;
  c.r[6] = a2;
  c.r[7] = a3;
  c.r[2] = 0xa5a5a5a5u;
  c.r[31] = 0x80000000u;
  {fn}(&c);
  *x = read32({OBJECT}u + 0x18u);
  *y = read32({OBJECT}u + 0x1cu);
  *z = read32({OBJECT}u + 0x20u);
  *v0 = c.r[2];
  *ran = steps;
}}

int main(void) {{
  static const uint32_t cases[][3] = {{
    {{0x3b640u, 0x1f29fu, 0u}},
    {{1u, 2u, 3u}},
  }};
  int failed = 0;
  for (unsigned i = 0; i < sizeof cases / sizeof cases[0]; i++) {{
    uint32_t a1 = cases[i][0], a2 = cases[i][1], a3 = cases[i][2];
    uint32_t gx, gy, gz, v0;
    int ran = 0;
    run_generated(a1, a2, a3, &gx, &gy, &gz, &v0, &ran);
    uint32_t nx = 0, ny = 0, nz = 0;
    am3d::exe::call_80030dac(nx, ny, nz, a1, a2, a3);
    uint32_t side = read32({OBJECT}u + 0x14u) | read32({OBJECT}u + 0x24u);
    printf("case %u generated x=0x%08x y=0x%08x z=0x%08x v0=0x%08x steps=%d\\n",
           i, gx, gy, gz, v0, ran);
    printf("case %u native x=0x%08x y=0x%08x z=0x%08x\\n", i, nx, ny, nz);
    if (gx != a1 || gy != a2 || gz != a3 || gx != nx || gy != ny || gz != nz ||
        v0 != 0xa5a5a5a5u || ran != 4 || side != 0 || failures != 0) {{
      printf("case %u mismatch\\n", i);
      failed = 1;
    }}
  }}
  if (failed) return 1;
  printf("leaf compare pass\\n");
  return 0;
}}
"""


def caller_main(fn: str) -> str:
    return f"""
int main(int argc, char **argv) {{
  if (argc != 5) return 2;
  uint32_t load = (uint32_t)strtoul(argv[2], 0, 0);
  uint32_t size = (uint32_t)strtoul(argv[3], 0, 0);
  uint32_t probe = (uint32_t)strtoul(argv[4], 0, 0);
  memset(ram, 0, sizeof ram);
  if (map_exe(argv[1], load, size) != 0) {{
    fprintf(stderr, "diagnostic image-load 0x%08x\\n", load);
    return 1;
  }}
  CPU c;
  memset(&c, 0, sizeof c);
  c.r[4] = {OBJECT}u;
  c.r[29] = 0x801fff00u;
  c.r[31] = 0x80000000u;
  have_jump = 1;
  int stopped = setjmp(stop_jump);
  if (stopped == 0) {fn}(&c);
  uint32_t run_failures = (uint32_t)failures;
  uint32_t last_pc = c.pc;
  int run_steps = steps;
  first_dispatch = 0;
  failures = 0;
  int probed = setjmp(stop_jump);
  if (probed == 0) am3d_dispatch(&c, probe);
  printf("run last_pc=0x%08x steps=%d failures=%u returned=%d\\n",
         last_pc, run_steps, run_failures, stopped == 0);
  printf("probe dispatch=0x%08x stopped=%d failures=%d\\n",
         first_dispatch, probed != 0, failures);
  if (stopped != 0 || run_failures != 0 || probed == 0 || first_dispatch != probe || failures == 0)
    return 1;
  return 0;
}}
"""


def write_program(directory: Path, name: str, body: str, main_src: str, stop: bool) -> Path:
    directory.mkdir(parents=True, exist_ok=True)
    (directory / "cpu.h").write_text(cpu_header(), encoding="utf-8")
    source = directory / f"{name}.cpp"
    source.write_text(
        runtime_cpp(stop) + "\nextern \"C\" {\n" + body + "\n}\n" + main_src,
        encoding="utf-8",
    )
    return source


def compile_and_run(source: Path, binary: Path, extra: list[str], run_args: list[str]) -> subprocess.CompletedProcess[str]:
    include = ROOT / "components" / "exe"
    native = include / "call_80030dac.cpp"
    cmd = [
        "c++", "-std=c++17", "-Wall", "-Wextra",
        "-Wno-unused-variable", "-Wno-unused-label", "-Wno-unused-but-set-variable",
        "-I", str(source.parent), "-I", str(include),
        "-o", str(binary), str(source), str(native), *extra,
    ]
    built = subprocess.run(cmd, cwd=ROOT, capture_output=True, text=True)
    if built.returncode != 0:
        sys.stderr.write(built.stderr)
        return built
    return subprocess.run([str(binary), *run_args], cwd=ROOT, capture_output=True, text=True)


def count_cop(image, start: int, end: int) -> int:
    count = 0
    for addr in range(start, end, 4):
        op = (image.word(addr) >> 26) & 0x3F
        if op in (0x11, 0x12, 0x31, 0x32, 0x39, 0x3A):
            count += 1
    return count


def header_words(path: Path) -> list[int]:
    data = path.read_bytes()
    return [struct.unpack_from("<I", data, off)[0] for off in range(0x10, 0x40, 4)]


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="Compile and run one recompiled leaf.")
    parser.add_argument("--exe", type=Path, default=DEFAULT_EXE)
    parser.add_argument("--synthetic", action="store_true")
    parser.add_argument("--output-dir", type=Path, default=OUT)
    args = parser.parse_args(argv)
    out = args.output_dir
    if args.synthetic:
        out = out / "synthetic"
    if ROOT / "build" not in out.resolve().parents and out.resolve() != (ROOT / "build"):
        print("error: output dir must be under build/", file=sys.stderr)
        return 1

    translator = load_translator()
    exe = args.exe
    temp_dir = None
    if args.synthetic:
        temp_dir = tempfile.TemporaryDirectory(prefix="am3d-recomp-")
        exe = Path(temp_dir.name) / "synthetic.exe"
        make_synthetic(exe)

    def finish(code: int) -> int:
        if temp_dir is not None:
            temp_dir.cleanup()
        return code

    if not exe.is_file():
        print(f"error: file not found: {exe}", file=sys.stderr)
        return finish(1)
    digest = sha256(exe)
    if args.synthetic:
        print("step1 discovery pass hash=skipped synthetic=1")
    elif digest != USA_SHA256:
        print(f"step1 discovery fail hash={digest}", file=sys.stderr)
        return finish(1)
    else:
        print("step1 discovery pass hash=ok")

    try:
        pc, load, size, text = translator.read_exe(exe)
    except translator.ToolError as exc:
        print(f"error: {exc}", file=sys.stderr)
        return finish(1)
    image = translator.Image(pc, load, text)
    leads = translator.read_lead_sizes(translator.TSV)
    starts = translator.discover(image, [start for start, _size in leads], translator.tsv_bodies(image, leads))
    leaf = 0x80010000 if args.synthetic else LEAF
    leaf_end = leaf + (16 if args.synthetic else (lead_size(translator, leaf) or 16))
    print(
        f"step1 starts={len(starts)} pc=0x{pc:08x} load=0x{load:08x} "
        f"text=0x{size:08x} leaf_start={'yes' if leaf in starts else 'no'}"
    )
    if leaf not in starts or leaf_end - leaf != 16:
        print("step1 discovery fail leaf-range", file=sys.stderr)
        return finish(1)
    if not args.synthetic:
        index = starts.index(leaf)
        if index + 1 >= len(starts) or starts[index + 1] != leaf_end:
            print("step1 discovery fail leaf-neighbor", file=sys.stderr)
            return finish(1)

    body = translator.translate_function(
        image, leaf, leaf_end, set(starts), translator.referenced_insns(image), [], [], [],
    )
    if "am3d_sw(c, (c->r[4] + 32), c->r[7]);" not in body or "return;" not in body.split("am3d_sw(c, (c->r[4] + 32)")[-1]:
        print("step2 translate fail delay-store", file=sys.stderr)
        return finish(1)
    fn = f"F_{leaf:08x}"
    source = write_program(out, "leaf", body, leaf_main(fn, leaf), stop=False)
    binary = out / "leaf_driver"
    ran = compile_and_run(source, binary, [], [])
    sys.stdout.write(ran.stdout)
    if ran.stderr:
        sys.stderr.write(ran.stderr)
    if ran.returncode != 0 or "leaf compare pass" not in ran.stdout:
        print("step3 execute fail" if ran.returncode != 0 else "step4 compare fail")
        return finish(1)
    host = f"{platform.system()} {platform.machine()}"
    print(f"step2 translate pass address=0x{leaf:08x} size=16")
    print(f"step3 execute pass host={host} compiler=c++")
    print("step4 compare pass stores=a1,a2,a3")
    print("step5 native pass call_80030dac match=yes swap=direct-compare")

    if args.synthetic:
        print("step6 caller skip synthetic=1")
        print(f"host {host}")
        return finish(0)

    caller_size = lead_size(translator, CALLER)
    if caller_size is None or CALLER not in starts:
        print("step6 caller fail missing-lead", file=sys.stderr)
        return finish(1)
    caller_end = CALLER + caller_size
    indirect: list[tuple[int, str]] = []
    unnamed: list[tuple[int, str]] = []
    caller_body = translator.translate_function(
        image, CALLER, caller_end, set(starts), translator.referenced_insns(image),
        indirect, [], unnamed,
    )
    first_jal = None
    for addr in range(CALLER, caller_end, 4):
        word = image.word(addr)
        if ((word >> 26) & 0x3F) == 0x03:
            first_jal = (addr, translator.jump_target(addr, word))
            break
    static = unnamed[0] if unnamed else None
    if first_jal is None or static is None:
        print("step6 caller fail missing-site", file=sys.stderr)
        return finish(1)
    caller_source = write_program(out, "caller", caller_body, caller_main(f"F_{CALLER:08x}"), stop=True)
    caller_bin = out / "caller_driver"
    caller_run = compile_and_run(
        caller_source, caller_bin, [],
        [str(exe), f"0x{load:08x}", f"0x{size:08x}", f"0x{first_jal[1]:08x}"],
    )
    sys.stdout.write(caller_run.stdout)
    if caller_run.stderr:
        sys.stderr.write(caller_run.stderr)
    fields = {}
    for line in caller_run.stdout.splitlines():
        if line.startswith("run ") or line.startswith("probe "):
            kind, rest = line.split(" ", 1)
            fields[kind] = dict(part.split("=", 1) for part in rest.split())
    run_fields = fields.get("run", {})
    probe_fields = fields.get("probe", {})
    probe_ok = (
        caller_run.returncode == 0
        and run_fields.get("returned") == "1"
        and run_fields.get("failures") == "0"
        and probe_fields.get("stopped") == "1"
        and probe_fields.get("dispatch") == f"0x{first_jal[1]:08x}"
    )
    if not probe_ok:
        print("step6 caller fail")
        return finish(1)
    name = sdk_name(first_jal[1]) or "unnamed"
    print(
        f"step6 caller pass last_pc={run_fields.get('last_pc', '0x0')} "
        f"first_call=0x{first_jal[0]:08x} target=0x{first_jal[1]:08x} name={name} "
        f"static_unnamed=0x{static[0]:08x} kind={static[1]} probe=diagnostic"
    )
    print(f"caller_cop={count_cop(image, CALLER, caller_end)} leaf_cop={count_cop(image, leaf, leaf_end)}")
    words = header_words(exe)
    print(
        "exe_header "
        + " ".join(f"0x{off:02x}=0x{word:08x}" for off, word in zip(range(0x10, 0x40, 4), words))
    )
    print(f"host {host}")
    return finish(0)


if __name__ == "__main__":
    sys.exit(main())
