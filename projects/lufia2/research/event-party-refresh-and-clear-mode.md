# Field event party refresh and clear-mode handlers

## Scope and evidence

This report maps the source handlers `EVENT_OP_REFRESH_PARTY` (`$80:D5BC`) and `EVENT_OP_REFRESH_PARTY_CLEAR_MODE` (`$80:D5EB`). These values are handler addresses in the C model, not confirmed script opcode bytes. Both constants lack byte-ID annotations, and the original `$80:E5A4` dispatch table is unavailable in this workspace.

Relevant source:

- `upstream/Lufia2SNESRecomp/lib/lufia2-decomp/src/field/field_event_actor_refresh.c`
- `upstream/Lufia2SNESRecomp/lib/lufia2-decomp/src/actor/actor_slots.c`
- `upstream/Lufia2SNESRecomp/lib/lufia2-decomp/src/field/field_sprites.c`
- `upstream/Lufia2SNESRecomp/lib/lufia2-decomp/src/system/dp_scratch.h`

## Shared refresh sequence

`RunRefreshOpcode` routes both handlers to `EventRefreshParty`. Neither handler reads a script operand. The refresh routine:

1. Saves Y, the direct-page actor-slot byte, and `WRAM_ACTOR_STATE`.
2. Sets bit 0 in `WRAM_ACTOR_STATE` for the update sequence.
3. Calls `$83:BB93` (`Lufia2UpdateActorSlots`) to run actor-slot update work.
4. Calls `$83:A21A` (`Lufia2FieldActorSprites`) to rebuild field actor sprites/OAM.
5. Restores the saved `WRAM_ACTOR_STATE` and actor-slot byte.
6. Calls `$83:AB4F` (`Lufia2ActorSetRecordOffsets`) and restores Y.

Thus the actor-state bit is a temporary input around slot/sprite refresh; the routine explicitly restores the previous byte after those children return. The actor-slot and sprite routines can hand off or unwind, so the complete synchronous sequence is only established when those calls return normally.

## Clear-mode difference and `$72` lifetime

Before the shared sequence, `EVENT_OP_REFRESH_PARTY_CLEAR_MODE` loads mask `$01` and uses TRB (`OpTestBits(..., set=0)`) on direct-page byte `$72`; this clears bit 0 and preserves the other bits. `EVENT_OP_REFRESH_PARTY` does not perform that pre-clear.

The actor-sprite routine later reads bit 0 of direct-page `$72` after its OAM walk. When that bit is clear at that point, it writes `$80` to `$72`; when it is set, that write is skipped. The NMI upload service identifies `$72` as the OAM request byte, treats either bit `$40` or `$80` as pending, starts OAM DMA for a pending request, then acknowledges by clearing bit 7 while preserving other bits. Thus a clear bit 0 at the end of sprite rebuilding causes a fresh `$80` OAM-upload request. `REFRESH_PARTY_CLEAR_MODE` clears bit 0 before rebuilding and can force this request if actor-slot work leaves that bit clear; ordinary refresh does not ensure that condition. The actor-slot child may change `$72` before the sprite routine reads it, so the handler's entry write alone does not prove the final request on every path. The code does not assign a user-facing name to bit 0.

## Confirmed and unresolved

**Confirmed from pinned source:** no script operand is read by these handlers; both use the same actor-slot/sprite/record-offset sequence; `REFRESH_PARTY_CLEAR_MODE` clears DP `$72` bit 0 before that sequence; actor-state bit 0 and the actor-slot byte are saved/restored; `$83:A21A` turns a clear bit 0 into an `$80` OAM request after its OAM loop; and the NMI service consumes/acknowledges that request.

`tools/event_party_refresh_clear_mode_test.c` now calls both actual source entry functions with synthetic child returns. In both cases it confirms the child order `$83:BB93` → `$83:A21A` → `$83:AB4F`, actor-state bit 0 set during the first two children and restored afterward, saved actor-slot restoration, and balanced stack/width state. With DP `$72` seeded to `$A7`, ordinary refresh passes `$A7` through; clear-mode refresh passes `$A6` through. The children are boundary stubs, so this isolates the two handler paths and does not model actor-slot work, the sprite/OAM loop, or any child's own mutation of `$72`.

**Unresolved:** script opcode byte IDs; authored use and caller contexts; named intent of DP `$72` bit 0; mutations by every child across all continuation paths; map-specific actor contents; and original-ROM/runtime sprite behavior. No ROM-backed event script or runtime trace was available.
