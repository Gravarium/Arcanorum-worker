#!/usr/bin/env python3
"""Compare event opcode comments with the packed data span at $80:E5A4.

This inventories table capacity from the pinned image-layout metadata. It does
not read the absent table payload and cannot map candidate bytes to handlers.
"""

from __future__ import annotations

import argparse
import re
from pathlib import Path

from event_opcode_inventory import inventory


DEFAULT_ROOT = Path("projects/lufia2/upstream/Lufia2SNESRecomp")
TABLE_ADDRESS = 0x80E5A4


def packed_runs(layout_source: str) -> list[int]:
    match = re.search(
        r"kGameDataRuns\[\]\s*=\s*\{(.*?)\};", layout_source, flags=re.DOTALL
    )
    if not match:
        raise ValueError("missing kGameDataRuns")
    values = [int(value) for value in re.findall(r"\b\d+\b", match.group(1))]
    if not values or any((value >> 3) == 0 for value in values):
        raise ValueError("empty or zero-length game-data run")
    return values


def table_capacity(
    runs: list[int], address: int = TABLE_ADDRESS
) -> tuple[int, int, int, int]:
    image_offset = ((address >> 16) & 0x7F) * 0x8000 + (address & 0x7FFF)
    cursor = 0
    for index, packed in enumerate(runs):
        length, kind = packed >> 3, packed & 7
        end = cursor + length
        if cursor <= image_offset < end:
            if kind != 6:
                raise ValueError(f"table address is in file type {kind}, expected tables")
            remaining = end - image_offset
            if remaining & 1:
                raise ValueError("table-to-run-end capacity is not word aligned")
            return image_offset, index, end, remaining // 2
        cursor = end
    raise ValueError(f"address ${address:06X} is outside all game-data runs")


def missing_candidates(entry_count: int, annotated_ids: set[int]) -> list[int]:
    if any(value < 0 or value >= entry_count for value in annotated_ids):
        raise ValueError("annotated opcode ID exceeds the inferred table capacity")
    return [value for value in range(entry_count) if value not in annotated_ids]


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--source-root", type=Path, default=DEFAULT_ROOT)
    args = parser.parse_args()
    layout = args.source_root / "src/lufia2_game_data_layout.h"
    header = args.source_root / "lib/lufia2-decomp/src/field/event_script_internal.h"
    runs = packed_runs(layout.read_text())
    offset, run_index, run_end, entry_count = table_capacity(runs)
    _, ids_to_names, _ = inventory(header)
    missing = missing_candidates(entry_count, set(ids_to_names))
    print(f"event table address: ${TABLE_ADDRESS:06X} (image offset ${offset:06X})")
    print(f"tables.dat run: {run_index} ends at image offset ${run_end:06X}")
    print(f"remaining word slots to run boundary: {entry_count}")
    print(f"annotated byte IDs in this domain: {entry_count - len(missing)}")
    print("unannotated candidate IDs (no handler join): " +
          " ".join(f"${value:02X}" for value in missing))
    print("Candidate domain is inferred from run capacity; raw table bytes are absent.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
