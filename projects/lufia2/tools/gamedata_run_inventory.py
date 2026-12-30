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

    counts: Counter[int] = Counter()
    payloads: Counter[int] = Counter()
    for packed in values:
        kind, length = packed & 7, packed >> 3
        if kind not in TYPE_NAMES or length == 0:
            raise ValueError(f"invalid packed game-data run: {packed}")
        counts[kind] += 1
        payloads[kind] += length
    if sum(payloads.values()) != image_size:
        raise ValueError(
            f"run lengths total {sum(payloads.values())}, expected {image_size}"
        )
    return image_size, counts, payloads


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("layout", nargs="?", type=Path, default=DEFAULT_LAYOUT)
    args = parser.parse_args()
    image_size, counts, payloads = parse_layout(args.layout.read_text())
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
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
