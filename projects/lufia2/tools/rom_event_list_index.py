#!/usr/bin/env python3
"""Decode one map's source-defined field event-list pointer chain."""

from __future__ import annotations

import argparse
import json
from pathlib import Path
from typing import Any

import rom_map_event_index as map_index


def canonical_pointer(bank: int, address: int) -> tuple[int, int]:
    address &= 0xFFFF
    if address < 0x8000:
        return (bank + 1) & 0xFF, address | 0x8000
    return bank & 0xFF, address


def add_base_offset(base: dict[str, int], offset: int) -> tuple[int, int]:
    return canonical_pointer(base["bank"], base["address"] + offset)


def next_pointer(bank: int, address: int) -> tuple[int, int]:
    if address == 0xFFFF:
        return (bank + 1) & 0xFF, 0x8000
    return bank, address + 1


def read_pointer_byte(rom: bytes, pointer: tuple[int, int]) -> int:
    bank, address = pointer
    return map_index.read8(rom, bank, address)


def read_pointer_word(rom: bytes, pointer: tuple[int, int]) -> int:
    low = read_pointer_byte(rom, pointer)
    high = read_pointer_byte(rom, next_pointer(*pointer))
    return low | (high << 8)


def pointer_json(pointer: tuple[int, int]) -> dict[str, int | str]:
    bank, address = pointer
    return {"bank": bank, "address": address, "formatted": f"{bank:02X}:{address:04X}"}


def decode_event_list(
    rom: bytes, map_id: int, x: int, y: int | None = None,
    max_records: int = 0x10000,
) -> dict[str, Any]:
    if not 0 <= x <= 0xFFFF:
        raise ValueError(f"X selector out of range: {x}")
    if y is not None and not 0 <= y <= 0xFFFF:
        raise ValueError(f"Y selector out of range: {y}")
    if not 1 <= max_records <= 0x10000:
        raise ValueError(f"record limit out of range: {max_records}")

    normalized, _ = map_index.normalize_rom(rom)
    row = map_index.map_row(normalized, map_id)
    base = row["event_base"]
    if base is None:
        return {
            "map_id": map_id, "event_base": None, "x": x, "y": y,
            "key": None if y is None else (y & 0xFF) >> 1,
            "entries": [], "match": None,
            "terminator_found": False,
        }

    base_pointer = canonical_pointer(base["bank"], base["address"])
    table_pointer = add_base_offset(
        {"bank": base_pointer[0], "address": base_pointer[1]}, x)
    list_offset = read_pointer_word(normalized, table_pointer)
    list_pointer = add_base_offset(
        {"bank": base_pointer[0], "address": base_pointer[1]}, list_offset)
    wanted_key = None if y is None else (y & 0xFF) >> 1
    entries: list[dict[str, Any]] = []
    match = None
    cursor = list_pointer
    for _ in range(max_records):
        record_pointer = cursor
        key = read_pointer_byte(normalized, cursor)
        cursor = next_pointer(*cursor)
        if key == 0xFF:
            return {
                "map_id": map_id,
                "event_base": pointer_json(base_pointer),
                "x": x,
                "y": y,
                "key": wanted_key,
                "table_pointer": pointer_json(table_pointer),
                "list_offset": list_offset,
                "list_pointer": pointer_json(list_pointer),
                "entries": entries,
                "match": match,
                "terminator_found": True,
                "terminator_pointer": pointer_json(cursor),
            }
        offset = read_pointer_word(normalized, cursor)
        cursor = next_pointer(*next_pointer(*cursor))
        target = add_base_offset(
            {"bank": base_pointer[0], "address": base_pointer[1]}, offset)
        record = {
            "key": key,
            "relative_target": offset,
            "record_pointer": pointer_json(record_pointer),
            "target_pointer": pointer_json(target),
        }
        entries.append(record)
        if wanted_key is not None and key == wanted_key and match is None:
            match = record
    raise ValueError(f"event list exceeded {max_records} records without $FF terminator")


def parse_word(value: str) -> int:
    try:
        result = int(value, 0)
    except ValueError as exc:
        raise argparse.ArgumentTypeError(f"invalid 16-bit value: {value}") from exc
    if not 0 <= result <= 0xFFFF:
        raise argparse.ArgumentTypeError("value must be in 0..65535")
    return result


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom", type=Path, help="headerless or 512-byte-header US .sfc/.smc")
    parser.add_argument("--map-id", required=True, type=map_index.parse_map_id)
    parser.add_argument("--x", required=True, type=parse_word,
                        help="X selector passed to $80:E722")
    parser.add_argument("--y", type=parse_word,
                        help="optional Y value passed to $80:E722; key is (Y low byte)/2")
    parser.add_argument("--allow-unmatched-reference", action="store_true",
                        help="permit diagnostic extraction from a hash-mismatched image")
    args = parser.parse_args()
    try:
        data = args.rom.read_bytes()
        identity = map_index.inspect_identity(data)
        if not identity["matches_asset_rom_sha256_reference"] and not args.allow_unmatched_reference:
            print(json.dumps(identity, indent=2))
            return 1
        result = decode_event_list(data, args.map_id, args.x, args.y)
    except (OSError, ValueError) as exc:
        parser.error(str(exc))
    print(json.dumps({**identity, "event_list": result}, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
