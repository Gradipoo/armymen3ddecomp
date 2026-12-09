# SPDX-License-Identifier: GPL-3.0-or-later
"""Install a mod from an archive or a folder for the launcher.

    python tools/release/install_mod.py MOD.zip --disc WORK/disc --mods WORK/mods

Reads .zip with Python. Reads .7z, .rar and other archives with the first
of bsdtar, 7-Zip, unar or unrar that is installed. Finds the folder in the
archive whose files land on the disc's folders, and copies those files to
MODS/NAME, named as on the disc. NAME comes from the archive's file name.
A file in a folder the disc does not have, a new file at the disc's top,
or a new file without an 8.3 name is skipped, because the game cannot
read it (docs/research/re/mod-files.md).

Progress lines start with "step:", errors with "error:". The last line is
"installed: NAME" on success.
"""

from __future__ import annotations

import argparse
import os
import re
import shutil
import subprocess
import sys
import tempfile
import zipfile
from pathlib import Path, PurePosixPath

ARCHIVES = (".zip", ".7z", ".rar", ".tar", ".tgz", ".gz", ".xz", ".bz2")
EIGHT_THREE = re.compile(r"^[A-Z0-9_-]{1,8}(\.[A-Z0-9_-]{1,3})?$")


class InstallError(Exception):
    pass


def step(text: str) -> None:
    print(f"step: {text}", flush=True)


def mod_name(source: Path) -> str:
    """A folder name from the archive or folder name: letters, digits, - and _."""
    stem = source.name
    for suffix in (".tar.gz", ".tar.xz", ".tar.bz2"):
        if stem.lower().endswith(suffix):
            stem = stem[: -len(suffix)]
            break
    else:
        if source.is_file():
            stem = source.stem
    name = re.sub(r"[^A-Za-z0-9_-]+", "-", stem).strip("-_")
    return name[:32] or "MOD"


def safe_member(name: str) -> bool:
    path = PurePosixPath(name.replace("\\", "/"))
    return not path.is_absolute() and ".." not in path.parts and not re.match(r"^[A-Za-z]:", name)


def extract_zip(archive: Path, out: Path) -> None:
    try:
        with zipfile.ZipFile(archive) as zf:
            for info in zf.infolist():
                if not safe_member(info.filename):
                    raise InstallError(f"unsafe path in the archive: {info.filename}")
                # Unix links are kept out: mode bits 0o120000 in the high word.
                if (info.external_attr >> 16) & 0o170000 == 0o120000:
                    continue
                zf.extract(info, out)
    except zipfile.BadZipFile as error:
        raise InstallError(f"not a readable zip: {error}") from error


def tool_commands(archive: Path, out: Path) -> list[tuple[list[str], list[str]]]:
    """(list command, extract command) for each tool to try, in order."""
    commands = []
    tars = ["bsdtar"] + (["tar"] if sys.platform in ("darwin", "win32") or "bsd" in sys.platform else [])
    for tar in tars:
        commands.append(([tar, "-tf", str(archive)], [tar, "-xf", str(archive), "-C", str(out)]))
    sevens = ["7zz", "7z", "7za"]
    if os.name == "nt":
        for base in (os.environ.get("ProgramFiles", ""), os.environ.get("ProgramFiles(x86)", "")):
            if base:
                sevens.append(str(Path(base) / "7-Zip" / "7z.exe"))
    for seven in sevens:
        commands.append(([seven, "l", "-ba", "-slt", str(archive)], [seven, "x", "-y", f"-o{out}", str(archive)]))
    commands.append(([], ["unar", "-q", "-f", "-o", str(out), str(archive)]))
    commands.append(([], ["unrar", "x", "-y", "-o+", str(archive), str(out) + os.sep]))
    return commands


def listed_names(command: list[str], output: str) -> list[str]:
    if command[1] == "-tf":
        return [line for line in output.splitlines() if line]
    return [line[7:] for line in output.splitlines() if line.startswith("Path = ")]


def extract_with_tools(archive: Path, out: Path) -> None:
    tried = []
    for listing, extract in tool_commands(archive, out):
        program = extract[0]
        if not Path(program).is_file() and shutil.which(program) is None:
            continue
        tried.append(Path(program).name)
        if listing:
            listed = subprocess.run(listing, capture_output=True, text=True, errors="replace")
            if listed.returncode != 0:
                continue
            for name in listed_names(listing, listed.stdout):
                if not safe_member(name):
                    raise InstallError(f"unsafe path in the archive: {name}")
        if subprocess.run(extract, capture_output=True).returncode == 0:
            return
        # A tool that failed may have left part of the files.
        for child in out.iterdir():
            shutil.rmtree(child) if child.is_dir() and not child.is_symlink() else child.unlink()
    if not tried:
        raise InstallError("no tool to open this archive. Install 7-Zip, or use a .zip")
    raise InstallError(f"could not open the archive with {', '.join(tried)}")


