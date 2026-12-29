# Project state

Updated: 2026-12-29

## Goal

Build an evidence-backed, original-behavior PC reconstruction of Lufia II from the available source checkouts and user-authorized references. The intended scope includes startup and main loop, maps and movement, events/dialogue, battle, characters/enemies, items/equipment, capsule monsters, menus/saves, rendering/audio, random-number and arithmetic behavior, and Ancient Cave generation.

This project is **in progress**. A complete decompilation, full-system reconstruction, 1:1 equivalence, and complete runtime-path coverage have not been established.

The durable record is being maintained in the separate `projects/lufia2/` folder of `Gravarium/Arcanorum-worker`. Current archive work is on branch `codex/lufia2-audit-20261229`, in draft PR #32. It is not merged.

## Available material

- A local working checkout of `Cellenseres/Lufia2SNESRecomp` at the revision in [SOURCE_CHECKOUT.md](SOURCE_CHECKOUT.md).
- Its pinned static decompilation and SNES platform submodules.
- A generated USA assembly listing and C routines for selected native 65816 paths.
- Existing project scripts and source modules for field/contact, actor actions, battle, rendering/runtime and Ancient Cave contracts.
- Public repository metadata and source files as evidence for the findings recorded here.

The checkout is a reconstruction/recompilation project, not the original game's source code. Generated C/assembly may represent only selected routines or reconstructed behavior.

## Verified in this snapshot

