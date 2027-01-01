# Party, field actor, and battle roster capacities

Status: bounded source-level capacity mapping. Counts here describe distinct tables and arrays; they are not interchangeable party-size claims.

## Evidence basis

Pinned source files inspected from `Cellenseres/Lufia2SNESRecomp`:

- `lib/lufia2-decomp/src/party/party_records.c`
- `lib/lufia2-decomp/src/party/party_equipment.c`
- `lib/lufia2-decomp/src/text/text_party_commands.c`
- `lib/lufia2-decomp/src/field/field_scene_reset.c`
- `lib/lufia2-decomp/src/actor/party_scene.c`
- `lib/lufia2-decomp/src/actor/actor_primary.c`
- `lib/lufia2-decomp/src/actor/actor_secondary.c`
- `lib/lufia2-decomp/src/actor/actor_scene_rebuild.c`
- `lib/lufia2-decomp/src/battle/battle_setup_internal.c`
- `lib/lufia2-decomp/src/battle/battle_turn_order.c`
- `lib/lufia2-decomp/src/system/wram.h`
- `lib/lufia2-decomp/metadata/memory_map.toml`

This report is source evidence only. It does not derive original character names, story-specific party combinations, or field actor population from ROM data.

## Confirmed structures and loops

| Structure | Source-backed capacity | Evidence / boundary |
| --- | ---: | --- |
| Menu active party | 4 IDs | `party_records.c` defines `MENU_PARTY_CAPACITY=4`; add/remove checks this bound and updates `WRAM_MENU_PARTY_MEMBER_COUNT`. |
| Party records traversed for equipment-stat rebuild | 7 records | `party_equipment.c` starts at `$0BAD`, uses record stride `$BE`, and the all-record routine iterates `PARTY_RECORD_COUNT=7`. This is a storage traversal count, not a claim that seven members can be active. |
| Scene party actor ID list | 5 scanned slots | WRAM `$0926-$092A`; scene reset clears all five to `$FF`, then sets entry 0 to 0. Field party rebuild scans all five slots and initializes each entry whose high bit is clear. Text party membership add/remove also scans indexes 0 through 4; removal compacts later entries and writes `$FF` to index 4. `$FF` marks an unused entry when the list has fewer than five occupants; slot 4 is not a fixed terminator. |
| Follow-slot link array | 5 bytes | WRAM `$09A1-$09A5`; clear routine initializes five links to `$FF`. Actor movement logic shifts links through this array. Exact member-to-link interpretation remains partially named. |
| General actor state / ID arrays | 40 slots | WRAM declarations use 40 entries; field contact scanning starts at actor slot 8 and runs up to, but not including, slot 40. Scene rebuild also accepts 40 actor slots. |
| Battle party records | 4 pointer slots | WRAM `$0A64` has count 4. Battle setup copies the active menu party count and loops all four ID/record pointer slots. |
| Battle capsule record | separate pointer | WRAM `$0A6C` stores a capsule record pointer. Battle turn queue checks this pointer independently and queues a capsule actor only when its record is present and it passes the turn-status gate. |
| Battle enemy records | 6 pointer slots | WRAM `$0A6E` has count 6, traversed independently from party and capsule. |

`tools/field_party_scene_slots_test.c` executes the actual `Lufia2FieldRebuildPartyActors` loop with stubbed child services. A synthetic scene list `[0,1,2,3,4]` reaches all five actor slots and stores each ID at the matching actor index; `[0,$FF,2,$FF,$FF]` initializes only slots 0 and 2. Both strict C11 cases pass. This proves five-slot loop behavior and `$FF` hole skipping in the source routine; it does not establish any authored scene's population or complete actor presentation behavior.

## Important flow distinctions

