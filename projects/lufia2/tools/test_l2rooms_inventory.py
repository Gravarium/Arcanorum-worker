#!/usr/bin/env python3
"""Synthetic structural tests for l2rooms_inventory; no ROM data required."""

from __future__ import annotations

import pathlib
import csv
import struct
import tempfile
import unittest
import zlib

import l2rooms_inventory as inventory


def make_asset(map_ids=(0x1234,), *, codec=0, count=0, encoded_size=0, decoded_size=0,
               bg1_void=(0, 0, 0, 0), bg2_void=(0, 0, 0, 0), extend=(0, 0), repeat=0,
               paint_data=None):
    payload_size = 64 + encoded_size
    directory_offset = 64
    directory_end = directory_offset + len(map_ids) * inventory.DIRECTORY_SIZE
    strings_offset = directory_end + len(map_ids) * payload_size
    data = bytearray(strings_offset)

    data[:4] = b"L2RD"
    struct.pack_into("<HH", data, 4, 6, inventory.HEADER_SIZE)
    data[8:40] = bytes(range(32))
    struct.pack_into("<IIIII", data, 40, len(map_ids), directory_offset,
                     strings_offset, len(data), 0)

    for i, map_id in enumerate(map_ids):
        entry = directory_offset + i * inventory.DIRECTORY_SIZE
        struct.pack_into("<HBBH", data, entry, map_id, 8, 8, 1)
        payload_offset = directory_end + i * payload_size
        struct.pack_into("<II", data, entry + 40, payload_offset, payload_size)

        payload = bytearray(payload_size)
        payload[:4] = b"MAP6"
        struct.pack_into("<I", payload, 4, payload_size)
        struct.pack_into("<H", payload, 8, 64)
        struct.pack_into("<H", payload, 18, 8)
        struct.pack_into("<HHHH", payload, 20, *bg1_void)
        struct.pack_into("<HHHH", payload, 28, *bg2_void)
        struct.pack_into("<II", payload, 36, 64, count)
        struct.pack_into("<II", payload, 44, 0, 0)
        struct.pack_into("<II", payload, 52, encoded_size, decoded_size)
        payload[60] = codec
        payload[61:64] = bytes((*extend, repeat))
        if paint_data is not None:
            payload[64:64 + encoded_size] = paint_data
        data[payload_offset:payload_offset + payload_size] = payload

    struct.pack_into("<I", data, 56, zlib.crc32(data[64:]) & 0xFFFFFFFF)
    return bytes(data)


