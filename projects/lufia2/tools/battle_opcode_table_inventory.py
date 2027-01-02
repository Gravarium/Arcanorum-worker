#!/usr/bin/env python3
"""Inventory the USA-listing battle opcode table and its pinned C routes.

This consumes only the checked-in USA assembly listing and pinned decomp C.
It does not load or verify an original ROM file.
"""

from __future__ import annotations

import argparse
from functools import cache
import json
from pathlib import Path
import re
import sys


PROJECT = Path(__file__).resolve().parents[1]
UPSTREAM = PROJECT / "upstream" / "Lufia2SNESRecomp"
LISTING = UPSTREAM / "recomp" / "program" / "usa.asm"
BATTLE_SOURCE = UPSTREAM / "lib" / "lufia2-decomp" / "src" / "battle" / "battle_script.c"
TABLE_START = 0x85B483
TABLE_COUNT = 0x5D


def listing_words() -> list[int]:
    text = LISTING.read_text(encoding="utf-8")
    try:
        block = text.split("org $85B452", 1)[1].split("\norg ", 1)[0]
    except IndexError as error:
        raise ValueError("could not find the $85:B452 listing segment") from error
    if "JMP ($B483,X)" not in block:
        raise ValueError("$85:B452 does not contain JMP ($B483,X)")
    dispatch_tail = block.split("JMP ($B483,X)", 1)[1]
    rows: list[int] = []
    collecting = False
    for line in dispatch_tail.splitlines():
        match = re.fullmatch(r"\s*db ([0-9A-Fa-f ]+)\s*", line)
        if match:
            collecting = True
            rows.extend(bytes.fromhex(match.group(1)))
        elif collecting:
            break
    if len(rows) != TABLE_COUNT * 2:
        raise ValueError(
            f"expected {TABLE_COUNT * 2} table bytes at $85:B483; found {len(rows)}"
        )
    words = [rows[index] | (rows[index + 1] << 8)
             for index in range(0, len(rows), 2)]
    return words


def source_routes() -> tuple[dict[int, str], set[str], dict[str, int | None]]:
    text = BATTLE_SOURCE.read_text(encoding="utf-8")
    enum = text.split("enum BattleOpcodeHandler {", 1)[1].split("};", 1)[0]
    handlers: dict[int, str] = {}
    for name, address in re.findall(
        r"(BATTLE_OP_[A-Z0-9_]+)\s*=\s*0x([0-9a-fA-F]+)", enum
    ):
        value = int(address, 16)
        if value in handlers:
            raise ValueError(f"duplicate handler address ${value:04X}")
        handlers[value] = name

    comments: dict[str, int | None] = {}
    for name, address, opcode in re.findall(
        r"(BATTLE_OP_[A-Z0-9_]+)\s*=\s*0x([0-9a-fA-F]+)\s*,?\s*(?:/\*\s*\$([0-9A-Fa-f]{2})\s*\*/)?",
        enum,
    ):
        comments[name] = int(opcode, 16) if opcode else None

    dispatch = text.split("switch (opcodes < 4096u ? handler : 0u)", 1)[1]
    dispatch = dispatch.split("default:", 1)[0]
    native_cases = set(re.findall(r"case\s+(BATTLE_OP_[A-Z0-9_]+)\s*:", dispatch))
    return handlers, native_cases, comments


@cache
def decode_target(address: int) -> str:
    sys.path.insert(0, str(UPSTREAM / "scripts"))
    import cfg65816  # type: ignore[import-not-found]
    import program_listing  # type: ignore[import-not-found]

    image = program_listing.assemble(LISTING.read_text(encoding="utf-8"))
    instruction = cfg65816.decode(cfg65816.LoRom(image), 0x850000 | address, 0, 0)
    if instruction is None:
        return "unmapped"
    return instruction.name


def collect() -> dict[str, object]:
    words = listing_words()
    handlers, native_cases, comments = source_routes()
    rows = []
    for opcode, target in enumerate(words):
        handler = handlers.get(target)
        if handler is not None:
            route = "C case" if handler in native_cases else "C default handoff"
            instruction = ""
        else:
            instruction = decode_target(target)
            route = "original BRK" if instruction == "BRK" else "unmatched target"
        rows.append({
            "opcode": opcode,
            "target": f"85:{target:04X}",
            "handler": handler,
            "route": route,
            "target_instruction": instruction,
            "source_opcode_comment": comments.get(handler) if handler else None,
        })

    handler_targets = {row["target"] for row in rows if row["handler"]}
    return {
        "table_start": f"85:{TABLE_START & 0xFFFF:04X}",
        "entry_count": len(rows),
        "unique_targets": len({row["target"] for row in rows}),
        "named_handler_targets": len(handler_targets),
        "c_case_entries": sum(row["route"] == "C case" for row in rows),
        "c_default_handoff_entries": sum(
            row["route"] == "C default handoff" for row in rows
        ),
        "original_brk_entries": sum(row["route"] == "original BRK" for row in rows),
        "unmatched_entries": sum(row["route"] == "unmatched target" for row in rows),
        "rows": rows,
    }


def markdown(data: dict[str, object]) -> str:
    rows = data["rows"]
    assert isinstance(rows, list)
    output = [
        f"Table `{data['table_start']}`: {data['entry_count']} opcodes, "
        f"{data['unique_targets']} unique targets; "
        f"{data['c_case_entries']} entries with C switch cases, "
        f"{data['c_default_handoff_entries']} named handler entries without a C case, "
        f"{data['original_brk_entries']} original-BRK entries, "
        f"{data['unmatched_entries']} unmatched entries.",
        "",
        "| ID | Target | Route | Handler / target opcode |",
        "| --- | --- | --- | --- |",
    ]
    for row in rows:
        handler = row["handler"] or row["target_instruction"]
        output.append(
            f"| `${row['opcode']:02X}` | `${row['target']}` | "
            f"{row['route']} | `{handler}` |"
        )
    return "\n".join(output)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--json", action="store_true", help="print JSON instead of Markdown")
    args = parser.parse_args()
    data = collect()
    print(json.dumps(data, indent=2) if args.json else markdown(data))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
