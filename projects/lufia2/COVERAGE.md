# Coverage and evidence ledger

Status values describe evidence in this archive, not a percent-complete estimate.

- **Source mapped**: source or existing documentation identifies relevant structures/entry points.
- **Partial**: a bounded path has concrete analysis, but subsystem coverage is incomplete.
- **Unknown**: this archive does not yet have evidence sufficient to describe or validate the subsystem.

| System | Status | Current evidence and limit |
| --- | --- | --- |
| Initialization / main loop | Partial | Host startup order, first guest reset-vector entry, NMI/resume boundary, and frame loop are mapped in the [startup report](research/system-startup-main-loop-and-interrupts.md). Build-option variants and fresh ROM runtime/cycle checks remain open. |
| ROM layout / 65816 code | Partial | Pinned decomp metadata and native runtime audit exist upstream; exact ROM absent here, so no fresh byte-level/hash validation. |
| World map / areas / dungeons / towns | Unknown | Port assets include map/room-format files, but no complete source-backed map and transition inventory is in this archive. |
| Movement / collision | Partial | Fine/tile arithmetic, actor occupancy rules, directional collision masks, and height probes are mapped in the [movement report](research/field-movement-and-collision.md). Full bit meanings, caller composition, pushes, vehicles, and ROM runtime cases remain open. |
| Actors, NPCs, dialogue, events | Partial | Actor/object VM lifecycle report maps dispatch families and object lifecycle details. Battle actor markers and the 4-party/1-capsule/6-enemy pointer layout are mapped separately; text content, full opcode/caller coverage, and runtime population order remain open. |
| Combat / battle effects | Partial | [Battle flow report](research/battle-encounters-turn-order-and-outcome.md) maps encounter generation/loading, party/enemy/capsule turn queueing, queue execution, and outcome checks. Status tick damage/presentation and the action-type dispatch table are mapped. Standard attack setup and the target application path for HP, MP, attributes, and status are mapped from source. [Enemy reward report](research/battle-enemy-rewards-exp-gold-and-drops.md) maps enemy reward accumulation/result distribution and the item-drop record scan. The $85:B452 VM, relative item/spell/battle routing, and source opcode ledger are mapped in the [VM report](research/battle-script-vm-and-item-script-routing.md) and [opcode ledger](research/battle-script-opcode-ledger.md). Exact opcode-to-ROM-table reachability, remaining handler effects, input-table semantics, RNG/caller coverage, and ROM runtime checks remain open. |
| Characters, enemies, growth, experience | Partial | [Party level report](research/party-level-thresholds-and-stat-growth.md) maps the 24-bit threshold recurrence, encoded level checks, and per-level stat-growth loop; [base/derived stats](research/party-base-and-derived-stat-calculation.md) maps seven base-stat accumulators and the derived-total arithmetic. Enemy/character tables, exact curves, complete signedness/overflow cases, capsule progression cross-checks, and ROM runtime coverage remain open. |
| Spells / skills | Unknown | No exhaustive table and execution audit in archive. |
| Items / equipment | Partial | Item record pointer/name loading and masked-word expansion, item flag/field consumers, equipment slot storage, seven-word modifier rebuild, active/all-party stat refresh, comparison arithmetic, and equip/replace/swap/unequip paths are partially mapped in the [item record report](research/item-record-layout-and-loader.md), [modifier report](research/party-equipment-modifier-rebuild.md), and [transfer report](research/equipment-inventory-transfer-paths.md). Menu item target checking, application order, per-target consumption, and packed quantity removal are mapped in the [item-use report](research/item-use-and-consumption-flow.md); relative item/spell/battle script pointer construction and the shared battle-VM/LLE dispatch boundary are mapped in the [script report](research/battle-script-vm-and-item-script-routing.md); the exact opcode-to-handler table and complete opcode semantics remain open; the source enum and historical route counts are kept separate in the [opcode ledger](research/battle-script-opcode-ledger.md). Item data/runtime cases also remain open. Full item records, modifier labels/values, all equip callers, and ROM/runtime confirmation remain open. |
| Capsule monsters | Partial | Saved record layout, table-driven experience/stat growth, food/form tables, ability flags, and save codec are mapped in the [capsule report](research/capsule-monster-data-growth-and-feeding.md). Complete ROM table extraction, exact item/form chart, all battle interactions, and independent fixture validation remain open. |
| Menus / UI | Partial | Source has UI layout and rendering code. Native PPU frame capture/offload path is documented; original menu behavior and content are not fully audited. |
| Save data / persistence / reset | Partial | Host INI, console reset, original four-file encrypted SRAM records, checksum, validation, file paths, and host savestate separation are mapped in the [persistence report](research/game-save-sram-and-state-separation.md) and [reset report](research/host-settings-console-reset-persistence.md). Exact low-level migration, complete record schema, real-save compatibility, and settings-reset UI remain open. |
| Graphics / animation | Partial | PPU capture/offload report maps line history, frame capture, eligibility, and fallback boundaries. Asset payload and full original visual parity remain unverified. |
| Audio / SPC | Partial | SPC protocol/data transfer report covers host/APU boundary; no ROM-backed sample/track inventory or PCM equivalence claim here. |
| RNG / arithmetic | Unknown | No global callsite and bit-width audit consolidated yet. |
| Ancient Cave | Partial | Generator grid/header structure, RNG helpers, item filtering, entry/exit carry, and defeat reset are mapped in the [Ancient Cave report](research/ancient-cave-generator-and-state.md). ROM table values, deterministic seed fixtures, complete encounter/loot distribution, and original-runtime parity remain open. |
| Tests / build | Partial | Historical build success is recorded with limits; current CTest coverage is not yet a sufficient subsystem regression suite. |

## Evidence categories

- **Confirmed**: directly visible in pinned source or exercised by an identified reproducible test/replay.
- **Inference**: source structure strongly suggests behavior, but the original ROM or runtime path has not confirmed it.
- **Unknown**: evidence is missing or ambiguous. Do not silently promote it to a fact.

Next work should close a bounded unknown using source mapping plus a test or precise runtime evidence, then update both the relevant research report and this table. No overall completion percentage is claimed.
