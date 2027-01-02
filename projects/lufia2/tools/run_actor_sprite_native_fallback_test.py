#!/usr/bin/env python3
"""Run the actual bridge and runner interpreter against the listing image."""

from __future__ import annotations

import argparse
import os
import shlex
import subprocess
from pathlib import Path

from run_snapshot_decoder_test import DEFAULT_BUILD, ROOT, target_flags


ARCHIVE = Path(__file__).resolve().parents[1]
SOURCE = Path(__file__).with_name("actor_sprite_native_fallback_test.c")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--build-dir", type=Path, default=DEFAULT_BUILD)
    build = parser.parse_args().build_dir.resolve()
    image = build / "generated/program/usa.bin"
    if not image.is_file():
        raise SystemExit(f"missing generated program image: {image}")
    object_file = build / "actor_sprite_native_fallback_test.o"
    executable = build / "actor_sprite_native_fallback_test"
    compiler = os.environ.get("CC", "cc")
    command = [compiler, "-std=gnu11", "-w", "-ffunction-sections",
               "-fdata-sections", *target_flags(build, "src/main.c.o"),
               str(SOURCE), "-c", "-o", str(object_file)]
    subprocess.run(command, cwd=ROOT, check=True)

    commands = subprocess.run(
        ["ninja", "-C", str(build), "-t", "commands", "Lufia2Recomp"],
        cwd=ROOT, text=True, capture_output=True, check=True).stdout.splitlines()
    link_candidates = [line for line in commands if "-o Lufia2Recomp" in line]
    if len(link_candidates) != 1:
        raise SystemExit(f"expected one application link line, found {len(link_candidates)}")
    link_line = link_candidates[0]
    start = link_line.find("&&")
    end = link_line.find("&&", start + 2)
    if start < 0 or end <= start:
        raise SystemExit("could not extract the existing application link command")
    link_args = shlex.split(link_line[start + 2:end].strip())
    main_object = "CMakeFiles/Lufia2Recomp.dir/src/main.c.o"
    if main_object not in link_args:
        raise SystemExit("application link command did not contain main.c.o")
    link_args.remove(main_object)
    link_args = [arg for arg in link_args
                 if not arg.startswith("-Wl,--dependency-file=")]
    output_index = link_args.index("-o")
    link_args.insert(output_index, str(object_file))
    link_args[output_index + 2] = str(executable)
    subprocess.run(link_args, cwd=build, check=True, capture_output=True, text=True)
    subprocess.run([str(executable), str(image)], cwd=ROOT, check=True)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
