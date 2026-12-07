# SPDX-License-Identifier: GPL-3.0-or-later
"""Generate the catalog dispatch and its translation units under build/."""

import argparse
import csv
import hashlib
import sys
from pathlib import Path

from recomp_pilot import ROOT, USA_SHA256, decl_source, load_translator, write_if_changed


# The catalog's string-reference rule found this block inside CdGetToc2.
# The inventory body at 0x80081540 includes the block and its epilogue.
USA_INTERNAL_BLOCKS = {0x80081640}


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


def table_base(translator, upper: int, lower: int) -> tuple[int, int] | None:
    reg = (upper >> 16) & 31
    if reg == 0 or ((lower >> 21) & 31, (lower >> 16) & 31) != (reg, reg):
        return None
    high = (upper & 0xffff) << 16
    low = lower & 0xffff
    op = translator.op_of(lower)
    if op == 0x09:
        return reg, (high + translator.simm(low)) & 0xffffffff
    if op == 0x0d:
        return reg, high | low
    return None


def indexed_jump(translator, mask_word: int, shift: int, add: int,
                 dest: int) -> tuple[int, int] | None:
    """Recognize andi, sll, addu feeding jr with an eight-byte slot stride."""
    if translator.op_of(mask_word) != 0x0c or shift & 0xffe0003f:
        return None
    masked = (mask_word >> 16) & 31
    index = (shift >> 11) & 31
    if not masked or not index or (shift >> 16) & 31 != masked:
        return None
    mask = mask_word & 0xffff
    lowest = mask & -mask
    if lowest << ((shift >> 6) & 31) != 8:
        return None
    count = mask // lowest + 1
    if count < 2 or count & (count - 1):
        return None
    if add & 0xfc0007ff != 0x21 or (add >> 11) & 31 != dest:
        return None
    left, right = (add >> 21) & 31, (add >> 16) & 31
    if left == index and right not in (0, masked, index):
        return right, count
    if right == index and left not in (0, masked, index):
        return left, count
    return None


def inline_jump_tables(translator, image, start: int, end: int) -> dict[int, set[int]]:
    """Find bounded tables of jump instructions and their delay slots."""
    bases: dict[int, set[int]] = {}
    tables: dict[int, set[int]] = {}
    for site in range(start, end, 4):
        word = image.word(site)
        if translator.op_of(word) == 0x0f and site + 4 < end:
            pair = table_base(translator, word, image.word(site + 4))
            if pair is not None:
                reg, base = pair
                bases.setdefault(reg, set()).add(base)
        dest = (word >> 21) & 31
        if dest in (0, 31) or word != ((dest << 21) | 0x08) or site - 12 < start:
            continue
        shape = indexed_jump(translator, image.word(site - 12),
                             image.word(site - 8), image.word(site - 4), dest)
        if shape is None:
            continue
        base_reg, count = shape
        for base in bases.get(base_reg, ()):
            limit = base + count * 8
            if base < start or limit > end or base % 4:
                continue
            slots = range(base, limit, 8)
            if all(translator.op_of(image.word(slot)) == 0x02
                   and image.in_text(translator.jump_target(slot, image.word(slot)))
                   and not translator.is_control(image.word(slot + 4)) for slot in slots):
                tables.setdefault(site, set()).update(slots)
    return tables


def validate_direct_targets(translator, image, ranges, starts: set[int],
                            table_entries: dict[int, set[int]]) -> None:
    for start, end in ranges:
        for site, word, target in translator.cfg_edges(image, start, end, table_entries[start]):
            if target is None or target in starts or target in translator.BIOS:
                continue
            if translator.op_of(word) == 0x03 or not start <= target < end:
                raise ValueError(f"unresolved direct target 0x{target:08x} at 0x{site:08x}")


def usa_cd_command_cases(image) -> set[int]:
    # The check at 0x800751d8 bounds the table used at 0x800751fc.
    targets = {image.word(0x800c3f10 + index * 4) for index in range(17)}
    if any(not image.in_text(addr) or not 0x80075204 <= addr < 0x80075424
           for addr in targets):
        raise ValueError("unexpected USA CD command table")
    return targets


def dispatch_source(starts: list[int], usa_release: bool) -> str:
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

RuntimeConfig program_runtime_config() {{
  RuntimeConfig config{{}};
  config.lookup = program_lookup;
  config.stop_on_unresolved = true;
  config.native_libgpu = {str(usa_release).lower()};
  config.retail_startup = {str(usa_release).lower()};
  config.native_interrupts = {str(usa_release).lower()};
  return config;
}}

}} // namespace am3d::recomp
"""


def generate(exe: Path, catalog: Path, out: Path, shard_count: int) -> None:
    translator = load_translator()
    executable = exe.read_bytes()
    try:
        pc, load, _, text = translator.parse_exe(executable)
    except translator.ToolError as exc:
        raise ValueError(str(exc)) from exc
    image = translator.Image(pc, load, text)
    tagged = read_catalog(catalog, image)
    leads = []
    cd_cases = set()
    image_hash = hashlib.sha256(executable).hexdigest()
    usa_release = image_hash == USA_SHA256
    if usa_release:
        tagged = [address for address in tagged if address not in USA_INTERNAL_BLOCKS]
    seeds = set(tagged)
    if usa_release:
        leads = translator.read_lead_sizes(translator.TSV)
        seeds.update(start for start, _ in leads)
        seeds.update(translator.usa_startup_callbacks(image))
        cd_cases = usa_cd_command_cases(image)
        # Entries beyond the first split need their own dispatch targets.
        # Earlier entries remain local labels in the command dispatcher.
        first_split = min(start for start in seeds if start > 0x80075198)
        seeds.update(addr for addr in cd_cases if addr >= first_split)
    starts = translator.discover(image, sorted(seeds), translator.tsv_bodies(image, leads))
    ranges = translator.ranges_for(image, starts)
    entries = {start for start, _ in ranges}
    if set(starts) != entries:
        missing = min(set(starts) - entries)
        raise ValueError(f"no translation range for 0x{missing:08x}")
    tables = {start: inline_jump_tables(translator, image, start, end) for start, end in ranges}
    table_entries = {start: set().union(*sites.values()) for start, sites in tables.items()}
    if cd_cases:
        table_entries[0x80075198].update(cd_cases)
    validate_direct_targets(translator, image, ranges, entries, table_entries)

    refs = translator.referenced_insns(image)
    indirect = []
    bios_sites = []
    unnamed = []
    shards = [['#include "cpu.h"\nextern "C" {\n'] for _ in range(shard_count)]
    for index, (start, end) in enumerate(ranges):
        body = translator.translate_function(
            image, start, end, entries, refs | table_entries[start], indirect, bios_sites, unnamed,
        )
        shards[index % shard_count].append(body)
    for index, shard in enumerate(shards):
        write_if_changed(out / f"functions_{index}.cpp", "\n".join(shard) + "}\n")
    write_if_changed(out / "dispatch.cpp", dispatch_source(starts, usa_release))
    write_if_changed(out / "image.sha256", image_hash + "\n")
    print(f"translated {len(starts)} entries ({len(tagged)} catalog, "
          f"{len(starts) - len(tagged)} from other seeds and discovery)")
    for sites in tables.values():
        for site, slots in sites.items():
            print(f"inline jump at 0x{site:08x}: {len(slots)} slots")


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
