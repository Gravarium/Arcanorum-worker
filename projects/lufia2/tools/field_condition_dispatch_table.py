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
import re
import sys


PROJECT = Path(__file__).resolve().parents[1]
UPSTREAM = PROJECT / "upstream" / "Lufia2SNESRecomp"
TABLE_ADDRESS = 0xE59E
DIRECT_C_TARGETS = {0xE15A, 0xE458, 0xCD88}
HANDLER_ENUM = UPSTREAM / "lib/lufia2-decomp/src/field/event_script_internal.h"
ROUTE_TOOL_DIR = PROJECT / "tools"


def event_opcode_handlers() -> dict[int, tuple[str, str | None]]:
    source = HANDLER_ENUM.read_text(encoding="utf-8")
    try:
        block = source.split("enum EventOpcodeHandler {", 1)[1].split("};", 1)[0]
    except IndexError as error:
        raise ValueError("could not find EventOpcodeHandler enum") from error
    handlers: dict[int, tuple[str, str | None]] = {}
    for line in block.splitlines():
        match = re.match(
            r"\s*(EVENT_OP_[A-Z0-9_]+)\s*=\s*0x([0-9a-fA-F]+)\s*,?"
            r"(?:\s*/\*\s*\$([0-9a-fA-F]{2})(?:[^*]*)\*/)?",
            line,
        )
        if not match:
            continue
        name, address, opcode = match.groups()
        target = int(address, 16)
        if target in handlers:
            raise ValueError(f"duplicate EventOpcodeHandler target ${target:04X}")
        handlers[target] = (name, f"${opcode}" if opcode else None)
    return handlers


def source_route_memberships() -> dict[str, list[str]]:
    sys.path.insert(0, str(ROUTE_TOOL_DIR))
    try:
        import event_opcode_route_inventory  # type: ignore[import-not-found]

        routes = event_opcode_route_inventory.collect(UPSTREAM)
    finally:
        sys.path.remove(str(ROUTE_TOOL_DIR))
    return {name: sorted(groups)
            for name, groups in routes["memberships"].items()}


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
    handlers = event_opcode_handlers()
    memberships = source_route_memberships()
    rows = []
    for selector in range(0, 0x100, 2):
        table_offset = (selector + 0x60) & 0xFF
        offset = base + table_offset
        target = image[offset] | (image[offset + 1] << 8)
        handler, opcode = handlers.get(target, (None, None))
        rows.append({
            "selector": selector,
            "table_offset": table_offset,
            "target": f"80:{target:04X}",
            "direct_c_route": target in DIRECT_C_TARGETS,
            "event_opcode_handler": handler,
            "event_opcode": opcode,
            "source_routes": memberships.get(handler, []) if handler else [],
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
        "named_event_opcode_targets": len({
            row["target"] for row in rows if row["event_opcode_handler"]
        }),
        "unmatched_targets": sorted({
            row["target"] for row in rows
            if not row["direct_c_route"] and not row["event_opcode_handler"]
        }),
        "unrouted_event_opcode_targets": sorted({
            row["target"] for row in rows
            if row["event_opcode_handler"] and not row["source_routes"]
        }),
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
              f"{data['named_event_opcode_targets']} targets join to named "
              f"event handlers, {data['direct_c_selector_count']} to direct "
              f"C handlers, {len(data['unmatched_targets'])} unmatched; "
              f"{len(data['unrouted_event_opcode_targets'])} lack a C route.")
        for row in data["rows"]:
            handler = row["event_opcode_handler"]
            if row["direct_c_route"]:
                route = "direct C"
            elif handler:
                route = handler
            else:
                route = "unmatched handoff"
            script_opcode = row["event_opcode"]
            if script_opcode:
                route += f", script opcode {script_opcode}"
            source_routes = row["source_routes"]
            if source_routes:
                route += "; C route: " + ", ".join(source_routes)
            print(f"${row['selector']:02X} -> +${row['table_offset']:02X} "
                  f"-> ${row['target']} ({route})")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
