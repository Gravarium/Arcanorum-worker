# Project state

Updated 2026-12-29. This is a source audit and reconstruction archive, not a claim that Lufia II has been fully decompiled or that a 1:1 PC port is complete.

## What is actually in scope

The checked-out project is `Cellenseres/Lufia2SNESRecomp`, a recompilation/runtime project with the standalone `Lufia2Decomp` and `snesrecomp-platform` submodules pinned in [SOURCE_BASIS.md](SOURCE_BASIS.md). It contains a large set of native semantic routines, emulator/platform code, UI and widescreen assets, and documentation. This is the cloned technical basis currently available to continue from.

It is not a recovered original C source tree. SNES behavior comes from 65816 code and data represented in the project/decompilation; source-level C names and comments are reconstruction interpretations. The checkout does not contain the commercial ROM, and this continuation did not inspect the uploaded ROM blob.

## Confirmed progress from the source checkout and carried notes

- The root and two submodule revisions are recorded in [SOURCE_BASIS.md](SOURCE_BASIS.md).
- Existing project documentation includes a native runtime audit, verification notes, rendering runtime notes, settings, capture notes, a function index, memory map, architecture overview, SPC driver documentation, and decompilation status.
- The source paths mapped in this continuation include graphics PPU capture/offload, host settings and resets, original save/SRAM records, capsule progression, Ancient Cave generation, and startup/frame/interrupt ownership. Each is in a separate research report linked from the [archive index](README.md).
- Earlier notes carried in the conversation describe actor/object script lifecycle dispatch, pending object records, map object condition checks, and sound command/SPC transfer boundaries. Those notes are preserved as scoped research reports. They do not prove every opcode, caller, or runtime path.
- Host settings and reset behavior are now mapped at source level: config initialization/persistence is separate from console reset; the reset path preserves SRAM.
- Original game save handling is mapped through the four 2 KiB SRAM records, read/decrypt, write/encrypt, checksum, validation, and clear paths. Host battery SRAM and emulator savestate slots are documented as distinct layers; real-record compatibility remains untested.
- Capsule monster saved fields, table-driven progression, food/form transitions, ability masks, and save bit packing are mapped at source level. Complete original table extraction and battle path coverage remain open.
- Ancient Cave floor generation, grid/header layout, random helper arithmetic, item filtering, entry/exit blue-item carry, and defeat reset are mapped from source. Exact table data and deterministic original-runtime reproduction remain open.
- Desktop initialization order, first reset-vector run, NMI/resume boundary, and host frame loop are now mapped at source level. Exact boot/runtime behavior across all build variants remains open.
- The field-menu item-use path is now partially mapped in [the item-use report](research/item-use-and-consumption-flow.md): context flag gates, zero/nonzero effect branches, target check, application, one-unit consumption, and reverse-order stack search are documented. Relative menu item/spell and battle item/equipment script addressing is mapped; opcode semantics and runtime fixtures remain open.
- The item loader and record representation are partially mapped in [the item record report](research/item-record-layout-and-loader.md): 9 direct bytes, 4 masks controlling up to 32 decoded words, 9-bit ID lookup, name stride, and source-backed field consumers. Full field semantics and item data values remain open.
- Equipment mutation is now partially mapped in [the transfer report](research/equipment-inventory-transfer-paths.md): equip, replace, swap, unequip, inventory-capacity failure ordering, discard-lock check, and stat-refresh callers. The inventory ID/quantity fields and 99-item stack cap are mapped, along with a separate saved region of two 4-bit counters per item ID (cap 15); the latter's gameplay meaning, exact per-item possession-bit meaning/caller conventions, while strongest-item score arithmetic and equal-score ordering are mapped in the transfer report. The human-readable score meanings and pointer-table contents remain open. Item class bit selection, member-mask intersection, row eligibility, and the zero-mask nontermination case are now mapped; concrete mask meanings still need item data/runtime confirmation. Source mechanics for limit checks, empty-slot scans, and stack subtraction are now mapped.
- Equipment modifier flow is now partially mapped in [the equipment report](research/party-equipment-modifier-rebuild.md): six member slots, seven 16-bit item modifier words, all-record and active-party rebuild ordering, and the separate comparison preview region. Exact modifier semantics/data and all mutation callers remain open.
- Party progression is partially mapped in [the level report](research/party-level-thresholds-and-stat-growth.md): per-member fixed-point experience thresholds, level-check flow, six random stat rolls plus a zeroed slot, cap limiting, and derived-stat refresh. [Base and derived stat arithmetic](research/party-base-and-derived-stat-calculation.md) records the table stride, seven base accumulators, modifier sums, one cap, and override words. Table bytes, semantic stat labels, and original-ROM fixtures remain open.
- Battle source paths are partially mapped across separate reports: [encounter/turn flow and outcome](research/battle-encounters-turn-order-and-outcome.md), [target HP/MP/stat/status application](research/battle-target-action-hp-mp-and-status.md), [actor markers and record-pointer slots](research/battle-battler-identities-and-record-pointers.md), [script action requests](research/battle-script-action-requests.md), and [enemy rewards and drops](research/battle-enemy-rewards-exp-gold-and-drops.md). Findings cover encounter generation, target-count scaling, standard attack setup, status ticks, dispatch, reward accumulation and distribution. They remain bounded source evidence, not full battle coverage.
- Field movement and collision are partially mapped: fine-position math, occupancy, directional masks, and height probes. Complete flag meaning and caller/runtime composition remain open.
- Current validation: incremental `build/linux` build command returned exit 0; CTest found no tests. A fresh configure completed decomp manifest/CFG analysis but stopped at missing OpenGL development libraries after using SDL's headless configuration flag. See [SOURCE_BASIS.md](SOURCE_BASIS.md).

## Current blockers to stronger completeness claims

1. The exact US ROM is absent from the present workspace, so ROM hash, raw asset extraction, and ROM-to-source comparisons cannot be independently repeated here.
2. Runtime behavior is only covered where tests/replays and fixtures exist. Prior notes are not a substitute for re-running those artifacts.
3. Full map/event, dialogue, battle, item, save, RNG, sound, and graphics coverage is not yet demonstrated. Capsule, Ancient Cave, and movement/collision are partially mapped but lack complete catalogs and independent ROM runtime validation. Use [COVERAGE.md](COVERAGE.md) as the conservative ledger.
4. Some paths depend on live PPU/APU state, caller context, or unavailable asset payloads. Keep these classified as unknown until evidence closes the gap.

## Working rules

For each next subsystem, state the exact source revision/files and evidence; classify conclusions as confirmed, inferred, or unknown; preserve original 65816 width, flags, ordering, and memory effects; add no guessed original values; and record the smallest reproducible build/test result. Do not equate function inventory size, an emulator build, or a successful sample replay with whole-game completeness.
