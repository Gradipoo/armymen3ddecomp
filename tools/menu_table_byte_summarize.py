#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Summarize PCSX menu table-byte capture JSONL under build/coordination/."""

from __future__ import annotations

import argparse
import json
import sys
from collections import Counter
from pathlib import Path


def load_hits(path: Path) -> list[dict]:
    hits: list[dict] = []
    if not path.is_file():
        return hits
    for line in path.read_text(encoding="utf-8", errors="replace").splitlines():
        line = line.strip()
        if not line:
            continue
        try:
            hits.append(json.loads(line))
        except json.JSONDecodeError:
            continue
    return hits


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "run_dir",
        type=Path,
        help="capture run directory containing hits.jsonl",
    )
    args = parser.parse_args()
    hits_path = args.run_dir / "hits.jsonl"
    hits = load_hits(hits_path)
    if not hits:
        print(f"no hits in {hits_path}", file=sys.stderr)
        return 1

    by_site: dict[str, list[dict]] = {}
    for row in hits:
        by_site.setdefault(row.get("site", "?"), []).append(row)

    print(f"run: {args.run_dir.resolve()}")
    print(f"total_hits: {len(hits)}")
    for site in sorted(by_site):
        rows = by_site[site]
        print(f"\n{site} ({len(rows)} samples)")
        if site == "0x80064f1c":
            bytes_ = Counter(r.get("first_byte", "?") for r in rows)
            branch = Counter(r.get("branch", "?") for r in rows)
            print("  first_byte:", dict(sorted(bytes_.items())))
            print("  branch:", dict(sorted(branch.items())))
        elif site == "0x80064f34":
            bytes_ = Counter(r.get("second_byte", "?") for r in rows)
            branch = Counter(r.get("branch", "?") for r in rows)
            print("  second_byte:", dict(sorted(bytes_.items())))
            print("  branch:", dict(sorted(branch.items())))
        frames = [r.get("frame") for r in rows if isinstance(r.get("frame"), int)]
        if frames:
            print(f"  frame_range: {min(frames)} .. {max(frames)}")
        s2 = Counter(r.get("s2") for r in rows)
        if len(s2) <= 8:
            print("  s2:", dict(sorted(s2.items(), key=lambda kv: str(kv[0]))))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())