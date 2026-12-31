#!/usr/bin/env python3
"""Compile and run focused checks for the pinned launcher INI writer."""

from __future__ import annotations

import argparse
import os
import subprocess
from pathlib import Path


ROOT = Path(__file__).resolve().parents[3]
DEFAULT_BUILD = ROOT / "build" / "audit-linux-runtime-gl"
SOURCE = Path(__file__).with_name("lufia_ini_writer_harness.c")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--build-dir", type=Path, default=DEFAULT_BUILD)
    args = parser.parse_args()
    build_dir = args.build_dir.resolve()
    candidates = sorted((build_dir / "_deps").glob(
        "recomp-ui-*/src/common/launcher_ini.inc"))
    if len(candidates) != 1:
        raise SystemExit(
            "expected one pinned recomp-ui launcher_ini.inc under "
            f"{build_dir / '_deps'}, found {len(candidates)}")
    include_dir = candidates[0].parent
    output = build_dir / "lufia_ini_writer_harness"
    command = [os.environ.get("CC", "cc"), "-std=gnu11", "-Wall", "-Wextra",
               "-Werror", f"-I{include_dir}", str(SOURCE), "-o", str(output)]
    subprocess.run(command, cwd=ROOT, check=True)
    subprocess.run([str(output)], cwd=ROOT, check=True)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