- In `field_actor_contact.c`, `PublishActorContact` derives a direction from player/actor tile coordinates and uses 8-bit facing-table lookups before storing the contact class at WRAM `$7FF8A1`.
- The same routine writes contact mode/source to `$7FF8A3` and actor resource slot (actor ID - `$50`) to `$7FF8A4`.
- `BattlePrepareOpening` reads the class only if source `$7FF8A3` is zero. Values `$7F`, `$80`, `$3F`, and `$BF` have distinct battle formation/control effects; `$3F` and `$BF` also take a 1-in-2 random branch. The facing-table bytes that produce these classes remain unavailable.
- The generated USA listing contains references to `$83B9FE,X` and `$83B9F6,X`, but in the inspected region it does not contain table payload bytes. This listing alone therefore does not identify the concrete table values.
- `Lufia2ResetSystem` disables the video/transfer interrupts and resets CPU state, but contains no SRAM clear. The boot sequence validates four save records, indexes them from 3 down to 0, checks header high bits and checksums, and calls the clear-file path for invalid records.
- Outer SRAM slots are 0x800 bytes at offsets `file_index << 11`. The inner state packer builds a 0x435-byte record at `$7E:3BC8` with its checksum at `$7E:3FFD`. The report maps explicit field-state, packed-item-count, seven-character, capsule, and submenu spans while leaving unknown field names open.
- The desktop port's `EnsureDefaultConfig("config.ini")` creates defaults only when the file is absent. This file is host configuration, separate from original game SRAM; details are in [research/reset-save-config.md](research/reset-save-config.md).
- The source checkout describes `program_listing.py` as producing an image with only program code filled and graphics, text, maps, and sound zeroed; it says that image cannot run the game.
- The field-event VM uses a separate handler table at `$80:E5A4`, 8 timer slots, a 4096 per-tick opcode accounting limit, and distinct state for flags, variables, points and cursor pointers. See [research/field-event-vm.md](research/field-event-vm.md). Its call routine scans tagged ten-byte frames and overwrites frame 0 if no free tag remains; the last candidate frame overlaps the call-depth array, so safe capacity remains unresolved.
- The text/dialogue VM is a separate interpreter at `$80:9CB8`, with cursor `$09B7/$09B9`, goto base `$099E/$09A0`, and handler table `$80:CA14`. A separate report records supported command families and open full-table/subscript-return work: [research/dialogue-vm.md](research/dialogue-vm.md). The text stream's mode split is now source-traced: with the window inactive it dispatches command bytes; with the window active, low bytes remain commands, `$10–$7F` are glyphs, and `$80+` select subscripts.
- The field trigger report traces timer step → contact gating/actor scan → event-start gate → event-list startup, plus the shared `$83:83EB` battle transition and its post-battle event-list handoff: [research/field-contact-event-flow.md](research/field-contact-event-flow.md). Quest-specific map/NPC data still cannot be linked without its script/list payload. The trigger byte at `$7F:D0A3` is also an unresolved alias: trigger code tests it as a nonzero gate, while the memory map calls it the second claimed-actor byte and leader interaction and object-push paths write 1 and `$20`, actor claiming copies a caller byte, and reset paths write `$FF` there.
- **Open source-layout contradiction:** the event header's “13 x 10 bytes” call-frame comment and offsets overlap the per-slot depth bytes at `$7F:D4E6`; the memory-map catalog instead describes 32 four-byte records cleared up to `$7F:D4E5`. The actual frame capacity/extent is unresolved and is not reported as verified.
- **Capsule progression and party storage:** [research/capsule-progression-party-size.md](research/capsule-progression-party-size.md) distinguishes five field scene ID cells, four active menu members, four battle party IDs/records, a separate conditional capsule battle-record/turn path, and seven persistent character/capsule save entries. The report traces the 3-byte capsule experience cap, level-98 branch, four-byte step/multiplier path, six form-dependent stat-growth channels, feeding/evolution table lookups and ability masks. Battle setup disables the capsule pointer when `$0A7F == $FF`; nonnegative values leave it enabled, and the battle-result path does not take its high-bit skip. Value `7` gates bulk capsule work across seven saved IDs and is toggled by a menu scene-mode path. The pinned source search found direct stores of `$FF` and `7`, but no explicit direct store of `0–6`; indirect/native writes are not excluded. Field actor rebuild loops over five scene IDs and creates an actor for each non-`$FF` entry, but the ID composition and visible follower limit remain unresolved. ROM table values and valid capsule form domains are also unresolved.
- **Ancient Cave:** [research/ancient-cave-lifecycle-generation.md](research/ancient-cave-lifecycle-generation.md) traces floor 99 exit selection, floor-group indexing, generation order, grid/header record sizes, room/link limits, item-list filters, object/chest caps, shared-RNG usage, entry snapshots, defeat reset and exit restore from the pinned decomp source. Floor-group/table payloads, exact chest thresholds, reproducible layouts, enemy/loot outcomes and runtime equivalence remain unknown.
- **Battle target arithmetic:** [research/battle-target-action-arithmetic.md](research/battle-target-action-arithmetic.md) maps target-action fields and source-order through rejection, scripts, RNG, scaling, status and application. The report traces `$85:D025` action-bias writes, script opcode `$20` writes to `$F45E/$F460`, and opcodes `$21/$23` writes to HP delta/variance `$F462/$F464`, alongside the shared scaled RNG, 24-bit multiply, four-bit HP product shift and HP/MP clamps. ROM-backed battle scripts and record-offset tables, remaining producers and full formula families remain open.
- **Battle turn order:** [research/battle-turn-order.md](research/battle-turn-order.md) traces six enemy slots and a separate capsule turn through randomized base+bonus priority; party turns use direct base+bonus in the traced producer. It documents spread factor 13, a range derived from the 16×8 product, two random-fraction calls (six shared RNG draws), a three-byte queue record, 12-entry storage, and stable descending insertion. Exact ordering with concrete seeds and all battle queue callers remain unverified.
- **Enemy effect scripts:** [research/battle-enemy-effect-scripts.md](research/battle-enemy-effect-scripts.md) traces the `$81:940E` enemy target scan, 11-byte record stride, target-table branch at `$96:FFEC`, child resolver/script calls, active effect-script record initialization and 12-record clear path. This is the effect-record pipeline, not the policy that chooses enemy actions; AI tables and ROM values remain unverified.
- **Battle action execution:** [research/battle-action-execution-pipeline.md](research/battle-action-execution-pipeline.md) traces the three-byte turn queue into turn/action record copying, action preparation, staged script/item branches, and five-bit action-type dispatch. It locates pointer tables at `$85:9EEC` and `$81:A867`, but the table payloads and producer of enemy action choices remain unresolved.
- **Battle script VM:** [research/battle-script-vm.md](research/battle-script-vm.md) traces the `$85:B452` interpreter, 24-bit script cursor, global/per-battler variables, control flow, arithmetic/RNG, selected record/effect handlers, subscript call/return, and 4096-step dispatch guard. The source explicitly says other opcodes run on LLE; the C reconstruction is a handler subset, not a complete opcode port. ROM script payloads and concrete enemy policy remain open.
- **Encounter loading:** [research/battle-encounter-loading.md](research/battle-encounter-loading.md) traces ordinary field-encounter rows and the `$FF` special-encounter source branch, including six enemy slots, group counting, dimension lookups, normal placement, explicit special X/Y positions, and reward/flag read order. The table payloads and field meanings remain unknown.
- **Random encounter generation:** [research/battle-random-encounter-generation.md](research/battle-random-encounter-generation.md) traces the `$81:839F` generator's four-word table read, candidate compaction, party-count lookup, shared-RNG calls, width threshold `$19`, six-slot expansion/shuffle, flag construction and output write. Encounter table values and concrete formations remain unknown.
- **Retained battle state:** [research/battle-retained-state.md](research/battle-retained-state.md) traces seven character status words masked by `$FFFA`, capsule status clearing, packed submenu choice transfer (7-byte live/4-byte saved records), and remaining-enemy writeback for raw battle-source values other than `1` and `$FF`. Field meanings and call timing remain open.
- **Battle outcomes and rewards:** [research/battle-outcome-and-reward-gate.md](research/battle-outcome-and-reward-gate.md) traces the four-party/six-enemy checks using `BATTLE_STATUS_DOWNED = $04`, result values 0/1, and party cleanup on result 1. [research/battle-reward-distribution.md](research/battle-reward-distribution.md) documents the result-zero transition and reward gate, 24-bit totals capped at 9,999,999, party/capsule experience eligibility and gold/item flow. Full post-battle ordering, table inputs and runtime behavior remain open. Character status normalization retains the same downed bit via mask `$FFFA`; bit 0's meaning remains unknown.
- **Party experience and growth:** [research/party-experience-level-growth.md](research/party-experience-level-growth.md) traces the 24-bit experience curve, 98 threshold cap/9,999,999 value, 99 character-level cap, bank-`$97` factor rows and eight-level factor changes, plus per-level random stat gains and correction boundaries. [research/party-base-and-derived-stat-arithmetic.md](research/party-base-and-derived-stat-arithmetic.md) adds seven member-indexed base-stat channels, the growth-table row/scale path, derived word sums, the `$33` cap at 199, and `$29/$2B` override paths. Its equipment trace follows six slots, item IDs masked to nine bits, the bank-`$96:$CF69` item pointer table, the 9-byte fixed item header plus four optional-word mask bytes, and seven modifier words at `WRAM_RECORD_BUFFER + $1E`; a seven-record rebuild then recomputes derived totals. Channel names, exact per-item masks/payloads, and every equipment-modifier caller remain unresolved.
- **Shared RNG:** [research/shared-rng-seed-refill.md](research/shared-rng-seed-refill.md) traces the 55-byte table, 21-step seed fill, three lagged-XOR seed refills, first-draw wrap refill, scaled-byte multiply and a boot path that seeds with `$96` only on the matching sound-signature branch. Alternate branch initialization and game-wide call order remain open.
- **Arek references:** [research/arek-intro-and-later-references.md](research/arek-intro-and-later-references.md) records that the checked source/docs name an Arek Daos Shrine, but no later named Arek character/dialogue/trigger or unused resource was found in indexed text sources. The intro has a native scene path at `$80:92A4`; the repository excludes ROM-derived text/script payload, so absence of packed or numeric-ID references is not established.

