#!/usr/bin/env python3
"""Join the $81:A867 action-type table in the USA listing to C handlers."""

from __future__ import annotations

import argparse
import json
from pathlib import Path
import sys
import tomllib


PROJECT = Path(__file__).resolve().parents[1]
UPSTREAM = PROJECT / "upstream" / "Lufia2SNESRecomp"
TABLE_BANK = 0x81
TABLE_ADDRESS = 0xA867
TABLE_COUNT = 0x20


def assemble_listing() -> bytes:
    listing = UPSTREAM / "recomp/program/usa.asm"
    scripts = UPSTREAM / "scripts"
    sys.path.insert(0, str(scripts))
    try:
        import program_listing  # type: ignore[import-not-found]
        return program_listing.assemble(listing.read_text(encoding="utf-8"))
    finally:
        sys.path.remove(str(scripts))


def function_names() -> dict[int, list[str]]:
    path = UPSTREAM / "lib/lufia2-decomp/metadata/functions.toml"
    metadata = tomllib.loads(path.read_text(encoding="utf-8"))
    names: dict[int, list[str]] = {}
    for function in metadata["function"]:
        address = function["address"]
        bank, pc = address.split(":")
        if int(bank, 16) == TABLE_BANK:
            names.setdefault(int(pc, 16), []).append(function["name"])
    return names


def collect() -> dict:
    image = assemble_listing()
    start = (TABLE_BANK & 0x7F) * 0x8000 + (TABLE_ADDRESS & 0x7FFF)
    end = start + TABLE_COUNT * 2
    if end > len(image):
        raise ValueError(f"table range {start:#x}..{end:#x} is outside listing image")
    raw = image[start:end]
    words = [raw[index] | (raw[index + 1] << 8)
             for index in range(0, len(raw), 2)]
    names = function_names()
    rows = [
        {
            "action_type": action_type,
            "target": f"{TABLE_BANK:02X}:{target:04X}",
            "handler_names": names.get(target, []),
        }
        for action_type, target in enumerate(words)
    ]
    unique = {row["target"] for row in rows}
    return {
        "table": f"{TABLE_BANK:02X}:{TABLE_ADDRESS:04X}",
        "entry_count": len(rows),
        "unique_targets": len(unique),
        "named_targets": sum(bool(row["handler_names"]) for row in rows),
        "unjoined_targets": sorted({row["target"] for row in rows
                                    if not row["handler_names"]}),
        "rows": rows,
    }


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--json", action="store_true", help="print JSON")
    args = parser.parse_args()
    data = collect()
    if args.json:
        print(json.dumps(data, indent=2))
    else:
        print(f"table {data['table']}: {data['entry_count']} types, "
              f"{data['unique_targets']} unique targets, "
              f"{data['named_targets']} named rows")
        for row in data["rows"]:
            names = ", ".join(row["handler_names"]) or "unjoined"
            print(f"  ${row['action_type']:02X} -> ${row['target']}  {names}")
        if data["unjoined_targets"]:
            print("unjoined targets: " + ", ".join(data["unjoined_targets"]))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
