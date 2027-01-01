from __future__ import annotations

import tempfile
import unittest
from pathlib import Path

from scan_arek_binary_assets import scan


class ScanArekBinaryAssetsTest(unittest.TestCase):
    def test_finds_ascii_terms_only_in_supported_assets(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            (root / "nested").mkdir()
            (root / "build").mkdir()
            (root / ".git").mkdir()
            (root / "nested" / "intro.BIN").write_bytes(b"xxAREK\0")
            (root / "dialog.sfc").write_bytes(b"DaOs")
            (root / "build" / "generated.bin").write_bytes(b"arek")
            (root / ".git" / "ignored.dat").write_bytes(b"daos")
            (root / "notes.txt").write_bytes(b"arek")

            count, total_bytes, hits = scan(root)

        self.assertEqual(count, 2)
        self.assertEqual(total_bytes, len(b"xxAREK\0") + len(b"DaOs"))
        self.assertEqual(
            hits,
            [
                (Path(temporary) / "dialog.sfc", ("daos",)),
                (Path(temporary) / "nested" / "intro.BIN", ("arek",)),
            ],
        )

    def test_no_hit_is_distinct_from_unscanned_files(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            (root / "asset.spc").write_bytes(b"compressed-or-unrelated")

            count, total_bytes, hits = scan(root)

        self.assertEqual(count, 1)
        self.assertEqual(total_bytes, len(b"compressed-or-unrelated"))
        self.assertEqual(hits, [])


if __name__ == "__main__":
    unittest.main()
