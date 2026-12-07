# SPDX-License-Identifier: GPL-3.0-or-later
"""Select a bounded batch of short functions on active gameplay paths.

Reads the function inventory and, when the local PS-X EXE is present, keeps
straight-line leaves reachable from the movement, camera, and VSync seeds.
The report is a TSV under build/function-batch/. It records addresses and
classifications. It does not record instruction bytes.

    python3 tools/function_batch.py
    python3 tools/function_batch.py --exe path/to/SLUS
"""

from __future__ import annotations

import argparse
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
TEXT_OFF = 0x800
INVENTORY = ROOT / "docs" / "research" / "re" / "game-functions.tsv"
NAMES = ROOT / "tools" / "sdk_names.txt"
EXE_DIR = ROOT / "components" / "exe"
DEFAULT_EXE = ROOT / "build" / "disc" / "SLUS_004.91"
REPORT = ROOT / "build" / "function-batch" / "candidates.tsv"

# Other workers own these, or they are already closed.
EXCLUDED = {
    0x80070764,
    0x8006F19C,
    0x8006F798,
    0x8006D66C,
    0x8007075C,
    0x80030DAC,
    0x80030BA4,
    0x80011DA0,
    0x80044220,
    0x8007CC18,
    0x800197FC,
    0x80043D18,
    0x80048398,
    # First batch note, drafts and compiled leaves.
    0x80018AEC,
    0x80018B44,
    0x80018B4C,
    0x80033954,
    0x80033968,
    0x80064470,
    0x80065294,
    0x80071294,
    0x80071500,
    0x8007ACB0,
    0x8007C05C,
    0x8007C098,
    0x8007C19C,
    0x8007C35C,
    0x80086230,
    0x8008ABBC,
    0x8008C77C,
    # Owned by other workers.
    0x8008C29C,
    0x8008ACAC,
    0x8008AD7C,
    0x8008B98C,
    0x8007075C,
    0x80070764,
    0x8007076C,
    0x8007077C,
    0x800707DC,
    0x8007083C,
    0x800708FC,
    0x8007090C,
    0x8007091C,
    0x80070970,
    0x80070A14,
    0x8008B87C,
    # Second batch note.
    0x80028838,
    0x80028868,
    0x800288F8,
    0x8006444C,
    0x80064464,
    0x8007A7C4,
    0x8007AFA0,
    0x8007E124,
    0x8007FD60,
    0x8008031C,
    0x80081E24,
    0x80081FCC,
    0x80082EFC,
    0x800879CC,
    0x80093AA4,
    0x80094104,
}

# Camera update, frame/VSync dispatcher, the movement entry, FUN_800216e0,
# and FUN_80035e8c.
SEEDS = (0x80018C28, 0x80023C18, 0x80011DA0, 0x8007CC18, 0x800216E0, 0x80035E8C)
# Camera update and the soldier-submit entry. Tier 3 sorts these paths first.
PREFERRED_SEEDS = frozenset({0x80018C28, 0x800216E0})

MAX_BYTES = 64 * 4
# Two hops were the first batch. Four hops were the second. The next
# straight-line leaves sit one hop further from the same seeds.
MAX_HOPS = 5
MAX_ACCEPTED = 32

BRANCH_OPS = {1, 2, 4, 5, 6, 7, 20, 21, 22, 23}


def load_inventory(path: Path) -> list[tuple[int, int, str]]:
    rows = []
    lines = path.read_text(encoding="utf-8").splitlines()
    for line in lines[1:]:
        if not line.strip():
            continue
        address, size, name = line.split("\t")
        rows.append((int(address, 16), int(size), name))
    return rows


def load_names(path: Path) -> dict[int, str]:
    found: dict[int, str] = {}
    if not path.is_file():
        return found
    for line in path.read_text(encoding="utf-8").splitlines():
        row = line.split("#", 1)[0].strip()
        if not row:
            continue
        address, name = row.split(None, 1)
        found[int(address, 16)] = name.split()[0]
    return found


def implemented_addresses(exe_dir: Path) -> set[int]:
    found: set[int] = set()
    if not exe_dir.is_dir():
        return found
    for path in exe_dir.glob("call_*.cpp"):
        piece = path.stem.split("_", 1)[1]
        try:
            found.add(int(piece, 16))
        except ValueError:
            continue
    return found


