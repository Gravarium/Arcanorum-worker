#!/usr/bin/env python3
"""Map direct USA-listing calls to the field event-list entry point.

This inventories textual JSL $80E722 instructions in the pinned assembly
listing. It does not establish retail-ROM byte identity or runtime reachability.
"""
from __future__ import annotations

import argparse
import json
from pathlib import Path
import sys


DEFAULT_SOURCE_ROOT = Path("projects/lufia2/upstream/Lufia2SNESRecomp")
TARGET = "JSL $80E722"


def collect(source_root: Path) -> list[dict[str, int]]:
    scripts = source_root / "scripts"
    sys.path.insert(0, str(scripts.resolve()))
    try:
        import program_listing  # type: ignore[import-not-found]
    finally:
        sys.path.pop(0)

    listing = source_root / "recomp/program/usa.asm"
    pc: int | None = None
    callsites: list[dict[str, int]] = []
    for line_number, raw in enumerate(listing.read_text(encoding="utf-8").splitlines(), 1):
        line = raw.partition(";")[0].strip()
        if not line:
            continue
        directive, _, operand = line.partition(" ")
        if directive == "size":
            continue
        if directive == "org":
            pc = int(operand[1:], 16)
            continue
        if pc is None:
            continue
        try:
            if directive == "db":
                code = bytes.fromhex(operand)
            else:
                code = program_listing.instruction(pc, line)
        except (KeyError, TypeError, ValueError) as error:
            raise ValueError(f"{listing}:{line_number}: {line}: {error}") from error
        if line.upper() == TARGET:
            callsites.append({"line": line_number, "address": pc})
        pc += len(code)
    return callsites


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--source-root", type=Path, default=DEFAULT_SOURCE_ROOT)
    parser.add_argument("--json", action="store_true", help="print JSON")
    args = parser.parse_args()
    callsites = collect(args.source_root)
    if args.json:
        print(json.dumps(callsites, indent=2))
    else:
        print(f"direct USA-listing calls to $80:E722: {len(callsites)}")
        for row in callsites:
            address = row["address"]
            print(f"  line {row['line']:>6}: ${address >> 16:02X}:{address & 0xFFFF:04X}")
        print("Static listing references only; ROM identity and runtime reachability are unverified.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
