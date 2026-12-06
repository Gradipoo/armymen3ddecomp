# SPDX-License-Identifier: GPL-3.0-or-later
"""Hash resolved two-player gameplay files. mods/ wins, then disc/."""

import hashlib
import tempfile
import unittest
from pathlib import Path


def resolver_read(mods_dir: Path, disc_dir: Path, rel: str) -> bytes | None:
    for root in (mods_dir, disc_dir):
        path = root / rel
        if path.is_file():
            return path.read_bytes()
    return None


def gameplay_hash(mods_dir: Path, disc_dir: Path, names: list[str]) -> str:
    digest = hashlib.sha256()
    for name in names:
        payload = resolver_read(mods_dir, disc_dir, name)
        if payload is None:
            raise FileNotFoundError(name)
        digest.update(name.encode("ascii"))
        digest.update(len(payload).to_bytes(8, "little"))
        digest.update(payload)
    return digest.hexdigest()


MUL1 = [
    "DATA/MUL1.TXT",
    "DATA/MUL1.MAP",
]


class TwoPlayerGameplayHashTest(unittest.TestCase):
    def test_mods_override_changes_hash_and_peers_match(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            disc = root / "disc"
            mods_a = root / "mods-a"
            mods_b = root / "mods-b"
            for folder in (disc / "DATA", mods_a / "DATA", mods_b / "DATA"):
                folder.mkdir(parents=True)
            (disc / "DATA/MUL1.TXT").write_bytes(b"disc-txt")
            (disc / "DATA/MUL1.MAP").write_bytes(b"disc-map")
            (mods_a / "DATA/MUL1.TXT").write_bytes(b"mod-txt")
            (mods_b / "DATA/MUL1.TXT").write_bytes(b"mod-txt")
            disc_hash = gameplay_hash(root / "missing", disc, MUL1)
            peer_a = gameplay_hash(mods_a, disc, MUL1)
            peer_b = gameplay_hash(mods_b, disc, MUL1)
            self.assertEqual(peer_a, peer_b)
            self.assertNotEqual(peer_a, disc_hash)


if __name__ == "__main__":
    unittest.main()
