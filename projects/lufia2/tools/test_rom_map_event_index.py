import hashlib
import json
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

from rom_map_event_index import (
    ROM_BYTES,
    extract,
    inspect_identity,
    lorom_offset,
    map_row,
    normalize_rom,
)


def put8(rom: bytearray, bank: int, address: int, value: int) -> None:
    rom[lorom_offset(bank, address, len(rom))] = value


def put16(rom: bytearray, bank: int, address: int, value: int) -> None:
    put8(rom, bank, address, value & 0xFF)
    put8(rom, bank, address + 1, value >> 8)


class RomMapEventIndexTests(unittest.TestCase):
    def test_lorom_offsets_for_event_and_header_tables(self):
        self.assertEqual(lorom_offset(0x8F, 0x8000), 0x078000)
        self.assertEqual(lorom_offset(0xCF, 0xFCBC), 0x27FCBC)

    def test_extracts_independent_map_event_and_resource_domains(self):
        rom = bytearray(ROM_BYTES)
        map_id = 0x4D
        event_entry = 0x8000 + map_id * 3
        put16(rom, 0x8F, event_entry, 0x1234)
        put8(rom, 0x8F, event_entry + 2, 2)
        put16(rom, 0x91, 0xB8B5 + map_id * 2, 0x4567)

        header_entry = 0xFCBC + map_id * 3
        put16(rom, 0xCF, header_entry, 0xABCD)
        put8(rom, 0xCF, header_entry + 2, 0x96)
        put8(rom, 0xCF, 0xF90E + map_id, 1)
        put16(rom, 0xCF, 0xF9FE + map_id * 2, 1)

        row = map_row(bytes(rom), map_id)
        self.assertEqual(row["event_base"], {"bank": 0x91, "address": 0x9234})
        self.assertEqual(row["map_parameter"], 0x4567)
        self.assertEqual(row["header_pointer"], 0xABCD)
        self.assertEqual(row["header_bank"], 0x96)
        self.assertEqual(row["primary_resource_id"], 0x8C)
        self.assertEqual(row["second_resource_id"], 0x163)

    def test_primary_resource_is_original_map_id_plus_three_f(self):
        rom = bytes(ROM_BYTES)
        for map_id, expected in ((0, 0x03F), (0x4D, 0x08C), (0xE7, 0x126),
                                 (0xEB, 0x12A), (0xFF, 0x13E)):
            with self.subTest(map_id=map_id):
                self.assertEqual(map_row(rom, map_id)["primary_resource_id"], expected)

    def test_missing_event_base_sentinel_and_header_normalization(self):
        rom = bytearray(ROM_BYTES)
        map_id = 0x22
        put16(rom, 0x8F, 0x8000 + map_id * 3, 0xFFFF)
        self.assertIsNone(map_row(bytes(rom), map_id)["event_base"])

        normalized, header = normalize_rom(b"H" * 0x200 + bytes(rom))
        self.assertEqual(header, 0x200)
        self.assertEqual(len(normalized), ROM_BYTES)
        self.assertEqual(hashlib.sha256(normalized).digest(), hashlib.sha256(rom).digest())

    def test_identity_inspection_rejects_build_artifact_hash(self):
        identity = inspect_identity(bytes(ROM_BYTES))
        self.assertEqual(identity["rom_size"], ROM_BYTES)
        self.assertEqual(identity["copier_header_bytes"], 0)
        self.assertFalse(identity["matches_asset_rom_sha256_reference"])

    def test_identity_inspection_accepts_normalized_reference_hash(self):
        rom = bytes(ROM_BYTES)
        digest = hashlib.sha256(rom).hexdigest()
        with patch("rom_map_event_index.ASSET_ROM_SHA256_REFERENCE", digest):
            identity = inspect_identity(b"H" * 0x200 + rom)
        self.assertTrue(identity["matches_asset_rom_sha256_reference"])
        self.assertEqual(identity["copier_header_bytes"], 0x200)

    def test_cli_fails_closed_before_extraction_on_mismatch(self):
        with tempfile.TemporaryDirectory() as directory:
            rom_path = Path(directory) / "candidate.sfc"
            rom_path.write_bytes(bytes(ROM_BYTES))
            result = subprocess.run(
                [sys.executable, str(Path(__file__).with_name("rom_map_event_index.py")),
                 str(rom_path), "--map-id", "0", "--verify-reference"],
                capture_output=True, text=True, check=False)
        payload = json.loads(result.stdout)
        self.assertEqual(result.returncode, 1)
        self.assertFalse(payload["matches_asset_rom_sha256_reference"])
        self.assertNotIn("maps", payload)

    def test_cli_map_override_is_explicit(self):
        with tempfile.TemporaryDirectory() as directory:
            rom_path = Path(directory) / "candidate.sfc"
            rom_path.write_bytes(bytes(ROM_BYTES))
            result = subprocess.run(
                [sys.executable, str(Path(__file__).with_name("rom_map_event_index.py")),
                 str(rom_path), "--map-id", "0", "--allow-unmatched-reference"],
                capture_output=True, text=True, check=False)
        payload = json.loads(result.stdout)
        self.assertEqual(result.returncode, 0)
        self.assertFalse(payload["matches_asset_rom_sha256_reference"])
        self.assertEqual([row["map_id"] for row in payload["maps"]], [0])

    def test_second_section_flag_index_wraps_in_eight_bit_source_path(self):
        rom = bytearray(ROM_BYTES)
        # Source performs 8-bit ASL/TAX, so IDs $80 and $00 use the same flags row.
        put8(rom, 0xCF, 0xF90E + 0x80, 1)
        put16(rom, 0xCF, 0xF9FE, 1)
        row = map_row(bytes(rom), 0x80)
        self.assertEqual(row["second_section_flag_index"], 0)
        self.assertEqual(row["second_section_flags"], 1)
        self.assertEqual(row["second_resource_id"], 0x163)


if __name__ == "__main__":
    unittest.main()
