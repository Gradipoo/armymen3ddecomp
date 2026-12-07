#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Join SDK names, function tags, sizes, and the progress ledger.

The name table is tools/sdk_names.txt. Tags are config/function_tags.csv.
Sizes are docs/research/re/game-functions.tsv. Status is
docs/function-progress.tsv. A name in the SDK table is confirmed. A LIBRARY
tag without that name is probable. libc is reported apart from the other
SDK libraries. This does not read the disc.

    python3 tools/sdk_report.py
    python3 tools/sdk_report.py --around 0x8008c23c --bytes 4096
"""

from __future__ import annotations

import argparse
import csv
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
NAMES = ROOT / "tools" / "sdk_names.txt"
TAGS = ROOT / "config" / "function_tags.csv"
INVENTORY = ROOT / "docs" / "research" / "re" / "game-functions.tsv"
LEDGER = ROOT / "docs" / "function-progress.tsv"


def load_names(path: Path) -> dict[int, str]:
    rows: dict[int, str] = {}
    for raw in path.read_text(encoding="utf-8").splitlines():
        line = raw.split("#", 1)[0].strip()
        if not line:
            continue
        addr_text, name = line.split()
        rows[int(addr_text, 16)] = name
    return rows


def load_tags(path: Path) -> dict[int, dict[str, str]]:
    with path.open(encoding="utf-8", newline="") as handle:
        return {int(row["address"], 16): row for row in csv.DictReader(handle)}


def load_inventory(path: Path) -> dict[int, int]:
    sizes: dict[int, int] = {}
    with path.open(encoding="utf-8", newline="") as handle:
        for row in csv.DictReader(handle, delimiter="\t"):
            sizes[int(row["address"], 16)] = int(row["size"])
    return sizes


def load_ledger(path: Path) -> dict[int, str]:
    if not path.is_file():
        return {}
    with path.open(encoding="utf-8", newline="") as handle:
        return {int(row["address"], 16): row["status"] for row in csv.DictReader(handle, delimiter="\t")}


def classify(sdk_name: str, tag: str, library: str) -> str:
    if sdk_name and library == "libc":
        return "standard_c"
    if sdk_name and tag == "LIBRARY":
        return "confirmed_sdk"
    if tag == "LIBRARY":
        return "probable_sdk"
    if tag == "GAME":
        return "game"
    return "unidentified"


def rows() -> list[dict[str, str]]:
    names = load_names(NAMES)
    tags = load_tags(TAGS)
    sizes = load_inventory(INVENTORY)
    status = load_ledger(LEDGER)
    addresses = set(names) | set(tags) | set(sizes)
    out = []
    for addr in sorted(addresses):
        tag_row = tags.get(addr, {})
        sdk_name = names.get(addr, "")
        library = tag_row.get("library", "")
        tag = tag_row.get("tag", "")
        out.append({
            "address": f"0x{addr:08x}",
            "size": str(sizes.get(addr, "")),
            "sdk_name": sdk_name,
            "library": library,
            "tag": tag,
            "confidence": tag_row.get("confidence", ""),
            "status": status.get(addr, ""),
            "class": classify(sdk_name, tag, library),
        })
    return out


def summary(items: list[dict[str, str]]) -> None:
    counts: dict[str, int] = {}
    libraries: dict[str, int] = {}
    for item in items:
        counts[item["class"]] = counts.get(item["class"], 0) + 1
        if item["library"]:
            libraries[item["library"]] = libraries.get(item["library"], 0) + 1
    print("class")
    for key in ("confirmed_sdk", "probable_sdk", "standard_c", "game", "unidentified"):
        print(f"{key}\t{counts.get(key, 0)}")
    print("library")
    for key in sorted(libraries):
        print(f"{key}\t{libraries[key]}")


def detail(items: list[dict[str, str]], start: int, span: int) -> None:
    print("address\tsize\tsdk_name\tlibrary\ttag\tconfidence\tstatus\tclass")
    for item in items:
        addr = int(item["address"], 16)
        if start <= addr < start + span:
            print("\t".join(item[key] for key in (
                "address", "size", "sdk_name", "library", "tag", "confidence", "status", "class")))


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--around", default="")
    parser.add_argument("--bytes", type=int, default=4096)
    args = parser.parse_args(argv)
    items = rows()
    if args.around:
        detail(items, int(args.around, 16), args.bytes)
    else:
        summary(items)
    return 0


if __name__ == "__main__":
    sys.exit(main())
