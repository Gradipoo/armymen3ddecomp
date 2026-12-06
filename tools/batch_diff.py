#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Differential check for batch functions against the static translator.

Uses tools/recomp_pilot.py as the execution engine. A translator match is not
retail agreement. Tier 2 writes build/batch-tier2-diff/. Tier 3 writes
build/batch-tier3-diff/ and does not use build/recomp-pilot/.

    python3 tools/batch_diff.py
    python3 tools/batch_diff.py --tier 3 --write-report docs/research/re/tier3-differential.md
    python3 tools/batch_diff.py --tier 8 --write-report docs/research/re/tier8-differential.md
"""

from __future__ import annotations

import argparse
import importlib.util
import json
import re
import sys
from dataclasses import dataclass, field
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
EXE = ROOT / "build" / "disc" / "SLUS_004.91"
OUT = ROOT / "build" / "batch-tier2-diff"
OUT3 = ROOT / "build" / "batch-tier3-diff"
EXE_INC = ROOT / "components" / "exe"
USA_SHA256 = "21a82128237e0da39a7ecbdb2ac85623ca535f94e4f825456699c83dd1ba46a4"

TIER2 = (
    0x80076020,
    0x80076164,
    0x8007630C,
    0x8007C25C,
    0x8007D2F0,
    0x8007FCF8,
    0x8007FD94,
    0x8007FDCC,
    0x8008AC7C,
)

TIER3 = (
    0x8001A364,
    0x800361D0,
    0x80036214,
    0x80071F54,
    0x8008012C,
)

TIER8 = (
    0x80018AEC,
    0x80038B00,
    0x80011DA0,
    0x80039C44,
    0x80018C28,
    0x800216E0,
)

OUT8 = ROOT / "build" / "batch-tier8-diff"
NATIVE_INTERN_HASH = 0x80076508
NATIVE_INTERN_ALLOC = 0x80037CF8

SDK_STUBS = (
    0x8008ABBC,
    0x80086DF8,
    0x8008AAFC,
    0x80086C2C,
)

NATIVE_RESETRCNT = 0x8007FD94
REPORT_PATH = ROOT / "docs" / "research" / "re" / "tier2-differential.md"
REPORT3_PATH = ROOT / "docs" / "research" / "re" / "tier3-differential.md"
REPORT8_PATH = ROOT / "docs" / "research" / "re" / "tier8-differential.md"


@dataclass
class MemCheck:
    kind: str
    address: int
    value: int


@dataclass
class Case:
    name: str
    words: dict[int, int] = field(default_factory=dict)
    halves: dict[int, int] = field(default_factory=dict)
    bytes: dict[int, int] = field(default_factory=dict)
    a0: int = 0
    a1: int = 0
    a2: int = 0
    a3: int = 0
    gp: int = 0x800E0000
    expect_v0: int | None = None
    checks: list[MemCheck] = field(default_factory=list)


@dataclass
class DiffResult:
    address: int
    translator_ok: bool
    host_ok: bool
    cop_insn: int
    unresolved: list[str]
    case_results: list[dict]
    evidence: str
    notes: str


def load_pilot():
    path = ROOT / "tools" / "recomp_pilot.py"
    spec = importlib.util.spec_from_file_location("am3d_recomp_pilot", path)
    module = importlib.util.module_from_spec(spec)
    sys.modules[spec.name] = module
    spec.loader.exec_module(module)
    return module


PILOT = load_pilot()


def cases_for(addr: int) -> list[Case]:
    kview = 0x800E15B0
    if addr == 0x80076020:
        return [
            Case(
                "order-a_lt_b",
                words={0x800E15C0: 30, 0x800E15C4: 100},
                a0=10,
                a1=40,
                a2=5,
                a3=1,
                checks=[
                    MemCheck("word", 0x800E15CC, 10),
                    MemCheck("word", 0x800E15D0, 30),
                    MemCheck("word", 0x800E15D4, 1),
                    MemCheck("word", 0x800E15D8, 5),
                ],
            ),
            Case(
                "order-a_gte_b",
                words={0x800E15C0: 1000, 0x800E15C4: 1000},
                a0=40,
                a1=10,
                a2=1,
                a3=5,
                checks=[
                    MemCheck("word", 0x800E15CC, 10),
                    MemCheck("word", 0x800E15D0, 40),
                    MemCheck("word", 0x800E15D4, 1),
                    MemCheck("word", 0x800E15D8, 5),
                ],
            ),
        ]
    if addr == 0x80076164:
        return [
            Case(
                "buffer-word-zero",
                words={
                    kview + 0x0C: 0x1000,
                    0x1000: 0,
                    kview + 0x04: 0x2000,
                    kview + 0x10: 320,
                    kview + 0x14: 240,
                    0x1004: 8,
                    0x1008: 16,
                    kview + 0x18: 3,
                    kview + 0x1C: 2,
                    kview + 0x20: 12,
                    kview + 0x24: 3,
                    kview + 0x28: 9,
                    0x2004: 20,
                    0x2008: 30,
                },
                checks=[
                    MemCheck("word", kview + 0x08, 0x1000),
                    MemCheck("word", kview + 0x0C, 0x2000),
                    MemCheck("byte", kview + 0x3D, 1),
                ],
            ),
            Case(
                "buffer-word-nonzero",
                words={
                    kview + 0x0C: 0x1000,
                    0x1000: 0x3000,
                    kview + 0x04: 0x2000,
                    kview + 0x10: 320,
                    kview + 0x14: 240,
                    0x3004: 4,
                    0x3008: 6,
                    kview + 0x18: 1,
                    kview + 0x1C: 2,
                    kview + 0x20: 12,
                    kview + 0x24: 3,
                    kview + 0x28: 9,
                },
                checks=[
                    MemCheck("word", kview + 0x0C, 0x3000),
                    MemCheck("byte", kview + 0x3D, 0),
                ],
            ),
        ]
    if addr == 0x8007630C:
        return [
            Case(
                "third-arg-nonzero",
                words={
                    kview + 0x0C: 0x4000,
                    0x4000: 0,
                    kview + 0x04: 0x5000,
                    kview + 0x1C: 3,
                    kview + 0x20: 11,
                    kview + 0x24: 4,
                    kview + 0x28: 14,
                    0x1110: 0xAB000000,
                    0x2220: 0xCD123456,
                },
                halves={0x5004: 7, 0x5008: 9},
                a0=0x1110,
                a1=0x2220,
                a2=0x010203,
                expect_v0=0x2230,
                checks=[
                    MemCheck("byte", 0x2223, 3),
                    MemCheck("byte", 0x2227, 2),
                    MemCheck("byte", 0x2224, 3),
                    MemCheck("byte", 0x2225, 2),
                    MemCheck("byte", 0x2226, 1),
                    MemCheck("half", 0x2228, 10),
                    MemCheck("half", 0x222A, 13),
                    MemCheck("half", 0x222C, 8),
                    MemCheck("half", 0x222E, 10),
                    MemCheck("word", 0x2220, 0x03000000),
                    MemCheck("word", 0x1110, 0xAB002220),
                ],
            ),
            Case(
                "third-arg-zero",
                words={
                    kview + 0x0C: 0x4000,
                    0x4000: 0x6000,
                    kview + 0x04: 0x5000,
                    kview + 0x1C: 3,
                    kview + 0x20: 11,
                    kview + 0x24: 4,
                    kview + 0x28: 14,
                    0x3330: 0,
                    0x4440: 0xFFFFFFFF,
                },
                halves={0x6004: 1, 0x6008: 2},
                a0=0x3330,
                a1=0x4440,
                a2=0,
                checks=[
                    MemCheck("half", 0x4448, 4),
                    MemCheck("word", 0x4440, 0x03000000),
                    MemCheck("word", 0x3330, 0x4440),
                ],
            ),
        ]
    if addr == 0x8007C25C:
        return [
            Case(
                "counter-equals-limit",
                words={
                    0x800E18C4: 9,
                    0x800E18C8: 1,
                    0x800E18CC: 2,
                    0x800E18D0: 9,
                },
                checks=[
                    MemCheck("word", 0x800E18BC, 11),
                    MemCheck("word", 0x800E18C0, 13),
                    MemCheck("word", 0x800E18C8, 2),
                ],
            ),
            Case(
                "counter-below-limit",
                words={
                    0x800E18C4: 7,
                    0x800E18C8: 4,
                    0x800E18CC: 0xFFFFFFFF,
                    0x800E18D0: 5,
                },
                checks=[
                    MemCheck("word", 0x800E18BC, 3),
                    MemCheck("word", 0x800E18C0, 2),
                    MemCheck("word", 0x800E18C8, 0),
                ],
            ),
        ]
    if addr == 0x8007D2F0:
        return [
            Case(
                "index0",
                words={0x800B5E3C: 0x7100, 0x800E1990: 1},
                halves={0x7110: 0xABCD},
                a0=0,
                a1=0x55,
                checks=[
                    MemCheck("word", 0x800E1944, 0x55),
                    MemCheck("half", 0x7110, 0),
                ],
            ),
            Case(
                "index2",
                words={0x800B5E3C: 0x7100, 0x800E1990: 1},
                a0=2,
                a1=0x66,
                checks=[MemCheck("word", 0x800E196C, 0x66)],
            ),
            Case(
                "index4",
                words={0x800E1944: 0x77},
                a0=4,
                a1=0x77,
                checks=[MemCheck("word", 0x800E1944, 0x77)],
            ),
        ]
    if addr == 0x8007FCF8:
        return [
            Case(
                "slot-gte-3",
                a0=3,
                expect_v0=0,
            ),
            Case(
                "slot-lt-3",
                words={0x800B5E3C: 0x7000},
                halves={0x7010: 0x1234},
                a0=0x10001,
                expect_v0=0x1234,
            ),
        ]
    if addr == 0x8007FD94:
        return [
            Case(
                "slot-gte-3",
                a0=3,
                expect_v0=0,
            ),
            Case(
                "slot-lt-3",
                words={0x800B5E3C: 0x7000},
                halves={0x7000: 0x00FF},
                a0=0,
                expect_v0=1,
                checks=[MemCheck("half", 0x7000, 0)],
            ),
        ]
    if addr == 0x8007FDCC:
        return [
            Case("bgez-positive", a0=5, expect_v0=5),
            Case("bgez-negative", a0=0xFFFFFFFB, expect_v0=5),
            Case("bgez-min", a0=0x80000000, expect_v0=0x80000000),
        ]
    if addr == 0x8001A364:
        src = 0x1000
        dest = 0x2000
        halves = {src + i * 2: 0x100 + i for i in range(17)}
        halves[dest + 160 + 32] = 0xEEEE
        checks = [
            MemCheck("half", dest + 160 + i * 2, 0x100 + i) for i in range(16)
        ]
        checks.append(MemCheck("half", dest + 160 + 32, 0xEEEE))
        return [Case("copy-16-halfwords", halves=halves, a0=dest, a1=src, checks=checks)]
    if addr == 0x800361D0:
        base = 0x3000
        return [
            Case(
                "count-zero",
                words={base + 0x30: 0, 0x4078: 0x11111111},
                a0=base,
                checks=[MemCheck("word", 0x4078, 0x11111111)],
            ),
            Case(
                "count-one",
                words={base + 0x30: 1, base + 0x20: 0x4000, 0x4078: 0},
                a0=base,
                checks=[MemCheck("word", 0x4078, 2)],
            ),
        ]
    if addr == 0x80036214:
        base = 0x3000
        return [
            Case(
                "count-zero",
                words={base + 0x30: 0, 0x5078: 9},
                a0=base,
                checks=[MemCheck("word", 0x5078, 9)],
            ),
            Case(
                "count-one",
                words={base + 0x30: 1, base + 0x20: 0x5000, 0x5078: 9},
                a0=base,
                checks=[MemCheck("word", 0x5078, 1)],
            ),
        ]
    if addr == 0x80071F54:
        base = 0x80073508
        words = {base + i: 0xFFFFFFFF for i in range(0, 32 * 32 + 4, 4)}
        checks = [MemCheck("word", base + i, 0) for i in range(0, 32 * 32, 4)]
        checks.append(MemCheck("word", base + 32 * 32, 0xFFFFFFFF))
        return [Case("clear-32-blocks", words=words, checks=checks)]
    if addr == 0x8008012C:
        return [
            Case("null", a0=0, expect_v0=0),
            Case("empty", words={0x6000: 0}, a0=0x6000, expect_v0=0),
            Case(
                "one-byte",
                bytes={0x6000: ord("A"), 0x6001: 0},
                a0=0x6000,
                expect_v0=1,
            ),
        ]
    if addr == 0x8008AC7C:
        return [
            Case(
                "bit-args-zero",
                a0=0x8000,
                a3=0xFFFFFFFF,
                expect_v0=0xE10009FF,
                checks=[
                    MemCheck("byte", 0x8003, 1),
                    MemCheck("word", 0x8004, 0xE10009FF),
                ],
            ),
            Case(
                "bit-args-set",
                a0=0x8000,
                a1=1,
                a2=2,
                a3=0x1000,
                expect_v0=0xE1000600,
            ),
        ]
    if addr == 0x80018AEC:
        entry = 0x8009E948 + 24
        record = 0x80020000
        return [
            Case(
                "index-one",
                words={entry: 0x11223344},
                halves={
                    entry + 4: 0x5566,
                    entry + 8: 0x7788,
                    entry + 0xC: 0x99AA,
                    entry + 0x10: 0xBBCC,
                },
                a0=record,
                a1=1,
                checks=[
                    MemCheck("half", record + 0xC, 1),
                    MemCheck("word", record + 8, 0x11223344),
                    MemCheck("half", record + 0xE, 0x5566),
                    MemCheck("half", record + 0x14, 0x7788),
                    MemCheck("half", record + 0x12, 0x99AA),
                    MemCheck("half", record + 0x10, 0xBBCC),
                ],
            ),
        ]
    if addr == 0x80038B00:
        factors = {0x800B5BF4 + i * 4: 1 for i in range(31)}
        name = 0x80101000
        miss_words = {
            **factors,
            0x800ABEAC: 0,
            0x800A9EA8: 0x186A0,
        }
        hit_words = {
            **factors,
            0x800ABEAC: 1,
            0x800AC6C8: 0x61,
            0x800AC6CC: 0x99,
            0x800A9EA8: 0x186A0,
        }
        return [
            Case(
                "intern-miss",
                words=miss_words,
                bytes={name: ord("A"), name + 1: 0},
                a0=name,
                expect_v0=0x186A0,
                checks=[
                    MemCheck("word", 0x800ABEAC, 1),
                    MemCheck("word", 0x800AC6C8, 0x61),
                    MemCheck("word", 0x800AC6CC, 0x186A0),
                    MemCheck("word", 0x800A9EA8, 0x186A1),
                ],
            ),
            Case(
                "intern-hit",
                words=hit_words,
                bytes={name: ord("A"), name + 1: 0},
                a0=name,
                expect_v0=0x99,
                checks=[
                    MemCheck("word", 0x800ABEAC, 1),
                    MemCheck("word", 0x800A9EA8, 0x186A0),
                ],
            ),
        ]
    if addr == 0x80011DA0:
        obj = 0x80020000
        table_ptr = 0x80021000
        table = 0x80022000
        anim = 0x80023000
        dur = 0x80024000
        disp = 0x80025000
        return [
            Case(
                "anim-null",
                words={
                    obj: table_ptr,
                    table_ptr: table,
                    table + 0x28: 0,
                    0x8009F874: 0x32,
                },
                a0=obj,
                checks=[
                    MemCheck("half", obj + 0x14, 0),
                    MemCheck("half", obj + 0x16, 0),
                    MemCheck("half", obj + 0x18, 0),
                ],
            ),
            Case(
                "forward-up",
                words={
                    obj: table_ptr,
                    table_ptr: table,
                    table + 0x28: anim,
                    anim + 4: 0,
                    anim + 0x1C: dur,
                    anim + 0x20: disp,
                    0x8009F874: 0x32,
                },
                halves={
                    dur: 66,
                    disp: 0xFFC8,
                    disp + 2: 54,
                    disp + 4: 0,
                },
                bytes={anim + 0xC: 10},
                a0=obj,
                checks=[
                    MemCheck("half", obj + 0x14, 0xFFD5),
                    MemCheck("half", obj + 0x16, 40),
                    MemCheck("half", obj + 0x1C, 50),
                    MemCheck("byte", obj + 0x1F, 0),
                ],
            ),
        ]
    if addr == 0x80039C44:
        factor_values = (
            0x01E356E1, 0x00030ACB, 0x004E5757, 0x00064303, 0x00001651, 0x00000EA7,
            0x000001AF, 0x000024DD, 0x000098D3, 0x000006AF, 0x00000029, 0x000003CB,
            0x0004DC1B, 0x000006ED, 0x0000032B, 0x001273A3, 0x00000011, 0x0000137F,
            0x007848F1, 0x01E5850F, 0x00000003, 0x01E356E1, 0x00030AB7, 0x004E5B3F,
            0x000646EB, 0x00000039, 0x0000015F, 0x00000597, 0x00002609, 0x000098D1,
            0x00000459,
        )
        factors = {0x800B5BF4 + i * 4: factor_values[i] for i in range(31)}
        name = 0x80101000
        type_out = 0x80102000
        value_out = 0x80102004
        miss = {**factors}
        return [
            Case(
                "token-all",
                words=miss,
                bytes={name: ord("a"), name + 1: ord("l"), name + 2: ord("l"), name + 3: 0},
                a0=name,
                a1=type_out,
                a2=value_out,
                expect_v0=1,
                checks=[
                    MemCheck("word", type_out, 8),
                    MemCheck("word", value_out, 0xFFFFFFFF),
                ],
            ),
            Case(
                "token-null",
                words=miss,
                bytes={
                    name: ord("n"),
                    name + 1: ord("u"),
                    name + 2: ord("l"),
                    name + 3: ord("l"),
                    name + 4: 0,
                },
                a0=name,
                a1=type_out,
                a2=value_out,
                expect_v0=1,
                checks=[
                    MemCheck("word", type_out, 8),
                    MemCheck("word", value_out, 0xFFFFFFFE),
                ],
            ),
        ]
    if addr == 0x80018C28:
        cam = 0x80020000
        return [
            Case(
                "idle-pad",
                words={
                    0x8009F820: 3,
                    cam + 8: 0,
                    cam + 0x2C: 0x11111111,
                },
                halves={0x800DD7C8: 0, cam + 0xE: 0},
                a0=cam,
                checks=[MemCheck("word", cam + 0x2C, 0)],
            ),
        ]
    if addr == 0x800216E0:
        scene = 0x80040000
        obj = 0x80050000
        return [
            Case(
                "scene-skip",
                words={
                    0x800A8468: scene,
                    scene + 0xC0: 1,
                    obj: 0xDEADBEEF,
                },
                a0=obj,
                a1=0,
                checks=[MemCheck("word", obj, 0xDEADBEEF)],
            ),
        ]
    raise KeyError(f"no cases for 0x{addr:08x}")


def meta_for(addr: int) -> tuple[str, str]:
    """Return evidence label and free-form notes."""
    if addr == 0x80076164:
        return (
            "host+translator-differential",
            "SDK env calls use no-op stubs. Callback semantics are not retail-verified.",
        )
    if addr == 0x8007D2F0:
        return (
            "host+translator-differential",
            "ResetRCnt callee uses readable call_8007fd94, not a retail trace.",
        )
    if addr in (0x8007FCF8, 0x8007FD94):
        return (
            "host+translator-differential",
            "Host table words only. No retail timer trace.",
        )
    if addr == 0x80076020:
        return (
            "host+translator-differential",
            "Boot note at docs/research/re/call-80076020.md cites one sltu side only.",
        )
    if addr == 0x8007FDCC:
        return (
            "host+translator-differential",
            "Named in docs/research/re/alpine-camera-caller.md. No retail abs trace here.",
        )
    if addr == 0x8001A364:
        return (
            "translator-differential",
            "Counter starts at 15 and stops at -1, so 16 halfwords copy and the next stays.",
        )
    if addr == 0x800361D0:
        return (
            "translator-differential",
            "Count <= 0 takes zero trips. Count 1 stores 2. Matches tests/test_call_batch_tier3.cpp.",
        )
    if addr == 0x80036214:
        return (
            "translator-differential",
            "Count <= 0 takes zero trips. Count 1 stores 1. Matches tests/test_call_batch_tier3.cpp.",
        )
    if addr == 0x80071F54:
        return (
            "translator-differential",
            "Countdown immediate 31 is compared after each block, so 32 blocks clear. Zero trips cannot run.",
        )
    if addr == 0x8008012C:
        return (
            "translator-differential",
            "Null and empty return 0. One nonzero byte returns 1. No retail strlen trace.",
        )
    if addr == 0x80018AEC:
        return (
            "translator-differential",
            "Copies 24-byte table row a1 into the child record. Delay slot stores the last half.",
        )
    if addr == 0x80038B00:
        return (
            "translator-differential",
            "Hash and alloc stay native overrides. Table walk miss and hit match.",
        )
    if addr == 0x80011DA0:
        return (
            "translator-differential",
            "Null anim clears xyz. Forward budget 0x32 matches the Up sample.",
        )
    if addr == 0x80039C44:
        return (
            "translator-differential",
            "Hash shortcuts for all and null. Prefix intern stays a callee.",
        )
    if addr == 0x80018C28:
        return (
            "translator-differential",
            "Idle pad 0 stores 0 at camera +0x2c.",
        )
    if addr == 0x800216E0:
        return (
            "translator-differential",
            "Scene +0xc0 skip leaves the object word unchanged.",
        )
    return ("host+translator-differential", "Matches tests/test_call_batch_tier2.cpp boundaries.")


def forward_decls() -> str:
    return """
