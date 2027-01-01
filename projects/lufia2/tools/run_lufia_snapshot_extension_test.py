#!/usr/bin/env python3
"""Compile the actual Lufia top-level snapshot callbacks with service fixtures."""

from __future__ import annotations

import argparse
import os
import subprocess
from pathlib import Path

from run_snapshot_decoder_test import DEFAULT_BUILD, ROOT, target_flags


ARCHIVE = Path(__file__).resolve().parents[1]
SOURCE = Path(__file__).with_name("lufia_snapshot_extension_test.c")
RUNTIME = ARCHIVE / "upstream/Lufia2SNESRecomp/src/lufia2_runtime.c"
MSU_DRIVER = ARCHIVE / "upstream/Lufia2SNESRecomp/src/lufia2_msu_driver.c"
SPC_NATIVE = ARCHIVE / "upstream/Lufia2SNESRecomp/src/lufia2_spc_native.c"
APU_CLOCK_STATE = ARCHIVE / "upstream/Lufia2SNESRecomp/src/lufia2_apu_clock_state.c"


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--build-dir", type=Path, default=DEFAULT_BUILD)
    build = parser.parse_args().build_dir.resolve()
    candidates = sorted((build / "_deps").glob(
        "snesrecomp-*/runner/src/common_rtl.c"))
    if len(candidates) != 1:
        raise SystemExit(f"expected one pinned common_rtl.c, found {len(candidates)}")
    runner_src = candidates[0].parent
    runner_rtl = runner_src / "common_rtl.c"
    output = build / "lufia_snapshot_extension_test"
    command = [os.environ.get("CC", "cc"), "-std=gnu11", "-w",
               "-ffunction-sections", "-fdata-sections",
               *target_flags(build, "src/lufia2_runtime.c.o"),
               f"-I{runner_src}", str(SOURCE), str(RUNTIME), str(MSU_DRIVER),
               str(SPC_NATIVE), str(APU_CLOCK_STATE), str(runner_rtl),
               "-Wl,--gc-sections", "-o", str(output)]
    subprocess.run(command, cwd=ROOT, check=True)
    subprocess.run([str(output)], cwd=ROOT, check=True)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