- The text party membership command consumes a character ID operand, calls the menu party add/remove routine, then separately scans the five scene-party actor-ID slots. Add checks for an existing ID and writes the first high-bit/free slot; remove compacts later IDs and writes `$FF` at index 4. If a five-entry scene list has no free slot, the add scan resets X to 0 and writes there. The command does not branch on the menu helper's carry/status before continuing the scene-list operation. Successful mutations call the field party-actor rebuild. These source paths establish separate capacities, but the actual relation between the four menu records and five scene actor slots, and the authored reachability of a full-list add, remain unknown.
- The menu add helper reads each existing ID into Y and checks its sign bit before comparing it with the requested ID. Thus an existing ID in `$00..$7F` reaches duplicate comparison; `$80..$FF` takes the source's empty-slot branch. The 411-check membership harness sweeps all 128 nonnegative values and confirms duplicate status 2 leaves count, IDs, and all four record pointers unchanged. This pins the byte-level branch boundary only; authored ID values and high-bit operand behavior remain unknown.
- Adding/removing menu party members changes the four-entry active-party ID array and member count. It does not resize the seven-record equipment-stat scan.
- Battle setup copies the active count into a separate battle count and copies all four party ID/pointer slots. The capsule uses its own pointer; it is not a fifth active party record in that array.
- Field scene setup reads a five-byte scene-party ID array and a separate five-byte follow-link array. The membership script scans all five scene-party ID entries: add fills the first high-bit/free entry, including slot 4, and remove compacts through slot 4 then writes `$FF` there. Thus slot 4 is the usual empty marker after removal, not a fixed terminator. `Lufia2FieldRebuildPartyActors` scans all five positions and initializes every entry whose high bit is clear, so the source permits five field party actors. This is distinct from the four-slot menu and battle party arrays; authored scenes and normal gameplay occupancy remain data-dependent. The actor-primary party rebuild path separately clears the five follow links, and actor movement shifts entries 0–3 into 1–4 before writing a new leading link. That trail operation is not evidence for party membership.
- The general actor table has 40 slots. The presence of 40 actor slots does not mean 40 party members: it is the shared field actor capacity used by player/party actors, NPCs and other actor records.

## Text command outcome paths

`Lufia2TextExecutePartyCommand` dispatches add handler `$A5C8` and remove handler `$A5FF` into the shared membership routine. It reads the ID operand through `Lufia2TextNextByte` / `Lufia2SceneScriptReadOperand`, saves the operand, then calls the four-slot menu add/remove helper before touching the five-slot scene actor-ID array.

| Path | Source result |
| --- | --- |
| Menu helper child unwinds | Returns the child handoff immediately; the scene-ID array is not changed by this parent path. |
| Add ID already in the scene list | Reverse scan 4→0 finds it and returns; the actor rebuild is skipped. |
| Add ID absent from scene list | Scans slots 0→4 for a high-bit/free byte and writes the ID there. If all five bytes are nonnegative, the source resets X to 0 and overwrites slot 0. |
| Remove ID absent from scene list | Scan 0→4 misses and returns; the actor rebuild is skipped. |
| Remove ID present | Shifts subsequent bytes left through slot 4, writes `$FF` to slot 4, then calls the actor rebuild. |
| Actor rebuild child unwinds | Returns the handoff after the scene-array mutation has already occurred; no rollback is present in this text handler. |

The text parent does not branch on the menu helper's carry/status after that helper returns. Thus the menu helper can reject an add for its four-record capacity while the independent scene-list logic still proceeds. `tools/text_party_command_early_return_test.c` executes duplicate-add and missing-remove paths, checking that both skip scene mutation/rebuild and preserve script cursor, stack, and bank (two cases). `tools/text_party_command_membership_integration_test.c` runs the normal add→remove sequence plus two synthetic boundary paths: with four menu records and four scene IDs, menu add rejects ID 6 but the parent still appends it to scene slot 4; with five scene IDs, the same rejected add replaces scene slot 0 with ID 6. The menu list stays at IDs 1–4 in both boundary cases. The render-heavy actor-rebuild child is stubbed in that parent harness; `field_party_scene_slots_test.c` separately executes the real rebuild loop on all five valid IDs and on sparse `$FF` holes. Together these fixtures establish source support for five field actor entries and the mismatch with four active menu records, not authored script reachability or normal gameplay occupancy. No mechanics were changed.

