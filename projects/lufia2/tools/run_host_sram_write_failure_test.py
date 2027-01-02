#!/usr/bin/env python3
"""Compile selected actual pinned SRAM functions and run the host failure case."""

from __future__ import annotations

import argparse
import subprocess
import tempfile
from pathlib import Path


ROOT = Path(__file__).resolve().parents[3]
DEFAULT_BUILD = ROOT / "build" / "audit-linux-runtime-gl"
TEST = Path(__file__).with_name("host_sram_write_failure_test.c")
FUNCTIONS = (
    "void RtlSetSaveRoot(",
    "void RtlEnsureSaveDir(",
    "void RtlSramFilePath(",
    "void RtlWriteSram(",
)


def extract_functions(source: str) -> str:
    parts: list[str] = []
    for name in FUNCTIONS:
        start = source.index(name)
        opening = source.index("{", start)
        closing = source.index("\n}", opening) + 2
        parts.append(source[start:closing])
    return "\n\n".join(parts)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--build-dir", type=Path, default=DEFAULT_BUILD)
    parser.add_argument("--cc", default="cc")
    args = parser.parse_args()
    dependency_sources = sorted(
        (args.build_dir.resolve() / "_deps").glob(
            "snesrecomp-*/runner/src/common_rtl.c"))
    if len(dependency_sources) != 1:
        parser.error(
            "expected one configured pinned snesrecomp dependency source; "
            f"found {len(dependency_sources)} under {args.build_dir}/_deps")
    dependency_root = dependency_sources[0].parents[2]
    source = dependency_sources[0].read_text(encoding="utf-8")
    prefix = (
        '#include "common_rtl.h"\n'
        '#include <sys/stat.h>\n'
        '#include <unistd.h>\n'
        'uint8 *g_sram; int g_sram_size;\n'
        'static char s_save_root[96] = "saves";\n'
    )
    with tempfile.TemporaryDirectory(prefix="host-sram-write-test-") as temp_name:
        temp = Path(temp_name)
        extracted = temp / "sram_functions.c"
        executable = temp / "host_sram_write_failure_test"
        extracted.write_text(prefix + extract_functions(source), encoding="utf-8")
        subprocess.run([
            args.cc, "-std=c11", "-D_POSIX_C_SOURCE=200809L",
            "-Wall", "-Wextra", "-Wpedantic", "-Werror",
            "-I", str(dependency_root / "runner/src"),
            str(TEST), str(extracted), "-o", str(executable),
        ], check=True, cwd=ROOT)
        subprocess.run([str(executable)], check=True, cwd=temp)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
