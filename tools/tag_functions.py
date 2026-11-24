#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Write function tags.

Precedence, highest first:
  sdk name, BIOS stub, address class, string xref,
  call-graph propagation, adjacency.
A lower rule must not replace a higher one.

The BIOS pass used to write the library field and leave the tag alone.
A GAME row that was also a stub stayed GAME with library bios_stub.
The pass now sets the tag to LIBRARY, and it does not touch a rule 1 row.

    python3 tools/tag_functions.py
"""

from __future__ import annotations

import bisect
import csv
import re
import sys
from collections import deque
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
NAMES = ROOT / "tools" / "sdk_names.txt"
TAGS = ROOT / "config" / "function_tags.csv"
LEDGER = ROOT / "docs" / "functions.csv"
EXE = ROOT / "build" / "files" / "SLUS_004.91"
TEXT = ROOT / "build" / "splat" / "asm" / "text.s"
ENTRIES = ROOT / "docs" / "stage1_entries.txt"
BIOS = ROOT / "config" / "bios_functions.txt"
VENV = ROOT / "build" / "venv" / "bin" / "python"
LOAD = 0x80010000
TEXT_END = 0x800987C4
SUFFIX = re.compile(r"_8[0-9a-f]{7}$")
# Highest precedence first. winning() picks the earliest match.
PRECEDENCE = (
    "sdk",
    "bios_stub",
    "address_class",
    "string_xref",
    "call_graph",
    "adjacency",
)


def winning(rules: list[str]) -> str:
    order = {name: index for index, name in enumerate(PRECEDENCE)}
    return min(rules, key=lambda name: order[name])

LIBRARIES = (
    "libcd",
    "libcard",
    "libapi",
    "libgpu",
    "libgte",
    "libetc",
    "libsnd",
    "libspu",
    "libc",
    "bios_stub",
    "other",
)

LIBC = {
    "abs", "labs", "atoi", "toupper", "tolower", "strcat", "strcmp", "strcpy",
    "strlen", "strncmp", "strncpy", "strrchr", "memset", "todigit", "printf", "prnt",
    "_putchar", "_putchar_flash", "putchar", "puts", "sprintf", "write", "bzero",
    "setjmp", "longjmp", "open", "lseek", "read", "close", "nextfile", "firstfile",
}
LIBGPU = {
    "SetVideoMode", "ResetGraph", "SetGraphDebug", "SetGraphQueue",
    "DrawSyncCallback", "SetDispMask", "DrawSync", "ClearImage", "ClearImage2",
    "LoadImage", "StoreImage", "MoveImage", "ClearOTag", "ClearOTagR", "DrawPrim",
    "DrawOTag", "PutDrawEnv", "DrawOTagEnv", "GetDrawEnv", "PutDispEnv",
    "GetDispEnv", "GetODE", "SetDrawArea", "SetDrawOffset", "SetDrawEnv",
    "LoadImage2", "StoreImage2", "MoveImage2", "DrawOTag2", "_GPU_ResetCallback",
    "GPU_cw", "OpenTIM", "ReadTIM", "OpenTMD", "ReadTMD", "LoadTPage",
    "SetDefDrawEnv", "SetDefDispEnv", "GetTPage", "GetClut", "SetLineF2",
    "SetDrawTPage",
}
LIBGTE = {
    "rsin", "sin_1", "rcos", "ccos", "csincos", "csin_1", "csin", "csqrt_1",
    "csqrt", "catan", "InitGeom", "SquareRoot0", "InvSquareRoot", "VectorNormalS",
    "VectorNormal", "VectorNormalSS", "MatrixNormal", "MulMatrix0", "ApplyMatrixLV",
    "PushMatrix", "PopMatrix", "ScaleMatrixL", "CompMatrixLV", "MulMatrix",
    "MulMatrix2", "ApplyMatrix", "ApplyMatrixSV", "TransMatrix", "ScaleMatrix",
    "SetRotMatrix", "SetLightMatrix", "SetColorMatrix", "SetTransMatrix",
    "SetBackColor", "SetGeomOffset", "SetGeomScreen", "LightColor", "DpqColorLight",
    "DpqColor3", "Intpl", "Square12", "Square0", "AverageZ3", "AverageSZ3",
    "AverageZ4", "AverageSZ4", "OuterProduct12", "OuterProduct0", "Lzc", "ReadLZC",
    "RotTrans", "NormalClip", "NormalClipS", "ReadMac0", "TransposeMatrix",
    "RotMatrix", "RotMatrixYXZ", "RotMatrixZYX", "RotMatrixX", "RotMatrixY",
    "RotMatrixZ", "RotMatrix_gte", "RotMatrixYXZ_gte", "ratan2", "_patch_gte",
}
LIBAPI = {
    "DeliverEvent", "OpenEvent", "EnableEvent", "EnterCriticalSection",
    "ExitCriticalSection", "SwEnterCriticalSection", "SwExitCriticalSection",
    "SetRCnt", "GetRCnt", "StartRCnt", "StopRCnt", "ResetRCnt", "CloseEvent",
    "TestEvent", "WaitEvent", "FlushCache", "ChangeClearRCnt", "ResetCallback",
    "InterruptCallback", "DMACallback", "StopCallback", "RestartCallback",
    "CheckCallback", "GetIntrMask", "SetIntrMask", "_96_remove",
    "ReturnFromException", "ResetEntryInt", "HookEntryInt", "startIntrVSync",
    "startIntrDMA", "SysEnqIntRP", "SysDeqIntRP", "setRC2wait", "chkRC2wait",
}
# PsyQ diagnostic text. A direct lui/addiu or lui/ori of the string
# address tags the splat function LIBRARY. Game UI strings are absent.
STRING_MARKERS = (
    (b"CdGetToc2: error", "libcd"),
    (b"CD timeout", "libcd"),
    (b"DiskError: ", "libcd"),
    (b"VSync: timeout", "libetc"),
    (b"intr timeout", "libapi"),
    (b"GPU timeout", "libgpu"),
    (b"card read error", "libcard"),
    (b"Access Denied", "libcard"),
    (b"MDEC_in_sync", "other"),
    (b"MDEC_out_sync", "other"),
    (b"%s timeout:", "other"),
    (b"SPU:T/O", "libspu"),
)

LIBETC = {
    "VSync", "ChangeClearPAD", "VSyncCallback", "VSyncCallbacks", "PAD_init",
    "InitPAD", "StartPAD", "StopPAD", "SetInitPadFlag", "EnablePAD", "DisablePAD",
    "_patch_pad", "_remove_ChgclrPAD", "PadChkMtap", "PadGetState", "PadInfoMode",
    "PadInfoAct", "PadInfoComb", "PadSetActAlign", "PadSetMainMode", "PadSetAct",
    "PadEnableCom", "PadInitMtap",
}


def base_name(name: str) -> str:
    return SUFFIX.sub("", name)


def library_for(name: str) -> str | None:
    base = base_name(name)
    if base.startswith(("Cd", "CD_")) or base in {"data_ready_callback", "init_ring_status"}:
        return "libcd"
    if len(base) > 2 and base[:2] in {"St", "Ds"} and base[2].isupper():
        return "libcd"
    if base.startswith(("MemCard", "_card", "funcEvSp", "UserFunc")) or base in {
        "_bu_init", "InitCARD", "StartCARD", "StopCARD", "_patch_card", "_patch_card2",
        "_copy_memcard_patch", "_ExitCard", "_clr_card_event", "_get_card_event",
        "_get_card_event_x", "_chk_card_event", "_chk_card_event_x", "_new_card",
        "_card_format",
    }:
        return "libcard"
    if base.startswith("Ss"):
        return "libsnd"
    if base.startswith(("Spu", "_Spu", "_spu")):
        return "libspu"
    if base.startswith("DecDCT"):
        return "other"
    if base.startswith(("PC", "_SN_")) or base in {"__builtin_delete", "__divdi3", "__udivmoddi4"}:
        return "other"
    if base.startswith(("_pad", "_mtap", "Pad")) or base in LIBETC:
        return "libetc"
    if base in LIBC:
        return "libc"
    if base in LIBGPU:
        return "libgpu"
    if base in LIBGTE:
        return "libgte"
    if base in LIBAPI:
        return "libapi"
    return None


def rows() -> list[dict[str, str]]:
    found: list[dict[str, str]] = []
    seen: set[str] = set()
    for raw in NAMES.read_text(encoding="utf-8").splitlines():
        line = raw.strip()
        if not line or line.startswith("#"):
            continue
        addr_text, name = line.split(None, 1)
        addr = int(addr_text, 16)
        if name in seen:
            name = f"{name}_{addr:08x}"
        seen.add(name)
        library = library_for(name)
        if library is None:
            raise SystemExit(f"no library for {name}")
        found.append({
            "address": f"0x{addr:08x}",
            "name": name,
            "tag": "LIBRARY",
            "library": library,
            "confidence": "high",
            "evidence": f"rule 1: tools/sdk_names.txt; PsyQ name {base_name(name)} -> {library}",
        })
    found.append({
        "address": "0x8007f9f8",
        "name": "entry_point",
        "tag": "LIBRARY",
        "library": "other",
        "confidence": "high",
        "evidence": "rule 3 corrected: forms 0x1F800000 and 0x1F800400 for the fill at 0x8007faf8, which stores through 0x1F8003FC and does not reach 0x1F801000. It also passes BIOS bytes 0x1FC00129 and 0x1FC0012C to the compare at 0x8007fb1c.",
    })
    # Libcd bodies. Their direct jal callers sit in the libcd image.
    # A game pointer does not make the body game code, and it is not a
    # platform API entry.
    for addr, name in (
        (0x80081E64, "func_80081E64"),
        (0x800836D4, "func_800836D4"),
        (0x8008380C, "func_8008380C"),
        (0x800839C8, "func_800839C8"),
    ):
        found.append({
            "address": f"0x{addr:08x}",
            "name": name,
            "tag": "LIBRARY",
            "library": "libcd",
            "confidence": "high",
            "evidence": (
                "rule 3: libcd image. Every direct jal caller is inside "
                "0x80081400-0x80085000, so this is not a game file-layer function."
            ),
        })
    found.append({
        "address": "0x8007466c",
        "name": "fn_8007466c",
        "tag": "GAME",
        "library": "",
        "confidence": "high",
        "evidence": "symbol file and call-8007466c.md; capstone 0x8007466c-0x80074b4c has no I/O, BIOS, or kernel-table access",
    })
    found.extend(extra_tags())
    found.extend(string_xref_rows(found))
    found.extend(kernel_table_rows(found))
    found.extend(propagate(found))
    found.sort(key=lambda item: int(item["address"], 16))
    apply_bios_stubs(found)
    return found


def extra_tags() -> list[dict[str, str]]:
    """Cop2 users below the PsyQ block, scratchpad users, and two medium library finds."""
    game = [
        ("0x80066b7c", "lwc2 x6, callers in the game range, no libgte call"),
        ("0x80066c2c", "lwc2 x2, callers in the game range, no libgte call"),
        ("0x80066c54", "mtc2 x2, between the game lwc2 helpers, no libgte call"),
        ("0x80066c7c", "lwc2 x6, in the game helper cluster, no libgte call"),
        ("0x80066d08", "lwc2 x6, in the game helper cluster, no libgte call"),
        ("0x80066dac", "mtc2 x4 inside a long game span, no libgte call"),
        ("0x8006eaac", "mtc2 x4, callers func_80012318, no libgte call"),
        ("0x8006f12c", "scratchpad stores at 0x1F800380-0x1F8003FF, no I/O"),
        ("0x8006f19c", "one mfc2 and scratchpad 0x1F80038a/0x1F8003dc/0x1F8003e0, callers in the game range"),
        ("0x80070fb0", "scratchpad 0x1F800380-0x1F8003FF, no I/O"),
        ("0x8007100c", "mtc2 x2 and scratchpad, many game callers, no libgte call"),
        ("0x8007103c", "mtc2 x2 and scratchpad, many game callers, no libgte call"),
        ("0x8007106c", "mtc2 x2 and scratchpad, many game callers, no libgte call"),
        ("0x8007109c", "mtc2 x1 and scratchpad, many game callers, no libgte call"),
        ("0x800710cc", "scratchpad 0x1F8003cc only"),
        ("0x800710dc", "scratchpad 0x1F8003d0 only"),
        ("0x800710ec", "scratchpad 0x1F8003d4 only"),
        ("0x800710fc", "scratchpad 0x1F8003d8 only"),
        ("0x8007110c", "scratchpad 0x1F800384/0x1F800398/0x1F8003ac"),
        ("0x80071134", "scratchpad 0x1F800388/0x1F80039c/0x1F8003b0"),
        ("0x8007115c", "scratchpad 0x1F80038c/0x1F8003a0/0x1F8003b4"),
        ("0x80071184", "scratchpad 0x1F800390 through 0x1F8003c8"),
        ("0x80071294", "scratchpad fixed bytes in 0x1F800380-0x1F8003FF"),
        ("0x80071500", "scratchpad 0x1F80038a/0x1F80039e/0x1F8003b2"),
    ]
    rows = []
    for addr, why in game:
        rows.append({
            "address": addr,
            "name": f"func_{addr[2:]}",
            "tag": "GAME",
            "library": "",
            "confidence": "med",
            "evidence": "amendment 3: inline GTE and scratchpad are allowed in game code. " + why,
        })
    rows.append({
        "address": "0x8008b6cc",
        "name": "func_8008b6cc",
        "tag": "LIBRARY",
        "library": "libgte",
        "confidence": "med",
        "evidence": "four mtc2 ops, callers are only VectorNormal and VectorNormalSS, sits between those and MatrixNormal. No game caller.",
    })
    rows.append({
        "address": "0x800852f4",
        "name": "func_800852f4",
        "tag": "LIBRARY",
        "library": "libapi",
        "confidence": "med",
        "evidence": "lui 0x1f80 plus a1 plus load at displacement 0x1088 is DMA0 CHCR at 0x1F801088. The function ends where VSync begins. a1 is not a constant, so the checker cannot fold the address.",
    })
    for addr, why in (
        ("0x800216e0", "lui 0x1f80 at 0x80021940 is replaced by move s0, v0 before any load. No I/O effective address."),
        ("0x80026934", "lui s0, 0x1f80 at 0x80026998 has no load or store through that base in the function."),
        ("0x80060c30", "lui a1/a2, 0x1f80 at 0x80060d0c and 0x80060d24 are arguments. No in-function access."),
    ):
        rows.append({
            "address": addr,
            "name": f"func_{addr[2:]}",
            "tag": "UNKNOWN",
            "library": "",
            "confidence": "low",
            "evidence": why,
        })
    return rows


def write(found: list[dict[str, str]]) -> None:
    previous: dict[str, str] = {}
    if LEDGER.is_file():
        for row in csv.DictReader(LEDGER.open(encoding="utf-8")):
            previous[row["address"]] = row.get("status", "")
    fields = ["address", "name", "tag", "library", "confidence", "evidence"]
    with TAGS.open("w", encoding="utf-8", newline="\n") as handle:
        writer = csv.DictWriter(handle, fields)
        writer.writeheader()
        writer.writerows(found)
    with LEDGER.open("w", encoding="utf-8", newline="\n") as handle:
        writer = csv.DictWriter(
            handle,
            ["address", "name", "status", "tag", "library", "confidence", "notes"],
        )
        writer.writeheader()
        for item in found:
            writer.writerow({
                "address": item["address"],
                "name": item["name"],
                "status": previous.get(item["address"], ""),
                "tag": item["tag"],
                "library": item["library"],
                "confidence": item["confidence"],
                "notes": item["evidence"],
            })


def load_bios() -> dict[tuple[str, int], str]:
    table: dict[tuple[str, int], str] = {}
    for raw in BIOS.read_text(encoding="utf-8").splitlines():
        line = raw.strip()
        if not line or line.startswith("#"):
            continue
        tab, num, name = line.split()
        table[(tab, int(num, 16))] = name
    return table


def _capstone():
    try:
        import capstone
    except ImportError:
        import os
        if os.environ.get("AM3D_CAPSTONE_TRIED") != "1" and VENV.is_file():
            os.environ["AM3D_CAPSTONE_TRIED"] = "1"
            os.execv(str(VENV), [str(VENV), __file__, *sys.argv[1:]])
        raise SystemExit("capstone is not installed; build/venv has it")
    return capstone


def stub_call(md, exe: bytes, addr: int) -> tuple[str, int] | None:
    off = 0x800 + (addr - LOAD)
    if off < 0 or off + 4 > len(exe):
        return None
    t1 = t2 = None
    jr = False
    for insn in md.disasm(exe[off:off + 40], addr):
        if insn.mnemonic in {"addiu", "ori"}:
            parts = [part.strip() for part in insn.op_str.split(",")]
            if len(parts) == 3 and parts[1] in {"$zero", "$0"}:
                try:
                    value = int(parts[2], 0)
                except ValueError:
                    continue
                if parts[0] == "$t2":
                    t2 = value
                elif parts[0] == "$t1":
                    t1 = value
        elif insn.mnemonic == "jr" and insn.op_str.strip() == "$t2":
            jr = True
    if jr and t2 in {0xA0, 0xB0, 0xC0} and t1 is not None:
        return ({0xA0: "A", 0xB0: "B", 0xC0: "C"}[t2], t1)
    return None


def string_sites(exe: bytes, needle: bytes) -> list[int]:
    sites = []
    start = 0
    while True:
        index = exe.find(needle, start)
        if index < 0:
            return sites
        sites.append(LOAD + (index - 0x800))
        start = index + 1


def address_forms(exe: bytes, addr: int, window: int = 8) -> list[int]:
    """PCs of lui instructions that are completed to addr within window words."""
    lo = addr & 0xFFFF
    hi = (addr >> 16) & 0xFFFF
    halves = [(hi, lo)]
    if lo & 0x8000:
        halves.append(((hi + 1) & 0xFFFF, lo - 0x10000))
    text_end = 0x800 + (TEXT_END - LOAD)
    hits = []
    for off in range(0x800, text_end, 4):
        word = int.from_bytes(exe[off:off + 4], "little")
        if (word >> 26) != 0x0F:
            continue
        imm = word & 0xFFFF
        rt = (word >> 16) & 31
        for hi_i, lo_i in halves:
            if imm != hi_i:
                continue
            for step in range(1, window + 1):
                nxt = off + step * 4
                if nxt + 4 > len(exe):
                    break
                formed = int.from_bytes(exe[nxt:nxt + 4], "little")
                op = formed >> 26
                if ((formed >> 21) & 31) != rt:
                    continue
                field = formed & 0xFFFF
                signed = field - 0x10000 if field & 0x8000 else field
                if op == 0x09 and signed == lo_i:
                    hits.append(LOAD + (off - 0x800))
                elif op == 0x0D and field == lo:
                    hits.append(LOAD + (off - 0x800))
    return hits


def string_xref_rows(existing: list[dict[str, str]]) -> list[dict[str, str]]:
    """Rule 4. One row per untagged function that forms a marker address."""
    if not EXE.is_file() or not TEXT.is_file():
        return []
    exe = EXE.read_bytes()
    labels = sorted(glabel_starts())
    if not labels:
        return []
    starts = [addr for addr, _name in labels]
    known = {int(item["address"], 16) for item in existing}
    rows: list[dict[str, str]] = []
    claimed: set[int] = set()
    for needle, library in STRING_MARKERS:
        for site in string_sites(exe, needle):
            for pc in address_forms(exe, site):
                index = bisect.bisect_right(starts, pc) - 1
                if index < 0:
                    continue
                func, name = labels[index]
                if func in known or func in claimed:
                    continue
                claimed.add(func)
                shown = needle.decode("ascii").replace("\n", " ")
                rows.append({
                    "address": f"0x{func:08x}",
                    "name": name,
                    "tag": "LIBRARY",
                    "library": library,
                    "confidence": "high",
                    "evidence": (
                        f"rule 4: lui at 0x{pc:08x} forms 0x{site:08x}, "
                        f"the string {shown!r}. PsyQ {library} text."
                    ),
                })
    return rows


# Capstone effective addresses in these spans land in physical 0x200-0x3FF.
KERNEL_TABLE = {
    0x800783E4: "lw of 0x200 through 0x220",
    0x800785FC: "lw of 0x200 and 0x204",
}


def kernel_table_rows(existing: list[dict[str, str]]) -> list[dict[str, str]]:
    known = {int(item["address"], 16) for item in existing}
    labels = {addr: name for addr, name in glabel_starts()}
    rows = []
    for addr, why in KERNEL_TABLE.items():
        if addr in known:
            continue
        rows.append({
            "address": f"0x{addr:08x}",
            "name": labels.get(addr, f"func_{addr:08x}"),
            "tag": "LIBRARY",
            "library": "other",
            "confidence": "high",
            "evidence": (
                "rule 3: capstone effective address is the kernel table "
                f"at physical 0x200-0x3FF ({why}). LIBRARY only."
            ),
        })
    return rows


# The last jal in entry_point. The earlier jals are the startup fill and compare.
GAME_ROOT = 0x800251F8


def _spans() -> list[tuple[int, int, str]]:
    labels = sorted(set(glabel_starts()))
    if not labels:
        return []
    starts = [addr for addr, _name in labels]
    spans = []
    for index, (addr, name) in enumerate(labels):
        end = starts[index + 1] if index + 1 < len(starts) else TEXT_END
        if end > TEXT_END:
            end = TEXT_END
        if addr < LOAD or addr >= TEXT_END or end <= addr:
            continue
        spans.append((addr, end, name))
    return spans


def _words(exe: bytes, start: int, end: int) -> list[int]:
    off = 0x800 + (start - LOAD)
    return [
        int.from_bytes(exe[off + index:off + index + 4], "little")
        for index in range(0, end - start, 4)
    ]


def _func_at(starts: list[int], addr: int) -> int | None:
    index = bisect.bisect_right(starts, addr) - 1
    if index < 0:
        return None
    start = starts[index]
    end = starts[index + 1] if index + 1 < len(starts) else TEXT_END
    if start <= addr < end and start < TEXT_END:
        return start
    return None


def _direct_callees(exe: bytes, spans: list[tuple[int, int, str]]) -> dict[int, set[int]]:
    starts = [start for start, _end, _name in spans]
    edges: dict[int, set[int]] = {start: set() for start, _end, _name in spans}
    for start, end, _name in spans:
        for word in _words(exe, start, end):
            opcode = word >> 26
            if opcode not in (2, 3):
                continue
            dest = ((word & 0x3FFFFFF) << 2) | 0x80000000
            callee = _func_at(starts, dest)
            if callee is not None and callee != start:
                edges[start].add(callee)
    return edges


def _callback_targets(
    exe: bytes,
    spans: list[tuple[int, int, str]],
    library: set[int],
) -> dict[int, set[int]]:
    """Function pointers passed in a0-a3 to a LIBRARY jal.

    The library function stores that pointer. The target is a
    LIBRARY-to-GAME edge, not a helper.
    """
    starts = [start for start, _end, _name in spans]
    found: dict[int, set[int]] = {}
    for start, end, _name in spans:
        data = _words(exe, start, end)
        for index, word in enumerate(data):
            if (word >> 26) != 3:
                continue
            dest = _func_at(starts, ((word & 0x3FFFFFF) << 2) | 0x80000000)
            if dest not in library:
                continue
            window = list(range(max(0, index - 6), index))
            if index + 1 < len(data):
                window.append(index + 1)
            for slot in window:
                formed = data[slot]
                opcode = formed >> 26
                reg = (formed >> 16) & 31
                if opcode not in (0x09, 0x0D) or reg not in (4, 5, 6, 7):
                    continue
                base = (formed >> 21) & 31
                for prior in range(slot - 1, max(-1, slot - 8), -1):
                    lui = data[prior]
                    if (lui >> 26) != 0x0F or ((lui >> 16) & 31) != base:
                        continue
                    hi = lui & 0xFFFF
                    field = formed & 0xFFFF
                    if opcode == 0x09:
                        signed = field - 0x10000 if field & 0x8000 else field
                        addr = ((hi << 16) + signed) & 0xFFFFFFFF
                    else:
                        addr = ((hi << 16) | field) & 0xFFFFFFFF
                    if _func_at(starts, addr) == addr and addr not in library:
                        found.setdefault(addr, set()).add(dest)
                    break
    return found


def _returns(exe: bytes, start: int, end: int) -> bool:
    for pc in range(start, min(end, start + 0x800), 4):
        word = _exe_word(exe, pc)
        if word is None:
            return False
        if (word >> 26) == 0 and (word & 0x3F) == 8:
            return True
    return False


def _code_entry(exe: bytes, start: int, end: int) -> bool:
    """A data-image pointer is a real entry only when the body returns
    and the first word is not itself a KSEG address."""
    first = _exe_word(exe, start)
    if first is None:
        return False
    if (first & 0xFE000000) == 0x80000000:
        return False
    return _returns(exe, start, end)


def _exe_word(exe: bytes, addr: int) -> int | None:
    off = 0x800 + (addr - LOAD)
    if off < 0 or off + 4 > len(exe):
        return None
    return int.from_bytes(exe[off:off + 4], "little")


def _formed_addresses(data: list[int], base_pc: int) -> list[tuple[int, int]]:
    """Addresses built by lui plus addiu or ori. Any register."""
    found: list[tuple[int, int]] = []
    for index, word in enumerate(data):
        if (word >> 26) != 0x0F:
            continue
        reg = (word >> 16) & 31
        hi = word & 0xFFFF
        for step in range(1, 8):
            if index + step >= len(data):
                break
            formed = data[index + step]
            opcode = formed >> 26
            if opcode not in (0x09, 0x0D) or ((formed >> 21) & 31) != reg:
                continue
            field = formed & 0xFFFF
            if opcode == 0x09:
                signed = field - 0x10000 if field & 0x8000 else field
                addr = ((hi << 16) + signed) & 0xFFFFFFFF
            else:
                addr = ((hi << 16) | field) & 0xFFFFFFFF
            found.append((addr, base_pc + (index + step) * 4))
            break
    return found


def _loaded_addresses(exe: bytes, data: list[int], base_pc: int) -> list[tuple[int, int]]:
    """Addresses a lw can name from a lui plus addiu in this function."""
    found: list[tuple[int, int]] = []
    for index, word in enumerate(data):
        if (word >> 26) != 0x23:
            continue
        base = (word >> 21) & 31
        field = word & 0xFFFF
        disp = field - 0x10000 if field & 0x8000 else field
        for prior in range(index - 1, max(-1, index - 12), -1):
            add = data[prior]
            if (add >> 26) != 0x09 or ((add >> 16) & 31) != base:
                continue
            src = (add >> 21) & 31
            lo = add & 0xFFFF
            lo = lo - 0x10000 if lo & 0x8000 else lo
            for lui_at in range(prior - 1, max(-1, prior - 8), -1):
                lui = data[lui_at]
                if (lui >> 26) != 0x0F or ((lui >> 16) & 31) != src:
                    continue
                addr = (((lui & 0xFFFF) << 16) + lo + disp) & 0xFFFFFFFF
                found.append((addr, base_pc + index * 4))
                break
            break
    return found


def _trace_entries() -> set[int]:
    if not ENTRIES.is_file():
        return set()
    found: set[int] = set()
    for line in ENTRIES.read_text(encoding="utf-8").splitlines():
        line = line.strip()
        if line.startswith("0x"):
            found.add(int(line, 16))
    return found


def _pointer_runs(exe: bytes, starts: list[int]) -> list[tuple[int, int]]:
    """Contiguous function-pointer words in the data image."""
    known = set(starts)
    runs: list[tuple[int, int]] = []
    guest = TEXT_END
    end = LOAD + (len(exe) - 0x800)
    run_lo: int | None = None
    run_hi = 0
    while guest + 4 <= end:
        word = _exe_word(exe, guest)
        if word in known:
            if run_lo is None:
                run_lo = guest
            run_hi = guest
        elif run_lo is not None:
            runs.append((run_lo, run_hi))
            run_lo = None
        guest += 4
    if run_lo is not None:
        runs.append((run_lo, run_hi))
    return runs


def _referenced_pointer_words(exe: bytes, spans: list[tuple[int, int, str]], starts: list[int]) -> set[int]:
    """Pointer words whose table is loaded or formed by code."""
    refs: set[int] = set()
    for start, end, _name in spans:
        body = _words(exe, start, end)
        for addr, _at in _formed_addresses(body, start):
            refs.add(addr)
        for addr, _at in _loaded_addresses(exe, body, start):
            refs.add(addr)
    good: set[int] = set()
    for lo, hi in _pointer_runs(exe, starts):
        if not any(lo <= addr <= hi for addr in refs):
            continue
        addr = lo
        while addr <= hi:
            good.add(addr)
            addr += 4
    return good


def propagate(existing: list[dict[str, str]]) -> list[dict[str, str]]:
    """Call-graph rules. They do not replace an earlier rule."""
    if not EXE.is_file():
        return []
    exe = EXE.read_bytes()
    spans = _spans()
    if not spans:
        return []
    known = {int(item["address"], 16): item for item in existing}
    names = {start: name for start, _end, name in spans}
    library = {addr for addr, item in known.items() if item["tag"] == "LIBRARY"}
    callees = _direct_callees(exe, spans)
    callbacks = _callback_targets(exe, spans, library)
    parent: dict[int, set[int]] = {}
    helper_lib: dict[int, str] = {}
    seen = set(library)
    queue = deque(library)

    def caller_library(addr: int) -> str:
        if addr in known:
            return known[addr]["library"] or "other"
        return helper_lib.get(addr, "other")

    while queue:
        current = queue.popleft()
        for nxt in callees[current]:
            if nxt == GAME_ROOT or nxt in callbacks or nxt in known:
                continue
            if nxt in seen:
                if nxt in helper_lib and helper_lib[nxt] != caller_library(current):
                    helper_lib[nxt] = "other"
                continue
            parent[nxt] = {current}
            helper_lib[nxt] = caller_library(current)
            seen.add(nxt)
            queue.append(nxt)
    rows: list[dict[str, str]] = []
    for addr, callers in parent.items():
        library_name = helper_lib[addr]
        caller = min(callers)
        rows.append({
            "address": f"0x{addr:08x}",
            "name": names[addr],
            "tag": "LIBRARY",
            "library": library_name,
            "confidence": "med",
            "evidence": (
                f"rule 5: direct callee of LIBRARY 0x{caller:08x}. "
                "Call-graph helper, not a stored callback."
            ),
        })
    blocked = set(library) | set(parent)
    game_from: dict[int, str] = {}
    game_queue = deque([GAME_ROOT])
    for addr, item in known.items():
        if item["tag"] == "GAME":
            game_queue.append(addr)
    for target, setters in callbacks.items():
        game_queue.append(target)
        if target not in known and target not in blocked:
            setter = min(setters)
            game_from[target] = (
                f"rule 5: pointer passed to LIBRARY 0x{setter:08x}. "
                "LIBRARY to GAME callback."
            )
    if GAME_ROOT not in known and GAME_ROOT not in blocked:
        game_from[GAME_ROOT] = (
            "rule 5: jal at 0x8007fae4 in entry_point. "
            "This is the game root, not a library helper."
        )
    starts = [start for start, _end, _name in spans]
    good_words = _referenced_pointer_words(exe, spans, starts)
    for off in range(0x800, len(exe) - 3, 4):
        guest = LOAD + (off - 0x800)
        if guest < TEXT_END or guest not in good_words:
            continue
        word = int.from_bytes(exe[off:off + 4], "little")
        func = _func_at(starts, word)
        if func is None or func in blocked or func in known:
            continue
        end = next((item[1] for item in spans if item[0] == func), func + 4)
        if not _code_entry(exe, func, end):
            continue
        if func not in game_from:
            game_from[func] = (
                f"rule 5: pointer word at 0x{guest:08x} in the data image."
            )
        game_queue.append(func)
    for func in _trace_entries():
        if func in blocked or func in known or func in game_from:
            continue
        end = next((item[1] for item in spans if item[0] == func), func + 4)
        if not _code_entry(exe, func, end):
            continue
        game_from[func] = "rule 5: jalr target in the stage-1 trace."
        game_queue.append(func)
    reached: set[int] = set()
    while game_queue:
        current = game_queue.popleft()
        if current in reached or current in blocked:
            continue
        if current in known and known[current]["tag"] == "LIBRARY":
            continue
        reached.add(current)
        span = next((item for item in spans if item[0] == current), None)
        extra: list[tuple[int, str]] = []
        if span is not None:
            body = _words(exe, span[0], span[1])
            for addr, at in _formed_addresses(body, span[0]):
                func = _func_at(starts, addr)
                if func is None:
                    continue
                end = next((item[1] for item in spans if item[0] == func), func + 4)
                if not _code_entry(exe, func, end):
                    continue
                extra.append((
                    func,
                    f"rule 5: address formed at 0x{at:08x} in 0x{current:08x}.",
                ))
            for addr, at in _loaded_addresses(exe, body, span[0]):
                word = _exe_word(exe, addr)
                func = _func_at(starts, word) if word is not None else None
                if func is not None and func == word:
                    end = next((item[1] for item in spans if item[0] == func), func + 4)
                    if not _code_entry(exe, func, end):
                        func = None
                if func is not None and func == word:
                    extra.append((
                        func,
                        f"rule 5: pointer table word at 0x{addr:08x} "
                        f"loaded at 0x{at:08x}.",
                    ))
                    for step in range(1, 64):
                        follow = _exe_word(exe, addr + step * 4)
                        nxt = _func_at(starts, follow) if follow is not None else None
                        if nxt is None or nxt != follow:
                            break
                        extra.append((
                            nxt,
                            f"rule 5: pointer table word at 0x{addr + step * 4:08x} "
                            f"beside the load at 0x{at:08x}.",
                        ))
        for nxt in callees.get(current, ()):
            extra.append((
                nxt,
                f"rule 5: direct call from 0x{current:08x}, "
                f"reached from 0x{GAME_ROOT:08x}.",
            ))
        for nxt, evidence in extra:
            if nxt not in reached:
                game_queue.append(nxt)
                if nxt not in game_from and nxt not in known and nxt not in blocked:
                    game_from[nxt] = evidence
    for addr, evidence in game_from.items():
        if addr in known or addr in blocked or addr not in names:
            continue
        rows.append({
            "address": f"0x{addr:08x}",
            "name": names[addr],
            "tag": "GAME",
            "library": "",
            "confidence": "med",
            "evidence": evidence,
        })
    claimed = {int(item["address"], 16) for item in rows} | set(known)
    for start, _end, name in spans:
        if start in claimed:
            continue
        rows.append({
            "address": f"0x{start:08x}",
            "name": name,
            "tag": "UNKNOWN",
            "library": "",
            "confidence": "low",
            "evidence": (
                "rule 5: not a library helper and not reached from "
                f"0x{GAME_ROOT:08x} by a direct call or a callback registration."
            ),
        })
    return rows


def glabel_starts() -> list[tuple[int, str]]:
    if not TEXT.is_file():
        return []
    lines = TEXT.read_text(encoding="utf-8", errors="replace").splitlines()
    label = re.compile(r"^glabel\s+(\S+)")
    vram = re.compile(r"/\*\s+[0-9A-Fa-f]+\s+([0-9A-Fa-f]+)")
    found: list[tuple[int, str]] = []
    for index, line in enumerate(lines):
        match = label.match(line)
        if not match:
            continue
        for follow in lines[index + 1:index + 8]:
            addr = vram.search(follow)
            if addr:
                found.append((int(addr.group(1), 16), match.group(1)))
                break
    return found


def apply_bios_stubs(found: list[dict[str, str]]) -> None:
    if not EXE.is_file():
        raise SystemExit(f"missing {EXE}")
    capstone = _capstone()
    exe = EXE.read_bytes()
    md = capstone.Cs(capstone.CS_ARCH_MIPS, capstone.CS_MODE_MIPS32 + capstone.CS_MODE_LITTLE_ENDIAN)
    bios = load_bios()
    for item in found:
        addr = int(item["address"], 16)
        # An SDK name outranks the stub pattern at the same address.
        if item["evidence"].startswith("rule 1"):
            continue
        call = stub_call(md, exe, addr)
        if call is None:
            continue
        tab, num = call
        published = bios.get((tab, num), "")
        item["tag"] = "LIBRARY"
        item["library"] = "bios_stub"
        item["confidence"] = "high"
        gate = {"A": 0xA0, "B": 0xB0, "C": 0xC0}[tab]
        named = f" psx-spx {tab}({num:02X}h) {published}." if published else f" psx-spx has no {tab}({num:02X}h) name in config/bios_functions.txt."
        item["evidence"] = (
            f"rule 2: capstone sets t2 to 0x{gate:02X}, t1 to 0x{num:02X}, and jr t2."
            + named
        )
    known = {int(item["address"], 16) for item in found}
    used = {item["name"] for item in found}
    for addr, label in glabel_starts():
        if addr in known:
            continue
        call = stub_call(md, exe, addr)
        if call is None:
            continue
        tab, num = call
        published = bios.get((tab, num), "")
        name = published or f"bios_{tab.lower()}_{num:02x}"
        if name in used:
            name = f"{name}_{addr:08x}"
        used.add(name)
        gate = {"A": 0xA0, "B": 0xB0, "C": 0xC0}[tab]
        named = f" psx-spx {tab}({num:02X}h) {published}." if published else f" psx-spx has no {tab}({num:02X}h) name in config/bios_functions.txt."
        found.append({
            "address": f"0x{addr:08x}",
            "name": name,
            "tag": "LIBRARY",
            "library": "bios_stub",
            "confidence": "high",
            "evidence": f"rule 2: capstone sets t2 to 0x{gate:02X}, t1 to 0x{num:02X}, and jr t2." + named,
        })
    found.sort(key=lambda item: int(item["address"], 16))


def main() -> int:
    found = rows()
    write(found)
    print(f"tags {len(found)}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
