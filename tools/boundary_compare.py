"""Align retail and translated function-entry traces.

One retail run and one translated run. The first differing field is the
report. A match with the disassembly is not an input to this tool.
"""

from __future__ import annotations

import argparse
from pathlib import Path


FIELDS = ("a0", "a1", "a2", "a3", "sp", "ra")


def parse_enters(text: str) -> list[dict[str, str]]:
    rows = []
    for line in text.splitlines():
        if not line.startswith("enter "):
            continue
        fields = {}
        for part in line.split()[1:]:
            if "=" not in part:
                continue
            key, value = part.split("=", 1)
            fields[key] = value.lower()
        if "addr" in fields:
            rows.append(fields)
    return rows


def first_mismatch(
    retail: list[dict[str, str]],
    translated: list[dict[str, str]],
    watch: list[str],
) -> str | None:
    """Return the first watched call, in trace order, that differs.

    Occurrence N of an address is the Nth time that address appears.
    A later call that one side never reaches is a discrepancy. The first
    matching entries do not hide it.
    """
    watched = {addr.lower() for addr in watch}
    retail_rows = [row for row in retail if row["addr"] in watched]
    trans_rows = [row for row in translated if row["addr"] in watched]
    for index, (left, right) in enumerate(zip(retail_rows, trans_rows)):
        if left["addr"] != right["addr"]:
            return (
                f"order retail={left['addr']} translated={right['addr']} "
                f"index={index}"
            )
        for field in FIELDS:
            if field not in left or field not in right:
                continue
            if left[field] != right[field]:
                return (
                    f"field {field} addr={left['addr']} "
                    f"retail={left[field]} translated={right[field]}"
                )
    if len(trans_rows) > len(retail_rows):
        extra = trans_rows[len(retail_rows)]
        return f"retail-missing {extra['addr']}"
    if len(retail_rows) > len(trans_rows):
        extra = retail_rows[len(trans_rows)]
        return f"translated-missing {extra['addr']}"
    return None


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="First boundary mismatch.")
    parser.add_argument("--retail", type=Path, required=True)
    parser.add_argument("--translated", type=Path, required=True)
    parser.add_argument("--watch", type=Path, required=True)
    args = parser.parse_args(argv)
    watch = [
        line.strip()
        for line in args.watch.read_text(encoding="utf-8").splitlines()
        if line.strip() and not line.startswith("#")
    ]
    mismatch = first_mismatch(
        parse_enters(args.retail.read_text(encoding="utf-8")),
        parse_enters(args.translated.read_text(encoding="utf-8")),
        watch,
    )
    if mismatch is None:
        print("boundaries match")
        return 0
    print(mismatch)
    return 1


if __name__ == "__main__":
    raise SystemExit(main())
