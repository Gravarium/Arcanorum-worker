# Capsule monster battle link and turn eligibility

Status: bounded source-level path. This report covers battle pointer setup, turn eligibility, reward routing, and the action-parameter lookup boundary; it does not claim a full capsule ability/action reconstruction.

## Evidence basis

Pinned source files inspected from `Cellenseres/Lufia2SNESRecomp`:

- `lib/lufia2-decomp/src/system/default_records.c`
- `lib/lufia2-decomp/src/field/field_session_setup.c`
- `lib/lufia2-decomp/src/party/capsule.c`
- `lib/lufia2-decomp/src/battle/battle_setup_internal.c`
- `lib/lufia2-decomp/src/battle/battle_turn_order.c`
- `lib/lufia2-decomp/src/battle/battle_action_prepare.c`
- `lib/lufia2-decomp/src/battle/battle_action_records.c`
- `lib/lufia2-decomp/src/battle/battle_action_work.c`
- `lib/lufia2-decomp/src/battle/battle_special_actions.c`
- `lib/lufia2-decomp/src/battle/battle_action_followups.c`
- `lib/lufia2-decomp/src/battle/battle_party_commands.c`
- `lib/lufia2-decomp/src/battle/battle_results.c`
- `lib/lufia2-decomp/src/battle/battle_internal.h`
- `lib/lufia2-decomp/src/system/wram.h`

No ROM table values or runtime battle were inspected in this pass.

## Confirmed path

### Capsule state byte and record pointers

- Cold/default record initialization points the capsule-character record field `$0A88` to work block `$10DF` and sets `$0A7F=$FF`. The separate Cave party-default reset `$81:ED35` also writes `$FF` after unconditionally unpacking seven default records.
- The field session path sets `$0A7F=7` under a tested session condition. Capsule stats/forms and the capsule menu selection path test for value 7. The menu main dispatch also reads `$0A7F` as a scene-mode field; the source memory map still calls it unknown. Treat it as caller-context state, not a globally named capsule-presence flag.
- Battle finalization first sets the battle capsule record pointer `$0A6C=$10DF`. It then tests `$0A7F+1`; when `$0A7F=$FF`, it resets that battle pointer to zero. This pointer is separate from the four party record pointers.
- The two consumers use different predicates on `$0A7F`: battle finalization clears `$0A6C` on the source's increment-to-zero branch for the byte value `$FF`, while `ResultAwardCapsuleExperience` skips the Capsule reward whenever the loaded byte is negative (bit 7 set, `$80..$FF`). Their predicates agree for the three direct `$FF` producers and the two direct `7` producers found in the checked C source. For other byte values they differ; the source inventory does not establish such a value is reachable through runtime or indirect writes.
- `$0A88` and `$0A6C` are separate pointer fields with different consumers. The source memory map names the former capsule-character record pointer and the latter battle capsule record pointer. Default setup assigns `$0A88=$10DF`; the two fields must not be merged even when they can hold the same work-block address.

### Producer sites found in source

- `Lufia2InitializeDefaultRecords` sets `$0A88=$10DF` and `$0A7F=$FF`.
- `Lufia2PartyResetDefaultRecords` writes `$0A7F=$FF` after its seven-record unpack loop.
- `Lufia2CapsuleInitializeSavedRecords` clears capsule saved stats, initializes levels/experience, then sets `$0A7F=$FF`.
- `Lufia2CapsuleOpenSelection` sets `$0A7F=7` on the path that enters capsule mode and then calls the form/stat refresh routines. The already-active path restores the prior selection and refreshes the selected capsule.
- `SelectSessionDestination` sets `$0A7F=7` when bit 1 of `$0B51` is set, before calling the capsule reset path.
- A source search for the named `$0A88` field found its direct write in default record initialization; the read sites include battle action preparation and battle experience results. This source search does not rule out indirect writes through generic memory helpers.

Together, these are the five direct stores to `$0A7F` found by searching the pinned decomp C sources: three write `$FF`, and two conditional session/menu paths write 7. This explains the observed FF/7 values in source, while the separate main-menu scene-mode consumer prevents treating `$0A7F` as one globally stable boolean. `Lufia2AncientCaveEnter` clears the distinct `$7F:E759` Cave inventory mode and does not write `$7E:0A7F`; `Lufia2AncientCaveDefeat` calls `Lufia2CapsuleReset` without assigning `$0A7F` first. The Cave defeat path therefore invokes the reset helper, but the helper only runs its reset body if the incoming reused byte is 7. No source path examined here proves that every Cave defeat arrives with that value or that the condition is guaranteed after all preceding Cave/menu transitions.