## Classification

- **Confirmed:** active menu party capacity 4; equipment-stat rebuild traverses 7 records at stride `$BE`; the field scene actor-ID array has five scanned slots, with `$FF` serving as the free-entry marker; the follow trail has five bytes; field actor arrays hold 40 entries; battle has four party pointers, a separate capsule pointer, and six enemy pointers.
- **Inference:** scene reset's actor ID 0 is likely the field leader, but the inspected code does not name that role explicitly. The exact mapping from each party ID to its actor slot and follower trail element remains incomplete; the session descriptor scan also has a 63-to-40 source/destination capacity boundary documented below.
- **Unknown:** original names/IDs for the seven records; the actual number and identity of populated field party actor slots per scene; how those five field slots relate to four menu/battle records; authored ID domain; full-scene add edge reachability; edge cases when battle party count is below four; runtime parity against the ROM.

## Next bounded closure

The source producer is traced through text party add/remove commands and the field actor rebuild. The five-byte trail itself is an action-history queue, not a party-ID array: a source-wide writer census below shows its action values originate from per-actor latches, while the actor slot is not retained in the queue. The remaining cross-check is a concrete scene/runtime population, which needs the missing bank-$87 records. Do not equate battle party capacity with field scene actor count.


## Battle target-mask pointer indexing

The status scanner makes the pointer layout explicit. $81:B2B5 maps the lowest set bit in the low six bits to a target index and adds five for bit-7 enemy-side masks, then loads from the pointer sequence based at $0A64. Indices 0–3 select the four party pointers, index 4 selects the separately declared Capsule pointer at $0A6C, and indices 5–10 select six enemy pointers beginning at $0A6E. This explains why target logic has five party-side target bits even though the active party has four characters. The concrete mask sequence is in the battle status report.


## Status icon slot count

The status-marker updater and animation both traverse five records in parallel with pointer indices 0–4: the four party pointers plus Capsule. Marker records have a four-byte stride; the animation has five corresponding 13-byte sprite-state records. This is separate from the four party-only status-window traversal, which remains four members. Details are in the [battle report](battle-encounters-turn-order-and-outcome.md).


## In-battle reorder and status marker ownership

The party formation swap moves party IDs, their battler pointers, and both full four-byte status-marker records in the same operation before formation redraw. Thus the marker record follows a swapped party member; the separate Capsule pointer and marker at slot 4 are not among the party picks. This is distinct from the four party status-window loop and is source-only; see the [battle report](battle-encounters-turn-order-and-outcome.md).


## Scene descriptor scan versus active actor capacity

`Lufia2FieldResetScene` reads 64 four-byte saved-actor descriptors from bank `$87` into parallel session arrays at `$7E:081E`, `$085E`, `$089E`, and `$08DE`. `InstallSessionActors` starts X at `$003E` and decrements through 0, scanning descriptor indices 0–62. The loop skips descriptor ID `$FF`, resolves each other descriptor, and emits an active actor only when its stored map ID equals the selected map. The direct descriptor-to-active-slot counter in DP `$A7` increments for each emitted actor.

Descriptor index 63 has a separate path after that scan. Its map byte is `$089D`; the install routine compares it with the selected map and, on a match, calls `$8E:BC99` then `RestoreReservedSessionActor` using the current DP `$A7` as destination. That helper forces actor ID `$FD`, reads the other index-63 bytes at `$091D`, `$08DD`, and `$085D` into the actor sprite, tile-X, and tile-Y destinations, then clears destination state bit `$04`. Thus index 63 is handled as a reserved actor instead of another ordinary descriptor in the descending scan. The exact in-game identity represented by `$FD` is not named by these routines.

