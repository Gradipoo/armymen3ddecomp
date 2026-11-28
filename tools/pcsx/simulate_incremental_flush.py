#!/usr/bin/env python3
"""Mirror incremental_out.lua flush_text for host-side checks without PCSX."""

from __future__ import annotations

import tempfile
from pathlib import Path


def status_line(complete: bool, frame: int, frames: int | None) -> str:
    if complete:
        return "complete"
    if frames and frames > 0:
        return f"incomplete: frame {frame} of {frames}"
    return f"incomplete: frame {frame}"


def flush_text(path: Path, lines: list[str], complete: bool, frame: int, frames: int) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    body = "\n".join(lines)
    if body:
        body += "\n"
    body += status_line(complete, frame, frames) + "\n"
    path.write_text(body, encoding="utf-8")


def main() -> None:
    with tempfile.TemporaryDirectory() as tmp:
        out = Path(tmp) / "trace.txt"
        flush_text(out, ["sample 1"], False, 3, 90)
        text = out.read_text(encoding="utf-8")
        assert "sample 1" in text
        assert "incomplete: frame 3 of 90" in text
        flush_text(out, ["sample 1", "sample 2"], False, 8, 90)
        text = out.read_text(encoding="utf-8")
        assert "sample 2" in text
        assert text.count("incomplete") == 1
        flush_text(out, ["sample 1", "sample 2"], True, 90, 90)
        text = out.read_text(encoding="utf-8")
        assert text.rstrip().endswith("complete")
    print("simulate_incremental_flush: ok")


if __name__ == "__main__":
    main()