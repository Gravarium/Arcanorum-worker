import json
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

from rom_event_list_index import decode_event_list
from rom_map_event_index import ROM_BYTES, lorom_offset


def put8(rom: bytearray, bank: int, address: int, value: int) -> None:
    rom[lorom_offset(bank, address, len(rom))] = value


def put16(rom: bytearray, bank: int, address: int, value: int) -> None:
    put8(rom, bank, address, value & 0xFF)
    next_bank, next_address = bank, address + 1
    if next_address > 0xFFFF:
        next_bank = (bank + 1) & 0xFF
        next_address = 0x8000
    put8(rom, next_bank, next_address, value >> 8)


def set_event_base(rom: bytearray, map_id: int, event_offset: int,
                   bank_delta: int = 1) -> None:
    entry = 0x8000 + map_id * 3
    put16(rom, 0x8F, entry, event_offset)
    put8(rom, 0x8F, entry + 2, bank_delta)


class RomEventListIndexTests(unittest.TestCase):
    def test_decodes_records_and_matches_y_low_byte_divided_by_two(self):
        rom = bytearray(ROM_BYTES)
        map_id = 2
        set_event_base(rom, map_id, 0x1000)  # $90:$9000
        put16(rom, 0x90, 0x9000, 0x0100)      # event-list pointer at $90:$9100
        put8(rom, 0x90, 0x9100, 3)
        put16(rom, 0x90, 0x9101, 0x0200)
        put8(rom, 0x90, 0x9103, 6)
        put16(rom, 0x90, 0x9104, 0x0300)
        put8(rom, 0x90, 0x9106, 0xFF)

        result = decode_event_list(bytes(rom), map_id, x=0, y=0xFF0D)
        even_result = decode_event_list(bytes(rom), map_id, x=0, y=0x000C)
        inventory = decode_event_list(bytes(rom), map_id, x=0)

        self.assertEqual(result["event_base"]["formatted"], "90:9000")
        self.assertEqual(result["key"], 6)
        self.assertEqual([row["key"] for row in result["entries"]], [3, 6])
        self.assertEqual(result["match"]["record_pointer"]["formatted"], "90:9103")
        self.assertEqual(result["match"]["target_pointer"]["formatted"], "90:9300")
        self.assertEqual(even_result["key"], result["key"])
        self.assertEqual(even_result["match"]["target_pointer"],
                         result["match"]["target_pointer"])
        self.assertTrue(result["terminator_found"])
        self.assertEqual([row["key"] for row in inventory["entries"]], [3, 6])
        self.assertIsNone(inventory["key"])
        self.assertIsNone(inventory["match"])

    def test_decodes_x_base_rollover_and_word_crossing_list_pointer(self):
        rom = bytearray(ROM_BYTES)
        map_id = 5
        set_event_base(rom, map_id, 0x7000)  # $90:$F000
        # X=$8800 makes $F000+$8800 wrap below $8000, normalized in bank $91.
        put16(rom, 0x91, 0xF800, 0x0FFE)
        # The list starts at $90:$FFFE; its target word crosses $FFFF->$91:$8000.
        put8(rom, 0x90, 0xFFFE, 6)
        put16(rom, 0x90, 0xFFFF, 0x2000)
        put8(rom, 0x91, 0x8001, 0xFF)

        result = decode_event_list(bytes(rom), map_id, x=0x8800, y=0x0C)

        self.assertEqual(result["table_pointer"]["formatted"], "91:F800")
        self.assertEqual(result["list_pointer"]["formatted"], "90:FFFE")
        self.assertEqual(result["entries"][0]["record_pointer"]["formatted"], "90:FFFE")
        self.assertEqual(result["entries"][0]["target_pointer"]["formatted"], "91:9000")
        self.assertEqual(result["terminator_pointer"]["formatted"], "91:8002")

    def test_missing_event_base_returns_empty_result(self):
        rom = bytearray(ROM_BYTES)
        set_event_base(rom, 9, 0xFFFF)
        result = decode_event_list(bytes(rom), 9, x=0, y=0)
        self.assertIsNone(result["event_base"])
        self.assertIsNone(result["match"])
        self.assertFalse(result["terminator_found"])

    def test_missing_terminator_hits_explicit_record_limit(self):
        rom = bytearray(ROM_BYTES)
        set_event_base(rom, 1, 0x1000)
        put16(rom, 0x90, 0x9000, 0x0100)
        put8(rom, 0x90, 0x9100, 1)
        put16(rom, 0x90, 0x9101, 0x0200)
        with self.assertRaisesRegex(ValueError, r"without \$FF terminator"):
            decode_event_list(bytes(rom), 1, x=0, y=2, max_records=1)

    def test_cli_fails_closed_without_reference_override(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "candidate.sfc"
            path.write_bytes(bytes(ROM_BYTES))
            result = subprocess.run(
                [sys.executable, str(Path(__file__).with_name("rom_event_list_index.py")),
                 str(path), "--map-id", "1", "--x", "0", "--y", "0"],
                capture_output=True, text=True, check=False)
        payload = json.loads(result.stdout)
        self.assertEqual(result.returncode, 1)
        self.assertFalse(payload["matches_asset_rom_sha256_reference"])
        self.assertNotIn("event_list", payload)

    def test_cli_diagnostic_override_emits_event_list_json(self):
        rom = bytearray(ROM_BYTES)
        set_event_base(rom, 1, 0x1000)
        put16(rom, 0x90, 0x9000, 0x0100)
        put8(rom, 0x90, 0x9100, 1)
        put16(rom, 0x90, 0x9101, 0x0200)
        put8(rom, 0x90, 0x9103, 0xFF)
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "candidate.sfc"
            path.write_bytes(rom)
            result = subprocess.run(
                [sys.executable, str(Path(__file__).with_name("rom_event_list_index.py")),
                 str(path), "--map-id", "1", "--x", "0",
                 "--allow-unmatched-reference"],
                capture_output=True, text=True, check=False)
        payload = json.loads(result.stdout)
        self.assertEqual(result.returncode, 0)
        self.assertFalse(payload["matches_asset_rom_sha256_reference"])
        self.assertIsNone(payload["event_list"]["key"])
        self.assertIsNone(payload["event_list"]["match"])
        self.assertEqual([row["key"] for row in payload["event_list"]["entries"]], [1])
        self.assertEqual(payload["event_list"]["entries"][0]["target_pointer"]["formatted"],
                         "90:9200")


if __name__ == "__main__":
    unittest.main()