The active actor ID/state arrays are separately declared with 40 entries (`WRAM_ACTOR_ID_COUNT` and `WRAM_ACTOR_STATE_COUNT`), matching other 0–39 actor scans. The inspected install paths contain no explicit `$A7 < 40` guard before passing destination slots to actor-restore/setup children. The source can therefore emit up to 63 ordinary map-matching descriptors, then potentially the reserved `$FD` actor at the next slot if its separate map check matches. That is a source-level capacity mismatch; whether authored map payloads approach or exceed 40, and whether descriptor 63 is populated for a given map, cannot be checked from the available source because the relevant bank-$87 data is absent. This does not establish that any real scene overflows.

The first out-of-range destination has a concrete address consequence. `WRAM_UNK_7E05D2` is `$7E:05D2` with 40 bytes, so it ends at `$7E:05FA`, where the 40-byte actor-ID array begins. `RestoreSessionActorIdentity` writes the incoming sprite to `$05D2 + destination` and the identity to `WRAM_ACTOR_ID + destination`; at destination 40 these land at `$7E:05FA` (actor ID slot 0) and `$7E:0622` (actor state slot 0), respectively. Thus an unguarded 41st ordinary actor would overwrite the first actor ID and first actor-state byte. The reserved `$FD` path also uses the current destination. At destination 40, it first writes `$FD` at `$7E:0622` (actor-state slot 0), then writes its sprite at `$7E:05FA` (actor-ID slot 0); its final state-byte operation lands at `$7E:064A`, the start of the object-state array, where it clears bit `$04`. The synthetic helper harness sweeps all destination values 0–63 for both normal and reserved restores (651 checks total, including the `$80:C1A7` boundary fixture at destination 40). A separate source-including harness invokes the actual static `InstallSessionActors` routine in two synthetic cases. First, all 63 ordinary descriptors are present but mapped elsewhere; 64 checks confirm probe order 62..0 and the separate reserved-map no-match route. Second, 41 descriptors match the selected map; the actual restore loop reaches destination 40 and its synthetic WRAM effects confirm the sprite write aliases actor-ID slot 0 and the identity write aliases actor-state slot 0. Seven checks pass for this matching case. This demonstrates the install routine's source-level boundary effect under synthetic descriptors, but does not establish that an authored map has 41 matching actors. For the ordinary helper, the sweep checks source identity masking and destination sprite/ID bytes; for the reserved helper, it checks `$FD`, sprite, tile X/Y and state-bit clearing. The ordinary apply step also clears flags at `$7E:075E`, masks state at `$7E:064A` (object-state slot 0), and stores tile X/Y at `$7E:070A` (the first `$070A`-array byte) and `$7E:0732` (sprite-upload cursor). The actor-flags write at `$075E` is beyond the declared actor-flags array; its consumer meaning is not established. These are derived WRAM address facts from the pinned source layout and helper calls, not evidence that any authored map actually creates 41 matches. Downstream setup children may also write additional fields; those effects are not characterized here.

**Classification:** confirmed: 63 ordinary descriptor positions are considered, descriptor 63 follows a separate `$FD` reserved-actor path, active arrays have 40 slots, and neither install path has a visible destination bound; the first out-of-range identity restore aliases actor ID slot 0 and actor state slot 0. Unknown: the story identity of `$FD`, the reserved record's population by map, maximum per-map matching count, and whether authored maps stay below the active limit. No real-scene overflow or retail crash is established. The synthetic harness verifies these helper writes under hand-built memory values only; it does not validate authored map reachability or original-ROM runtime behavior.


## Follow-slot bytes are action-history state, not extra members

The five bytes at `$7E:09A1..$09A5` do not hold five additional party IDs. The source-wide direct-use map shows three behaviors:

