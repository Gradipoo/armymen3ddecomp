#!/usr/bin/env python3
"""Library calls in replay come from the trace, not from platform_stubs.c."""

import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
TOOL = ROOT / "tools" / "stage1_replay.py"


def run(trace: str, addr: int = 0x80000001) -> subprocess.CompletedProcess:
    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        (root / "stage1.tsv").write_text(
            "address\tstatus\tinsns\tplatform\torder\n"
            f"0x{addr:08x}\traw\t1\t-\t1\n"
        )
        (root / "trace.log").write_text(trace)
        return subprocess.run(
            [sys.executable, str(TOOL), "--trace", str(root / "trace.log"),
             "--tsv", str(root / "stage1.tsv")],
            cwd=root, capture_output=True, text=True, timeout=30,
        )


def check_replay_cases() -> int:
    ok = run(
        "trace_format 2\n"
        "enter 80000001 at 80000001 a0 0 a1 0 a2 0 a3 0 vblank 1\n"
        "call 80000001 to 8008549c vblank 1\n"
        "libret 80000001 8008549c a0 0 v0 2a\n"
        "leave 80000001 v0 2a vblank 1\n"
    )
    if ok.returncode != 0 or "label verified-partial branch inventory unavailable" not in ok.stdout:
        print(ok.stdout, ok.stderr)
        return 1
    bad = run(
        "enter 80000001 at 80000001 a0 0 a1 0 a2 0 a3 0 vblank 1\n"
        "call 80000001 to 8008ef2c vblank 1\n"
        "libret 80000001 8008ef2c a0 0 a1 0 a2 0 v0 1\n"
        "leave 80000001 v0 1 vblank 1\n"
    )
    if bad.returncode == 0 or "call expected" not in bad.stderr + bad.stdout:
        print(bad.stdout, bad.stderr)
        return 1

    entry = (
        "trace_format 2\n"
        "enter 80059a9c at 80059a9c a0 18 a1 80010020 a2 80010024 a3 0 vblank 1\n"
    )
    tick = ("call 80059a9c to 8008549c vblank 1\n"
            "libret 80059a9c 8008549c a0 ffffffff a3 11111111 v0 10\n")
    result_word = "out 80059a9c 8008ef2c 80010024 4 efcdab89\n"
    command_word = "out 80059a9c 8008ef2c 80010020 4 78563412\n"
    sync = ("call 80059a9c to 8008ef2c vblank 1\n"
            "libret 80059a9c 8008ef2c a0 1 a1 80010020 a2 80010024 a3 22222222 v0 1\n"
            + result_word + command_word)
    leave = "leave 80059a9c v0 ffffffff vblank 1\n"
    complete = entry + tick + sync + leave
    passed = run(complete, 0x80059A9C)
    if passed.returncode != 0 or "passed 1 failed 0" not in passed.stdout:
        print(passed.stdout, passed.stderr)
        return 1

    legacy = complete.removeprefix("trace_format 2\n").replace(
        tick, tick + "out 80059a9c 8008549c 8000f080 4 ffffffff\n",
    )
    passed = run(legacy, 0x80059A9C)
    if passed.returncode != 0 or "passed 1 failed 0" not in passed.stdout:
        print(passed.stdout, passed.stderr)
        return 1

    bad_cases = (
        (entry + sync + tick + leave, "call expected"),
        (entry + sync + leave, "call expected"),
        (entry + tick + leave, "extra call"),
        (entry + tick + sync + tick + leave, "missing call"),
        (complete.replace("a0 ffffffff", "a0 0"), "arg0 expected"),
        (complete.replace("a1 80010020 a2 80010024 a3 22222222",
                          "a1 80010024 a2 80010020 a3 22222222"), "arg1 expected"),
        (complete.replace("a2 80010024 a3 22222222", "a2 80010028 a3 22222222"),
         "arg2 expected"),
        (complete.replace(result_word, ""), "missing MemCardSync output word"),
        (complete.replace(result_word, result_word.replace("80010024", "80010028")),
         "unexpected MemCardSync output address"),
        (complete.replace(result_word, result_word.replace("80010024", "80010020")),
         "duplicate MemCardSync output address"),
        (complete.replace(result_word, result_word.replace("4 efcdab89", "3 efcdab")),
         "output is not a complete 32-bit word"),
        (complete.replace(tick, tick + "out 80059a9c 8008549c 8000f080 4 ffffffff\n"),
         "unexpected VSync output"),
        (complete.replace("call 80059a9c to 8008ef2c vblank 1\n", ""),
         "library call sites and returns differ"),
        (complete.replace(leave, leave.replace("ffffffff", "00000000")), "v0 expected"),
    )
    for trace, message in bad_cases:
        failed = run(trace, 0x80059A9C)
        if failed.returncode != 1 or message not in failed.stderr + failed.stdout:
            print(message, failed.stdout, failed.stderr)
            return 1
    print("replay calls ok")
    return 0


class ReplayCallsTest(unittest.TestCase):
    @unittest.skipUnless(shutil.which("cc"), "needs a cc compiler for the replay adapter")
    def test_ordered_library_replay(self):
        self.assertEqual(check_replay_cases(), 0)


if __name__ == "__main__":
    unittest.main()