## Not verified yet

- Exact values stored in the contact-facing tables and which orientations yield the known selector values.
- All reachable field event/dialogue scripts and their complete state transitions, including resolution of the call-frame/depth overlap.
- Complete combat formulas and every enemy AI path; the traced target-action path does not resolve all action-record producers or conventional hit-chance semantics.
- Complete capsule-monster progression, exact party-size rules across all modes, semantic names for every saved byte, Ancient Cave table values and runtime outcomes, and all region-specific differences.
- Whether Arek has any further appearance or unused asset/trigger in ROM-derived text, map, actor, or event data. The checked source search is not sufficient to rule this out.
- Full audio behavior and exact hardware timing.
- Runtime coverage against the exact USA ROM and equivalence of the PC port to the original.

## Builds and tests

- `cmake --build build/linux --parallel 2` completed successfully against the existing Release configuration.
- `ctest --test-dir build/linux -N` reported zero configured tests. `ctest --test-dir build/platform-tests -N` also reported zero tests.
- A separate platform smoke-test configure was attempted with `SNESRECOMP_PLATFORM_BUILD_TESTS=ON`; configuration stopped because SDL3 development package/config files are unavailable. No packages were installed.
- No ROM-backed runtime test or exact-ROM checksum verification was performed. No `.sfc`/`.smc` file was present under `/workspace`.
- GitHub reports no status checks for the current PR head.

The successful host build is not evidence of in-game equivalence. The CTest directories with zero tests are not test passes.

## Next work

1. Recover the actual facing table bytes from an authorized ROM or complete data-bearing disassembly and compute all 16 player/actor orientation pairs.
2. Trace the nonzero-source encounter path and verify how encounter type and actor resource are assigned.
3. Reconcile all inner and outer save-format fields with the exact source addresses and complete restore order; verify with ROM-backed fixtures when available.
4. Resolve the event call-frame/depth extent conflict from the native listing and all read/write/clear sites; trace dialogue subscript returns and fill out the unnamed text handler table entries.
5. Continue source-grounded audits of combat, capsule monsters and Ancient Cave, preserving the distinction between pinned-source facts and absent ROM-table/runtime evidence.
6. Reconcile report revisions against the exact pinned source commits before reusing prior measurements or claims.
