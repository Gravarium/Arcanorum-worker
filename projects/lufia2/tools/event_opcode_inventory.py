#!/usr/bin/env python3
"""Inventory event opcode byte labels documented in the pinned decomp source.

This reads comments in EventOpcodeHandler, not the ROM's $80:E5A4 table. It
counts only byte IDs explicitly documented there and keeps handler constants
without byte annotations separate. It cannot prove the table's full 256-entry
mapping, authored script reachability, or runtime behavior.
"""
from __future__ import annotations

import argparse
import re
from collections import defaultdict
from pathlib import Path

ENTRY = re.compile(r"^\s*(EVENT_OP_[A-Z0-9_]+)\s*=\s*(0x[0-9A-Fa-f]+)(.*)$")
ID_TOKEN = re.compile(r"\$([0-9A-Fa-f]{2})(?:\s*-\s*\$([0-9A-Fa-f]{2}))?")


def inventory(header: Path):
    text = header.read_text(encoding="utf-8")
    start = text.index("enum EventOpcodeHandler")
    body = text[start:].split("\n};", 1)[0]
    handlers = []
    ids_to_names = defaultdict(list)
    names_to_ids = defaultdict(list)
    for line in body.splitlines():
        match = ENTRY.match(line)
        if not match:
            continue
        name, target, tail = match.groups()
        handlers.append((name, int(target, 16)))
        comment_match = re.search(r"/\*(.*?)\*/", tail)
        if not comment_match:
            continue
        for first, last in ID_TOKEN.findall(comment_match.group(1)):
            lo = int(first, 16)
            hi = int(last, 16) if last else lo
            if hi < lo:
                raise ValueError(f"reversed opcode range in {name}")
            for opcode in range(lo, hi + 1):
                ids_to_names[opcode].append(name)
                names_to_ids[name].append(opcode)
    return handlers, ids_to_names, names_to_ids


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument(
        "--source-root",
        type=Path,
        default=Path("projects/lufia2/upstream/Lufia2SNESRecomp"),
        help="root of the pinned upstream checkout",
    )
    args = parser.parse_args()
    header = args.source_root / "lib/lufia2-decomp/src/field/event_script_internal.h"
    handlers, ids_to_names, names_to_ids = inventory(header)
    annotated = {name for name, ids in names_to_ids.items() if ids}
    unannotated = [name for name, _ in handlers if name not in annotated]
    aliases = [(name, ids) for name, ids in names_to_ids.items() if len(ids) > 1]
    duplicate_ids = [(opcode, names) for opcode, names in ids_to_names.items()
                     if len(names) > 1]
    print(f"handler constants: {len(handlers)}")
    print(f"handler constants with byte-ID comments: {len(annotated)}")
    print(f"handler constants without byte-ID comments: {len(unannotated)}")
    print(f"distinct byte IDs explicitly listed or ranged: {len(ids_to_names)}")
    print(f"byte IDs shared by multiple constants: {len(duplicate_ids)}")
    print("multiple byte IDs sharing one handler:")
    for name, ids in aliases:
        print(f"  {name}: " + " ".join(f"{opcode:02X}" for opcode in ids))
    print("handler constants without byte-ID comments:")
    for name in unannotated:
        print(f"  {name}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