class L2RoomsInventoryTests(unittest.TestCase):
    def inspect_bytes(self, data, *, include_details=False):
        with tempfile.TemporaryDirectory() as temp_dir:
            path = pathlib.Path(temp_dir) / "fixture.l2rooms"
            path.write_bytes(data)
            return inventory.inspect(path, include_details=include_details)

    def test_valid_raw_empty_map(self):
        result = self.inspect_bytes(make_asset())
        self.assertEqual(result["map_ids"], [0x1234])
        self.assertEqual(result["map_records"], 1)
        self.assertEqual(result["paint_codec_counts"], {0: 1})
        self.assertTrue(result["payload_crc32_valid"])
        self.assertFalse(result["rom_file_was_checked"])

    def test_details_preserve_map_directory_metadata(self):
        with tempfile.TemporaryDirectory() as temp_dir:
            path = pathlib.Path(temp_dir) / "fixture.l2rooms"
            path.write_bytes(make_asset())
            result = inventory.inspect(path, include_details=True)
        self.assertEqual(result["map_details"], [{
            "map_id": 0x1234,
            "width": 8,
            "height": 8,
            "kind": 1,
            "paint_band": 8,
            "codec": 0,
            "paint_record_count": 0,
            "payload_size": 64,
            "bg1_void_mode": 0,
            "bg1_void_x": 0,
            "bg1_void_y": 0,
            "bg1_void_block": 0,
            "bg2_void_mode": 0,
            "bg2_void_x": 0,
            "bg2_void_y": 0,
            "bg2_void_block": 0,
            "bg1_extend": 0,
            "bg2_extend": 0,
            "repeat": 0,
        }])

    def test_details_decode_void_fill_and_repeat_fields(self):
        result = self.inspect_bytes(make_asset(
            bg1_void=(1, 3, 5, 0), bg2_void=(2, 0, 0, 0x123),
            extend=(1, 2), repeat=0xA4,
        ), include_details=True)["map_details"][0]
        self.assertEqual(result["bg1_void_mode"], 1)
        self.assertEqual((result["bg1_void_x"], result["bg1_void_y"]), (3, 5))
        self.assertEqual(result["bg2_void_block"], 0x123)
        self.assertEqual((result["bg1_extend"], result["bg2_extend"]), (1, 2))
        self.assertEqual(result["repeat"], 0xA4)

    def test_source_cell_void_must_be_inside_map(self):
        with self.assertRaisesRegex(ValueError, "outside the map"):
            self.inspect_bytes(make_asset(bg1_void=(1, 8, 0, 0)))

    def test_void_block_must_fit_ten_bits(self):
        with self.assertRaisesRegex(ValueError, "block is out of range"):
            self.inspect_bytes(make_asset(bg2_void=(2, 0, 0, 0x400)))

    def test_invalid_repeat_bits_rejected(self):
        with self.assertRaisesRegex(ValueError, "extension/repeat"):
            self.inspect_bytes(make_asset(repeat=0x03))

    def test_invalid_void_mode_rejected(self):
        with self.assertRaisesRegex(ValueError, "invalid void mode"):
            self.inspect_bytes(make_asset(bg1_void=(3, 0, 0, 0)))

    def test_raw_paint_records_validate_signed_coordinates_and_sentinels(self):
        records = struct.pack("<hhHH", -8, 0, 0xFFFE, 0xFFFD)
        records += struct.pack("<hhHH", 15, 15, 0x123, 0x3FF)
        result = self.inspect_bytes(make_asset(
            codec=0, count=2, encoded_size=len(records), decoded_size=len(records),
            paint_data=records,
        ))
        self.assertEqual(result["total_paint_records"], 2)

    def test_gap_coded_paint_records_validate_sorted_positions(self):
        records = bytes((0x00,)) + struct.pack("<HH", 0x002, 0x003)
        records += bytes((0x02,)) + struct.pack("<HH", 0x004, 0x005)
        result = self.inspect_bytes(make_asset(
            codec=1, count=2, encoded_size=len(records), decoded_size=len(records),
            paint_data=records,
        ))
        self.assertEqual(result["total_paint_records"], 2)

    def test_zlib_gap_coded_paint_records_validate(self):
        records = bytes((0x01,)) + struct.pack("<HH", 0x002, 0x003)
        compressed = zlib.compress(records)
        result = self.inspect_bytes(make_asset(
            codec=2, count=1, encoded_size=len(compressed), decoded_size=len(records),
            paint_data=compressed,
        ))
        self.assertEqual(result["total_paint_records"], 1)

    def test_gap_coded_paint_rejects_bad_value_and_trailing_bytes(self):
        invalid_value = bytes((0,)) + struct.pack("<HH", 0x1000, 0)
        with self.assertRaisesRegex(ValueError, "invalid paint values"):
            self.inspect_bytes(make_asset(
                codec=1, count=1, encoded_size=len(invalid_value), decoded_size=len(invalid_value),
                paint_data=invalid_value,
            ))
        trailing = bytes((0,)) + struct.pack("<HH", 0, 0) + b"x"
        with self.assertRaisesRegex(ValueError, "trailing paint bytes"):
            self.inspect_bytes(make_asset(
                codec=1, count=1, encoded_size=len(trailing), decoded_size=len(trailing),
                paint_data=trailing,
            ))

    def test_valid_codec2_minimum_decoded_size(self):
        records = bytes((0,)) + struct.pack("<HH", 0x001, 0x002)
        compressed = zlib.compress(records)
        result = self.inspect_bytes(
            make_asset(codec=2, count=1, encoded_size=len(compressed), decoded_size=5,
                       paint_data=compressed)
        )
        self.assertEqual(result["paint_codec_counts"], {2: 1})

    def test_duplicate_map_ids_rejected(self):
        with self.assertRaisesRegex(ValueError, "duplicate map IDs"):
            self.inspect_bytes(make_asset((7, 7)))

    def test_payload_crc_mismatch_rejected(self):
        data = bytearray(make_asset())
        data[-1] ^= 0x01
        with self.assertRaisesRegex(ValueError, "CRC32 mismatch"):
            self.inspect_bytes(bytes(data))

    def test_compressed_decoded_size_range_enforced(self):
        with self.assertRaisesRegex(ValueError, "decoded paint size"):
            self.inspect_bytes(make_asset(codec=2, count=1, encoded_size=1, decoded_size=8))

    def test_checked_in_metadata_csv_matches_asset_details(self):
        project = pathlib.Path(__file__).resolve().parents[1]
        asset = project / "upstream/Lufia2SNESRecomp/assets/widescreen/lufia2.l2rooms"
        csv_path = project / "research/l2rooms-v6-map-records.csv"
        expected = inventory.inspect(asset, include_details=True)["map_details"]
        with csv_path.open(encoding="utf-8", newline="") as source:
            actual = [
                {key: int(value) for key, value in row.items()}
                for row in csv.DictReader(source)
            ]
        self.assertEqual(actual, expected)


if __name__ == "__main__":
    unittest.main()
