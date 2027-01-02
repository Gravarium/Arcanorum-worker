#!/usr/bin/env python3
"""Build and run the pinned host config round-trip test against Lufia's built parser."""

from __future__ import annotations

import os
import subprocess
from pathlib import Path


ARCHIVE = Path(__file__).resolve().parents[1]
WORKSPACE = ARCHIVE.parents[1]
DEFAULT_BUILD = WORKSPACE / "build" / "audit-linux-runtime-gl"


def exactly_one(paths: list[Path], label: str) -> Path:
    if len(paths) != 1:
        raise SystemExit(f"expected one {label}, found {len(paths)}")
    return paths[0]


def main() -> int:
    import argparse

    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--build-dir", type=Path, default=DEFAULT_BUILD)
    args = parser.parse_args()
    build = args.build_dir.resolve()
    deps = build / "_deps"
    dependency_test = exactly_one(
        list(deps.glob("snesrecomp-*/tests/host/config_roundtrip_test.c")),
        "pinned dependency config round-trip source",
    )
    dependency_root = dependency_test.parents[2]
    generated_config = build / "CMakeFiles/Lufia2Recomp.dir/generated/lufia2-config/mmx_config.c.o"
    util_source = dependency_root / "runner/src/util.c"
    sdl_include = exactly_one(list(deps.glob("SDL3-*/include")), "SDL3 include directory")
    sdl_build = deps / "sdl3-build"
    sdl_library = sdl_build / "libSDL3.so"
    for required in (generated_config, util_source, sdl_library):
        if not required.is_file():
            raise SystemExit(f"required configured build artifact is missing: {required}")

    output_dir = build / "generic-config-roundtrip"
    output_dir.mkdir(parents=True, exist_ok=True)
    compile_base = [
        os.environ.get("CC", "cc"), "-std=gnu11", "-w",
        "-DSDL_MAIN_HANDLED", "-DSNESRECOMP_SDL3=1",
        "-I", str(dependency_root / "runner/src"),
        "-I", str(dependency_root / "runner/src/desktop"),
        "-I", str(sdl_include),
        str(generated_config), str(util_source),
        f"-L{sdl_build}", f"-Wl,-rpath,{sdl_build}", "-lSDL3",
    ]
    local_test = ARCHIVE / "tools" / "generic_config_semantics_test.c"
    for name, source in (("config_roundtrip_test", dependency_test),
                         ("generic_config_semantics_test", local_test)):
        output = output_dir / name
        command = [*compile_base, str(source), "-o", str(output)]
        subprocess.run(command, cwd=output_dir, check=True)
        subprocess.run([str(output)], cwd=output_dir, check=True)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
