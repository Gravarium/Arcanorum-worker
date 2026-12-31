#!/usr/bin/env python3
"""Compile and run the local INI-reader harness using the configured app flags."""

from __future__ import annotations

import argparse
import os
import shlex
import subprocess
from pathlib import Path


ROOT = Path(__file__).resolve().parents[3]
DEFAULT_BUILD = ROOT / "build" / "audit-linux-runtime-gl"
SOURCE = Path(__file__).with_name("lufia_ini_reader_harness.c")


def target_flags(build_dir: Path) -> list[str]:
    ninja_path = build_dir / "build.ninja"
    if not ninja_path.is_file():
        raise SystemExit(f"configured Ninja build not found: {ninja_path}")
    lines = ninja_path.read_text(encoding="utf-8").splitlines()
    start = next((i for i, line in enumerate(lines)
                  if line.startswith("build ") and "src/main.c.o:" in line), None)
    if start is None:
        raise SystemExit(f"Lufia main.c compile rule not found in {ninja_path}")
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
    args = parser.parse_args()
    build_dir = args.build_dir.resolve()
    output = build_dir / "lufia_ini_reader_harness"
    command = [os.environ.get("CC", "cc"), "-std=gnu11", "-w",
               "-ffunction-sections", "-fdata-sections",
               *target_flags(build_dir), str(SOURCE), "-Wl,--gc-sections",
               "-o", str(output)]
    subprocess.run(command, cwd=ROOT, check=True)
    subprocess.run([str(output)], cwd=ROOT, check=True)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