### Turn scheduling

The capsule turn queue loads the record pointer from `$0A6C`. It schedules an actor only if that pointer is nonzero and the capsule record passes the same battle-status no-turn mask check used by battlers. The queued actor marker is `BATTLE_ACTOR_CAPSULE=$10`; turn priority is randomized and inserted through the shared turn queue. The capsule is therefore a separate possible combat actor, not a fifth party pointer.

### Battle record-pointer map

The adjacent pointer domains explain why `$0A6C` and `$0A88` must remain distinct:

| WRAM span | Source-established role | Consumer evidence |
| --- | --- | --- |
| `$0A6E..$0A7A` | Six enemy-record pointers, two bytes each. | Enemy action preparation, follow-up handling, encounter status, and sprite paths scan this span. |
| `$0A80..$0A86` | Four party-record pointers, two bytes each. | The party pointer count is four in `system/wram.h`; party turn/action setup uses these entries. |
| `$0A88` | Fifth pointer in the party-plus-Capsule record list; named `WRAM_CAPSULE_CHARACTER_RECORD`. | Battle action preparation and Capsule experience results dereference it. The battle script modifier-clear helper also scans the five pointers `$0A80..$0A88`. |
| `$0A6C` | Separate battle Capsule pointer used as a turn-eligibility gate. | `Lufia2BattleQueueCapsuleTurn` reads it and inserts the Capsule actor only when it is nonzero and passes the status check. Battle finalization writes `$10DF` or zeroes this pointer on the `$FF` state branch. |

This is a pointer-role join from source constants and readers, not proof that the record contents at `$10DF` are valid for every scene. It also does not prove that the Capsule selected in menu fields `$11A3/$11A4` is the record addressed by `$0A88`, or that all battle call paths preserve the default `$0A88` value.

The dynamic stats block at `$10DF` is populated by `Lufia2CapsuleLoadStats` (`$82:C261`) only when `$0A7F == 7`. That routine takes the selected Capsule ID from `$11A3`, copies its saved level/experience/five-byte base-stat block into the work area, then builds the derived stats and loads the selected Capsule record. Direct call sites include the Capsule screen/menu path, inventory Capsule caller, Cave exit, default-record service, and save-state restore. The BattleFinalizeSetup child at `$85:8A03` is reconstructed and named `Lufia2BattleInitializePartySpriteDescriptors`: it copies the 65-byte sprite descriptor template and checks five display-ID bytes, writing a descriptor byte for negative IDs. This function does not read or write `$10DF`, `$0A88`, `$0A6C`, `$11A3`, or `$11A4`; it cannot refresh the Capsule stats block. The checked `src/battle` files contain no direct C call to `$82:C261`.

The active-state setup paths do provide a source-level refresh before returning to field/session control. `SelectSessionDestination` stores `$0A7F=7` then calls `$82:C352`; that routine sets the initial selected Capsule ID/form and runs `CapsuleRefresh`, which calls `$82:C261`. `Lufia2CapsuleOpenSelection` stores 7 then calls `$82:C515` and `$82:C261`; the Capsule screen close path also calls `$82:C261` after its menu changes. Save-state restore calls `$82:C261` after restoring state and rebuilding forms. This establishes refresh on the enumerated initialization, selection, menu-return, and restore paths, but not a universal runtime invariant: indirect writes, malformed state, or a battle entry that bypasses those mapped paths are not ruled out. No original-ROM battle or live-state trace was performed.

### Battle actions and rewards

The battle action-preparation code reads a separate capsule stats pointer from `$0A88`. Battle results skip capsule experience when `$0A7F` has its high bit set (the default `$FF` state) or when the capsule battler is downed. Otherwise the result path adds the capsule's share of the experience reward and runs the capsule level/stat gain path.

These are source-level routing and gating facts. They do not prove which specific capsule species, form, ability, or action is present in any encounter.

## Classification

- **Confirmed:** `$0A7F` is initialized to `$FF`, set to 7 by a field session path under a condition, read as a menu scene-mode field, and checked as 7 by capsule stats/forms/menu routines; battle pointer `$0A6C` is set to `$10DF` and cleared on the `$FF` increment-to-zero branch; turn insertion requires a nonzero capsule pointer and a status gate; action prep and reward code read the separate `$0A88` pointer; experience is skipped for any high-bit `$0A7F` value or a downed capsule.
- **Inference:** value 7 selects/activates a capsule context for the routines that test it. Do not extend this interpretation to all `$0A7F` callers without tracing the menu mode contract.
- **Unknown:** semantics of other `$0A7F` values and every write site; which capsule record is populated in each battle and whether/how `$0A88` changes after default setup; capsule-specific command/action mapping; target behavior, form effects and exact numeric reward splits; ROM/runtime confirmation.