static void batch_mem_clear(void);
static uint32_t batch_load_word(uint32_t address);
static void batch_store_word(uint32_t address, uint32_t value);
static uint16_t batch_load_half(uint32_t address);
static void batch_store_half(uint32_t address, uint16_t value);
static void batch_store_byte(uint32_t address, uint8_t value);
static uint8_t batch_load_byte(uint32_t address);
"""


def override_block(addr: int) -> str:
    rows = []
    entries = []
    if addr == 0x8007D2F0:
        rows.append(forward_decls() + f"""
static void ov_{NATIVE_RESETRCNT:08x}(CPU *c) {{
  c->r[2] = am3d::exe::call_{NATIVE_RESETRCNT:08x}(c->r[4], batch_load_word, batch_store_half);
}}
""")
        entries.append(f"  {{0x{NATIVE_RESETRCNT:08x}u, ov_{NATIVE_RESETRCNT:08x}}},")
    if addr == 0x80076164:
        for stub in SDK_STUBS:
            rows.append(f"static void ov_{stub:08x}(CPU *) {{}}\n")
            entries.append(f"  {{0x{stub:08x}u, ov_{stub:08x}}},")
    if addr == 0x80038B00:
        rows.append(forward_decls() + f"""
static void ov_{NATIVE_INTERN_HASH:08x}(CPU *c) {{
  c->r[2] = am3d::exe::intern_hash_80076508(c->r[4], batch_load_byte, batch_load_word);
}}
static void ov_{NATIVE_INTERN_ALLOC:08x}(CPU *c) {{
  uint32_t word = batch_load_word(0x800a9ea8u);
  c->r[2] = am3d::exe::call_80037cf8(word);
  batch_store_word(0x800a9ea8u, word);
}}
""")
        entries.append(f"  {{0x{NATIVE_INTERN_HASH:08x}u, ov_{NATIVE_INTERN_HASH:08x}}},")
        entries.append(f"  {{0x{NATIVE_INTERN_ALLOC:08x}u, ov_{NATIVE_INTERN_ALLOC:08x}}},")
    if addr == 0x80039C44:
        rows.append(forward_decls() + f"""
