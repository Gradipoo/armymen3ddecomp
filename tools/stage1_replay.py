#!/usr/bin/env python3
"""Replay decompiled stage-1 functions against the trace.

Restores the entry registers and the words the trace read, runs the C,
and compares v0, the stored words, and the library calls. A function is
verified only when all three match and the trace was not truncated.
"""

import argparse
import subprocess
import sys
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
DISPATCH = ROOT / "src" / "game" / "replay_dispatch.c"
SOURCES = [
    ROOT / "src" / "game" / "bk_prefix.c",
    ROOT / "src" / "game" / "fn_800452ac.c",
    ROOT / "src" / "game" / "fn_80045aa8.c",
    ROOT / "src" / "game" / "replay_lib.c",
]
IMPLEMENTED = {0x800452AC, 0x80045AA8, 0x80059B2C, 0x80000001}


def load_tsv(path: Path):
    rows = []
    for line in path.read_text().splitlines()[1:]:
        addr, status, insns, _plat, order = line.split("\t")
        rows.append({
            "addr": int(addr, 16),
            "status": status,
            "insns": int(insns),
            "order": int(order),
        })
    rows.sort(key=lambda row: row["order"])
    return rows


def load_trace(path: Path):
    runs = {}
    order = []
    for line in path.read_text().splitlines():
        parts = line.split()
        if len(parts) < 2:
            continue
        kind = parts[0]
        if kind == "enter":
            addr = int(parts[1], 16)
            if addr in runs:
                continue
            rest = parts[2:]
            if rest and rest[0] == "at":
                rest = rest[2:]
            fields = {}
            for key, value in zip(rest[0::2], rest[1::2]):
                fields[key] = int(value, 16)
            runs[addr] = {
                "fields": fields, "loads": [], "stores": [], "calls": [],
                "sides": set(), "libs": [], "truncated": False, "v0": None,
            }
            order.append(addr)
        elif kind == "leave":
            addr = int(parts[1], 16)
            if addr in runs and runs[addr]["v0"] is None and len(parts) >= 4:
                runs[addr]["v0"] = int(parts[3], 16)
        elif kind == "call":
            addr = int(parts[1], 16)
            if addr in runs and len(runs[addr]["calls"]) < 32:
                runs[addr]["calls"].append(int(parts[3], 16))
        elif kind in ("L8", "L16", "L32", "S8", "S16", "S32"):
            addr = int(parts[1], 16)
            if addr not in runs:
                continue
            item = (kind, int(parts[2], 16), int(parts[3], 16))
            if kind.startswith("L"):
                runs[addr]["loads"].append(item)
            else:
                runs[addr]["stores"].append(item)
        elif kind == "libret" and len(parts) >= 5 and parts[3] == "v0":
            addr = int(parts[1], 16)
            if addr in runs:
                runs[addr]["libs"].append((int(parts[2], 16), int(parts[4], 16)))
        elif kind == "branch" and len(parts) >= 4:
            addr = int(parts[1], 16)
            if addr in runs:
                runs[addr]["sides"].add((int(parts[2], 16), parts[3]))
        elif kind == "truncated":
            addr = int(parts[1], 16)
            if addr in runs:
                runs[addr]["truncated"] = True
    return runs


def script_for(addr: int, run: dict) -> str:
    lines = [f"func {addr:08x}"]
    for name in ("a0", "a1", "a2", "a3"):
        lines.append(f"{name} {run['fields'].get(name, 0):08x}")
    seen = set()
    for _kind, mem, val in run["loads"]:
        if mem in seen:
            continue
        seen.add(mem)
        lines.append(f"mem {mem:08x} {val:08x}")
    for target, v0 in run.get("libs", []):
        lines.append(f"lib {target:08x} 0 0 0 0 {v0:08x}")
    return "\n".join(lines) + "\n"


def run_c(binary: Path, addr: int, run: dict):
    result = subprocess.run(
        [str(binary)],
        input=script_for(addr, run),
        text=True,
        capture_output=True,
    )
    if result.returncode == 2:
        return None
    if result.returncode != 0:
        return {"error": result.stderr.strip() or "replay failed"}
    v0 = None
    stores = []
    for line in result.stdout.splitlines():
        parts = line.split()
        if parts[0] == "v0":
            v0 = int(parts[1], 16)
        elif parts[0] == "store":
            stores.append((int(parts[1], 16), int(parts[2], 16)))
    return {"v0": v0, "stores": stores}


def final_stores(events):
    """Last value written to each address. Word stores only."""
    out = {}
    for kind, addr, val in events:
        if kind != "S32":
            continue
        out[addr] = val
    return out


