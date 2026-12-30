# Lufia II project handover

This file is the durable handover for the Lufia II work in this folder. It points to the exact technical basis, existing investigations, current limits, and continuation path. It is not a claim that the original game has been fully decompiled or that a complete 1:1 port exists.

## Where the work lives

The archive is `projects/lufia2/` in [Gravarium/Arcanorum-worker](https://github.com/Gravarium/Arcanorum-worker/tree/codex/lufia2-battle-opcode-table/projects/lufia2). It is a standalone project area, separate from the CMS. All Lufia-specific reports, audit notes, work history, and analysis tools belong here. The exact upstream source is recorded as a Git submodule at `upstream/Lufia2SNESRecomp`; this checkout currently has that submodule and its pinned submodules initialized. The archive commit preserves the exact source pointer, while GitHub retrieves the upstream files when a recursive checkout is made. Keep upstream attribution and license files intact.

Start with:
- [README.md](README.md) for the complete report index.
- [PROJECT_STATE.md](PROJECT_STATE.md) for present progress and limitations.
- [SOURCE_BASIS.md](SOURCE_BASIS.md) for exact upstream pins, clone commands, ROM status, and build record.
- [SOURCE_INVENTORY.md](SOURCE_INVENTORY.md) for source locations and interpretation cautions.
- [COVERAGE.md](COVERAGE.md) for subsystem coverage.
- [WORK_LOG.md](WORK_LOG.md) for chronological work entries.
- [research/](research/) for bounded, source-backed subsystem reports.
- [tools/](tools/) for small archive analysis utilities.

## Exact cloned technical basis

The inspected root checkout is [Cellenseres/Lufia2SNESRecomp](https://github.com/Cellenseres/Lufia2SNESRecomp), root commit `8c0c315d036ce38f48c18c1c766c78c7082e180b` (tag `v1.0.2`). The clone's direct submodules are pinned as follows:

| Component | Exact pinned revision |
| --- | --- |
| Root `Lufia2SNESRecomp` | `8c0c315d036ce38f48c18c1c766c78c7082e180b` |
| `lib/lufia2-decomp` / Lufia2Decomp | `91041650eadc44c80801a24eca026ecf43689590` |
| `lib/snesrecomp-platform` | `25dc98101fa9fdc1aead9c8c0c75c154cf1958b6` |

CMake also fetches pinned build dependencies, including `recomp-ui` at `b36636d4baf3c166c89f1ce91f16f9b248ca287b` and `snesrecomp` at `678b0656de909ffb9b762ff32dabc9e13425c811`. These are build dependencies rather than additional Git submodules. The checkout remote, HEAD, and direct submodule revisions were checked locally and match the pins above.

Recreate the direct checkout with:

```sh
git clone --recurse-submodules https://github.com/Cellenseres/Lufia2SNESRecomp.git
cd Lufia2SNESRecomp
git checkout 8c0c315d036ce38f48c18c1c766c78c7082e180b
git submodule update --init --recursive
git submodule status
```

This technical basis is a recompilation/runtime project plus a semantic 65816 decompilation and data definitions. It is not recovered original C source. Keep upstream attribution and license notices attached to any reuse. This archive stores analysis and provenance, not copied upstream code or a commercial game ROM.

## Work already indexed here

The archive's report index covers startup and interrupts; field movement/collision; map resources, room inventory, objects and map changes; field triggers, event lists, event VM and dialogue VM; battle setup, turn ordering, action dispatch, stats/status, rewards and battle scripts; party capacities, level thresholds, stat growth and equipment; items, inventory, item use and spell learning; capsule monster data, growth, battle participation and turn routing; Ancient Cave generation; RNG state/callsites; graphics PPU capture/offload; audio/SPC routing; and host settings, console reset, SRAM and save-state separation.

Reports trace concrete code/data paths and identify evidence level. For example, the capsule battle reports follow eligibility, turn-queue insertion, action routing and selected table use; the field reports follow trigger-to-event-slot dispatch and pointer/record contracts; and the save report separates the game's four SRAM records from host SRAM storage and emulator savestates. Check each report and [COVERAGE.md](COVERAGE.md) for specific addresses, callers, unresolved data values and confidence. These bounded traces must not be extrapolated to all call sites or full behavioral equivalence.

## Evidence and limits

- Reports are grounded in the pinned source/decompilation and checked-in documentation. Findings distinguish observed source facts from hypotheses and unknown paths.
- The current workspace snapshot did not contain an `.sfc`/`.smc` file. A ROM uploaded in an earlier chat is not evidence that it is mounted in this workspace; no fresh hash or ROM comparison was performed here.
- The L2RD room asset contains an intended ROM SHA-256 reference, but that reference has not been validated against a ROM file in this workspace.
- The existing incremental build returned successfully, but CTest reported no tests. A clean configure/build did not complete because required graphics development libraries were unavailable. No claim of a clean executable build, gameplay run, or 1:1 equivalence is made.
- Source reports cover selected and sometimes narrow paths. Full event-opcode coverage, complete tables, exact ROM correspondence, runtime behavior, audio/video parity, and complete port validation remain open where marked in the reports.

## Continuation rule

Continue from [PROJECT_STATE.md](PROJECT_STATE.md) and [COVERAGE.md](COVERAGE.md): choose the next concrete open path, inspect only the relevant pinned source and metadata, add a focused report with evidence references and explicit unknowns, then update the state, coverage, work log, and README index. Preserve exact source pins and do not invent missing game behavior. Use tests/builds when a concrete implementation or suitable fixture makes them meaningful; record what was actually executed and its result.


## Project archive boundary

This folder is the authoritative archive for the Lufia II work in this repository. Keep future Lufia-specific source audits, reports, tools, evidence notes, and progress updates under `projects/lufia2/`; update the index, coverage ledger, project state, and work log when new findings are added. Keep the pinned source in the `upstream/Lufia2SNESRecomp` submodule so its original repository identity and licenses remain intact. Do not mix these files into the CMS application area. The archive contains research and source provenance; it does not contain a commercial ROM.

The upstream clone itself is part of this archive at `projects/lufia2/upstream/Lufia2SNESRecomp`, pinned to the exact commit above. Treat that submodule checkout as the source copy for this project; put all derived Lufia notes, tools, patches, and status records beside it under `projects/lufia2/`. A separate workspace clone or generated build directory is only a working cache and is not the archive of record.

## Consolidation check

The current project folder contains 98 research files and 72 files under `tools/` (including test sources and utility scripts), plus one platform fixture patch, seven top-level project records, and the initialized upstream submodule. The submodule is pinned to root commit `8c0c315d036ce38f48c18c1c766c78c7082e180b`, with its two direct submodules initialized at the revisions listed above. The separately materialized `/workspace/Lufia2SNESRecomp` checkout is only a local cache; the archive of record is this folder and its submodule pointer. No `.sfc` or `.smc` ROM is checked into this archive or mounted under `/workspace`. Earlier scratch test sources are represented under `tools/`; generated executables and sanitizer binaries are not unique project material. New Lufia work belongs under this archive path. Rebuild needed binaries from the archived source and commands rather than treating scratch output as project data.

Scratch reconciliation was checked against the archive: all nine source/script files under `/workspace/scratch` have corresponding files under `tools/`. Six C sources are byte-identical; two differ only by a final blank line; the older `l2rooms_inventory.py` is superseded by later archived commits that add payload validation and optional per-map details. Scratch executables, including an ASan build, are generated outputs and are not source-of-record files.

## GitHub checkpoint

The archive is in `Gravarium/Arcanorum-worker`, branch `codex/lufia2-battle-opcode-table`, and included in open PR [#34](https://github.com/Gravarium/Arcanorum-worker/pull/34). At this checkpoint, the battle VM harness passes 754 scenarios and the aggregate runner passes 51 strict-warning C harnesses plus resource smoke; the Ancient Cave RNG helper harness passes 130,568 checks, including every scaled-mean byte pair. The `$0F–$12` cases use synthetic operands, seeded RNG bytes, and modeled SNES math registers; `$12`'s large-input output remains a documented scratch-contract discrepancy. `$13–$15` have target average/write and local-side cases; `$16–$18` cover representative bitwise values; `$19–$1B` cover unary 16-bit edges; `$1C/$1D` check leader copy/action-work clear; `$1F–$27` check setup and selected record writes. `$2F/$30` variable outputs cover the count and all three side-leader branches; `$3C` covers signed/zero extension edges, `$3D` covers success and all three child boundaries, `$3F` covers all 256 capsule-ability index bytes; `$40` tests one-hot packed flags across forms 1–6; `$4B/$4C` test one accepted and one rejected populated slot; and `$44–$46` cover party-byte read/write, both zero-branch outcomes, and invalid-marker handoff timing. These are source-execution checks, not retail script or ROM validation. The project's current coverage and limits are indexed in [COVERAGE.md](COVERAGE.md), [PROJECT_STATE.md](PROJECT_STATE.md), and [SOURCE_BASIS.md](SOURCE_BASIS.md). Continue storing all durable Lufia reports, tests, and notes under this folder; the upstream source stays linked by the pinned submodule with its repository identity and licenses intact.


Latest session-path correction: empty-slot values 0/1 route to map `$03`, while 2/3 route to `$68` via mask `$02`; earlier notes that sent all four values to map 3 were corrected. The map names and reason remain unknown.


The two corrected empty-slot destinations cross-reference existing L2RD keys (`$03` → `$02`, `$68` → `$67`); their metadata dimensions/paint counts are logged in the world/map report. This confirms asset rows only, not retail map identity or complete map contents.

The save/session report now includes a direct-reference census for `$7E:0B51` across startup, title/field save menus, session routing, alternate-display SRAM flags, and battle reward scaling. Its cross-system dataflow is documented without assigning a user-facing mode name; indirect writes and runtime values remain open.


The `$0B51` census now includes the alternate-scene caller ``RunAlternateScene` `$80:BACE` and text-command case `$80:BAC9` / child `$80:BAD1` → `$8E:B2EE`, which conditionally updates SRAM `$70:0000` flag bits `$04/$08` before drawing the alternate display. The player-facing label remains unverified.

The save/session report now joins SRAM header bits `$02/$03` to `$7E:1559` at title selection; `$1559` is the first entry of the field's 32-slot object-kind array. The byte-level transfer is confirmed, but the authored meaning and setting label remain unknown.