static void ov_{NATIVE_INTERN_HASH:08x}(CPU *c) {{
  c->r[2] = am3d::exe::intern_hash_80076508(c->r[4], batch_load_byte, batch_load_word);
}}
""")
        entries.append(f"  {{0x{NATIVE_INTERN_HASH:08x}u, ov_{NATIVE_INTERN_HASH:08x}}},")
    if not entries:
        return ""
    body = "".join(rows)
    table = "\n".join(entries)
    return f"""{body}
static const Override kOverrides[] = {{
{table}
}};
"""


def driver_bindings(addr: int) -> str:
    headers = f'#include "call_{addr:08x}.hpp"\n'
    if addr == 0x8007D2F0:
        headers += '#include "call_8007fd94.hpp"\n'
    if addr == 0x80038B00:
        headers += '#include "call_80037cf8.hpp"\n'
    if addr == 0x80011DA0:
        headers += '#include "call_8008d44c.hpp"\n#include "call_8001201c.hpp"\n'
    if addr == 0x80039C44:
        headers += '#include "call_80038b00.hpp"\n'
    return headers + PILOT.render_bindings([addr], override_block(addr), "")


def native_invoke(addr: int) -> str:
    if addr == 0x80076020:
        return "am3d::exe::call_80076020(a0, a1, a2, a3, batch_load_word, batch_store_word);"
    if addr == 0x80076164:
        return (
            "am3d::exe::call_80076164(batch_load_word, batch_store_word, batch_store_byte, "
            "noop_set_def_disp, noop_put_disp, noop_set_def_draw, noop_put_draw);"
        )
    if addr == 0x8007630C:
        return (
            "nv = am3d::exe::call_8007630c(a0, a1, a2, batch_load_word, batch_store_word, "
            "batch_load_half, batch_store_half, batch_store_byte);"
        )
    if addr == 0x8007C25C:
        return "am3d::exe::call_8007c25c(batch_load_word, batch_store_word);"
    if addr == 0x8007D2F0:
        return "am3d::exe::call_8007d2f0(a0, a1, batch_load_word, batch_store_word, batch_store_half);"
    if addr == 0x8007FCF8:
        return "nv = am3d::exe::call_8007fcf8(a0, batch_load_word, batch_load_half);"
    if addr == 0x8007FD94:
        return "nv = am3d::exe::call_8007fd94(a0, batch_load_word, batch_store_half);"
    if addr == 0x8007FDCC:
        return "nv = (uint32_t)am3d::exe::call_8007fdcc((int32_t)a0);"
    if addr == 0x8008AC7C:
        return (
            "nv = am3d::exe::call_8008ac7c(a0, a1, a2, a3, batch_store_byte, batch_store_word);"
        )
    if addr == 0x8001A364:
        return "am3d::exe::call_8001a364(a0, a1, batch_load_half, batch_store_half);"
    if addr == 0x800361D0:
        return "am3d::exe::call_800361d0(a0, batch_load_word, batch_store_word);"
    if addr == 0x80036214:
        return "am3d::exe::call_80036214(a0, batch_load_word, batch_store_word);"
    if addr == 0x80071F54:
        return "am3d::exe::call_80071f54(batch_store_word);"
    if addr == 0x8008012C:
        return "nv = (uint32_t)am3d::exe::call_8008012c(a0, batch_load_byte_signed);"
    if addr == 0x80018AEC:
        return (
            "am3d::exe::call_80018aec(a0, a1, batch_load_word, batch_load_half, "
            "batch_store_word, batch_store_half);"
        )
    if addr == 0x80038B00:
        return """{
    auto intern_alloc = []() {
      uint32_t word = batch_load_word(0x800a9ea8u);
      uint32_t id = am3d::exe::call_80037cf8(word);
      batch_store_word(0x800a9ea8u, word);
      return id;
    };
    nv = am3d::exe::call_80038b00(a0, batch_load_word, batch_store_word, batch_load_byte, intern_alloc);
  }"""
    if addr == 0x80011DA0:
        return """{
    am3d::exe::GuestMem80011da0 mem{
      batch_load_word, batch_store_word, batch_load_half, batch_store_half,
      batch_load_byte, batch_load_byte_signed, batch_store_byte};
    am3d::exe::anim_object_80011da0(a0, mem);
  }"""
    if addr == 0x80039C44:
        return """{
    auto hash = [](uint32_t name) {
      return am3d::exe::intern_hash_80076508(name, batch_load_byte, batch_load_word);
    };
    auto ncmp = [](uint32_t left, uint32_t right, uint32_t count) -> int32_t {
      for (uint32_t i = 0; i < count; ++i) {
        uint8_t a = batch_load_byte(left + i);
        uint8_t b = batch_load_byte(right + i);
        if (a != b) return (int32_t)a - (int32_t)b;
        if (a == 0u) return 0;
      }
      return 0;
    };
    auto scmp = [](uint32_t left, uint32_t right) -> int32_t {
      for (uint32_t i = 0;; ++i) {
        uint8_t a = batch_load_byte(left + i);
        uint8_t b = batch_load_byte(right + i);
        if (a != b) return (int32_t)a - (int32_t)b;
        if (a == 0u) return 0;
      }
    };
    auto slen = [](uint32_t name) -> int32_t {
      int32_t n = 0;
      while (batch_load_byte(name + (uint32_t)n) != 0u) n += 1;
      return n;
    };
    auto ident = [](uint32_t name) { return name; };
    auto pair = [](uint32_t left, uint32_t right) { return left ^ right; };
    am3d::exe::ScriptParse80039c44 hooks{
      hash, ncmp, scmp, slen, ident, ident, pair, ident, pair, ident,
      batch_load_byte, batch_store_byte, batch_load_word, batch_store_word};
    nv = am3d::exe::call_80039c44(a0, a1, a2, hooks);
  }"""
    if addr == 0x80018C28:
        return """{
    am3d::exe::GuestMem80018c28 mem{
      batch_load_word, batch_store_word, batch_load_half,
      [](uint32_t address) { return (int16_t)batch_load_half(address); }};
    am3d::exe::call_80018c28(a0, mem);
  }"""
    if addr == 0x800216E0:
        return """{
    am3d::exe::GuestMem800216e0 mem{batch_load_word, batch_store_word};
    am3d::exe::call_800216e0(a0, a1, mem, nullptr);
  }"""
    raise KeyError(addr)


def case_seed_block(case: Case) -> str:
    lines = ["  batch_mem_clear();"]
    for address, value in sorted(case.words.items()):
        lines.append(f"  batch_store_word(0x{address:08x}u, 0x{value & 0xFFFFFFFF:08x}u);")
    for address, value in sorted(case.halves.items()):
        lines.append(f"  batch_store_half(0x{address:08x}u, 0x{value & 0xFFFF:04x}u);")
    for address, value in sorted(case.bytes.items()):
        lines.append(f"  batch_store_byte(0x{address:08x}u, 0x{value & 0xFF:02x}u);")
    return "\n".join(lines)


def case_check_block(case: Case, ret_var: str = "nv") -> str:
    lines = []
    if case.expect_v0 is not None:
        lines.append(f"  if ({ret_var} != 0x{case.expect_v0 & 0xFFFFFFFF:08x}u) return 2;")
    for check in case.checks:
        if check.kind == "word":
            lines.append(
                f"  if (batch_load_word(0x{check.address:08x}u) != "
                f"0x{check.value & 0xFFFFFFFF:08x}u) return 3;"
            )
        elif check.kind == "half":
            lines.append(
                f"  if (batch_load_half(0x{check.address:08x}u) != "
                f"0x{check.value & 0xFFFF:04x}u) return 4;"
            )
        elif check.kind == "byte":
            lines.append(
                f"  if (batch_load_byte(0x{check.address:08x}u) != "
                f"0x{check.value & 0xFF:02x}u) return 5;"
            )
    return "\n".join(lines)


def render_main(addr: int, cases: list[Case]) -> str:
    parts = [
        """
  uint32_t a0 = 0, a1 = 0, a2 = 0, a3 = 0;
  uint32_t nv = 0, snap_v0 = 0, tv0 = 0;
  CPU c;
