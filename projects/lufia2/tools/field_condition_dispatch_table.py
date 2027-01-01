#!/usr/bin/env python3
"""Inventory the $80:E59E field-condition indirect-call table in usa.asm.

This reads the checked-in USA assembly listing only. It does not use a ROM.
The dispatcher adds $60 to an 8-bit selector before indexing the table, so
this reports all even selector values by their resulting wrapped table offset.
"""

from __future__ import annotations

import argparse
from collections import Counter
import json
from pathlib import Path
import sys


PROJECT = Path(__file__).resolve().parents[1]
UPSTREAM = PROJECT / "upstream" / "Lufia2SNESRecomp"
TABLE_ADDRESS = 0xE59E
DIRECT_C_TARGETS = {0xE15A, 0xE458, 0xCD88}


def collect() -> dict[str, object]:
    sys.path.insert(0, str(UPSTREAM / "scripts"))
    try:
        import program_listing  # type: ignore[import-not-found]

        image = program_listing.assemble(
            (UPSTREAM / "recomp/program/usa.asm").read_text(encoding="utf-8")
        )
    finally:
        sys.path.remove(str(UPSTREAM / "scripts"))

    base = (0x80 & 0x7F) * 0x8000 + (TABLE_ADDRESS & 0x7FFF)
    rows = []
    for selector in range(0, 0x100, 2):
        table_offset = (selector + 0x60) & 0xFF
        offset = base + table_offset
        target = image[offset] | (image[offset + 1] << 8)
        rows.append({
            "selector": selector,
            "table_offset": table_offset,
            "target": f"80:{target:04X}",
            "direct_c_route": target in DIRECT_C_TARGETS,
        })

    frequencies = Counter(row["target"] for row in rows)
    direct = [row for row in rows if row["direct_c_route"]]
    return {
        "table": "80:E59E",
        "source": "checked-in USA assembly listing; no ROM bytes",
        "selector_count": len(rows),
        "unique_targets": len(frequencies),
        "direct_c_selector_count": len(direct),
        "direct_c_targets": sorted({row["target"] for row in direct}),
        "target_frequencies": dict(sorted(frequencies.items())),
        "rows": rows,
    }


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--json", action="store_true")
    args = parser.parse_args()
    data = collect()
    if args.json:
        print(json.dumps(data, indent=2))
    else:
        print(f"{data['table']}: {data['selector_count']} even selectors, "
              f"{data['unique_targets']} unique targets; "
              f"{data['direct_c_selector_count']} route to the three "
              "explicit C handlers.")
        for row in data["rows"]:
            route = "direct C" if row["direct_c_route"] else "handoff target"
            print(f"${row['selector']:02X} -> +${row['table_offset']:02X} "
                  f"-> ${row['target']} ({route})")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
