#!/usr/bin/env python3
"""Compile and run the SPC boot-step source harness against the host flags."""

from __future__ import annotations

import argparse
import os
import shlex
import subprocess
from pathlib import Path


ROOT = Path(__file__).resolve().parents[3]
DEFAULT_BUILD = ROOT / "build" / "audit-linux-clean-gl"
SOURCE = Path(__file__).with_name("spc_boot_step_test.c")


def target_flags(build: Path) -> list[str]:
    lines = (build / "build.ninja").read_text(encoding="utf-8").splitlines()
    start = next(i for i, line in enumerate(lines)
                 if line.startswith("build ") and "src/lufia2_spc_boot.c.o:" in line)
    result: list[str] = []
    for line in lines[start + 1:]:
        if line.startswith("build "):
            break
        for key in ("DEFINES", "INCLUDES"):
            prefix = f"  {key} = "
            if line.startswith(prefix):
                result.extend(shlex.split(line[len(prefix):]))
    return result


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--build-dir", type=Path, default=DEFAULT_BUILD)
    build = parser.parse_args().build_dir.resolve()
    output = build / "spc_boot_step_test"
    command = [os.environ.get("CC", "cc"), "-std=gnu11", "-Wall", "-Wextra",
               "-Wpedantic", "-Werror", "-ffunction-sections", "-fdata-sections",
               *target_flags(build), str(SOURCE), "-Wl,--gc-sections", "-o", str(output)]
    subprocess.run(command, cwd=ROOT, check=True)
    subprocess.run([str(output)], cwd=ROOT, check=True)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
