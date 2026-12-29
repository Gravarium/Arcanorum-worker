# Capsule combat turn queue and action routing

This report follows one source-level Capsule combat turn from queue insertion through action-handler dispatch. It complements [Capsule monster battle link and turn](capsule-monster-battle-link-and-turn.md), which maps the battle pointer and state producers. It does not claim that every capsule action, target rule, or original-ROM runtime case is resolved.

## Evidence basis

The functions below are in the pinned `Cellenseres/Lufia2SNESRecomp` checkout and its `Lufia2Decomp` submodule, as recorded in [SOURCE_BASIS.md](../SOURCE_BASIS.md). This is reconstructed source, not recovered original C. The current workspace has no fresh commercial ROM dump for byte-level comparison.

Relevant files:

- `lib/lufia2-decomp/src/battle/battle_turn_order.c`
- `lib/lufia2-decomp/src/battle/battle_turn_queue.c`
- `lib/lufia2-decomp/src/battle/battle_actions.c`
- `lib/lufia2-decomp/src/battle/battle_action_dispatch.c`
- `lib/lufia2-decomp/src/battle/battle_special_actions.c`
- `lib/lufia2-decomp/src/battle/battle_action_records.c`
- `src/decomp_bridge/actor_bridge.c` (guest entry-point registration)

## Confirmed source facts

1. **Eligibility and queue insertion.** `Lufia2BattleQueueCapsuleTurn` reads the capsule battle-record pointer from `WRAM_BATTLE_CAPSULE_RECORD`. It queues only when the pointer is nonzero and the battler status passes `BattlerCanTakeTurn` (the `BATTLE_STATUS_NO_TURN_MASK` test). It computes randomized priority, stages actor marker `BATTLE_ACTOR_CAPSULE = 0x10`, and calls the shared insertion routine.
2. **Queue record.** `BattleInsertTurnBody` inserts a three-byte record: one actor byte and a 16-bit priority. Entries are ordered by the priority comparison; the scan stops when the existing priority is lower than the staged priority. Equal priorities are passed by the scan, so their relative insertion is stable. This source path describes queue ordering, not the distribution of random priority values.
3. **Turn consumption.** `Lufia2BattleExecuteTurns` walks the three-byte queue until the empty marker, stages the selected actor through the action preparation path, and advances to the next record unless the child flow signals that battle processing should stop. The bridge registers this routine at guest address `$81:890A`.
4. **Action dispatch.** `Lufia2BattleDispatchAction` reads the action type from the shared battle action work record, masks it to five bits, doubles it, and indexes the handler table at `$81:A867`. The table entry for `$81:AD3B` dispatches to `Lufia2BattleCapsuleAction`. The bridge registers that handler at `$81:AD3B`.
5. **Capsule-specific handler guard.** `Lufia2BattleCapsuleAction` checks the staged actor byte equals `0x10`; otherwise it hands control back at `$81:AD8C`. It uses the 16-bit action parameter at offset +8 to call `Lufia2CapsuleActionRecordPointer`. That helper returns the address of a 16-bit offset entry in bank `$97`; the handler dereferences the entry and passes its low byte to `$85:95C6` (`Lufia2BattleLoadIndexedMessage`). That routine accepts indices below 78 and copies the selected NUL-terminated message from the bank `$A5` table at `$DF00` into the text buffer. The capsule handler then calls shared message/action routines and the effect runner. This establishes a message-index path; it does not by itself decode the effect's full data contract.
6. **Action-record addressing.** `Lufia2CapsuleActionRecordPointer` uses the 16-bit action parameter as an index into 16-bit offsets at `$97:F63B), then adds that table base to the selected offset. This confirms the pointer construction, but does not decode all record fields or establish which parameter values occur in play.

## Bounded flow

```text
capsule record pointer + status eligibility
  -> randomized priority and actor marker $10
  -> shared 3-byte turn queue
  -> turn executor / action preparation
  -> action type masked to 5 bits -> handler table $81:A867
  -> capsule handler $81:AD3B, actor guard $10
  -> action parameter -> offset table $97:F63B
  -> shared message/effect execution
```

## Inferences and unknowns

- The flow proves a capsule actor can get a queued turn and that a capsule action handler exists. It does **not** prove that every capsule action type is reachable or identify the complete move set.
- The complete mapping from queue actor marker to the populated action work record is distributed across child calls and record producers. This report does not claim a fully resolved argument/record contract for every action.
- Raw `$97:F63B` offset values, which action parameters are reachable, the referenced message IDs/text, target selection, damage/effect formulas, random draws, and the complete capsule-specific message mapping remain to be extracted or validated.
- No emulator or original-ROM run was performed for this bounded trace.

## Reproduction

From the checkout at the revisions in [SOURCE_BASIS.md](../SOURCE_BASIS.md), inspect the function definitions and bridge registrations named above. The evidence is static source inspection; no test result is implied.
