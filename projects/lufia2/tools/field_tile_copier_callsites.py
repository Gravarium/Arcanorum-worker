#!/usr/bin/env python3
"""List statically assembled direct callers of the field tile copier.

The callsites come from the checked-in USA assembly listing. This does not
establish retail-ROM byte identity, runtime reachability, or indirect calls.
"""
from __future__ import annotations

import argparse
import sys
from pathlib import Path

DEFAULT_SOURCE_ROOT = Path("projects/lufia2/upstream/Lufia2SNESRecomp")


def collect(source_root: Path) -> list[int]:
    scripts = source_root / "scripts"
    sys.path.insert(0, str(scripts.resolve()))
    try:
        import program_listing
    finally:
        sys.path.pop(0)

    listing = source_root / "recomp/program/usa.asm"
    pc: int | None = None
    callsites: list[int] = []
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
        if line.upper() == "JSL $838B6A":
            callsites.append(pc)
        pc += len(code)
    return callsites


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--source-root", type=Path, default=DEFAULT_SOURCE_ROOT)
    args = parser.parse_args()
    callsites = collect(args.source_root)
    print(f"direct USA-listing calls to $83:8B6A: {len(callsites)}")
    for address in callsites:
        print(f"  ${address >> 16:02X}:{address & 0xffff:04X}")
    print("Static listing references only; retail bytes and runtime reachability are unverified.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
