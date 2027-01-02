#!/usr/bin/env python3
"""Compile and run the archived synthetic C harnesses against lufia2_decomp."""

from __future__ import annotations

import argparse
import shlex
import subprocess
import sys
from pathlib import Path


def run(command: list[str], cwd: Path) -> subprocess.CompletedProcess[str]:
    return subprocess.run(command, cwd=cwd, text=True, capture_output=True)


def main() -> int:
    archive = Path(__file__).resolve().parents[1]
    repo = archive.parents[1]
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cc", default="cc", help="C compiler executable")
    parser.add_argument(
        "--library-dir", type=Path, default=repo / "build/lufia2-decomp",
        help="directory containing liblufia2_decomp.a and liblufia2_resource_format.a",
    )
    parser.add_argument(
        "--build-dir", type=Path, default=repo / "build/lufia2-synthetic-harnesses",
        help="directory for temporary harness executables",
    )
    args = parser.parse_args()
    library_dir = args.library_dir.resolve()
    build_dir = args.build_dir.resolve()
    include = archive / "upstream/Lufia2SNESRecomp/lib/lufia2-decomp/include"
    private_include = archive / "upstream/Lufia2SNESRecomp/lib/lufia2-decomp/src"
    library = library_dir / "liblufia2_decomp.a"
    resource_library = library_dir / "liblufia2_resource_format.a"
    if not library.is_file() or not resource_library.is_file():
        parser.error(
            f"missing decomp libraries in {library_dir}; configure/build lufia2_decomp first"
        )
    build_dir.mkdir(parents=True, exist_ok=True)
    dedicated_runners = [
        ("console_reset_test.c", "run_console_reset_test.py"),
        ("console_reset_production_test.c",
         "run_console_reset_production_test.py"),
        ("generic_config_semantics_test.c", "run_generic_config_roundtrip.py"),
        ("snapshot_decoder_test.c", "run_snapshot_decoder_test.py"),
        ("snapshot_production_serializer_test.c",
         "run_snapshot_production_serializer_test.py"),
        ("lufia_snapshot_extension_test.c",
         "run_lufia_snapshot_extension_test.py"),
        ("spc_boot_step_test.c", "run_spc_boot_step_test.py"),
        ("sound_boot_upload_integration.c", "run_sound_boot_upload_integration.py"),
        ("field_scene_graphics_index_test.c",
         "run_field_scene_graphics_index_test.py"),
        ("field_scene_graphics_selectors_test.c",
         "run_field_scene_graphics_selectors_test.py"),
        ("field_scene_graphics_object_list_test.c",
         "run_field_scene_graphics_object_list_test.py"),
        ("actor_sprite_bridge_fallback_test.c",
         "run_actor_sprite_bridge_fallback_test.py"),
        ("actor_sprite_native_fallback_test.c",
         "run_actor_sprite_native_fallback_test.py"),
        ("host_sram_write_failure_test.c",
         "run_host_sram_write_failure_test.py"),
    ]
    dedicated_sources = {source for source, _runner in dedicated_runners}
    sources = [source for source in sorted((archive / "tools").glob("*_test.c"))
               if source.name not in dedicated_sources]
    sources.append(archive / "tools/resource_codec_smoke.c")
    failures: list[str] = []

    for source in sources:
        executable = build_dir / source.stem
        compile_command = [
            *shlex.split(args.cc), "-std=c11", "-Wall", "-Wextra", "-Wpedantic", "-Werror",
            f"-I{include}", f"-I{private_include}", str(source), str(library),
            str(resource_library), "-o", str(executable),
        ]
        compiled = run(compile_command, repo)
        if compiled.returncode:
            failures.append(f"{source.name}: compile failed\n{compiled.stdout}{compiled.stderr}")
            continue
        result = run([str(executable)], repo)
        if result.returncode:
            failures.append(f"{source.name}: run failed\n{result.stdout}{result.stderr}")
            continue
        detail = (result.stdout + result.stderr).strip().replace("\n", " | ")
        print(f"PASS {source.name}" + (f": {detail}" if detail else ""))

    for source, runner in dedicated_runners:
        runner_path = archive / "tools" / runner
        result = run([sys.executable, str(runner_path)], repo)
        if result.returncode:
            failures.append(
                f"{source}: dedicated runner {runner} failed\n"
                f"{result.stdout}{result.stderr}"
            )
            continue
        detail = (result.stdout + result.stderr).strip().replace("\n", " | ")
        print(f"PASS {source} via {runner}" + (f": {detail}" if detail else ""))

    if failures:
        print(f"failed C harnesses: {len(failures)}")
        for failure in failures:
            print(failure)
        return 1
    print(
        f"C test harnesses passed: {len(sources) - 1} direct + "
        f"{len(dedicated_runners)} dedicated; resource-codec smoke passed: 1; "
        f"total C programs: {len(sources) + len(dedicated_runners)}"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
