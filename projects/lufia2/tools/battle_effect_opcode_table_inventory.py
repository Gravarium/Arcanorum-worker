#!/usr/bin/env python3
"""Inventory the USA-listing battle-effect opcode table and function joins."""

from __future__ import annotations

import argparse
import json
from pathlib import Path
import sys
import tomllib


TABLE_BANK = 0x81
TABLE_ADDRESS = 0x8C5C
TABLE_COUNT = 0x100
DEFAULT_HANDLER = 0x8C5A


def lorom_offset(bank: int, address: int) -> int:
    if not 0 <= bank <= 0xFF or not 0x8000 <= address <= 0xFFFF:
        raise ValueError(f"unsupported LoROM address ${bank:02X}:{address:04X}")
    return (bank & 0x7F) * 0x8000 + (address & 0x7FFF)


def extract_words(image: bytes, bank: int = TABLE_BANK,
                  address: int = TABLE_ADDRESS,
                  count: int = TABLE_COUNT) -> list[int]:
    start = lorom_offset(bank, address)
    end = start + count * 2
    if end > len(image):
        raise ValueError(f"table range {start:#x}..{end:#x} is outside image")
    return [image[pos] | (image[pos + 1] << 8)
            for pos in range(start, end, 2)]


def assemble_listing(source_root: Path) -> bytes:
    scripts = source_root / "scripts"
    listing = source_root / "recomp/program/usa.asm"
    text = listing.read_text(encoding="utf-8")
    if text.count("JSR ($8C5C,X)") != 2:
        raise ValueError("expected script and actor dispatches through $81:8C5C")
    sys.path.insert(0, str(scripts))
    try:
        import program_listing  # type: ignore[import-not-found]
        return program_listing.assemble(text)
    finally:
        sys.path.remove(str(scripts))


def function_names(source_root: Path) -> dict[int, list[str]]:
    path = source_root / "lib/lufia2-decomp/metadata/functions.toml"
    metadata = tomllib.loads(path.read_text(encoding="utf-8"))
    names: dict[int, list[str]] = {}
    for function in metadata["function"]:
        address = function["address"]
        if not address.startswith("81:"):
            continue
        target = int(address.split(":", 1)[1], 16)
        names.setdefault(target, []).append(function["name"])
    return names


def collect(source_root: Path) -> dict:
    image = assemble_listing(source_root)
    words = extract_words(image)
    fallback_offset = lorom_offset(TABLE_BANK, DEFAULT_HANDLER)
    fallback_bytes = image[fallback_offset:fallback_offset + 2]
    names = function_names(source_root)
    rows = []
    for opcode, target in enumerate(words):
        rows.append({
            "opcode": opcode,
            "target": f"{TABLE_BANK:02X}:{target:04X}",
            "function_names": names.get(target, []),
            "default_handler": target == DEFAULT_HANDLER,
        })
    unique = set(words)
    unjoined = sorted(target for target in unique
                      if target != DEFAULT_HANDLER and target not in names)
    return {
        "table": f"{TABLE_BANK:02X}:{TABLE_ADDRESS:04X}",
        "entry_count": len(rows),
        "unique_targets": len(unique),
        "default_handler": f"{TABLE_BANK:02X}:{DEFAULT_HANDLER:04X}",
        "default_handler_bytes": fallback_bytes.hex(" ").upper(),
        "default_entry_count": sum(target == DEFAULT_HANDLER for target in words),
        "named_unique_targets": sum(target in names for target in unique),
        "unjoined_targets": [f"{TABLE_BANK:02X}:{target:04X}" for target in unjoined],
        "rows": rows,
    }


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--source-root", type=Path,
        default=Path("projects/lufia2/upstream/Lufia2SNESRecomp"),
        help="root of the pinned Lufia2SNESRecomp checkout",
    )
    parser.add_argument("--json", action="store_true", help="print all rows as JSON")
    args = parser.parse_args()
    data = collect(args.source_root)
    if args.json:
        print(json.dumps(data, indent=2))
    else:
        print(f"table {data['table']}: {data['entry_count']} entries, "
              f"{data['unique_targets']} unique targets, "
              f"{data['default_entry_count']} fallback-loop entries, "
              f"{data['named_unique_targets']} unique metadata joins")
        for row in data["rows"]:
            if row["opcode"] == 0x70:
                names = ", ".join(row["function_names"]) or "unjoined target"
                print(f"  ${row['opcode']:02X} -> ${row['target']}  {names}")
        if data["unjoined_targets"]:
            print("unjoined targets: " + ", ".join(data["unjoined_targets"]))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
