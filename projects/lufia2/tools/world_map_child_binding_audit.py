#!/usr/bin/env python3
"""Check direct world-map child targets against the pinned decomp bindings."""

from __future__ import annotations

import re
import sys
import tomllib
from pathlib import Path


PROJECT = Path(__file__).resolve().parents[1]
UPSTREAM = PROJECT / "upstream" / "Lufia2SNESRecomp"


def function_region(source: str, start: str, end: str) -> str:
    start_at = source.index(start)
    end_at = source.index(end, start_at)
    return source[start_at:end_at]


def bound_targets(source: str, pattern: re.Pattern[str]) -> list[tuple[str, str]]:
    return pattern.findall(source)


def direct_page_inventory() -> tuple[list[str], list[str]]:
    assignments: list[str] = []
    tcd_operations: list[str] = []
    for path in (UPSTREAM / "lib/lufia2-decomp/src").rglob("*"):
        if path.suffix not in {".c", ".h"}:
            continue
        for line_number, line in enumerate(path.read_text().splitlines(), start=1):
            relative = path.relative_to(UPSTREAM).as_posix()
            if re.search(r"\bcpu->direct_page\s*=(?!=)", line):
                assignments.append(f"{relative}:{line_number}")
            if re.search(r"\b(?:TCD|OpTcd|TransferAToDirect)\b", line):
                tcd_operations.append(f"{relative}:{line_number}")
    return assignments, tcd_operations


def main() -> int:
    bindings = tomllib.loads(
        (UPSTREAM / "recomp" / "decomp_bindings.toml").read_text()
    )["binding"]
    functions = tomllib.loads(
        (UPSTREAM / "lib/lufia2-decomp/metadata/functions.toml").read_text()
    )["function"]
    bridge_by_address = {
        entry["address"].replace(":", "").lower(): entry["bridge"]
        for entry in bindings
    }
    function_by_address = {
        entry["address"].replace(":", "").lower(): entry
        for entry in functions
    }

    world = (UPSTREAM / "lib/lufia2-decomp/src/world/world_scene.c").read_text()
    run = function_region(
        world,
        "Lufia2ExecutionResult Lufia2WorldMapRunSession(",
        "Lufia2ExecutionResult Lufia2WorldMapRunFixedStartSession(",
    )
    prepare = function_region(
        world,
        "static Lufia2ExecutionResult PrepareWorldMapFrames(",
        "Lufia2ExecutionResult Lufia2WorldMapRunSession(",
    )
    frames = function_region(
        world,
        "static Lufia2ExecutionResult RunWorldMapFrames(",
        "Lufia2ExecutionResult Lufia2WorldMapContinueSession(",
    )
    child_calls = re.compile(
        r"(?:SceneChild|CallChildWithFrame)\(\s*memory,\s*cpu,\s*child,\s*context,\s*"
        r"(0x[0-9a-f]{6}u),\s*(0x[0-9a-f]{6}u)",
        re.IGNORECASE,
    )
    world_pairs = bound_targets(run + prepare + frames, child_calls)

    alternate = (
        UPSTREAM / "lib/lufia2-decomp/src/world/world_alternate_scene.c"
    ).read_text()
    alternate_pairs = re.findall(
        r"ALTERNATE_CALL\((0x[0-9a-f]{6}u),\s*(0x[0-9a-f]{6}u)\)",
        alternate,
        re.IGNORECASE,
    )

    failed = False
    for label, pairs in (("world session/frame", world_pairs),
                         ("alternate scene", alternate_pairs)):
        targets = sorted({target[2:8].lower() for _, target in pairs})
        missing = [target for target in targets if target not in bridge_by_address]
        unverified = [
            target
            for target in targets
            if target not in function_by_address
            or function_by_address[target].get("status") != "verified"
        ]
        wrong_width = [
            (target, function_by_address[target].get("entry_mx", "missing"))
            for target in targets
            if target in function_by_address
            and function_by_address[target].get("entry_mx") != "M1X0"
        ]
        exit_contracts = sorted({
            function_by_address[target].get("exit_mx", "missing")
            for target in targets if target in function_by_address
        })
        print(
            f"{label}: {len(pairs)} literal call sites, {len(targets)} unique targets, "
            f"{len(targets) - len(unverified)} verified source functions, "
            f"{len(targets) - len(wrong_width)} M1X0 entry contracts, "
            f"exit metadata {','.join(exit_contracts)}"
        )
        for address in targets:
            key = address[:2] + ":" + address[2:]
            bridge = bridge_by_address.get(address, "MISSING BINDING")
            function = function_by_address.get(address)
            source = (
                f"{function.get('name')} ({function.get('status')})"
                if function
                else "MISSING FUNCTION METADATA"
            )
            widths = (
                f"M/X {function.get('entry_mx')}->{function.get('exit_mx')}"
                if function
                else "M/X metadata missing"
            )
            print(f"  ${key} {bridge}; {source}; {widths}")
        if missing:
            failed = True
            print("  missing binding targets: " + ", ".join(missing), file=sys.stderr)
        if unverified:
            failed = True
            print("  missing or unverified function metadata: " + ", ".join(unverified),
                  file=sys.stderr)
        if wrong_width:
            failed = True
            details = ", ".join(f"{address} ({entry})" for address, entry in wrong_width)
            print("unexpected M/X entry contracts: " + details, file=sys.stderr)
    assignments, tcd_operations = direct_page_inventory()
    print(f"direct-page assignments in library source: {len(assignments)}")
    for assignment in assignments:
        print(f"  {assignment}")
    print(f"TCD operation tokens in library source: {len(tcd_operations)}")
    for operation in tcd_operations:
        print(f"  {operation}")
    return 1 if failed else 0


if __name__ == "__main__":
    raise SystemExit(main())
