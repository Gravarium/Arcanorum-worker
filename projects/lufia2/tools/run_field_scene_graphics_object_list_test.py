#!/usr/bin/env python3
"""Compile and run the scene object-list path against the pinned source."""

from __future__ import annotations

import os
import subprocess
from pathlib import Path


ROOT = Path(__file__).resolve().parents[3]
ARCHIVE = Path(__file__).resolve().parents[1]
UPSTREAM = ARCHIVE / "upstream/Lufia2SNESRecomp/lib/lufia2-decomp"
SOURCE = Path(__file__).with_name("field_scene_graphics_object_list_test.c")
BUILD = ROOT / "build/lufia2-synthetic-harnesses"


def main() -> int:
    BUILD.mkdir(parents=True, exist_ok=True)
    output = BUILD / "field_scene_graphics_object_list_test"
    command = [
        os.environ.get("CC", "cc"), "-std=c11", "-Wall", "-Wextra",
        "-Wpedantic", "-Werror", "-ffunction-sections", "-fdata-sections",
        f"-I{UPSTREAM / 'include'}", f"-I{UPSTREAM / 'src'}", str(SOURCE),
        str(ROOT / "build/lufia2-decomp/liblufia2_decomp.a"),
        str(ROOT / "build/lufia2-decomp/liblufia2_resource_format.a"),
        "-Wl,--gc-sections", "-o", str(output),
    ]
    subprocess.run(command, cwd=ROOT, check=True)
    subprocess.run([str(output)], cwd=ROOT, check=True)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
