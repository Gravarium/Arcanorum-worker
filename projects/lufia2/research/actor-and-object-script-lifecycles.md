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

## Next verification

1. Reopen the named addresses and table consumers in the pinned decompilation and record file/function references.
2. Build an opcode-to-caller map with exact input/output state effects and unknown entries visible.
3. Trace one representative spawn, claim, wake, update, and removal sequence through map-record and pending-object state.
4. Test/save-state check only with original data or fixtures extracted from an authorized local ROM; do not fabricate missing rows.
