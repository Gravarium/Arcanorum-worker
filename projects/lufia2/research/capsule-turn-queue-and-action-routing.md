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
7. **Turn-record selection for Capsule marker.** The turn executor keeps the dequeued actor byte in A when it calls `$85:CDAA` (`Lufia2BattleLoadTurnRecord`). That loader calls `$85:CDFA` (`Lufia2BattleActionRecordPointer`) and copies 12 bytes from `$7F:0000 + X` into the direct-page pointer at `$B5`. For input `$10`, the selector's right-shift loop reaches the first set bit at index 4; the actor-side base remains zero because bit 7 is clear. It doubles index 4 and reads the 16-bit offset at `$85:9EEC + 8`, which becomes X for the record copy. The action-record loader at `$85:CDD0` uses the same selector and copies a 12-byte record through DP `$B8`. Thus the Capsule queue marker selects record-table entry 4 in the source-level selector. The offset value and bytes at that selected record are not present in the code-only listing used here.
8. **Parameter provenance boundary.** The Capsule turn-queue routine stages actor marker `$10` and computed priority before shared queue insertion; it does not write the action parameter there. The Capsule handler later reads its 16-bit parameter from `WRAM_BATTLE_ACTION_WORK + 8`. Party-command code separately writes spell/item/IP/attack parameters into `WRAM_BATTLE_STAGED_ACTION + 6`, and the party action publisher copies selected staged words into action-record storage. The selected Capsule turn-record slot is known, but the inspected paths do not establish which runtime producer fills the slot's 12-byte record or the exact parameter value it supplies.

### Capsule effect sentinel and shared presentation runner

The high byte of the selected `$97` word is not copied unchanged for every value: `$00` is translated by the Capsule handler to `$FF`, while tested nonzero inputs `$01`, `$72`, and `$F0` pass through. The shared `$81:B139` effect runner uses `$FF` as a control sentinel. It runs popup preparation with A=`$01`, optionally runs effect `$9A` when target count is nonzero, runs another popup phase with A=`$03`, then either calls the shared effect routine with the non-`$FF` effect ID or enters the pause loop. The pause loop performs 60 sprite updates and 60 frame-input calls, writing `$FF` to frame marker `$7E:12F3` each iteration; a 4,096-iteration guard can hand off if it does not reach zero.

`tools/battle_capsule_effect_pause_test.c` executes the actual shared effect runner for four source fixtures: effect IDs `$FF/$72` crossed with target counts zero/two. It checks that a nonzero target count first calls the shared effect child with A=`$9A`; `$FF` then reaches the 60-frame pause, while `$72` reaches the effect child with A=`$72`. It also checks popup call order/arguments, frame marker, caller CPU state and stack. The child services are callbacks, and the fixtures do not establish authored Capsule lookup words, authored target counts, retail reachability, or on-screen timing.

The Capsule path's `$72` value has an additional parent-level special case. `Lufia2BattleRunActionPresentation` at `$81:B08A` compares the prepared effect ID with `$72`; a match bypasses the generic `$81:B139` runner, calls the effect routine with `$72`, and branches on the action-special-result byte at `$7E:11DD`. For a nonzero byte it requests result-message index `$F1F0`, sets the message count to one, displays it, and waits 30 frames before returning at `$81:B0F7`. For zero it requests `$F1E7`, updates the result counter, requests sound `$31`, waits 60 frames, then hands off to `$81:8855`. These are source control-flow facts; the player-facing meaning of the byte, message IDs and sound remains unlabeled.

`tools/battle_capsule_effect72_result_test.c` executes the actual `$72` parent route with the special-encounter loader's `$FF` marker as a synthetic input. It confirms the direct `$72` effect call, result-message index `$F1F0`, one-message count, 30 sprite/frame-input iterations, and CPU/stack return. `tools/battle_capsule_effect72_result_count_test.c` executes the zero-special-result branch for initial result counts `$0000`, `$FFFE`, and `$FFFF`. It confirms state byte `$7F:F8A2` becomes `$02`, message index `$F1E7` is selected, sound `$31` is requested, the 60-frame wait completes into boundary `$81:8855`, and the 16-bit result count increments or saturates at `$FFFF`. The loader and presentation tests are separate synthetic harnesses; callback services remain at child boundaries. They do not establish authored Capsule reachability, text meaning, or audible/timing parity.

### Special-result producer and WRAM lifetime

The pinned decomp has two battle encounter-loader writes to `$11DD` (`WRAM_BATTLE_ACTION_SPECIAL_RESULT`): the field/generated encounter path clears it with `STZ` after field encounter records are loaded, while the special-source path stores `$FF` after reading the special encounter row. `battle_special_encounter_test.c` already asserts the special-path `$FF` marker; new `tools/battle_field_encounter_result_reset_test.c` executes the real source-zero loader on six synthetic group records with the byte pre-seeded to `$77`, then confirms it is zeroed, the six group dimension services run, and the caller stack returns. Source search found no other battle-module writes to this named field. The same low WRAM address is reused by field/world code for unrelated view/plane state, so these values describe encounter setup lifetime only and must not be treated as a persistent global meaning. Actual special encounter rows and their authored use remain unavailable.

### Queue record and action record are separate stages

`Lufia2BattleExecuteTurns` at `$81:890A` reads a nonempty three-byte queue entry, calls `$85:CDAA` with its actor marker to load a turn record, then calls `$81:A79A` (`Lufia2BattlePrepareAction`). The actor marker is passed again to action preparation. For marker `$10`, the Capsule branch in `$81:A79A` calls `$85:CDD0` before routing to the Capsule action child at `$81:B1A3`.

The shared loader has two distinct direct-page destinations: `$85:CDAA` uses the turn-record pointer at DP `$B5`; `$85:CDD0` first runs the action-setup child, then uses the action-record pointer at DP `$B8`. Both select an entry through `$85:CDFA`, but the initial turn-record copy and later action-record load are separate calls. The Capsule handler reads `$7F:F456` (the action-work record's 16-bit field at byte offset 8) only after the action-record route. Therefore, the turn queue's marker and priority cannot by themselves identify or supply the action parameter.

**Confirmed:** call order, actor marker `$10` routing, the two loader entry points, their different direct-page pointers, and the parameter read after the action-record path are source-defined. **Unknown:** the selected raw pointer words/record contents, any authored Capsule parameter value, and indirect or external producers that may fill the selected record. The original ROM table payload and runtime trace are not available.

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
- The selector fixes the Capsule actor marker to table entry 4, but the `$85:9EEC + 8` word, selected 12-byte record, and record producer are not available in this workspace.
- The Capsule-specific producer and reachable values of the 16-bit action parameter remain unknown. Party-menu parameter producers do not prove the Capsule turn's value.
- The allowed parameter range, raw offset values, resulting message IDs/text, and all referenced source table bytes are not enumerated in this workspace.
- The source shows the looked-up word's low-byte message use and high-byte effect-ID/control use. The full value meanings, target selection, damage/effect formulas, random draws, and complete Capsule-specific message mapping remain open.
- No emulator or original-ROM run was performed for this bounded trace.

## Reproduction

At the revisions listed in [SOURCE_BASIS.md](../SOURCE_BASIS.md), inspect the function definitions and bridge registrations above. This evidence is static source inspection; no test result is implied.