def jal_targets(body: bytes, start: int) -> list[int]:
    found = []
    for offset in range(0, len(body) - 3, 4):
        word = int.from_bytes(body[offset:offset + 4], "little")
        if word >> 26 == 3:
            pc = start + offset
            found.append(((pc + 4) & 0xF0000000) | ((word & 0x03FFFFFF) << 2))
    return found


def _jr_ra(word: int) -> bool:
    return word >> 26 == 0 and (word & 63) == 8 and ((word >> 21) & 31) == 31


def _branch_target(pc: int, word: int) -> int:
    imm = word & 0xFFFF
    if imm & 0x8000:
        imm -= 0x10000
    return pc + 4 + (imm << 2)


def boundary_and_flow(body: bytes, start: int = 0, tier: int = 1) -> tuple[str, list[int]]:
    """Return a skip reason, or ('ok', jal targets).

    Tier 1 skips every branch. Tier 2 allows a forward branch inside the
    body and still skips a back edge, a coprocessor op, and an indirect jump.
    Tier 3 allows those forward branches plus one back edge whose target
    stays inside the body. A second back edge, a coprocessor op, and an
    indirect jump stay skipped. The taken side is not guessed.
    """
    if len(body) < 8 or len(body) % 4 != 0:
        return "invalid-boundary", []
    if len(body) > MAX_BYTES:
        return "too-long", []
    words = [
        int.from_bytes(body[i:i + 4], "little")
        for i in range(0, len(body), 4)
    ]
    end = start + len(body)
    if not _jr_ra(words[-2]):
        return "invalid-boundary", []
    jals: list[int] = []
    saw_branch = False
    back_edges = 0
    for index, word in enumerate(words):
        op = word >> 26
        funct = word & 63
        pc = start + index * 4
        if op in (16, 17, 18):
            return "coprocessor", []
        if op == 0 and funct in (9, 12, 13):
            return "indirect-or-trap", []
        if op == 0 and funct == 8 and not _jr_ra(word):
            return "unknown-branch", []
        if op in BRANCH_OPS:
            if op == 2:
                target = ((pc + 4) & 0xF0000000) | ((word & 0x03FFFFFF) << 2)
            else:
                target = _branch_target(pc, word)
            if target < start or target >= end:
                return "loop-or-outside", []
            if target <= pc:
                if tier < 3:
                    return "loop-or-outside", []
                back_edges += 1
                if back_edges > 1:
                    return "multi-loop", []
            elif tier < 2:
                return "unknown-branch", []
            saw_branch = True
            continue
        if op == 3:
            jals.append(((pc + 4) & 0xF0000000) | ((word & 0x03FFFFFF) << 2))
    if tier == 2 and not saw_branch:
        return "tier1-only", []
    if tier >= 3 and back_edges != 1:
        return "no-loop", []
    return "ok", jals


def reachable_from(seeds: tuple[int, ...], callees: dict[int, list[int]], hops: int) -> dict[int, int]:
    distance = {seed: 0 for seed in seeds}
    front = list(seeds)
    for _ in range(hops):
        nxt = []
        for node in front:
            for target in callees.get(node, []):
                if target not in distance:
                    distance[target] = distance[node] + 1
                    nxt.append(target)
        front = nxt
    return distance