## Next bounded closure

Continue from the already mapped handler and `$97:F63B` lookup by tracing how the action parameter is produced and what supported action-effect branches consume the high-byte effect ID. The table contents and real producer data are not in the currently available source evidence, so keep those values unknown until a valid data source is available. Do not infer the original monster/form from the temporary work pointer alone.


## Synthetic eligibility check

Added `tools/capsule_turn_eligibility_test.c`, which calls the reconstructed `Lufia2BattleQueueCapsuleTurn` entry with a 24-bit synthetic bus and caller DB `$97`, matching the API's documented calling convention. The fixture covers (1) a zero capsule pointer and (2) all 224 status-byte values whose bits intersect the source's `$2C` no-turn mask, with pointer `$10DF`. Every path returns before randomized priority generation and leaves the 36-byte queue region unchanged. Local strict C11 compile/run passed 225 checks.

This confirms the early rejection paths in the extracted implementation only. It does not test an eligible turn because that path depends on the random-priority machinery and related synthetic state; it says nothing about ROM-authored battle values, actual Capsule actions, or runtime behavior.


## Action parameter producer boundary

The Capsule handler reads its 16-bit parameter from the 12-byte action work record at `$7F:F456` (base `$7F:F44E`, byte offset 8). It passes that value to the source-extracted `$81:F476` helper, which doubles the 16-bit parameter, indexes words from `$97:F63B`, and adds the table base to the loaded word. The handler then uses the resulting word as a two-part value: its low byte is sent through the action-message lookup call, and the transformed high byte is stored as the shared action-effect ID at the named `WRAM_PALETTE_FADE` field at offset `$1262` (named via the palette-fade field alias). The common action runner follows.

### Table data availability check

The checked-in USA listing contains the lookup instructions at source line 26458 (`LDA $97F63B,X`) and 26460 (`ADC #$F63B`), but has no `org $97...` data segment or row declarations for the table. The pinned checkout does not contain a `tables.dat` or game-data payload from which those words could be read. A fresh `/workspace` filename scan in this continuation also found no `.sfc` or `.smc` image. Thus the current workspace cannot produce retail parameter-to-message/effect pairs; the instruction formula and synthetic tests are not substitutes for those values.

The 12-byte action work record is populated through the shared action-record loader/copy path. That path follows a record pointer selected by action state; the local source does not expose a Capsule-specific producer that establishes the authored parameter or its table entry. The battle-command writers found for attack, spell, item, and IP populate the staged party command parameter at `WRAM_BATTLE_STAGED_ACTION + 6` (the DB-relative staged-action record field); they do not prove Capsule parameter values. A separate follow-up path can write parameter zero while staging action type 1, but that is not evidence for the Capsule action-table producer.

### Shared `$0B/$1B` CapsuleAction entry

The `$81:A867` dispatch table maps both action types `$0B` and `$1B` to the same entry `$81:AD3B`, `Lufia2BattleCapsuleAction`. The handler does not read or branch on the staged action-type byte: after its CPU-context check it reads the actor marker at the action-work base `$7F:F44E` and requires `BATTLE_ACTOR_CAPSULE=$10`, then reads the 16-bit parameter from `$7F:F456`. A negative actor byte or any non-Capsule actor hands off at `$81:AD8C`; successful completion returns at `$81:AD8B`. Thus, in this source model, the two dispatch IDs converge on one identical handler contract. The source does not establish why the table has two IDs or whether upstream producers assign them distinct meanings.

The handler passes the parameter to `$81:F476` (`Lufia2CapsuleActionRecordPointer`), which uses the Capsule action-offset table, doubles the 16-bit parameter as a word index, and returns a bank-$97 long pointer. It reads a word through that pointer: the low byte feeds `$85:95C6` (message-name lookup), while the high byte is transformed by the handler and stored in `$1262` before `$81:FAC9` and the shared action runner `$81:B057`. The listing has the lookup instructions but no `$97:F63B` table rows, so neither the pair values nor the meaning of the `$0B` versus `$1B` IDs can be recovered here. This confirms shared control flow only, not authored reachability or identical retail outcomes for all producers.