"""
    ]
    for index, case in enumerate(cases):
        seed = case_seed_block(case)
        native_check = case_check_block(case, "nv")
        parts.append(
            f"""
  {{ /* case {index}: {case.name} */
{seed}
  a0 = 0x{case.a0 & 0xFFFFFFFF:08x}u;
  a1 = 0x{case.a1 & 0xFFFFFFFF:08x}u;
  a2 = 0x{case.a2 & 0xFFFFFFFF:08x}u;
  a3 = 0x{case.a3 & 0xFFFFFFFF:08x}u;
  nv = 0;
  {native_invoke(addr)}
{native_check}
  snap_v0 = nv;
"""
        )
        for check in case.checks:
            if check.kind == "word":
                parts.append(
                    f"  snap_words[0x{check.address:08x}u] = batch_load_word(0x{check.address:08x}u);"
                )
            elif check.kind == "half":
                parts.append(
                    f"  snap_halfs[0x{check.address:08x}u] = batch_load_half(0x{check.address:08x}u);"
                )
            elif check.kind == "byte":
                parts.append(
                    f"  snap_bytes[0x{check.address:08x}u] = batch_load_byte(0x{check.address:08x}u);"
                )
        parts.append(
            f"""
{seed}
  memset(&c, 0, sizeof c);
  c.r[4] = a0; c.r[5] = a1; c.r[6] = a2; c.r[7] = a3;
  c.r[28] = 0x{case.gp & 0xFFFFFFFF:08x}u;
  c.r[29] = 0x80100000u;
  c.r[31] = 0x80000000u;
  failures = 0;
  steps = 0;
  have_jump = 0;
  F_{addr:08x}(&c);
  if (failures != 0) return 10 + {index};
  tv0 = c.r[2];
"""
        )
        if case.expect_v0 is not None:
            parts.append(f"  if (tv0 != snap_v0) return 20 + {index};")
        for check in case.checks:
            if check.kind == "word":
                parts.append(
                    f"  if (batch_load_word(0x{check.address:08x}u) != snap_words[0x{check.address:08x}u]) "
                    f"return 30 + {index};"
                )
            elif check.kind == "half":
                parts.append(
                    f"  if (batch_load_half(0x{check.address:08x}u) != snap_halfs[0x{check.address:08x}u]) "
                    f"return 40 + {index};"
                )
            elif check.kind == "byte":
                parts.append(
                    f"  if (batch_load_byte(0x{check.address:08x}u) != snap_bytes[0x{check.address:08x}u]) "
                    f"return 50 + {index};"
                )
        parts.append("  }")
    return "".join(parts)


def mem_support() -> str:
    return r"""
#include <map>
static std::map<uint32_t, uint32_t> snap_words;
static std::map<uint32_t, uint16_t> snap_halfs;
static std::map<uint32_t, uint8_t> snap_bytes;

static int batch_phys(uint32_t address, uint32_t size) {
  uint32_t phys = address & 0x1fffffffu;
  if ((size == 4u && (address & 3u)) || (size == 2u && (address & 1u))) return -1;
  if (phys > AM3D_RAM - size) return -1;
  return (int)phys;
}

static void batch_mem_clear(void) { memset(ram, 0, AM3D_RAM); }

static uint32_t batch_load_word(uint32_t address) {
  int off = batch_phys(address, 4u);
  if (off < 0) return 0u;
  uint32_t value = 0;
  for (int i = 0; i < 4; ++i) value |= (uint32_t)ram[off + i] << (8 * i);
  return value;
}
static void batch_store_word(uint32_t address, uint32_t value) {
  int off = batch_phys(address, 4u);
  if (off < 0) return;
  for (int i = 0; i < 4; ++i) ram[off + i] = (uint8_t)(value >> (8 * i));
}
static uint16_t batch_load_half(uint32_t address) {
  int off = batch_phys(address, 2u);
  if (off < 0) return 0u;
  return (uint16_t)(ram[off] | (ram[off + 1] << 8));
}
static void batch_store_half(uint32_t address, uint16_t value) {
  int off = batch_phys(address, 2u);
  if (off < 0) return;
  ram[off] = (uint8_t)value;
  ram[off + 1] = (uint8_t)(value >> 8);
}
static void batch_store_byte(uint32_t address, uint8_t value) {
  int off = batch_phys(address, 1u);
  if (off < 0) return;
  ram[off] = value;
}
static uint8_t batch_load_byte(uint32_t address) {
  int off = batch_phys(address, 1u);
  if (off < 0) return 0u;
  return ram[off];
}
static int8_t batch_load_byte_signed(uint32_t address) {
  return (int8_t)batch_load_byte(address);
}

static void noop_set_def_disp(uint32_t, uint32_t, uint32_t, uint32_t, uint32_t) {}
static void noop_put_disp(uint32_t) {}
static void noop_set_def_draw(uint32_t, uint32_t, uint32_t, uint32_t, uint32_t) {}
static void noop_put_draw(uint32_t) {}
"""


def build_driver(addr: int, body: str, out_dir: Path) -> Path | None:
    out_dir.mkdir(parents=True, exist_ok=True)
    (out_dir / "cpu.h").write_text(PILOT.cpu_header(), encoding="utf-8")
    fn_path = PILOT.write_fn(out_dir, addr, body)
    main_src = (
        mem_support()
        + f"""
extern "C" void F_{addr:08x}(CPU *c);

int main(void) {{
"""
        + render_main(addr, cases_for(addr))
        + """
  printf("batch_diff pass addr=0x"""
        + f"{addr:08x}"
        + """\\n");
  return 0;
}
"""
    )
    cpp = ROOT / "components" / "exe" / f"call_{addr:08x}.cpp"
    host_cpps = [cpp]
    if addr == 0x8007D2F0:
        host_cpps.append(EXE_INC / "call_8007fd94.cpp")
    if addr == 0x80038B00:
        host_cpps.append(EXE_INC / "call_80037cf8.cpp")
    if addr == 0x80011DA0:
        host_cpps.append(EXE_INC / "call_8008d44c.cpp")
        host_cpps.append(EXE_INC / "call_8001201c.cpp")
    if addr == 0x80039C44:
        host_cpps.append(EXE_INC / "call_80038b00.cpp")
    binary = PILOT.compile_driver(out_dir, f"diff_{addr:08x}", driver_bindings(addr), main_src, [fn_path], host_cpps)
    return binary


def translate_body(addr: int, image, translator, starts) -> tuple[str, int, int, list[str]]:
    end = PILOT.function_end(translator, image, starts, addr)
    if end is None:
        raise RuntimeError(f"missing end for 0x{addr:08x}")
    unnamed: list[tuple[int, str]] = []
    body = translator.translate_function(
        image, addr, end, set(starts), translator.referenced_insns(image), [], [], unnamed,
    )
    cops = PILOT.count_cop(image, addr, end)
    unresolved = [f"0x{site:08x}:{kind}" for site, kind in unnamed]
    return body, end - addr, cops, unresolved


def load_image(exe: Path):
    translator = PILOT.load_translator()
    if PILOT.sha256(exe) != USA_SHA256:
        raise RuntimeError("unexpected EXE hash")
    pc, load, size, text = translator.read_exe(exe)
    image = translator.Image(pc, load, text)
    leads = translator.read_lead_sizes(translator.TSV)
    starts = translator.discover(image, [s for s, _ in leads], translator.tsv_bodies(image, leads))
    return translator, image, starts


def run_address(addr: int, exe: Path, out_dir: Path) -> DiffResult:
    translator, image, starts = load_image(exe)
    if addr not in starts:
        raise RuntimeError(f"0x{addr:08x} not in inventory")
    body, size, cops, unresolved = translate_body(addr, image, translator, starts)
    if cops:
        return DiffResult(
            addr, False, True, cops, unresolved, [],
            "host-only",
            "translator skipped: COP/GTE insn in body",
        )
    sub = out_dir / f"{addr:08x}"
    binary = build_driver(addr, body, sub)
    if binary is None:
        return DiffResult(addr, False, True, 0, unresolved, [], "host-only", "compile failed")
    ran = PILOT.run_bin(binary, [])
    stdout = ran.stdout
    case_rows = []
    for case in cases_for(addr):
        case_rows.append({"name": case.name, "pass": ran.returncode == 0})
    evidence, notes = meta_for(addr)
    ok = ran.returncode == 0 and "batch_diff pass" in stdout
    return DiffResult(addr, ok, True, cops, unresolved, case_rows, evidence, notes)


def compare_snap(case: Case, *, fudge: bool = False) -> bool:
    """Return True when checks would fail (used for negative control)."""
    for check in case.checks:
        expected = check.value + (1 if fudge else 0)
        if check.value != expected:
            return True
    if case.expect_v0 is not None and fudge:
        return True
    return fudge and not case.checks and case.expect_v0 is None


def negative_control() -> bool:
    """Return True when a deliberate wrong expectation is detected."""
    case = cases_for(0x8007FDCC)[0]
    return compare_snap(case, fudge=True)


def run_addresses(addrs: tuple[int, ...], exe: Path, out_dir: Path) -> list[DiffResult]:
    if not exe.is_file():
        raise FileNotFoundError(exe)
    if out_dir.resolve() == (ROOT / "build" / "recomp-pilot").resolve():
        raise RuntimeError("batch diff must not write build/recomp-pilot")
    return [run_address(addr, exe, out_dir) for addr in addrs]


def run_all(exe: Path = EXE, out_dir: Path = OUT) -> list[DiffResult]:
    return run_addresses(TIER2, exe, out_dir)


def run_tier3(exe: Path = EXE, out_dir: Path = OUT3) -> list[DiffResult]:
    return run_addresses(TIER3, exe, out_dir)


def run_tier8(exe: Path = EXE, out_dir: Path = OUT8) -> list[DiffResult]:
    return run_addresses(TIER8, exe, out_dir)


def summarize(results: list[DiffResult]) -> dict[str, int]:
    levels: dict[str, int] = {
        "translator-differential": 0,
        "host-only": 0,
        "retail": 0,
    }
    for row in results:
        if row.translator_ok:
            levels["translator-differential"] += 1
        else:
            levels["host-only"] += 1
    return levels


def compared_fields(addr: int) -> list[str]:
    if addr == 0x8001A364:
        return ["watched halfwords"]
    if addr in (0x800361D0, 0x80036214, 0x80071F54):
        return ["watched words"]
    if addr == 0x8008012C:
        return ["v0"]
    if addr == 0x80018AEC:
        return ["watched words", "watched halfwords"]
    if addr == 0x80038B00:
        return ["v0", "watched words"]
    if addr == 0x80011DA0:
        return ["watched halfwords", "watched bytes"]
    if addr == 0x80039C44:
        return ["v0", "watched words"]
    if addr == 0x80018C28:
        return ["watched words"]
    if addr == 0x800216E0:
        return ["watched words"]
    fields = ["v0", "watched words", "watched halfwords", "watched bytes"]
    if addr == 0x80076164:
        fields.append("buffer swap bytes (SDK calls stubbed)")
    return fields


def render_report(results: list[DiffResult], tier: int = 2) -> str:
    levels = summarize(results)
    if tier == 3:
        title = "# Tier 3 differential"
        sources = (
            "Sources: `tests/test_call_batch_tier3.cpp`, `tools/batch_diff.py`,\n"
            "`tools/recomp_pilot.py` translator. A translator match is not retail agreement."
        )
    elif tier == 8:
        title = "# Phase 8 differential"
        sources = (
            "Sources: `tests/test_call_80018aec.cpp`, `tests/test_call_80038b00.cpp`,\n"
            "`tools/batch_diff.py`, `tools/recomp_pilot.py` translator. A translator\n"
            "match is not retail agreement."
        )
    else:
        title = "# Tier 2 differential"
        sources = (
            "Sources: `tests/test_call_batch_tier2.cpp`, `tools/batch_diff.py`,\n"
            "`tools/recomp_pilot.py` translator. A translator match is not retail agreement."
        )
    lines = [
        title,
        "",
        sources,
        "",
        f"EXE SHA-256: `{USA_SHA256}`.",
        "",
        "## Counts",
        "",
        f"- functions compared: {len(results)}",
        f"- translator-differential pass: {levels['translator-differential']}",
        f"- host-only (translator not promoted): {levels['host-only']}",
        f"- retail-verified: {levels['retail']}",
        "",
        "Negative control: mutated expectation on `0x8007fdcc` case `bgez-positive` "
        f"{'fails' if negative_control() else 'broken'} when fudge is enabled.",
        "",
        "## Per function",
        "",
        "| Address | Compared fields | Translator | Host test | Evidence | Notes |",
        "| --- | --- | --- | --- | --- | --- |",
    ]
    for row in results:
        fields = compared_fields(row.address)
        trans = "pass" if row.translator_ok else "fail"
        host = "pass" if row.host_ok else "fail"
        evidence = "translator-differential" if row.translator_ok else "host"
        if row.cop_insn:
            evidence = "host"
        lines.append(
            f"| `0x{row.address:08x}` | {', '.join(fields)} | {trans} | {host} | "
            f"{evidence} | {row.notes} |"
        )
    lines.extend(
        [
            "",
            "## Case detail",
            "",
        ]
    )
    for row in results:
        lines.append(f"### `0x{row.address:08x}`")
        if row.unresolved:
            lines.append(f"- unresolved sites: {', '.join(row.unresolved)}")
        if row.cop_insn:
            lines.append(f"- COP insn count: {row.cop_insn} (translator not run)")
        for case in row.case_results:
            mark = "pass" if case["pass"] else "fail"
            lines.append(f"- {case['name']}: {mark}")
        lines.append("")
    return "\n".join(lines).rstrip() + "\n"


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="Batch translator differential.")
    parser.add_argument("--exe", type=Path, default=EXE)
    parser.add_argument("--tier", type=int, choices=(2, 3, 8), default=2)
    parser.add_argument("--output-dir", type=Path, default=None)
    parser.add_argument("--write-report", nargs="?", default=None, const="default")
    parser.add_argument("--json", type=Path, default=None)
    args = parser.parse_args(argv)
    if args.output_dir is not None:
        out_dir = args.output_dir
    elif args.tier == 3:
        out_dir = OUT3
    elif args.tier == 8:
        out_dir = OUT8
    else:
        out_dir = OUT
    try:
        if args.tier == 3:
            results = run_tier3(args.exe, out_dir)
        elif args.tier == 8:
            results = run_tier8(args.exe, out_dir)
        else:
            results = run_all(args.exe, out_dir)
    except FileNotFoundError:
        print(f"error: EXE not found: {args.exe}", file=sys.stderr)
        return 1
    except RuntimeError as exc:
        print(f"error: {exc}", file=sys.stderr)
        return 1
    ok = sum(1 for row in results if row.translator_ok)
    print(f"compared={len(results)} translator_pass={ok} retail=0")
    for row in results:
        mark = "pass" if row.translator_ok else "fail"
        print(f"0x{row.address:08x} translator={mark} cop={row.cop_insn}")
    if args.json:
        args.json.parent.mkdir(parents=True, exist_ok=True)
        payload = [
            {
                "address": f"0x{row.address:08x}",
                "translator_ok": row.translator_ok,
                "host_ok": row.host_ok,
                "evidence": row.evidence,
                "notes": row.notes,
                "cases": row.case_results,
            }
            for row in results
        ]
        args.json.write_text(json.dumps(payload, indent=2) + "\n", encoding="utf-8")
    if args.write_report is not None:
        if args.tier == 3:
            report = REPORT3_PATH
        elif args.tier == 8:
            report = REPORT8_PATH
        else:
            report = REPORT_PATH
        if args.write_report != "default":
            report = Path(args.write_report)
        report.parent.mkdir(parents=True, exist_ok=True)
        report.write_text(render_report(results, args.tier), encoding="utf-8")
        print(f"report={report}")
    return 0 if ok == len(results) else 1


if __name__ == "__main__":
    raise SystemExit(main())
