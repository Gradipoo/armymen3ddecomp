#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""List every AM3D_ environment variable the C and C++ code reads.

Each row is the name, the first source line that reads it, and whether
any Markdown file under docs/ or the top level mentions it. The code is
the authority. This saves a search through host_session.cpp.

  python3 tools/env_vars.py            # table
  python3 tools/env_vars.py --undocumented
"""
from __future__ import annotations

import argparse
import re
import sys
from pathlib import Path

REPO = Path(__file__).resolve().parent.parent
SOURCES = ("components", "src", "tests")
# Any quoted AM3D_ name. Some reads go through a helper that takes the
# name as an argument, so a getenv pattern alone misses them.
READ = re.compile(r'L?"(AM3D_[A-Z0-9_]+)"')


def reads() -> dict[str, list[str]]:
    found: dict[str, list[str]] = {}
    for top in SOURCES:
        for path in sorted((REPO / top).rglob("*")):
            if path.suffix not in (".c", ".cpp", ".h", ".hpp"):
                continue
            for number, line in enumerate(path.read_text(encoding="utf-8", errors="replace").splitlines(), 1):
                for name in READ.findall(line):
                    found.setdefault(name, []).append(f"{path.relative_to(REPO).as_posix()}:{number}")
    return found


def documented(names) -> set[str]:
    text = []
    for path in [*REPO.glob("*.md"), *(REPO / "docs").rglob("*.md")]:
        text.append(path.read_text(encoding="utf-8", errors="replace"))
    joined = "\n".join(text)
    return {name for name in names if re.search(rf"\b{name}\b", joined)}


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    parser.add_argument("--undocumented", action="store_true", help="only names no doc mentions")
    args = parser.parse_args(argv)
    found = reads()
    docs = documented(found)
    for name in sorted(found):
        if args.undocumented and name in docs:
            continue
        sites = found[name]
        more = f" (+{len(sites) - 1})" if len(sites) > 1 else ""
        print(f"{name}\t{sites[0]}{more}\t{'doc' if name in docs else 'no doc'}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
