# Lufia II reconstruction project

This directory is the durable project record for the Lufia II SNES analysis and PC-port reconstruction work. It holds findings, evidence pointers, source revisions, progress, and open questions. It does not contain a ROM, extracted copyrighted assets, or a duplicate source checkout.

## Files

- [PROJECT_STATE.md](PROJECT_STATE.md) — current scope, verified status, limits, and next work.
- [COVERAGE.md](COVERAGE.md) — subsystem inventory, evidence available, and remaining gaps.
- [SOURCE_CHECKOUT.md](SOURCE_CHECKOUT.md) — exact upstream repositories and pinned revisions used by the local working copy.
- [research/contact-class.md](research/contact-class.md) — field-contact calculation and battle selector trace.
- [research/field-contact-event-flow.md](research/field-contact-event-flow.md) — field tick order, actor touch scan, battle transition, pending-event path and event-list start.
- [research/field-player-movement-collision.md](research/field-player-movement-collision.md) — player update order, map-cell probes, directional collision masks and actor occupancy.
- [research/field-map-transition-load.md](research/field-map-transition-load.md) — destination setup, map resource sections, header records and per-map event pointer initialization.
- [research/actor-and-object-script-lifecycles.md](research/actor-and-object-script-lifecycles.md) — 40-slot actor traversal and the separate primary, secondary and 32-slot object script dispatch/lifecycle paths.
- [research/audio-spc-command-and-data-paths.md](research/audio-spc-command-and-data-paths.md) — 65816 sound-port requests, resource upload, SPC command/timer execution, ARAM state and available verification limits.
- [research/reset-save-config.md](research/reset-save-config.md) — SNES reset, SRAM save records, and desktop INI behavior.
- [research/save-record-map.md](research/save-record-map.md) — outer SRAM slots and the packed inner save record.
- [research/field-event-vm.md](research/field-event-vm.md) — field-event VM state, dispatcher and representative opcode families.
- [research/dialogue-vm.md](research/dialogue-vm.md) — separate text/dialogue VM, script cursor, command families and open table/return-path questions.
- [research/capsule-progression-party-size.md](research/capsule-progression-party-size.md) — capsule progression arithmetic, ROM-table dependencies, and the distinction between four active party slots and seven persistent records.
- [research/party-experience-level-growth.md](research/party-experience-level-growth.md) — 24-bit party experience curve, level cap, fixed-point recurrence, and per-level stat gain limits.
- [research/party-base-and-derived-stat-arithmetic.md](research/party-base-and-derived-stat-arithmetic.md) — seven base-stat channels, member-indexed growth layout, modifier sums, one cap, and override fields.
- [research/inventory-equipment-transfer.md](research/inventory-equipment-transfer.md) — six equipment slots, packed inventory/count representation, compatibility-mask scan, and source-backed equip/unequip/swap state changes.
- [research/menu-item-spell-application.md](research/menu-item-spell-application.md) — menu item/spell setup order, target-check return convention, spell MP gate and consumption path.
- [research/ancient-cave-lifecycle-generation.md](research/ancient-cave-lifecycle-generation.md) — source-traced Ancient Cave floor generation, random calls, entry/reset/exit and known data gaps.
- [research/arek-intro-and-later-references.md](research/arek-intro-and-later-references.md) — source search for Arek references after the intro and limits caused by missing ROM-derived script data.
- [research/battle-target-action-arithmetic.md](research/battle-target-action-arithmetic.md) — target-action order, action-record fields, scaled RNG and 65816-width HP/MP arithmetic.
- [research/battle-turn-order.md](research/battle-turn-order.md) — enemy/capsule priority randomization, party priority path, shared RNG consumption and stable queue insertion.
- [research/battle-enemy-effect-scripts.md](research/battle-enemy-effect-scripts.md) — enemy target scanning, effect-script record initialization and the boundary between effects and enemy action policy.
- [research/battle-action-execution-pipeline.md](research/battle-action-execution-pipeline.md) — queued turn-record loading, action preparation and action-type dispatch; enemy choice policy remains open.
- [research/battle-script-vm.md](research/battle-script-vm.md) — battle script state, selected C opcode handlers, arithmetic and action fields; other opcodes run on LLE.
- [research/battle-encounter-loading.md](research/battle-encounter-loading.md) — normal and special encounter loading, record consumption order, six enemy slots and placement bounds.
- [research/battle-random-encounter-generation.md](research/battle-random-encounter-generation.md) — random group selection, party-count scaling, width filter, enemy-list shuffle and unresolved ROM table values.
- [research/battle-retained-state.md](research/battle-retained-state.md) — status-bit normalization, packed submenu choice transfer, and remaining encounter writeback.
- [research/battle-outcome-and-reward-gate.md](research/battle-outcome-and-reward-gate.md) — status-bit outcome predicates, result 0/1 branches, party cleanup and the result-zero reward gate.
- [research/battle-reward-distribution.md](research/battle-reward-distribution.md) — 24-bit reward caps, experience eligibility, capsule progression gate, gold and item reward flow.
- [research/shared-rng-seed-refill.md](research/shared-rng-seed-refill.md) — shared 55-byte RNG table, boot seeding, XOR refill, scaled draws and cross-system state implications.

## Working basis

The active working copy is `Cellenseres/Lufia2SNESRecomp`, with the companion static decompilation and SNES platform checkouts listed in [SOURCE_CHECKOUT.md](SOURCE_CHECKOUT.md). Keep source attribution and revision pins with any findings derived from those checkouts. This archive is separate from the CMS application code.

## Evidence labels

- **Verified** means directly supported by the cited source routine, generated listing, or repository metadata.
- **Hypothesis** means a plausible interpretation that still needs a confirming source path or controlled runtime observation.
- **Unknown** means the available material does not settle the point.

The project is not a complete decompilation or verified 1:1 port yet. Read [PROJECT_STATE.md](PROJECT_STATE.md) for what has and has not been established.
