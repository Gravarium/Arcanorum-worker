# System coverage map

This map describes the **shape of the pinned reconstruction checkout**, not a percentage of the original game that has been recovered. A source folder or a function marked `verified` proves that work exists for that path; it does not prove complete system coverage or game-wide equivalence.

## Evidence base

- Main checkout: `Cellenseres/Lufia2SNESRecomp` at `8c0c315d036ce38f48c18c1c766c78c7082e180b`.
- Decomp submodule: `Cellenseres/Lufia2Decomp` at `91041650eadc44c80801a24eca026ecf43689590`.
- Platform submodule: `Cellenseres/snesrecomp-platform` at `25dc98101fa9fdc1aead9c8c0c75c154cf1958b6`.
- The decomp function inventory is `lib/lufia2-decomp/docs/FUNCTION_INDEX.md`; subsystem notes are in `docs/DECOMP_STATUS.md`, `docs/ARCHITECTURE.md`, `docs/MEMORY_MAP.md`, and `docs/RECOMP_ENTRIES.md`.
- The native-runtime audit is `docs/decomp/NATIVE_RUNTIME_AUDIT.md`. Its header identifies older checkout prefixes (`8b3b2d7` and `b80e8d3`); its measurements must not be attributed to the newer source pins above without reproducing them.

## Subsystem inventory