The direct battle-script request census identifies one concrete `$0B` producer: opcode `$3E` writes action code 11 and then writes one script byte to `$F456`. None of that census's other direct action-code writers emits `$1B` (27). That does not rule out record-backed or other producers: the generic 12-byte action-record copy includes type at offset `+6` and parameter at `+8`, but the selected record payloads are unavailable. The `$1B` source and whether it is authored remain unknown; see the [request-writer census](battle-script-action-requests.md).

### Lookup output consumers

The returned word is consumed in two byte lanes. Its low byte is passed to `$85:95C6` (`Lufia2BattleLoadIndexedMessage`), which accepts indices below 78, reads the pointer from the `$A5:$DF00` message table, copies the NUL-terminated bytes into the battle text buffer at `$7E:1269`, and sets the battle message count to 1. Inputs 78–255 hand off at the loader boundary. This identifies the consumer contract, not which index any Capsule action uses or the message text contents.

The handler stores its transformed high byte at `$1262` (the shared action-effect ID field), then invokes `$81:FAC9` with Y=`2` and enters `$81:B057` (`Lufia2BattleRunActorAction`). The relative-script runner uses the message-name pointer/bank fields as a base for its battle-script cursor. The action presentation path later treats effect ID `$72` as a special route; other IDs enter the normal action-effect routine, where `$FF` takes the pause path and other values are passed to the effect child `$81:895E`. The source establishes these branches but not the visual meaning of effect IDs, nor the authored Capsule table pairs. The effect table and ROM/runtime behavior remain unavailable.

### Effect-stream boundary

`$81:895E` is `Lufia2BattlePlayEffect`. On entry it obtains the effect byte from its pushed argument, zero-extends that byte, doubles it in 16-bit A, and reads a word from the effect-stream pointer table at `$95:8000 + 2*ID`. Thus the byte input domain addresses 256 word slots across offsets `$0000..$01FE`; this code has no additional table-index guard. It sets the stream bank to `$95` and starts the shared battle effect engine. The engine executes script/actor slots until the frame routine reports completion or its bounded frame loop hands off. The source constant and pointer arithmetic are known; the table words and effect-stream payloads are not present in the workspace.

The caller has an additional `$72` branch: `Lufia2BattleRunActionPresentation` sends effect ID `$72` directly to `$81:895E`, then checks the special-result field and follows a distinct result/presentation path. For IDs other than `$72`, it enters `$81:B139`; that path uses a common `$9A` effect when target count is nonzero, then either invokes `$81:895E` with the stored ID or takes the `$FF` pause path. This establishes routing, not that any particular Capsule action produces `$72`, `$FF`, or another ID. The high-byte conversion is documented below; authored lookup rows and effect-ID meanings remain unknown.

The pointer and text destinations are separate WRAM fields: `$81:AD3B` writes the relative-script base pointer to `$0A42` and bank to `$0A44`; `$85:95C6` writes the loaded message count at `$1266` and text at `$1269`. The loader does not overwrite `$0A42/$0A44`. Therefore the later `$81:FAC9` call with Y=`2` derives its cursor from the pointer/bank fields at `$0A42/$0A44` and starts at base pointer + 2; loading the display text is a separate side effect.

**High-byte conversion clarification:** the handler pulls the lookup word's high byte at `$81:AD70`. If it is zero, `BEQ $AD7B` loads `$FF`. For a nonzero byte, execution reaches `CMP #$00; BNE $AD7D`, preserving the byte. The intervening `LDA #$F0` at `$81:AD77` is unreachable from this flow: zero branches directly to `$AD7B`, while nonzero branches from `$AD75` to the store at `$AD7D`. This is confirmed by both the C status helpers (`LoadA8`/`Compare8`) and the assembled listing bytes; it does not establish whether the dead instruction reflects intended source behavior or a pre-existing decompilation artifact.

`tools/battle_capsule_action_pipeline_test.c` exercises `$81:AD3B` with synthetic bank-$97 offset/lookup rows and bank-$A5 message data. Four cases check high bytes `$00`, `$01`, `$72`, and `$F0`, resulting effect IDs `$FF`, `$01`, `$72`, and `$F0`, the indexed message copy, relative script cursor at base + 2, bank `$97`, and restored call state. The `$81:B057` child now invokes actual `Lufia2BattleRunActorAction`; the fixture sets the source-defined disabled flag and verifies its early return at `$81:B089`. This executes that bounded child boundary rather than a callback stub. Authored parameter values, table rows, enabled action presentation, rendered effects, and gameplay reachability remain unestablished.

### Action-record copy boundary

