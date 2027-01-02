#!/usr/bin/env python3
"""Compile the pinned runner snapshot loader into a synthetic decoder fixture."""

from __future__ import annotations

import argparse
import os
import shlex
import subprocess
from pathlib import Path


ROOT = Path(__file__).resolve().parents[3]
DEFAULT_BUILD = ROOT / "build" / "audit-linux-runtime-gl"
SOURCE = Path(__file__).with_name("snapshot_decoder_test.c")


def target_flags(build: Path, object_name: str = "src/main.c.o") -> list[str]:
    lines = (build / "build.ninja").read_text(encoding="utf-8").splitlines()
    start = next(i for i, line in enumerate(lines)
                 if line.startswith("build ") and f"{object_name}:" in line)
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
    candidates = sorted((build / "_deps").glob(
        "snesrecomp-*/runner/src/common_rtl.c"))
    if len(candidates) != 1:
        raise SystemExit(f"expected one pinned common_rtl.c, found {len(candidates)}")
    runner_src = candidates[0].parent
    output = build / "snapshot_decoder_test"
    command = [os.environ.get("CC", "cc"), "-std=gnu11", "-w",
               "-ffunction-sections", "-fdata-sections", *target_flags(build),
               f"-I{runner_src}", str(SOURCE), "-Wl,--gc-sections", "-o", str(output)]
    subprocess.run(command, cwd=ROOT, check=True)
    subprocess.run([str(output)], cwd=ROOT, check=True)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
