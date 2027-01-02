# Battle encounter loading, turn queue, and outcome

## Source scope

This report maps a bounded set of native routines from the pinned decompilation:
- `lib/lufia2-decomp/src/battle/battle_encounter_generation.c`
- `lib/lufia2-decomp/src/battle/battle_encounter_loader.c`
- `lib/lufia2-decomp/src/battle/battle_turn_order.c`
- `lib/lufia2-decomp/src/battle/battle_actions.c`
- `lib/lufia2-decomp/src/battle/battle_outcome.c`
- `lib/lufia2-decomp/src/battle/battle_internal.h`

Pinned source revisions are listed in [SOURCE_BASIS.md](../SOURCE_BASIS.md). This is source-level mapping only; no original ROM is mounted in the workspace for a fresh trace or comparison.

## Confirmed from source

### Encounter generation and loading

- `Lufia2BattleGenerateEncounterRecord` is represented at $81:839F and requires 8-bit accumulator, 16-bit index, decimal mode off, direct page zero, and a bounded stack range before taking its native path. Otherwise it hands execution back to the generic executor.
- With DB set to `$97`, it reads four words from the encounter table at `$97:BE93` using an index derived from a field byte, clears four working words, then selects/expands encounter groups and enemy entries through helper calls. Random child calls are routed to `$80:8299`. The generated structure is copied to the field encounter write area.
- The source declares a six-enemy bound and an encounter-width limit of $19. The helper adds an enemy only when adding that enemy's group width remains below the limit; the count and selected group slots are separately maintained.
- `Lufia2BattleLoadEncounter` at $81:81E6 first calls setup at $85:DE8E and copies the field battle-style byte to the battle-background field. It branches on the field battle-source byte: a source value that increments to zero takes the special-encounter loader; other nonzero sources perform an additional encounter-generation call before the field loader; zero calls the field loader directly.

#### Field encounter selection and generated ten-byte record

`Lufia2FieldGenerateEncounter` at `$81:8351` accepts an encounter slot in `$00..$1F`. It programs the SNES multiplier with that slot and 10; the product at `$4216` becomes an X offset into a 10-byte field encounter record. For map `$F0`, the encounter class byte is read directly from `$7F:F966 + slot`. On other maps, the current map ID indexes a 16-bit entry at `$97:B9AC + 2*map_id`; the slot byte is added to that returned base, and the final class byte is read from `$97:B9AC + base + slot`. The table values are absent, so the returned byte remains an unlabelled encounter-table index.

`Lufia2BattleGenerateEncounterRecord` at `$81:839F` uses that byte to read four 16-bit words from `$97:BE93 + 8*encounter_index` into direct-page scratch `$22..$29`. It clears four scratch words, selects and shuffles candidate groups, expands them to at most six enemy keys, and uses an 8-bit width sum with carry-in set, accepting only when compare against `$19` leaves carry clear. It then selects per-group flags and shuffles the resulting enemy list. RNG comes through child `$80:8299`; table words and helper-driven concrete selections are unavailable.

For the normal battle-load caller, X is zero when the generator returns. `StoreGeneratedEncounter` addresses record 0 at `$7F:F756`, writes the six enemy keys into offsets `$00..$05`, the packed group-flag byte into `$06`, and zeroes `$07..$09`. The six keys are stored in reverse index order so the final record is in ascending scratch-list order. `LoadFieldEncounter` then reads the six keys, loads byte `$06` into its group-flag scratch, recomputes active enemy count from non-`$FF` keys, and resolves widths/heights. This is the generated-record contract, not the layout of every authored ten-byte field record.

#### Special encounter row reads

Only source byte `$FF` takes the special path in `$81:81E6`; zero uses an existing field record, and values `$01..$FE` generate a record before loading it. The special path uses `$7F:F8A4` (`FIELD_CONTACT_RESOURCE`) to read a word from `$97:C53D + 2*resource_id` and use the result as an offset back into the same bank-$97 table. From that row it reads six enemy-group bytes at offsets `$00..$05`, then six X/Y pairs at `$06..$11`; `$12` is skipped. It reads a 16-bit experience value at `$13..$14`, 16-bit gold at `$15..$16`, then three bytes at `$17..$19` into special-party/effect, special-encounter, and battle-control state. A non-`$FF` group key triggers dimension loading and increments the active count; empty `$FF` group slots do not. Exact pointer words and row bytes are unavailable, so these offsets and destination names do not identify authored encounter names or meanings of all three trailing controls.

`tools/battle_special_encounter_test.c` exercises this branch with a synthetic pointer and row. It checks the six keys, interleaved X/Y source pairs, zeroed group flags, active counts, 16-bit rewards, three trailing bytes, the `$FF` result marker, the background byte, and child-call counts (19 assertions). The fixture's chosen keys, coordinates, rewards, dimensions, and control bytes are test inputs, not claims about any original encounter. This confirms the pinned routine's data flow under the harness child contract; it does not verify actual bank-$97 table values or game-time dimensions.

The dimensions child contract is now exercised through the actual source functions in the same harness. `$81:FBC6` uses the incoming group key to index `$96:85C0`, then uses that word at `$96:85CF` to return a sprite word. `$81:FB8E` decrements that word, indexes `$97:CA64`, and masks the returned word with `$1F1F`; the low and high bytes are stored as the group's width and height. The harness supplies a synthetic version of all three lookup tables and checks the resulting width/height slots, including untouched slots corresponding to `$FF` keys. These fixture lookup values are not authored game data. After loading, it calls `BattleApplyScenario` and confirms the synthetic selector-2 party layout plus selector-3 encounter-flag write. The harness makes 19 checks; none of the fixture values are claims about retail data.

#### Special-row control-byte consumers

The battle-setup order gives more context for the three trailing bytes. `BattleSetup` runs `BattlePrepareOpening`, copies the party, initializes records (including the `$81:81E6` encounter loader), and then calls `BattleApplyScenario`. That latter routine reads `$11E0`, the byte written from row offset `$18`: value 3 sets the battle encounter flag, value 2 installs one fixed party layout, value 1 installs another, and other values take no mapped scenario branch. This is a source-derived consumer contract; actual row values and which branch each authored encounter selects remain unknown. `$11E0` is also reused as the alternate-world-scene cancellation latch in a separate world-map context, so that name is not a permanent global meaning.

Row offset `$17` writes `$11DE`. In battle, nonzero gates the special-party grid setup, an enemy-palette path, and a conditional effect-sound child; the frame-preview path also writes this same byte based on enemy height. These are context-dependent consumers of one byte and do not establish the row's user-facing label. Row offset `$19` writes battle control `$11E7`; its named consumers use bits `$01` and `$02` for loop modes and `$80` for the finished state. The encounter-loader write happens after `BattlePrepareOpening` sets initial control flags, so this special-row byte is the value subsequently read by battle flow. Both fields have other cross-system aliases outside battle (`$11DE` scene view/variant and `$11E7` world active object); callers and phase order determine which interpretation applies.

### Turn queue

- Enemy queueing scans six enemy record pointers. A non-null record is queued only when its status has no bits in `BATTLE_STATUS_NO_TURN_MASK` ($2C).
- Capsule queueing checks the capsule record pointer and the same no-turn mask.
- Enemy and capsule priority use a 16-bit base priority plus a 16-bit priority bonus, then pass through a randomized priority helper. Enemy queue entries carry the enemy-side marker and slot bit; the capsule entry has its own actor marker.
- Party queueing iterates party slots until it reaches the party-count field. It publishes records whose status byte has bit $10 (named `BATTLE_STATUS_TURN_SELECTED` in this source), reads the staged action for that slot, and uses base priority plus bonus. The same status bit is also processed by recovery, so its label is not sufficient to infer user-facing meaning. The source path shown here does not call the same randomized-priority helper for party entries.
- `Lufia2BattleExecuteTurns` at $81:890A walks three-byte queue records until the terminator, routes each staged action through original child routines, and exits early when a child signals carry. This routine also resets effect work and restores the layer-2 tilemap buffer around execution.

### Priority jitter and insertion ordering

- `BattleInsertTurnBody` in `battle_turn_queue.c` scans three-byte entries until it finds the zero actor terminator or an existing 16-bit priority lower than the incoming priority. Its compare continues past equal values, so equal-priority entries already in the queue remain ahead of the newly inserted entry.
- It shifts three-byte records backward from the final slot and writes actor plus the two priority bytes at the selected insertion point. The queue capacity is 12 records (`WRAM_BATTLE_TURN_QUEUE_COUNT`); the actor byte is the terminator test.
- `Lufia2BattleRandomizeTurnPriority` in `battle_turn_priority.c` takes the 16-bit priority and spread input, multiplies them through child routine $80:834C, derives a range from the high product, calls the random fraction child $85:DCEA twice, combines those results, and adjusts the priority with 16-bit arithmetic. The source has explicit boundary handling for borrow/carry conditions. This report does not reinterpret the result as a signed speed formula.
- Party entries use base priority plus bonus without this randomization call in the queueing path mapped above; enemy and capsule entries invoke it with spread factor $0D.

