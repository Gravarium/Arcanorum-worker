# Source basis and reproducibility

## Checked source snapshot

The workspace used for this continuation is `/workspace/Lufia2SNESRecomp`.

| Component | Revision | Evidence |
| --- | --- | --- |
| `Cellenseres/Lufia2SNESRecomp` | `8c0c315d036ce38f48c18c1c766c78c7082e180b` (tag `v1.0.2`) | Local `git show -s`; checkout is shallow/grafted at this commit |
| `Cellenseres/Lufia2Decomp` | `91041650eadc44c80801a24eca026ecf43689590` | Local `git submodule status` |
| `Cellenseres/snesrecomp-platform` | `25dc98101fa9fdc1aead9c8c0c75c154cf1958b6` | Local `git submodule status` |

The repository remote is `https://github.com/Cellenseres/Lufia2SNESRecomp.git`. The current checkout has only the `main` branch and this pinned root commit. The previous chat history mentioned a separate research archive and draft PR, but neither is present in this checkout; this archive in `Gravarium/Arcanorum-worker/projects/lufia2/` is the durable record being established now.

## ROM and asset availability

No `.sfc` or `.smc` ROM is present in the workspace. Therefore there is no ROM hash or direct ROM validation to report for this continuation. The source tree does include project assets such as `assets/widescreen/lufia2.l2rooms`, `assets/widescreen/lufia2.l2mp`, and UI layout files. These are port-side assets and do not establish that original game graphics, dialogue, maps, or audio payloads are complete. `scripts/program_listing.py` explicitly builds a code-only image while graphics, text, maps, and sound remain zero-filled, so the generated listing image is not playable game data.

## Build and test record

The prior project notes supplied in the conversation record a successful Linux CMake configure/build and a standalone decomp build. They also record that the root CTest suite had zero tests and the decomp CTest entry could not run because `lib/lufia2-decomp/tests/test_resource_cli.py` was absent. Those results are historical notes, not a fresh run against the current checkout. On 2026-12-29, the existing `build/linux` incremental `cmake --build` returned exit 0; `ctest --test-dir build/linux --output-on-failure` reported `No tests were found`. A fresh build attempt in `build/audit-linux` completed the decomp manifest and native analysis (34 roots, 1,543 exact AOT variants, 9 LLE variants), then stopped during CMake configuration: SDL initially required X11/Wayland; after using SDL's documented `SDL_UNIX_CONSOLE_BUILD=ON`, the project then required OpenGL development libraries via its root CMake configuration. They are absent in this guest, and passwordless sudo is unavailable. No clean executable build was produced by this attempt.

For a build where system graphics development libraries are available:

```sh
cmake -S . -B build/linux -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/linux --parallel 2
```

The code-only generated image is not a ROM and cannot be used for gameplay validation. A successful host build establishes compilation only. It does not establish full gameplay, ROM compatibility, or audio/video equivalence. No game runtime test is possible from this checkout without the exact ROM and suitable runtime test inputs.

## Next reproducible steps

1. Record the exact ROM SHA-256 if the user supplies or mounts the ROM into the workspace.
2. For a clean build on this guest, make the required X11/Wayland and OpenGL development packages available; then rerun the documented configure/build and capture compiler/tool versions.
3. Inspect the present CTest inventory and distinguish build-only targets from executable tests.
4. Add system-level tests only where source-backed behavior and fixtures exist; never invent missing original bytes or values.