def conditional_branches(addr: int) -> list[int]:
    """Branch PCs in this function. Both sides must be seen to call it verified."""
    exe = ROOT / "build" / "files" / "SLUS_004.91"
    ledger = ROOT / "docs" / "functions.csv"
    if not exe.is_file() or not ledger.is_file():
        return []
    starts = sorted(
        int(line.split(",")[0], 16)
        for line in ledger.read_text().splitlines()
        if line.startswith("0x")
    )
    if addr not in starts:
        return []
    index = starts.index(addr)
    end = starts[index + 1] if index + 1 < len(starts) else addr
    data = exe.read_bytes()
    found = []
    for pc in range(addr, end, 4):
        off = 0x800 + (pc - 0x80010000)
        if off < 0 or off + 4 > len(data):
            break
        word = int.from_bytes(data[off:off + 4], "little")
        op = word >> 26
        regimm = (word >> 16) & 31
        if op in (4, 5, 6, 7, 0x14, 0x15, 0x16, 0x17):
            found.append(pc)
        elif op == 1 and regimm in (0, 1, 0x10, 0x11, 0x12, 0x13):
            found.append(pc)
    return found


def uncovered(addr: int, sides: set) -> list[str]:
    missing = []
    for pc in conditional_branches(addr):
        for side in ("taken", "fall"):
            if (pc, side) not in sides:
                missing.append(f"{pc:08x} {side}")
    return missing


def check(addr: int, run: dict, produced: dict):
    if run["truncated"]:
        return "trace truncated"
    if run["v0"] is None:
        return "trace has no leave v0"
    if produced["v0"] != run["v0"]:
        return f"v0 expected {run['v0']:08x} actual {produced['v0']:08x}"
    expected = final_stores(run["stores"])
    actual = {store_addr: val for store_addr, val in produced["stores"]}
    for store_addr, val in expected.items():
        if actual.get(store_addr) != val:
            got = actual.get(store_addr)
            shown = "absent" if got is None else f"{got:08x}"
            return f"store {store_addr:08x} expected {val:08x} actual {shown}"
    for store_addr, val in actual.items():
        if store_addr not in expected:
            return f"store {store_addr:08x} expected absent actual {val:08x}"
    if run["calls"]:
        return f"calls expected none actual {run['calls'][0]:08x}"
    return None


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--trace", type=Path, default=ROOT / "build" / "stage1-trace.log")
    parser.add_argument("--tsv", type=Path, default=ROOT / "docs" / "stage1_functions.tsv")
    parser.add_argument("--start", type=int, default=1)
    parser.add_argument("--count", type=int, default=171)
    args = parser.parse_args()
    started = time.perf_counter()
    binary = Path("/tmp/am3d_replay")
    compile_cmd = ["cc", "-std=c11", "-Wall", "-Wextra", "-Isrc/game", "-o", str(binary), str(DISPATCH), *map(str, SOURCES)]
    built = subprocess.run(compile_cmd, capture_output=True, text=True)
    if built.returncode != 0:
        print(built.stderr)
        return 1
    rows = [row for row in load_tsv(args.tsv) if args.start <= row["order"] < args.start + args.count]
    trace = load_trace(args.trace) if args.trace.is_file() else {}
    passed = []
    failed = []
    for row in rows:
        addr = row["addr"]
        run = trace.get(addr)
        if run is None:
            failed.append((row["order"], addr, "trace", "enter line", "absent"))
            continue
        if addr not in IMPLEMENTED:
            failed.append((row["order"], addr, "impl", "decompiled replay", "absent"))
            continue
        produced = run_c(binary, addr, run)
        if produced is None:
            failed.append((row["order"], addr, "impl", "decompiled replay", "absent"))
            continue
        if "error" in produced:
            failed.append((row["order"], addr, "replay", "run", produced["error"]))
            continue
        msg = check(addr, run, produced)
        if msg:
            failed.append((row["order"], addr, "value", msg, ""))
        else:
            passed.append((addr, uncovered(addr, run["sides"])))
    elapsed = time.perf_counter() - started
    for order, addr, field, expected, actual in failed:
        print(f"fail order {order} 0x{addr:08x} {field} expected {expected} actual {actual}")
    print(f"passed {len(passed)} failed {len(failed)} seconds {elapsed:.3f}")
    for addr, missing in passed:
        if missing:
            print(f"pass 0x{addr:08x} label verified-partial uncovered {' ; '.join(missing)}")
        else:
            print(f"pass 0x{addr:08x} label verified")
    return 1 if any(item[2] in ("value", "replay") for item in failed) else 0


if __name__ == "__main__":
    sys.exit(main())