### Outcome check

- `Lufia2BattleCheckOutcome` at $85:93B7 snapshots statuses, then scans six party pointers and six enemy pointers. For non-null records it tests status bit $04.
- The scan maintains one byte for party-side elimination and one for enemy-side elimination. If neither side is eliminated, it returns with carry clear. When the enemy-side elimination byte remains set, the routine stores field battle result 0. Otherwise, when the party-side elimination byte remains set, it stores result 1 and clears status for each non-null party record. Those numeric values are recorded as source behavior; their UI/text interpretation is not inferred here.
- The source tests battle control bit $80 near the terminal branch. The full caller context and all other termination causes still need tracing.

### Action-type dispatch

- `Lufia2BattleDispatchAction` at $81:A832 requires M=8, X=16, decimal mode off, direct page zero, program bank $81, data bank $97, and a valid stack range. It calls the target-mask preparation routine, writes the result back to staged action data, then checks the actor's status against the no-turn mask before dispatch.
- The dispatcher masks staged action type with $1F, doubles it, and reads a 16-bit handler address from the pointer table at $81:A867. The complete 32-row USA-listing table is extracted and joined to 18 unique function names in [the action-type dispatch report](battle-action-type-dispatch-table.md); all 32 table entries are named. The source handler entry points are:

| Entry | Source handler |
| --- | --- |
| $A8A7 | Skip |
| $A8A8 | Attack |
| $A968 / $A977 | Begin spell / spell |
| $AA1B / $AA2E | Begin item / item |
| $AAD0 | Defend |
| $AB07 | Continue |
| $AB0C | IP action |
| $AB94 | Collective action |
| $AC72 | Action 07 |
| $AD3B | Capsule action |
| $AD8D / $AEE1 | Wait / wait long |
| $AE0F | Alternate attack |
| $AF37 | Follow-up |
| $AF7A / $AF89 | Begin uncosted spell / uncosted spell |

- Any pointer not represented by the native dispatch switch returns an execution handoff at that handler address. This is a source inventory of the dispatch boundary, not a reconstruction of every handler's gameplay effect.

### Normal attack setup and common action boundary

