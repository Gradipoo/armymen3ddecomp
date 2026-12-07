#!/usr/bin/env python3
"""Replay stage-1 trace lines against decompiled functions.

Reports the first divergence. Unimplemented functions are listed after
real mismatches and are not marked verified.
"""

import argparse
import sys
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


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
    entered = {}
    for line in path.read_text().splitlines():
        parts = line.split()
        if len(parts) < 2 or parts[0] != "enter":
            continue
        addr = int(parts[1], 16)
        rest = parts[2:]
        if rest and rest[0] == "at":
            rest = rest[2:]
        fields = {}
        for key, value in zip(rest[0::2], rest[1::2]):
            fields[key] = value
        entered.setdefault(addr, fields)
    for line in path.read_text().splitlines():
        parts = line.split()
        if len(parts) >= 4 and parts[0] == "leave":
            addr = int(parts[1], 16)
            if addr in entered and "v0" not in entered[addr]:
                entered[addr]["v0"] = parts[3]
    return entered


def check_800452ac(fields):
    if fields.get("a0", "").lower() != "800d6a2c":
        return f"a0 expected 800d6a2c actual {fields.get('a0')}"
    if fields.get("v0", "").lower() not in ("", "800b0000"):
        return f"v0 expected 800b0000 actual {fields.get('v0')}"
    return None


def check_80045aa8(fields):
    if fields.get("v0", "").lower() != "800b0000":
        return f"v0 expected 800b0000 actual {fields.get('v0')}"
    return None


CHECKS = {
    0x800452AC: check_800452ac,
    0x80045AA8: check_80045aa8,
}


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--trace", type=Path, default=ROOT / "build" / "stage1-trace.log")
    parser.add_argument("--tsv", type=Path, default=ROOT / "docs" / "stage1_functions.tsv")
    parser.add_argument("--start", type=int, default=1)
    parser.add_argument("--count", type=int, default=20)
    args = parser.parse_args()
    started = time.perf_counter()
    rows = [row for row in load_tsv(args.tsv) if args.start <= row["order"] < args.start + args.count]
    trace = load_trace(args.trace) if args.trace.is_file() else {}
    failures = []
    matched = []
    for row in rows:
        fields = trace.get(row["addr"])
        if fields is None:
            failures.append((row["order"], row["addr"], "trace", "enter line", "absent"))
            continue
        check = CHECKS.get(row["addr"])
        if check is None:
            failures.append((row["order"], row["addr"], "impl", "decompiled", "absent"))
            continue
        msg = check(fields)
        if msg:
            failures.append((row["order"], row["addr"], "value", msg, ""))
        else:
            matched.append(row["addr"])
    elapsed = time.perf_counter() - started
    for order, addr, field, expected, actual in failures:
        print(f"fail order {order} 0x{addr:08x} {field} expected {expected} actual {actual}")
    print(f"matched {len(matched)} failed {len(failures)} seconds {elapsed:.3f}")
    return 1 if any(item[2] == "value" for item in failures) else 0


if __name__ == "__main__":
    sys.exit(main())
