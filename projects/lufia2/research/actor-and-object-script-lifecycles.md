# Actor and object script lifecycles

This note preserves the bounded VM/lifecycle findings supplied by earlier work in this conversation. The reports should be rechecked against the pinned source before expanding their claims. Opcode labels are descriptive placeholders where the original operation name has not been established.

## Recorded findings

- The actor VM traversal has 40 actor slots; the object VM uses 32 object slots.
- Map rows are converted into pending object records. A spawn-ID pointer-table calculation chooses the associated script stream.
- Known caller families include map events, actor scripts, object scripts, area scripts, and text/dialogue flow.
- The object opcode index includes raw/unknown labels for operations whose semantics are not yet established.
- Claim, update, wake, and remove paths are distinct lifecycle stages. A claimed map record and a pending object reference are separate state, and should not be collapsed into one flag or inferred as interchangeable.
- The map-object condition table is reported at `$91:B8B5`; records are 3 bytes and terminated by `$FF`. A reported 64 saved-control checks use this table.

## Confidence and gaps

These are source-analysis findings, not proof that every map, actor, object, dialogue, or opcode is covered. No live ROM path was exercised during this continuation. Still open: exact layouts and sentinels for all script tables, full caller inventory, opcode semantics for unknown entries, timing/order dependencies, condition state persistence, and runtime validation across representative maps.

## Shared blocked-event slot latch

Rechecked the object-VM producer and actor-primary consumer for `$7E:1724/$7E:1725`. Object opcode `$1D` (`ObjectMarkBlockedEventObject`) stores the current `DP_SLOT_WORD_OFFSET`; in this object-VM context the record-offset helper derives it as `2 * DP_ACTOR_SLOT` and zeroes its high byte. Primary blocked-event handling computes `3 *` the stored word offset and indexes the bank-$91 table at `$8F2B`, producing effective byte offset `6 * object_slot`. Object interpolation also reads this latch as an index into the 32-entry `WRAM_OBJECT_FINE_X/Y` arrays. The evidence supports a shared object-slot-offset latch, not a map object ID or authored event ID.

A source-wide direct-reference search finds the `$1D` writer and the two described consumers, but no other symbol-named writer/reset. The documented map-event reset writes bank-$7F ranges beginning at `$D104`, not `$7E:$1724`; it therefore does not directly clear this latch. This does not rule out a bulk WRAM copy/clear or a separate hardware/startup initialization path. The table's actual row schema, valid-slot range and full reset/lifetime order remain open without tracing those wider writes and without ROM/runtime evidence.

The wider startup path is now bounded. `Lufia2RunBootSequence` calls `$80:8117` (`Lufia2SystemInitializeVideoMemory`) as its first child. That function sets DB to `$7E` and `ClearInitialRamRange(0,$DFF8)` writes zero to every byte `$7E:0000..$7E:DFFF` in eight-byte groups, so this boot initialization clears `$7E:1724/$7E:1725`. The map-install reset still does not clear it. Separately, `TransferFieldSaveBlocks` lists the game's field save/restore ranges; none includes `$7E:1724/$7E:1725`, so the field-state capture/restore helper does not preserve this latch. This is not a statement about emulator-wide host savestates, which capture a different state layer. After boot, map changes and ordinary file save/load, the field's next value depends on object opcode `$1D` and any unmodeled bulk writer; exact lifetime between these paths remains data/runtime dependent.

## Saved object-control application loop

`Lufia2FieldApplySavedObjectControls` (`$83:8728`) walks 64 indices from 0 through 63. For every index it calls `$83:8AC9` to query saved control state. A zero result skips the remaining work for that slot; a nonzero result restores the loop index and calls `$83:8848` followed by `$83:873F` to load/apply its control/initial-region path. The outer loop restores its index and terminates after index 63. `tools/field_saved_object_controls_test.c` exercises the actual loop with all slots empty and with synthetic active slots 0, 17, and 63, verifying all 64 queries, both follow-up calls for each active slot, order, and caller stack/DB. The fixture stubs the child bodies; it does not establish actual persisted controls, map-record contents, or visible results.

The `$83:8AC9` query is the object-bit test in the separate `$7F:D095` pool: it maps the loop ID to byte `id >> 3` and mask `BIT_TABLE[id & 7]`. Therefore this loop tests IDs `$00..$3F`, covering the first eight pool bytes. The field save transfer copies nine bytes, and source aliases byte 8 (`$7F:D09D`) to the last-movement-direction/facing state; the loop does not test IDs `$40..$47` in that byte. This establishes the distinction between the 64 object-control checks and the nine-byte persisted pool, but does not establish why the alias exists or which object-bit IDs authored data uses. The [object-bit pool report](object-bit-pool-boundary.md) records the reset and save/restore boundaries and their synthetic checks.

## Next verification

1. Reopen the named addresses and table consumers in the pinned decompilation and record file/function references.
2. Build an opcode-to-caller map with exact input/output state effects and unknown entries visible.
3. Trace one representative spawn, claim, wake, update, and removal sequence through map-record and pending-object state.
4. Test/save-state check only with original data or fixtures extracted from an authorized local ROM; do not fabricate missing rows.

## Field actor claim slot scan

`tools/field_claim_actor_slot_test.c` executes `Lufia2FieldClaimActor` with each of the 40 actor slots made the first eligible slot in turn. It checks slot selection, the `$FF→$FE` reservation marker, the claimed actor ID, state transition `$04→$22`, flag `$10`, leader-tile copy, and return PC/stack/banks. Fixtures seed the eligibility state and bytes in bank `$7E`; this verifies the allocator and initialization path, not an authored map caller or a successful push end-to-end.

## Shared object push continuation

`tools/field_push_allowed_claim_test.c` composes the actual shared pending-object push through its accepted return for all four cardinal direction bytes. Under a synthetic map-attribute `$80` allow fixture, it verifies actor slot 0 claim, the source-tile position, each expected destination probe, the destination `$08` mark, and return at `$80:DD85`. This demonstrates the local caller path through claim, actor primary-script load, map occupancy writes and action dispatch with synthetic source tables; it does not prove any authored map invokes this path.