The generic action-record loader at `$85:CDE5` (`Lufia2BattleLoadActionRecord`) first invokes the `$85:CCCE` action-work setup, then calls `$85:CDFA` to select a record pointer. `$85:CDFA` uses its input mask through the first set bit and reads a word from `$85:9EEC + 2*slot`; the source handler preserves the optional high-bit base adjustment in this calculation. The action loader then copies 12 bytes from `$7F:0000 + X` to the 24-bit destination pointer supplied in DP `$B8`, advancing X and Y one byte per iteration. The copied parameter field is destination offset `+8`, so if the destination is `$7F:F44E`, it lands at `$7F:F456`.

`tools/battle_action_record_parameter_copy_test.c` exercises the extracted `$85:CDE5` byte-copy span in chunks of 5, 5, and 2 bytes, matching the helper's bounded step size. With a synthetic DP `$B8` pointer to `$7F:F44E`, it checks all 12 copied bytes, including offsets `+8/+9`, cursor advancement, return boundary, and the byte after the record. The test verifies the copy contract only. It does not seed `$85:9EEC` from retail data, establish the caller's DP `$B8` initialization, or prove that this selected record is the one used by a reachable Capsule turn.

### Selected-turn follow-up is a separate Capsule actor route

The selected-turn branch at `$81:A79A` writes action type `$0F`, which the `$81:A867` table maps to `Lufia2BattleFollowupAction` at `$81:AF37`. That follow-up routine checks actor marker `$10` (the Capsule marker). For that marker it bypasses the party-weapon record read and transfers the 16-bit direct-page register D to the parameter at `$F456` with `TDC`; it then writes action type `1` (`BATTLE_ACTION_ATTACK`) and returns to `$81:A832` for dispatch. `FollowupContext` requires D=`$0000`, and each follow-up child return is checked for direct page still zero, so this modeled branch writes parameter `$0000`. This is a source-visible Capsule-actor special case, but it produces the ordinary Attack action type. It is not the Capsule action handler, which is selected by action types `$0B` and `$1B` in the action-type table.

This narrows the producer question: a selected-turn Capsule actor has a distinct follow-up Attack parameter path with source parameter zero, while the producer/record values for the separate `$0B/$1B` CapsuleAction handler remain unestablished. Whether the selected-turn bit reaches this actor in authored play, and any retail table/record values, remain unknown.

`tools/battle_capsule_followup_parameter_test.c` calls the actual `$81:AF37` routine with synthetic target-record and random children. The Capsule-marker case confirms parameter `$0000`; a party-marker case confirms the ordinary weapon-word path masks `$0234` to `$0034`. Both cases check Attack type `1`, dispatch boundary `$81:A832`, two child calls, and restored stack/DBR/D state. These fixtures verify the source branch contract, not authored turn reachability or retail battler records.

- **Confirmed:** the handler input location, 16-bit parameter width, doubled lookup index, table base, low/high-byte split, effect-ID destination, and common action-runner call are source-defined. Generic action-record loading copies 12 bytes from the selected source record.
- **Unknown:** which table rows are used by Capsule actions, who writes the reachable Capsule action-record parameter in original encounters, the values and meanings in `$97:F63B`, and complete target/effect semantics. The action table bytes are outside the currently available evidence; no ROM/runtime check was made.



### Effect-ID consumer branches

The shared effect runner provides two concrete consumer contracts for the high-byte-derived effect ID:

- In `Lufia2BattleRunActionEffects`, ID `$FF` skips the ordinary effect-call child and instead enters a bounded 60-frame input/sprite pause loop. Other values call the shared effect routine after popup setup.
- In `Lufia2BattleRunActionPresentation`, ID `$72` takes a separate branch: it calls the effect routine with `$72`, checks a separate special-result byte, and displays/waits on a special result message or increments the result counter and continues. Other IDs route through the generic action-effect sequence.

These are consumer-side control-flow facts only. They do not identify which Capsule table entries yield either value, nor what a visible effect looks like without the missing runtime assets and table data.


### Synthetic action-pointer check

Added `tools/capsule_action_pointer_test.c` for `Lufia2CapsuleActionRecordPointer`. Six synthetic fixtures use parameters `0,1,2,$7FFF,$8000,$FFFF`; they verify the 16-bit doubled index, table-word address including the `$97→$98` bank crossing, and 16-bit base-plus-offset result. Strict C11 compile/run passed all six checks. The helper has no local parameter/table bound check: doubling wraps at 16 bits, and the long indexed read can cross into the next bank, as the `$FFFF` fixture demonstrates. This validates the extracted arithmetic only; fixture words are synthetic and do not establish original table contents, Capsule action reachability, message meaning, or runtime behavior.