| System | Evidence present in checkout | Current assessment | Important open work |
|---|---|---|---|
| Boot, reset, NMI, arithmetic, RNG | `src/system/` includes boot, NMI, math, random, save and frame routines | Multiple native routines reconstructed; reset/boot and save validation paths statically traced. Shared RNG trace documents 55-byte seed/refill state, scaled-draw arithmetic and cross-system coupling in `research/shared-rng-seed-refill.md`. | Resolve alternate boot seed path, all reseed sites and full random call order; verify SRAM hardware edges, full save serialization, timing and all callers |
| World map and region transitions | `src/world/` includes map, player, scene, region, perspective and motion routines | Substantial source coverage exists | Verify all map records, transition conditions, field-to-world links and ROM-backed data |
| Field movement, collisions, actors | `src/field/` and `src/actor/` contain movement, contact, visibility, actor update and scene routines | Several native paths have C reconstructions; field tick order now links timer updates, actor contact, battle transition and post-battle event start | Resolve contact table values, map/NPC event data, collision edge cases, trigger predicates and actor lifecycle. The `$7F:D0A3` event-start gate aliases a byte catalogued as the second claimed-actor ID; its nonzero test and known mode-like writes do not establish its semantic contract. See `research/field-contact-event-flow.md`. |
| Field event VM and dialogue VM | `src/field/field_event_script.c`, `event_script_internal.h`, actor/condition modules; separate `src/text/text_engine.c` | Separate field and text dispatchers documented with representative command families; source-layout conflict in the field call-frame extent remains open | Recover complete handler tables/data, operand lengths, all opcode semantics, map-script reachability and quest-specific triggers. Resolve the 13×10-byte call-frame extent overlapping depth bytes at `$7F:D4E6`; trace text subscript return paths and map unnamed handler-table entries. A separate report traces the field touch scan through post-battle event-list startup. The text stream classifier is state-dependent: command mode dispatches command bytes, while an open window treats `$10–$7F` as glyphs and `$80+` as subscript indexes. See the research reports. |
| Combat | `src/battle/` includes action dispatch, preparation, effects, scripts, records, character and display modules | A target-action path traces reject checks, target scripts, RNG draws, HP/MP/stat scaling, status rolls, clamping and defeat handling. It uses signed 16-bit deltas, a 24-bit multiply helper and explicit SNES carry/width behavior. Separate traces cover enemy/capsule randomized turn priority and the enemy effect-script record/target-resolution pipeline. The latter is not enemy action-selection policy. See `research/battle-target-action-arithmetic.md`, `research/battle-turn-order.md` and `research/battle-enemy-effect-scripts.md`. None establishes a complete formula or AI audit. | Trace remaining action-record producers and verify physical/magic/healing/status/critical/guard/multi-hit families, enemy action-selection conditions and concrete battle outcomes against ROM data/runtime |
| Items and equipment | `src/item/` includes inventory, consumption, equipment transfer, records and menu actions | Selected inventory/equipment paths are reconstructed | Prove all item effects, restrictions, overflow behavior and save serialization |
| Party and leveling | `src/party/` contains experience, level-up, equipment, capsule and status routines | Major data paths exist in source. Evidence separates five field scene ID cells, four menu members, four battle party IDs/records, a separately stored conditional capsule battle actor, and seven persistent character/capsule save entries. See `research/capsule-progression-party-size.md`. | Verify which systems populate `$0A7F` values `0–6` (none are explicit direct stores in the pinned C search), the practical visible follower cap and fifth scene ID's role, character growth tables, join/leave and progression edge cases |
| Capsule monsters | `src/party/capsule_*.c` covers selection, records, experience, feeding, abilities, forms and graphics | More than a placeholder subsystem; source reveals experience cap, form-dependent growth and ROM-table-driven food/ability paths. Exact table values and full progression equivalence are not established. | Validate full form/level transitions, feeding, stat growth, battle action and save behavior against data-bearing ROM/source |
| Ancient Cave | `src/cave/` includes entry/exit, grid, header, objects, random and reset routines | Floor-entry branch, generation order, grid/header record shapes, placement bounds, shared-RNG calls, entry snapshots, defeat reset and exit restore are source-traced. Details and limits are in `research/ancient-cave-lifecycle-generation.md`. | Recover ROM-backed floor-group, item, chest-threshold and decoration data; verify floor layouts, seeds, enemy/loot outcomes, transitions and persistence against runtime |
| Menus and side games | `src/menu/` includes card/board games and menu presentations; `src/item/` includes item menus | Many selected menu routines are represented | Audit all menus, input flows, cursor bounds, prices, payout and display edge cases |
| Graphics, animation, PPU | Field/world/battle graphics modules plus platform renderer and decomp runtime audit | Reconstructed and instrumented paths exist | Establish full asset tables, timing, all scenes, DMA/HDMA and frame-by-frame equivalence |
| Audio and SPC | `src/spc/` has driver, effects, mixer, music and voice modules; `docs/SPC_DRIVER.md` exists | Audio runtime is represented | Verify song/effect data, timing, reset/resume and exact PCM behavior across full game |
| Desktop port configuration | `src/main.c`, `docs/SETTINGS.md`, and platform host boot read/write `config.ini` and `keybinds.ini` | Host settings/default creation is separate from original game SRAM | Verify every setting and migration path; document which reset action affects config versus saves |
| Data tables and ROM layout | Memory map, bank configs, generated listings, manifests and importer scripts | Address/routine infrastructure exists; the inspected USA program listing omits non-code payload | Recover data-bearing table/map/text/music payloads from an authorized exact ROM or complete source |

## Coverage numbers

The older native-runtime audit reports 2,305 own native bindings among 2,568 known entries (89.76% of that inventory) for its own pinned revisions. This number is stale for the checkout pins listed above until reproduced. Even for the audit's revisions, that denominator is **not** all ROM routines, not gameplay-path coverage, not the percentage of executed work, and not a measure of equivalence. Do not report it as “89.76% of the game decompiled.”

The static assembly listing generator explicitly zero-fills graphics, text, maps and sound outside represented program code and states that its output cannot run the game. A C body or generated listing entry must not be treated as evidence that the full game can boot.

## Highest-priority gaps

1. Confirm the ROM artifact and checksum in a private authorized workspace; preserve the checksum and method without uploading the ROM.
2. Recover data bytes needed to resolve facing, event, map and battle tables.
3. Build a cross-reference between ROM tables, reconstructed C consumers and runtime state writes.
4. Trace all event/dialogue command families, resolve event call-frame/depth layout, and trace save/reset transitions.
5. Establish which combat, capsule and Ancient Cave branches are proved by source versus still hypothesis.
6. Run targeted original-ROM comparisons only when the exact authorized ROM and appropriate harness are present; record the exact revision and test scope.
7. Update this matrix as each evidence-backed report is added. No complete-coverage claim is justified yet.
