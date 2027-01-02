#!/usr/bin/env python3
"""Compile and run the source-including PPU raster-history harness."""

from __future__ import annotations

import os
import subprocess
from pathlib import Path


ARCHIVE = Path(__file__).resolve().parents[1]
ROOT = ARCHIVE.parents[1]
BUILD = ROOT / "build" / "audit-linux-runtime-gl"
SOURCE = Path(__file__).with_name("ppu_raster_history_harness.c")


def main() -> int:
    runner_headers = sorted((BUILD / "_deps").glob(
        "snesrecomp-*/runner/src/snes/ppu.h"))
    if len(runner_headers) != 1:
        raise SystemExit(
            "expected one pinned runner PPU header under "
            f"{BUILD / '_deps'}, found {len(runner_headers)}")
    runner_src = runner_headers[0].parents[1]
    project = ARCHIVE / "upstream" / "Lufia2SNESRecomp"
    output = BUILD / "ppu_raster_history_harness"
    command = [
        os.environ.get("CC", "cc"), "-std=gnu11", "-Wall", "-Wextra",
        "-Werror", "-ffunction-sections", "-fdata-sections",
        f"-I{project / 'src'}", f"-I{project / 'recomp'}",
        f"-I{project / 'lib/lufia2-decomp/include'}",
        f"-I{project / 'lib/snesrecomp-platform/include'}",
        f"-I{runner_src}", str(SOURCE), "-Wl,--gc-sections", "-o", str(output),
    ]
    subprocess.run(command, cwd=ROOT, check=True)
    subprocess.run([str(output)], cwd=ROOT, check=True)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
