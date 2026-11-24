#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Write the high-confidence function tags.

Rule 1: every name in tools/sdk_names.txt is LIBRARY. The library bucket
comes from the PsyQ name. Rule 3: the PS-X EXE initial PC executes
lui of 0x1f80, so it is library startup, not game code. The DMA callback
fn_8007466c does not touch 0x1f80 or cop2 in the splat span
0x8007466c through 0x80074b4c, so it is GAME.

    python3 tools/tag_functions.py
"""

from __future__ import annotations

import csv
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
NAMES = ROOT / "tools" / "sdk_names.txt"
TAGS = ROOT / "config" / "function_tags.csv"
LEDGER = ROOT / "docs" / "functions.csv"
SUFFIX = re.compile(r"_8[0-9a-f]{7}$")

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
    "strlen", "strncmp", "strncpy", "strrchr", "todigit", "printf", "prnt",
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
        "evidence": "rule 3: capstone lui $a0/$a1, 0x1f80 at 0x8007fa10; PsyQ startup, not game code",
    })
    found.append({
        "address": "0x8007466c",
        "name": "fn_8007466c",
        "tag": "GAME",
        "library": "",
        "confidence": "high",
        "evidence": "symbol file and call-8007466c.md; capstone 0x8007466c-0x80074b4c has no 0x1f80 or cop2",
    })
    found.sort(key=lambda item: int(item["address"], 16))
    return found


def write(found: list[dict[str, str]]) -> None:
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
                "status": "",
                "tag": item["tag"],
                "library": item["library"],
                "confidence": item["confidence"],
                "notes": item["evidence"],
            })


def main() -> int:
    found = rows()
    write(found)
    print(f"tags {len(found)}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
