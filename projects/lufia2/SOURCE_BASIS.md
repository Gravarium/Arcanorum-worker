# Source basis and reproducibility

## Exact cloned technical basis

The checkout analyzed for this archive is the public project [Cellenseres/Lufia2SNESRecomp](https://github.com/Cellenseres/Lufia2SNESRecomp), pinned at root commit 8c0c315d036ce38f48c18c1c766c78c7082e180b (tag v1.0.2). It is a SNES recompilation/runtime project, not recovered original C source.

Its pinned submodules are:

| Component | Upstream | Pinned revision |
| --- | --- | --- |
| Lufia2SNESRecomp | [Cellenseres/Lufia2SNESRecomp](https://github.com/Cellenseres/Lufia2SNESRecomp) | 8c0c315d036ce38f48c18c1c766c78c7082e180b |
| lib/lufia2-decomp | [Cellenseres/Lufia2Decomp](https://github.com/Cellenseres/Lufia2Decomp) | 91041650eadc44c80801a24eca026ecf43689590 |
| lib/snesrecomp-platform | [Cellenseres/snesrecomp-platform](https://github.com/Cellenseres/snesrecomp-platform) | 25dc98101fa9fdc1aead9c8c0c75c154cf1958b6 |

These are the code and data definitions that the reports in this folder examine. This project area contains the pinned upstream checkout as the Git submodule `upstream/Lufia2SNESRecomp`, along with the derived research, work record, tools, patches, and reproducible checkout instructions. Running `git submodule update --init --recursive` from the archive checkout materializes the upstream source and its pinned direct submodules there, with attribution and license files intact. Upstream names, attribution, and licenses must remain attached to any reuse. The decompilation is reconstructed semantic 65816 code and data, not a restored original source tree.

## Recreate the pinned checkout

    git clone --recurse-submodules https://github.com/Cellenseres/Lufia2SNESRecomp.git
    cd Lufia2SNESRecomp
    git checkout 8c0c315d036ce38f48c18c1c766c78c7082e180b
    git submodule update --init --recursive
    git submodule status

The expected submodule revisions are listed above. Record any intentional update as a new source snapshot before using it as evidence.

## Workspace evidence

The authoritative local source copy is `projects/lufia2/upstream/Lufia2SNESRecomp` inside this archive. Its remote is https://github.com/Cellenseres/Lufia2SNESRecomp.git, root HEAD is `8c0c315d036ce38f48c18c1c766c78c7082e180b`, and recursive submodule status matches the revisions above. A separate `/workspace/Lufia2SNESRecomp` workspace checkout was also checked: it has the same root commit and no tracked changes. Treat that extra checkout and generated build directories as disposable caches; the archive submodule and adjacent project files are the record of work.

## ROM and asset availability

No verified original ROM matching the L2RD reference is available in the workspace. A build-generated SNES-shaped image exists at `upstream/Lufia2SNESRecomp/build/audit-linux/generated/program/usa.bin` (2,621,440 bytes; SHA-256 `977d95faa962a2389ba9c958078a9014b3f06a96601894e4497acac27ce50b92`). The L2RD v6 file embeds intended ROM SHA-256 `7c34ecb16c10f551120ed7b86cfbc947042f479b52ee74bb3c40e92fdd192b3a`, so the generated image does not match. Its provenance is confirmed: CMake assembles `recomp/program/usa.asm` with `scripts/program_listing.py`, which fills only listed code and leaves graphics, text, maps, and sound zero. A trial read of map IDs `$4D/$4E` through `rom_map_event_index.py` produced zero-valued table fields and is unusable as retail evidence because the hash check failed. The L2RD asset itself has SHA-256 `e670e56c7403da2d89221a925150cd097090ce9dbd204b3dc0d724ba4652cac3` and a valid internal CRC32. Port-side assets do not establish that original graphics, dialogue, maps, or audio payloads are complete. See [the ROM candidate check](research/rom-image-availability-and-checksum.md), [the world-map/resource report](research/world-map-resource-and-room-data-inventory.md), and its [inventory tool](tools/l2rooms_inventory.py).

Rechecked on 2026-12-31: no `.sfc` or `.smc` file is mounted under `/workspace`. The build-generated `.bin` image described above is present but fails the embedded L2RD reference hash. A ROM uploaded in another chat is not accessible to this workspace unless it is attached or mounted here. Current work can continue against the pinned source and checked-in assets, but this candidate cannot validate original ROM bytes or retail runtime behavior.

## Preserved upstream working-tree edit (2027-01-02)

The recursive checkout remains pinned at the revisions above, but the current working tree of `upstream/Lufia2SNESRecomp` contains a local modification in `src/main.c` that is not part of its pinned commit. It changes `EnsureDefaultConfig` and `EnsureDefaultPlatformConfig` to treat a failed `fclose` as a failed default-file write, in addition to checking `fwrite`. This turn did not edit or commit the nested checkout. The exact current diff is preserved in [`research/preserved-local-main-config-close-check.patch`](research/preserved-local-main-config-close-check.patch); `git apply --reverse --check` against the current nested working tree succeeded. This patch is archival recovery material, not proof of an upstream change or a test of injected close failures. Keep the upstream file as found; do not apply the patch again on top of the current working tree.

scripts/program_listing.py explicitly builds a code-only image while graphics, text, maps, and sound remain zero-filled. That generated listing image is not playable game data.

## Build and test record

On 2026-12-29, a fresh configure of the pinned `lib/lufia2-decomp` subproject completed in `build/lufia2-object-bits-tests`, and `cmake --build ... --parallel 2 --target lufia2_decomp` completed with exit 0. This verifies that the pinned decompilation library builds in this workspace. It does not build the desktop executable or exercise a ROM/runtime path. The temporary build directory was removed after recording the result.

The same clean static-library build was repeated for `tools/object_bit_pool_boundary_test.c`; compilation with `-Wall -Wextra -Wpedantic -Werror` succeeded and the harness passed all five synthetic checks. It exercised the last ID in the nine-byte saved object-bit span, the next ID's calculated address, and the reset loop's byte span, not authored ROM data or runtime behavior. The reproducible commands are in [README.md](README.md).

The existing build/linux incremental cmake --build command returned exit 0; ctest --test-dir build/linux --output-on-failure reported “No tests were found”. This was not a clean build.

A fresh configure in build/audit-linux completed decomp manifest and native analysis (34 roots, 1,543 exact AOT variants, 9 LLE variants), then stopped during CMake configuration. SDL first required X11/Wayland development libraries; after enabling SDL's documented SDL_UNIX_CONSOLE_BUILD=ON, root configuration required OpenGL development libraries. Those libraries were absent and passwordless sudo was unavailable. No clean executable build was produced.

A later headless configure confirmed the dependency boundary. With SDL's console build enabled, its configured video backends were `dummy` and `offscreen`, so X11/Wayland headers were not needed for this check. A temporary, unretained root-CMake adapter disabled the platform's forced OpenGL target and let configure proceed farther; it then stopped in pinned `recomp-ui/recomp_ui.cmake`, whose launcher function unconditionally calls `recomp_resolve_gl()` / `find_package(OpenGL REQUIRED)`. The native analyzer completed again (34 roots, 1,543 exact AOT variants, 9 LLE variants), but no host executable was generated. This checkout has no `sudo` command, so the required system GL development package could not be installed. The upstream submodule was restored unchanged after the diagnostic.

In the current Walker workspace, a fresh ordinary desktop configure was attempted with CMake 4.5.2, Ninja 1.13.2, and GCC 14.2.0. Native analysis completed with 34 roots, 1,552 exact variants, 100,980 edges, 1,543 exact AOT variants, and 9 LLE variants. The normal configure stopped because SDL could not find X11 or Wayland development libraries. Retrying with SDL's documented `-DSDL_UNIX_CONSOLE_BUILD=ON` option got past that check, then stopped at `find_package(OpenGL REQUIRED)` because OpenGL development headers and link-time libraries are absent. `apt-get download libgl-dev libglx-dev` could not resolve those packages because this workspace has no usable apt package index. The full desktop executable was not produced.

Rechecked on 2026-12-30 from the archived submodule with `cmake -S . -B build/audit-linux -G Ninja -DCMAKE_BUILD_TYPE=Release -DSDL_UNIX_CONSOLE_BUILD=ON`. The native analyzer finished 34 CFG roots with 1,552 exact variants and 100,980 edges (1,521 AOT-eligible, 31 LLE-only); the emitter published nine banks with 1,543 exact AOT variants and 9 LLE variants. SDL configured dummy/offscreen video backends. CMake then failed at `lib/snesrecomp-platform/CMakeLists.txt:180` (`find_package(OpenGL REQUIRED)`) because `OPENGL_opengl_LIBRARY`, `OPENGL_glx_LIBRARY`, and `OPENGL_INCLUDE_DIR` are missing. No full host executable or test run resulted. The old `build/linux` cache is absent in this task workspace, so this pass was a fresh configure rather than an incremental build.

Follow-up source audit of the host build options found no supported root-project switch to bypass OpenGL. The platform library itself defaults `SNESRECOMP_PLATFORM_ENABLE_OPENGL` to `OFF`, but the pinned game root sets it `ON` with `CACHE BOOL FORCE`; the desktop host-boot path also attaches the `recomp-ui` launcher, whose pinned CMake resolves OpenGL unconditionally. SDL software output is a selectable runtime presenter, not a way to skip the launcher/OpenGL compile dependency. No pinned source was modified. A later configure succeeded by passing CMake's OpenGL finder the installed versioned runtime libraries and the system include root; the bundled `gl_core_3_1` loader supplied the GL declarations needed by this build, so OpenGL development headers and unversioned linker symlinks were not required.

## Full host build with versioned OpenGL runtime libraries

The full desktop host now configures and builds from the archived submodule using the installed versioned GL runtime libraries. CMake does not find `OpenGL::GL` automatically on this GLVND-only host, so the legacy `OPENGL_gl_LIBRARY` hint is also needed. The exact clean configure/build commands were:

    cmake -S projects/lufia2/upstream/Lufia2SNESRecomp -B build/audit-linux-runtime-gl -G Ninja -DCMAKE_BUILD_TYPE=Release -DSDL_UNIX_CONSOLE_BUILD=ON -DOPENGL_opengl_LIBRARY=/usr/lib/x86_64-linux-gnu/libOpenGL.so.0 -DOPENGL_glx_LIBRARY=/usr/lib/x86_64-linux-gnu/libGLX.so.0 -DOPENGL_gl_LIBRARY=/usr/lib/x86_64-linux-gnu/libGL.so.1 -DOPENGL_INCLUDE_DIR=/usr/include -DOpenGL_GL_PREFERENCE=LEGACY
    cmake --build build/audit-linux-runtime-gl --parallel 3

CMake completed configuration and Ninja built/linked `Lufia2Recomp` (1,062 reported build steps). `file` confirms an x86-64 ELF executable, and `ldd` found no unresolved shared-library dependency; the executable links `libGL.so.1`, `libGLX.so.0`, and the built SDL3 shared library. `ctest --test-dir build/audit-linux-runtime-gl --output-on-failure` exited 0 but reported that no tests are registered. No game runtime test was possible because no ROM is mounted in this workspace. The generated build tree is ignored and remains a local reproducible cache, not project source.

Fresh-build recheck on 2026-12-31 used a separate empty build directory and completed the full configure, compilation, and link:

    cmake -S projects/lufia2/upstream/Lufia2SNESRecomp -B build/audit-linux-clean-gl -G Ninja -DCMAKE_BUILD_TYPE=Release -DSDL_UNIX_CONSOLE_BUILD=ON -DOPENGL_opengl_LIBRARY=/usr/lib/x86_64-linux-gnu/libOpenGL.so.0 -DOPENGL_glx_LIBRARY=/usr/lib/x86_64-linux-gnu/libGLX.so.0 -DOPENGL_gl_LIBRARY=/usr/lib/x86_64-linux-gnu/libGL.so.1 -DOPENGL_INCLUDE_DIR=/usr/include -DOpenGL_GL_PREFERENCE=LEGACY
    cmake --build build/audit-linux-clean-gl --parallel 3 --target Lufia2Recomp

Ninja completed 1,494 build actions including the `Lufia2Recomp` link. `file` identified an x86-64 ELF PIE executable. `ldd` showed the locally built `libSDL3.so.0` and system `libGL.so.1`/`libGLX.so.0`; no `not found` dependency was reported. C++ compilation emitted the non-fatal warning that `-Wno-implicit-function-declaration` is a C-only option. This clean build validates host compilation/linking only; it does not run the game, consume the generated SNES-shaped code image as a verified retail ROM, or establish gameplay fidelity. The build directory is ignored and local.

Separately, a clean static-library configure/build succeeded with:

    cmake -S projects/lufia2/upstream/Lufia2SNESRecomp/lib/lufia2-decomp -B build/lufia2-decomp -DLUFIA2_BUILD_TOOLS=OFF -DBUILD_TESTING=OFF
    cmake --build build/lufia2-decomp --parallel 2 --target lufia2_decomp

Against that library, all 23 checked-in C synthetic harnesses compiled with `-std=c11 -Wall -Wextra -Wpedantic -Werror` and passed, totaling 1,495 checks. `python3 -m unittest discover -s projects/lufia2/tools -p 'test_*.py' -v` passed all 9 Python tests. These check source-defined behavior with synthetic memory/tables; they do not exercise original ROM data or game runtime. Build/test outputs were kept outside versioned project files and removed after recording this result.

For an environment with the required graphics development libraries:

    cmake -S . -B build/linux -G Ninja -DCMAKE_BUILD_TYPE=Release
    cmake --build build/linux --parallel 2

A host build alone does not establish gameplay, original ROM compatibility, or audio/video equivalence. There is no runtime test possible from this checkout without the exact ROM and suitable test inputs.

## Next reproducible steps

1. If the ROM is mounted in a future workspace, record its SHA-256 and exact file identity before comparing it with source assumptions.
2. On a system with required X11/Wayland and OpenGL development packages, perform a clean configure/build and record tool versions.
3. Inventory the actual test targets and separate source-level tests from runtime/replay evidence.
4. Continue bounded subsystem reports; add tests only where source-backed behavior and fixtures exist.


### Status icon table limitation

The USA assembly listing references status icon tables at $85:9EA6/$85:9EB0 and timing tables at $97:B418/$97:CA5E, but those addresses are not represented by data rows in the listing: the $85 listing segment resumes after the omitted icon-table gap, and the listing has no $97 org segment. scripts/program_listing.py fills only code and leaves non-code domains zero-filled. Therefore its generated image cannot establish icon table contents; no table values should be inferred from that image.


### Status recovery raw-listing limit

The recovered C trace for status recovery preserves A across child returns and does not reload the battler status before each later BIT test. The USA listing has no bank-$85 $8Fxx region for the recovery implementation, so this subtle register dataflow cannot be independently checked from recomp/program/usa.asm. Treat the described path as a pinned-source fact with raw-ROM confirmation still open.


### Generated decomp manifest snapshot

At local source revision `8c0c315d036ce38f48c18c1c766c78c7082e180b`, `build/audit-linux/generated/decomp_coverage.json` records 2,307 function entries; all 2,307 are `verified` and `selected`, with zero unmatched bindings and zero hand-authored HLE entries. The generated cache has `LUFIA2_DECOMP_REFERENCE_ONLY=OFF` and `LUFIA2_DECOMP_ALLOW_DRAFT_REPLACEMENTS=ON`; no draft-status records occur in the emitted function list. This is a reproducible manifest metric for metadata-backed static replacements, not a percent-complete claim for ROM data, all runtime paths, or gameplay equivalence. The exact US ROM was not present in the workspace during this check.


## Archive submodule checkout verification

On 2026-12-29, a fresh shallow clone of this archive was checked out with `--recurse-submodules`. The archive HEAD was `9115bd990abed37c8363acce84a2f70f1d00d473`; its tree contains `projects/lufia2/upstream/Lufia2SNESRecomp` as a mode-160000 Git submodule link to `8c0c315d036ce38f48c18c1c766c78c7082e180b`. Recursive materialization completed successfully, and the nested revisions resolved to `lib/lufia2-decomp` `91041650eadc44c80801a24eca026ecf43689590` and `lib/snesrecomp-platform` `25dc98101fa9fdc1aead9c8c0c75c154cf1958b6`. This verifies the archive points to the exact analyzed source checkout and that the full pinned source/submodule structure can be reproduced; it does not place duplicate upstream blobs inside this archive repository.

## Workspace checkout boundary

The authoritative, durable project area is `Arcanorum-worker/projects/lufia2/`. Its initialized `upstream/Lufia2SNESRecomp` submodule is the source checkout used for this archive. In the workspace checked on 2026-12-30, a second checkout also exists at `/workspace/Lufia2SNESRecomp`; its root commit is the same `8c0c315d036ce38f48c18c1c766c78c7082e180b`, and its tracked worktree is clean. That separate checkout is only a local build/work cache, not a second archive or the destination for new reports. Keep future Lufia-specific research, scripts, patches, progress records, and source references under `projects/lufia2/`; build outputs remain reproducible caches and are not source records.

## Refreshed source harness validation (2026-12-30)

From the archived submodule, configured and built the static library with:

    cmake -S projects/lufia2/upstream/Lufia2SNESRecomp/lib/lufia2-decomp -B build/lufia2-decomp -DLUFIA2_BUILD_TOOLS=OFF -DBUILD_TESTING=OFF
    cmake --build build/lufia2-decomp --parallel 2 --target lufia2_decomp

Also refreshed the existing full host build with `cmake --build build/audit-linux-runtime-gl --parallel 3`. The build completed; `file` reports `build/audit-linux-runtime-gl/Lufia2Recomp` as an x86-64 ELF, and `ldd` reported no missing shared libraries.

The build succeeded. `python3 projects/lufia2/tools/run_synthetic_c_harnesses.py` then compiled and passed all 35 C harnesses with `-std=c11 -Wall -Wextra -Wpedantic -Werror`. `python3 -m unittest discover -s projects/lufia2/tools -p 'test_*.py' -v` passed all 23 Python tests. `ctest --test-dir build/audit-linux-runtime-gl --output-on-failure` exited successfully and reported no registered tests. These source-level/synthetic checks do not use ROM data and do not establish gameplay parity.

After adding the packed game-data run inventory tool, the same Python command passed all 26 tests. The tool reads `lufia2_game_data_layout.h`, validates that all run lengths total `0x2804C8`, and prints serialized sizes; three unit tests cover valid decoding, total mismatch, and an unknown run type. This is static metadata validation, not an actual L2GD export or ROM test.

After adding `tools/event_opcode_data_span.py` and its five tests, the same Python command passed all 31 tests. The tool places `$80:E5A4` in type-6 run 87 and reports the 17 holes in the inferred 191-slot domain. This is a source-comment/run-layout comparison; it does not read the raw handler words or validate the inferred table end.

Rechecked the cached full host build from this archive workspace with `cmake --build build/audit-linux-runtime-gl --parallel 3`; it completed successfully. `file` reports an x86-64 ELF `Lufia2Recomp`, and `ldd` found no unresolved libraries. The aggregate strict-warning runner passed all 35 C harnesses, including the updated 244-check Capsule resume harness; Python unittest discovery passed all 31 tests. CTest exited 0 with no registered tests. A fresh ordinary configure and a fresh `SDL_UNIX_CONSOLE_BUILD=ON` configure were also attempted: the former stopped on SDL X11/Wayland development libraries, and the latter stopped at the pinned root's forced OpenGL target because development headers/link-time libraries are absent. The successful cached build had been configured with explicit installed versioned GL runtime-library paths as documented above. No ROM or gameplay runtime was exercised.


## Current verification checkpoint (2027-01-02)

From this archive checkout at branch `codex/lufia2-battle-opcode-table`, the strict-warning C aggregate passed 330 direct harnesses plus 13 dedicated runners and one resource-codec smoke program (344 total). Python unittest discovery passed all 61 tests. `cmake --build build/audit-linux-runtime-gl --parallel 2 --target Lufia2Recomp` succeeded. CTest reports zero registered tests. The recursive `/workspace` inventory found no `.sfc` or `.smc`, so the checks cover source fixtures/build only; ROM-backed data extraction and runtime parity remain unavailable here.


## Event caller selector follow-up (2027-01-02)

Added a strict-warning source harness for the object-graphics event-start route. It calls the actual actor-tile-to-probe copy and actual `$80:E722` event lookup. A synthetic key `$0E` row resolves the expected target, and the test checks slot probe coordinates and caller state. The focused command and the full `tools/run_synthetic_c_harnesses.py` aggregate passed; aggregate total is 331 direct + 13 dedicated + 1 resource smoke program (345). This adds source-path coverage only, not retail data/runtime validation.


## Object-VM leader event route (2027-01-02)

Expanded the object-VM event harness to execute synthetic bytecode `E0/E1/E2` through the actual dispatcher and leader/position/mode handlers. These stage X=0 with Y=`$12/$0A/$1A` (keys 9/5/13), resolve synthetic event rows and terminate via a staged despawn command. The full strict-warning aggregate passed 332 direct + 13 dedicated + 1 resource-codec smoke program (346 total). No authored object scripts, event rows, or ROM runtime data are asserted.


## Point-trigger X/Y integration verification (2027-01-02)

The full strict-warning C aggregate passed after adding the composed point-trigger selector sweep: 333 direct harnesses, 13 dedicated runners, one resource-codec smoke program (347 total). The sweep covers all 255 selectable point-record bytes `$00-$FE` across X routes 0, `$000A`, and `$8000`; the last route crosses to the next pointer-table bank. `$FF` is confirmed as the point-record terminator and separately tested as a miss. All event rows and pointers are synthetic.
