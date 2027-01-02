#!/usr/bin/env python3
"""Probe the generated listing's startup-to-actor-scene direct-page path.

The upstream CFG analyzer seeds every function root with caller-inherited DP.
This utility adds an optional seed to an in-memory copy of that analyzer, then
checks the startup continuation and actor-scene roots independently. It never
edits the pinned upstream checkout or reads an original ROM.
"""

from __future__ import annotations

import importlib.util
import tomllib
import sys
import types
from pathlib import Path


PROJECT = Path(__file__).resolve().parents[1]
UPSTREAM = PROJECT / "upstream" / "Lufia2SNESRecomp"
SCRIPTS = UPSTREAM / "scripts"


def load_seedable_cfg():
    source = (SCRIPTS / "cfg65816.py").read_text(encoding="utf-8")
    replacements = (
        (
            "def analyze(self, address: int, m: Optional[int], x: Optional[int]) -> Summary:",
            "def analyze(self, address: int, m: Optional[int], x: Optional[int], entry_dp=ENTRY) -> Summary:",
        ),
        ("key = (address, m, x)", "key = (address, m, x, entry_dp)"),
        ("summary = self._walk(address, m, x)", "summary = self._walk(address, m, x, entry_dp)"),
        (
            "def _walk(self, entry: int, m: Optional[int], x: Optional[int]) -> Summary:",
            "def _walk(self, entry: int, m: Optional[int], x: Optional[int], entry_dp=ENTRY) -> Summary:",
        ),
        ("start = State(m, x, 0, ENTRY, ENTRY)", "start = State(m, x, 0, ENTRY, entry_dp)"),
    )
    for old, new in replacements:
        if source.count(old) != 1:
            raise RuntimeError(f"CFG adaptation anchor is missing or ambiguous: {old}")
        source = source.replace(old, new, 1)

    module = types.ModuleType("cfg65816_seeded")
    sys.modules[module.__name__] = module
    sys.modules["cfg65816"] = module
    exec(compile(source, str(SCRIPTS / "cfg65816.py"), "exec"), module.__dict__)
    return module


def load_program_listing():
    spec = importlib.util.spec_from_file_location(
        "program_listing", SCRIPTS / "program_listing.py"
    )
    if spec is None or spec.loader is None:
        raise RuntimeError("could not load upstream program_listing.py")
    module = importlib.util.module_from_spec(spec)
    sys.modules[spec.name] = module
    spec.loader.exec_module(module)
    return module


def main() -> int:
    cfg = load_seedable_cfg()
    listing = load_program_listing()
    image = listing.assemble(
        (UPSTREAM / "recomp" / "program" / "usa.asm").read_text(encoding="utf-8")
    )
    analyzer = cfg.Analyzer(cfg.LoRom(image), state_limit=50_000)

    startup = analyzer.analyze(0x808035, 1, 1, entry_dp=0)
    handoff_calls = [
        call
        for summary in analyzer.summaries.values()
        for call in summary.calls
        if call.target == 0x83A82E
    ]
    if not handoff_calls:
        print("startup continuation: no static call to $83:A82E found")
        return 1
    for call in handoff_calls:
        print(
            f"startup -> $83:A82E: site=${call.site:06X} "
            f"kind={call.kind} DP={call.dp} M={call.m} X={call.x}"
        )

    scene = analyzer.analyze(0x83A82E, 1, 0, entry_dp=0)
    loader_calls = [call for call in scene.calls if call.target == 0x83D416]
    print(
        f"actor-scene root: states={scene.states} stops={len(scene.stops)} "
        f"truncated={scene.truncated} outcomes={len(scene.outcomes)}"
    )
    print(
        "$83:D416 call-site DP values: "
        + ", ".join(str(call.dp) for call in loader_calls)
    )
    if not loader_calls or any(call.dp != 0 for call in loader_calls):
        print("actor-scene D=0 path is not closed")
        return 1
    if scene.stops or scene.truncated:
        print("actor-scene analysis has unresolved stops; see below")
        for pc, reason in scene.stops:
            print(f"  ${pc:06X}: {reason}")
        return 1
    print("generated-listing result: all analyzed actor-scene loader calls use D=0")
    print("limit: generated code listing only; not retail-ROM or runtime evidence")

    other_roots = (
        (0x80A74D, 1, 0),
        (0x83C947, 1, 0),
        (0x848204, 1, 0),
        (0x8EBB2E, 1, 1),
    )
    all_ok = True
    for address, m, x in other_roots:
        local = cfg.Analyzer(cfg.LoRom(image), state_limit=50_000)
        root = local.analyze(address, m, x, entry_dp=0)
        calls = [
            call
            for summary in local.summaries.values()
            for call in summary.calls
            if call.target == 0x83D416
        ]
        sites: dict[int, set[object]] = {}
        for call in calls:
            sites.setdefault(call.site, set()).add(call.dp)
        clean = bool(sites) and all(dp_values == {0} for dp_values in sites.values())
        clean = clean and not root.stops and not root.truncated
        all_ok = all_ok and clean
        formatted = ", ".join(
            f"${site:06X}:DP={sorted(map(str, dp_values))}"
            for site, dp_values in sorted(sites.items())
        )
        print(
            f"seeded caller root ${address:06X}: states={root.states} "
            f"stops={len(root.stops)} truncated={root.truncated} calls=[{formatted}]"
        )
    print("other seeded caller roots: " + ("all analyzed loader calls use D=0" if all_ok else "open paths found"))
    if not all_ok:
        return 1

    metadata = tomllib.loads(
        (UPSTREAM / "lib" / "lufia2-decomp" / "metadata" / "functions.toml").read_text(
            encoding="utf-8"
        )
    )["function"]
    census = cfg.Analyzer(cfg.LoRom(image), state_limit=5_000)
    roots = outcomes = no_return = truncated = changed_dp = 0
    for function in metadata:
        entry = function.get("entry_mx")
        if not entry or len(entry) != 4:
            continue
        address = int(function["address"].replace(":", ""), 16)
        root = census.analyze(address, int(entry[1]), int(entry[3]), entry_dp=0)
        roots += 1
        outcomes += len(root.outcomes)
        no_return += not bool(root.outcomes)
        truncated += root.truncated
        changed_dp += any(outcome.dp != 0 for outcome in root.outcomes)
    print(
        f"all metadata roots seeded D=0: roots={roots} return_outcomes={outcomes} "
        f"nonzero-D outcomes={changed_dp} no-return-roots={no_return} "
        f"truncated-roots={truncated}"
    )
    print("limit: no-return/tail-handoff paths are not a D-preservation proof")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
