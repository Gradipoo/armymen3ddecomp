#!/usr/bin/env python3
"""Replay decompiled stage-1 functions against the trace.

Restores the entry registers and the words the trace read, runs the C,
and compares v0, the stored words, and the library calls. A function is
verified only when all three match and the trace was not truncated.
"""

import argparse
import subprocess
import sys
import tempfile
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
DISPATCH = ROOT / "src" / "game" / "replay_dispatch.c"
SOURCES = [
    ROOT / "src" / "game" / "bk_prefix.c",
    ROOT / "src" / "game" / "card_sync_wait.c",
    ROOT / "src" / "game" / "fn_800452ac.c",
    ROOT / "src" / "game" / "fn_80045aa8.c",
    ROOT / "src" / "game" / "replay_lib.c",
]
VSYNC = 0x8008549C
MEMCARD_SYNC = 0x8008EF2C
CARD_SYNC_WAIT = 0x80059A9C
IMPLEMENTED = {0x800452AC, 0x80045AA8, CARD_SYNC_WAIT, 0x80059B2C, 0x80000001}
SEMANTIC_ARGS = {VSYNC: ("a0",), MEMCARD_SYNC: ("a0", "a1", "a2")}


def load_tsv(path: Path):
    rows = []
    for line in path.read_text().splitlines()[1:]:
        parts = line.split("\t")
        addr, status, insns, _plat, order = parts[:5]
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
    trace_format = 1
    for line in path.read_text().splitlines():
        parts = line.split()
        if len(parts) < 2:
            continue
        kind = parts[0]
        if kind == "trace_format":
            trace_format = int(parts[1])
        elif kind == "enter":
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
                "trace_error": None, "trace_format": trace_format,
            }
            order.append(addr)
        elif kind == "leave":
            addr = int(parts[1], 16)
            if addr in runs and runs[addr]["v0"] is None and len(parts) >= 4:
                runs[addr]["v0"] = int(parts[3], 16)
        elif kind == "call":
            addr = int(parts[1], 16)
            if addr in runs:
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
        elif kind == "libret":
            addr = int(parts[1], 16)
            if addr not in runs:
                continue
            run = runs[addr]
            if len(parts) < 5 or len(parts) % 2 == 0:
                run["trace_error"] = "invalid library return record"
                continue
            fields = dict(zip(parts[3::2], parts[4::2]))
            target = int(parts[2], 16)
            try:
                required = (*SEMANTIC_ARGS.get(target, ()), "v0")
                if not all(name in fields for name in required):
                    raise ValueError("missing field")
                run["libs"].append({
                    "target": target,
                    "arg": [int(fields.get(name, "0"), 16) for name in ("a0", "a1", "a2", "a3")],
                    "v0": int(fields["v0"], 16),
                    "outs": [],
                })
            except ValueError:
                run["trace_error"] = f"incomplete library return for {target:08x}"
        elif kind == "out":
            addr = int(parts[1], 16)
            if addr not in runs:
                continue
            run = runs[addr]
            if not run["libs"] or len(parts) < 6:
                run["trace_error"] = "library output without a complete return"
                continue
            lib = run["libs"][-1]
            if int(parts[2], 16) != lib["target"]:
                run["trace_error"] = "library output target does not match its return"
                continue
            if lib["target"] == VSYNC and run["trace_format"] == 1:
                # The older collector labeled private callee stack writes as outputs.
                continue
            try:
                blob = bytes.fromhex(parts[5])
                if len(parts) != 6 or int(parts[4], 16) != 4 or len(blob) != 4:
                    raise ValueError("output is not a complete word")
                lib["outs"].append((int(parts[3], 16), int.from_bytes(blob, "little")))
            except ValueError:
                run["trace_error"] = "library output is not a complete 32-bit word"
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
    for lib in run.get("libs", []):
        arg = lib["arg"]
        lines.append(
            f"lib {lib['target']:08x} {arg[0]:08x} {arg[1]:08x} {arg[2]:08x} "
            f"{arg[3]:08x} {lib['v0']:08x}"
        )
        for guest, word in lib["outs"]:
            lines.append(f"out {guest:08x} {word:08x}")
    return "\n".join(lines) + "\n"


def run_c(binary: Path, addr: int, run: dict):
    try:
        result = subprocess.run(
            [str(binary)], input=script_for(addr, run), text=True,
            capture_output=True, timeout=10,
        )
    except subprocess.TimeoutExpired:
        return {"error": "replay timed out"}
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


