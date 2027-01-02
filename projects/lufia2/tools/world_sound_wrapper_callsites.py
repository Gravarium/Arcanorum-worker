#!/usr/bin/env python3
"""Inventory direct world-scene calls to the Lufia II sound wrapper."""

from __future__ import annotations

import argparse
import json
import re
from pathlib import Path


TARGET = "0x86d378u"
CALL_NAME = re.compile(r"\b(?:CallTimedSceneChild|CallMotionChild|CallWindowFrameChild|SceneChild|GroupSceneWindowChild)\s*\(")
CALL_SITE = re.compile(r"(0x[0-9a-fA-F]+u)\s*,\s*0x86d378u")
LOAD_A = re.compile(r"OpLoadA\s*\(\s*cpu\s*,\s*([^)]*?)\s*\)\s*;")
CONSTANT = re.compile(r"\b([A-Z][A-Z0-9_]*)\s*=\s*(0x[0-9a-fA-F]+)u?\b")


def collect(source_root: Path) -> list[dict[str, str | int]]:
    world = source_root / "lib/lufia2-decomp/src/world"
    rows: list[dict[str, str | int]] = []
    for path in sorted(world.glob("*.c")):
        text = path.read_text(encoding="utf-8")
        constants = {name: int(value, 16) for name, value in CONSTANT.findall(text)}
        lines = text.splitlines()
        for index, line in enumerate(lines):
            if TARGET not in line or not CALL_NAME.search(line):
                continue
            site_match = CALL_SITE.search(line)
            if not site_match:
                continue
            operand = None
            source_line = None
            for prior in range(index - 1, max(-1, index - 8), -1):
                loaded = LOAD_A.search(lines[prior])
                if loaded:
                    operand = loaded.group(1).strip()
                    source_line = prior + 1
                    break
            if operand is None:
                value = -1
                operand = "unresolved"
            else:
                value = constants.get(
                    operand,
                    int(operand.removesuffix("u"), 0)
                    if operand.lower().startswith("0x") else -1,
                )
            rows.append({
                "file": path.name,
                "callsite": int(site_match.group(1)[:-1], 16),
                "a_operand": operand,
                "a_value": value,
                "load_line": source_line if source_line is not None else -1,
            })
    return rows


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--source-root", type=Path,
        default=Path("projects/lufia2/upstream/Lufia2SNESRecomp"),
        help="root of the pinned Lufia2SNESRecomp checkout",
    )
    args = parser.parse_args()
    print(json.dumps(collect(args.source_root), indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
