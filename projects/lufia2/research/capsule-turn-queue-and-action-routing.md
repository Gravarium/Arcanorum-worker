# Capsule combat turn queue and action routing

This report follows a bounded source-level Capsule combat path from turn scheduling to the Capsule action handler and its message lookup. It complements [Capsule monster battle link and turn](capsule-monster-battle-link-and-turn.md). It does not claim that every Capsule action, target rule, or original-ROM runtime case is resolved.

## Evidence basis

The functions are in the pinned `Cellenseres/Lufia2SNESRecomp` checkout and its `Lufia2Decomp` submodule, recorded in [SOURCE_BASIS.md](../SOURCE_BASIS.md). This is reconstructed source, not recovered original C. The current workspace has no fresh commercial ROM dump for byte-level comparison.

Relevant files:

- `lib/lufia2-decomp/src/battle/battle_turn_order.c`
- `lib/lufia2-decomp/src/battle/battle_turn_queue.c`
- `lib/lufia2-decomp/src/battle/battle_actions.c`
- `lib/lufia2-decomp/src/battle/battle_action_dispatch.c`
- `lib/lufia2-decomp/src/battle/battle_special_actions.c`
- `lib/lufia2-decomp/src/battle/battle_action_records.c`
- `lib/lufia2-decomp/src/battle/battle_indexed_message.c`
- `src/decomp_bridge/actor_bridge.c`

## Confirmed source facts

1. **Eligibility and queue insertion.** `Lufia2BattleQueueCapsuleTurn` reads `WRAM_BATTLE_CAPSULE_RECORD`. It queues only when that pointer is nonzero and the battler status passes `BattlerCanTakeTurn` (the `BATTLE_STATUS_NO_TURN_MASK` test). It computes randomized priority, stages actor marker `BATTLE_ACTOR_CAPSULE = 0x10`, and calls the shared insertion routine.
2. **Queue record.** `BattleInsertTurnBody` inserts a three-byte record: one actor byte and a 16-bit priority. Its scan stops when the existing priority is lower than the staged priority. Equal priorities are passed by the scan, so their relative insertion is stable. This source path describes ordering, not the distribution of random priority values.
3. **Turn consumption.** `Lufia2BattleExecuteTurns` walks the three-byte queue until the empty marker, stages the selected actor through the action preparation path, and advances unless a child signals that battle processing should stop. The bridge registers it at guest address `$81:890A`.
4. **Action dispatch.** `Lufia2BattleDispatchAction` reads the staged action type, masks it to five bits, doubles it, and indexes the handler table at `$81:A867`. The table entry for `$81:AD3B` dispatches to `Lufia2BattleCapsuleAction`; the bridge registers that handler at the same guest address.
5. **Capsule-specific guard and message lookup.** `Lufia2BattleCapsuleAction` checks that the staged actor byte equals `0x10`; otherwise it returns through the handoff at `$81:AD8C`. It takes the 16-bit action parameter from offset +8 and calls `Lufia2CapsuleActionRecordPointer`. That helper doubles the parameter, reads a 16-bit offset from `$97:F63B + 2*parameter`, and adds `$F63B` to form an address in bank `$97`. The handler dereferences that address as a 16-bit value and pushes both bytes. It pulls the low byte first and passes it to `$85:95C6` (`Lufia2BattleLoadIndexedMessage`). That routine accepts values 0–77, indexes the bank `$A5` table at `$DF00`, copies the selected NUL-terminated message to the text buffer, and sets the battle message count to 1. After the call, the handler pulls the remaining high byte and writes the resulting byte to WRAM `$7E:1262` (`WRAM_PALETTE_FADE` in the address map). The action-effect and presentation routines name this same byte `ACTION_EFFECT_ID`: `$81:B139` reads it, skips effect playback when it equals `$FF`, and calls the effect routine for other values; `$81:B08A` also branches on the special value `$72`. Thus the high byte is used as an effect ID/control value. Its complete value meanings are still unknown.
6. **Shared action/effect calls.** After message lookup, the Capsule handler calls shared battle message/action routines and then the shared effect runner at `$81:B057`. The source trace does not decode the full effect record or target/effect contract.
7. **Parameter provenance boundary.** The Capsule turn-queue routine stages actor marker `$10` and the computed 16-bit priority before calling the shared queue insertion; it does not write an action parameter in that routine. The Capsule handler later reads its 16-bit parameter from `WRAM_BATTLE_ACTION_WORK + 8`. Party-command code separately writes spell/item/IP/attack parameters into `WRAM_BATTLE_STAGED_ACTION + 6`, and the party action publisher copies selected staged words into action-record storage. The inspected paths do not establish which producer writes the Capsule handler's parameter for a Capsule turn.

## Bounded flow

```text
capsule record pointer + status eligibility
  -> randomized priority and actor marker $10
  -> shared 3-byte turn queue
  -> turn executor / action preparation
  -> action type masked to 5 bits -> handler table $81:A867
  -> capsule handler $81:AD3B, actor guard $10
  -> parameter -> offset entry at $97:F63B
  -> looked-up 16-bit value: low byte -> indexed message at $85:95C6 / $A5:$DF00
  -> remaining high byte -> WRAM $7E:1262 action-effect ID/control
  -> shared action/effect execution
```

## Inferences and unknowns

- The flow confirms a Capsule actor can be queued and that a Capsule-specific action handler exists. It does not show that every table action type is reachable or identify a complete move set.
- The Capsule-specific producer for the 16-bit action parameter is not established. The turn-queue routine only stages actor and priority, and party-menu parameter producers do not prove the Capsule turn's source.
- The allowed parameter range, raw offset values, resulting message IDs/text, and all referenced source table bytes are not enumerated in this workspace.
- The source shows the looked-up word's low-byte message use and high-byte effect-ID/control use. The full value meanings, target selection, damage/effect formulas, random draws, and complete Capsule-specific message mapping remain open.
- No emulator or original-ROM run was performed for this bounded trace.

## Reproduction

At the revisions listed in [SOURCE_BASIS.md](../SOURCE_BASIS.md), inspect the function definitions and bridge registrations above. This evidence is static source inspection; no test result is implied.