def extract(archive: Path, out: Path) -> None:
    if archive.suffix.lower() == ".zip":
        extract_zip(archive, out)
    else:
        extract_with_tools(archive, out)


def disc_layout(disc: Path) -> tuple[dict[str, str], dict[str, str]]:
    """Lower case folder and file paths on the disc, to their written case."""
    folders = {"": ""}
    files = {}
    for path in disc.rglob("*"):
        rel = path.relative_to(disc).as_posix()
        (folders if path.is_dir() else files)[rel.lower()] = rel
    return folders, files


def mod_files(root: Path) -> list[Path]:
    """Regular files under root, without links, hidden files or macOS forks."""
    found = []
    for dirpath, dirnames, filenames in os.walk(root):
        dirnames[:] = [d for d in dirnames if not d.startswith(".") and d != "__MACOSX"
                       and not (Path(dirpath) / d).is_symlink()]
        for name in filenames:
            path = Path(dirpath) / name
            if not name.startswith(".") and not path.is_symlink() and path.is_file():
                found.append(path)
    return found


def find_root(tree: Path, folders: dict[str, str], disc_files: dict[str, str]) -> Path:
    """The folder whose files land on the disc most often, nearest the top."""
    files = mod_files(tree)
    best, best_score = None, 0
    candidates = sorted({tree} | {p for f in files for p in f.parents if tree in p.parents or p == tree},
                        key=lambda p: len(p.parts))
    for candidate in candidates:
        score = 0
        for f in files:
            if candidate in f.parents:
                rel = f.relative_to(candidate).as_posix().lower()
                parent = PurePosixPath(rel).parent.as_posix()
                score += rel in disc_files or (parent != "." and parent in folders)
        if score > best_score:
            best, best_score = candidate, score
    if best is None:
        raise InstallError("found no game files in it. A mod holds folders like DATA from the disc")
    return best


def plan(root: Path, folders: dict[str, str], disc_files: dict[str, str]) -> tuple[list[tuple[Path, str]], list[str]]:
    """(source, disc path) for each file to keep, and the paths skipped."""
    keep, skipped = [], []
    for path in sorted(mod_files(root)):
        rel = path.relative_to(root).as_posix()
        parent = PurePosixPath(rel).parent.as_posix()
        parent = "" if parent == "." else parent
        if rel.lower() in disc_files:
            keep.append((path, disc_files[rel.lower()]))
        elif parent and parent.lower() in folders and EIGHT_THREE.match(path.name.upper()):
            keep.append((path, f"{folders[parent.lower()]}/{path.name.upper()}"))
        else:
            skipped.append(rel)
    return keep, skipped


def install(source: Path, disc: Path, mods: Path) -> tuple[str, int, list[str]]:
    if not source.exists():
        raise InstallError(f"{source} does not exist")
    if not (disc / "DATA").is_dir():
        raise InstallError("the disc is not read yet. Select your disc first")
    if source.is_file() and not source.name.lower().endswith(ARCHIVES):
        raise InstallError("that is not a .zip, .7z or .rar file")
    name = mod_name(source)
    mods.mkdir(parents=True, exist_ok=True)
    folders, disc_files = disc_layout(disc)
    with tempfile.TemporaryDirectory(prefix=".incoming-", dir=mods) as work:
        work = Path(work)
        if source.is_dir():
            tree = source
        else:
            step(f"opening {source.name}")
            tree = work / "unpacked"
            tree.mkdir()
            extract(source, tree)
        keep, skipped = plan(find_root(tree, folders, disc_files), folders, disc_files)
        if not keep:
            raise InstallError("found no game files in it. A mod holds folders like DATA from the disc")
        step(f"copying {len(keep)} files")
        staged = work / "mod"
        for path, rel in keep:
            target = staged / rel
            target.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(path, target)
        final = mods / name
        if final.exists():
            shutil.rmtree(final)
        staged.rename(final)
    return name, len(keep), skipped


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("source", type=Path, help="a .zip, .7z or .rar archive, or a folder")
    parser.add_argument("--disc", type=Path, required=True, help="the disc files the launcher read")
    parser.add_argument("--mods", type=Path, required=True, help="the launcher's mods folder")
    args = parser.parse_args()
    try:
        name, count, skipped = install(args.source, args.disc, args.mods)
    except (InstallError, OSError) as error:
        print(f"error: {error}", flush=True)
        return 1
    for rel in skipped:
        print(f"skipped: {rel}", flush=True)
    print(f"installed: {name} ({count} files)", flush=True)
    return 0


if __name__ == "__main__":
    sys.exit(main())
