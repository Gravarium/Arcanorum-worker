#!/usr/bin/env python3
"""Summarize the pinned Lufia II game-data image run table."""

from __future__ import annotations

import argparse
import re
from collections import Counter
from pathlib import Path


TYPE_NAMES = {
    0: "code (omitted)",
    1: "text",
    2: "font",
    3: "graphics",
    4: "music",
    5: "maps",
    6: "tables",
}
RANGE_SIZE = 8
HEADER_SIZE = 20
DEFAULT_LAYOUT = (
    Path(__file__).resolve().parents[1]
    / "upstream/Lufia2SNESRecomp/src/lufia2_game_data_layout.h"
)


def parse_layout(source: str) -> tuple[int, Counter[int], Counter[int]]:
    image_size, runs = parse_runs(source)
    counts: Counter[int] = Counter()
    payloads: Counter[int] = Counter()
    for run in runs:
        counts[run["kind"]] += 1
        payloads[run["kind"]] += run["length"]
    return image_size, counts, payloads


def parse_runs(source: str) -> tuple[int, list[dict[str, int | str]]]:
    image_match = re.search(
        r"LUFIA2_GAME_DATA_IMAGE_SIZE\s*=\s*(0x[0-9a-fA-F]+|\d+)", source
    )
    runs_match = re.search(
        r"kGameDataRuns\[\]\s*=\s*\{(.*?)\};", source, flags=re.DOTALL
    )
    if not image_match or not runs_match:
        raise ValueError("missing game-data image size or run table")

    image_size = int(image_match.group(1), 0)
    values = [int(value) for value in re.findall(r"\b\d+\b", runs_match.group(1))]
    if not values:
        raise ValueError("empty game-data run table")

    runs: list[dict[str, int | str]] = []
    offset = 0
    for index, packed in enumerate(values):
        kind, length = packed & 7, packed >> 3
        if kind not in TYPE_NAMES or length == 0:
            raise ValueError(f"invalid packed game-data run: {packed}")
        runs.append({"index": index, "start": offset, "end": offset + length,
                     "length": length, "kind": kind,
                     "kind_name": TYPE_NAMES[kind]})
        offset += length
    if offset != image_size:
        raise ValueError(
            f"run lengths total {offset}, expected {image_size}"
        )
    return image_size, runs


def find_run(runs: list[dict[str, int | str]], offset: int) -> dict[str, int | str]:
    for run in runs:
        if int(run["start"]) <= offset < int(run["end"]):
            return run
    raise ValueError(f"image offset {offset:#x} is outside game-data runs")


def lorom_offset(bank: int, address: int) -> int:
    if not 0x80 <= bank <= 0xFF or not 0x8000 <= address <= 0xFFFF:
        raise ValueError(f"unsupported LoROM address ${bank:02X}:{address:04X}")
    return (bank & 0x7F) * 0x8000 + (address & 0x7FFF)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("layout", nargs="?", type=Path, default=DEFAULT_LAYOUT)
    parser.add_argument("--address", help="also locate a LoROM address BANK:ADDR")
    args = parser.parse_args()
    source = args.layout.read_text()
    image_size, counts, payloads = parse_layout(source)
    print(f"image bytes: {image_size} (0x{image_size:X})")
    print(f"packed runs: {sum(counts.values())}")
    for kind in sorted(TYPE_NAMES):
        if kind == 0:
            serialized = "—"
        else:
            serialized = str(payloads[kind] + counts[kind] * RANGE_SIZE + HEADER_SIZE)
        print(
            f"{kind} {TYPE_NAMES[kind]}: runs={counts[kind]} "
            f"payload={payloads[kind]} serialized-file-bytes={serialized}"
        )
    if args.address:
        try:
            bank_text, address_text = args.address.split(":", 1)
            bank, address = int(bank_text, 16), int(address_text, 16)
        except ValueError as error:
            raise SystemExit("--address must be BANK:ADDR in hexadecimal") from error
        offset = lorom_offset(bank, address)
        _, runs = parse_runs(source)
        run = find_run(runs, offset)
        print(f"${bank:02X}:{address:04X} -> image offset {offset:#x}: "
              f"run {run['index']} {run['kind_name']} "
              f"range [{run['start']:#x}, {run['end']:#x})")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
