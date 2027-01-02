#!/usr/bin/env python3
"""Extract source-defined map/resource/event pointer rows from a Lufia II ROM."""

from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path
from typing import Any


ROM_BYTES = 0x280000
COPIER_HEADER_BYTES = 0x200
ASSET_ROM_SHA256_REFERENCE = (
    "7c34ecb16c10f551120ed7b86cfbc947042f479b52ee74bb3c40e92fdd192b3a"
)


def normalize_rom(data: bytes) -> tuple[bytes, int]:
    if len(data) == ROM_BYTES:
        return data, 0
    if len(data) == ROM_BYTES + COPIER_HEADER_BYTES:
        return data[COPIER_HEADER_BYTES:], COPIER_HEADER_BYTES
    raise ValueError(
        f"expected {ROM_BYTES:#x} ROM bytes with optional {COPIER_HEADER_BYTES:#x} copier header; got {len(data):#x}"
    )


def lorom_offset(bank: int, address: int, rom_size: int = ROM_BYTES) -> int:
    if not 0 <= bank <= 0xFF or not 0x8000 <= address <= 0xFFFF:
        raise ValueError(f"unsupported LoROM address ${bank:02X}:{address:04X}")
    offset = (bank & 0x7F) * 0x8000 + (address & 0x7FFF)
    if offset + 1 >= rom_size:
        raise ValueError(f"LoROM address ${bank:02X}:{address:04X} is outside image")
    return offset


def read8(rom: bytes, bank: int, address: int) -> int:
    offset = lorom_offset(bank, address, len(rom))
    return rom[offset]


def read16(rom: bytes, bank: int, address: int) -> int:
    offset = lorom_offset(bank, address, len(rom))
    if (address & 0x7FFF) == 0x7FFF:
        raise ValueError(f"word read crosses LoROM bank at ${bank:02X}:{address:04X}")
    return rom[offset] | (rom[offset + 1] << 8)


def map_row(rom: bytes, map_id: int) -> dict[str, Any]:
    if not 0 <= map_id <= 0xFF:
        raise ValueError(f"map ID out of range: {map_id}")

    event_entry = 0x8000 + map_id * 3
    event_offset = read16(rom, 0x8F, event_entry)
    event_bank_delta = read8(rom, 0x8F, event_entry + 2)
    if event_offset == 0xFFFF:
        event_base = None
    else:
        event_base = {
            "bank": (0x8F + event_bank_delta) & 0xFF,
            "address": (event_offset + 0x8000) & 0xFFFF,
        }

    header_entry = 0xFCBC + map_id * 3
    header_pointer = read16(rom, 0xCF, header_entry)
    header_bank = read8(rom, 0xCF, header_entry + 2)

    section_gate = read8(rom, 0xCF, 0xF90E + map_id)
    # The source executes ASL and TAX while both A and X are 8-bit here.
    # Thus the second-section flag-table index wraps at 0x100 for map IDs >= 0x80.
    section_flag_index = (map_id * 2) & 0xFF
    section_flags = read16(rom, 0xCF, 0xF9FE + section_flag_index) if section_gate else 0
    second_resource = None
    if section_flags & 0x0F:
        second_resource = 0x0162 + section_flags

    return {
        "map_id": map_id,
        "map_parameter": read16(rom, 0x91, 0xB8B5 + map_id * 2),
        "event_table_entry": f"8F:{event_entry:04X}",
        "event_offset": event_offset,
        "event_bank_delta": event_bank_delta,
        "event_base": event_base,
        "header_table_entry": f"CF:{header_entry:04X}",
        "header_pointer": header_pointer,
        "header_bank": header_bank,
        "primary_resource_id": map_id + 0x3F,
        "second_section_gate": section_gate,
        "second_section_flag_index": section_flag_index if section_gate else None,
        "second_section_flags": section_flags,
        "second_resource_id": second_resource,
    }


def inspect_identity(data: bytes) -> dict[str, Any]:
    normalized, header_bytes = normalize_rom(data)
    rom_sha256 = hashlib.sha256(normalized).hexdigest()
    return {
        "rom_size": len(normalized),
        "rom_sha256": rom_sha256,
        "asset_rom_sha256_reference": ASSET_ROM_SHA256_REFERENCE,
        "matches_asset_rom_sha256_reference": rom_sha256 == ASSET_ROM_SHA256_REFERENCE,
        "copier_header_bytes": header_bytes,
    }


def extract(rom: bytes, map_ids: list[int]) -> dict[str, Any]:
    normalized, _ = normalize_rom(rom)
    identity = inspect_identity(rom)
    return {
        **identity,
        "maps": [map_row(normalized, map_id) for map_id in map_ids],
    }


def parse_map_id(value: str) -> int:
    try:
        map_id = int(value, 0)
    except ValueError as exc:
        raise argparse.ArgumentTypeError(f"invalid map ID: {value}") from exc
    if not 0 <= map_id <= 0xFF:
        raise argparse.ArgumentTypeError("map ID must be in 0..255")
    return map_id


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom", type=Path, help="headerless or 512-byte-header US .sfc/.smc")
    parser.add_argument(
        "--map-id", action="append", type=parse_map_id,
        help="map ID to extract (decimal or 0x-prefixed); repeatable; default: all 256",
    )
    identity_group = parser.add_mutually_exclusive_group()
    identity_group.add_argument(
        "--verify-reference", action="store_true",
        help="check only size/SHA-256 against the embedded US-ROM reference; exit 1 on mismatch",
    )
    identity_group.add_argument(
        "--allow-unmatched-reference", action="store_true",
        help="explicitly permit map extraction from a nonmatching image for diagnostics only",
    )
    args = parser.parse_args()
    try:
        data = args.rom.read_bytes()
        if args.verify_reference:
            result = inspect_identity(data)
            print(json.dumps(result, indent=2))
            return 0 if result["matches_asset_rom_sha256_reference"] else 1
        if not args.allow_unmatched_reference:
            identity = inspect_identity(data)
            if not identity["matches_asset_rom_sha256_reference"]:
                print(json.dumps(identity, indent=2))
                return 1
        result = extract(data, args.map_id or list(range(256)))
    except (OSError, ValueError) as exc:
        parser.error(str(exc))
    print(json.dumps(result, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
