#!/usr/bin/env python3
"""Map SNES LoROM addresses into the Lufia II extracted-data run layout.

The result identifies an extraction category, not the semantic contents of a run.
"""
from __future__ import annotations

import argparse
import re
from pathlib import Path

TYPE_NAMES = {
    0: "program",
    1: "text",
    2: "font",
    3: "graphics",
    4: "music",
    5: "maps",
    6: "tables",
}


def parse_address(value: str) -> int:
    text = value.strip().replace("$", "").replace(":", "")
    number = int(text, 16)
    if not 0 <= number <= 0xFFFFFF:
        raise ValueError(f"address out of 24-bit range: {value}")
    bank, offset = number >> 16, number & 0xFFFF
    if bank in (0x7E, 0x7F) or offset < 0x8000:
        raise ValueError(f"not a LoROM ROM address: {value}")
    return number


def load_runs(header: Path) -> tuple[list[tuple[int, int, int, int]], int]:
    source = header.read_text(encoding="utf-8")
    match = re.search(
        r"kGameDataRuns\[\]\s*=\s*\{(.*?)\};", source, re.DOTALL
    )
    image = re.search(
        r"LUFIA2_GAME_DATA_IMAGE_SIZE\s*=\s*0x([0-9A-Fa-f]+)", source
    )
    if not match or not image:
        raise ValueError(f"could not parse run table/image size: {header}")
    values = [int(value) for value in re.findall(r"\b\d+\b", match.group(1))]
    runs: list[tuple[int, int, int, int]] = []
    position = 0
    for index, value in enumerate(values):
        kind, length = value & 7, value >> 3
        if kind not in TYPE_NAMES or length <= 0:
            raise ValueError(f"invalid run {index}: {value}")
        runs.append((position, position + length, kind, index))
        position += length
    expected = int(image.group(1), 16)
    if position != expected:
        raise ValueError(
            f"run total 0x{position:X} does not match image size 0x{expected:X}"
        )
    return runs, position


def image_offset(address: int) -> int:
    bank, offset = address >> 16, address & 0xFFFF
    return ((bank & 0x7F) << 15) | (offset & 0x7FFF)


def locate(address: int, runs: list[tuple[int, int, int, int]]) -> tuple[int, int, int]:
    offset = image_offset(address)
    for start, end, kind, index in runs:
        if start <= offset < end:
            return offset, kind, index
    raise ValueError(f"address 0x{address:06X} maps outside the image")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("addresses", nargs="+", help="SNES addresses like $CF:FCBC")
    parser.add_argument("--header", type=Path)
    args = parser.parse_args()
    header = args.header
    if header is None:
        root = Path(__file__).resolve().parents[3]
        header = (
            root
            / "projects/lufia2/reference/Lufia2SNESRecomp/src/lufia2_game_data_layout.h"
        )
    runs, image_size = load_runs(header)
    print(f"layout image: 0x{image_size:X}; runs: {len(runs)}")
    for value in args.addresses:
        address = parse_address(value)
        offset, kind, index = locate(address, runs)
        start, end, _, _ = runs[index]
        print(
            f"\x24{address >> 16:02X}:{address & 0xFFFF:04X} "
            f"image+0x{offset:06X} {TYPE_NAMES[kind]} "
            f"run={index} run+0x{offset - start:X} "
            f"span=0x{start:06X}-0x{end - 1:06X}"
        )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
