#!/usr/bin/env python3
"""Compile and run the isolated console-reset source harness."""

from __future__ import annotations

import os
import shlex
import subprocess
import argparse
from pathlib import Path


ROOT = Path(__file__).resolve().parents[3]
BUILD = ROOT / "build" / "audit-linux-clean-gl"
SOURCE = Path(__file__).with_name("console_reset_test.c")


def target_flags(build: Path) -> list[str]:
    lines = (build / "build.ninja").read_text(encoding="utf-8").splitlines()
    start = next(i for i, line in enumerate(lines)
                 if line.startswith("build ") and "src/main.c.o:" in line)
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
    parser.add_argument("--build-dir", type=Path, default=BUILD)
    build = parser.parse_args().build_dir.resolve()
    output = build / "console_reset_test"
    command = [os.environ.get("CC", "cc"), "-std=gnu11", "-w",
               "-ffunction-sections", "-fdata-sections", *target_flags(build),
               str(SOURCE), "-Wl,--gc-sections", "-o", str(output)]
    subprocess.run(command, cwd=ROOT, check=True)
    subprocess.run([str(output)], cwd=ROOT, check=True)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
