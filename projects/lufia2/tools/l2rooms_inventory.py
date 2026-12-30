#!/usr/bin/env python3
"""Validate and inventory a Lufia II L2RD v6 room metadata asset."""

from __future__ import annotations

import argparse
import collections
import hashlib
import json
import pathlib
import struct
import sys
import zlib

HEADER_SIZE = 64
DIRECTORY_SIZE = 48


def u16(data: bytes, offset: int) -> int:
    return struct.unpack_from("<H", data, offset)[0]


def u32(data: bytes, offset: int) -> int:
    return struct.unpack_from("<I", data, offset)[0]


def read_void(payload: bytes, offset: int, width: int, height: int, map_id: int) -> dict[str, int]:
    mode, x, y, block = struct.unpack_from("<HHHH", payload, offset)
    if mode > 2:
        raise ValueError(f"map {map_id} has invalid void mode {mode}")
    if mode == 1 and (x >= width or y >= height):
        raise ValueError(f"map {map_id} source-cell void is outside the map")
    if mode == 2 and block > 0x3FF:
        raise ValueError(f"map {map_id} void block is out of range")
    return {"mode": mode, "x": x, "y": y, "block": block}


def paint_value_is_valid(value: int) -> bool:
    return value <= 0x3FF or value >= 0xFFFD


def validate_paint_records(
    payload: bytes, map_id: int, width: int, height: int, band: int,
    codec: int, count: int, patch_offset: int, encoded_size: int, decoded_size: int,
) -> None:
    stream = payload[patch_offset : patch_offset + encoded_size]
    if codec == 2:
        inflater = zlib.decompressobj()
        try:
            decoded = inflater.decompress(stream) + inflater.flush()
        except zlib.error as error:
            raise ValueError(f"map {map_id} has invalid compressed paint data") from error
        if not inflater.eof or inflater.unused_data or inflater.unconsumed_tail:
            raise ValueError(f"map {map_id} compressed paint stream is not exact")
        stream = decoded
    if len(stream) != decoded_size:
        raise ValueError(f"map {map_id} decoded paint size mismatch")

    map_width = width + 2 * band
    map_height = height + 2 * band
    area = map_width * map_height
    cursor = 0
    next_position = 0
    for _ in range(count):
        if codec == 0:
            if len(stream) - cursor < 8:
                raise ValueError(f"map {map_id} truncated raw paint record")
            px, py, bg1, bg2 = struct.unpack_from("<hhHH", stream, cursor)
            cursor += 8
            if not (-band <= px < width + band and -band <= py < height + band):
                raise ValueError(f"map {map_id} raw paint coordinate is outside its band")
            x, y = px + band, py + band
            position = y * map_width + x
        else:
            gap = 0
            shift = 0
            while True:
                if cursor >= len(stream) or shift > 14:
                    raise ValueError(f"map {map_id} has an invalid paint position gap")
                byte = stream[cursor]
                cursor += 1
                gap |= (byte & 0x7F) << shift
                if not byte & 0x80:
                    if shift and not byte:
                        raise ValueError(f"map {map_id} has a noncanonical paint position gap")
                    break
                shift += 7
            if gap >= area or next_position >= area or gap >= area - next_position:
                raise ValueError(f"map {map_id} paint position is outside its band")
            if len(stream) - cursor < 4:
                raise ValueError(f"map {map_id} truncated compressed paint record")
            position = next_position + gap
            bg1, bg2 = struct.unpack_from("<HH", stream, cursor)
            cursor += 4
        if position < next_position or not paint_value_is_valid(bg1) or not paint_value_is_valid(bg2):
            raise ValueError(f"map {map_id} has unordered or invalid paint values")
        next_position = position + 1
    if cursor != len(stream):
        raise ValueError(f"map {map_id} has trailing paint bytes")


