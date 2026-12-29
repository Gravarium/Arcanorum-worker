# Battle script opcode and handler ledger

## Evidence and counting rules

This ledger separates three different things that should not be conflated:

1. Opcode IDs explicitly attached as comments to a `BATTLE_OP_*` handler constant in `src/battle/battle_script.c`.
2. Handler constants present in the C source without an opcode-ID comment.
3. Actual handler addresses present in the ROM table at `$85:B483`.

The C source is the current pinned source basis. `docs/DECOMP_STATUS.md` includes an October 2026 checkpoint that calls the table 93 routes and reports 59 recognized/native, 8 original BRK, and 26 nontrap gaps. The current source enum has 85 named handler constants, 80 with explicit opcode-ID comments and 5 without. Because the actual ROM table bytes are not available in this workspace, the reachability/count discrepancy cannot be reconciled here. Do not treat the number of source constants as the number of live table routes.

## Explicitly annotated opcode IDs

The following IDs are read directly from the enum comments. Names are source identifiers, not necessarily verified player-facing semantics.

| Opcode IDs | Source handler names |
| --- | --- |
| `00, 4F` | `END`, `END_FF` |
| `01, 03–0B` | `DISPATCH_ACTION`, `JUMP`, `JUMP_IF_F42E`, `RANDOM_JUMP`, `JUMP_IF_EQUAL`, `JUMP_IF_NOT_EQUAL`, `JUMP_IF_GREATER`, `JUMP_IF_LESS`, `JUMP_IF_GREATER_EQUAL`, `JUMP_IF_LESS_EQUAL` |
| `0C–12` | `SET`, `ADD`, `SUBTRACT`, `MULTIPLY`, `DIVIDE`, `RANDOM_SCALE`, `LONG_DIVIDE` |
| `13–1D` | `AVERAGE_TARGET_STAT`, `WRITE_TARGET_STAT`, `AVERAGE_LOCAL_STAT`, `AVERAGE_ACTOR_STAT` (`4E`), `AND`, `OR`, `XOR`, `ABS`, `NEGATE`, `SIGN`, `LEADER_ID`, `CLEAR_ACTION_WORK` |
| `1F–2B` | `SET_F45C`, `SET_F45E`, `MOVE_SETUP`, `MOVE_BY_STATS`, `STEP_SETUP`, `RECORD_WORD_BYTE`, `RECORD_BYTE_CLEAR`, `RECORD_BYTE_26`, `RECORD_BYTE_27`, `ACTION_1`, `ACTION_4`, `ACTION_6`, `ACTION_3` |
| `2E–30` | `ACTION_13`, `PARTY_FLAG_COUNT`, `SIDE_LEADER` |
| `32, 35–37` | `SELECT_BATTLERS`, `SET_0A62`, `SET_0A62_IF_F42E`, `JUMP_BACK` |
| `3C, 3E–46` | `EXTEND_JUMP`, `ACTION_11`, `ACTION_12`, `CALL`, `RETURN`, `WRITE_PARTY_BYTE`, `READ_PARTY_BYTE`, `JUMP_IF_PARTY_BYTE_ZERO` |
| `48–54` | `CLEAR_MESSAGE`, `WAIT_COUNTER`, `REPEAT_FRAMES`, `SHOW_POPUPS`, `SHOW_POPUPS_MODE`, `LIVING_MASK`, `AVERAGE_ACTOR_STAT`, `END_FF`, `F450_MASK`, `NORMAL_RESULT_FLAG`, `RESULT_FLAG`, `ACTION_9`, `ACTION_25` |
| `55–5C` | `UNSIGNED_DIVIDE`, `SET_TIMER`, `SCALE_ACTION`, `CLEAR_PARTY_MODIFIERS`, `CLEAR_ENEMY_MODIFIERS`, `FADE_VALUE`, `CLEAR_F8A5`, `ALTERNATE_ACTION` |
| `3F,40` | `JUMP_IF_CAPSULE_ABILITY`, `CAPSULE_ABILITIES` |

Some source identifiers above are listed in group ranges for compactness. Exact handler labels and addresses are in the enum itself; consumers should consult that code for one-to-one names.

## Handler constants without an inline opcode comment

- `STATUS_MESSAGE` → handler address `$85:B90B`
- `SPELL_ACTION` → `$85:BAA6`
- `SUMMON_ENEMY` → `$85:BB15`
- `PLAY_EFFECT` → `$85:BD54`
- `DISPLAY_MESSAGE` → `$85:BE06`

The upstream status notes explicitly identify `$85:BB15` as opcode `$2D` (summon). The likely neighboring IDs for the other four can be inferred from table order, but are left unassigned here until the actual table bytes or an explicit source annotation confirm them.

## IDs with no named handler constant

Within the 93-entry ID range `$00..$5C`, the eight IDs with no `BATTLE_OP_*` constant are:

`02, 31, 33, 34, 38, 39, 3A, 3B`.

Their count matches the eight original BRK routes in the historical status entry, but that count agreement alone does not prove the byte-to-BRK association. The other five IDs missing from the inline annotations have handler constants above. Keep them separate from the eight IDs with no named handler.

## Native dispatch and handoff

The VM switch has cases for the named handler constants and grouped helper routines. A table target that reaches the default path hands control to the low-level interpreter at `$85:B470`; this ledger does not relabel those handoffs as implemented native behavior. The 4096 dispatch budget also forces the handler value to zero and reaches the same handoff.

## Open reconciliation work

1. Obtain or derive a lawful fixture for the 93 16-bit handler-table entries at `$85:B483..$85:B53C`, record its identity/hash, and map each byte ID to its exact target.
2. Compare the table against current enum constants and the historical coverage checkpoint; update coverage counts only after this mapping.
3. Add explicit annotations for the five named constants only when target evidence confirms their opcode IDs.
4. Keep original BRK routes distinct from nontrap LLE handoffs and native cases.
