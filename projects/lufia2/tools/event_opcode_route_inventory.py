#!/usr/bin/env python3
"""Inventory source-level routing of field event handler constants."""

from __future__ import annotations

import argparse
import re
from pathlib import Path

EVENT_NAME = re.compile(r"\bEVENT_OP_[A-Z0-9_]+\b")


def block_after(text: str, marker: str) -> str:
    start = text.find(marker)
    if start < 0:
        raise ValueError(f"missing source marker: {marker}")
    opening = text.find("{", start)
    if opening < 0:
        raise ValueError(f"missing body after source marker: {marker}")
    depth = 0
    for pos in range(opening, len(text)):
        if text[pos] == "{":
            depth += 1
        elif text[pos] == "}":
            depth -= 1
            if depth == 0:
                return text[opening + 1:pos]
    raise ValueError(f"unterminated body after source marker: {marker}")


def enum_names(text: str) -> set[str]:
    body = block_after(text, "enum EventOpcodeHandler")
    return set(re.findall(r"\b(EVENT_OP_[A-Z0-9_]+)\s*=", body))


def array_names(text: str, marker: str) -> set[str]:
    body = block_after(text, marker)
    return set(EVENT_NAME.findall(body))


def collect(source_root: Path) -> dict:
    root = source_root / "lib/lufia2-decomp/src/field"
    internal = (root / "event_script_internal.h").read_text(encoding="utf-8")
    script = (root / "field_event_script.c").read_text(encoding="utf-8")
    actors = (root / "field_event_actors.c").read_text(encoding="utf-8")
    conditions = (root / "field_event_conditions.c").read_text(encoding="utf-8")

    enum = enum_names(internal)
    groups = {
        "EventScriptOpcode": set(EVENT_NAME.findall(block_after(
            script, "static unsigned EventScriptOpcode("))),
        "Lufia2EventActorOpcode": set(EVENT_NAME.findall(block_after(
            actors, "unsigned Lufia2EventActorOpcode("))),
        "Lufia2EventConditionOpcode": set(EVENT_NAME.findall(block_after(
            conditions, "unsigned Lufia2EventConditionOpcode("))),
        "kEventCompares table": array_names(script, "kEventCompares[12] ="),
        "kEventCellOps table": array_names(conditions, "kEventCellOps[9] ="),
    }
    routed = set().union(*groups.values())
    memberships = {
        name: {label for label, names in groups.items() if name in names}
        for name in enum
    }
    return {
        "enum": enum,
        "groups": groups,
        "routed": routed & enum,
        "missing": enum - routed,
        "outside_enum": routed - enum,
        "memberships": memberships,
        "multi_route": {name: labels for name, labels in memberships.items()
                        if len(labels) > 1},
    }


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--source-root", type=Path,
        default=Path("projects/lufia2/upstream/Lufia2SNESRecomp"),
        help="root of the pinned Lufia2SNESRecomp checkout",
    )
    args = parser.parse_args()
    result = collect(args.source_root)
    groups = result["groups"]
    print(f"enum handler constants: {len(result['enum'])}")
    for label, names in groups.items():
        unknown = names - result["enum"]
        suffix = f"; outside enum: {', '.join(sorted(unknown))}" if unknown else ""
        print(f"{label}: {len(names)}{suffix}")
    print(f"unique routed constants: {len(result['routed'])} / {len(result['enum'])}")
    print(f"unrouted enum constants: {len(result['missing'])}")
    for name in sorted(result["missing"]):
        print(f"  {name}")
    return 1 if result["missing"] or result["outside_enum"] else 0


if __name__ == "__main__":
    raise SystemExit(main())