def inspect(path: pathlib.Path, *, include_details: bool = False) -> dict[str, object]:
    data = path.read_bytes()
    if len(data) < HEADER_SIZE or data[:4] != b"L2RD":
        raise ValueError("not an L2RD file or truncated header")
    version, header_size = struct.unpack_from("<HH", data, 4)
    if version != 6 or header_size != HEADER_SIZE:
        raise ValueError(f"expected L2RD version 6/header 64, got {version}/{header_size}")

    expected_rom_sha = data[8:40].hex()
    map_count, directory_offset, strings_offset, declared_size, declared_crc = struct.unpack_from(
        "<IIIII", data, 40
    )
    if declared_size != len(data):
        raise ValueError("declared file size does not match actual size")
    if zlib.crc32(data[HEADER_SIZE:]) & 0xFFFFFFFF != declared_crc:
        raise ValueError("payload CRC32 mismatch")
    directory_end = directory_offset + map_count * DIRECTORY_SIZE
    if directory_offset < HEADER_SIZE or directory_end > strings_offset or strings_offset > len(data):
        raise ValueError("directory/string ranges are invalid")

    ids: list[int] = []
    widths: list[int] = []
    heights: list[int] = []
    kinds: collections.Counter[int] = collections.Counter()
    codecs: collections.Counter[int] = collections.Counter()
    bands: collections.Counter[int] = collections.Counter()
    maps_with_paints = 0
    paint_records = 0
    payload_bytes = 0
    map_details: list[dict[str, int]] = []

    for index in range(map_count):
        entry = directory_offset + index * DIRECTORY_SIZE
        map_id = u16(data, entry)
        width, height = data[entry + 2], data[entry + 3]
        kind = u16(data, entry + 4)
        payload_offset, payload_size = struct.unpack_from("<II", data, entry + 40)
        if not width or not height or payload_offset < directory_end:
            raise ValueError(f"invalid directory entry for map {map_id}")
        if payload_offset + payload_size > strings_offset or payload_size < 64:
            raise ValueError(f"map {map_id} payload is out of range")
        payload = data[payload_offset : payload_offset + payload_size]
        if payload[:4] != b"MAP6" or u32(payload, 4) != payload_size or u16(payload, 8) < 64:
            raise ValueError(f"map {map_id} has an invalid MAP6 header")
        bg1_void = read_void(payload, 20, width, height, map_id)
        bg2_void = read_void(payload, 28, width, height, map_id)
        if payload[61] > 2 or payload[62] > 2 or (payload[63] & (payload[63] >> 1) & 0x55):
            raise ValueError(f"map {map_id} has invalid extension/repeat settings")
        band = u16(payload, 18)
        patch_offset, count = struct.unpack_from("<II", payload, 36)
        extra_offset, extra_size = struct.unpack_from("<II", payload, 44)
        encoded_size, decoded_size = struct.unpack_from("<II", payload, 52)
        codec = payload[60]
        area = (width + 2 * band) * (height + 2 * band)
        if band > 64 or codec > 2 or count > area:
            raise ValueError(f"map {map_id} has invalid band/codec/paint count")
        if patch_offset < u16(payload, 8) or patch_offset + encoded_size > payload_size:
            raise ValueError(f"map {map_id} encoded paint range is invalid")
        if extra_size and (extra_offset < u16(payload, 8) or extra_offset + extra_size > payload_size):
            raise ValueError(f"map {map_id} extra range is invalid")
        if codec == 0 and encoded_size != count * 8:
            raise ValueError(f"map {map_id} raw paint byte count is inconsistent")
        if codec != 0 and (decoded_size < count * 5 or decoded_size > count * 7):
            raise ValueError(f"map {map_id} decoded paint size is inconsistent")
        validate_paint_records(
            payload, map_id, width, height, band, codec, count,
            patch_offset, encoded_size, decoded_size,
        )

        ids.append(map_id)
        widths.append(width)
        heights.append(height)
        kinds[kind] += 1
        codecs[codec] += 1
        bands[band] += 1
        maps_with_paints += count > 0
        paint_records += count
        payload_bytes += payload_size
        if include_details:
            map_details.append({
                "map_id": map_id,
                "width": width,
                "height": height,
                "kind": kind,
                "paint_band": band,
                "codec": codec,
                "paint_record_count": count,
                "payload_size": payload_size,
                "bg1_void_mode": bg1_void["mode"],
                "bg1_void_x": bg1_void["x"],
                "bg1_void_y": bg1_void["y"],
                "bg1_void_block": bg1_void["block"],
                "bg2_void_mode": bg2_void["mode"],
                "bg2_void_x": bg2_void["x"],
                "bg2_void_y": bg2_void["y"],
                "bg2_void_block": bg2_void["block"],
                "bg1_extend": payload[61],
                "bg2_extend": payload[62],
                "repeat": payload[63],
            })

    if len(set(ids)) != len(ids):
        raise ValueError("duplicate map IDs in directory")
    result: dict[str, object] = {
        "path": str(path),
        "asset_sha256": hashlib.sha256(data).hexdigest(),
        "embedded_rom_sha256_reference": expected_rom_sha,
        "rom_file_was_checked": False,
        "format_version": version,
        "map_records": map_count,
        "map_ids": ids,
        "directory_kinds": dict(sorted(kinds.items())),
        "width_range": [min(widths), max(widths)],
        "height_range": [min(heights), max(heights)],
        "paint_band_counts": dict(sorted(bands.items())),
        "paint_codec_counts": dict(sorted(codecs.items())),
        "maps_with_paint_records": maps_with_paints,
        "total_paint_records": paint_records,
        "payload_bytes": payload_bytes,
        "payload_crc32_valid": True,
    }
    if include_details:
        result["map_details"] = map_details
    return result


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("asset", type=pathlib.Path, help="path to assets/widescreen/lufia2.l2rooms")
    parser.add_argument(
        "--details", action="store_true",
        help="include each host-side map metadata record in the JSON output",
    )
    args = parser.parse_args()
    try:
        result = inspect(args.asset, include_details=args.details)
    except (OSError, ValueError, struct.error) as error:
        print(f"l2rooms_inventory: {error}", file=sys.stderr)
        return 2
    print(json.dumps(result, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