- `Lufia2BattleAttackAction` at $81:A8A8 reads the 16-bit staged parameter, loads that item record through $81:F1C5, and derives an effect byte from the loaded item buffer. For parameter zero (the source's unarmed branch), it selects a fallback effect from the actor marker when the item effect is the sentinel $FF.
- It builds the attack message using the loaded item name and attack-message pointer. If the message pointer is absent, it selects a fallback string by checking the actor marker's sign and uses message bank $85.
- For a non-enemy, non-capsule actor it resolves the target record, reads a 16-bit value at target-record offset $6E, masks it to nine bits, and, when nonzero, loads that item record and prepares a second attack-message name. Source labels do not establish all semantic meanings of this target-record field.
- The handler ends by calling common actor-action routine $81:B057. That routine checks the action-disabled byte and, for the regular (non-alternate) path, resolves the battler and suppresses an actor whose status intersects the no-turn mask. It then invokes setup/message children and enters action presentation at $81:B08A.
- This maps attack setup and the transition into common execution/presentation. The actual damage/effect calculation, hit result, counter/follow-up behavior, and exact presentation semantics remain outside this bounded pass.

### Status tick pass

- `Lufia2BattleStatusTick` is entered at $81:C600 and visits five ally slots and six enemy slots. Each target is resolved through the target-record helper and checked for status bit $01 before the HP effect is applied.
- The HP effect reads the target's 16-bit field at record offset $11, programs the SNES divider with that value and divisor $14, then combines divider output with the random-fraction child before subtracting from the same field. This report does not name the status or turn the arithmetic into a guessed percentage formula.
- If the subtraction reaches zero or underflows, the routine clears the HP field, writes status $04 at record offset $0F, updates another per-record field at offset $BA, and conditionally updates experience/gold reward accumulators based on a caller-state sign check. The exact meanings of the $BA field and that caller-state condition remain unconfirmed.
- Each applied tick appends a presentation record in WRAM at $7F:0000 with marker $80, type byte $04, and the 16-bit negated tick amount. If any target was affected, the routine follows the battle presentation/input calls before returning.

## Inference and unknowns

- The encounter group shuffle and turn-priority helpers imply randomized encounter composition/order, but this report does not reconstruct the complete random distribution or RNG state consumption.
- Table names and field labels include some reconstructed/unknown naming. Exact table semantics should be corroborated against metadata, callers, and ROM bytes when available.
- The current source path does not by itself establish every battle start type, all scripted encounter cases, exact speed formula interpretation, target validity, status interactions, or battle result presentation.
- No battle run, replay, or ROM-to-source fixture was run in this workspace.

## Next bounded steps

1. Trace the concrete field and special encounter loaders into their source tables and record the produced battle-record layout.
2. Follow turn queue insertion/comparison to establish exact ordering and tie behavior, preserving 65816 widths and random call order.
3. Map action dispatch and status ticks as separate bounded reports, then connect caller flow to outcome handling.


## Turnqueue insertion and priority jitter

Source tracing of `battle_turn_order.c`, `battle_turn_queue.c`, and `battle_turn_priority.c` confirms the common queue contract:

- A turn entry is three bytes: actor byte plus 16-bit priority. `BattleInsertTurnBody` scans from queue start until an actor byte is zero or finds an existing priority lower than the new one.
- The comparison advances past entries whose priority is greater than **or equal to** the candidate. The queue is therefore descending by numeric priority, and equal-priority entries retain insertion order (new equal entries go after the earlier ones). Records after the insertion point shift backward by three-byte slots.
- Enemy and capsule slots are considered only when the corresponding actor-record pointer is nonzero and `BATTLE_STATUS_NO_TURN_MASK` is clear. Their staged priority starts as the 16-bit sum of base priority and priority bonus. The source then applies spread factor `$0D`, derives a range from the high product word (increment, compare with 2, then ADC carry), calls `BattleRandomFraction` twice with that range, sums both draws, and adds them around the original priority after subtracting one range.
- The final 16-bit correction has explicit underflow/overflow paths: if the subtracted base remains below zero after adding the draws, it loads the CPU direct-page register value into A; if addition overflows from a nonnegative base, it loads `$FFFF`. The input routine does not guard D=0, so interpreting the first path as a guaranteed zero clamp requires proving the caller's D state.
- Selected party turns take a different path in this source: the queued priority is base plus bonus, with no `BattleRandomizeTurnPriority` call in `BattleQueueSelectedPartyTurn`. Party action publication then inserts the staged turn through the same sorted queue.
- The queue WRAM declaration gives 12 three-byte entry slots. The actual insertion harness inserts 11 actors and confirms entry 11 remains the zero-actor terminator. The declared battle-record pointer capacities are 4 party + 1 capsule + 6 enemy = 11 actor records. The mapped round builders visit each of six enemy pointer slots once, the capsule pointer once, and party slots through the active count once; the selected-party path publishes one staged insertion per selected slot. Normal setup copies the active menu party count, whose add routine enforces a four-ID capacity; the two checked-in scripted scenario layouts set the party count to 2. This establishes a source-backed nominal bound of 11 queue insertions for these builders, with one terminator slot. Malformed or externally altered WRAM and other untraced entry paths remain outside this bound.
- `BattleInsertTurnBody` itself has no capacity guard. If called with 11 nonzero queue entries and an incoming priority no greater than the existing lowest priority, it finds the zero terminator in slot 11. Its backward shift loop decrements Y by three before comparing to the insertion offset. With 16-bit index mode, Y visits all 65,536 values before returning to the insertion offset 33, so the loop does not merely stop at the end of the queue.

This confirms the ordering and stable-tie rule from implementation source, and establishes nominal insertion capacity for the mapped round builders: at most 11 actor records plus a terminator. It does not confirm actual ROM priorities, random draw sequences for a battle, D-register caller state at every priority call, every possible special caller, or retail runtime behavior. No ROM-backed battle or runtime replay was run.

`tools/battle_turn_queue_capacity_test.c` was recompiled with `-std=c11 -Wall -Wextra -Wpedantic -Werror` against the existing decomp/resource libraries and passed 26 checks. In addition to the normal eleven-entry sorted queue and terminator checks, it performs a twelfth insertion with priority zero so the scan reaches the terminator. The actual reconstructed routine executes 65,536 backward-shift iterations, makes 196,608 shift writes plus three staged-entry writes, and touches the write span `$85:1B8F..$86:1B90` before returning. This is a controlled synthetic invocation of an out-of-contract state, not evidence that retail gameplay reaches it or that the pinned C matches the original ROM at this malformed boundary.

The party bound cross-checks also pass under strict warnings: `party_menu_membership_capacity_test.c` passes 411 actual-source checks for the four-entry active menu list, including duplicate rejection across all IDs `$00..$7F`; `battle_special_encounter_test.c` passes 20 checks including both special layouts' battle party counts of 2. These are synthetic source fixtures. They support the count bound in the mapped setup paths but do not prove authored encounter populations or the authored ID domain.

### Priority range and exact RNG draw budget

`Lufia2BattleRandomizeTurnPriority` stores the already-added 16-bit priority `P` at direct page `$4E` and the byte spread `$0D` at `$50`, then calls the 16×8 helper. That helper writes the 24-bit product to `$51..$53`; the routine reads `$52..$53` as `H = floor(P * 13 / 256)`. Its subsequent `INC A; CMP #2; ADC #0` yields `R = 1` when `H=0`, otherwise `R = H+2`. This is the unsigned range passed to both random-fraction calls. The staged sum `base + bonus` is already a 16-bit addition, so any wrap occurs before this range calculation.

Each `$85:DCEA` random-fraction invocation makes exactly three scaled-generator calls, with bounds `$80`, `$80`, and `$04`. It builds two bytes from the first two 7-bit results plus the two low bits of the third result, then multiplies the caller's 16-bit range by that 16-bit fraction through the SNES multiply helper. Thus each eligible enemy or capsule normally consumes six main-generator draws for priority jitter (two fractions × three draws); the two native-call handoffs must return normally for all six to be reached. The two scaled outputs are summed, then applied as `P - R + draw1 + draw2` with 16-bit carry/borrow checks. The underflow branch loads D (direct-page register), while the overflow branch loads `$FFFF`.

The D-register boundary is now narrowed: boot explicitly executes `TCD` with A=`$0000`; the checked-in USA listing's turn-queue caller at `$81:8821` executes `PHD` before its capsule call, and neither the `$81:C254/$81:C294` queue paths nor `$85:DD19` priority routine nor their traced `$85:DCEA`/`$80:834C` helpers contain a `TCD` or direct-page assignment. The normal source path therefore inherits D=0 and the underflow branch loads zero. This is a pinned-source/listing call-path conclusion, not an emulator capture across every indirect caller or arbitrary externally entered state.

**Evidence class:** arithmetic and draw count confirmed in pinned source; D=0 is supported by the boot initialization and traced direct caller path. Exact `P`, authored priority data, other indirect-entry D states, and original-ROM draw sequence remain unverified. No new runtime or ROM fixture was used.

### Direct arithmetic boundary harness

`tools/battle_turn_priority_test.c` now calls the actual `$85:DD19` helper with a synthetic child that models the `$80:834C` 16×8 product and supplies two controlled `$85:DCEA` results. Four cases verify the `$52` product-high read and `H=0 → R=1`, `H=1 → R=3`; equal-range propagation to both fraction calls; the final `P-R+draw1+draw2` result; the below-zero route loading D; and the no-borrow overflow route loading `$FFFF` at maximum 16-bit priority. All cases check return PC, DB, stack, accumulator width, and one multiply plus two random-fraction calls. The boundary draws use synthetic values within each calculated range; they do not prove retail random outputs or an authored turn's priority.


## Queue capacity and removal contract

The fixed WRAM declarations are four battle-party actor-record slots and six enemy-record slots. `BattleQueueCapsuleTurn` contributes at most one capsule entry in its shown pass. If each eligible party/enemy/capsule slot is inserted at most once, the normal collection has at most `4 + 6 + 1 = 11` active entries in a 12-slot queue, leaving one zero actor terminator. `BattleInsertTurnBody` shifts the old terminator along with entries when inserting inside that normal capacity, but it contains no explicit guard for inserting beyond the allocated 12 records.

Queue maintenance has two different dead-actor paths:

- `Lufia2BattleInvalidateTurnQueueActor` scans entries to the zero actor terminator and changes matching actor bytes to `$FF`. `Lufia2BattleExecuteTurns` skips a nonzero `$FF` entry and advances by three bytes, so invalidation preserves the positions of remaining queued turns.
- `Lufia2BattleRemoveTurnQueueActor` searches the fixed `12*3` byte span; on a match it shifts later three-byte records left and zeroes the final slot. A miss returns at the span end without modifying the queue.

The source-wide producer census found three insertion routes in the checked-in C reconstruction: `Lufia2BattleQueueEnemyTurns` calls the insertion helper once for each of six enemy pointer slots; `Lufia2BattleQueueCapsuleTurn` calls it at most once; and `Lufia2BattleQueuePartyTurns` can publish at most one staged action for each loop slot. The party loop starts at slot zero and stops after incrementing X to `WRAM_BATTLE_PARTY_COUNT`, so a nonzero count N visits N slots. `BattleCopyPartyFormation` copies that field from the menu-party count, whose list has four active slots. Therefore, with a valid count of 1–4 and one invocation of each builder, the mapped producers contribute no more than 11 entries. The queue insertion body has no independent guard, and the party loop has no zero-count special case: a synthetic count of zero makes its 8-bit do-while pass traverse 256 slots. That malformed WRAM case and multiple invocations before queue consumption are not shown to be reachable in retail play.

Party-count provenance narrows the condition but does not prove its authored value. `Lufia2InitializeDefaultRecords` sets DBR to `$85`, then copies five bytes from the default-record data pointer `$B2A1` into the menu party-count byte at `$0A7A` and the four adjacent party-ID slots, ending before `$0A7F`. `BattleCopyPartyFormation` copies that count byte into battle WRAM `$153C`. `Lufia2PartyAddMenuMember` caps additions at four and rejects duplicate IDs; `Lufia2PartyRemoveMenuMember` refuses to decrement a one-member party to zero.

The save path does not preserve the menu count as a stored field. `Lufia2SavePackState` copies five header bytes by descending Y from `$0A7F` through `$0A7B`; the packed record contains the extra `$0A7F` byte followed by the four ID slots in reverse order. Restore copies those bytes back, then the `$81:F789` party-pointer rebuild reads all four IDs. `CountSavedPartyMembers` scans `$0A7B..$0A7E`, counts bytes whose sign bit is clear, and stores that count at `$0A7A`. Thus ordinary valid IDs `$00..$7F` reconstruct a population count while `$80..$FF` are treated as empty/invalid slots. The updated `save_state_restore_recovery_test.c` now seeds those four IDs in the saved payload and lets the actual restore and pointer-builder source run; its existing fixture verifies reconstructed count 2 without a test child rewriting the IDs. The default bytes at `$85:B2A1` remain unavailable, and a save whose four slots all have bit 7 set would reconstruct count zero; authored/reachable status of that state remains unknown.

The `tools/battle_turn_queue_capacity_test.c` harness executes the actual `Lufia2BattleInsertTurn` wrapper for eleven normal synthetic entries and one deliberately over-capacity entry (26 checks total). It confirms descending order, stable ties, caller DB/stack restoration, the normal zero terminator, and the malformed append's 65,536-iteration wrap sweep into the next bank. This does not establish that a retail caller can construct the malformed queue or that original-ROM behavior matches the reconstructed source. The producer census is source-only; no full queue-builder composition with authored records or retail runtime was run.

`tools/battle_party_turn_count_boundary_test.c` also executes `Lufia2BattleQueuePartyTurns` with synthetic count 1 and count 0. Count 1 reads the count once and returns after one slot. Count 0 reads the count 256 times and returns after visiting X=`$0000..$00FF`; X is `$0100` on exit because the incremented 16-bit index is compared through an 8-bit accumulator. Null synthetic party pointers leave the queue untouched. This confirms the malformed count loop in the pinned source, not a retail state or gameplay path.

The companion `tools/battle_turn_queue_removal_test.c` executes the real invalidation and removal routines with synthetic queue records. Removal tests first, middle, and last positions, compacts following actor/priority triples, clears the final occupied slot to zero, and confirms a miss leaves all four records unchanged. Invalidation marks every matching actor byte `$FF` while preserving the other actor slots and the zero terminator. All five grouped checks pass. These fixtures use a nonzero script context and controlled bank-$85 WRAM aliases; no native turn execution, retail actor markers, or gameplay queue was observed.


## Queue consumption and turn dispatch

The executor `Lufia2BattleExecuteTurns` at `$81:890A` reads the actor byte at the current queue cursor. Actor `$00` is the end marker: the routine runs the post-queue children at `$81:C600`, `$85:9099`, and `$85:8F67`, then leaves the loop. Actor `$FF` is a tombstone: it bypasses action loading and dispatch, then the cursor advances by one three-byte entry. Any other actor byte is passed through `$85:CDAA` to load its action record and `$81:A79A` to stage/route the action; afterward the executor calls `$85:93B7`. A carry result from that follow-up exits the loop early. On either loop exit, a separate cleanup call at `$81:894B` runs before the tilemap restoration work. The exact side effects of the `$85:93B7` call are not inferred here.

At `$81:A867`, action dispatch initializes the target request and classifies actor marker `$20` separately. For any other marker it loads that battler's status and tests `BATTLE_STATUS_NO_TURN_MASK` (`$2C`); a set bit routes directly to `Lufia2BattleSkipAction` at `$81:A8A7`, which returns without entering a concrete action handler. Otherwise the low five bits of the staged action type select a word from the dispatch table at `$81:A867`; the source maps entries to attack, spell, item, defend, continue/collective, capsule, wait, alternate/follow-up, and other handlers. This dispatch-time check is distinct from the earlier queue-eligibility check: it can suppress an actor whose status changed after the queue was formed.

These are source-level control-flow facts from `battle_actions.c`, `battle_action_dispatch.c`, and `battle_action_handlers.c`. They do not establish original-ROM table bytes, every action handler's effects, or the runtime ordering of status changes. No ROM fixture or battle replay was used.


## No-turn status-mask cross-check

`BATTLE_STATUS_NO_TURN_MASK` is the composite byte mask `$2C` (bits `$04 | $08 | $20`), not a single status bit. The source separately names `$04` as `BATTLE_STATUS_DOWNED`. The status-recovery path iterates and rolls cure checks for bits `$20`, `$10`, and `$08`; therefore `$08` and `$20` are individual status flags handled by that path, while `$10` is not part of the no-turn mask. Their player-facing names and full set/clear conditions are not established by this source trace.

This ties the same mask to three points in the turn lifecycle: enemy/capsule queue eligibility, the action dispatcher recheck, and actor-action presentation gating. The repeated checks can suppress queueing or later execution/presentation when one of the masked bits is present. The generic status-roll code has a per-bit rolled-mask/merge path, but this audit does not decode original status tables or promote unnamed bits to specific ailments. Source files: `battle_internal.h`, `battle_turn_order.c`, `battle_action_dispatch.c`, `battle_action_presentation.c`, `battle_status_recovery.c`, and `battle_target_action.c`. No ROM/runtime validation was performed.


## Timed status expiry path

The status expiration wrapper returns at `$85:90BB` and runs the shared status scan with the recovery flag clear. The scan forms target masks from two selector pairs: `($00,$10)` and `($80,$20)`; each mask shifts right through its bit positions until the final one is visited. For each resolved nonzero battler record, `BattlePrepareStatusTarget` skips the target when `BATTLE_STATUS_DOWNED` (`$04`) is present.

For an eligible target, `Lufia2BattleTickStatusMessage` checks the selected status/effect record for `$80` (the source's timed-record flag). If set, it decrements the record timer at byte offset `+6`. A nonzero remainder returns without clearing the actor status. When the timer reaches zero, the code clears only bit `$80` from the actor's status byte, then builds the status name, selects expiration phrase index `6`, and displays the status message. This path does not clear the no-turn mask components `$04/$08/$20`; source does not identify which actor-status bit corresponds to a given status/effect record here.

The caller is now identified: after the zero actor terminator, `Lufia2BattleExecuteTurns` at `$81:890A` calls `$81:C600`, then `$85:9099` (`Lufia2BattleExpireStatuses`), then `$85:8F67` (`Lufia2BattleRecoverStatuses`), and only then leaves the loop. Thus these two scans run in that order on the ordinary end-of-queue path; the early carry break from the live-entry follow-up jumps past this terminator-only sequence. This is a source-level call-order fact, not a runtime observation; no ROM-backed expiry case was checked.


## Status-scan target slots

The two selector groups resolve through the same battler-pointer layout as other battle target helpers. Lufia2BattleTargetRecord at $81:B2B5 finds the lowest set target bit among mask bits 0–5, adds index 5 when bit 7 marks the enemy side, and loads the pointer at $0A64 + 2*index. The scan's first masks are $10,$08,$04,$02,$01, producing indices 4 through 0: index 4 is the separate Capsule pointer at $0A6C, and indices 0–3 are the four party pointers at $0A64–$0A6A. Its second masks are $A0,$90,$88,$84,$82,$81, producing indices 10 through 5, the six enemy pointers at $0A6E–$0A78. Missing pointers and downed records are skipped before timer handling. This is a source-backed roster join; it does not identify original character/enemy data or guarantee that every slot is populated in every battle.


## Status-icon records and animation

The icon updater at $85:91A1 walks five four-byte marker records at WRAM $1479–$148C in lockstep with five pointers read from $0A64,$0A66,$0A68,$0A6A,$0A6C. Those are the four party pointers and the Capsule pointer, so the five party-side target indices also have five status-icon slots. For each nonzero pointer, it copies the battler status byte ($0F) into marker-record byte +1. When a nonzero status first appears after a zero status, the updater writes $FF to the record timer byte +2 and the marker's first byte; when status becomes zero it clears the first byte.

The animation routine at $85:8850 visits exactly five records. It hides a marker if the record's first byte is zero, the associated pointer is absent, the battler has the downed bit ($04), or no status bits survive mask $3B. Otherwise it advances a timer and, at the table-selected period, cycles through up to 10 icon positions using ROM mask/tile tables and updates the corresponding 13-byte sprite-state record. This confirms the Capsule is included in the five-icon status path. Exact table values, icon-to-status names, screen placement parity, and runtime behavior remain unchecked.


## Status-icon table availability check

The USA listing contains code references to mask/tile tables at $85:9EA6/$85:9EB0 and period tables at $97:B418/$97:CA5E, but it does not provide usable values for those locations. The nearest bank-$85 listing region has code/data at $85:9E37, then resumes at $85:9F03; the icon tables lie in the omitted gap. The USA listing has no bank-$97 org regions. scripts/program_listing.py documents and implements a code-only image, leaving graphics, text, maps, and sound zero-filled, so the generated image cannot recover the table values or serve as a playable ROM. Table-to-status and table-to-tile mappings remain unknown pending an authorized matching ROM/data source.


## Recovery roll and accumulator dataflow

The recovery scan invokes the cure routine in status-bit order $20, $10, $08. For a bit that passes its BIT test, it loads scale bound 7, calls the RNG scaler at $80:8299, and compares returned A with 4. Equality clears that one bit from the battler status and emits the associated name/phrase/message path; the table uses phrase indices 1, 3, and 5, respectively. No uniform-probability claim is made here.

The C trace does not reload the battler status byte before each later BIT test. After a successful eligibility test, A can be replaced by the RNG result; if cure succeeds, later child/message calls can also change A. The source comment explicitly preserves these child-returned A values. Therefore this is not safely summarized as three independent tests against one cached status snapshot: whether later loop bits are reached depends on the exact A dataflow. The USA listing has no $85:8Fxx segment for this routine, so this register detail could not be cross-checked against the listing; no ROM/runtime case was available.


## Status-marker frame and clear lifecycle

The status-message path calls marker synchronization at $85:904E, then status-message frames enter the $85:EC81 frame-input upkeep. That upkeep calls $85:919C, which forwards to the five-record animator at $85:8850 before waiting for a changed frame counter at DP $40. The status-message loop requests 45 such input frames; therefore that path advances marker animation through each of its 45 frame-input iterations, subject to the actual frame counter and child flow. Other battle services also call frame input, so $85:EC81 is a shared upkeep path, not exclusive to message display.

At battle-results entry $81:D9E1, the routine calls one frame-input service, then $85:91E0 clears the first byte of each of the five four-byte marker records and clears five 16-bit sprite-state words at stride 13. It does not zero every byte of the marker records: the copied status and timer bytes are outside that clear loop. The sentinel and sprite visibility state are cleared, not the underlying battler statuses. Full lifecycle outside this results path remains open.


## Party-order swap keeps status records attached

The battle formation swap path first chooses two party members and then swaps the party IDs, the corresponding two-byte battler pointers, and both complete four-byte status-icon records. It swaps record halves at offsets 0–1 and 2–3, so status byte, timer, and marker state move together with the selected party pointer. It then swaps formation blocks and redraws. Selection is gated when the battle party count is one; the picks are party slots, so the Capsule pointer/icon at target index 4 is outside this party-order swap. This is a source-level ordering/lifecycle fact, not a runtime visual check.

At `$81:C89E`, the formation path requests target mode `$23` from `$81:D4E0`, then scans the returned byte for two selected party positions. The actual `BattlePickSwapMembers` helper has a zero-bit counter initialized to four: set bits record a position and do not consume that counter; four clear bits hand off at `$81:C8BC`. An exhaustive 256-byte synthetic harness confirms the exact positions, residual mask, and handoff state. A second harness executes the actual `TargetPublishSelectionMask` for all 16 subsets of four party slots. The target-selection source builds four party records and one Capsule target record, sets the Capsule unavailable, and publishes the selection bits from those five records; the harness confirms the child can set only the four party bits even if the unavailable Capsule’s selected byte is nonzero. Thus malformed high-bit masks are outside the normal target-source output contract, while fewer-than-two low bits still hit the exceptional handoff if supplied. This is a source-level join, not authored runtime evidence or a retail-ROM comparison.

`battle_party_order_swap_records_test.c` directly executes the actual `BattleSwapPartyEntries` for every unordered pair of four party slots. It confirms the party-ID byte and 16-bit battler pointer swap together, the complete four-byte status/icon row (status plus timer halves) follows that member, and unselected rows—including the separate fifth Capsule row—are unchanged. It also checks stack/data-bank restoration and the helper’s M16 return width. These six synthetic pair checks validate the record movement; the subsequent formation-block swap/redraw and live rendering remain separate paths.

`battle_formation_block_swap_test.c` next executes `BattleSwapFormationBlocks` for the same six pairs. It seeds distinct per-slot bytes in the seven-byte `$1499` rows, six-byte `$14E6` rows, and thirteen-byte `$1434` state records, then checks the exact pairwise permutation and untouched rows. Its bus models writes to SNES multiply registers `$4202/$4203` and product reads at `$4216/$4217`; the source performs six multiply starts per pair, and stack/data-bank plus final X/Y offsets are checked.

`battle_formation_member_redraw_test.c` executes the actual value staging and four-member draw loop with IDs `{3,1,6,2}`. It checks each ID-indexed value at the 13-byte stage stride and child inputs 0,1,2,3. `battle_formation_redraw_flow_test.c` runs the full `BattleRedrawFormation` function with synthetic child returns and checks the 18-call sequence, target/site/frame sizes, all four member-child calls, staged values, final rebuild request, and stack. This establishes the source orchestrator and its call order; actual child effects and rendered pixel parity remain untested.

`battle_formation_cursor_layout_test.c` executes `FormationLoadCursorLayout` for button-derived selectors 0–3. Each case checks the loaded 16-bit X offset, the DP cursor-position word, the selected three-byte layout staging, and the first layout byte’s `-8` adjustment. This proves selector and staging behavior with synthetic tables; it does not identify the authored cursor positions/layout records or prove pixel placement.

The data dependency is bounded separately. `FormationLoadCursorLayout` shifts held-button byte `$47` right twice and masks to selector 0–3, then reads a 16-bit offset from absolute `$B576,Y` using the current DBR and reads three bytes from long table `$97:B55E + X`. It stores the first byte minus eight at DP `$00`, the next bytes at `$08/$09`, and the selected X at DP `$26`. `BattleDrawCommands` and `battle_command.c` consume the same `$97:B55E` table, with a second layout starting at `$97:B567` for the post-selection command rows. The checked-in USA listing contains references to `$97:B55E` but no `org $97` data segment; the generated image is zero-filled at LoROM offset `$0BB55E` (and the next 48 bytes are all zero). Those zeros are omitted-data fill, not authored layout values. `$B576` is a DB-relative address in the caller’s bank, not a fixed `$81:B576` ROM pointer. The exact DBR at the native caller boundary is not established by the function metadata or the local `BattleContextCreate`/`BattleCall` wrapper: those set the return/PB bank and simulate the call frame, but do not assign DBR. The cursor tests deliberately supply synthetic DBR `$7E`; they do not prove retail lookup bank. Exact positions, tiles and layout bytes require the missing authored data or exact ROM, and resolving the runtime DBR requires tracing the native caller state through the preceding child calls.


## Command-selection versus turn-execution masks

The source uses two distinct masks. Party command selection and priority-bound collection test BATTLE_STATUS_NO_COMMAND_MASK = $3C (bits $04,$08,$10,$20); a nonzero result skips new command input and excludes that slot from the priority bounds. The party turn builder separately tests status bit $10 (named BATTLE_STATUS_TURN_SELECTED) and publishes action type $0F with base+bonus priority. Queue execution and dispatch test BATTLE_STATUS_NO_TURN_MASK = $2C (bits $04,$08,$20), which excludes $10. However, the recovery path also tests bit $10 as one of its recoverable status bits, and the follow-up path reads it as a condition. So the safe finding is that bit $10 has different phase-specific consumers; do not treat it as pure queue bookkeeping or assign it a player-facing status name from this evidence. No runtime case was run.


## Enemy formation reorder and target remapping

The source's `$85:E174` enemy reorder path is a conditional repair step: it scans six display slots and returns immediately when all active enemy columns are already ordered. Otherwise it builds a slot-index permutation from the six `column-origin` values, using `$FF` for absent display records, and sorts those keys ascending. Equal keys are swapped too, so this is not stable for ties; the six-slot `sort-order` table is the authoritative permutation for the subsequent copies.

The permutation is applied to the six enemy display-record columns (eight 6-byte fields), six 7-byte auxiliary records, six 190-byte battler records, and six 12-byte enemy action records. The pointer table is also rebuilt from the reordered/empty slots. A per-old-slot bit map at data-bank:`$1275` is constructed from the new order. For target bytes with bit 7 clear, `RemapEnemyTarget` converts each set old enemy-slot bit to its new slot bit and starts the result at `$80`; bytes with bit 7 set are left untouched by that helper. It applies to a fixed list of action-record target fields, scratch action targets, and battle action work. The three-byte turn queue is then scanned until its zero actor terminator: `$FF` tombstones are skipped, and live actor bytes are remapped through the same permutation.

This path preserves enemy record/action/target identity when display order changes. It does not disclose how an enemy chooses its action or the meaning of the underlying battle target-table data. Source only: no ROM values or runtime formation were checked.


## Enemy action record producer boundary

The shared action loader clarifies what the reorder path moves, but does not close enemy decision logic. In the action-load path, child `$85:CCCE` clears the 132-byte action work area; it does not select an enemy action. The loader then calls `$85:CDFA`, whose code selects a pointer-table entry using the first set bit of A.low plus a bit-7 offset, and copies 12 bytes from `$7F:0000 + X` into the record addressed by direct-page `$B8`. The related turn-record loader uses DP `$B5`. The reorder routine stores six 12-byte enemy action records beginning at `$7F:F5A6` and repairs target fields in those records after enemy-slot permutation. The table data at `$85:9EEC` is unavailable.

One producer for the pointer-selected staging slot is now identified for the party path: `Lufia2BattlePublishPartyAction` (`$85:92D8`) calls `$85:CDFA` with the staged party actor marker, then writes four 16-bit fields from `WRAM_BATTLE_STAGED_ACTION` to `$7F:0000 + X` at relative offsets `0, 2, 6, 8`. The separate `Lufia2BattleQueueStagedPartyAction` caller uses the same pointer-selection helper to enqueue the staged actor/priority. This proves part of the party-side slot lifecycle; it does not establish a producer for the bit-7 enemy selector path or the six enemy action records at `$7F:F5A6`.

In the checked-in C source, the only direct base use of `$7F:F5A6` is the reorder path; the USA listing's visible references to that region likewise sit in the reorder routine. Dynamic/indexed or indirect enemy producers are not ruled out. Thus the clear, pointer-selection algorithm, party-side slot writes, 12-byte record copy, and enemy reorder are mapped; enemy-side staging writes, selected table contents, complete enemy AI choice rules, and the remaining record-field semantics remain unknown.


## `$85:CDFA` selector call sites

The checked-in USA listing has four direct `JSR $CDFA` sites. Two lie in party-turn construction: the caller loads a party-slot-derived byte from `$96:FFEC`, stores it in the action work header, and uses it to select a record pointer before writing staged fields. The other two are the generic `$85:CDBB` turn-record and `$85:CDE5` action-record copy loops. The C model preserves the same split: party publication invokes `Lufia2BattleActionRecordPointer`, while the record-copy wrappers use its returned X and destination pointers `$B5`/`$B8`.

For selector byte A, `$85:CDFA` writes A.low to `$09FB`, adds index base 6 when bit 7 is set, then right-shifts until the first set low bit yields the index; it reads the corresponding 16-bit pointer from `$85:9EEC + 2*index` into X. A selector with no set bit has no explicit loop bound and keeps shifting the backing `$09FB` byte until a set bit appears. This is index arithmetic, not a decoded table schema: values at `$85:9EEC` and meanings for every selector remain unavailable. In particular, the party-derived source byte does not by itself prove how enemy AI chooses its actions.


## Shared `$85:9EEC` table consumer in the party status panel

The table base is also read by `Lufia2BattleDrawPartyStatusDetail`'s `$81:E290` status-icon path. `DrawPartyStatusIcon` loads a byte from stack offset `+1`, doubles it for a word lookup at `$85:9EEC`, then uses the returned X as a pointer into `$7F:0000`; it reads byte `+6` from that pointed-to slot and uses it to select a status-icon tile through `$85:9E7F`. Separately, `$85:CDFA` indexes the same word table from a one-hot selector and the action-copy path transfers 12 bytes from `$7F:0000 + X` to the action/turn record destination.

**Confirmed from source:** the same pointer table and `$7F:0000` staging area serve both the action-record copy and this party-panel status-icon lookup; the UI path reads a byte at slot offset `+6`. **Not established:** table contents, which stack selector values occur, whether all table entries point to uniform 12-byte records, or any complete enemy AI selection rule. This shared consumer narrows the table's observed use but does not decode its data.

## Enemy-side battler-script dispatch

The source does map the execution route after an enemy-side actor is staged. `$81:A79A` tests the sign bit of actor byte `$7F:FF4E`; the enemy-side branch calls `$85:CDD0` to load the action record, restores the actor byte, then calls `$81:B1C9`. That routine resolves the current battler record via `$81:C5CF`, reads the word at record offset `$4A`, and branches on zero. For nonzero, it reads the byte at offset `$50`, resolves its character record through `$81:FCE2` (bank `$96` table at `$96:85C0`), installs that record pointer and bank in `$0A42/$0A44`, and enters `$81:FAC9` with the preserved `$4A` script offset. For zero, it enters the fallback script `$85:EF20` instead. `$81:FAC9` is a relative-script adapter, not the VM body: it adds the supplied Y offset to base pointer `$0A42`, pairs it with bank `$0A44`, installs the resulting pointer in DP `$BB/$BD`, and calls the battle-script VM at `$85:B452`.

This confirms a per-battler script execution path for enemy-side turns, plus a default script fallback. The meanings of these record fields beyond their observed use, the selected `$96` script bytes, script conditions, and how the battler-record script offset is authored or varies per enemy remain open without the table/data payload and runtime trace. Do not equate this route with a complete enemy AI decision model.

`tools/battle_enemy_script_route_test.c` calls the actual `$81:B1C9` route with controlled battler records and routes child calls through the real `$81:C5CF` target-pointer helper, `$81:FCE2` character-record pointer helper, and `$81:FAC9` relative-script adapter. A nonzero `$4A=$4567` with synthetic character pointer `$A5C0` reaches the VM at `$96:EB27`; `$4A=0` skips character-record lookup and reaches `$85:EF20`. The same test calls `$81:B1A3`: configured offset `$0102`, base `$A000`, bank `$96` reaches `$96:A102`; zero offset selects `$85:EF20`. The new eighth check runs actual `$85:B452` from the enemy battler route with synthetic script bytes `$28,$00` and synthetic dispatch words. The VM writes action code `$0001` and argument `$0000`, consumes END, and returns with cursor `$96:EB29`. This closes a source-level execution chain from an enemy record's relative script offset to one action request. It does not establish authored enemy records, script bytes, real handler table words, or a full AI policy.

## Decision pipeline boundary: turn queue, battler script, action request

Three source layers are now distinguishable. `Lufia2BattleQueueEnemyTurns` scans the six live enemy pointers, skips actors with the no-turn status mask, and inserts a randomized priority entry; this selects when an enemy is scheduled, not the action it will perform. At execution, the enemy marker takes the `$81:B1C9` route above: a nonzero record `+$4A` selects a bank-$96 script by character key at `+$50`, while zero selects the bank-$85 fallback at `$EF20`. The relative-script adapter `$81:FAC9` enters the `$85:B452` VM at the selected banked pointer.

The battle-script VM's action-request writers are separately traced in [battle script action requests](battle-script-action-requests.md): selected handlers write an action code and argument at `$7F:F454/$7F:F456`, which later battle selection/dispatch consumes. This establishes a data-driven script-to-action request architecture for the recovered source. It does not expose the per-enemy script contents, concrete `$96` record values, the fallback script bytes, or a full choice policy. The six-row `$7F:F5A6` producer gap remains separate; its known reorder/remap consumer does not establish that it is the sole action-choice path.


## Actor marker to battler-record resolution

The `$81:C5CF` lookup used by `$81:B1C9` resolves a one-hot actor/target marker to the live battler record pointer. It scans the low byte rightward to the first set bit; bit 7 is retained as the enemy-side selector, then the bit index is doubled for a word-table lookup. With bit 7 clear, the table is the contiguous WRAM pointer list at `$0A64`: bits 0–3 select the four party pointers and bit 4 selects the Capsule pointer at `$0A6C`. With bit 7 set, the six enemy-slot bits select the pointer table at `$85:9EC8`. Enemy turn collection builds these markers as `$80 | (1 << slot)` across its six pointer slots. Thus the enemy script lookup is tied to the correct live battler through the current queue actor marker. A zero input has no bounded scan in the source; table contents and a runtime zero-marker case remain unverified.


## Enemy battler-record construction and script key

`BattleInitializeRecords` initializes six enemy pointer slots from the word table at `$85:9EC8`, then loops six battle sprite-group keys at WRAM `$1345`. `$FF` clears the corresponding enemy pointer slot; a present key is stored to `$09F2`, the slot's preselected destination pointer is installed at DP `$B2`, and child `$81:FC0B` builds the new battle record. That builder stores `$09F2` at destination record offset `$50` and resolves the matching bank-$96 source record through the pointer table at `$96:85C0`. Thus `$50` is confirmed as the per-record character/sprite key consumed by the battler-script path.

The script path reads the word at battle-record offset `$4A` as a relative script offset, but the record builder sources many fields from the bank-$96 data and dynamically writes some slots. The exact `$4A` source field/meaning and concrete values are not identified here. The pointer-table and source-record bytes are absent, so this closes the record-construction route only at the source-code level.

### Bank-$96 script table data boundary

The packed game-data layout maps `$96:85C0` to LoROM image offset `$0B05C0`, in run 1220 of type `tables`, spanning image offsets `[$0A8000,$0B8000)`. This is a `tables.dat` payload region, not an omitted-code run. The checked-in `usa.asm` code-only listing assembles zero bytes at `$96:85C0`; those zeros are listing placeholders and do not establish an empty pointer table. No exported `gamedata/tables.dat` file or exact ROM image is available in this workspace, so the character-record pointers and scripts remain unavailable. Reproduce the classification with `python3 projects/lufia2/tools/gamedata_run_inventory.py --address 96:85c0`. The first-start export and file format are documented in [the text/data pipeline report](text-data-catalog-and-export-pipeline.md).


## Source of the `$4A` script-offset word

A follow-up through `$81:FC0B` found the generic producer for this field. After copying fixed spans from the selected bank-$96 character record, `Lufia2PartyNewRecord` parses a zero-terminated sequence of 3-byte entries: one selector byte, then a 16-bit payload. For selectors at least 6, it computes destination offset `$48 + 2*(selector - 6)` and copies the following word there. Selector 7 therefore writes the word at destination `$4A`. Since enemy initialization calls this same builder and `$81:B1C9` consumes record `$4A` as the relative script offset, the source-level producer is now narrowed to selector-7 payload in that enemy's bank-$96 source record.

This confirms the conditional copy mechanism, not the actual selector-7 values or whether every enemy source record contains that entry. Exact script offsets, the referenced script bytes, and per-enemy variations still require raw table data and runtime verification.


## Enemy action staging producer remains outside recovered C

The pinned `Lufia2Decomp` source defines `WRAM_BATTLE_ENEMY_ACTION_RECORDS` as `$7F:F5A6`, length 72 bytes, and the enemy reorder routine treats it as six rows of 12 bytes. `ReorderEnemyActions` copies those 72 bytes to scratch and writes the rows back according to the formation permutation. `RemapEnemyActions` then applies enemy-slot target-bit remapping at selected row fields and at two adjacent result/work locations. This establishes that the 72-byte area is live per-enemy action staging data and that formation reorder preserves slot association.

A targeted search of the pinned `lib/lufia2-decomp/src/battle` tree finds no other reference to `WRAM_BATTLE_ENEMY_ACTION_RECORDS`; the other shared action loader selects a table pointer and copies 12 bytes from `$7F:0000+X`, but does not identify who populated that staging span or `$7F:0000`. Therefore the enemy action record producer, field meanings, choice logic, and concrete record values remain unknown in the recovered C source. The reorder consumer is not evidence for an AI policy. This is a source-search boundary only, not proof that the original game has no producer; raw code/data and runtime tracing are still required.


## Native-listing cross-check of enemy action row fields

The checked-in USA code listing contains the same `$85:E174` formation routine. Its 72-byte reorder copies the six rows by 12-byte stride. The following target-remap calls access each row's byte at offset `+0` and at offset `+2`; the helper tests bit `$80` and only then remaps the encoded enemy-slot bits through the current six-slot permutation. The first ten remaining bytes in each row are moved with the record but are not changed by this remap pass. This is a byte-level contract of the reorder routine only; it does not name those fields or show who populated them. The listing has four direct `$7F:F5A6` base references, all inside this reorder/remap sequence; this direct-reference count cannot rule out indirect writes through other pointers.


## Field encounter record load and post-battle persistence

`Lufia2BattleLoadEncounter` uses the field-record route when `$7F:F8A3` is zero: `$7F:F8A4` selects a record by multiplying it by 10, with record base `$7F:F756`. `LoadFieldEncounter` reads six bytes into the enemy group slots `$1345..$134A`, then reads the following byte into encounter-flag scratch before computing/storing the active enemy count and loading dimensions. This establishes the consumed prefix of each field record; names and meanings for the trailing bytes are not assigned here.

After the battle loop, `$85:EEA1` collects remaining enemy group keys from non-null enemy pointers whose status byte at record offset `$0F` has bit `$04` clear. It packs one bit per retained enemy from the corresponding group-flag byte, pads remaining group slots with `$FF`, and stores the packed byte after the six group keys. The write index is `$7F:F756 + 10 * $7F:F8A4`; seven bytes (six group slots plus the packed byte) are written, while the other bytes in the 10-byte stride are left untouched by this routine. The post-loop writer skips source values 1 and `$FF`; every other source proceeds through this remaining-record path. The source-1 world-map encounter and source-`$FF` special path therefore do not persist a field record through this routine. Other source-byte meanings are unresolved.

The field actor-contact path sets `$7F:F8A4` from actor ID minus `$50` and stages the contact-mode value at `$7F:F8A3`; the exact mode values and record population are not fully established here. This ties actor contact to record selection without inferring which actor types use which source values. Static source evidence only; no matching ROM data or runtime replay was available.


## Outcome byte and return to field

`$85:9418` (`Lufia2BattleCheckOutcome`) scans four party pointers and six enemy pointers. Null pointers are skipped; a non-null record is treated as still present for this scan when its byte at offset `$0F` has bit `$04` clear. If at least one side remains, the function returns without assigning a new outcome byte. If the scan reaches an outcome, no remaining enemy sets `$7F:F8A2` to 0; no remaining party while enemies remain sets it to 1 and invokes the party-status clear path. This documents the branch conditions; it does not rename the status bit beyond its independently established use.

Battle session completion runs `$85:EDBB` and then `$85:EEA1` before display teardown and register restoration. The field transition at `$83:83EB` then tests `$7F:F8A2`: value 1 checks map ID `$F0/$F1` and calls `$84:8B9C` for those maps, while other maps hand off to `$83:ACEF`; non-1 results proceed through the regular field-return fade. After that fade, sources other than `$FF` call `$83:B8BF`, then the transition calls `$80:E722` before returning. The exact story meaning of the `$F0/$F1` branch and `$83:B8BF` is not assigned by this trace.

The battle exit's fade choice also depends on result/source/resource: on outcome 1, nonnegative source bytes use the regular fade; negative source bytes use the special fade unless resource is 11 or 37. These are control-flow predicates only, not named encounter classes. No runtime execution or ROM comparison was performed.

### Party progression and later save boundary

The result byte separates battle-side mutation from field return. `BattleFinishMainLoop` calls `$81:D9E1` (`Lufia2BattleResults`) only when the result byte is zero. In that routine, the party-member loop checks battle-record status before adding the 24-bit battle experience reward to the party record at offsets `$5F-$61`; it then repeatedly calls the level-threshold helper and stat-growth helper until experience no longer crosses a level threshold. Party members marked downed skip the experience addition and level-up loop, but the routine still computes/displays their remaining-to-next-level line. Capsule experience uses a separate path. Gold reward is added to the 24-bit total at `$0A8A`; the battle counter at `$0B74` is incremented from `$7F:F8A5` unless the 16-bit sum carries, in which case the old counter remains. The optional reward scale gate and 24-bit clamp are in `battle_results.c`; concrete rewards and story labels are data-dependent.

`BattleCopyPartyFormation` initially takes active member offsets from `WRAM_MENU_PARTY_CHARACTER_OFFSET` and writes them into `WRAM_BATTLE_PARTY_RECORDS`. `BattleApplyScenario` can then replace that pointer list: selector 1 writes `$0BAD` and `$0EA5` (party-record slots 0 and 4 at `$BE` stride); selector 2 writes `$0D29` and `$0C6B` (slots 2 and 1); selector 3 only sets the encounter flag and leaves the pointers from the preceding setup. `BattleResults` loads a pointer from this table into X and writes the experience bytes through the pointed record. Thus the recovered standard and selectors-1/2 scenario routes update the selected party records in place; they do not first copy a separate party-stat record for reward calculation. `tools/battle_special_encounter_test.c` now checks both explicit layouts and the selector-3 flag path (20 synthetic assertions). This does not establish which authored encounters use those selectors or cover every scripted battle setup.

The same pointer model carries combat vitals. The target-record helper resolves a selected battle actor into X; `ApplyHitPointChange` and `ApplyMagicPointChange` write current HP at record `$11` and current MP at `$13`, and status/death writes use record `$0F`. For a party target that points into the active party record list, these are the live party fields. The later `$85:CA22` save pack reads HP `$11`, MP `$13`, and experience `$5F-$61` from that member record; it stores status through the packer that keeps only input status bits `$00/$02` (`status & $05`). Therefore current HP/MP and experience can flow from battle into a later saved party record, while the saved status byte is a two-bit projection of the in-memory status. The battle damage path is source-traced in [HP-change arithmetic](battle-hp-change-integer-path.md), and the serialization path is documented in [save/load record layout and call order](save-load-erase-menu-flow.md). This does not assert that every status bit or every battle-start route persists identically.

After the battle session, `$85:EEA1` may write surviving enemy-group keys and packed group flags back to the selected field encounter record. On a normal result, `$83:83EB` waits for uploads, fades, optionally rescans actor contact when source is not `$FF`, and calls `$80:E722` with fixed event selector 6; map event data can reject that call via the `$FFFF/$FF` sentinel. Result 1 instead takes the Ancient Cave defeat handler for maps `$F0/$F1`, or hands off to `$83:ACEF` for other maps. The field return code contains no direct call to the SRAM writer. A later save path packs seven party records, including HP/MP, experience and equipment bytes, through `$85:CA22` into the save payload; see [save/load record layout and call order](save-load-erase-menu-flow.md). These joins are source-based and do not prove record aliasing across every battle setup, every caller's save policy, or retail data values.


### Field contact rescan clarification

The `$83:B8BF` continuation is indexed as `Lufia2FieldProbeActorContact`; the field-trigger implementation describes it as a scan of actor slots 8–39 for contact/overlap with the leader, with contact-edge checks. Thus, for non-`$FF` source bytes, the battle exit re-enters the field actor-contact scan after the fade and before `$80:E722` resumes the field position/event path. This identifies the routine class from source naming and control flow; it does not prove which specific actor/event activates in a given map. See [field trigger paths](field-event-trigger-and-condition-paths.md).


### Battle return starts event-list entry 6

The post-fade call at `$83:8456` sets `X=0` and `Y=$000C` before calling `$80:E722` (`Lufia2FieldStartEvent`). That routine documents its selector as `Y/2`; `$80:E78D` converts the low byte of Y to the list key by shifting right once, so this call selects event-list entry 6 relative to the current field event base. The VM first checks that the current event base bank is not `$FF`, finds the entry/condition list, and if a matching script is available allocates a free event slot, stages the script pointer/bank and copies the direct-page event context. This traces a list-entry selector, not the actual script body or its map-specific conditions. See [field event VM pointer contracts](field-event-vm-execution-and-pointer-contract.md).

`tools/field_battle_return_test.c` exercises the transition with controlled CPU/RAM state and a child-call recorder. For result 0 it verifies the fade sequence, the source-not-`$FF` contact rescan, and the final event-list-6 call; source `$FF` skips only the contact rescan and still reaches event entry 6. For result 1 it verifies the `$F0` Ancient Cave handler and the non-Cave `$83:ACEF` handoff. Its synthetic bus models the fade flag clearing asynchronously. At the final `$80:E722` call the child invokes the actual `Lufia2FieldStartEvent` routine with event-base bank `$FF`; the routine returns at `$80:E72A` without allocating an event slot. It checks control-flow and arguments, not NMI timing, event-block contents, or visual output. Twenty-eight assertions pass.


### Map-ID supplies the event base

The map event initializer `$80:E844` sets the base used by the post-battle entry-6 lookup. It indexes the event offset table at `$8F:8000` by `mapID * 3`, reading a 16-bit offset and a bank byte from `$8F:8002` at that same stride. Offset `$FFFF` stores `$FFFF` as the base pointer and `$FF` as the base bank, which makes `$80:E722` return without starting an event. Otherwise the initializer adds `$8000` to the offset and `$8F` to the bank byte and publishes those as the current 24-bit event base. The initializer also clears the 13 four-byte event-call records and stores a separate map parameter from `$91:B8B5` indexed by `mapID * 2`. Thus the fixed post-battle selector 6 is resolved against map-specific event data; table values and selected script content remain unavailable in this source-only workspace. See [map ID to event block](map-id-to-field-event-block.md).


## Special loss fade path for selected source bytes

`BattleFadeOut` selects `$85:EAEF` only when result is 1, source `$7F:F8A3` has bit 7 set, and resource `$7F:F8A4` is neither 11 nor 37. The `$85:EAEF` path loads message selector `$F22A`, sets message count to 1 and wait counter to 0, calls the sound-service entries `$80:96CC` and `$80:9692` with A=`$D2`, then iterates battler IDs `$0F` down to 0 through `$81:B444`. Its palette-level byte begins at `$40`; after a `$85:EC81` frame-upkeep call it subtracts 2 and repeats until the 8-bit result is negative. `$81:B444` reads the saved palette source at `$7F:F1DB`, converts colors to gray, applies the current level and writes color words to the CGRAM buffer. The routine then copies 512 bytes from the CGRAM buffer to `$7F:F1DB`, holds via 45 calls to `$85:EC81`, and applies a final brightness sequence starting at `$0E`, with four frame-upkeep calls per level while decrementing to a negative byte. This is a source-derived visual/audio/control-flow sequence; message text, sound meaning, exact source classes, and visual parity require original data/runtime evidence.


## Ancient Cave defeat map linkage

The result-1 `$F0/$F1` field branch calls `$84:8B9C`, indexed as `Lufia2AncientCaveDefeat` (not the general field/game-over handoff). The connection is corroborated by the session loader: destination map `$F0` invokes `$83:9E31` (`Lufia2AncientCaveGenerateFloor`) when a transition source map is present. The generator writes map ID `$F1` when cave floor is `$63` (decimal 99). Therefore the two map IDs in the battle-loss exception are confirmed Ancient Cave synthetic/session map IDs. The defeat handler sets inventory mode `$FF`, invokes `Lufia2AncientCaveResetParty`, increments a 16-bit defeat counter with wrap clamp, then stages field/reload flags and transition-source state. Exact user-facing defeat behavior and any runtime variation remain unverified. See [Ancient Cave report](ancient-cave-generator-and-state.md).


## Repository-wide enemy action staging reference boundary

A whole-checkout search for `WRAM_BATTLE_ENEMY_ACTION_RECORDS` and the raw address `$7F:F5A6` found the WRAM declaration/count plus one recovered C consumer in `battle_followup.c`: it copies the six 12-byte rows to a temporary buffer during enemy formation reorder, restores them in the reordered slot order, then remaps target bits only in bytes at row offsets `+0` and `+2` for rows beginning at `$F5A6,$F5B2,$F5BE,$F5CA,$F5D6,$F5E2`. The USA listing around the same reorder loop contains corresponding loads/stores and row-start fixups. No other direct symbol/address reference or producer was found by this search across `lib/lufia2-decomp/src`, metadata, and the listing. This narrows the evidence boundary from the battle subdirectory to the full checkout; writes through computed pointers, emulator/runtime code, or data-driven dispatch may still exist and are not ruled out. The action-row producer and AI choice policy remain unknown.

## Outcome-check caller contexts

The recovered C call sites place `$85:93B7` (`Lufia2BattleCheckOutcome`) at three distinct control points:

- `BattleBeginMainLoop` calls it at native return address `$81:8873`, before frame execution begins. The body of `$81:8873`'s outer caller is not part of this C wrapper, so this only establishes the entry check.
- `Lufia2BattleExecuteTurns` calls it at `$81:892E` after `$81:A79A` has prepared/routed the current queued actor's action. If the returned carry is set, the queue loop breaks before advancing to the next three-byte queue record. If clear, the queue cursor advances and execution continues.
- `Lufia2BattleRunActionPresentation` calls it at `$81:B0BB` after a frame-input call in one presentation branch. Carry set hands off to `$81:88D5`; carry clear resumes at `$81:B0C1`. This branch is an action-presentation checkpoint, not evidence that every action takes the same route.

Inside `$85:93B7`, carry clear means both party and enemy scans found at least one non-null record without status bit `$04`. Carry set means at least one side has no such record and the result byte was processed: enemy-side empty writes result 0; otherwise party-side empty writes result 1 and clears status on non-null party records. Before the result branches, it executes TSB with accumulator `$80` against the battle-control byte, setting `BATTLE_CONTROL_FINISHED` (`$80`). The TSB zero flag is overwritten by the next load before any branch uses it; the durable effect is the control-bit write. The three call sites therefore establish when the shared predicate can be rechecked and how its carry controls the turn/presentation continuation; they do not prove a complete battle-end policy, including all scripted exits or meanings of result values. Evidence: `battle_loop_internal.c` (`BattleBeginMainLoop`), `battle_actions.c` (`Lufia2BattleExecuteTurns`), and `battle_action_presentation.c` (`Lufia2BattleRunActionPresentation`) in the pinned source.


## Finished-bit propagation and main-loop exit

The `$85:93B7` outcome routine's `LDA #$80; TSB $0A13` sequence sets `BATTLE_CONTROL_FINISHED`; `OpTestBits(..., set=1)` models TSB and writes the ORed byte. This resolves the earlier uncertainty about the purpose of that instruction. In `BattleRunFrame`, an already-set finished bit first causes TSB/TRB-style `OpTestBits` with mask `$03` and `set=0`, clearing the two mode bits `$01/$02`. The frame still runs upkeep, sprite setup, and `$81:890A` turn processing; after those return it checks `$80` and returns `BATTLE_FRAME_FINISHED` instead of calling `$81:C240` and continuing another frame. `BattleFinishMainLoop` then branches on the result byte: nonzero returns directly; zero calls `$85:E7BC`, sets A to 29, then calls `$80:93FE` and `$81:D9E1`. This gives a source-level connection from outcome marking to loop termination and the result-0 follow-up. It does not label the result values or establish what each downstream child presents. Evidence is `battle_outcome.c`, `battle_loop_internal.c`, and the `OpTestBits` implementation in `core/cpu_ops.h`; no ROM/runtime trace was used.

## Result-zero reward continuation

`BattleFinishMainLoop` makes the post-loop split explicit: any nonzero result byte returns without the result-zero sequence; result 0 calls `$85:E7BC` (`Lufia2BattlePlayTransition`), sets A to 29, then calls `$80:93FE` (`Lufia2PlaySong`) and `$81:D9E1` (`Lufia2BattleResults`). This proves the branch submits song request value 29 to the shared play wrapper; the authored name/resource for ID 29 is not present in the available data. The transition child runs only when its `TRANSITION_ENABLED` byte is nonzero; otherwise it returns at its entry. `$81:D9E1` starts with frame input, status-marker synchronization and sprite rebuild, conditionally scales experience/gold from a battle flag, processes the item-reward word, awards experience across party records and the Capsule, adds gold, and updates the accumulated battle counter. Thus the source strongly confirms that result 0 is the reward/result-reporting route, consistent with `$85:93B7` assigning 0 when no eligible enemy remains. Result 1 is the separate terminal route for no eligible party while an enemy remains; this pass does not infer a localized victory/defeat label or all exceptional routes. Evidence: `battle_loop_internal.c`, `battle_transition_setup.c`, and `battle_results.c` in the pinned source. No ROM or runtime validation was performed.

## Enemy turn collector synthetic integration

`tools/battle_enemy_turn_collection_test.c` calls actual `Lufia2BattleQueueEnemyTurns`. The fixture seeds all six enemy-pointer slots, gives slots 1, 3, and 5 statuses intersecting the source mask `$2C`, and leaves slots 0, 2, and 4 eligible. With zero-filled RNG table bytes and zero base/bonus priorities, the collector inserts markers `$81`, `$84`, and `$90` in slot order at equal priority, leaves the next queue entry as the terminator, and advances the shared RNG index by 18. A second run sets base priorities 20, 40, and 60 for those slots; under the same zero-table fixture the helper stores 19, 39, and 59, and the queue orders them as `$90/$84/$81` (descending priority). Each eligible enemy consumes six scaled random draws: two fraction calculations, each making three scale calls. Twelve grouped checks cover caller state, queue order/values, terminators, and RNG index in both runs.

This confirms the collector's six-slot eligibility and scheduling side effects under a synthetic bus. It does not resolve any enemy action record or the AI policy that chooses actions; those remain behind the separate `$96` character/script and `$7F:F5A6` staging data boundary. It does not use authored priorities, real RNG state, an exact ROM, or a runtime trace.
