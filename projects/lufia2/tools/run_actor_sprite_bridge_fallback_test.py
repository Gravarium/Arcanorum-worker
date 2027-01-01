#!/usr/bin/env python3
"""Compile the actual sprite bridge around an intercepted interpreter tail."""

from __future__ import annotations

import argparse
import os
import subprocess
from pathlib import Path

from run_snapshot_decoder_test import DEFAULT_BUILD, ROOT, target_flags


ARCHIVE = Path(__file__).resolve().parents[1]
SOURCE = Path(__file__).with_name("actor_sprite_bridge_fallback_test.c")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--build-dir", type=Path, default=DEFAULT_BUILD)
    build = parser.parse_args().build_dir.resolve()
    candidates = sorted((build / "_deps").glob(
        "snesrecomp-*/runner/src/common_rtl.c"))
    if len(candidates) != 1:
        raise SystemExit(f"expected one pinned common_rtl.c, found {len(candidates)}")
    runner_src = candidates[0].parent
    library_dir = ROOT / "build" / "lufia2-decomp"
    output = build / "actor_sprite_bridge_fallback_test"
    command = [os.environ.get("CC", "cc"), "-std=gnu11", "-w",
               "-ffunction-sections", "-fdata-sections",
               *target_flags(build, "src/decomp_bridge/actor_bridge.c.o"),
               f"-I{runner_src}", str(SOURCE),
               str(library_dir / "liblufia2_decomp.a"),
               str(library_dir / "liblufia2_resource_format.a"),
               "-Wl,--gc-sections", "-o", str(output)]
    subprocess.run(command, cwd=ROOT, check=True)
    subprocess.run([str(output)], cwd=ROOT, check=True)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