- `Lufia2ActorClearSlotLinks` at `$83:CB65` writes `$FF` to all five bytes. Party actor rebuild also initializes the indexed entry to `$FF` while it scans the five scene-ID positions.
- In `CommitActorTileStep` at `$83:D9C6`, a step enters the trail-update branch only when the actor's `$7E:070A` byte equals `3` and bit 0 of `$7E:09A6` is clear. It copies trail indexes `3..0` into `4..1`, then writes `WRAM_UNK_7FE466[actor_slot] | $80` to trail index 0.
- The `$7E:7FE466` per-actor latch is written with actor primary-action bytes in `Lufia2ActorPrimaryActionCore`, `PrimaryInstallSecondary`, and `PrimaryTargetAndSecondary`. Primary script opcodes `$19` and `$1F` inspect the sign bit of trail slot 0; opcode `$19` can use an indexed trail byte as an action input after its `$09A6` gate.
- The adjacent byte `$7E:09A6` is explicitly controlled by text-state helper `SetActorControl` at `$80:ADEC`: the handler reads one script byte operand (continuation `$80:ADEE`), zero sets bit 0, and any nonzero value clears it. `CommitActorTileStep` updates the trail only when bit 0 is clear. Field presentation reset and map reload both clear `$09A6`. `$80:ADEC` is an internal handler address, not the script opcode byte; the opcode-to-handler table row and player-facing name are not established by this trace. See the dialogue VM report for the dispatch and evidence boundary.

So the source confirms a five-entry, newest-first history of marked action values used by actor-script logic, gated by a separate control bit at `$09A6`. It is not a five-member party capacity and does not by itself identify which scene ID or NPC owns each trail entry. Exact action meanings, the high-bit marker's full lifetime, and original per-map actor inputs remain separate questions.

**Evidence class:** array extent, initialization, shift direction, writer expression, and observed script consumers are source-confirmed; user-facing meaning is intentionally not inferred.


## Source-wide per-actor action-history latch census

The current source has three direct writers of the 40-byte latch at `$7F:E466 + actor_slot`:

| Source path | Value written | Source fact |
| --- | --- | --- |
| `actor_action.c`, `$83:D350` (`Lufia2ActorPrimaryActionCore`) | A on entry | Stores the current primary-action byte for `DP_ACTOR_SLOT` before checking actor flags/state. |
| `actor_primary.c`, `$83:C891` (`PrimaryInstallSecondary`) | One actor-script operand plus `$18`, with 8-bit carry/overflow behavior | Stores a parameter-derived value for that actor before installing the secondary script. |
| `actor_primary.c`, `$83:D1A7` (`PrimaryTargetAndSecondary`) | Constant `$1C` | Also stores a separate operand in that actor's claimed-object-record byte and installs a secondary script. |

On a committed tile-step completion, `actor_secondary.c` checks `$070A[actor_slot] == 3` and `$09A6 & 1 == 0`. Its history update shifts `$09A1..$09A4` into `$09A2..$09A5`, then stores `$7FE466[actor_slot] | $80` in `$09A1`. This ties the newly inserted action value to the actor whose tile step just committed. It does **not** copy that actor slot or its party ID into the trail, so older trail entries have no retained actor identity.

`Lufia2FieldRebuildPartyActors` iterates the five scene-party positions and writes `$FF` to the corresponding follow-trail position before it looks at that position's party ID. That is reset/initialization, not assignment of a party ID into the trail. Actor primary opcodes `$19/$1F` use the trail as an action-value history; the `$19` path's lookup index comes from the current actor's claimed-object-record byte. The static code therefore distinguishes the five party-list positions from the five trail positions, even though both arrays have five positions.

**Confirmed:** all three source writers and the per-slot latch index; the trail stores only the high-bit-marked action value on a gated step completion; actor identity is not stored alongside that value. **Unknown:** which actors' steps actually reach that update in authored scenes, the visible meaning of the recorded action bytes, and per-map party/NPC population. These need the missing bank-$87 records or a runtime trace.
