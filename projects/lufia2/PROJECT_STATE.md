# Project state

Updated: 2026-12-29

## Goal

Build an evidence-backed, original-behavior PC reconstruction of Lufia II from the available source checkouts and user-authorized references. The intended scope includes startup and main loop, maps and movement, events/dialogue, battle, characters/enemies, items/equipment, capsule monsters, menus/saves, rendering/audio, random-number and arithmetic behavior, and Ancient Cave generation.

This project is **in progress**. A complete decompilation, full-system reconstruction, 1:1 equivalence, and complete runtime-path coverage have not been established.

## Available material

- A local working checkout of `Cellenseres/Lufia2SNESRecomp` at the revision in [SOURCE_CHECKOUT.md](SOURCE_CHECKOUT.md).
- Its pinned static decompilation and SNES platform submodules.
- A generated USA assembly listing and C routines for selected native 65816 paths.
- Existing project scripts and source modules for field/contact, actor actions, battle, rendering/runtime and Ancient Cave contracts.
- Public repository metadata and source files as evidence for the findings recorded here.

The checkout is a reconstruction/recompilation project, not the original game's source code. Generated C/assembly may represent only selected routines or reconstructed behavior.

## Verified in this snapshot

- In `field_actor_contact.c`, `PublishActorContact` derives a direction from player/actor tile coordinates and uses 8-bit facing-table lookups before storing the contact class at WRAM `$7FF8A1`.
- The same routine writes contact mode to `$7FF8A3` and actor resource slot (`actor ID - $50`) to `$7FF8A4`.
- The actor flag test at mask `$10` selects the `$FF` contact-class path; otherwise a second facing-table result is added.
- The generated USA listing contains references to `$83B9FE,X` and `$83B9F6,X`, but in the inspected region it does not contain table payload bytes. This listing alone therefore does not identify the concrete table values.
- The source checkout itself explicitly describes `program_listing.py` as producing an image with only program code filled and graphics, text, maps, and sound zeroed; it says that image cannot run the game.

## Not verified yet

- Exact values stored in the contact-facing tables and the full mapping from contact class to every battle/event behavior.
- All reachable field event/dialogue scripts and their complete state transitions.
- Full combat formulas and every enemy AI path.
- Complete capsule-monster progression, party-size rules, save/reset persistence, Ancient Cave generation, and all region-specific differences.
- Full audio behavior and exact hardware timing.
- Runtime coverage against the exact USA ROM and equivalence of the PC port to the original.

## Tests and builds

No build or runtime test was run as part of this archive update. The current local workspace did not contain the user-provided ROM, so no ROM checksum or ROM-backed execution could be performed in this snapshot. Do not treat generated source or a successful host build as proof of in-game equivalence.

## Next work

1. Confirm the full source URLs and pinned revisions from the local submodule metadata; the repo URLs are recorded in [SOURCE_CHECKOUT.md](SOURCE_CHECKOUT.md).
2. Continue static tracing from field contact dispatch into the caller and battle/event consumers.
3. Find the facing-table payload in a complete ROM-backed or complete disassembly source; if unavailable, keep the numeric mapping explicitly unknown.
4. Add focused, source-linked reports for each system, then build/test the project only when the required ROM and environment are available.
5. Keep a coverage matrix with evidence path, confidence, dependencies, and open runtime questions for each subsystem.
