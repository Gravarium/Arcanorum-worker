#!/usr/bin/env python3
"""Compile the pinned runner loader with the real SNES serializer/core pieces."""

from __future__ import annotations

import argparse
import os
import subprocess
from pathlib import Path

from run_snapshot_decoder_test import DEFAULT_BUILD, ROOT, target_flags


SOURCE = Path(__file__).with_name("snapshot_production_serializer_test.c")
CORE_SOURCES = (
    "snes/snes.c",
    "snes/cpu.c",
    "snes/apu.c",
    "snes/dsp.c",
    "snes/spc.c",
    "snes/dma.c",
    "snes/ppu.c",
    "snes/cart.c",
    "snes/joypad.c",
)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--build-dir", type=Path, default=DEFAULT_BUILD)
    build = parser.parse_args().build_dir.resolve()
    candidates = sorted((build / "_deps").glob(
        "snesrecomp-*/runner/src/common_rtl.c"))
    if len(candidates) != 1:
        raise SystemExit(f"expected one pinned common_rtl.c, found {len(candidates)}")
    runner_src = candidates[0].parent
    core_paths = [runner_src / name for name in CORE_SOURCES]
    missing = [path for path in core_paths if not path.is_file()]
    if missing:
        raise SystemExit("missing pinned SNES core source(s): " +
                         ", ".join(str(path) for path in missing))
    output = build / "snapshot_production_serializer_test"
    command = [os.environ.get("CC", "cc"), "-std=gnu11", "-w",
               "-ffunction-sections", "-fdata-sections", *target_flags(build),
               f"-I{runner_src}", str(SOURCE),
               *(str(path) for path in core_paths), "-Wl,--gc-sections",
               "-o", str(output)]
    subprocess.run(command, cwd=ROOT, check=True)
    subprocess.run([str(output)], cwd=ROOT, check=True)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