def select_rows(
    rows: list[tuple[int, int, str]],
    bodies: dict[int, bytes],
    callees: dict[int, list[int]],
    implemented: set[int],
    excluded: set[int],
    names: dict[int, str],
    seeds: tuple[int, ...] = SEEDS,
    tier: int = 1,
    max_accepted: int | None = None,
) -> list[dict[str, str]]:
    """Classify inventory rows. Accepted rows are readable-candidate."""
    distance = reachable_from(seeds, callees, MAX_HOPS)
    preferred = set()
    if tier >= 3:
        preferred_seeds = tuple(seed for seed in seeds if seed in PREFERRED_SEEDS)
        preferred = set(reachable_from(preferred_seeds, callees, MAX_HOPS))
    seen_body: dict[bytes, int] = {}
    accepted: list[dict[str, str]] = []
    skipped: list[dict[str, str]] = []
    pending: list[tuple[int, int, int, str, bytes]] = []

    for address, size, name in rows:
        if address in excluded:
            skipped.append(_row(address, size, name, "skipped", "excluded"))
            continue
        if address in implemented:
            skipped.append(_row(address, size, name, "skipped", "implemented"))
            continue
        if address not in distance:
            skipped.append(_row(address, size, name, "skipped", "off-path"))
            continue
        body = bodies.get(address)
        if body is None:
            skipped.append(_row(address, size, name, "skipped", "no-body"))
            continue
        reason, jals = boundary_and_flow(body, address, tier)
        if reason != "ok":
            skipped.append(_row(address, size, name, "skipped", reason))
            continue
        unnamed = [
            target for target in jals
            if target not in names and target not in implemented
        ]
        if unnamed:
            skipped.append(_row(address, size, name, "skipped", "unnamed-call"))
            continue
        rank = 0 if address in preferred else 1
        pending.append((rank, distance[address], size, address, name, body))

    pending.sort()
    for _rank, _hops, size, address, name, body in pending:
        prior = seen_body.get(body)
        if prior is not None:
            skipped.append(_row(address, size, name, "skipped", f"duplicate-of-{prior:08x}"))
            continue
        seen_body[body] = address
        cap = MAX_ACCEPTED if max_accepted is None else max_accepted
        if len(accepted) >= cap:
            skipped.append(_row(address, size, name, "skipped", "over-cap"))
            continue
        if tier >= 3:
            kind = "loop"
        elif tier >= 2:
            kind = "branch"
        else:
            kind = "straight-line"
        accepted.append(_row(address, size, name, "readable-candidate", kind))

    accepted.sort(key=lambda item: int(item["address"], 16))
    skipped.sort(key=lambda item: int(item["address"], 16))
    return accepted + skipped


def _row(address: int, size: int, name: str, classification: str, reason: str) -> dict[str, str]:
    return {
        "address": f"0x{address:08x}",
        "size": str(size),
        "name": name,
        "classification": classification,
        "reason": reason,
    }


def text_bodies(exe: bytes, rows: list[tuple[int, int, str]]) -> tuple[dict[int, bytes], dict[int, list[int]]]:
    if exe[:8] != b"PS-X EXE":
        raise SystemExit("error: not a PS-X EXE")
    load = int.from_bytes(exe[0x18:0x1C], "little")
    text = exe[TEXT_OFF:]
    bodies: dict[int, bytes] = {}
    callees: dict[int, list[int]] = {}
    known = {address for address, _size, _name in rows}
    for address, size, _name in rows:
        off = address - load
        if off < 0 or off + size > len(text):
            continue
        body = text[off:off + size]
        bodies[address] = body
        callees[address] = [target for target in jal_targets(body, address) if target in known]
    return bodies, callees


def write_report(path: Path, rows: list[dict[str, str]]) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    lines = ["address\tsize\tname\tclassification\treason"]
    for row in rows:
        lines.append("\t".join((
            row["address"], row["size"], row["name"], row["classification"], row["reason"],
        )))
    path.write_text("\n".join(lines) + "\n", encoding="utf-8")


def counts(rows: list[dict[str, str]]) -> dict[str, int]:
    accepted = sum(1 for row in rows if row["classification"] == "readable-candidate")
    return {"considered": len(rows), "accepted": accepted, "skipped": len(rows) - accepted}


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="Select short gameplay functions.")
    parser.add_argument("--exe", type=Path, default=DEFAULT_EXE)
    parser.add_argument("--inventory", type=Path, default=INVENTORY)
    parser.add_argument("--names", type=Path, default=NAMES)
    parser.add_argument("--exe-dir", type=Path, default=EXE_DIR)
    parser.add_argument("--report", type=Path, default=REPORT)
    parser.add_argument("--tier", type=int, default=1, choices=(1, 2, 3))
    parser.add_argument("--max-accepted", type=int, default=None)
    args = parser.parse_args(argv)
    if not args.exe.is_file():
        print(f"error: PS-X EXE not found: {args.exe}", file=sys.stderr)
        return 1
    if not args.inventory.is_file():
        print(f"error: inventory not found: {args.inventory}", file=sys.stderr)
        return 1
    rows = load_inventory(args.inventory)
    bodies, callees = text_bodies(args.exe.read_bytes(), rows)
    selected = select_rows(
        rows,
        bodies,
        callees,
        implemented_addresses(args.exe_dir),
        EXCLUDED,
        load_names(args.names),
        tier=args.tier,
        max_accepted=args.max_accepted,
    )
    write_report(args.report, selected)
    tally = counts(selected)
    print(
        f"considered {tally['considered']} accepted {tally['accepted']} "
        f"skipped {tally['skipped']} report {args.report}"
    )
    return 0


if __name__ == "__main__":
    sys.exit(main())