def final_stores(addr, run):
    """Final visible word values, including supported library outputs."""
    out = {}
    stores = run["stores"]
    if addr == CARD_SYNC_WAIT:
        # Five matching save/restore words are private to the guest ABI frame.
        saved = stores[:5]
        if len(saved) == 5:
            base = saved[0][1]
            saved_addresses = [base + offset for offset in (0, 8, 12, 16, 4)]
            restores = [("L32", where, value) for _, where, value in
                        (saved[index] for index in (3, 2, 1, 4, 0))]
            if (all(kind == "S32" for kind, _, _ in saved) and
                    [where for _, where, _ in saved] == saved_addresses and
                    not set(saved_addresses).intersection(run["fields"].get(name) for name in ("a1", "a2")) and
                    restores == run["loads"]):
                stores = stores[5:]
        for lib in run["libs"]:
            out.update(lib["outs"])
    for kind, addr, val in stores:
        if kind != "S32":
            continue
        out[addr] = val
    return out


def conditional_branches(addr: int) -> list[int] | None:
    """Branch PCs in this function. Both sides must be seen to call it verified."""
    exe = ROOT / "build" / "files" / "SLUS_004.91"
    ledger = ROOT / "docs" / "functions.csv"
    if not exe.is_file() or not ledger.is_file():
        return None
    starts = sorted(
        int(line.split(",")[0], 16)
        for line in ledger.read_text().splitlines()
        if line.startswith("0x")
    )
    if addr not in starts:
        return None
    index = starts.index(addr)
    if index + 1 >= len(starts):
        return None
    end = starts[index + 1]
    data = exe.read_bytes()
    found = []
    for pc in range(addr, end, 4):
        off = 0x800 + (pc - 0x80010000)
        if off < 0 or off + 4 > len(data):
            return None
        word = int.from_bytes(data[off:off + 4], "little")
        op = word >> 26
        regimm = (word >> 16) & 31
        if op in (4, 5, 6, 7, 0x14, 0x15, 0x16, 0x17):
            found.append(pc)
        elif op == 1 and regimm in (0, 1, 0x10, 0x11, 0x12, 0x13):
            found.append(pc)
    return found


def uncovered(addr: int, sides: set) -> list[str] | None:
    missing = []
    branches = conditional_branches(addr)
    if branches is None:
        return None
    for pc in branches:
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
    expected = final_stores(addr, run)
    actual = {store_addr: val for store_addr, val in produced["stores"]}
    for store_addr, val in expected.items():
        if actual.get(store_addr) != val:
            got = actual.get(store_addr)
            shown = "absent" if got is None else f"{got:08x}"
            return f"store {store_addr:08x} expected {val:08x} actual {shown}"
    for store_addr, val in actual.items():
        if store_addr not in expected:
            return f"store {store_addr:08x} expected absent actual {val:08x}"
    return None


def validate_calls(addr, run):
    if run["trace_error"]:
        return run["trace_error"]
    calls = run["calls"]
    returns = [lib["target"] for lib in run["libs"]]
    if calls == returns:
        return None
    # The archived card wait trace capped call sites at 32, before the return recorder.
    if (addr == CARD_SYNC_WAIT and run["trace_format"] == 1 and len(calls) == 32
            and calls == returns[:32]):
        return None
    return "library call sites and returns differ in count or order"


def replay_batch(args, binary: Path) -> int:
    started = time.perf_counter()
    compile_cmd = ["cc", "-std=c11", "-Wall", "-Wextra", "-o", str(binary),
                   str(DISPATCH), *map(str, SOURCES)]
    try:
        built = subprocess.run(compile_cmd, cwd=ROOT, capture_output=True, text=True, timeout=45)
    except subprocess.TimeoutExpired:
        print("replay compiler timed out", file=sys.stderr)
        return 1
    if built.returncode != 0:
        print(built.stderr)
        return 1
    stop = args.start + args.count if args.count is not None else None
    rows = [row for row in load_tsv(args.tsv)
            if args.start <= row["order"] and (stop is None or row["order"] < stop)]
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
        call_error = validate_calls(addr, run)
        if call_error:
            failed.append((row["order"], addr, "replay", "complete library trace", call_error))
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
        if missing is None:
            print(f"pass 0x{addr:08x} label verified-partial branch inventory unavailable")
        elif missing:
            print(f"pass 0x{addr:08x} label verified-partial uncovered {' ; '.join(missing)}")
        else:
            print(f"pass 0x{addr:08x} label verified")
    return 1 if any(item[2] in ("value", "replay") for item in failed) else 0


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--trace", type=Path, default=ROOT / "build" / "stage1-trace.log")
    parser.add_argument("--tsv", type=Path, default=ROOT / "docs" / "stage1_functions.tsv")
    parser.add_argument("--start", type=int, default=1)
    parser.add_argument("--count", type=int, help="replay all rows from --start by default")
    args = parser.parse_args()
    with tempfile.TemporaryDirectory(prefix="am3d-stage1-") as work_dir:
        executable = "replay.exe" if sys.platform == "win32" else "replay"
        return replay_batch(args, Path(work_dir) / executable)


if __name__ == "__main__":
    sys.exit(main())
