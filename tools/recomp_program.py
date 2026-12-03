# SPDX-License-Identifier: GPL-3.0-or-later
"""Generate the catalog dispatch and its translation units under build/."""

import argparse
import csv
import sys
from pathlib import Path

from recomp_pilot import ROOT, decl_source, load_translator, write_if_changed


def read_catalog(path: Path, image) -> list[int]:
    starts = set()
    with path.open(encoding="utf-8-sig", newline="") as handle:
        rows = csv.DictReader(handle)
        if "address" not in (rows.fieldnames or []):
            raise ValueError(f"{path}: expected an address column")
        for row in rows:
            try:
                addr = int(row["address"], 16)
            except (TypeError, ValueError) as exc:
                raise ValueError(f"{path}:{rows.line_num}: malformed address") from exc
            if not image.in_text(addr):
                raise ValueError(f"{path}:{rows.line_num}: invalid image address 0x{addr:08x}")
            if addr in starts:
                raise ValueError(f"{path}:{rows.line_num}: duplicate address 0x{addr:08x}")
            starts.add(addr)
    if not starts:
        raise ValueError(f"{path}: empty catalog")
    return sorted(starts)


def validate_direct_targets(translator, image, ranges, starts: set[int]) -> None:
    for start, end in ranges:
        for site, word, target in translator.cfg_edges(image, start, end):
            if target is None or target in starts or target in translator.BIOS:
                continue
            if translator.op_of(word) == 0x03 or not start <= target < end:
                raise ValueError(f"unresolved direct target 0x{target:08x} at 0x{site:08x}")


def dispatch_source(starts: list[int]) -> str:
    cases = "\n".join(f"    case 0x{addr:08x}u: return F_{addr:08x};" for addr in starts)
    return f"""#include "program.hpp"

{decl_source(starts)}

namespace am3d::recomp {{

CompiledFunction program_lookup(uint32_t address) {{
  switch (address) {{
{cases}
    default: return nullptr;
  }}
}}

}} // namespace am3d::recomp
"""


def generate(exe: Path, catalog: Path, out: Path, shard_count: int) -> None:
    translator = load_translator()
    try:
        pc, load, _, text = translator.read_exe(exe)
    except translator.ToolError as exc:
        raise ValueError(str(exc)) from exc
    image = translator.Image(pc, load, text)
    tagged = read_catalog(catalog, image)
    leads = translator.read_lead_sizes(translator.TSV)
    starts = translator.discover(image, tagged, translator.tsv_bodies(image, leads))
    ranges = translator.ranges_for(image, starts)
    entries = {start for start, _ in ranges}
    if set(starts) != entries:
        missing = min(set(starts) - entries)
        raise ValueError(f"no translation range for 0x{missing:08x}")
    validate_direct_targets(translator, image, ranges, entries)

    refs = translator.referenced_insns(image)
    indirect = []
    bios_sites = []
    unnamed = []
    shards = [['#include "cpu.h"\nextern "C" {\n'] for _ in range(shard_count)]
    for index, (start, end) in enumerate(ranges):
        body = translator.translate_function(
            image, start, end, entries, refs, indirect, bios_sites, unnamed,
        )
        shards[index % shard_count].append(body)
    for index, shard in enumerate(shards):
        write_if_changed(out / f"functions_{index}.cpp", "\n".join(shard) + "}\n")
    write_if_changed(out / "dispatch.cpp", dispatch_source(starts))
    print(f"translated {len(starts)} entries ({len(tagged)} catalog, "
          f"{len(starts) - len(tagged)} discovered)")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("exe", type=Path)
    parser.add_argument("catalog", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("shards", type=int)
    args = parser.parse_args()
    out = args.output.resolve()
    if ROOT / "build" not in out.parents:
        parser.error("generated output must be under the repository's build directory")
    if args.shards < 1:
        parser.error("shards must be positive")
    try:
        generate(args.exe, args.catalog, out, args.shards)
    except (OSError, ValueError) as exc:
        print(f"error: {exc}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
