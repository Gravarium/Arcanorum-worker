## Current continuation — 2027-01-02

Added `tools/rom_event_list_index.py`, a fail-closed ROM parser for one map's `$80:E722` X/Y selector route. It resolves the map event base, X-relative pointer table entry, Y/2 key, all keyed records to `$FF`, relative script targets, LoROM bank rollover, and word reads crossing `$FFFF`. Six synthetic Python tests pass, including success/failure CLI hash-gate cases; complete Python discovery passes 61 tests. No exact ROM is mounted, so the parser has not emitted authored event rows.

## Current continuation — 2027-01-02

Added three X-selected event-list routes (`$0000`, `$000A`, `$8000`) with separate pointer entries. X=`$8000` forces the 16-bit base+X address to wrap and verifies that the pointer setter continues through the next bank's `$8000` window. Focused event-start test passes 22 baseline checks, 768 Y-index cases, and all 3 X routes. Full aggregate passes 330 direct + 13 dedicated + 1 resource smoke (344 C programs); cached Linux-GL host build succeeds. All inputs are synthetic.

## Current continuation — 2027-01-02

Expanded `tools/field_event_start_list_test.c` with a 768-run selector sweep: every low byte of Y at representative high bytes `$00/$01/$FF` resolves the key `(uint8_t)Y >> 1`, so low-bit parity and Y's high byte do not affect lookup. The earlier `$F000+$2000` target still starts at `$91:$9000`. Focused strict-warning test passes; full aggregate now passes 330 direct + 13 dedicated + 1 resource smoke (344 C programs), and the cached Linux-GL host build succeeds. No retail event rows or ROM runtime data are available.

## Current continuation — 2027-01-02

Extended `tools/field_event_start_list_test.c` with a target-pointer boundary case: event base `$F000` plus offset `$2000` publishes `$91:$9000` and still allocates the matched event slot. The source explicitly clears carry after the matched pointer is installed; carry set on the sentinel miss means no slot. Focused strict-warning test passes 21 checks, and the full aggregate passes 330 direct + 13 dedicated + 1 resource smoke (344 C programs). Exact US ROM and authored event-list bytes remain absent, so reachable retail offsets are unknown.

## Current continuation — 2027-01-02

Added `tools/battle_action_result_row_test.c`: the actual `$85:D94F` routine writes one synthetic 30-byte row through a modeled SNES WRAM port. Focused strict C11 warnings-as-errors passes, checking two word fields, 11 copied words, two result bytes, 30 writes, a following-byte canary, caller stack/PB/DB, the actual 11-row adjustment pass with its `$0080` marker, and an exhaustive 256-byte marker sweep proving only `$80` activates accumulation. Full aggregate passes: 328 direct + 13 dedicated + 1 resource smoke (342 programs). These are source-level synthetic inputs, not authored action rows or ROM runtime evidence.

## Current continuation — 2027-01-02

Mapped the action-result row lifecycle independently of the open input pointer: `$85:D94F` emits 30-byte rows to `$7F:F60C`; `$85:CF68/$85:CFAB` scan marked rows and add 11 word fields into action work. The exact raw offsets are documented, with semantic labels and authored contents still unknown. This does not resolve DP `$B5..$B7` at `$85:CE6F`.

## Current continuation — 2027-01-02

Direct caller census for `$85:CE21` found menu item, menu spell, alternate attack, and general action-presentation paths. Their visible immediate setup does not write DP `$B5..$B7`; the callee also consumes that pointer as inherited state. The earlier origin and authored 136-byte record are still unresolved.

## Current continuation — 2027-01-02

Separated the battle DP `$B5` roles: target-preparation source pointer remains inherited/unknown at `$85:CE6F`; menu-effect eligibility sets it to the saved action copy; turn-record copying uses it as a different destination pointer. The `$B8` pairing also differs by caller. Updated the battle report to preserve this distinction; no authored record join is claimed.

## Current continuation — 2027-01-02

The `$85:9510` action-message bridge is now separated from the open target-action producer question: its binding calls `Lufia2BattleCopyRecordName`, which copies/trims a loaded item/spell name into the text wait buffer and preserves A/X; it does not fill DP `$B5..$B7`. Authored 136-byte action records and any computed pointer setup outside this helper remain unresolved.

## Current continuation — 2027-01-02

Added `tools/text_flag_branch_exhaustive_test.c`, which executes the actual text `GOTO_IF_FLAG` opcode handler for every flag byte (0–255), both set and clear: 512 cases verify the mask/index calculation, branch/no-branch behavior, bank, CPU width state, and stack balance. Focused test and complete C aggregate pass: 327 direct + 13 dedicated + 1 resource smoke (341 programs). Python discovery passes 55 tests. These are source-level synthetic checks; the exact retail ROM is still unavailable, so authored flag assignments and runtime quest paths remain unverified.

## Current continuation — 2027-01-02

The map/event CLI now blocks table extraction on reference mismatch by default. Its diagnostics override must be explicit, and the CLI tests verify that no map rows are emitted by the default mismatch path. Full Python discovery now passes 55 tests; the generated code-only image remains rejected.

## Current continuation — 2027-01-02

ROM intake now has a fail-closed `rom_map_event_index.py --verify-reference PATH` mode. It checks normalized image size and SHA-256 without extracting map data, returning status 1 for mismatches; the generated code-only image was rejected in a CLI integration check. Added two synthetic identity tests; full Python unittest discovery passes 55 tests. This does not verify a retail ROM, which remains absent from the workspace.

## Current continuation — 2027-01-02

Verification recheck: full C aggregate passed 326 direct + 13 dedicated + 1 resource smoke (340 total); Python unittest discovery passed 53 tests; configured Linux-GL build `build/audit-linux-clean-gl` succeeded. These results validate the current source/tooling and synthetic fixtures, not a retail ROM comparison.

## Current continuation — 2027-01-02

Updated the Capsule action pipeline fixture so its final `$81:B057` callback invokes actual `Lufia2BattleRunActorAction`; synthetic `$0A5B != 0` exercises the source-defined early return at `$81:B089`. Focused strict C11 checks pass (four lookup cases), and the full aggregate passes 326 direct + 13 dedicated + 1 resource smoke (340 programs). Enabled presentation/effect execution and all authored Capsule lookup rows remain unverified. README and the Capsule battle report describe this boundary.

## Current continuation — 2027-01-02

Added `tools/text_choice_navigation_test.c`, which includes and executes actual `TextOpChoice` with synthetic input and menu state. Six cases check up/down movement, wraparound from index 0 to last and last to 0, up precedence when both directions are pressed, cursor tile erase/draw, A confirmation through a synthetic relative target, and B cancellation with unchanged script pointer/bank. Focused strict-warning harness passes 28 checks. Full aggregate now passes 326 direct + 13 dedicated + 1 resource smoke (340 C programs total). Choice table bytes, visible strings, confirmed target scripts, and authored menu use remain ROM-unverified. The palette-word harness also now composes actual `$80:B7C2` with a three-byte script operand crossing `$80:FFFF→$81:8000`; its focused count is 879,617 and aggregate passes.

## Current continuation — 2027-01-02

Traced the floor-zero caller condition beyond the generator: area transitions save the current map ID as transition source before selecting the destination; `LoadSessionMap` calls the floor generator only for destination `$F0` and nonzero source. Cave entry clears floor byte `$E696` but preserves adjacent theme byte `$E697` because A is 8-bit there. This corrects the earlier mistaken 16-bit-clear inference. The code proves these operations and guards but not their ordering for the actual entrance, since authored event/map records are unavailable. The Cave-entry fixture now checks both clear and preserve behavior. Targeted entry and floor-prelude tests pass (621 prelude cases), and the complete C aggregate passes 325 direct + 13 dedicated + 1 resource smoke (339 total).

Extended the area-transition mode harness with explicit destination `$F0` cases from current map `$42` and map `$00`. They confirm `$83:B76E` preserves the source map for the downstream generator guard; the cases stop at destination preparation and do not claim a complete session-loader transition. The area-transition harness passes 4,633 checks. Full aggregate passes: 329 direct + 13 dedicated + 1 resource smoke (343 C programs).

Full C aggregate now passes after the transition cases: 325 direct + 13 dedicated + 1 resource smoke (339 C programs total).

## Current continuation — 2027-01-02

Extended `tools/ancient_cave_floor_prelude_test.c` with floor-byte-zero behavior. The actual entry routine stores 16-bit zero to `$7F:E696`; if `$83:9E31` receives that value, 8-bit DEC wraps to `$FF`, division by 10 yields index 25, and control reaches the ordinary session-child handoff. The exact table data and first-entry caller reachability remain unknown. Focused warnings-as-errors passes with 621 cases. Full aggregate passes: 329 direct + 13 dedicated + 1 resource smoke (343 C programs).

## Current continuation — 2027-01-02

Composed actual Ancient Cave room placement, room linking, and duplicate pruning in `tools/ancient_cave_room_placement_test.c` across 256 deterministic initial RNG-table patterns (each byte value in entries 1–54, cursor zero). All layouts preserve the link terminator and caller stack/PB. 155 layouts emitted multiple links, 28 pruned duplicates, maximum link count was 9, and none showed extra dedupe draws beyond one per duplicated ordered room pair. This bounds the prior zero-link alias observation to a stress fixture not reached by this deterministic constant-byte sweep; it does not prove absence for retail RNG sequences. Focused warnings-as-errors and full aggregate pass: 325 direct + 13 dedicated + 1 resource smoke (339 C programs).

## Current continuation — 2027-01-02

Composed the Ancient Cave room-link builder with duplicate-link pruning in `tools/ancient_cave_dedupe_links_test.c`. On an alternating-row 16×16 synthetic grid, actual `Lufia2CaveLinkRoomCells` emits 240 vertical links and actual `CaveDedupeLinks` retains one link for each ordered room-ID pair, clears 238 duplicates, and writes the `$FF` terminator. Nine draw pairs cover 0/midpoint/255 boundaries for groups of 128 and 112. Identified why midpoint draws consume an extra RNG byte: the inner grouping scan compares cleared zero links against the grid pair at offset 0, even though the outer scan skips zero. The surviving midpoint link is followed by zero aliases, so a later outer iteration regroups them. A control test changes only grid[0], leaves the real links intact, and removes that extra draw. The cause is confirmed for this synthetic pipeline; reachability and frequency in generated floors remain open. The expanded focused harness now has 24 checks. The earlier full aggregate passed 325 direct + 13 dedicated + 1 resource smoke (339 C programs) before these latest harness additions.

Cross-checked the anomaly's caller against `Lufia2CaveBuildFloor`: room placement is followed by link generation and deduplication, then start/stair placement, treasure-room selection, object/chest placement, shaping, tile drawing, and decorations. Documented that order and the limited scope of the RNG observation in `research/ancient-cave-generator-and-state.md`. This is source-order evidence, not proof of generated-floor behavior.

Added nine paired control cases to `ancient_cave_dedupe_links_test.c`, for 24 focused checks total. The control alters only the no-link grid cell at offset 0 and confirms that the extra midpoint RNG draw disappears while the two real links remain. Focused warnings-as-errors build and run pass. Full aggregate rerun passes: 325 direct + 13 dedicated + 1 resource smoke (339 C programs total).

## Current continuation — 2027-01-02

Expanded `tools/ancient_cave_room_component_merge_test.c` to six actual-source cases. New checks cover isolated singleton removal, singleton promotion to an adjacent ID, disconnected same-ID reassignment, and a full 256-cell component. The full component visits all cells and wraps the 8-bit `$2D` count to zero; source cleanup clears bit 7 only for indices `$10..$FF`, leaving `$00..$0F` marked in this synthetic full-grid fixture. Focused strict-warning test and full aggregate pass: 325 direct + 13 dedicated + 1 resource smoke (339 C programs).

## Current continuation — 2027-01-02

Extended the Ancient Cave traversal fixture with three full-grid ID patterns in addition to the prior graphs and 3×3 sweeps. Alternating row IDs visits all 256 cells, emits 240 links and reaches worklist offset `$009D`; alternating columns visits 16 cells with no links; checkerboard IDs visits 16 cells and emits 15 links. The fully occupied all-ID-1 grid still visits all 256 cells with worklist high-water `$00BA`. The focused harness passes 6,831 checks, and all measured worklist writes remain below `$0100`; the full aggregate passes 325 direct + 13 dedicated + 1 resource smoke (339 C programs). This does not prove a universal bound for generated maps.

## Current continuation — 2027-01-02

Expanded `tools/ancient_cave_room_cell_link_test.c` from three to eight actual-source fixtures. It now checks up/down same-ID traversal without links, right/left same-ID traversal, right/left different-ID rejection, plus the two vertical cross-room link cases. Focused strict-warning compile/run and the full aggregate pass: 325 direct + 13 dedicated + 1 resource smoke (339 C programs). Larger multi-room graphs, worklist capacity, and generated-floor reachability remain untested.

## Current continuation — 2027-01-02

Composed the successful NPC interaction through the following field tick in `tools/field_actor_interaction_success_test.c`: actual `$83:BB08` actor interaction selects a synthetic actor-keyed Scene pointer with X=6, then actual `$80:9CB8` dispatches synthetic opcode `$01` (`WAIT_FOR_BUTTON`) on the next field tick after both timer children. The pointer advances `$87:8100→$87:8101`; text state changes `$80→$82`, prompt elapsed clears, and CPU frame state is restored. The fixture retains synthetic Scene/script bytes and controlled timer callbacks; it does not prove retail dialogue text or rendering. Focused strict-warning run and full aggregate pass: 325 direct + 13 dedicated + 1 resource smoke (339 C programs).

`tools/field_tick_text_engine_bridge_test.c` separately covers the same field-tick/text-engine bridge from a synthetic initial pointer at `$7E:8000`, helping isolate the field tick from NPC selector behavior.

## Current continuation — 2027-01-02

Corrected the NPC-to-text boundary: `$83:BB08` passes actor ID `$23` into actual `$80:BFE7`/`Lufia2SceneScriptSelectRecord`, which uses X=6 and writes the synthetic keyed target to `$09B7` (`TEXT_SCRIPT_POINTER`) and `$09B9` (bank). The composed harness now verifies `$87:8100`, then runs actual text-control preparation and typing-sound selection. Full aggregate passes 324 direct + 13 dedicated + 1 resource smoke (338 C programs). The fixture's Scene table and script target are synthetic, so retail NPC text content/rendering remains unverified.

## Current continuation — 2027-01-02

Cross-checked the `$80:C1DF` write target with text-engine consumers: `$1260` is `TEXT_TYPING_SOUND`, read by `TextTypingSoundDue` and sent through deferred sound queueing when due; it is not shown to be a script/event key. Renamed the harness to `field_interaction_typing_sound_test.c` and updated the report, coverage ledger, and composed interaction test wording. The source symbol keeps its upstream name, but local evidence now describes the field by its observed text/audio use. Retail actor-to-sound mappings remain unavailable.

## Current continuation — 2027-01-02

Added a composed synthetic success case in `tools/field_actor_interaction_success_test.c`: actual `$83:BB08` claims an eligible actor, points it toward the leader, calls actual `$83:BB76` event-control preparation, and invokes actual `$80:C1DF` to set typing-sound code `$4A` from `$1291=$A0`. It checks text state `$80`, reset caller/return banks and window-tile base, field-control pending `$FF`, print countdown, and PB/DBR/stack return state. The actual X=6 Scene selector resolves synthetic actor key `$23` to `$87:8100` and writes `$09B7/$09B9`; Scene bytes are synthetic, while actor-record/group-facing/actor-ID lookup services remain controlled. No retail script body or rendered dialogue is proven.

## Current continuation — 2027-01-02

Added `tools/field_interaction_typing_sound_test.c` for actual `$80:C1DF`. It passes 258 cases: `$FF` actor skip, carry-set lookup preserving the old sound code, and exhaustive 256-byte `$1291` input mapping to typing-sound codes `($value >> 5) + $45`. Aggregate passes 323 direct + 13 dedicated + 1 resource smoke (337 C programs). The fixture uses synthetic field/lookup data; authored sound mapping, successful interaction, event start, and dialogue rendering remain open.

## Current continuation — 2027-01-02

Extended field interaction checks with `tools/field_actor_interaction_reject_test.c`. The actual `$83:BB08` parent runs through actor-record and Scene-lookup children and rejects both `$FFFF` Scene lookup and actor-state bit `$80`; the test checks staged actor IDs, unchanged state, carry, and CPU return state. Aggregate passes 322 direct + 13 dedicated + 1 resource smoke (336 C programs). Python discovery remains 51/51; cached Linux-GL build succeeds. These are synthetic data cases; successful Scene interaction, event launch, and visible dialogue remain unverified.

## Current continuation — 2027-01-02

Added `tools/field_actor_probe_test.c` for actual `$83:BAC2` actor-slot selection. Eight synthetic cases verify the scan bounds (slot 8 through 39), busy-state filtering, exact X/Y match, wide-actor right-edge match, narrow-width rejection, and no-match result. Focused warnings-as-errors passes; aggregate passes 321 direct + 13 dedicated + 1 resource smoke (335 C programs); Python inventory tests pass 51/51; cached Linux-GL runtime build succeeds. Scene tables, direction dispatch, dialog start/rendering, and authored actor rows remain ROM-unverified.

## Current continuation — 2027-01-02

Revalidated the documented workspace state: the strict-warning C aggregate passes 320 direct harnesses + 13 dedicated runners + 1 resource smoke (334 C programs total); Python unittest discovery passes 51 tests; and `cmake --build build/audit-linux-runtime-gl --parallel 3` succeeds. The clean-configure limitation and lack of an original ROM remain unchanged; these checks do not prove retail-ROM behavior or a complete 1:1 port.

## Current continuation — 2027-01-02

Added a strict-warning harness for actual `$82:D7BE` mode-3 purchase stock preparation. Actual `$82:E709` selects the item from the list and `$82:FC7D` reads the stock nibble. Four synthetic cases verify empty stock (quantity 0/message Y `$10`), one stock unit, and stock 7 clamped to limits 4 and 1 by listed/equipped counts. `$82:DA13` and UI service children remain controlled. Focused test passes; aggregate passes 320 direct + 13 dedicated + 1 resource smoke (334 C programs), and Linux-GL build succeeds.

## Current continuation — 2027-01-02

The sale fixture now continues through a real mode-3 repurchase. Selling two units with the synthetic item record creates stock count 2 and credits 501 gold; actual buy/receive/payment and `$82:DE75` mode-3 finish then repurchase one into an empty inventory slot, debit 501, and reduce stock to 1. The final rebuilt list contains `$0205` plus terminator and gold returns 701→200. UI choices and authored data remain unverified. Focused warnings-as-errors passes; aggregate passes 319 direct + 13 dedicated + 1 resource smoke (333 C programs), and Linux-GL build succeeds.

## Current continuation — 2027-01-02

After the composed two-unit sale, actual `$82:E433` now rebuilds the owned-item list. The synthetic record yields price 501; sale increments item 5's count by 2, clears its inventory slot, credits gold 200→701, and emits `$0405` followed by the `$0000` terminator at `$7E:97E0` with one entry at `$7E:93D0`. The selected quantity/UI are controlled; authored data remains untested. Focused warnings-as-errors passes; aggregate passes 319 direct + 13 dedicated + 1 resource smoke (333 C programs), and Linux-GL build succeeds.

## Current continuation — 2027-01-02

The allowed shop-sale composition now executes actual permission, `$81:F1C5` item-record loading, `$82:D970` sale preparation, `$82:DA13` equipped-count scan, `$82:9918` price adjustment, count increment, inventory removal, and gold credit. A synthetic item record with byte 0 clear and price 1001 yields adjusted price 501; after the controlled UI confirms two units, the item count rises by 2, its slot empties, and gold changes 200→701. The UI child decisions and authored record data remain synthetic. Focused warnings-as-errors passes; full aggregate passes 319 direct + 13 dedicated + 1 resource smoke (333 C programs), and Linux-GL build succeeds.

## Current continuation — 2027-01-02

Sale-price preparation now runs actual `$81:F1C5` item-record loading through a synthetic bank-$96 relative pointer and name table, then actual `$82:D970` → `$82:DA13` → `$82:9918`. The record's synthetic direct price bytes 1001 yield 501 gold. The test bus models low-WRAM bank mirrors. Focused warnings-as-errors passes; the full aggregate passes 319 direct + 13 dedicated + 1 resource smoke (333 C programs), and the Linux-GL build succeeds. Authored item data and runtime UI remain unverified.

## Current continuation — 2027-01-02

Both shop-sale permission branches now call the actual `$81:F194` item-record byte reader. Synthetic bank-$96 relative pointers route an allowed record through the complete sale commit and a `$20` record through the protected-item refusal path. The item-record values and pointer entries are synthetic; authored sale-price prep and runtime shop UI remain open. Focused warnings-as-errors checks pass; the full aggregate passes 319 direct + 13 dedicated + 1 resource smoke (333 C programs), and the Linux-GL target builds successfully.

## Current continuation — 2027-01-02

A composed sale-price setup test now runs actual `$82:D970` → `$82:DA13` → `$82:9918`. Synthetic item 5, quantity 3, and record price 1001 result in a 501-gold purchase-price field (high byte zero), default sale quantity 1, and correct selected-item/quantity-limit extraction. Record loading and UI services remain synthetic. Full aggregate passes 319 direct + 13 dedicated + 1 resource smoke = 333 C programs, and Linux-GL builds.

## Current continuation — 2027-01-02

Eight actual exchange-balance arithmetic cases now cover credit/check/spend, `$98967F` saturation, 24-bit carry/borrow, underfunded no-mutation, and source wrap on `$FFFFFF+1`. The wrap is established source behavior but authored reachability is unknown. Full aggregate passes 318 direct + 13 dedicated + 1 resource smoke = 332 C programs, and Linux-GL builds.

## Current continuation — 2027-01-02

A 65,540-case harness now covers actual `$82:9918` purchase-price adjustment: exhaustive 16-bit half-price inputs in mode 0, plus discount item/party/mode gates. Odd values round upward. Retail authored reachability remains unresolved. Full aggregate passes 317 direct + 13 dedicated + 1 resource smoke = 331 C programs, and Linux-GL builds.

## Current continuation — 2027-01-02

An allowed synthetic item sale now composes actual `$82:DEA4`, `$82:FC97`, `$82:FAD0`, and `$82:9808`. The fixture sells two packed units, increments the saved per-item count by 2, clears the slot, and credits 50 gold. Item eligibility, sale-price preparation, and list rebuild remain controlled; the retail price formula is not yet verified. Source trace confirms D970 copies the two-byte displayed price to the purchase-price field and clears its high byte; price-adjust child `$82:9918` semantics and original records remain open. Full aggregate passes 316 direct + 13 dedicated + 1 resource smoke = 330 C programs, and Linux-GL builds.

## Current continuation — 2027-01-02

A synthetic exchange-unit purchase now composes actual `$82:E0A9`, `$82:9855`, `$82:E0E2`, `$82:983D`, and `$82:9867`. It checks the unit-value lookup, quantity multiplication, gold debit, and exchange-balance credit. The table fixture and SNES multiplier model are synthetic; authored exchange values remain unverified. Full aggregate passes 315 direct + 13 dedicated + 1 resource smoke = 329 C programs, and Linux-GL builds.

## Current continuation — 2027-01-02

A successful ordinary shop purchase now composes actual `$82:E02C` buy, `$82:9855` check, `$82:E140` receive wrapper, `$82:FAA0` inventory quantity increment, and `$82:983D` gold debit. The synthetic test covers an existing two-unit packed slot growing to 5 and an empty slot receiving 3; both change gold 500→380 and check call order and stack restoration. Actual `$82:FB1F` now selects the existing-stack or empty-slot route using a synthetic bank-$97 sentinel table. Authored possession table, retail records, exchange mode, and runtime UI remain open. Full aggregate remains 319 direct + 13 dedicated + 1 resource smoke = 333 C programs, and Linux-GL builds.

## Current continuation — 2027-01-02

A four-case shop payment harness composes actual `$82:9855` check and `$82:983D` debit helpers. Affordable, exact, 24-bit borrow, and unaffordable cases pass under strict warnings. This establishes helper arithmetic only; caller reachability, purchase inventory commit, and authored prices remain open.

## Current continuation — 2027-01-02

The shop-buy rejection harness covers actual `$82:E02C` and `$82:9855` with insufficient gold (Y=`$8006`) and full inventory quantity `$60` (Y=`$8007`); both preserve gold and caller stack. Successful purchase and exchange cases are documented below.

## Current continuation — 2027-01-02

A sixteen-case gold harness exercises the four actual system helpers, `$82:9808` menu credit, and `$82:A432` menu-input parent. It verifies carries/borrows, normal cap, insufficient-funds rollback, staged overflow/underflow saturation, the enabled index-1 shortcut credit, and the disabled-shortcut/button-up bypasses. UI rendering/labels remain outside the source fixture. Focused warnings-as-errors passes; full aggregate passes 311 direct + 13 dedicated + 1 resource smoke = 325 C programs, and Linux-GL build succeeds. Inputs remain synthetic.

## Current continuation — 2027-01-02

Battle result handling now composes actual `$81:F085` receive and `$81:F0A2` inventory-add routines in two synthetic cases: an empty slot accepts/reports the packed reward; a full 96-slot inventory leaves the request pending and skips the item line. Item-record loader and all item/reward data remain synthetic. Focused strict-warning test passes; full aggregate passes 310 direct + 13 dedicated + 1 resource smoke = 324 C programs, and Linux-GL build succeeds.

## Current continuation — 2027-01-02

The actual battle-results parent now has three gold-reward checks: no scale, fourfold scale, and 9,999,999 cap. Focused warnings-as-errors compile/run passes. These cases isolate the numeric gate with empty party/absent-Capsule fixtures; retail `$0B51` values and mode semantics remain unknown.

## Current continuation — 2027-01-02

A new actual-source harness covers enemy drop record scanning and RNG gates in five synthetic cases, including skipped tags, chance equality, second roll, zero entry, and terminator. Focused test passes. A fresh aggregate run again passes 310 direct + 13 dedicated + 1 resource smoke = 324 C programs, and the Linux-GL target rebuild succeeds. Caller-side `DefeatTarget` gating/copy is verified by source inspection only; it is not composed with the helper in a target-action integration harness. Original enemy pointer tables and drop records remain unavailable.

## Current continuation — 2027-01-02

Map header → startup event → WAIT countdown/resume → END now runs as actual source in one integration fixture. Synthetic `[WAIT,2,END]` yields continuation `$92:9436`, timer `$82`, then `$81`, then resumes and disarms the slot. Focused test passes. The full strict-warning aggregate passes 309 direct + 13 dedicated + 1 resource smoke = 323 C programs, and the Linux-GL build succeeds. Real map and script data remain unknown.

## Current continuation — 2027-01-02

Map header → startup event → first timer → VM END is now one composed actual-source fixture. Synthetic map 1/key `$0F` starts `$92:9434`; `$80:CBAE` executes its `$00` END opcode and disarms the slot before pending-object processing. Focused harness passes. The full strict-warning aggregate passes 309 direct + 13 dedicated + 1 resource smoke = 323 C programs, and the Linux-GL build succeeds. Real map/script bytes remain unknown.

## Current continuation — 2027-01-02

Map-header startup now enters actual event start in the integration harness. Synthetic map 1 resolves event base `$92:9234`; the loader's fixed Y=`$001E` selects list key `$0F`, and slot 0 receives `$92:9434`/timer `$81` before the existing pending-object probe chain. Focused test passes; the full strict-warning aggregate passes 309 direct + 13 dedicated + 1 resource smoke = 323 C programs, and the Linux-GL build succeeds. Header, pointer table and script bytes remain synthetic.

## Current continuation — 2027-01-02

A new composed map-event case runs actual map initialization, point-record search, and event start together: synthetic map 2 resolves event base `$92:9234`; matching point `(5,6)` selects event-list selector 2 and installs `$92:9434` in slot 0. The focused strict-warning harness passes four cases. Full aggregate/build recheck pending; authored map/list bytes and the script body remain unknown.

## Current continuation — 2027-01-02

The pending-event gate now has 1,287 actual-source checks, including full 256-byte domains for actor-state, control flags, field flags, trigger state and pending ID. The documented control `$04` bypass, all independent rejects, and accepted-path `$40` clear pass. Focused strict-warning compile/run passed; the full strict-warning aggregate passes 309 direct + 13 dedicated + 1 resource smoke = 323 C programs, and the Linux-GL build succeeds. Fixtures are synthetic, and the post-gate event child plus authored map data remain unverified.

## Current continuation — 2027-01-02

Actual `$81:B139` target-count gate now covers all 256 byte values: zero selects the ordinary effect only; nonzero prepends `$9A`; `$FF` pause cases remain tested separately. Focused effect harness passes 260 cases. Full aggregate passes 309 direct + 13 dedicated + 1 resource smoke = 323 C programs and the Linux-GL build succeeds; target counts/effect IDs are synthetic.

## Current continuation — 2027-01-02

Ordinary actor `$82` with synthetic status `$00` now composes actual `$81:B2B5` resolution through the B057 setup/message sequence into actual `$81:B08A` `$72` presentation. Special `$20` actor still follows its separate bypass path. This verifies source composition using synthetic table/record/effect data and controlled services. Focused harness passes twenty-one groups; full aggregate passes 309 direct + 13 dedicated + 1 resource smoke = 323 C programs, and the Linux-GL build succeeds.

## Current continuation — 2027-01-02

Status and alternate sweeps now call actual `$81:B2B5` target-record resolution instead of a stubbed X return. Synthetic table row for enemy actor `$82` resolves to record offset `$3000` (index 6), whose status is tested at `$97:300F`. Full aggregate passes 309 direct + 13 dedicated + 1 resource smoke = 323 C programs, and the Linux-GL build succeeds; ROM pointer/record values remain unverified.

## Current continuation — 2027-01-02

Action-disabled field sweep exhausts all nonzero bytes `$01..$FF`; actual `$81:B057` returns at `$81:B089` without child calls. The enabled zero case is already covered by presentation routes. Focused harness passes twenty groups; full aggregate passes 309 direct + 13 dedicated + 1 resource smoke = 323 C programs, and the Linux-GL build succeeds.

## Current continuation — 2027-01-02

Alternate-byte sweep now exhausts `0..255` with actor `$82` and status `$20`: `$00` performs the target-record lookup then takes the status skip; nonzero values bypass the status check and execute the five ordered services. This verifies the source zero/nonzero gate only, with synthetic records/callbacks. Focused route harness passes nineteen groups; full aggregate passes 309 direct + 13 dedicated + 1 resource smoke = 323 C programs, and the Linux-GL build succeeds.

## Current continuation — 2027-01-02

Direct actual `$81:B057` now sweeps all 256 actor-status bytes with a synthetic actor `$82` and target-record offset. Mask `$2C` suppresses the five setup/message/presentation calls; all other status values take them in order. CPU/stack context is checked per byte. Focused harness passes eighteen route groups; full aggregate passes 309 direct + 13 dedicated + 1 resource smoke = 323 C programs, and the Linux-GL build succeeds.

## Current continuation — 2027-01-02

Actual `$81:B057` now has a direct non-special actor `$82` status `$20` fixture. It runs the target-record lookup child, then returns at `$81:B089` before setup/message/presentation calls. Record resolver and values are synthetic. Focused route harness passes eighteen cases; full aggregate passes 309 direct + 13 dedicated + 1 resource smoke = 323 C programs, and the Linux-GL build succeeds.

## Current continuation — 2027-01-02

Paired follow-up carry cases now verify `$81:B08A` returns at `$81:B0C1` for carry clear and hands off at `$81:88D5` for carry set, through controlled `$81:93B7` results. Target-count zero/one branches still check optional `$9A`/`$DC` effects. Focused route harness passes seventeen cases; full aggregate passes 309 direct + 13 dedicated + 1 resource smoke = 323 C programs, and the Linux-GL build succeeds.

## Current continuation — 2027-01-02

Paired target-count zero/one cases now cover optional effect `$9A` in actual `$81:B139` and `$DC` in actual `$81:B174`; the nonzero case checks order `$9A` → `$31` → `$DC` and then the seven finish services. This exercises the target-present source branches using synthetic count and effects; authored targeting and retail graphics remain unverified. Focused route harness passes sixteen cases; full aggregate passes 309 direct + 13 dedicated + 1 resource smoke = 323 C programs, and the Linux-GL build succeeds.

## Current continuation — 2027-01-02

Alternate-clear ordinary action now composes actual `$81:B08A` → `$81:B139` → `$81:B174`; the test checks seven finish services, including the 16-bit status-sprite call, then B08A frame setup/input/follow-up and return at `$81:B0C1`. Synthetic target count zero means the optional target effect path remains untested. All child services/data are fixtures. Focused route harness passes fifteen cases; full aggregate passes 309 direct + 13 dedicated + 1 resource smoke = 323 C programs, and the Linux-GL build succeeds.

## Current continuation — 2027-01-02

Ordinary action presentation now runs actual `$81:B08A` → `$81:B139` with synthetic effect `$31`, verifying popup values `1/$03`, ordinary effect call, alternate `$DE` effect, frame setup, input, and carry-clear return at `$81:B0C1`. Renderer/audio/input services are controlled fixtures; synthetic branch values do not prove authored occurrence. Focused route harness passes fourteen cases; full aggregate passes 309 direct + 13 dedicated + 1 resource smoke = 323 C programs, and the Linux-GL build succeeds.

## Current continuation — 2027-01-02

Enabled `$81:B057` now composes into actual `$81:B08A` and actual presentation routine `$81:B08A→$81:AFC4...$81:B0F7` using synthetic `$72`/special-result inputs. The fixture verifies previous-result message selection and 30 sprite/input frames, then resumes B057 to `$81:B089`. External rendering/message/input services remain controlled callbacks; this does not establish retail effect frequency or authored inputs. Focused route harness passes thirteen cases; full aggregate passes 309 direct + 13 dedicated + 1 resource smoke = 323 C programs, and the Linux-GL build succeeds.

## Current continuation — 2027-01-02

A separate enabled-path case now executes actual `$81:B057` with source actor value `$20`, checking five service calls in source order and return at `$81:B089`. Those child services are controlled fixtures; `$81:B08A` and effect rendering remain open. The combined focused harness passes thirteen cases; full aggregate passes 309 direct + 13 dedicated + 1 resource smoke = 323 C programs, and the Linux-GL build succeeds.

## Current continuation — 2027-01-02

The composed queued-enemy route now enters actual `$81:B057` `Lufia2BattleRunActorAction`; the fixture sets its disabled-action flag and verifies the source early return at `$81:B089`. This removes the prior stub for that child on this route, but does not exercise enabled action effects or presentation services. Focused warnings-as-errors passes twelve cases; full aggregate passes 309 direct + 13 dedicated + 1 resource smoke = 323 C programs. All data fixtures remain synthetic.

## Current continuation — 2027-01-02

Paired follow-up carry-clear and carry-set cases now use two live enemy entries after a `$FF` tombstone. Clear processes both and reaches the zero terminator/post-queue children; set stops after the first before loading the second and skips those services, while both take common cleanup. The focused route harness passes twelve cases. Inputs and service callbacks remain synthetic.

## Current continuation — 2027-01-02

Composed actual `$81:890A` turn execution with the enemy action path. A synthetic queue skips `$FF`, processes one enemy through `$81:A79A` → `$81:B1C9/$81:FAC9` → VM opcode `$21` → `$81:A832` → Continue/RunAction, invokes the controlled follow-up, then reaches the zero terminator and post-queue services. The route harness now passes eleven cases. Queue/script/record/table fixtures and services remain synthetic; retail occurrence/data/effects are not established.

## Current continuation — 2027-01-02

Added a composed actual-source route through `$81:A79A` → enemy loader/script `$81:B1C9/$81:FAC9` → VM opcode `$21` → dispatcher `$81:A832` → Continue `$81:AB07` → RunAction child `$81:B057`. A paired status `$20` case confirms `$81:A79A` exits at `$81:A7E2` before script loading/dispatch. The ten-case focused route verifies the bank-$97 record pointers, `$96` cursor, type `$05`, target request and restored CPU state. Its script bytes, record tables, action-table row and service callbacks are synthetic; authored occurrence and retail effects remain open.

## Current continuation — 2027-01-02

Extended the actual battle VM action-request harness so both opcode `$21` boundary streams continue through `$81:A832` and actual `Lufia2BattleContinueAction`, reaching its `$81:B057` RunAction child. Focused warnings-as-errors passes 777 checks; full aggregate passes 309 direct + 13 dedicated + 1 resource smoke = 323 C programs. This is a source-level VM-to-handler composition with synthetic script/table/service data; authored occurrence, caller scheduling, retail bytes and effects remain open.

## Current continuation — 2027-01-02

Extended `battle_action_dispatch_request_test.c` to use the listing-backed `$81:AB07` target for type `$05`, running actual `Lufia2BattleContinueAction` through its `$81:B057` RunAction child; type masking remains checked for all 256 input bytes. Full strict-warning aggregate passes: 309 direct + 13 dedicated + 1 resource smoke = 323 C programs. This is one action-handler route with synthetic table/child data, not a full authored VM-to-runtime route.

## Current continuation — 2027-01-02

Extended `battle_action_dispatch_request_test.c` with the actual dispatcher no-turn branch: a non-`$20` actor is resolved to battler index zero, status `$20` takes the real `$81:A8A7` skip handler, and the fixture checks three ordered children plus forwarded target request and restored caller context. Focused harness and the complete strict-warning aggregate pass; aggregate remains 309 direct + 13 dedicated + 1 resource smoke = 323 C programs. The test uses synthetic actor/status/action-table data and does not close the VM-to-authored-handler/runtime gap.

## Current continuation — 2027-01-02

Extended `battle_enemy_script_route_test.c` with a synthetic action script routed from actual `$81:B1C9` through `$81:FAC9` into actual `$85:B452`. Script bytes `$28,$00` plus controlled dispatch words execute action-request opcode `$28` and END; the test verifies action code `$0001`, argument `$0000`, final cursor, VM return, and caller state. Focused warnings-as-errors and full aggregate pass; aggregate remains 309 direct + 13 dedicated + 1 resource smoke = 323 C programs. This tests one source route, not enemy AI policy or authored script data.

## Current continuation — 2027-01-02

Added `tools/event_pointer_cursor_test.c` for actual pointer set (`$80:E8F4`), byte rewind (`$80:E8D0`), and pointer publication (`$80:E8E2`). It verifies the `$8000` sign/window split, base-bank increment wrap, the M8-preserved high A byte, backward crossing from `$8000`, and saved pointer/bank writes. Focused warnings-as-errors passes; the full strict-warning aggregate now passes 309 direct + 13 dedicated + 1 resource smoke = 323 C programs.

## Current continuation — 2027-01-02

Added `tools/event_reader_word_test.c` for actual `$80:E8AD` composed with `$80:E8B9`: ordinary little-endian word read, `$80:FFFF→$81:8000` script-bank/DBR rollover, and invalid-X8 handoff. Focused warnings-as-errors passes; the full strict-warning aggregate now passes 308 direct + 13 dedicated + 1 resource smoke = 322 C programs. Bytes are synthetic and no authored event script is identified.

## Current continuation — 2027-01-02

Extended the same `$82:C683` FeedItem harness through both special-food routes. With synthetic matching evolution/reversion records, the actual `$82:CC58` transition changes state `1→9` and form `2→5`, or state `$0D→5` and form `2→3`; both consume one selected inventory unit through actual `$82:FAD0`. Strict focused C11 warnings-as-errors and full aggregate both pass; aggregate remains 307 direct + 13 dedicated + 1 resource smoke = 321 C programs. Authored food/item/form tables remain unverified.

## Current continuation — 2027-01-02

Closed the caller/stub gap in `capsule_feed_item_tier_gate_test.c`: the actual `$82:C683` meter-limit branch now executes actual `$82:C78E` with its 64-frame loop and composes actual food-meter/status/mapped-form helpers. The integrated fixture checks saved state 1→2, mapped form 4, selected form 1→2, meter reset and return through `$82:D13A`; the other nine tier cases retain their prior assertions. Focused warnings-as-errors passes; the full strict-warning aggregate passes 307 direct + 13 dedicated + 1 resource smoke = 321 C programs. Existing authored tables and retail runtime remain unverified.

## Current continuation — 2027-01-02

Added `tools/capsule_advance_form_test.c` for actual `$82:C78E`: 85 ordered source child calls including the 64-frame loop, composed with actual food-meter, status-address and mapped-form helpers. The fixture verifies selected and saved form increments, mapped form refresh, meter reset and return/caller state. Focused warnings-as-errors passes; the full strict-warning aggregate passes 307 direct + 13 dedicated + 1 resource smoke = 321 C programs, and the configured Linux-GL build passes. Original form tables, render services and retail runtime remain unverified. Changes are being committed.

## Current continuation — 2027-01-02

Extended `battle_capsule_reward_loop_test.c` with actual learning/message paths in the `Lufia2BattleResults` parent. A valid synthetic skill ID executes actual `Lufia2CapsuleTryLearn`/`Lufia2RandomScale` and `$85:95C6`, checking learned-flag update, zero-terminated name copy, message count, and one `$F1CD` line. A second case returns ID 78: the loader boundary propagates child unwind at `$81:DCC4`, leaves the learned bit set, and never enters the result line. The level-up child remains controlled. Focused warnings-as-errors passes; the full aggregate passes 306 direct + 13 dedicated + 1 resource smoke = 320 C programs, and the configured host build passes.

## Current continuation — 2027-01-02

Added `capsule_try_learn_test.c` for actual `$82:CD1F` (`Lufia2CapsuleTryLearn`) and actual `Lufia2RandomScale`. Six synthetic cases check raw 31/32 at the one-in-eight gate, slot choices 0/1/2, learned-bit mutation and skill return, already-learned rejection, empty candidate rejection, RNG byte consumption, caller state and return PCs. Focused warnings-as-errors passes; the full aggregate passes 306 direct + 13 dedicated + 1 resource smoke = 320 C programs, and the configured host build passes. Authored masks/records and retail RNG/runtime remain unavailable.

## Current continuation — 2027-01-02

Added `battle_status_recovery_multistatus_test.c` for the actual recovery scan with one synthetic actor carrying `$20|$10|$08`. Three successful bound-7 results clear the bits in sequence. The status-message restore callback returns `$18`, then `$08`, then `$00`; these returned A values are what let the next `BIT` branch pass, so this fixture verifies the source's accumulator-coupled multi-cure behavior rather than assuming independent rolls. It checks the three status updates, 141 sprite/input pairs, expected intermediate status bytes, final zero status, and caller state. Focused strict C11 passes; the full aggregate passes 305 direct + 13 dedicated + 1 resource smoke = 319 C programs, and the configured host build passes.

## Current continuation — 2027-01-02

Added `battle_status_recovery_success_test.c` for the actual `Lufia2BattleRecoverStatuses` path with one live ally carrying `$20`. A synthetic bound-7 RNG child returns 4, so the reconstructed source clears the status and executes the status-update path. The harness checks the status save/display/clear/restore services, status-marker sync, sprite queue, all 47 sprite/input frame pairs, the return address, and caller CPU/stack state; focused strict C11 passes. This tests source control flow with synthetic data and callbacks, not retail RNG, authored records, rendered UI, or original-ROM runtime. The full aggregate passes: 304 direct + 13 dedicated + 1 resource smoke = 318 C programs. The configured host build also passes; CTest still reports no registered tests.

## Current continuation — 2027-01-02

Added `battle_status_recovery_miss_test.c` for the actual `Lufia2BattleRecoverStatuses` path with one live actor carrying status bit `$20`. Its bound-7 random child returns synthetic value 5 (the cure branch requires equality with 4); the test confirms no status clear, no message services, one slot lookup/one random call, and continuation through all remaining empty actor masks with balanced state. Focused strict C11 and configured runtime/GL build pass; full aggregate passes 303 direct + 13 dedicated + 1 resource smoke = 317 C programs. Cure-success presentation and authored recovery data remain open.

## Current continuation — 2027-01-02

Added `battle_timed_status_expiry_step_test.c` for actual `Lufia2BattleTickStatusMessage`. With synthetic active actor/effect records, timer 2 decrements to 1 and preserves timed status `$80` with no presentation calls; timer 1 decrements to zero, clears `$80`, and invokes the name, expiration-phrase, and message service boundaries in order. The test checks return PC, timer/status bytes, child order/count, stack, banks, and widths. Focused strict C11 and configured runtime/GL build pass; full aggregate passes 302 direct + 13 dedicated + 1 resource smoke = 316 C programs. Actual UI services and authored effect record contents remain unverified.

## Current continuation — 2027-01-02

Added `battle_status_scan_empty_targets_test.c` for the actual `Lufia2BattleExpireStatuses` and `Lufia2BattleRecoverStatuses` routines. Both scans select five ally masks (`$10,$08,$04,$02,$01`) followed by six enemy masks (`$A0,$90,$88,$84,$82,$81`), make 22 ordered child calls, skip when the actor resolver returns X=0, and restore stack/bank/width state. Focused strict C11 and configured runtime/GL build pass; full aggregate passes 301 direct + 13 dedicated + 1 resource smoke = 315 C programs. Active actor status, expiration timers, recovery rolls/messages, and original data remain open.

## Current continuation — 2027-01-02

Added `battle_action_status_setup_test.c` for both status-roll setup boundaries in `Lufia2BattleActionParameterStep`: removal `$85:D400` and addition `$85:D432`. It verifies mask seed `$54=1`, starting Y `$7A/$78`, random bound `$64`, expected child continuation `$85:D409/$85:D43B`, and caller state. Strict C11 focused run and configured runtime/GL build pass. Full aggregate passes 300 direct + 13 dedicated + 1 resource smoke = 314 C programs. Actual target-action child loop and authored chance data remain open.

## Current continuation — 2027-01-02

Added `battle_action_attribute_cursor_test.c` for the actual `$85:D3ED` parameter-step boundary. All seven cursor positions `$30,$36,$3C,$42,$48,$4E,$54` advance Y by six and X by two; the final step reaches Y `$5A` and returns to `$85:D3FD`, while earlier steps return to `$85:D33D`. This verifies the seven-field loop termination in the reconstructed source and disproves the apparent no-progress concern on the zero-field path because `AdvanceActionAttribute` increments Y. Strict C11 compile/run and full aggregate pass: 299 direct + 13 dedicated + 1 resource smoke = 313 C programs. The configured `audit-linux-runtime-gl` build also passes. Original action data/runtime remains unavailable.

## Current continuation — 2027-01-02

Expanded `battle_status_roll_step_test.c` to eight grouped checks: four boundaries, complete synthetic eight-step add/remove merges, 131,072 exhaustive sample/chance comparisons, and 51,712 compositions of actual `Lufia2RandomScale` with a status-roll step across raw RNG bytes, chance 0–100, and both sides. The RNG/status composition verifies raw bytes scale to 0–99 and the status compare/mask receives the expected sample. Focused strict C11 and full aggregate pass: 298 direct + 13 dedicated + 1 resource smoke = 312 C programs. This composes source helpers directly; the full target-action child-call loop and authored chance tables remain open.

## Current continuation — 2027-01-02

Added `battle_target_action_reject_gate_test.c` for the early gates in `Lufia2BattleApplyTargetAction` ($85:D0CD). Three synthetic cases confirm the `$10` action-flag / target-status `$80` reject returns result 3, the `$20` flag / status `$40` reject returns result 2, and the first gate wins when both statuses are set. The reject path sets action flag bit 0 and returns at `$85:D115` after resolving the target once. Strict C11 warnings-as-errors focused compile/run passed. Synthetic input only; this does not establish authored action/status combinations or retail runtime behavior. Full aggregate passed: 298 direct + 13 dedicated + 1 resource smoke = 312 C programs. The configured `audit-linux-runtime-gl` build also passed.

## Current continuation — 2027-01-02

Added `battle_targeted_action_mask_sweep_test.c`: all 64 six-bit masks pass through the actual target-preparation routine with synthetic records. Counts, low-to-high child triplets, 136-byte copies and last marker are checked. Full aggregate passes: 297 direct + 13 dedicated + 1 resource smoke = 311 C programs. Scaling is isolated off and effects are controlled stubs.

Added `battle_action_dispatch_request_test.c`: all 256 type bytes select one of 32 synthetic entries using the low-five-bit mask; target-mask forwarding and caller state are checked through the actual dispatcher. Full aggregate passes: 296 direct + 13 dedicated + 1 resource smoke = 310 C programs. This is not a retail action-table mapping.

Added `text_subtract_variable_test.c` for `$80:A3FF`: all 16,777,216 selector/initial/operand byte combinations pass; selected variable subtraction wraps modulo 256 and neighboring variables plus cursor/CPU state are checked. Full aggregate passes: 295 direct + 13 dedicated + 1 resource smoke = 309 C programs. Script opcode ID remains unknown because `$80:CA14` table rows are absent.

Palette opcode join remains unresolved: interpreter lookup is `$80:CA14 + 2*opcode`, but only the indirect jump is present in `usa.asm`; table rows are absent from this workspace. The three palette tests call handlers by native address and prove no script opcode ID. See [field dialogue text VM report](research/field-dialogue-text-vm-and-cursor.md).

Added `text_palette_word_test.c` for add/subtract/set handlers `$80:B7A6/$80:B7B4/$80:B7C2`. It passes 879,616 cases across selector boundaries, exhaustive 16-bit add/sub payloads and set payloads, and validates selected CGRAM writes, DP `$73`, cursor, CPU and stack. Full aggregate passes: 294 direct + 13 dedicated + 1 resource smoke = 308 C programs. Authored palette data is not verified.


Added `text_glyph_offset_test.c` for `$80:B7EF`: all 65,536 selector/operand pairs pass against a synthetic Mode-7 register model. Selector doubling is 8-bit and loses bit 7; operand scaling is `$40` and the sum is stored as a word. Typing sound clear, cursor advance and CPU/stack return are checked. Full aggregate passes: 293 direct + 13 dedicated + 1 resource smoke = 307 C programs. The register stub is limited to this routine's writes and product read.

Previous continuation: `text_state_noop_test.c` for `$80:B33E` passed 256 CPU-state patterns without changing state or writing memory. Full aggregate: 292 direct + 13 dedicated + 1 resource smoke = 306 C programs.


Added `text_state_noop_test.c` for `$80:B33E`: 256 valid CPU-state patterns preserve the full CPU struct and issue no bus writes; an unknown handler is rejected. Full aggregate passes: 292 direct + 13 dedicated + 1 resource smoke = 306 C programs. The configured `audit-linux-runtime-gl` PC-port build completed successfully.

Previous continuation: `text_mosaic_transition_test.c` for actual `$80:BA00` confirms five fixed WRAM writes, surrounding canaries, and CPU/stack state across 256 initial-byte patterns. The text handler writes fade-control `$88`; the distinct battle-transition source writes `$C4`.

Previous continuation: `text_layer_section_test.c` exhaustively covered all 16,777,216 selector/two-byte payload combinations at `$80:B67D`. It confirms first operand → X and writes to `$7F:D020 + X` and `+X+1`. The named array count is four, but this handler has no range guard; authored reachability of out-of-range values remains unknown.

## Current continuation — 2027-01-01

Added `text_actor_control_test.c` for actual `$80:ADEC`. Exhaustive 65,536 control-byte/operand-byte cases confirm operand 0 sets actor-control bit 0, nonzero operands clear it, and other bits remain untouched. Script pointer and caller state return are checked. Full aggregate passes: 289 direct + 13 dedicated + 1 codec smoke = 303 C programs. Opcode-table mapping and authored-script reachability remain unknown.

## Current continuation — 2027-01-01

Added `text_region_coordinates_test.c` for actual `$80:ABF9`. It exhausts all 65,536 first/second operand-byte pairs and confirms the selector split at 2, both memory write routes, two-byte script cursor advance, and CPU/stack return state. Full aggregate passes: 288 direct + 13 dedicated + 1 codec smoke = 302 C programs. Semantic labels and authored use for the destination fields remain unverified.

## Current continuation — 2027-01-01

Added `text_brightness_fade_test.c` for both text-state fade handlers. Exhaustive 131,072 cases cover both directions × all operand bytes × all initial effect-flag bytes, checking nibble fields, start brightness, zeroed frame counter, preserving/setting the effect bit, and script/CPU return state. Full aggregate passes: 287 direct + 13 dedicated + 1 codec smoke = 301 C programs. Authored fade operands and visible timing remain unverified.

## Current continuation — 2027-01-01

Added `text_sound_suppression_test.c` for actual handler `$80:AC73`. Exhaustive synthetic coverage of all 256 map-flag bytes × all 256 operand bytes (65,536 cases) confirms `$FF` clears flag bit `$02` and `$00-$FE` set it, with normal Y/stack/bank return state. The fixtures start at Y `$8100`, so the pointer stays in its current script bank; exact authored opcode use and bank-wrap composition remain open. Full aggregate passes: 286 direct + 13 dedicated + 1 codec smoke = 300 C programs.

## Current continuation — 2027-01-01

Expanded `text_next_scene_actor_test.c` to five cases: both reload-bit routes plus a forced unwind at each of its three child sites. The harness verifies exact unwind PC, call count, outstanding frame, and unchanged actor-slot state. Full aggregate passes: 285 direct + 13 dedicated + 1 codec smoke = 299 C programs.

## Current continuation — 2027-01-01

Corrected and expanded the window-mode test. Mode `$03` exercises the `$02` bit-set branch. The transfer is confirmed from source/helper semantics as `$A6:BFE0` → `$00:0500` (WRAM mirror `$7E:0500`), with `$20` bytes copied. Forced unwinds at both child sites verify frame depth; the later unwind retains DBR `$00` and Y `$0520` before continuation. Full aggregate passes: 285 direct + 13 dedicated + 1 codec smoke = 299 C programs.

## Current continuation — 2027-01-01

Added `text_scene_setup_guard_test.c` with 31 actual-source checks: seven invalid CPU-context cases across four scene-setup handlers, plus the three null-child gates. Each confirms handoff before child calls at the correct source entry. The focused run and full aggregate pass: 285 direct + 13 dedicated + 1 codec smoke = 299 C programs.

## Current continuation — 2027-01-01

Expanded `text_place_actor_from_script_test.c` to nine cases: four successful actor/sprite/SBC fixtures and forced unwind at each of its five child sites. Every unwind returns `CHILD_UNWOUND` with the matching site and the expected outstanding frame. Full aggregate passes: 284 direct + 13 dedicated + 1 codec smoke = 298 C programs.

## Current continuation — 2027-01-01

Expanded `text_window_mode_test.c` to four cases for actual `Lufia2TextSetWindowMode`. The set-bit fixture uses mode `$03` and verifies the 32-byte source `$A6:BFE0` to destination `$00:0500` (WRAM mirror `$7E:0500`) copy, upload staging, and both child unwind frames. The second unwind preserves temporary DBR `$00`/Y `$0520`; success restores Y/DBR. Full aggregate: 285 direct + 13 dedicated + 1 codec smoke = 299 C programs. Original palette contents and authored mode values remain data-bound.

## Current continuation — 2027-01-01

Added `text_place_actor_from_script_test.c` for actual `Lufia2TextPlaceActorFromScript`. Four synthetic actor-ID cases verify five ordered child calls, actor/sprite ID storage, the 8-bit subtraction from `$4F` and its carry boundary, and CPU/stack restoration. With the 41-case free-slot sweep, the full aggregate passes: 283 direct + 13 dedicated + 1 codec smoke = 297 C programs. The exact authored actor IDs, scene population and retail route remain unknown.

## Current continuation — 2027-01-01

Added `text_free_actor_slot_test.c` for actual `Lufia2TextFindFreeActorSlot`. All 40 first-free positions and the full-table path pass (41 focused cases), checking scan order, carry/result PC, DP `$A7`, 2×/3× actor record offsets and caller-state restoration. The focused strict-warning compile/run and complete aggregate passed: 282 direct + 13 dedicated + 1 codec smoke = 296 C programs. Scene actor populations and authored slot meanings remain unknown.

## Current continuation — 2027-01-01

Added `text_next_scene_actor_test.c` for actual `Lufia2TextPlaceNextSceneActor`. With synthetic WRAM, it verifies the `$10` reload-bit branch, the new actor placement call and DP `$A7` increment versus the two existing-actor lookups, exact child order/targets/sites/frames, and CPU/stack restoration. Full aggregate: 281 direct + 13 dedicated + 1 resource-codec smoke = 295 C programs. This confirms the source path only; authored scene records and retail reachability remain unknown.

## Current continuation — 2027-01-01

Added `card_table_extra_lines_test.c` for actual `Lufia2CardTableMarkExtraLines`. A synthetic child validates three ordered rectangles, X/Y progression, layout width/origin operands, row count and attributes, child target/site/frame, and CPU/stack restoration. Full aggregate: 280 direct + 13 dedicated + 1 resource-codec smoke = 294 C programs. Authored layout data and ROM rendering parity remain unverified.

# Project state

## Current validation — 2027-01-01

Re-ran the focused host-persistence fixtures: Lufia INI reader/default creation **70 passed**, INI writer **7 passed**, `ResetConsole` with production snapshot loader/serializers **9 passed**, and generic config round-trip plus parser semantics **37 passed**. Expected diagnostics came from intentional negative fixtures (invalid values, missing file, unavailable reset snapshot); all commands exited successfully. These are synthetic/source-level checks, not a live desktop reset or ROM-backed run. The latest full strict-warning aggregate also passes (281 direct harnesses, 13 dedicated runners, one codec smoke program; 295 C programs total), and the cached `Lufia2Recomp` host target builds successfully.

## Current continuation — 2027-01-01

Added `card_table_alternate_payout_test.c` for actual `Lufia2CardTableCalculateAlternatePayout`. Four strict-warning cases check leading-seven amount/counter changes, type-2 symbol-count 2/3/4 branches, repeated doubling, the 16-bit counter wrap, caller registers, and the fixed-$300 branch child call. Focused test and complete aggregate pass: 279 direct + 13 dedicated + 1 resource-codec smoke program (293 C programs). Jackpot/bonus special paths and authored alternate tables remain open.

## Current continuation — 2027-01-01

Added `card_table_jackpot_round_setup_test.c` for actual `Lufia2CardTableEvaluateMatches` through the type-2/symbol-count-1 jackpot branch. Its synthetic child verifies the RNG bound 6/result 2, the three setup services, all 420 countdown-animation waits, state writes, exact call sites/frames, and caller CPU/stack restoration. Focused test and complete aggregate pass: 278 direct + 13 dedicated + 1 resource-codec smoke program (292 C programs). The fixture starts after a match record selected the jackpot path; authored odds and the earlier jackpot-selection roll remain data-bound.

## Current continuation — 2027-01-01

Added `card_table_bonus_round_setup_test.c` for the actual regular match dispatcher and its `BeginBonusRounds` path. One strict-warning fixture seeds a type-2 match with symbol count 2 and checks the pending mode, amount, variant, saved variant, six-round counters, number slot, text/display staging, song state, and exact order/frame of the two animation children. Focused test and complete aggregate pass: 277 direct + 13 dedicated + 1 resource-codec smoke program (291 C programs). This proves only the selected bonus-entry path with synthetic state; jackpot mode and authored data remain open.

## Current continuation — 2027-01-01

Added `card_table_regular_match_eval_test.c` for actual `Lufia2CardTableEvaluateMatches`. Four strict-warning cases check leading-seven detection, the type-1/seven-symbol match, the type-2 ordinary `+8` amount path, the non-seven type-1 no-op, line-counter changes, and ordinary variant-countdown expiration. A child callback verifies these routes make no service calls. Focused test and complete aggregate pass: 276 direct + 13 dedicated + 1 resource-codec smoke program (290 C programs). Jackpot/bonus branches and authored match records remain separate data/control paths.

## Current continuation — 2027-01-01

Added `card_table_mark_paired_lines_test.c` for actual `Lufia2CardTableMarkPairedLines`. Eight strict-warning cases check normal 1/3/5-record scans from selection values 1/2/3, alternate direct 1/3/5-record scans, match-type and nonzero-symbol gates, 16-bit counter wrap, caller CPU state, and both X8 entry guards before reads. Focused test and complete aggregate pass: 275 direct + 13 dedicated + 1 resource-codec smoke program (289 C programs). These synthetic records do not establish authored round contents or player-facing meaning.

## Current continuation — 2027-01-01

Added `card_table_stake_payment_test.c` for actual `Lufia2CardTableTryPayStake`. Four strict-warning cases check ordinary subtraction, borrow from a nonzero high word, exact-balance payment, and insufficient-balance early return. The fixture verifies the low/high balance words, no low-word mutation on rejected payment, the text-mode gate and service child target/site/frame on successful paths, and CPU/stack restoration. Focused test and complete aggregate pass: 274 direct + 13 dedicated + 1 resource-codec smoke program (288 C programs). These are synthetic source facts, not authored economy values or retail parity.

## Current continuation — 2027-01-01

Added `board_game_shuffle_draw_order_test.c` for actual `Lufia2BoardGameShuffleDrawOrder`, with its nested real `Lufia2BoardGameShuffleCells` call and a deterministic synthetic random child. Five grouped checks verify 25 cell swap pairs, 81 draw-order swap pairs, exact call sites/bounds for 214 random draws, both special-draw outputs, the 13-word line-total/completed-line clear, and caller CPU/stack restoration. Focused test and full aggregate pass: 273 direct + 13 dedicated + 1 codec smoke program (287 C programs). The fixture validates this source path only; the full session RNG trace and authored board tables remain open.

## Current continuation — 2027-01-01

Added `board_game_payout_calculation_test.c` to call the actual static `CalculateBoardPayout` routine from `board_game_results.c`. Eight strict-warning cases check line-total gates at 101/108, the 12-line scan, prior-bonus progression, one/two completed-line scaling, and the final payout scratch word while preserving caller CPU state. Focused test and complete aggregate pass: 272 direct + 13 dedicated + 1 resource-codec smoke program (286 C programs). The inputs are synthetic and do not establish authored payout data, user-facing rule names, or ROM parity.

## Current continuation — 2027-01-01

Added `board_game_payout_step_test.c` for the actual `Lufia2BoardGameCreditPayoutStep` source routine. Six strict-warning cases check ordinary addition, low-word carry into the high byte, the `$98` threshold and `$967F` low-word cap, preservation of a higher balance byte, and 24-bit carry wrap. The fixture verifies the real child target/site/frame and caller stack/CPU widths. This confirms source arithmetic only; it does not establish payout-table values, player-facing rules, or ROM parity. The complete aggregate passes 271 direct + 13 dedicated + 1 resource-codec smoke program (285 C programs).

## Current continuation — 2027-01-01

The actor-scene loader caller at `$83:A96B` is closed for the generated-listing model: the `$80:8035` startup continuation reaches `$83:A82E` at `$83:B3F7` with D=0; a separate seeded interprocedural CFG run explores 190 actor-scene states with no stops/truncation and finds eight `$83:D416` call occurrences, all with D=0. The other five unique call sites also preserve D=0 under zero-seeded roots: `$80:A78A` (34 states), `$83:C985` (27), `$84:8260/$84:82B5` (91), and `$8E:BB84` (55), all without stops/truncation. A broader seeded census finds 2,376 normal return outcomes across all 2,307 metadata roots; all preserve D=0, with 249 roots having no static return and zero truncated roots. Actual entry state for those nonreturning/runtime mode paths remains open. Reproduce with `tools/actor_loader_dp_path_audit.py`. None of this is retail-ROM/runtime proof; authored `$91` pointer/script rows and exact ROM comparison remain unavailable.

## Current continuation — 2027-01-01

Added `actor_primary_script_loader_test.c` for actual `$83:D416`. Across all 256 selector bytes with D=`$0000`, it verifies that the M8 shift discards bit 7, reads the indexed word, adds `$A1D4`, stores bank `$91`, preserves guards, and returns with expected CPU state. Four incoming-A-high fixtures confirm TDC replaces that byte with D; four nonzero-D fixtures confirm the index carries D's high byte. Focused strict C11 run passes 264 cases. The full aggregate passes 266 direct + 13 dedicated + 1 smoke (280 programs), and the host build succeeds. Corrected the data accounting: `$070A` has 40 actor-slot bytes, not a 40-word script table. With D=0, 128 distinct pointer rows occupy `$91:A1D4..$91:A2D3`; the generated USA image has omitted-data fill there. A CFG pass over all 2,307 metadata roots found six direct calls to `$83:D416`, all with caller-inherited `dp=ENTRY`; it does not prove D=0. Authored pointer/script rows remain unavailable.

## Current continuation — 2027-01-01

Bounded the missing formation cursor/layout data. `$B576,Y` is DB-relative, while `$97:B55E + X` supplies the three layout bytes used by cursor and command drawing. The USA listing has references but no `$97` data segment; the generated image is zero-filled at LoROM offset `$0BB55E` for the checked 48-byte span. These zeros are missing-data fill, not original values. The native caller's actual DBR is not established by function metadata or the local call wrapper, which sets PB/frame information but does not assign DBR; tests use synthetic DBR `$7E` only. Cursor tests therefore establish only source arithmetic and staging; exact position/layout values, runtime lookup bank, and rendered pixels remain unresolved.

## Current continuation — 2027-01-01

Added `battle_formation_cursor_layout_test.c`, which directly executes `FormationLoadCursorLayout` for the four direction selector values. Synthetic held-button bytes exercise the right-shift/two-bit mask, and distinct table fixtures verify the selected 16-bit cursor offset, layout bytes at DP 0/8/9, the first layout byte minus eight, and stack preservation. All four strict-warning cases pass. The full aggregate passes 265 direct + 13 dedicated + 1 smoke (279 programs).

## Current continuation — 2027-01-01

Added `battle_formation_member_redraw_test.c` for actual party-value staging and the four indexed member-child calls, plus `battle_formation_redraw_flow_test.c` for the whole `BattleRedrawFormation` orchestrator with synthetic child returns. The flow harness checks all 18 child calls in source order and with exact target/site/frame sizes, including three command-layout draws and four indexed member draws; it also validates staged member values, the final sprite rebuild request, and restored stack. Both focused strict-warning tests pass. These validate orchestration and synthetic inputs, not rendered pixels or the children’s full behavior. The full aggregate passes 264 direct + 13 dedicated + 1 smoke (278 programs).

## Current continuation — 2027-01-01

Added `battle_formation_block_swap_test.c`, which directly runs `BattleSwapFormationBlocks` for all six party-slot pairs. A synthetic bus models the SNES multiply registers used to compute row offsets. The actual source swaps seven-byte and six-byte formation rows plus the thirteen-byte state record for each selected pair, and each case performs six multiply starts. The focused strict-warning test passes and confirms stack/DB and final X/Y values. The full aggregate passes 262 direct + 13 dedicated + 1 smoke (276 programs).

## Current continuation — 2027-01-01

Added `battle_party_order_swap_records_test.c`, which directly executes the actual static `BattleSwapPartyEntries` for all six unordered pairs among four party slots. Each case verifies party IDs, 16-bit battler pointers, both halves of each four-byte status/icon row, preservation of untouched rows including the Capsule row, caller stack/DB, and the helper’s M16 return width. The focused strict-warning test passes all six pairs. The full aggregate passes 261 direct + 13 dedicated + 1 smoke (275 programs).

## Current continuation — 2027-01-01

Added `battle_party_target_mask_publish_test.c`, which runs the actual `TargetPublishSelectionMask` on all 16 subsets of the four party slots. It confirms the published mask preserves slot bits and that the fifth target record (Capsule), marked unavailable by `TargetFinishPartyRecords`, contributes no bit even when its synthetic selected byte is nonzero. This gives direct source-test evidence for the normal `$81:D4E0` mask range used by the formation-swap helper. Focused test passes. The full aggregate passes 260 direct + 13 dedicated + 1 smoke (274 programs).

## Current continuation — 2027-01-01

Added `battle_formation_swap_mask_test.c`, which includes and runs the actual static `BattlePickSwapMembers` helper for every byte mask under strict C11 warnings. The source path is exhaustive: two set bits return the first two positions; four clear bits hand off at `$81:C8BC`, preserving the residual mask, selected count, picks, and CPU state. It also exposes that synthetic high bits can extend the scan beyond four party positions; the target-selection source marks the fifth (Capsule) record unavailable, so normal published masks are limited to four party bits. Focused test passes all 256 masks. The full aggregate passes 259 direct + 13 dedicated + 1 smoke (273 programs).

## Current continuation — 2027-01-01

Extended the `$83:ABE9` X16 sprite fallback check to execute the real bridge and interpreter tail against the generated USA listing image. Its synthetic guest sequence exercises XBA, REP, four ASLs, ADC and RTL; the focused run passes with A=`$2120`, M0X0, carry clear and stack restored to `$1FF3`. Registered the runner in the aggregate suite. This closes the narrow host interpreter handoff check for one synthetic instruction path, not retail byte parity, authored graphics data, or end-to-end rendering. The complete aggregate passes 258 direct + 13 dedicated + 1 smoke (272 programs).

## Current continuation — 2027-01-01

Replaced the full scene-object fixture's `$83:F9EE` stub with actual `Lufia2MapCellOffsetLong`. Synthetic source coordinates X=8/Y=6 at section width 20 drive WRMPYA=6, WRMPYB=20, product 120, and returned byte offset X=`$0100`. The callback checks wrapper return `$83:F9F1`, outer JSL unwind and the composed parent output; focused object runner passes all 20 checks. Three other children remain stubbed, including `$83:ABE9`, whose real host native-fallback path is still untested. The full aggregate passes again: 258 direct harnesses + 11 dedicated runners + 1 smoke program (270 total).

## Current continuation — 2027-01-01

Bounded the missing `$83:ABE9` native-fallback test infrastructure. The existing object-list harness links only the semantic decomp library and its `Lufia2Memory` bus. The runtime snapshot-extension harness creates `Snes`/`CpuState` fixtures but stubs interpreter rollback and executes no guest instructions. A true bridge test must link the host bridge/interpreter and provide a synthetic LoROM cart backed by the generated program image plus initialized guest RAM/stack. This is feasible as a separate runner integration and still would not prove retail-ROM parity. Recorded the exact boundary in `research/field-scene-graphics-resource-routing.md`; no source/runtime tests were changed in this documentation pass.

## Current continuation — 2027-01-01

Resolved the apparent world-map NMI target mismatch in the build-generated listing image. At `$86:D323`, bytes `A2 F6 CE 86 68 A9 86 85 6A 60` decode under the source M8/X16 context to `LDX #$CEF6; STX $68; LDA #$86; STA $6A; RTS`, matching `Lufia2WorldMapResetSceneState`. The text dump's `LDA #$8586 / ROR A` is width-desynchronized: M16 consumes the `STA dp` opcode as an immediate high byte. This closes only the listing-image decode question; exact retail-ROM parity and runtime reachability remain unknown. Details are in `research/native-coverage-inventory.md`.

## Current continuation — 2027-01-01

Added a direct synthetic execution of actual `$83:F9EE` `Lufia2MapCellOffsetLong` to the scene object harness. For A=`$0203` and section width 10, the SNES multiply fixture records WRMPYA=3, WRMPYB=10, RDMPYL=30, and the helper returns X=`$0040` at `$83:F9F1` with stack restored. Focused runner passes 20 object checks. This covers the coordinate helper in isolation; it does not prove child interoperation in the full graphics pipeline, whose four child seams remain stubbed. Full aggregate passes: 258 direct harnesses + 11 dedicated runners + 1 smoke program (270 total); the host build also succeeds.

## Current continuation — 2027-01-01

Added one full `AssembleObjectGraphics` fixture with stubbed children `$83:AB7C/$83:ABE9/$83:F9EE/$80:F35B`. It validates call order/frames, one copied metatile, slot allocation 2, VRAM base `$6000`, palette 1 and final two-plane DMA registers (source `$D010`, destination `$6100`, length `$10`). It returns `$80:F1E0` with DBR/stack restored. Separately, actual `Lufia2SpriteReserveAllocation` writes `$85` to two free slots for actor 5 and actual `Lufia2SpriteComputeVramBase` maps `$1200` to `$2120`; M1X0 correctly hands off at the latter's M1X1 guard. `actor_bridge.c` sends this X16 context through `interp_tier_dispatch_tail` at `$83:ABE9`; end-to-end execution of the interpreter fallback remains untested. All 19 object checks pass in the full aggregate: 258 direct + 11 dedicated + 1 smoke program (270 total). The host build also succeeds.

## Current continuation — 2027-01-01

Added two `AssembleLocateSource` cases to the object harness. With record offset `$40`, object width 3 and section width 20, flag clear chooses layer-cell base at table index 2 (`$1000`) and flag set chooses index 0 (`$0800`); both compute stride `$22` and clear the tile-attribute scratch. The fixture seeds the absolute-width operand through the bank-$7E window and the layer bases through their long WRAM addresses. All 15 object-list checks pass in the full aggregate: 258 direct + 11 dedicated + 1 smoke program (270 total).

## Current continuation — 2027-01-01

Extended the object-list harness with actual `AssembleCopyMetatiles` 1×1 and 2×2 paths. Synthetic map word `$0005`, base `$2000`, and first word `$C405` produce `$7F:2028`; the 2×2 rows begin at `$0200/$0224`, generate tile addresses `$3008/$3010/$3018/$3020`, preserve first attribute word `$A101`, and finish at X `$0248`. This agrees with `field_cell_view.c`'s 8-byte metatile stride. All 13 object-list checks pass in the full aggregate: 258 direct + 11 dedicated + 1 smoke program (270 total).

## Current continuation — 2027-01-01

Extended `field_scene_graphics_object_list_test.c` to eleven checks. Five call `AssembleReadRecord` for width/height shape values including byte-underflow cases, verify the shape index `(height-1) | (2*(width-1))`, dimensions and sprite-count table lookup. Four directly exercise tile-use flag masks `$0C/$08`; two full list paths verify tileset load/DMA, direct `$FF` termination, and 10-byte non-graphics skip to `$80:F1EE`, with DBR/stack restoration. The full aggregate passes 258 direct harnesses + 11 dedicated runners + 1 resource-codec smoke (270 programs). Graphics-positive assembly remains open.

## Current continuation — 2027-01-01

Extended `field_scene_graphics_selectors_test.c` to seven strict-warning cases, covering normal auxiliary resources present and absent as well as normal/Cave selectors and Cave reset. Synthetic loader returns produce IDs `$0162/$0166`, destinations `$7E:C000/$7E:4000`, derived offset `$D234`, table offset `$C002`, VRAM `$1000`, DMA `$2000`, and palette skip `$20`; empty path returns without child calls. Loader children and authored table values are unavailable, so this is source-routing evidence only. The full aggregate passes 258 direct harnesses + 11 dedicated runners + 1 resource-codec smoke (270 programs).

## Current continuation — 2027-01-01

Added `battle_vram_queue_slot_test.c` for the actual `$85:ECDB` queue search. The strict-warning harness passes four cases: free first row, free last row at offset 90, full 16-row queue handing off at `$85:ECEE` with Y=96, and X8 rejection before bus reads. Authored queue pressure and NMI timing remain unknown.

## Current continuation — 2027-01-01

Added `battle_enemy_graphics_group_capacity_test.c` around the actual `$85:DF44` routine. Three synthetic distinct graphics IDs fill the three slots and each runs the sprite/size/attribute children; the fourth distinct ID hands off at `$85:DF73` without being inserted. The focused strict-warning run passes. This verifies the source capacity boundary with stubbed children, not authored encounter data or retail reachability.

## Current continuation — 2027-01-01

Classified the compact `$85:DF44` enemy-graphics-group LLE site. The source initializes three `$FF` group slots, reuses a matching ID, fills the first empty slot, and hands off at `$85:DF73` only when all three slots contain other IDs. The checked-in USA listing implements the same three-entry scan and falls through to BRK after no match. Authored four-distinct-group encounters, exact retail bytes, and a dedicated capacity harness remain open. Added the boundary to [native coverage inventory](research/native-coverage-inventory.md); no gameplay code changed.

## Current continuation — 2027-01-01

Mapped both BRK poison sites inside dispatcher `$81:A832` to their C handler guards: IP action `$08/$18` hands off at `$81:AB6A` for a zero parameter, and Capsule action `$0B/$1B` hands off at `$81:AD8C` for a negative or non-Capsule actor marker. Added `battle_special_action_guard_test.c`; it passes three strict-warning checks with no child calls on the tested boundary paths. The complete C harness run passes **256 direct harnesses + 9 dedicated runners + 1 resource-codec smoke (266 programs)**. Invalid-state authorship and retail reachability remain unverified.

## Current continuation — 2027-01-01

Traced the `$81:C739` battle-command LLE node's poison site `$81:C8BC` to the formation-swap selector path. The source scans four party slots for two set bits; if a non-cancel child result has fewer than two, it returns a handoff to `$81:C8BC`. In the USA listing the success branch at `$81:C8B6` targets `$81:C8BD`, immediately after the BRK opcode and operand. This explains the exceptional boundary and unusual successful continuation in the listing-derived source model. No dedicated full caller harness or exact retail evidence is available, so child reachability remains open. Added the finding to [native coverage inventory](research/native-coverage-inventory.md); no behavior change.

## Current continuation — 2027-01-01

Classified `$81:F7ED` `Lufia2PartyStatGrowth` as a real exceptional LLE boundary rather than a normal-path decode gap. Its BRK site `$81:F87E` is the target of the listing branch for a limited gain of at least five; the C routine returns a boundary with that resume PC. The existing strict-warning `party_stat_growth_limits_test.c` passes 24 checks, including four-point normal return at `$81:F87D` and five-point handoff at `$81:F87E`. Authored reachability and retail bytes remain unverified. Added this classification to [native coverage inventory](research/native-coverage-inventory.md).

## Current continuation — 2027-01-01

Mapped both `$83:8D42` layer-scroll LLE variants to the same width-sensitive site at `$83:8DAE`: it is the high byte of listing instruction `ADC #$0080` at `$83:8DAC` when M=16, but appears as BRK if decoded at M=8. The source’s scaled path returns through X-prepare M1X0, scale M1X0→M0X0, Y-prepare M0X0→M1X0, and final scale M1X0→M0X0 before that ADC. This supports the M16 operand interpretation for the mapped normal path, not all child/caller routes or retail bytes. Added the crosswalk to [native coverage inventory](research/native-coverage-inventory.md); no CFG or behavior change.

## Current continuation — 2027-01-01

Traced LLE node `$81:94CA` (`Lufia2BattleEffectSelectPortraitStream`) through its C implementation and the checked-in USA listing. The C normal path returns at `$81:94E9`; negative target bytes and the exact value `$04` hand off at `$81:94EA`, matching the listing-derived BRK poison site. The existing focused synthetic harness passes 18 checks across target/party selectors 0–3 plus `$04` and `$80`. Authored selector distribution, other positive selectors and exact retail bytes remain open. Recorded the evidence boundary in [native coverage inventory](research/native-coverage-inventory.md); no game behavior or CFG was changed.

## Current continuation — 2027-01-01

Classified the compact listing-derived LLE variant `$83:B82F` (`Lufia2FieldRefreshMenuSelection`) against its metadata, semantic C width guard, source callers, and generated listing image. The manifest has an M1X1 variant while function metadata and the area-transition caller wrapper specify M1X0; the C routine hands off on X8, and the listing-derived image has BRK at `$83:B845`. The other enumerated source caller is the menu routine, whose metadata entry is M1X0 but whose C wrapper does not guard X width. This is not enough to declare the X8 context unreachable or validate retail bytes, so no analyzer bound or behavior change was applied. Added the evidence boundary to [native coverage inventory](research/native-coverage-inventory.md). No tests or build were needed for this documentation-only pass.

## Current validation — 2027-01-01

Refreshed the cached host build from the Arcanorum-worker root with `cmake --build build/audit-linux-runtime-gl --parallel 3`; it succeeded. `python3 projects/lufia2/tools/run_synthetic_c_harnesses.py` passes **258 direct harnesses + 11 dedicated runners + 1 resource-codec smoke (270 programs)**. `python3 -m unittest discover -s projects/lufia2/tools -p 'test_*.py' -v` passes **51 tests**. These validate the pinned source model, tool joins, and synthetic fixtures only; no ROM-backed gameplay run was performed. The full aggregate takes a few minutes because it recompiles each harness and includes exhaustive numeric fixtures.

## Current continuation — 2027-01-01

Extended `party_equipment_modifier_test.c` to execute the actual auto-equip score preparation routine across 65,536 synthetic input tuples. The two output words match 16-bit `+$22` and quarter-scaled `+$24/$22` formulas, including word wrap. The combined strict C11 harness passes 196,672 checks. The user-facing names of the score words and the `$82:BB66` table bytes remain unknown without authored data.

## Current continuation — 2027-01-01

Joined the item record's secondary-description ID (`+$34`) to the shared action-message resource parser. `$82:FEFE` reads the selected six-byte secondary record through `$84:8F10`, forms message ID `$0300 + secondary_ID`, and calls `$85:C4F1`; the parser's `-$00D0`, doubled-index rule makes the `$97:8000` lookup index `2 * ($0230 + secondary_ID)`. This closes the source-level ID conversion route only; the authored pointer entries, encoded text, dictionaries, and rendered description remain unavailable without the exact ROM data. See [item record layout and loader](research/item-record-layout-and-loader.md).

## Current continuation — 2027-01-01

Clarified the Capsule battle-state gate at `$0A7F`: battle setup clears the `$0A6C` Capsule actor pointer on the `$FF` increment-to-zero branch, while the experience award routine skips any `$0A7F` value with bit 7 set. These predicates match the direct source writers found so far (`$FF` and `7`) but diverge for other byte values, whose runtime reachability and indirect writers remain unproven. The report keeps `$0A6C` (turn eligibility) distinct from `$0A88` (Capsule record used by action preparation and rewards). See [Capsule monster battle link and turn eligibility](research/capsule-monster-battle-link-and-turn.md).

## Current continuation — 2027-01-01

Added a source-backed battle record-pointer map: `$0A6E..$0A7A` is the six-entry enemy pointer span, `$0A80..$0A86` holds four party pointers, `$0A88` is the fifth party/Capsule record pointer used by action preparation and experience rewards, and `$0A6C` is the separate Capsule turn gate. This consolidates the pointer domains but does not establish authored record contents or the relation to the menu-selected Capsule ID/form. See [Capsule monster battle link and turn eligibility](research/capsule-monster-battle-link-and-turn.md).

## Current continuation — 2027-01-01

Traced the producer boundary for the shared Capsule work block `$10DF`: `$82:C261` populates it from the selected ID `$11A3` only when `$0A7F == 7`, and its direct callers are in menu/inventory, default/restore, and Cave-exit paths. No battle C file directly calls `$82:C261`; battle finalization's `$85:8A03` child is not reconstructed here, so whether that child refreshes `$10DF` before the first Capsule action remains open. Do not infer pre-battle freshness from `$0A6C` and `$0A88` holding the same address. See [Capsule monster battle link and turn eligibility](research/capsule-monster-battle-link-and-turn.md).

## Current continuation — 2027-01-01

Resolved the `$85:8A03` target via `FUNCTION_INDEX.md`, `functions.toml`, the bridge binding, and its C implementation: it is `Lufia2BattleInitializePartySpriteDescriptors`. It copies the 65-byte sprite descriptor template and writes descriptor data from five display-ID checks; it has no access to the Capsule stats block or the Capsule ID/form fields. This rules out that particular battle-setup child as the `$10DF` refresher. No direct battle-source call to `$82:C261` was found, so when the work block is refreshed before battle remains open. Updated [Capsule monster battle link and turn eligibility](research/capsule-monster-battle-link-and-turn.md).

## Current continuation — 2027-01-01

Completed the direct caller join for active Capsule-stat refresh. Every mapped path that sets or restores `$0A7F=7` then runs the loader before returning: session setup uses `$82:C352 -> CapsuleRefresh -> $82:C261`; inventory Capsule activation calls `$82:C261`; Capsule menu return and save-state restoration also call it. This supports fresh `$10DF` data on those enumerated paths, while universal battle-entry freshness and indirect/malformed-state paths remain unverified. Corrected the previous state note accordingly; see [Capsule monster battle link and turn eligibility](research/capsule-monster-battle-link-and-turn.md).

## Current continuation — 2027-01-01

Rebuilt the cached native analyzer with temporary diagnostics and reran it against the existing listing-derived USA binary, effective CFG and identical 34 roots. The output exactly reproduces the 1,552-node manifest and locates the two no-successor calls inside `$81:895E`: `JSR ($8C5C,X)` at `$81:8AA4` and `$81:8B15`. Each site has 136 static dispatch candidates; the analyzer reports eleven unknown-callee-exit candidates at each site (`$81:8C5A` self-loop and the ten unjoined effect targets already listed in the battle-effect opcode report). This resolves the active listing-derived analyzer cause: the indirect effect-handler call continuation is not proven across those targets. Exact retail ROM identity and runtime reachability remain unverified. Documented the callsite and evidence boundary in [native coverage inventory](research/native-coverage-inventory.md). Diagnostic build changes and generated manifests are under ignored build output; no tracked analyzer or gameplay source changed.

## Current continuation — 2027-01-01

Mapped the next compact LLE case, Ancient Cave floor entry `$83:9E31`. Its 89-instruction CFG calls internal builder `$83:9013` at `$83:9F32`; the callee CFG itself has 1,107 instructions and is AOT-eligible, but has no exported exit-mode fact because `bank83.cfg` does not declare one. The C builder returns through `$83:99C7 RTS` on success and uses explicit handoff results on two data-read failures; the parent simulates the RTS only on normal return. Documented this exact boundary in [Ancient Cave generation and state](research/ancient-cave-generator-and-state.md). No exit annotation was added because child-call width effects still need a complete path proof.

## Current continuation — 2027-01-01

Traced the normal-return width for Ancient Cave's internal builder `$83:9013`: X remains 16-bit through the cave source, section reading explicitly returns A8/X16, the verified map decompressor exits M1X0, and the final attribute pack is called after A8 is restored. The two source failure paths are handoffs, not normal builder returns. A temporary CFG-copy probe with `exit_mx_variant 839013 M1X0 M1X0` made `$83:9013` and `$83:9E31` AOT-eligible and reduced the listing-derived LLE count from 31 to 30. This supports the source-level return fact, but is not retail-ROM parity and no persistent submodule annotation was made. Details are in [Ancient Cave generation and state](research/ancient-cave-generator-and-state.md).

## Current continuation — 2027-01-01

Audited the other compact LLE node `$80:E566` (`Lufia2FieldTestConditionList`). Automatic indirect-call recovery produces 166 distinct candidates at `$80:E58B`, while the listing-backed condition-table census has 128 slots and 103 distinct targets; 63 manifest targets lie past the table, including 59 of the 152 unproven-return candidates. The three direct callers load X `$00/$02/$04`. A temporary CFG copy bounded to those three entries made the node AOT-eligible and reduced LLE-only variants 31→30. The overread finding is concrete, but the bound is not applied persistently because runtime/retail reachability is not independently verified. Details are in [field-condition indirect table](research/field-condition-indirect-table.md).

## Current continuation — 2027-01-01

Resolved the short `$80:F734` BRK-marked CFG case. `$80:F789` is the high byte of `$80:F787` `AND #$003E` in the expected M16 continuation; the called `$80:F81C` helper is verified M1X0→M0X0 and its C body executes `REP #$20`. A temporary exit-fact probe made `$80:F734` AOT-eligible and changed the listing-derived manifest from 1,552 variants (1,521 AOT / 31 LLE) to 1,553 (1,523 AOT / 30 LLE). Added [field cell-address CFG width boundary](research/field-cell-address-cfg-width.md). No persistent CFG change or retail-ROM claim.

## Current continuation — 2027-01-01

Classified the short `$85:ECDB` LLE case as a real exceptional boundary, not an operand-width false decode. Variant `85ECDB:M0X0` is 13 instructions and reaches listing opcode `$00` at `$85:ECEE` when the 16-row battle VRAM upload queue has no free slot. The verified C routine returns on a free row at `$85:ECEF` and hands the full-queue case back to the interpreter at `$85:ECEE`. Added this distinction to [native coverage inventory](research/native-coverage-inventory.md); no behavior change.

## Current continuation — 2027-01-01

Inspected the native analyzer predicate for `truncated_call_continuation` in the build's pinned `snesrecomp` dependency source. It fires for a decoded JSR/JSL that is not marked terminal and has no CFG successors; the decoder can yield no successors for either an unavailable continuation or a proven empty callee-exit set. The format-3 manifest does not include the triggering instruction or per-instruction successors, so the exact site/reason for `$81:895E` remains unresolved. Updated the coverage report to record this definition and avoid treating the reason label as a proven source gap. No analyzer or gameplay code changed.

## Current continuation — 2027-01-01

Joined the LLE-only manifest variant `$81:895E` to its verified semantic function metadata, generated bridge binding, C implementation, and seven direct USA-listing callers. It is `Lufia2BattlePlayEffect`, with 301 manifest instructions and 304 AOT-exact demands, yet remains LLE-only for `truncated_call_continuation`. This shows that a manifest LLE classification is not by itself proof that the gameplay behavior lacks a C implementation; the analyzer's truncation reason remains unexplained and the classification was left unchanged. Documented the distinction and evidence in [native coverage inventory](research/native-coverage-inventory.md). No source behavior changed; prior build and test results remain the latest executed validation.

## Current continuation — 2027-01-01

Added a qualitative system-evidence map to [native coverage inventory](research/native-coverage-inventory.md), linking major runtime, field/event, world, battle, progression, item/Cave, Capsule, menu, graphics, and audio areas to their current reports and naming each area's principal data/runtime boundary. Counts are stated separately: 2,307 function metadata entries, 1,552 CFG variants, and 113 Markdown topic reports; none is a whole-game completion percentage. The map is documentation/navigation only and does not change the existing validation results.

## Current continuation — 2027-01-01

Extended the SPC startup handshake harness to restart the same driver after startup. It seeds stale command/transfer state, calls the real `Lufia2SpcDriverStart`, then stalls the DSP-reset timer after seven of fifteen ticks and resumes with the remaining eight. The focused strict C11 harness passes 9 checks, confirming state reset, retained progress, and completion through the `$AB/$CD` handshake. This is a synthetic timing model; hardware timing and original SPC bytes remain unverified.

## Current continuation — 2027-01-01

Expanded `party_clear_equipment_test.c` from one synthetic party record to all seven record pointers. It executes the actual six-slot clear loop for 42 slots and checks all 256 packed-count bytes, including marker-masked IDs and the source's two empty-slot increments per record. The strict C11 focused harness passes 305 checks. The all-record loop's source arithmetic is confirmed; inactive-record gameplay reachability and ID-zero counter intent remain open.

## Current continuation — 2027-01-01

Extended the packed item-count harness to cover the full 9-bit reader domain and all increment inputs: all IDs 0–511 and aliases 512–1023, plus all 256 amount bytes crossed with 16 prior nibble values for both parities. The strict C11 harness passes 9,233 checks, including ID-zero visibility asymmetry and the existing mutation/list cases. This establishes source indexing and increment arithmetic only; original item meanings and retail stock values remain unknown.

## Current continuation — 2027-01-01

Extended the standalone Capsule resume harness to execute the actual save-offset, load, and store routines for all seven synthetic IDs. Each ID now checks its 24-bit experience/stat offsets, five loaded stat bytes, and independent level/experience/stat write-back. Strict C11 warning build and execution pass 328 assertions total. This closes an ID-coverage gap in the fixture only; table values and retail save compatibility remain unverified without the exact ROM.

## Current continuation — 2027-01-01

Extended the existing production `ResetConsole` integration fixture with two early-return cases: injected temporary SRAM-buffer allocation failure and absent captured power-on snapshot. Both call the actual host reset function, show the “Reset unavailable” overlay, and preserve seeded SRAM. The focused production serializer/loader/reset harness passes 9 checks. These paths are test-local fault injections; the desktop process and actual ROM remain untested.

## Current continuation — 2027-01-01

Added a direct callback check for `Lufia2ResetRuntime` to the actual Lufia snapshot-extension harness. After a valid synthetic state apply sets resume PC `$28ABCD`, the callback resets it to `$008000`, clears observable raster history/flags, and leaves checked emulated CPU/PPU values intact. The dedicated extension runner passes 57 checks. This callback-only case is separate from the production `ResetConsole` integration above; no ROM runtime check was performed.

## Current continuation — 2027-01-01

Audited the malformed Battle turn-queue boundary by extending the source-execution harness. Eleven entries remain the mapped normal maximum (4 party + 6 enemy + one Capsule). A synthetic twelfth append at priority zero reaches the zero terminator and makes the actual C routine traverse all 65,536 16-bit Y values: 65,536 shift iterations, 196,608 shift writes, plus three staged writes across `$85:1B8F..$86:1B90`. Focused strict-warning harness passes 26 checks. This proves the pinned routine's out-of-contract behavior only; it does not show retail reachability or exact-ROM parity. See [battle queue report](research/battle-encounters-turn-order-and-outcome.md).

Completed a source-wide census of turn-queue producers: enemy collection visits six pointer slots, Capsule collection visits one, and party collection visits the active count copied from the menu list (capacity four). The party builder is a do-while loop, so a malformed zero count wraps through 256 slots; no checked-in collector path independently guards the insertion routine. The 11-entry normal bound is conditional on a valid nonzero party count and one pass of each builder. Full authored-data composition and retail reachability remain open.

Added `battle_party_turn_count_boundary_test.c` around the actual `Lufia2BattleQueuePartyTurns` routine. For count 1 it confirms one slot and the expected return X=1. For synthetic count 0 it observes 256 party-count reads, no queue writes when the synthetic records are null, and final X=`$0100` (the 16-bit X increments while the 8-bit accumulator comparison wraps to zero). The focused strict-warning test passes two cases; zero-count behavior is malformed-state source evidence only.

Joined the party-count source chain: new-game/default record initialization copies one count byte and four IDs from `$85:B2A1` into menu WRAM; battle setup copies that count to `$153C`. The active-menu add/remove routines cap at four, reject duplicates, and prevent removing the final member. Exact default table bytes and any save/restore or computed writers remain unjoined, so a positive initialized count is not proven against the original data.

Closed the save-side count producer/consumer join: the serializer stores party slots `$0A7B..$0A7F` but not `$0A7A`; restore copies four IDs back, runs the real party-pointer rebuild, then recounts IDs with bit 7 clear into `$0A7A`. Updated `save_state_restore_recovery_test.c` so its saved payload, not a synthetic child write, supplies IDs `[0,$FF,1,$FF]`; the actual restore route still passes and the resulting count is 2. Empty/corrupt saved-slot reachability and the default table value remain unknown.

Extended `save_state_pack_pipeline_test.c` to check the actual five-byte party/header source sequence: saved payload offsets `$05..$09` receive `$0A7F,$0A7E,$0A7D,$0A7C,$0A7B`, while count byte `$0A7A` is omitted. The synthetic bytes `$07,$FF,$01,$FF,$00` round-trip in the checked order. The focused pack harness passes all ten orchestration/unwind cases; the full aggregate is being refreshed after this fixture change.

## Current continuation — 2027-01-01

Mapped field scene-graphics resource selection in `field_scene_graphics.c`: normal map and Cave scene-list paths, tileset/palette selectors, auxiliary tables, staging/VRAM destinations and pointer/header staging. The new harness calls the actual static `IndexSceneRecords`; count 1 writes one record and terminator, while count 0 wraps its 8-bit do-while counter through 256 records and reaches beyond the 128-slot staging span. The focused test and full 264-program C aggregate pass. This is synthetic/source evidence; authored table values and use of a zero count remain unknown. See [the report](research/field-scene-graphics-resource-routing.md).

## Current continuation — 2027-01-01

Corrected the `$80:E59E` indirect-table index interpretation against the call sequence. The list byte plus `$60` is left in A; X is restored from saved DP `$8B` and selects the table pointer. Existing C callsites save X=`$00/$02/$04` for leader/cell/object lists, and the listing targets at those slots are `$E15A/$E458/$CD88`. The tool now reports all 128 even pointer slots separately from these three source-confirmed indices. Its 100 named opcode destinations plus three direct condition handlers still account for all 103 unique targets; named destinations all join to an existing C routing group. The full listing census does not prove the remaining slots are reached. See [the report](research/field-condition-indirect-table.md) and [tool](tools/field_condition_dispatch_table.py). Retail ROM comparison and authored reachability remain open.

## Current continuation — 2027-01-01

Corrected the event-area extent description: `ObjectRegionContext` requires M=8, and `$80:CE7E` subtracts byte endpoints in 8-bit mode; width and height are single-byte WRAM fields. The focused direct-helper harness passes ordinary, equal, and modulo-wrap endpoints (`$FA` to `$05` gives `$0B`) and confirms the neighboring field stays unchanged. The complete strict-warning aggregate passes: 254 direct + 8 dedicated + 1 resource-codec smoke program (263 total). Expanded the harness across all 31 `$E0-$FF` event-point selectors except `$FB`, the active-slot `$FB` path, all 64 `$20-$5F` actor selectors, and all 128 `$60-$DF` event-list keys. `$00-$1E` wrapped actor selectors and a `$DF` list miss are now exercised; `$1F` maps to `$FF`; a synthetic case confirms the search tests key equality before sentinel termination and reads the following bytes on a match. Retail use remains unknown.

## Current continuation — 2027-01-01

Traced object-flag provenance across the copy callers: scene text uses default `$33` or an upload operand; object-area/size event readers store one literal stream byte directly to `WRAM_FIELD_OBJECT_FLAGS`; object-record paths load the byte at record offset 1; animation-region save/restore preserves the existing byte. Shared update/copy handlers therefore have multiple possible incoming sources. Authored values and exact map usage remain unavailable. Extended the connected `copy_block` harness to pass stream flags `$01/$10/$11` through the actual event handler and copier against listing masks `$11/$22/$44/$88`, checking tile-only, attribute-only, and full modes. The full strict-warning aggregate passes: 253 direct + 8 dedicated + 1 resource-codec smoke program (262 total).

## Current continuation — 2027-01-01

Connected caller flag semantics to the tile copier. The text rectangle wrapper defaults flags to `$33`, which matches listing masks `$11/$22` for full copies and leaves `$44/$88` unselected; its upload variant replaces that byte from the script. Added an actual copier test with separate synthetic layer bases for the `$33` selection. Full aggregate is running; retail scripts and ROM remain unverified.

## Current continuation — 2027-01-01

Added a listing-assembled census for direct calls to `$83:8B6A`. The checked-in USA listing contains 11 direct callsites (6 in bank `$80`, 5 in bank `$83`); source return-address contracts map them to three scene-render paths, three event/object-region paths, and five field animation/object paths. The focused two-test run passes. This improves static caller coverage only; it does not prove runtime reachability or retail-ROM identity.

## Current continuation — 2027-01-01

Cross-checked the copy-mask data against the checked-in USA listing: its explicit `db 11 00 22 00 44 00 88 00` after `$83:8B6A` gives indexed layer masks `$11/$22/$44/$88` at `$83:8C82`. The rectangle harness now runs all three bit-copy modes for all four listing masks (12 combinations) and passes the 2×2 stride/priority checks. Focused strict-warning compile/run passes. The complete strict-warning aggregate passes: 253 direct + 8 dedicated + 1 resource-codec smoke program (262 total). Listing data is not verified against the exact retail ROM.

## Current continuation — 2027-01-01

Expanded `field_copy_object_tile_rectangle_test.c` across all three source modes using synthetic layer masks: full non-priority bits, tile-number mask `$03FF`, and attribute mask `$0C00`. All modes copy across a 2×2 rectangle and preserve the complementary destination bits. Focused strict-warning compile/run passes. Full aggregate rerun is pending. The synthetic mode masks do not identify the retail `$83:8C82` bytes.

## Current continuation — 2027-01-01

Added `field_copy_object_zero_extent_test.c` for native byte dimensions at zero. Actual `$83:8B6A` execution shows width `$00`/height `$01` and width `$01`/height `$00` each run 65,536 tile-word copies and return; both zero reaches the 262,144-word limit and hands off at `$83:8C29`. Strict-warning focused compile/run passes. Full aggregate rerun is pending. This describes the reconstructed routine’s synthetic input behavior, not authored retail usage.

## Current continuation — 2027-01-01

Added a fifth `copy_block` fixture with a valid deeper stack and synthetic 4-cell layer data. The actual `$80:CE33` handler now runs through operand reads, `$80:D0BA` update entry, the 2×2 `$83:8B6A` tile copy and layer-pair render, returning `EVENT_OPCODE_NEXT`; all four destination words match expected source bits while preserving destination priority. Focused strict-warning compile/run passes. Full aggregate rerun is pending. This is synthetic handler/update evidence only, not an authored-map or retail-ROM comparison.

## Current continuation — 2027-01-01

Extended the actual `copy_block` fixture to slot-local `EventValue` selectors `$FC/$FD`, backed by slot-variable values `$05/$06`. The harness bus now models the SNES 8×8 multiplier used by the slot-variable pointer calculation. Focused strict-warning compile/run passes literal dimensions, global `$A0/$A1`, local `$FC/$FD`, and cross-bank cases. Full aggregate rerun is pending. Synthetic values only; no authored selector use is claimed.

## Current continuation — 2027-01-01

Extended the actual `$80:CE33` handler fixture to exercise script-bank rollover. With the stream starting at `$90:FFFD`, flags/point operands end at `$FFFF`; width and height are read from `$91:8000/$8001`. The source advances the event-bank field and resumes at `$8000`; the final expected pointer is `$91:8002`. This case passes alongside literal and global-value dimensions. Focused strict-warning compile/run passes; full aggregate rerun is pending. Synthetic bytes only; no authored ROM event script is claimed.

## Current continuation — 2027-01-01

Added `tools/event_copy_block_operand_sequence_test.c`, which runs the actual `$80:CE33` `EVENT_OP_UPDATE_OBJECT_SIZE` handler over synthetic bytes for flags, destination point, source point, width, and height. It verifies both point lookups, byte-width/height staging, exact five-byte script-cursor advance, and expected `$80:D0BA` handoff before update because the fixture stack is below the update helper threshold. The focused strict-warning compile/run passes both literal and `$A0/$A1` global-value dimension cases. The complete strict-warning aggregate passes: 252 direct + 8 dedicated + 1 resource-codec smoke program (261 total). This remains synthetic source-path evidence; authored map bytes and raw `$E5A4` table correspondence are open.

## Current continuation — 2027-01-01

Resolved the `$83:8B6A` multi-row probe. The test had initialized `WRAM_FIELD_SECTION_WIDTH` at `$7F:05B9`, while the implementation reads the 24-bit address `$00:05B9` (the `$7E` WRAM mirror). That left section width zero and produced row advance `$FFFE`; the second row therefore returned to the first. The fixture now writes the actual mirrored address and the synthetic 2×2 case passes, including all four source cells, row stride, preserved priority bits, and untouched sentinel. This fixes the harness setup; it does not add retail-ROM or runtime evidence. Focused strict-warning compile/run passes, and the full aggregate rerun also passes: 251 direct + 8 dedicated + 1 resource-codec smoke program (260 total).

## Current continuation — 2027-01-01

Initial `$8E copy_block` continuation established the local handler-to-`$83:8B6A` tile-copy path and a one-row fixture; this entry is superseded by the later 2×2 correction above. The local operand order is now recorded at source-call-site level in the map-logic crosswalk. Authored event bytes and ROM pointer-word reachability remain unverified.

## Current continuation — 2027-01-01

Added `event_party_refresh_clear_mode_test.c` around the actual `$80:D5BC/$80:D5EB` entry functions. Two synthetic runs verify shared child order, temporary actor-state bit, restored actor slot/state, stack and width return, and the exact `$72` distinction: `$A7` passes through the ordinary handler while `$A6` passes through clear-mode. External child internals remain stubbed. The strict-warning aggregate now passes 249 direct + 8 dedicated + 1 resource-codec smoke program (258 total); this is source-path verification only, with opcode IDs, authored use, and sprite/runtime behavior open.

Cross-system trace narrows the `$72` behavior: `$83:A21A` writes `$80` to DP `$72` after the OAM loop only when bit 0 is clear; the NMI service treats `$72 & $C0` as pending, performs OAM DMA, and clears bit 7 while preserving other bits. Thus clear-mode can force an OAM upload request if the actor-slot child leaves bit 0 clear. Child mutations and authored call contexts still prevent a universal per-refresh claim.

Added `field_sprite_oam_request_nmi_test.c` composing the actual field sprite builder, NMI request gate, and NMI upload routine. Hidden synthetic actors plus DP `$72=$00` produce `$80`, branch to OAM DMA setup, upload `$7E:0100..031F` on channel 6, and clear the request; `$72=$01` suppresses request creation and leaves DMA unprogrammed. The full strict-warning aggregate passes 250 direct + 8 dedicated + 1 resource-codec smoke program (259 total). This verifies the synthetic source chain, not authored map actor states or retail timing.

## Current continuation — 2027-01-01

NMI callback cross-check found a source/listing mismatch: five of the six host-bridge callback targets have literal installation sequences in `recomp/program/usa.asm`; world-map `$86:CEF6` is installed by reconstructed `Lufia2WorldMapResetSceneState`, but the listing block at `$86:D2D6` has no matching target literal and ends with opaque-looking `LDA #$8586 / ROR A`. The Japan listing has no `$86` segment to cross-check. Updated the coverage report to classify the mapping as unresolved rather than listing-confirmed. The checked-in USA listing itself is not checksum-verified against the exact retail ROM. Existing 17-check NMI callback harness and prior C/Python/build validation remain the latest test evidence; no test was needed for this documentation-only correction.

## Current continuation — 2027-01-01

Same-frame order is mapped at source level: normal field frames reach `$83:81C6` as the last update service; `RunFieldTriggers` ticks events, passes the pending-event gate, calls `$80:E722` to start a slot, ticks again, then probes regions (`$83:B66E` before `$83:B747`). New slots start at timer `$81`, which the second tick decrements to `$80` and runs. New `event_same_tick_stair_reset_test.c` composes actual start/timer routines and confirms a synthetic first script containing `$AB,$00` resets `$7F:D0BF` before its slot ends (5 checks). The proof does not include the enclosing field-trigger routine or authored retail script bytes, so real-map reachability remains unknown.

## Current continuation — 2027-01-01

Call-context join: mapped field region-probe control reaches `$83:B66E` after loading actor tile X/Y from `$06BA/$06E2` into DP `$8F/$91`, then calls `$83:B747`. This establishes the stair/slope latch's role in the actor/region probe sequence, though not timing after any authored `$85` script. Updated the Event-VM report with both USA-listing and C-continuation ordering.

## Current continuation — 2027-01-01

The `$7F:D0BF` direct-reader gap is corrected: actual `$83:B66E` (`Lufia2FieldStairRects`) reads and updates the stair/slope rectangle state. The new eight-case `field_stair_rect_state_test.c` passes against that routine. The latest full strict-warning aggregate passes 248 direct C harnesses + 8 dedicated runners + 1 codec smoke (257 C programs). This supersedes the earlier macro-name-only “no reader” note.

## Current continuation — 2027-01-01

Correction and follow-up: USA listing inspection found actual `$7F:D0BF` reads in the `$83:B66E` stair/slope rectangle routine; its C reconstruction uses the numeric address, so the prior macro-name-only source search missed it. The state byte stores the active rectangle ID in bits 0–6 and an endpoint phase latch in bit 7. New eight-case `field_stair_rect_state_test.c` passes against the actual routine and checks ID reset, endpoint alternation, destination/facing publication, nonmatch, and stair gate. `$85/$AB` `$FF` writes are confirmed latch resets. Authored reachability and record data remain open.

## Current continuation — 2027-01-01

Cross-system dataflow narrows the `$85` WRAM fields: `$05BD/$05BE` are used as session/actor tile X/Y staging and are saved/restored; `$05BF` reaches actor facing and `$066A`, while session and vehicle paths also produce it. `$7F:D0BF` is a distinct stair/slope rectangle state byte read by `$83:B66E`; its low seven bits track rectangle ID, and bit 7 is an endpoint phase latch. `$85/$AB` `$FF` stores reset that latch. Authored `$85` scripts and legal facing values remain open.

## Current continuation — 2027-01-01

The event slot-variable resolver follow-up is recorded in `tools/event_variable_exhaustive_test.c`: actual `$80:E9BC` passes 10,240 synthetic cases across selectors `$FB..$FF`, eight slot IDs, and all 256 slot bytes. The updated full strict-warning aggregate passes 245 direct C harnesses + 8 dedicated runners + 1 codec smoke (254 programs). The Python suite remains at 48 passing tests. `$85` has four combined slot-selector fixtures; authored scripts and exact-ROM/runtime validation remain open.

## Current continuation — 2027-01-01

Added `tools/event_variable_exhaustive_test.c` for actual `$80:E9BC`. It covers selectors `$FB..$FF` × eight event slots × all 256 loaded-byte values (10,240 cases), including the `$FF`/slot-X overlap, `$C0..$DF` reduction to `$00..$1F`, preservation of other bytes, and CPU return-state checks. Focused strict C11 build/run passes. This exhausts the slot-variable helper in isolation; the four composed `$85` VM fixtures and authored event operands remain separate limits.

## Current continuation — 2027-01-01

Full validation refresh after the opcode-inventory regression addition: Python unittest discovery passes 48 tests, including the generated-manifest/listing crosswalk; the complete strict-warning aggregate passes 244 direct C harnesses + 8 dedicated runners + 1 codec smoke (253 C programs). No new ROM or gameplay runtime evidence is added.

## Current continuation — 2027-01-01

Reconciled the battle-effect dispatch inventory with the native CFG inventory. The nine table targets whose checked-in listing begins with BRK are exactly the nine unmatched LLE-only manifest entry addresses; the remaining tenth unjoined effect target `$81:A1CA` is a `$80 $FE` self-branch. Both reports now cross-reference this address-set match. Battle opcode inventory and its three regression tests pass. This is listing/manifest evidence only: exact ROM bytes, authored opcode use, and reachability are not established.

## Current continuation — 2027-01-01

Closed the reset integration gap with `tools/console_reset_production_test.c`: seven checks call actual `ResetConsole`, the production snapshot loader, and production SNES serializers using synthetic snapshot/core/SRAM fixtures. Success restores CPU/APU/DMA/PPU/cart/RAM and preserves SRAM. A deliberately truncated PPU chunk verifies earlier chunks can be applied, later chunks and post-load work are skipped, and SRAM remains preserved. Added the runner to `run_synthetic_c_harnesses.py`; the full strict-warning aggregate passes 244 direct harnesses + 8 dedicated runners + 1 resource-codec smoke (253 programs). No real snapshot, mounted ROM, desktop Ctrl+R, or gameplay runtime was exercised.

## Current continuation — 2027-01-01

The pinned `recomp-ui` launcher settings integration test was run separately: the supplied CMake target compiled but its link omitted host camera callbacks; manually linking the test objects with temporary no-op camera callbacks and configured SDL3 passed `launcher settings persistence: PASS`. It covers persisted settings across Quit/Play/Relaunch/reopen using a scripted backend, not camera or real-window behavior. The limitation and manual-run boundary are recorded in the host-settings report.

## Current continuation — 2027-01-01

Connected the conditional-object event service test through actual action/region header loaders/searches, condition selection/resolution, and the `$80:D0BA` updater. Its six ordinary/extended condition fixtures use synthetic header/event/tile records, verify loaded object/region IDs and position, preserve the selected coordinate/size pair, and require actual attribute writes before returning through `$80:CC35`. Focused strict C11 test and full aggregate pass: 6 focused cases; 244 direct C harnesses + 8 dedicated runners + 1 smoke program (253 total). Authored records and render parity remain unverified.

## Current continuation — 2027-01-01

The event object-region updater now has a third strict C fixture with a real overlapping active pending slot. Synthetic header-list and pending-tile data drive the actual `$80:D0BA` caller through mark, remove, tile/attribute updates, restore and pending placement; the test reaches `$80:D111` and verifies the slot mark bit `$01` is cleared. The focused test passes 3 cases, and the aggregate passes 244 direct C harnesses + 7 dedicated runners + 1 resource-codec smoke (252 programs). This remains synthetic source-path evidence; no retail ROM data or rendered parity is established.

## Current continuation — 2027-01-01

Validation refresh: `cmake --build build/audit-linux-runtime-gl --parallel 3` completed from the existing runtime-GL configuration, producing `Lufia2Recomp` as an x86-64 ELF; `ldd` reported no missing libraries. Python discovery passed all 47 `test_*.py` tests. The previously recorded aggregate synthetic C run passed 244 direct harnesses, 7 dedicated runners, and 1 resource-codec smoke program. These checks validate the current source/build paths, not playthrough parity or ROM-backed behavior; CTest still registers no tests.

## Current continuation — 2027-01-01

Map-flag reset address correction and D-path follow-up: `$83:B5AD` is `Lufia2FieldSelectSceneRecordBase`, not the event reset. The true map-event reset is `$83:B581`, called by `Lufia2FieldInstallMap` at `$83:B572`. A8/X16 are established at the reset call. Its three reconstructed call sites (`$83:AD5A`, `$83:B406`, `$83:8551`) are reached from session/transition roots whose bridges require D=0. The mapped C installer/resource/decompress/section path has no TCD or direct-page assignment, so each modeled reset writes zero. A repo-wide inventory found the only `Lufia2CpuState.direct_page` write in the reconstructed library is boot initialization to zero; adapter transfers preserve its value. Thus every fully mapped C execution path preserves D. Session roots `$83:ACB7`, `$83:AD23`, and `$83:ACEF` require D=0 at mapped entry; on the world-map route, `$86:919E` also requires D=0 at entry. Its 19 literal frame/session child calls reach 18 bound, verified targets; the `$86:92DF` alternate-scene branch has 51 calls/26 bound, verified targets. All 44 unique direct child targets declare M1X0 entry metadata. `$86:9E4F` has dynamic exit metadata because nested `SceneChild` calls check the M1X0 contract and yield to native execution on a mismatch; the expanded region-apply harness confirms that handoff with an injected bad-width child return. `EnterWorldMap` next calls verified `$83:B062` and then performs the low-flag TDC stores; the fully mapped route preserves D=0 through that point. None of those target bridges requires nonzero D. `$86:974F`'s mapped wait body and fast path preserve D=0. `tools/world_map_child_binding_audit.py` reproduces bindings, M/X metadata, and D-write counts. Runtime execution across any native/interpreter fallback remains unverified.

## Current continuation — 2027-01-01

Field party-slot capacity clarification: reconciled the roster report with the actual text add/remove path and actor rebuild. The fifth scene-party ID byte is not a fixed terminator: add scans/fills slots 0–4, full-list add overwrites slot 0, and the actor rebuild scans all five positions for nonnegative IDs. This is source support for five field actor entries versus four menu/battle entries, not proof that normal authored scenes populate five. Existing integration and actor-rebuild fixtures cover these source boundaries; the roster report now states this without the conflicting terminator claim.

## Current continuation — 2027-01-01

Capsule reward-loop integration: added `battle_capsule_reward_loop_test.c` around actual `Lufia2BattleResults`. Four fixtures cover active reward, the 9,999,999 clamp, inactive `$0A7F=$FF`, and downed status. Controlled `$82:CD83` child returns validate repeated parent-loop sequencing (two carry-clear presentations, then carry-set exit), one post-loop learn attempt, and one remainder line. Focused test and complete aggregate pass; aggregate is 239 direct + 7 dedicated + 1 resource smoke (247 total). Child threshold/stat internals and retail data remain outside this integration fixture.

## Current continuation — 2027-01-01

Capsule post-battle award trace: documented the source sequence from the `$0A7F`/downed gates through 24-bit reward addition and cap, repeated `$82:CD83` level-up plus stat messages, one post-loop `$82:CD1F` learn attempt, and the remaining-experience display. The subsequently added `battle_capsule_reward_loop_test.c` now covers the actual `Lufia2BattleResults` parent, while keeping the `$82:CD83` threshold/stat child controlled; the real threshold and level-up routines remain covered separately.

## Current continuation — 2027-01-01

Capsule experience threshold boundary follow-up: expanded `capsule_experience_threshold_test.c` from fixture factors `$00/$FE` to `$00,$01,$7F,$FE,$FF`. The `$FF` case checks the source’s 8-bit `factor+1` wrap before the hardware-multiplier path. Focused strict-warning run passes 600 assertions (80 threshold, 50 range, four level-up cases). Updated coverage, README, and Capsule report; all ROM table values and retail threshold parity remain unknown.

## Current continuation — 2027-01-01

Capsule FeedItem width invariant: the threshold scan at `$82:C6E0` inherits X width. The native listing metadata marks the mapped entry callers M1X0, and both recovered C call paths enforce 16-bit X at entry and child return (`MenuActionReady`/`MenuActionChild`; `MenuScreenChild` through `CapsuleSelectionChild`). Updated the Capsule report and fixture description to distinguish this source-confirmed invariant from still-missing authored threshold bytes, termination maximum, and runtime validation. No code or tests changed.

## Current continuation — 2027-01-01

Dialogue/scene-record reader follow-up: extended the actual `Lufia2SceneScriptFindRecord` synthetic harness with an operand wrap from `$87:FFFF` to `$88:8000`. The matching key at the last byte of bank `$87` points to a two-byte offset in the next bank; the lookup returns `$8040`, restores caller PB/DB/stack, and retains the original scene bank after its temporary cross-bank read. Focused strict-warning run passes 4 cases total. This checks the source reader's boundary contract only; authored records crossing that boundary remain unknown.

## Current continuation — 2027-01-01

Enemy turn scheduling follow-up: the actual `Lufia2BattleQueueEnemyTurns` collector now has 12 grouped synthetic checks. With three of six slots masked by `$2C`, it queues actors `$81/$84/$90` at equal priority; with base priorities 20/40/60 and zero RNG bytes, it stores 19/39/59 and queues `$90/$84/$81` in descending order. Both runs check the terminator, 18 draws, and caller-state restoration. The focused strict-warning build/run passes; the current full aggregate passes 239 direct harnesses, 7 dedicated runners, and one resource-codec smoke program (247 total). This verifies scheduling only; it does not identify enemy action choice or AI policy.

## Current continuation — 2027-01-01

Ancient Cave grid follow-up: the actual `$83:9B27` occupied-cell scan passes all 257 possible counts (0–256) and confirms 8-bit wrap from 256 to `$00`. The `$83:9D39` room-link append helper passes 14 checks across byte/page cursor boundaries, confirming the write, 16-bit cursor advance, and Y preservation. The `$83:9B62` traversal passes three source-execution fixtures for up/down cross-room adjacency, same-room horizontal adjacency, visited-bit writes, and queued link indices. `$83:9B18` passes all 256 input-byte values across the grid and clears bits 6/7 while retaining the six-bit room ID. The room-rectangle fill helper still passes all 748 valid rectangles. The `$83:9BDD` merge helper now passes connected-two-cell and missing-ID fixtures, including global mark cleanup and visited count. The `$83:99D3` placement probe now passes 65,540 source-level cases; its size-bit branch increments the size byte and compares that result with the candidate column without reloading the object column, an unresolved source behavior rather than an established intended rule. The `$83:9A1C` object-adder test passes 65,557 cases: all 20 insertion indexes, the capacity-20 no-op, and every floor-byte/RNG-byte pair with 8-bit selector wrap under controlled tables. `$83:9A6B` passes seven actual-source checks for center, left, +2 column, up, +2 row, plus-one exclusion, and empty-list cases. `$83:9ABC` passes 65,542 checks: six composed accept/reject cases plus all 65,536 pairs of RNG input bytes, verifying the complete synthetic coordinate-output domain along with object/stair/nearby-chest collisions and the full-list gate. The actual private room placer passes 514 checks across all grid cells in two deterministic synthetic RNG traces: all-zero input reaches the eight-count exit after filling seven rectangles, while all-`$FF` input fills two 4x4 rooms and stops at row 19. The upper tile replacement helper passes all 65,536 A values while permuting all 16-bit Y offsets and preserving upper tile attribute bits, X/Y, and stack. The actual Cave block draw path passes ten checks across a synthetic 2×2 two-layer descriptor, zero skips, row strides, and X/Y/stack return. The strict-warning aggregate passes 237 direct harnesses, 7 dedicated runners, and one resource-codec smoke program (245 total); the configured `Lufia2Recomp` target builds and `git diff --check` passes. `$83:9D23` passes 245 cases for reverse order, marked exclusion, row-$F boundary, and miss. `$83:9D11` passes four composed random-rank/finder fixtures, including a residual-rank retry and an empty eligible set.

## Current continuation — 2027-01-01

Field push follow-up: actual `$80:DCDA` and `$83:C079` now pass 32 occupied-destination cases, one for every secondary actor slot. The configured port build passes; these map bytes are synthetic and no retail runtime parity is established.

Pending-record search follow-up: the actual pending-object finder is covered at all 48 slot positions, with first-match ordering for duplicate coordinates and a complete miss returning X=48/carry set. Focused run: 50 cases. The refreshed strict-warning aggregate passes 210 direct harnesses, 7 dedicated runners, and one resource-codec smoke program (218 total).

Pending-state composition: actual `Lufia2FieldPendingObjectState` now composes the finder with the pending-record-to-map-state lookup. A focused 49-case fixture checks all 48 slot-to-record joins and the missing coordinate. The refreshed full run passes 211 direct harnesses, 7 dedicated runners and one resource-codec smoke program (219 total); the configured port build also passes.

Actor claim coverage: the actual field claim routine passes 40 controlled cases with each actor slot selected as the first eligible target, and checks reservation sentinel, claim ID, actor-state/flags, tile position, return PC and stack/bank state. The successful object-push fixture below composes this allocator with the shared push's script and map-update continuation.

Accepted push path: actual `$80:DCDA` now runs through actor claim, actor/tile updates, destination occupancy marking and normal return `$80:DD85` for all four cardinal direction values under the source's map-attribute `$80` early-allow case. The focused fixture confirms origin `(4,5)`, each expected target coordinate, and destination map-attribute bit `$08`; all map state is synthetic.

Pending initializer reset: the actual map pending-object initializer clears all 48 pending X/Y/flag bytes and all 192 pending-tile bytes with an empty record list; the pending-record-ID array is left untouched by this routine. Its coordinate clear relies on 16-bit accumulator width left by the previous clear routine, which the 241-check harness verifies. That is a source/dataflow fact, not proof about later child-side clears or retail map transitions.

Pending list composition: the actual initializer accepts synthetic in-range records at slots 2, 47 and 23, covering both high-nibble gate set (`$21/$2E`) and clear (index low byte `$22`) probe paths. Slot ID 48 is not rejected and writes beyond all four 48-entry arrays, aliasing pending Y[0], pending object-record[0], record+48 and `WRAM_FIELD_OBJECT_SPRITE_ALLOCATION[0]`. A separate actual-parent sweep passes all 255 non-sentinel slot IDs `0..$FE`, confirming each byte ID is accepted and used as a linear 16-bit indexed offset under controlled children. Authored map IDs remain unknown. The actual map-header loader, RAM block move and map-event initializer now pass an integrated synthetic test showing source-header `$28` copied to `$F028` when length is `$40`. The full strict-warning aggregate now passes **217 direct harnesses + 7 dedicated runners + 1 resource-codec smoke program (225 total)**; the configured port build succeeds.

Pending-list offset provenance: `$7E:F028` lies in the map-header block copied from source pointer to `$7E:F000` by `$83:057D`; the copy length is first header word + 1, so the field is copied when the first word is at least `$28`. The pinned USA program listing has one direct HeaderLoad→MapInstall call pair and no literal direct store to `$7E:F028`; generic intervening operations/children still may write it. Concrete header lengths/values and runtime lifetime remain unknown without ROM data.

Synthetic header-to-pending integration: actual `Lufia2FieldLoadMapHeader`, `$83:057D` block move, map-event initialization, pending initialization and `$83:FB51` map-cell probe run together. A 96-byte synthetic header copies `$0050` from source offset `$28` to `$F028`; its pending list at `$F050` contains slot 2 and `(4,5)`, and the layer/metatile probe returns key `$21`. Pending slot 2 receives X/Y=`4/5`, flag `$80`, key `$21`. A three-case header-length edge test confirms `$27` excludes F028, `$28` copies its low byte, and `$29` includes its high byte. The Ancient Cave room-rectangle fill helper also passes all 748 in-domain rectangles against every grid cell, preserving an occupied cell and the outside area. Authored header/list data and generated floors remain unknown. The aggregate now passes **219 direct harnesses + 7 dedicated runners + 1 resource-codec smoke program (227 total)**; the configured port build succeeds.

Latest carry-forward: `capsule_special_food_transition_test.c` covers actual `$82:CC58` transitions across all seven Capsule IDs (21 synthetic cases). `capsule_food_animation_pipeline_test.c` composes actual `$82:CB10/$82:CB8C/$82:CBAF/$82:C492` for 55 amount/meter combinations. `capsule_feed_item_tier_gate_test.c` runs actual `$82:FBEE` selected-slot reads, `$81:F1C5` item-record loading, and `$82:FAD0` inventory subtraction, verifying synthetic pointer/name/record data, occupied-slot ID handoff, the empty-slot carry return, and quantity 2→1 at selected packed slot offset 6, alongside ten tier/threshold cases through `$FFFF`. The three known native entries to `$82:C683` have M1X0; a failed threshold scan wraps after 32,768 word positions. The local USA/Japan listing files do not contain the `$8E:E466` threshold payload. Current strict-warning aggregate passes **215 direct harnesses + 7 dedicated runners + 1 resource-codec smoke program (223 total)**; Python discovery passes 47 tests and the configured `Lufia2Recomp` target builds successfully. The exact US ROM is still absent, so authored values and the retail threshold-list termination invariant remain unknown. See [Capsule feeding report](research/capsule-monster-data-growth-and-feeding.md) and [the current validation entry](WORK_LOG.md).
Host INI follow-up: the generic config roundtrip test passes, and the local parser fixture now has 37 checks across numeric narrowing/clamps, invalid-value retention, include/parent override order, missing-file defaults, graphics/audio/controller/rewind/netplay values, and Video/Emulation aliases. The fixture distinguishes fields reset on each `ParseConfigFile` call (including player sources) from unseeded fields that retain prior values. Per-key coverage is still not exhaustive; injected read/write failures remain open. See [host settings/reset report](research/host-settings-console-reset-persistence.md).
Snapshot failure follow-up: static tracing of the real runner decoder shows valid-header truncation is non-transactional: complete earlier serializer chunks can load before `MemorySli` latches failure; later chunks and the Lufia extra-state callback are skipped, and no post-load callback/generation increment or rollback occurs. `ResetConsole` then restores SRAM but leaves that potentially mixed core state. This boundary is source-confirmed; the existing caller test still stubs the decoder, so no truncation offset was runtime-injected.
Lufia snapshot extension follow-up: `kLufia2GameInfo.minimum_state_version` is 9 even though the generic runner accepts v6–v9; v6–v8 therefore do not enter this Lufia host's core or extension load path. Mapped the v9 extension order and variable-size records in the reset report: runner execution residue, MSU, native SPC queue/header, APU frame clock, PPU ports, movie mark, and optional achievements progress. The 57-check harness calls actual Lufia save/load/apply/reset callbacks and actual runner residue, MSU, native-SPC, APU-clock, PPU-port, and movie-mark serializers; achievements remain synthetic. Runner coverage checks the RBRS v6 size/magic/version header, invalid-header rejection, CPU register restoration and preservation of the host RAM pointer. APU clock tests staged application and rejects invalid version/reserved/extended fields; a snapshot without an APU clock record still loads and applies the following PPU record, disables extended timing, and retains current clock values. Native SPC coverage includes a one-entry due-time roundtrip and rejects step counts over 6 and queue counts over 8192 before reading queue payload. The reset callback's observable post-apply resume-PC/raster invalidation is tested; private counters and full `RtlReset` integration remain open.
Production snapshot layout follow-up: expanded the integration to 59 checks across accepted versions 6–9. The actual runner decoder with production CPU/APU/DMA/PPU/cart/joypad serializers round-trips synthetic core state; v7 adds seven bytes, v8 adds the joypad state blob, and v9 adds no bytes when SuperFX is absent. Synthetic legacy v6/v7 snapshots now exercise 216-byte DMA and 40-byte SNES-tail compatibility; the synthetic raw multiply/divide byte mapping passes, while its historical meaning remains unverified. A snapshot cut at the PPU header confirms preceding CPU/APU/DMA mutation, unchanged PPU/cart/RAM, and skipped post-load reconciliation. The Lufia extension is not installed in this fixture; real snapshots and desktop Ctrl+R remain untested.

World-map encounter gate `$86:9C71` passes 65,791 synthetic rejects across disabled-byte/map-mode pairs and all nonzero lock values, confirming no RNG/selection child and previous-step copy. Another 65,280 current/previous count pairs verify the six-step minimum, equality gate and saturated random bound when RNG returns 0. All 256 current-count bytes also pass the previous-`$FF` bypass into a locked special branch with no RNG/selection child. A 1,536-case unlocked special-selector harness checks every party-level byte and scaled RNG value 0–5, synthetic `$86:9DC7` group lookup, kind 3 and selected index staging before encounter handoff. Another 65,536 tile-coordinate pairs verify `((tileY & $FC) << 4) + (tileX >> 2)`, the observed `$7F:E000` read, and zero-weight return before RNG. A weighted-choice harness composes the actual scaled-word and 16×16 multiply helpers with synthetic multiplier-register behavior; 18 selected boundaries plus all 65,536 raw RNG words at each of six totals (1, 255, 510, 765, 1020, 1275; 393,216 cases total) pass, covering sparse/cumulative boundaries and confirming zero cumulative weight decrements to `$FFFF` before comparison, while whether authored rows contain zero prefixes is unknown. Region guard `$86:9E4F` has exhaustive synthetic coverage of all 65,536 pending/state byte pairs. A new object-index harness checks both `$86:E709` and `$86:E6F3` for all 256 byte IDs against `$1469 + ID * $1D`, including X/DP output placement and CPU return state. The focused checks and full strict-warning C aggregate pass (204 direct harnesses, 3 dedicated runners, 1 resource-codec smoke; 208 programs). Vehicle scene-input alignment `$86:96BC` passes all 65,536 position-byte pairs, checking both low-nibble center conditions and the child boundary. `$86:9758` maybe-input dispatch passes all 256 map-mode bytes, confirming bit-7 suppression of the input child. The public `$86:9766` input path covers every DP `$47` byte against a synthetic direction table, validating low-nibble selection and dispatch boundary. View-input flow passes all 65,536 DP `$46`/tile-class byte pairs through synthetic region and class responses, covering `$86:9EDD`, `$86:9A71`, classes `$40/$30`, and scene/song child order. Target state 1 also passes all 65,536 DP `$46/$47` pairs with synthetic class `$30`, covering the `$20/$80` class-query gate and direction selection. Authored meanings remain unconfirmed. Vehicle activation `$86:A1C5` passes 256 synthetic selector cases, confirming the byte-indexed `$86:A410` read and activation writes. Restore `$86:A1EC` now passes 65,536 word cases, covering all 16-bit X/Y values and byte-valued player/pose/animation inputs. Authored table values and valid vehicle-kind meanings remain unknown. These are source-level synthetic checks only. No exact hash-matching US ROM is mounted, so authored region/object data and retail runtime reachability remain unverified.

## Latest reference audit

The map-logic `$A9/$AA` call-frame boundary has an actual-handler synthetic test: 13 nested calls place the candidate 13th frame at offset `$78`, where its condition bytes overwrite the first two call-depth bytes. A configured `$E0` condition-operand value yields an unmatched `$00` tag; return scans to offset `$82`, clears `$D4E8` beyond the `$80` clear span, and resumes at synthetic cursor `$8000`. The local value resolver passes raw literals `$E0–$FA` unchanged; 27 focused cases pass. The saved high byte is `$D19B`, the last condition/value operand, so authored value and nesting remain unknown. A map-init/start test confirms the frame clear leaves depth bytes intact and event-thread start resets its selected depth from D (zero in the fixture). The `$BE` camera-handler test confirms modulo-256 arithmetic and flags the external “signed offset” wording as a semantic discrepancy. Battle VM `$12` now has seven long-divide cases; tested nonzero pairs match a quotient capped at `$FF`, and zero-divisor behavior is `$FF` in the local helper. The `$14` stat-write test now exercises sparse mask `$2D` across all six slots, updating slots 0, 2, 3, and 5 while preserving the other two and all adjacent words. `$1D` action-work clearing now has a zero-D VM route and a nonzero-D direct-helper route, confirming the source D-register fill without changing the VM's direct-page context. The focused Battle VM total is 764 scenarios. The latest full C aggregate passes 189 direct harnesses, three dedicated runners, and one resource-codec smoke program (193 programs total), including a 19-check `$81:F0A2` inventory-add boundary harness, an exhaustive 16,777,217-check world-map motion-state harness, five world-map motion-record loader cases, 2,048 tile-class lookup cases and 5,376 move-gate cases. The two event-transition miss routes show that the local handler continues into `$83:B76E` using terminator payload bytes; authored values are unavailable.

Correction from external disassembly comparison: the `$80:E5A4` table modeled locally under `EventScriptOpcode` is identified by `verdite-project/lufia-2-disasm` as the map-logic `LogicCommandTable`; its command IDs resolve across all 191 `$00..$BE` slots, including the prior 17 comment gaps. Seven IDs have strong semantic matches to local handlers; the other ten placement/copy commands now have individual symbolic-name and operand matches to local targets (previously grouped only by handler family). The thread-state layout at `$7F:D134/$D14C/$D15C/$D18C` also matches the external eight-thread model, and two focused timer harnesses pass 2,078 combined checks. A call-site audit qualifies the external “once per frame” summary: normal field trigger checks call the timer routine, and the pending-event continuation can call it again after starting an event; map-load, menu-return, and transition paths also call it directly. The continuation harness confirms child order but not rendered-frame cadence. Exact table pointer words and per-map runtime reachability remain unverified because the exact ROM is absent. Details: [command ID reconciliation](research/external-map-logic-reference.md), [semantic crosswalk](research/map-logic-command-handler-crosswalk.md), and [thread scheduler comparison](research/map-logic-thread-scheduler-crosscheck.md).

The wider map-logic WRAM layout now joins flags/variables, per-thread cursor/answer/locals, point/area arrays, and base/bank fields by address. Reset code uses TDC as its fill value; the first 32 flags are untouched by the per-map reset helper, while the world-map setup later TDC-writes those bytes too. Whether these values are zero depends on caller D state and remains unproved in the full session path. The new reset harness sets D=0 and passes six checks for that bounded helper behavior. Local names at `$7F:D100` and `$D114` remain legacy labels for map-logic flags/variables, distinct from narrative flags. The local 13th 10-byte call frame overlaps call-depth storage at `$7F:D4E6–D4E7`, matching the external warning; `WRAM_FIELD_EVENT_CALL_RECORDS_COUNT=32` is only used as a four-byte clear-unit count, not 32 frames. Authored use of the overlap remains unknown. See [WRAM reconciliation](research/map-logic-wram-state-crosscheck.md) and [flag lifetime/reset trace](research/map-logic-flag-lifetime.md).

The local `$A9/$AA` call/return path now has an integration harness over the real VM dispatcher and handlers. Seven synthetic checks cover argument resolution (`$FC..$FE`), call-frame save/restore, cursor/bank resume, condition and depth restoration, and CPU stack return. This establishes a local source path only; authored ROM reachability and retail parity remain unverified. See [call/return cross-check](research/map-logic-call-return-crosscheck.md).

## Latest bounded work

Current host-build recheck: the configured Release tree `build/audit-linux-clean-gl` rebuilt and linked `Lufia2Recomp` successfully. The resulting x86-64 ELF has no unresolved shared-library dependencies; it loads the local SDL3 build and system GL/GLX runtime libraries. CTest reports zero registered tests; validation therefore relies on the explicit synthetic harnesses. This proves host buildability, not ROM-backed gameplay or parity. The exact US ROM remains absent from this workspace. Exact commands and limitations are recorded in [SOURCE_BASIS.md](SOURCE_BASIS.md).

Focused host-reset verification: `python3 projects/lufia2/tools/run_console_reset_test.py` passes eight checks against actual `ResetConsole` with test-local snapshot and allocation stubs. A 19-check decoder harness exercises actual `RtlLoadSnapshotFromMemory`/`MemorySli` with synthetic chunks; a separate 59-check integration runs production SNES serializers for versions 6–9, including synthetic legacy v6/v7 layouts, and confirms complete round-trip plus partial mutation at PPU truncation. A separate 19-check harness calls the actual Lufia save/load/apply callbacks with synthetic service modules. Real extension data and live Ctrl+R remain untested. `run_lufia_ini_reader_harness.py` passes 70 checks against the actual local INI readers/default creators. The INI writer harness passes seven checks, including injected output-open and buffered ENOSPC write/close failures; the void helper returns without reporting these errors. The standalone SPC boot-step harness passes twelve strict-warning checks through actual `$FFC0` boot-loader code. Host/SPC boot and sample upload integrations exercise the actual host sender and SPC receiver over synthetic ports. Port polling advances one modeled SPC instruction per host read; original sound bytes and timing remain open. The latest strict-warning aggregate passes **207 direct C harnesses + 7 dedicated runners + 1 resource-codec smoke program (215 programs total)**; full Python `test_*.py` discovery passes **47 tests**, including two regression tests for the Arek/Daos raw asset scanner. Capsule combat checks cover four `$FF/$72` effect-runner cases across target counts zero/two, plus `$72` presentation branches for the special-encounter `$FF` marker and zero special-result bytes; the zero-result route's result counter is checked at 0, `$FFFE`, and `$FFFF`. Separate synthetic harnesses confirm the ordinary field encounter loader clears the context-owned `$11DD` byte and special setup writes `$FF`; the `$72` presentation test now uses that `$FF` marker. These are source/synthetic checks, not ROM-runtime comparisons. Source-confirmed roster capacities are four active menu/battle party slots, seven stored member records, five scene-party positions, 40 field actor slots, and a separate battle Capsule slot plus six enemy pointers; authored per-scene occupancy and NPC identities remain unknown. No verified ROM matching the embedded L2RD checksum is available; the build-generated code listing image fails that reference hash.

- Audio command source census: eleven world-map wrapper call sites stage eight fixed bytes (`$2B,$2C,$53,$6B,$73,$74,$81,$8E`). Text immediate sound passes a one-byte text operand; battle-effect sound reads a byte from the DP `$C3` stream pointer and advances it on return; field event sound uses the immediate/shared wrapper route. Authored IDs and audible mapping remain unknown without ROM-backed data.
- SPC startup: `spc_startup_handshake_test.c` executes the queued native driver startup with synthetic image/timer state, checks `$AB/$CD` signature, `$67/$89` host reply, `$CD/$EF` startup acknowledgement, and idle return (six checks). It does not execute host boot-block upload or prove original SPC timing.
- SPC sample upload join: `Lufia2UploadSoundResourceSlot` sends `$14`, then an 8-byte header and paired payload; the SPC source decodes the header into sample length/loop, instrument bytes, directory allocation and a transfer cursor, then receives data until `$2143=$FF`. The host/SPC handshake and cursor order are source-mapped. `spc_sample_upload_receiver_test.c` passes 11 strict-warning synthetic receiver checks for header decode, instrument/directory writes, paired payload, and completion; it bypasses the separate startup handshake and does not use the actual host sender. `sound_sample_upload_end_to_end_test.c` also runs the actual host `$14` resource-slot sender against the actual SPC receiver on a synthetic port bus, verifying sample header, payload, instrument/directory state, acknowledgements, and host stack restoration; startup is isolated and the data are synthetic. Exact bank-$98 resources, sample contents, and audio output remain unavailable.
- Sound command threshold: `sound_command_threshold_test.c` now exhausts all 256 input bytes. `$00..$8E` are accepted (143 checks) and `$8F..$FF` rejected (113 checks), with command/mode port writes, child-call gating, accumulator, and stack checked. This remains synthetic host-side coverage; SPC timing and audible output are not tested.
- Sample cache helper: `music_sample_cache_test.c` passes 9,351 checks. It sweeps every clear-start slot, verifies cleared/preserved bytes, and checks every sample byte at every search-start slot against a descending reference scan, including duplicate and `$FF` sentinel behavior. The authored sample list and audio output remain unvalidated.
- Sample-list boundary: `music_sample_list_bounds_test.c` executes the source `MusicLoadSamples` routine for a full 32-entry high-bit list and an immediate `$FF` sentinel. Both pass; an instrumented bus observes no read at list index 32. The lookup table is synthetic and set to an immediate terminator, so lookup hits and authored values remain open.
- Field scene slot loop: `field_party_scene_slots_test.c` executes the actual actor-rebuild routine for a full five-ID list and for a list with `$FF` holes. It confirms all five slots can initialize and free slots are skipped, using controlled child-service stubs. Authored scene occupancy and presentation remain open.
- Text party command: source tracing separates the four-slot menu helper from the five-slot field actor-ID array. The parent ignores menu add/remove carry/status before updating the scene list; duplicate-add and missing-remove return without rebuild, full five-slot add overwrites slot 0, and a rebuild unwind occurs after mutation. Authored reachability and cross-list consistency remain open; see the roster report.
- Text party early-return harness: `text_party_command_early_return_test.c` runs the actual public add/remove command handlers for a duplicate add and a missing remove. Both pass and preserve scene/menu IDs, count, stack, program bank and operand cursor. This does not cover successful mutation, actor rebuild, or authored operands.
- Text party integration harness: `text_party_command_membership_integration_test.c` runs add/remove through actual handlers, operand reader, menu operations, pointer refresh, and scene-list changes. It also confirms the source mismatch cases: a rejected fifth menu member still enters a free scene slot, and a full five-ID scene list overwrites slot 0. Only render-heavy rebuild is stubbed; authored reachability and visual actor rebuild remain open.

- Field actor capacity follow-up: `field_actor_capacity_alias_test.c` now sweeps destination indices 0–63 through actual normal and reserved actor-restore helpers. The strict C11 warnings-as-errors build/run passes 651 checks, covering the valid array range and all helper alias destinations through the 63-entry source scan. It does not run the complete descriptor scanner or prove authored scenes exceed 40 actors.
- Full actor descriptor scan: `session_actor_descriptor_scan_test.c` invokes the actual static installer in no-match and matching synthetic cases. It confirms the descending sequence 62..0 and the separate descriptor-63 no-match route, then installs 41 matching descriptors and observes destination-40 writes alias actor-ID slot 0 and actor-state slot 0. Authored map reachability remains unknown.
- Map-resource index correction: `Lufia2FieldLoadMapResources` returns primary resource `map_id + $3F`; the doubled `$22` value is the separate section-flags offset, while A retains the original map ID. A new C harness executes the actual routine and observes both values across five boundary IDs (15 checks); the source-faithful Python extractor also covers those IDs. The full archive Python suite passes 42 tests. Shrine-resource IDs `$126..$12A` therefore yield candidate map IDs `$E7..$EB`, not `$4D/$4E`; L2RD lacks corresponding keys `$E6..$EA`, without implying original-map absence.
- Poker ordering: `poker_rank_hand_order_test.c` executes the actual rank-order pass across three synthetic cases (36 checks), confirms descending rank/value selection and shows that equal-rank entries can reverse relative order when a later stronger hand is swapped forward. Child prepare/classify calls are stubbed at the service boundary; authored cards and runtime parity remain open.
- Battle selector cap: the actual VM harness now forces the `$32` selector retry loops `$BBCD` and `$BC73` through their 4,096-attempt cap using synthetic zero masks/random data. It observes the distinct `$85:BBDC/$85:BC80` handoffs, cursor `$8002`, next random index 26, and suspended stack `$1FE8`. This verifies loop-cap behavior only; authored reachability and retail RNG state remain unknown.
- Poker hand classification: new `poker_hand_classification_test.c` executes actual `Lufia2PokerClassifyHand` for 11 synthetic states (22 result checks): row-dependent rank-1 weights, rank codes 2/3/4/8, the value-14 adjustment, zero-rank and inactive-seat bypasses, and the visible-count-5 complete marker. Internal codes remain unlabeled; partial visibility, card encoding, and authored hand distributions remain open.

- Battle turn queue follow-up: the strict-warning queue harness passes 26 checks, including a synthetic twelfth insertion that walks all 65,536 Y values and writes into bank `$86`; the menu-party capacity harness passes 27; the special-scenario harness passes 20 including both two-member scenario counts. Source pointer arrays declare 4 party + 1 capsule + 6 enemy records; mapped builders visit each slot once, with party setup bounded by the four-slot menu cap or a two-member scripted scenario. The 12-entry queue therefore holds 11 mapped actor insertions plus its terminator. The malformed boundary is now source-executed, but retail reachability and original-ROM parity remain unknown.

- Item-record/Ancient Cave cross-check: `CaveCollectItems` directly scans 466 bank-$96 pointer entries and reads raw bytes/words at `+$00`, `+$01`, `+$05..+$06`, and `+$07..+$08`; these line up with decoded common-buffer offsets `+$0D`, `+$0E`, `+$12`, and `+$14`. The finite price test is strict (`price < 1000*(floor+1)`); floor `$3C+` uses `$FFFF`; use-word bit `$0001` selects list B. This is a source-only cross-reference, with authored rows and generated item lists unavailable. See `research/item-record-layout-and-loader.md` and `research/ancient-cave-generator-and-state.md`.

- World-map region search: `world_map_region_search_test.c` now passes 65,539 cases, including all 65,536 X/Y byte pairs against a synthetic half-open rectangle, checking found/terminator carry and cursor state. Authored bounds and overlap priority remain unknown. Full strict-warning aggregate passes 148 harnesses plus resource smoke (149 programs).
- Field numeric actor opcode `$85`: `tools/event_opcode_85_state_write_test.c` passes 691 actual-VM checks across current-slot, direct/global-value-indirected, and composed `$FC..$FF` slot-local point/actor position selectors. It checks every `$05BF` byte value and stair-reset state. The fixture explicitly seeds the `$00:A7` / `$7E:00A7` WRAM alias used for actor-slot selection. Authored uses and byte semantics remain unknown. Full strict-warning aggregate passes 148 harnesses plus resource smoke (149 programs).
- Source contract for `$85` slot-local selectors: `$80:E9ED` first resolves `$FC..$FF` through `$80:E9BC`, may then perform a `$A0..$BF` global lookup, and `$80:EA09` performs a second variable resolution before point/actor selection. The composed VM fixtures now cover the four selector encodings with synthetic values; authored uses remain unknown.
- Expanded `$85` actor-list test to all 192 synthetic IDs `$00..$BF`: direct encodings cover `$20..$9F` and `$C0..$DF`; IDs `$80..$9F` are reached through global-value lookup because operands `$A0..$BF` are value selectors. Focused test passes 687 cases; aggregate passes 147 harnesses plus resource smoke (148 programs).
- Added `event_value_position_slot_chain_test.c`: six actual-resolver checks confirm `$FC` local-to-point, `$FD` local/global indirection, `$FE` lookup at `$7F:D133`, and `$FF` slot-X alias to point selection. These separate entrypoint checks do not establish all composed `$85` VM paths. Full strict-warning aggregate passed: 148 harnesses plus resource smoke (149 programs).
- Fixed the `$85` test bus to model the SNES multiplier at `$4202/$4203` that computes the slot-variable table offset. Four composed VM cases now cover `$FC` local-to-point, `$FD` local-to-global-to-point, `$FE` global index `$1F`, and `$FF` slot-X alias-to-point. The focused `$85` suite passes 691 cases; full strict-warning aggregate passes 148 harnesses plus resource smoke (149 programs).
- Expanded the `$B6/$B7` leader occupancy handler harness from five representative cases to 1,285 checks: full initial-state-byte sweeps, full long-state-byte sweeps across the `>=2` threshold, and all sprite values around/through the inclusive `$71..$73` exception. The full strict-warning aggregate passes 148 harnesses plus resource smoke (149 programs).
- Field small-state opcodes: new actual-VM harness covers `$79`, `$AB`, `$B5`, and `$B8` across all 256 byte inputs each (1,024 cases), checking exact WRAM/DP effects, bit preservation, sentinels, and cursor/stack return. Synthetic state values do not identify gameplay semantics.
- Field flag setter opcodes: new `$86/$A2` actual-VM harness passes 2,048 cases over all 256 starting field-flag bytes and four reload-flag patterns. It verifies set-bit and unrelated-bit preservation through a modeled SNES WRAM mirror. This does not identify gameplay meaning or authored usage.
- Field slot-bit branches: new actual-VM harness covers `$19/$1E/$2B` for all four combinations of slot bits 0 and 7 (12 cases), including the two-word `$1E` target choice and fallthrough cursor. Synthetic path checks only; flag semantics and authored use remain unknown.
- Field event opcode `$14`: new actual-VM harness proves the set-script-flag branch takes its relative goto and skips cell evaluation, with three synthetic checks. Operand meanings, false-flag cell paths, and authored event data remain open.
- Field event VM budget edge: `tools/event_vm_budget_boundary_test.c` executes the actual interpreter across the exact 4,096-unit limit and a weighted overrun. Seventeen checks cover the 4,097th opcode fetch, pre-handler handoff to `$80:CC3F`, post-fetch Y, doubled X index, shared total across due slots and nested `$27` fork, and actual `$7B` scroll precharge from 4,033 to 4,097 before the following opcode is fetched but not handled. Focused strict-warning and full aggregate pass (325 direct + 13 dedicated + 1 resource smoke = 339 C programs). All scripts/layer bytes are synthetic; no authored event or ROM runtime is claimed.
- Host persistence follow-up: enumerated every Lufia-local startup read in `LoadVisualConfig` and the Lufia feature/VSync startup block, with its missing/invalid outcome and accepted overrides. This confirms the distinction between console Ctrl+R, absent-file recreation, and per-key startup fallbacks; generic host-parser per-key conversions and injected filesystem failures remain open. See the [host settings/reset report](research/host-settings-console-reset-persistence.md).
- Ancient Cave floor-entry prelude: actual `$83:9E31` now passes 620 cases: all 256 synthetic DP `$40` bytes at floor 99 and floor 1, plus floors 1–98 at DP `$40=$1F`. The test confirms `(counter & $1F)+1` main-RNG calls, index wrap/refill from index 54, floor-99 `$F1` destination, floor-1 session handoff, `(floor-1)/10` table-band selection with a modeled SNES divider, and optional music-child routing across ten synthetic bands. Ordinary generated-floor draws and authored inputs remain open. See [Ancient Cave report](research/ancient-cave-generator-and-state.md).

- Default initializer follow-up: fixed the unterminated synthetic member-source fixture and integrated actual `$81:EC56`, its `$81:F7BD` lookups, seven `$81:ED8E` member unpacks, and all three tail services (`$81:F1C5/$82:994E/$82:C261`) into both the save-restore pre-check and level-mismatch fallback. Four routes pass; the fallback fixture verifies three default party slots, four IDs/pointers, cleared equipment and reset experience. Service counters assert one execution per initializer call. Aggregate passes 141 C harnesses plus resource smoke (142 programs), and `ninja -C build/audit-linux-runtime-gl Lufia2Recomp` passes. Input tables/payloads are synthetic; no retail data or original-ROM parity is claimed. See [save/load flow report](research/save-load-erase-menu-flow.md).
- Ancient Cave RNG: chest-category thresholds partition all 256 category bytes into 82/45/30/5/58/36 outcomes. The chest-content draw count is `2N + 2C + 2D`: N remaining words, C common rolls, D duplicate spell rolls; a placed story/scroll chest reduces N from 8 to 7. Story/scroll prelude draws are separately conditional, and the remaining generator phases stay state-dependent. Source arithmetic and threshold enumeration only; no authored table or runtime trace. See [Ancient Cave report](research/ancient-cave-generator-and-state.md).
- Netplay guest persistence: guest SRAM and savestate paths use `saves/netplay`; shutdown writes the sandbox mirror, restores `saves`, clears live SRAM, and then reloads personal `save.srm`. This prevents sandbox bytes from remaining live if the personal file is absent. Static source tracing only; no netplay session or file-failure test. See the [persistence report](research/game-save-sram-and-state-separation.md).
- Host SRAM read follow-up: on fresh ROM-backed desktop startup, pinned `cart_load` zeroes cartridge RAM before `RtlReadSram`; netplay shutdown also explicitly clears `g_sram` before rereading the personal file. The generic read helper preserves an unread suffix, but both inspected desktop call paths start with zeroed RAM. This is static source evidence; no I/O fault fixture was run. See [save/persistence report](research/game-save-sram-and-state-separation.md).
- Arek/Daos resource cross-check: corrected loader arithmetic is `primary_resource_id = map_id + $3F`; shrine resource IDs `$126..$12A` therefore correspond arithmetically to candidate map IDs `$E7..$EB`. Host L2RD keys `$E6..$EA` are absent, but this is not evidence those original maps are missing. Exact event/header rows and authored reachability need the hash-matching ROM. See the [Arek evidence inventory](research/arek-daos-evidence-inventory.md).
- Integrated actual `$85:CBDC` into the four-route restore parent harness. It dispatches actual `$81:F87F` and `$81:F9E9` against synthetic bank-$97 growth/base-stat tables and an SNES multiply-register model. Seven records receive computed base stats and three-byte thresholds in the actual parent. The mismatch member’s threshold `$000194` and stat word `$0082` are produced here, then compared by actual `$85:C932` against saved experience `$010000. Child table-generation and retail threshold values remain unverified.
- Added `tools/default_records_initialize_test.c`: actual `$81:EC56` runs with an SNES WRAM-port fixture, four actual `$81:F7BD` record lookups, and seven actual `$81:ED8E` member unpack calls. Synthetic bank-$85 data verifies party IDs, member-record destinations, capsule pointer/sentinel, gold and inventory staging, child order, and the DBR postcondition; the standalone fixture keeps the three tail services controlled. The strict aggregate now passes 141 harnesses plus resource-codec smoke (142 programs).
- Joined combat outcome, reward mutation, field-return and later save-payload paths in the battle report. Result 0 reaches reward processing: eligible party records gain 24-bit experience and repeat threshold/stat-growth processing, Capsule experience has a separate branch, gold is accumulated, and the battle counter uses a carry gate. The field path may then update the encounter record and start contact/event-6 return. The battle-return path contains no direct SRAM-save call; party payload writing is a separate path. These are source-flow findings only, not proof of universal pointer aliasing or authored outcomes.
- The standard battle setup stores active member offsets directly in `WRAM_BATTLE_PARTY_RECORDS`; formation helpers reorder those pointer entries. The reward loop dereferences them and writes experience into the pointed member record in place. Alternate/scripted setup variants remain to be traced.
- Explicit scenario selectors 1 and 2 replace that table with member-record offsets `$0BAD/$0EA5` and `$0D29/$0C6B`; selector 3 sets only the encounter flag. The special-encounter harness now checks both layouts and the flag case (20 synthetic assertions). Authored selector distribution and additional script-driven setups remain open.
- Joined battle target mutation to the later save pack: resolved actor pointers are updated at HP `$11`, MP `$13`, and status `$0F`; the save pack reads HP/MP and experience from that member record and packs only status bits `$00/$02` (`status & $05`). This is source mapping, not proof of every battle setup's pointer provenance or a full runtime save cycle.
- Tightened the normal save-menu CPU-state boundary: title/field save wrappers check A8, X16, and decimal mode but do not validate or normalize D; their descendants use direct-page offsets `$22/$5F`. D=0 in the existing synthetic save fixtures is not proof of the ordinary caller's live D. The diagnostic caller remains separately proven D=0.
- Cleaned up the save-restore caller inventory: the remaining child addresses resolve to `Lufia2PartyPointersFar` (`$81:F789`), `Lufia2PartyRebuildAllEquipmentStats` (`$82:994E`), `Lufia2CapsuleSetForms` (`$82:C515`), `Lufia2CapsuleLoadStats` (`$82:C261`), and `Lufia2PartyStatTotalsFar` (`$81:F4E9`). Entry identity is source-confirmed; authored inputs and complete runtime effects remain open.
- Extended the restore harness through actual `$82:994E` and all seven `$81:F4D5` calls, recording the record-pointer sequence and confirming final DP `$C1=$1021` before the active-slot stat scan. `$82:F846` now executes its real clear/select/load/accumulate path; its item-record child remains controlled with synthetic vectors. Retail save/load behavior is not established.
- Integrated actual `$82:C515/$82:C261` into the save-restore parent harness. Four routes cover Capsule context 6 and 7, level-mismatch fallback, and checksum-fail early return. The real child PB is selected from its target; the bus models the `$80-$BF` low-WRAM alias. Context is restored from save-header byte `$3BCD` into `$0A7F`; `$82:C261` leaves DBR `$82` through the active scan and the parent epilogue restores `$7E`. Actual `$85:C754`, `$85:C8CF`, and `$85:DE6C` execute in the parent routes. `$82:F846` and its slot selection, clear, item-load, and modifier accumulation helpers also execute; actual `$81:F1C5` decodes synthetic bank-$96 records for IDs 5 and 9 in the mismatch fixture. Packed equipment payloads and authored item vectors remain unverified.
- Kept `capsule_stats_context_gate_test.c` as an isolated actual-source check: context 6 preserves DP `$C1`; context 7 rebuilds Capsule stats and leaves `$C1=$10DF`.
- Added `save_party_level_mismatch_test.c` for `$85:C932`: six actual-source cases confirm unsigned 24-bit threshold comparison, exact/above behavior, the level-equals-99 exemption, synthetic level-100 inclusion, and 8-bit counter wrap. In the restore parent, the counter is cleared and at most seven records are checked before nonzero selects default-record initialization. This does not establish malformed authored saves or retail load behavior.
- The parent restore harness now executes actual `$85:C754` in all checksum-valid routes, including a packed member-3 fixture that decodes to level 20 and experience `$010000`; actual `$85:CBDC` computes threshold `$000194` before the mismatch check. Actual `$82:C515/$82:C261` then cover Capsule context 6 and 7; actual `$81:F4E9` consumes `$C1=$1021` or `$10DF` while Y gates two active slots. The callback now uses each child target's PB and the bus mirrors `$80-$BF:$0000-$1FFF` to WRAM. Checksum and Capsule-record unpack also execute actual helpers; the item modifier path executes actual `$82:F846` and `$81:F1C5`. The pointer coupling still lacks retail/runtime parity evidence.
- Extended the stored member harness to chain actual `Lufia2PartyRebuildEquipmentModifiers` and `Lufia2PartyDerivedStats` after unpack. A controlled item-record child supplies seven synthetic words for each of the four equipped IDs. Fifty-nine checks verify masked IDs, skipped empty slots, rebuilt modifiers `$86-$92`, all seven derived output slots, max/current HP/MP, and return state. This mirrors the save-restore source order but does not exercise authored item records or the complete save-restoration routine.
- Added `tools/party_unpack_stored_integration_test.c` around actual `Lufia2PartyUnpackMember` with synthetic stored header/identity/equipment bytes, a `$97` low-WRAM mirror and SNES multiply-register fixture. Thirty-five checks compose seven equipment words with preserved bonus words and the shared base-stat, experience, derived-stat, and HP/MP tail. Both stored and bare member entrypoints now have actual-source integration harnesses, but authored record/table data and retail parity are not validated.
- Added `tools/party_unpack_bare_integration_test.c`, an actual-source integration harness for the bare member-unpack path. Forty checks compose synthetic record decoding, equipment clearing, bonus-word copy, base stats, level-1 experience, derived max values, full current HP/MP, WRAM-mirror behavior and return state. The trace confirms that the shared 24-bit threshold write at record `$62-$64` overwrites the high byte of the trailer word previously written at `$61-$62`. The fixture validates helper composition only; stored records and authored table bytes remain open.
- Traced both member-unpack entrypoints into their shared stat-initialization tail. The stored path copies three header words, variable-length identity/trailer data, seven equipment words, then a trailing source word; the bare path begins identity at source offset zero, clears seven equipment words, copies nine bonus words and a trailing source byte. Both use the saved record level to run base stats and experience threshold, then derived totals, and initialize current HP/MP from `$25/$27`. Updated the party report and coverage ledger. This is static source tracing, not end-to-end validation against authored member records or ROM table bytes.
- Ran the pinned dependency `config_roundtrip_test.c` against the active Lufia-generated `mmx_config.c.o` and added `tools/run_generic_config_roundtrip.py` to reproduce it. The round-trip passes for fullscreen modes, per-player input sources, VSync legacy/tri-state values, a bare config file, video settings, and opt-in rewind keys. This covers the generic parser/writer contract with the Lufia overlay; it neither exercises the local reader nor adds a whole-INI reset operation.
- Extended `tools/lufia_ini_reader_harness.c` with injected `fopencookie` streams. Two-byte successful reads are joined by `fgets`; an `EIO` after bytes of a matching line yields no match on this glibc build because `fgets` returns `NULL`. This is a libc-observed edge and does not change the source finding that the reader never checks `ferror` after its loop. The standalone local-reader harness passes 22 checks.
- Added `tools/party_derived_stats_test.c` around actual `Lufia2PartyDerivedStats`. Synthetic record words check 16-bit addition wrap, the carry chain into a second modifier, the `$33` clamp at 200 to 199, dependent `$29/$2B` totals, both nonzero overrides, BCD `0099+0001=$0100`, and preservation of caller registers/status/DBR/stack. Eighteen focused checks and refreshed aggregate pass (134 C harnesses plus resource-codec smoke). Values are fixtures; they do not resolve original equipment tables or the semantic names of all derived fields.
- Added `tools/party_base_stats_table_math_test.c` around actual `Lufia2PartyBaseStats` with a synthetic SNES multiply-register model and fixture table rows. Member 2 selects the `$B62C + 2*$70` growth row and `$B93C + 2*$0E` initial-byte row. At requested level 9, seven increments use the first growth vector, then the level-8 boundary advances the row by eight bytes for the final increment; seven accumulators are scaled by `>>4` and combined with the strided initial bytes. The 13 checks also confirm output, X/Y, DBR and stack restoration. These are invented fixture bytes, not authored table results. Focused strict-warning and full aggregate passed (133 C harnesses plus resource-codec smoke).
- Extended `tools/party_stat_growth_limits_test.c` to distinguish the limiter's exact threshold: a stat four above its cap with roll 0 returns normally and settles at cap+4, while five above returns the `$81:F87E` analyzer boundary. The boundary case also checks the still-pushed X/DBR state (`DBR=$97`, `S=$1FED`). Focused strict-warning and refreshed aggregate pass, with 24 focused checks and 132 C harnesses plus resource smoke. The synthetic fixture exposes that the display gain slot stores the applied delta: the four-point compensation case's final delta is zero because its stat was already at the resulting cap+4 value. No table or runtime data is used.
- Added `tools/save_party_stat_bonus_test.c` around actual `Lufia2SaveDerivePartyStatBonuses`. Its controlled stat-growth child records the selected party level and returns seven synthetic base-stat words; the real parent performs seven 16-bit record-minus-derived-stat subtractions, including underflow wrap, increments the member index with byte wrap, and restores DBR/stack on normal return. A second case checks the exact child-unwind PC and preserved intermediate DBR/stack state. This does not validate the child growth algorithm or authored stat tables. Focused strict-warning and refreshed aggregate passed (132 C harnesses plus resource-codec smoke); `Lufia2Recomp` also built.
- Added `tools/save_party_record_pack_test.c` around actual `Lufia2SavePackPartyRecord`. Ten synthetic traces verify the party pointer is retained through the derivation boundary and eight actual stat-bit helper calls, the output advances exactly `$3D` bytes from `$7E:3DBC`, and every child unwind returns at its recorded site. A patterned record confirms the first 23 raw output bytes; exhaustive values `$00..$3F` across all 36 six-bit fields survive Pack→Unpack, with `$3F` expanding to `$FF`; eight two-bit high-pair fields round-trip all `$0..$3` values. All 256 status-byte inputs map through Pack→Unpack to `status & $05`. A `$80` equipment bit at offset `$67` does not round-trip with synthetic D=0; the eighth stat lane uses TDC, and actual caller D/value remains unknown. The stat-derivation child is stubbed; no retail conclusion follows. Focused strict-warning and refreshed aggregate passed (131 C harnesses plus one resource-codec smoke program).
- Added `tools/save_capsule_record_roundtrip_test.c` calling actual `Lufia2SavePackCapsuleRecord` and `Lufia2SaveUnpackCapsuleRecord`. A synthetic 23-byte output span round-trips seven split form fields and seven two-byte packed fields, including high-byte boundaries `$00/$7F`. A second source probe sets one packed word's second byte to `$80`; after pack/unpack it is `$00`, so bit 7 is dropped on this path. No authored Capsule bytes are used; whether the dropped bit is outside valid data is unknown. Focused strict-warning run and aggregate (130 harnesses plus resource smoke) pass.
- Added `tools/save_state_pack_pipeline_test.c` around actual `Lufia2SavePackState`. Ten synthetic traces verify the field prefix ends at `$7E:3DBC`, seven party records use the listed record pointers and `$3D` cursor stride, the Capsule record begins at `$3F67`, checksum handoff begins at `$3FD9`, and the returned checksum is stored at `$7E:3FFD`. Nine controlled unwind boundaries return at their source call sites. Party/Capsule/checksum child bodies are stubs that advance the cursor by source-mapped lengths; this tests parent orchestration and byte ranges, not authored record contents or retail parity. Focused strict-warning run and aggregate (129 harnesses plus resource smoke) pass.
- Added `tools/save_game_file_pipeline_test.c` around actual `Lufia2SaveGameFile`. Six synthetic traces verify checkpoint `$8090C9`, ordered field capture `$8E:BA0D` → pack `$85:C954` → writer `$80:9184`, JSL/JSR frame widths, all three child-unwind returns, caller register/stack restoration, and the no-child/decimal-mode entry gates. The entry clears carry before saving status. Child bodies are boundary stubs, so this establishes orchestration only, not record bytes or host persistence. Focused strict-warning run passes; refreshed aggregate passes 128 C harnesses plus resource-codec smoke (129 programs total).
- Added `tools/music_song_id_gate_test.c` for actual `Lufia2LoadSong`: IDs 99, 100 and `$FF` all call the two setup services first; 99 reaches a controlled pre-decompression checkpoint, while 100/255 return with carry set before header/sample/APU work. Three focused cases pass. No song table values or successful song data load are established.
- Added `tools/ppu_raster_history_harness.c` and runner to execute actual `Lufia2CapturePpuRasterEffects` with controlled history rows. It verifies BG2 scroll/mosaic extraction and rejects invalid history, null rows/output, BG 4, 225-line requests, and undersized register stride without mutating output sentinels. The focused runner passes; PPU producer timing, caller fallback behavior, and visual parity are not covered.
- Traced PPU raster-history validity from `Lufia2DrawPpuFrame` through `Lufia2PpuRasterHistory` and `Lufia2CapturePpuRasterEffects`, including the 225-row capture/224-visible-row offset, runtime-reset/state-load invalidation, and handoff versus intro failure fallbacks. Added the findings to the graphics report and coverage ledger. Added a source-including helper harness for row extraction and invalid-history/shape rejection; producer timing and visual comparison remain untested.
- Extended `tools/text_wait_button_opcode_test.c` to compose text opcodes `$49,$FF,$01` through the actual engine, then call the prompt tick. It verifies `$49` writes `$1265`, `$01` clears `$1266`, the tick advances it to 1 while remaining in the wait branch, and script cursor/CPU return state are preserved. Authored data and table bytes remain unknown. Focused strict-warning run passes.
- Added `tools/text_prompt_tick_test.c` for the actual `$80:9C80` prompt tick. Five synthetic cases confirm timer wait/equality, elapsed `$FE→$FF`, elapsed `$FF→$00`, and the zero-timer/no-new-A/L wait. The source uses unsigned 8-bit compare, so timer `$FF` stays in the wait branch for every elapsed byte; no claim is made that authored scripts use `$FF`. Focused strict-warning run passes.
- Refreshed project validation: strict-warning aggregate passes 134 C harnesses plus resource-codec smoke (135 programs), the launcher INI writer harness passes 5 checks, the local INI reader harness passes 22 checks, the generic config round-trip passes, and `Lufia2Recomp` builds from the active `/workspace/Arcanorum-worker/build/audit-linux-runtime-gl` directory. This is source/synthetic validation; no retail-ROM runtime comparison was performed.
- Expanded `tools/boot_sequence_route_test.c` with exact title-button boundaries and first-child unwind. Eight synthetic traces cover both sound-signature routes, exact `$3000` title dispatch (`$2FFF/$3001` do not dispatch), SRAM alias success/failure, the 4,096-read NMI timeout, and immediate unwind from video-init child at `$80:8040`. Child internals remain boundary stubs. Focused strict-warning run passes; refreshed aggregate passes 124 C harnesses plus resource-codec smoke (125 programs total).
- Added `tools/boot_nmi_wait_step_test.c` around actual `Lufia2BootNmiWaitStep`. Four cases check initial probe continuation, zero/nonzero pending-flag result, and the later pending back-edge versus clear continuation. Focused strict-warning run passes. This verifies one-step source control flow only; it does not model timing or a live NMI. Full strict-warning aggregate passes 123 C harnesses plus resource-codec smoke (124 programs total).
- Added `tools/boot_sram_mirror_test.c`, source-including `boot.c` to exercise the static `BootSaveMemoryResponds` directly. Three fixtures cover mirrored alias success (original byte restored), first-compare mismatch (temporary zero remains), and second-compare mismatch (original byte has already been restored). This records exact source branch behavior; hardware mirror topology and whether these failure writes match retail behavior remain unknown. Focused strict-warning run passes. Full strict-warning aggregate passes 122 C harnesses plus resource-codec smoke (123 programs total).
- Added `tools/boot_reset_system_test.c` around actual `Lufia2ResetSystem`. Native and emulation-entry fixtures verify forced blank, NMI/DMA/HDMA shutdown, old direct-page work-byte clears, DB/page/stack reset, interrupt/decimal state, and handoff to `$80:8035`. Focused strict-warning run passes. This covers reset setup only, not the full boot controller or SRAM mirror decision. Refreshed strict-warning aggregate passes 121 C harnesses plus resource-codec smoke (122 programs total).
- Added `tools/save_file_high_flags_test.c` around actual `Lufia2SaveTestFileHighFlags` and the slot resolver. Four synthetic slot/header cases verify all slot bases and the `header & $F0` carry gate: `$00/$0F` clear, `$10/$F5` set; caller X/stack/bank state is checked. Focused strict-warning run passes. Original header meaning and authored SRAM values remain unknown. Full strict-warning aggregate passes 120 C harnesses plus resource-codec smoke (121 programs total).
- Added `tools/save_file_checksum_validation_test.c` composing actual `Lufia2ValidateSaveFileChecksum`, `Lufia2SaveFileChecksum`, and `Lufia2ResolveSaveFileAddress`. A synthetic payload first obtains its expected checksum through the source routine, then checks matching and one-bit-different stored checksum cases; carry is clear for match and set for mismatch. Focused strict-warning run passes. Synthetic payload bytes do not establish retail checksum compatibility. Full strict-warning aggregate passes 119 C harnesses plus resource-codec smoke (120 programs total).
- Added `tools/save_file_validation_order_test.c` around actual `Lufia2ValidateSaveFiles`. A synthetic fixture marks slots 3 and 1 invalid, confirms checks run in order 3→2→1→0, clears are dispatched for 3 then 1, the rotated invalid mask becomes `$0A`, and the routine restores caller state. Checksum and clear child internals are stubbed here; those source paths have their own focused harnesses. Focused strict-warning compile/run passes; full strict-warning aggregate passes 118 C harnesses plus resource-codec smoke (119 programs total).
- Added `tools/save_file_clear_path_test.c` around actual `Lufia2ClearGameFile` and the slot resolver. A synthetic slot-3 run confirms two resolver calls, one writer handoff, only the selected SRAM header becomes `$F0`, and neighboring slot bytes remain unchanged. It also exposes a source-path concern: resolver leaves X=`$1800`, then `ClearSaveWorkBuffer` uses X without resetting it, so the loop writes `$7E:5000..57FF` and leaves `$7E:3800..3FFF` unchanged in this fixture. This is confirmed in the checked-in C path; whether it matches the original listing/runtime remains unverified, so no mechanic was changed. Focused test passes; the refreshed strict-warning aggregate passes 117 C harnesses plus resource-codec smoke (118 programs total).
- Added `tools/save_file_read_path_test.c` around actual `Lufia2ReadGameFile` and the actual slot resolver. A synthetic slot 1 fixture checks resolver dispatch, seed transfer to WRAM, 2,044 RNG-controlled byte transforms, separate header transfer, and stack/bank/index return state. Focused strict-warning compile/run passes. The test documents the source transform only; it does not establish retail encryption inputs or validate save-file compatibility against an original ROM. The refreshed strict-warning aggregate passes 116 C harnesses plus resource-codec smoke (117 programs total).
- Added `tools/save_file_write_path_test.c` around actual `Lufia2WriteGameFile` (`$80:9184`), actual slot resolver, and actual checksum routine. A synthetic flat bus checks slot 2 address `$70:1000`, 2,045 deterministic RNG child returns, all 2,044 encrypted payload bytes, seed byte, header nibble, source-produced checksum field, and caller stack/bank return state. Focused strict-warning compile/run passes. RNG and seed-reset services are controlled children; this does not validate authored RNG output, retail ROM bytes, or host disk I/O. The refreshed strict-warning aggregate passes 115 C harnesses plus resource-codec smoke (116 programs total).
- Added `tools/save_menu_selection_path_test.c` around actual `Lufia2SaveRunSelection`. Two synthetic child traces verify the 19-call confirmed-write route and eight-call cancel route, exact child order, selected slot passed to the writer, two-bit SRAM header slot update/preservation, and CPU return state. Focused test passes; writer and file I/O children remain stubs. The refreshed strict-warning aggregate passes 114 C harnesses plus the resource-codec smoke program (115 total).
- Added `tools/item_menu_target_check_test.c` for actual `Lufia2CheckMenuItemTargets`. Two fixtures exercise the five-child sequence, target-mask staging, relative item-script offset, target-result/carry conversion, item record state and CPU restoration. Focused test passes; child routines and item data remain synthetic. The refreshed strict-warning aggregate passes 113 C harnesses plus the resource-codec smoke program (114 total).
- Added `tools/ancient_cave_header_test.c` around actual `Lufia2CaveBuildMapHeader`: a synthetic two-room/two-chest fixture checks the entrance header, room-area stride and terminator, room-point filtering/stride, chest kind-bit mapping/stride, four section-offset writes, and CPU restoration. Focused strict-warning test passes; the refreshed aggregate passes 112 C harnesses plus the resource-codec smoke program (113 total). This tests formatting only, not generated-floor data or ROM parity.
- Added `tools/scene_event_control_integration_test.c` to compose actual `$83:B727` event-control setup, scene lookup, text-pointer installation, state reset, and object-slot marking. Two synthetic cases verify a keyed `$8060` target and a sentinel `$FFFF` pointer with setup continuing, plus speaker/text/control state and actor flags. Focused test passes; the refreshed strict-warning aggregate passes 111 C harnesses plus the resource-codec smoke program (112 total).
- Added `tools/scene_record_find_test.c` for actual `Lufia2SceneScriptFindRecord`: three cases verify first and second keyed targets, skip a nonmatch, `$FF` sentinel no-match, bank/CPU restoration, and target-base addition from controlled offsets. Focused test passes; real per-map scene bytes and dialogue destinations remain unknown. Updated the dialogue VM report. The refreshed strict-warning aggregate passes 110 C harnesses plus the resource-codec smoke program (111 total).
- Expanded `tools/battle_status_tick_apply_test.c` to execute actual `Lufia2BattleEffectRecord` while applying the tick. Four cases check marker bypass, 100→98 HP, ally 1→0 downed/counter/IP updates, and enemy 1→0 reward addition including 24-bit XP carry; selected synthetic queue rows are checked after WRAM-port clear. Added `tools/battle_popup_queue_record_test.c` to run actual `$81:C35F` popup selection and record construction: four cases cover one accepted type/mode pair and three rejects, plus output-count, synthetic target-position, and CPU-return state. The refreshed strict-warning aggregate passes 109 C harnesses plus the resource-codec smoke program (110 total). Actor-selection/random/reward children and rendered popup behavior remain open. Details: [popup source report](research/battle-script-action-call-wait-operands.md).
- Added `tools/text_script_operand_cursor_test.c` for the text VM's shared scene-script operand reader. Six strict-warning checks cover 8-bit and 16-bit fetches, a 16-bit word spanning `$92:FFFF→$93:0000`, script-bank `$FF→$00` wrap, and an X8 handoff at `$80:C0CC`. The full aggregate passes 107 harnesses plus resource smoke (108 total); 41 Python tests and the configured port build pass. Authored dialogue bytes and downstream handoff execution remain unavailable. Details: `research/text-script-operand-bank-wrap.md`.
- Added `tools/field_pending_event_continue_test.c` for actual `Lufia2FieldContinueTriggerChecks` beginning at `$83:822A`. One synthetic continuation confirms ordered calls to pending-event start `$83:C0EF`, event-position reset `$80:E722` with X/Y=`0`, then timer update `$80:CBAE`, with stack/PB/DB restored. The downstream start, position-reset and timer routines are stubbed at their child boundaries, so no event script is executed. The strict-warning aggregate now passes 106 harnesses plus resource smoke (107 total); 41 Python tests and the configured port build pass.
- Added `tools/field_region_probe_gate_test.c` for actual `Lufia2FieldPrepareRegionProbe`, `Lufia2FieldSelectRegionScript`, and `Lufia2FieldSelectRegionScene`. Eleven cases cover Field-Flags `$10`, Actor-State `$80`, Control `$08`, successful clearing of Field-Flags `$10`, leader tile coordinate copy to DP `$8F/$91`, DB save/switch, actor-state/control script gates, and scene dispatch `$0B/$0C/$0D` versus other. The test stops at these source handoffs and uses no authored region or scene data. The strict-warning aggregate passes 105 C harnesses plus resource smoke (106 total), Python discovery passes 41 tests, and configured port build succeeds.
- Added `tools/field_pending_event_gate_test.c` for actual `Lufia2FieldPreparePendingEvent`. Seven cases cover the required actor-state bit `$40`, rejection when `$80` is set, control mask `$38`, control-bit `$04` bypass of those checks, field-flag `$02` rejection, trigger-state bit `$08`, missing pending byte, and the eligible path's clear of actor-state bit `$40` before handing off to `$83:822A`. This tests the selector/preparation boundary only; downstream event child execution remains separately tested. The strict-warning aggregate now passes 104 C harnesses plus resource smoke (105 total), Python discovery passes 41 tests, and the configured port target builds.
- Added `tools/field_rectangle_record_search_test.c` for actual `Lufia2FieldFindRectangleRecord`. Six synthetic checks confirm the record list's `$54` stride, left/top inclusive and right/bottom exclusive comparisons, correct second-record index, and a leading `$FF` miss. This is separate from the point trigger's 3-byte list; its authored caller/data linkage remains unconfirmed. The full strict-warning aggregate now passes 103 harnesses plus resource smoke (104 programs total); Python suite (41) and configured port build pass.
- Added `tools/field_point_event_trigger_start_test.c` to execute actual `Lufia2FieldStartEventAtProbe`, point-record search, `Lufia2FieldStartPositionEvent` and event start. A matching second 3-byte point record (selector 2, probe `(5,6)`) resolves a synthetic list entry and starts slot 0 at `$92:9434`; a miss at `$FF` allocates no slot. The position-event path starts from Y=`6` and stores probe `(9,11)` in the slot. Authored point records and script meanings remain unknown. The strict-warning aggregate passes 102 C harnesses plus resource smoke (103 total); 41 Python tests and the configured port build pass.
- Added `tools/field_map_event_initialization_test.c` for actual `Lufia2FieldInitializeMapEvents` (`$80:E844`). Two synthetic map-2 cases verify the condition offset from `$91:B8B5 + 2*MapID`, clearing all 32 four-byte event-call records, normal script translation (`$1234/$03` → `$9234/$92`), and `$FFFF` script sentinel (`$FFFF/$FF` base/bank). A third case feeds the computed `$9234:$92` base into actual `Lufia2FieldStartEvent`: the synthetic `$92:9334` key/offset record starts slot 0 at `$92:9434` and checks timer, pointer, copied key/flags and CPU return state. This composes map setup with event scheduling; authored map/script table values remain unknown. The strict-warning aggregate passes 101 C harnesses plus resource-codec smoke (102 programs); Python discovery passed 41 tests and the configured incremental port build succeeded.
- Added `tools/field_apply_object_conditions_test.c` for actual `Lufia2FieldApplyObjectConditions`, composed with the actual condition selector and resolver. A synthetic three-record list proves the outer sentinel loop, two matched condition results selecting object-record IDs 5 and 6, ordered action-header/region-apply calls, and one nonmatching condition skipping both calls. The fixture models `$7F:D1A0` as the explicit WRAM pointer and `$91:$093B` as the low-WRAM mirror reached with DB `$91`. This confirms source execution with fixtures, not retail map offsets or condition meaning. The full aggregate, Python suite and configured incremental build were rerun successfully (validation below).

- Added `tools/field_header_record_search_test.c` for actual `Lufia2FieldFindHeaderRecord`: a synthetic match in the second 15-byte record crosses offset `$02F8→$0307`; a `$FF` sentinel miss returns carry set; a no-key/no-sentinel fixture reaches the 65,536-record guard and resumes at `$80:BFBC` with its exact DB/stack handoff state. The hit and sentinel cases also check return PC, DB, stack, and widths. The latest strict-warning aggregate passes 99 C harnesses plus resource smoke (100 programs total). No authored header data or ROM behavior is established.
- Extended `tools/event_object_bit_on_off_test.c` across actual `Lufia2EventOpObjectBit` `$A0`/`$A1`, `$02`/`$03`, and `$28` handlers. Twenty-five cases exercise literal and `$FB..$FF` dynamic operands, four slot-variable planes, `$FF` reading the slot-X alias, direct and conditional set/clear, already-satisfied states, `$28` dispatch from the selected slot-byte sign bit, `$02` queue behavior at nonnegative brightness, and `$03` placement/shape row gating. The queue checks confirm the bit remains unchanged while an animation slot is queued, and a duplicate active object is not queued twice; `$03` cases verify a covered row suppresses queueing while below/above-column-mismatch cases queue the clear animation. Tests preserve unrelated/adjacent bits and restore Y, stack, DB, and PB. The strict-warning aggregate passes 98 harnesses plus resource smoke (99 C programs total). No authored event operands or ROM runtime are established.
- Added `tools/field_saved_object_controls_test.c` for actual `Lufia2FieldApplySavedObjectControls`: synthetic empty and sparse-active runs verify the fixed 64-slot scan, one query per slot, and header-then-region application for active slots 0, 17, and 63. Return PC, DB, and stack are checked. The updated aggregate passes 97 harnesses plus resource smoke (98 C programs), 41 Python tests, and the configured incremental build; no ROM runtime was used.
- Added `tools/field_initial_object_region_apply_test.c` for actual `Lufia2FieldApplyInitialObjectRegion`: two synthetic header outcomes verify carry clear leaves source-X/width untouched, while carry set reads words at selected-record offsets `+$02/+$04` and calls the tile-copy and region-tile children in order. Return PC, DB, stack and both destination words are checked. The updated aggregate passes 96 harnesses plus resource smoke (97 C programs), 41 Python tests and the configured incremental port build.
- Added `tools/field_object_condition_resolve_test.c` for actual `Lufia2FieldSelectObjectCondition` and `Lufia2FieldResolveObjectCondition`: two synthetic records verify tag-bit normalization, saved flag ID, event-flag byte index `(flagID >> 3)`, mask lookup `(flagID & 7)`, and the extended `+32` byte-index branch. The current aggregate passes 95 harnesses plus resource smoke (96 C programs); all 41 Python tests and the configured incremental build pass.
- Added `tools/field_group_object_condition_count_test.c` around actual `Lufia2FieldCountGroupObjectConditions`: two synthetic cases cover the map-ID-below-two empty path and three matching group-list entries whose 16-bit condition offsets are indexed by `2*group_index`. The active fixture follows four 3-byte condition records to `$FF`, controls the condition-bit probes, and checks count A=`$0201` (M8 count in low byte, retained high byte), X/Y swap on return, DB, stack, and four selector/resolver pairs. This corrected a stale report sentence that had called this consumer's pointer index `2*mapID`. Retail table contents and runtime flags remain unverified.
- Revalidated the strict-warning C aggregate after adding both condition harnesses: 95 harnesses plus resource-codec smoke (96 C programs), all 41 Python inventory tests, and the configured `Lufia2Recomp` incremental build pass. No ROM runtime was used.
- Added `tools/spell_menu_target_affordability_test.c` around actual `Lufia2CheckMenuSpellTargets`: four focused cases verify the low-byte cost comparison against selected-member 16-bit MP, no target-mask/request staging below cost, exact-cost continuation to stubbed target children, result carry, and CPU/stack restoration. The focused harness passes and is included in the latest full aggregate run.
- Revalidated the combined local checkpoint after adding the battle turn-priority harness: the strict-warning C aggregate passes 93 harnesses plus resource-codec smoke (94 programs), all 41 Python inventory tests pass, and the configured `Lufia2Recomp` incremental build succeeds. These are source/synthetic/build checks; no original-ROM runtime was run.
- Added `tools/battle_turn_priority_test.c` around actual `$85:DD19`: four synthetic cases verify the `$80:834C` 16×8 product handoff, `H=0 → R=1`, `H=1 → R=3`, both controlled fraction calls, final modular arithmetic, below-zero D-load and no-borrow overflow saturation branches. It does not validate authored priorities or retail RNG output.
- Added `tools/spell_menu_mp_consumption_test.c` for actual `Lufia2ConsumeMenuSpellMp`: three focused cases confirm 16-bit subtraction of the stored low-byte cost from the selected member's `+$13` MP word, modular underflow (`$0000-$01=$FFFF`) in the helper, and invalid-index-width handoff before mutation. Source caller order is target/affordability check → MP subtraction → spell apply; the helper's lack of a local clamp does not imply the validated caller allows underflow. The focused harness passes; no authored cost/member values were used.
- Extended the field startup/main-loop audit with `tools/field_frame_action_priority_test.c`, exercising the actual `Lufia2FieldSelectFrameAction` function. Twenty-seven focused checks confirm sound-command initialization, second-pad wait precedence, transition over map over scene, flag consumption/deferral, wrapper handoffs at `$83:8004/$8031/$803D/$8069/$8070`, A/Z/V/N selector state, scene-return continuation, normal service order through the next frame wait, and the 4096-frame port budget handoff. These synthetic conditions do not establish which path Map 3 takes on retail boot or a retail-game frame limit. The latest full C aggregate passes 92 harnesses plus resource-codec smoke (93 programs), including the current 27-check harness.
- Continued the host INI persistence audit: `launcher_ini_kv_write` updates the first matching section and first active key (or a commented placeholder), compares names case-insensitively, preserves unrelated lines while normalizing output to LF, and leaves later duplicate sections/keys untouched. Its direct `wb` rewrite does not report write/close failures; allocation failure is unchecked and input-open failure is treated like absence. The five-check writer harness covers first-section/key selection, duplicate preservation, placeholder fallback, comment precedence, and absent-key/section insertion. The local reader harness now passes 22 checks including injected short reads and a partial-line EIO on glibc; all 41 Python inventory tests pass. The configured `Lufia2Recomp` incremental target built successfully. No ROM file is mounted; these results do not validate retail runtime behavior. The intended Arka-Walker GitHub location is not visible through the connected account (`Gravarium`), so no remote write was made.
- Cross-checked the save tail address: payload `$0411..$0434` is WRAM `$7E:3FD9..$3FFC`, inside the SRAM decrypt loop's `$04..$7FF` write span. Named save-menu preview, field-state, and battle staging aliases use explicit offsets below that range. This narrows the source map but does not prove absence of all dynamic writers.
- Expanded `save_record_checksum_tail_test.c` across all 1,077 byte offsets in the `$0435` checksum span, then compared 36 deterministic payloads against a byte-level ADC/XBA reference. Five CPU/stack checks remain. The focused run passes 1,118 assertions. This is not exhaustive over all payloads and uses no real save contents.
- Extended `event_timer_tick_dispatch_test.c` through actual opcode `$63` (`$80:DDE3`) and `$11` (`$80:D319`) paths. Its 18 grouped checks cover same-tick later-slot dispatch, next-tick earlier-slot dispatch, WAIT delay `$82→$81→$80`, the saved 24-bit cursor, timer writes and stack restoration. Authored schedule/reachability remains unknown.
- Revalidated the current branch after the parser audit: all 86 strict-warning C harnesses plus the resource-codec smoke program passed (87 programs total), all 41 Python inventory tests passed, and `cmake --build build/audit-linux-runtime-gl --parallel 3 --target Lufia2Recomp` succeeded. These remain source/synthetic checks, not ROM runtime validation.
- Refreshed the generic host INI parser trace in the persistence report from pinned `mmx_config.c` / `util.c`: `#` but not `;` comments, full-file reads, key splitting, malformed-line/section continuation, key-specific conversions and later-assignment order, plus fatal short-read/allocation paths. Corrected stale broad-unknown wording; exhaustive per-key fallback and I/O-failure coverage remains open.
- Audited Lufia's local INI readers at their edge boundaries: 511-byte `fgets` chunks, 64-byte section storage, comment stripping, first-match and empty-value behavior, text truncation, fallback cases, and no `ferror` distinction. The report keeps these findings separate from the generic host `ParseConfigFile` trace.
- Refreshed the Arek evidence check: the pinned asset scanner examined 22 binary/asset files (3,506,133 bytes) with no raw ASCII `arek`/`arec`/`daos` hits; recursive workspace inventory found no `.sfc`/`.smc`, only 32-byte MSU demo `.rom` fixtures. The report now records exactly what this excludes and what remains unknown. No original-ROM conclusion is claimed.
- Expanded `spc_progress_test.c` from 12 spot checks to 65,548 checks. It now exhausts all 16-bit payload remaining counts and verifies subtraction-by-two wrap, the `remaining >= 3` pair gate, and 8-bit sequence increment-by-two wrap, alongside existing header cursor/bank cases. This tests the extracted helper only; SPC traffic/driver execution and PCM remain unverified.
- Added `text_scene_dictionary_expand_test.c` for `$80:C9C0`. Three source-execution cases verify literal copy, minimum/maximum reference lengths, 12-bit offset masking, terminator output and CPU/stack restoration. They also reveal that the checked C routine restores X to the third reference metadata byte and the outer loop rereads it; this is source behavior, not ROM-verified format behavior.
- Built the configured Linux `Lufia2Recomp` target successfully from `build/audit-linux-runtime-gl`; `ctest -N` reports zero registered tests in that build. The separate synthetic aggregate passes 85 C harnesses plus resource-codec smoke (86 programs total), including the new event-push operand/cursor harness. These are build/source checks, not ROM runtime validation.
- Added `event_push_object_operand_test.c` for `$5A` through the actual event-push wrapper. Two source-execution cases verify ordinary operand staging and `$90:$FFFF` → `$91:$8000` cursor rollover, then assert the advanced script cursor and intentional child stack-guard handoff. The test stops before the shared push body, so it does not establish authored operands or full actor behavior. Full aggregate passes 85 C harnesses plus resource-codec smoke (86 programs total).
- Deepened the source trace of shared push validator `$83:C079`: saved origin/height (`DP $56`), directional probe step, descending 32-slot secondary-actor collision scan, map-attribute bit `$80` gate, ground/tile filter (`$09/$01`), and equal-height acceptance condition. Expanded `field_push_destination_gate_test.c` to eleven actual-source cases: field-attribute `$80` bypass, active secondary-actor rejection, metatile attributes `$01/$09` accepted and `$07` rejected, and field-cell collision rejection. The synthetic fixture uses uniform metatile ID 1; it now verifies equal-height acceptance and unequal-height rejection with distinct row offsets plus an SNES multiply-register model. Pending-object cases now cover metatile attributes `$09/$07` (accept/reject), a missing slot, and one unmatched type falling through to height validation; other type values and authored records remain open. Full aggregate passes 84 C harnesses plus resource-codec smoke (85 programs total).
- Added `field_height_probe_test.c` for lower-height probes `$83:BE3B/$BE3F/$BE43`. Six source-execution cases verify the diagonal probe offsets, `$03` and direct-page scratch early gates, the carry distinction for values 7 versus 8/9, and rejection of decimal-mode context. The full aggregate passes 83 C harnesses plus resource smoke (84 programs). Lookup children and all authored map values remain synthetic/unverified.
- Added `field_direction_collision_test.c` for the four directional field collision routines. Ten actual-source cases exercise down/left/right/up masks, probe-coordinate changes, the span-2 gate, second attribute plane, and caller CPU/stack restoration with synthetic map bytes. Full aggregate passes 82 C harnesses plus resource smoke (83 programs). Real map-index lookup, authored map attributes, flag meanings, height cases, and retail movement remain open.
- Added the empty-target actual-VM case for battle opcode `$13` (`AVERAGE_TARGET_STAT`). With target mask `$00`, it consumes the variable selector, yields at `$85:C23E`, and preserves a nonzero `$A55A` destination sentinel. The focused harness passes 759 checks under strict C11 warnings-as-errors; the full aggregate previously passed 81 harnesses plus resource smoke (82 programs). Authored reachability remains unknown.
- Reconciled a stale sentence in `research/battle-script-control-and-math-operands.md`: the `$14` and `$15` actual-VM fixtures were already present in `battle_script_vm_action_request_test.c`, and `COVERAGE.md` correctly reported them. The full strict-warning synthetic aggregate was rerun and passed 81 C harnesses plus the resource-codec smoke program (82 programs). The fixture evidence remains synthetic; authored stat tables and retail reachability are not established.
- Added `sound_reply_handshake_test.c` for `Lufia2WaitSoundDriverReply`. Five bus fixtures verify ordered `$CD/$EF` acknowledgement, port clearing, and each 65,536-read timeout handoff. Successful reply restores status/stack; timeout leaves the pushed status at the exact handoff state. Full synthetic aggregate passes 81 C harnesses plus resource smoke (82 programs); no live SPC timing is claimed.
- Extended `immediate_sound_gate_test.c` into an integration test: flags `$00/$02/$FD` gate the real `Lufia2SendSoundCommand` call, verify `$63` at `$2140`, mode `$04` at `$2142/$2143`, and `$17AC` clear after the child. The `$80:9A0A` wait itself is stubbed; the threshold harness separately checks `$8F` and above.
- Added `sound_command_threshold_test.c` for `Lufia2SendSoundCommand`. Four source-execution cases test accepted bytes `$00/$8E` and rejected boundary/high bytes `$8F/$FF`, checking `$2140`, `$2142/$2143`, wait-child calls and CPU return state. The wait child is stubbed; no SPC timing or audio output is claimed.
- Traced both Cave entry and defeat dispatch through `$84:8888` to `Lufia2AncientCaveResetParty`, which calls `$81:ED35` then `$82:C2FD`. Neither Cave handler directly writes `$7E:0A7F`; the Capsule reset's full body remains conditional on the reused value being `$07`. The Cave exit selects saved versus carried items by inventory mode, applies distinct zero-quantity handling, and accumulates minutes/hours and a 16-bit counter with `$FF`/`$FFFF` saturation. See the [Ancient Cave report](research/ancient-cave-generator-and-state.md). Live `$0A7F` value at either reset call is not established.
- Renamed the combined Cave entry/exit harness to `ancient_cave_state_transition_test.c`. It now also executes `$84:878A`: an `$FFFF` entry counter stays saturated, one synthetic inventory blue item is copied to the `$7F:BF00` saved list and cleared from its live slot, three selected bytes are snapshotted through `$2180`, and the `$84:8888` reset-party child returns with stack state intact. This is synthetic source execution, not authored-table or retail behavior.
- The exit cases exercise both inventory modes. Two synthetic snapshot rows (2 and 3 bytes, two destination banks) restore through WMDATA; the saved-item branch preserves decoded quantity zero, and the carry branch returns a synthetic blue item with quantity one. A third overlap fixture collects 192 items across the two lookup scans, stores byte count `$C0`, and confirms the 8-bit exit double yields `$80` bytes/64 returned items. This is a conditional source path, not evidence that the original tables reach it. Original lookup/descriptors and retail exit behavior remain unverified.
- Confirmed why the Cave lookup overlap remains ungrounded: the checked-in USA listing has code references but no bank-$91/$94 data sections, and the generated `usa.bin` has zero fill at the LoROM offsets for `$91:FFCA` and `$94:EEA0`. It is not the uploaded retail ROM; no `.sfc`/`.smc` is present in this workspace. See the [Ancient Cave report](research/ancient-cave-generator-and-state.md).
- Added `ancient_cave_defeat_test.c` for `$84:8B9C`. Four source-execution cases verify inventory-mode `$FF`, child order, reset marker/bit writes, and the 16-bit defeat counter's `$FFFF` saturation at inputs 0, 1, `$FFFE`, and `$FFFF`. Full aggregate passes 77 strict-warning C harnesses plus resource smoke (78 programs total); child target behavior remains stubbed at the mapped boundary.
- `capsule_reset_gate_test.c` checks all 255 non-`$07` modes and, for each of seven presence slots, active-reset inputs 0, 1, 2, `$80`, and `$FF`. The 35 active cases check flag clears, seven level resets, 21 experience clears, and 0/1 presence normalization (2,250 assertions total). This bounds runtime because each active reset also runs the downstream Capsule stat refresh; the previous all-byte sweep was prohibitively slow. Authored Capsule records and retail stat/visual refresh remain unverified.
- Audited the Ancient Cave party-reset target `$81:ED35` against fresh initialization `$81:EC56`. The former reloads seven default party records and calls two refresh services but does not clear `$09F0..$11D7`; that clear belongs to the initialization helper. Added `ancient_cave_reset_test.c`; full aggregate now passes 75 strict-warning C harnesses plus resource smoke (76 programs total). Callback data are synthetic; default ROM record values remain unavailable.
- Added the final boundary case to `battle_effect_script_spawn_test.c`: with 29 script slots and all 64 actor slots active, spawning into the final free script slot takes `$1BEC` from 93 to 94 (`$5E`). The complete aggregate passes 74 C harnesses plus resource smoke (75 programs total). These are synthetic source-execution fixtures; authored reachability remains unknown.
- Expanded the effect counter audit after tracing every source write: eight C increment statements account for ten `$1BEC` INC instructions in the USA listing because two shared helpers have paired entrypoints. Producers add allocated script or actor slots; shared END removes one. The 30-script/64-actor pools cap valid occupancy at 94 if all were simultaneously full, though reachability is unknown. `battle_effect_actor_lifetime_test.c` confirms a stationary spawn/END round-trip and a further spawn handoff with all 94 slots synthetically occupied, leaving `$1BEC=$5E`. Aggregate remains 74 C harnesses plus resource smoke (75 programs total). This corrects the earlier script-only interpretation; fixture values are synthetic.
- Traced `Lufia2BattleEffectSpawnScript` through first-free search across the 30 slots, field copying, pointer/position setup, `$0101` initialization at offsets `+0/+1`, count increment, and no-slot handoff. Added `battle_effect_script_spawn_test.c`; its two source-execution cases confirm allocation of the first free slot and the full-pool `$81:8FC2` boundary with no count increment. The strict-warning aggregate now passes 73 C harnesses plus resource smoke (74 programs total). Fixture values are synthetic; authored effect streams remain unavailable.
- Mapped the battle-effect root script startup and completion counter: the 8-bit effect selector indexes `$95:8000`, the pointer initializes root slot `$7E:4F92`, and `$7E:1BEC` starts at 1 and tracks active script and actor effect slots. `$81:915B` clears the current slot and decrements that byte; it wraps `0→$FF` without a source guard. Added `battle_effect_end_test.c` with two synthetic source-execution cases (ordinary decrement and underflow boundary). The aggregate at that checkpoint passed 72 strict-warning C harnesses plus resource smoke (73 C programs total). Table values and retail reachability remain unknown.
- Re-ran the documented aggregate command `python3 projects/lufia2/tools/run_synthetic_c_harnesses.py` against the existing decomp/resource libraries. All 71 strict-warning C harnesses and the resource-codec smoke executable passed (72 C programs total). This is synthetic/source execution only; no ROM-backed game data or runtime was used.
- Added `battle_capsule_action_pipeline_test.c` for `$81:AD3B`. Four synthetic lookup high bytes (`$00/$01/$72/$F0`) pass through the real Capsule pointer helper, indexed-message loader and relative-script runner; the test checks effect mapping, pointer+2/bank, message copy and CPU/stack state. `$81:B057` is stubbed at the child boundary. The aggregate runner now passes 71 strict-warning C harnesses plus resource smoke (72 C programs total). No authored Capsule data or ROM was used.
- Extended `battle_enemy_script_route_test.c` with direct `$81:FAC9` cases. Seven route cases now pass, including base+Y pointer setup with bank retention, 16-bit wrap (`$FFFE + 3` → `$0001`), and Y=`0` leaving the seeded cursor untouched without calling `$85:B452`. Synthetic script pointers only.
- Confirmed Capsule script and display storage are disjoint: `$0A42/$0A44` hold the relative-script pointer/bank for `$81:FAC9`, while `$1266/$1269` hold the message count/text populated by `$85:95C6`. The display loader does not clobber the relative-script pointer; Y=`2` starts the relative script at pointer + 2. Static source analysis only.
- Added `battle_indexed_message_test.c` for `$85:95C6`: all 78 accepted indices copy a synthetic terminated string, set the count and restore tested CPU state; all 178 rejected indices hand off without modifying message bytes/count. The aggregate runner now passes 70 strict-warning C harnesses plus resource smoke (71 C programs total). No ROM text/table values were used.
- Resolved the high-byte effect mapping at `$81:AD70`: zero branches to `$FF`; nonzero bytes survive to `$1262`. The intervening `$F0` load is unreachable because zero branches around it and nonzero branches to the store. Cross-checked the 65816 listing bytes and modeled `LoadA8`/`Compare8` flags. Whether the dead instruction is intentional or a source artifact remains open; no ROM runtime was used.
- Closed the Capsule effect consumer path through `$81:895E`: it zero-extends the byte effect ID and reads one of 256 words at `$95:8000 + 2*ID` without another index guard, then runs the shared battle effect engine. Effect `$72` has a distinct presentation route; other IDs use the normal action-effect path, where `$FF` takes the pause branch. The ID semantics, table words and stream bytes remain unavailable. Static source analysis only.
- Traced Capsule lookup output consumers: the low byte feeds the 78-entry `$85:95C6` indexed-message loader, which copies text to `$7E:1269`; the high-byte-derived value is stored as action-effect ID `$1262`, later routed through the `$72` special case or normal effect path (with `$FF` pause behavior). Relative script execution at `$81:FAC9` uses the message pointer/bank fields as its cursor base. Authored pairs, texts, effect meanings and runtime remain unknown. Static source analysis only.
- Traced Capsule action-type producers across the direct battle-script request census. Opcode `$3E` is a confirmed `$0B` producer and supplies one script byte as `$F456`; no direct VM writer emits `$1B`. The generic action-record copy can carry type/parameter bytes at offsets `+6/+8`, but its selected payload is unavailable, so `$1B` producer and authored reachability remain unknown. Updated Capsule, battle-request and coverage reports. Static source analysis only.
- Traced both CapsuleAction dispatch IDs `$0B/$1B` to the same `$81:AD3B` body. The handler itself does not inspect action type; it requires actor `$10`, consumes the 16-bit parameter at `$F456`, resolves through `$81:F476` and the unavailable `$97:F63B` table, then runs the shared action path. Documented that the duplicate IDs have no visible handler-level distinction and their producer-side meaning remains unknown. Static source/listing only; no ROM/runtime validation.
- Added `battle_capsule_followup_parameter_test.c` for `$81:AF37`: with synthetic child returns, actor marker `$10` writes parameter zero, while a party marker takes the weapon-word branch and masks `$0234` to `$0034`. Both cases write Attack type `1` and restore stack/DBR/D at the `$81:A832` boundary. The aggregate runner passes 69 strict-warning C harnesses plus resource smoke (70 C programs total). No authored Capsule-turn reachability is established.
- Distinguished the selected-turn Capsule-actor follow-up from the CapsuleAction handler: actor marker `$10` routes `$81:AF37` through `TDC` into `$F456`; `FollowupContext` and child-return checks require D=`$0000`, then the routine writes ordinary Attack type `1`. The actual CapsuleAction entries are `$0B/$1B`, whose parameter producer remains unknown. Added the source distinction to the Capsule and action-request reports and the coverage ledger. Static source/listing analysis only.
- Added `battle_action_record_parameter_copy_test.c` for the generic `$85:CDE5` record-copy step. Three synthetic 5/5/2-byte spans copy a 12-byte record through DP `$B8` and check `+8/+9` placement at `$F456`, cursor/boundary state, and the following untouched byte. The aggregate runner passes 68 strict-warning C harnesses plus resource smoke (69 C programs total). This verifies a generic source copy contract; Capsule producer/table rows and ROM runtime remain unknown.
- Rechecked Capsule table-data availability: the USA listing contains the `$97:F63B` lookup instructions but no bank-$97 data segment or rows, and no `tables.dat`/game-data payload or `.sfc`/`.smc` image is present in the accessible workspace. Recorded the exact listing boundary in the [Capsule battle report](research/capsule-monster-battle-link-and-turn.md); authored parameter-to-message/effect values remain unresolvable from these local sources.
- Traced direct world-source writes and reads of `$09EA`, which different routines name as `WRAM_WORLD_MAP_RESOURCE_ID` and `WORLD_ENCOUNTER_DISABLED`. Recorded session setup, fixed/alternate scene setup, scene sequence and vehicle writes alongside resource-load, flagged-block, perspective, math-resource and encounter gates in the [resource inventory](research/world-map-resource-and-room-data-inventory.md). A full pinned decompilation-source search found no non-world-module references; listing occurrences align with the bank `$86` routines. This confirms shared use and branch effects, but not stable intended semantics, runtime reachability, or authored resource meanings. Static source/listing analysis only.
- Expanded `world_map_resource_pointer_test.c` to run actual `$86:CDF5` binding before `$86:9F35` resolution. Three synthetic IDs (0, 1, 255) check the 18-byte row offsets, source/tile pointer setup, triple pointer-index stride, bank and CPU/DP state. The aggregate runner passes 67 strict-warning C harnesses plus resource smoke (68 C programs total). Authored pointer-table data remains unavailable.

- The checked-in USA listing shows region pose-class bytes `$40,$20,$00,$60` at `$86:9ED9`. Updated `world_map_region_apply_test.c` to seed that table and exercise all four indices: parameter `$F3` stages as `$43/$23/$03/$63`. This listing-derived table has not been compared with a mounted ROM. Aggregate run passed 66 C harnesses plus resource smoke (67 programs).

- Added `world_map_cell_center_test.c` for `$86:91FE`: 256 input bytes confirm `Y=(input & $FF)*16+8`, the return PC and width state; a decimal-mode case confirms handoff. The aggregate runner passes 66 strict-warning C harnesses plus resource smoke (67 C programs total). This validates the setup coordinate conversion using synthetic inputs only.

- Compared live region application against `$83:8000` field-loop dispatch. A map/transition action requires field-flags/reload conditions; `$86:9E4F`'s mapped stores do not set those fields and the mapped return continues world-frame processing. Documented that a direct reload trigger is unsupported by this path while indirect child/later caller linkage remains open.

- Identified field-side event writers for the same dispatch gate: `EVENT_OP_86` sets field-flags `$80` and reload-flags `$08`, `EVENT_OP_A2` sets field-flags `$20`, and the area-transition handler sets field-flags `$80`. No call from world `$86:9E4F` into those event paths was found; authored linkage remains open.

- Traced world-session continuation: normal `$86:919E` preparation enters `RunWorldMapFrames`, which hands off at `$86:925C`; `Lufia2WorldMapContinueSession` resumes there. The code after the `$83:B21C` call is not a modeled normal return path. Child-unwind exits and authored map/script linkage remain unresolved; the separate port host scheduler is documented as adapter implementation, not retail cadence evidence.

- Extended the world-region report through its actual caller: `$86:9E4F` is called at centered world-map tile positions, followed by `$86:9C71/$86:9ADB`; its fade/reset children return to the world frame loop. Compared staged `$05AC/$05B0/$05B2` against the generic session-loader consumer and documented that their immediate linkage is not established by this call chain. No authored transition data or ROM/runtime trace was available.

- Confirmed the setup consumer for staged world-map destination bytes: `$83:B18E` branches to `EnterWorldMap` for `$05AC < 2` with reload bit 4 clear, `$83:B21C` calls `$86:919E`, and that routine reads `$05B0/$05B1` through `$86:91FE` into world X/Y, then uses `$05B2` in player-pose selection. This is entry-time consumption, not proof that a live `$86:9E4F` region update re-enters the loader; that control-flow connection remains unresolved.

- Added `world_map_region_gate_test.c`, `world_map_region_search_test.c`, and `world_map_region_apply_test.c`. Two gate cases cover `$86:9E4F`; three cases execute real `$86:9EDD`; one passes a synthetic found record through destination staging, actual fade/wait/reset wrappers, target-object read and blank-display setup. `$86:E709` now runs the real multiply-by-`$1D` object indexer against a synthetic SNES multiplier. The real frame-wait routine runs against a synthetic NMI-counter/fade-completion callback. The runner passes 65 strict-warning C harnesses plus resource smoke (66 C programs total). Authored region/class data, NMI timing and live transitions remain unverified.

- Added `world_map_vehicle_restore_test.c`, exercising actual `$86:A1EC` for two synthetic player/object records. It verifies active-selector restoration, X/Y/pose copies, animation child input and call order, clearing `$09E1/$11E3`, final zero A, return PC and CPU state. Aggregate runner passes 62 strict-warning C harnesses plus resource smoke (63 C programs total). Child implementations, authored records and retail vehicle runtime remain open. The restored player routine is documented alongside activation in `research/world-map-vehicle-movement.md`.
- Traced the scene 03/07 wrapper through vehicle depth, animation and plane-offset phases, palette restoration, world-map-mode clear, and conditional call to player restore. This joins the existing activation/restore analysis, while authored tables and child behavior remain open. Details are in `research/world-map-vehicle-movement.md`.
- Joined tile-center input dispatch to the enter/leave vehicle bodies, arrival check, activation, and alternate-scene path. The source predicates are now listed, but input-bit labels and authored mode values remain unknown; see the vehicle movement report.

- Added `world_map_vehicle_activation_test.c`, exercising actual `$86:A1C5` for two synthetic kind/song entries. It checks resolver and sound child-call order, player-object Y=`$FFFF`, active selector, phase and flag writes, song table lookup, and width side effect that leaves Y=`$00FF` after `SEP #$10`. Authored song values and transition reachability remain unknown. Aggregate runner passes 61 strict-warning C harnesses plus resource smoke (62 C programs total).
- Added `world_map_motion_state_test.c` for `$86:994C` and `$86:9A44`. Five synthetic byte triples verify the overlapping 16-bit reads at `$1244/$1245`, sum/carry edges, and one fixture checks tile-position save bytes. The source also exposes a `$16CF` load discarded by the next load. Retail term values and higher-level meaning remain open. Aggregate runner passes 60 strict-warning C harnesses plus resource smoke (61 C programs total).
- Added `world_map_motion_records_test.c`, exercising the actual `$86:9470` loader for the five-pointer loop and both Y-input branches. It verifies all ten output words, DP count/offset, input-Y-to-X transfer, last-pointer Y state, and seven optional copy destinations/mirrors using synthetic bank-$86 data. Caller table semantics and retail values remain unknown. Aggregate runner passes 59 strict-warning C harnesses plus resource smoke (60 C programs total).
- Added `world_map_arrival_test.c`, exercising actual stopped `$86:9AB8` and moving `$86:9AB1` arrival entries. The 267 grouped checks include seven stopped-path cases and all 256 moving-mode bytes with matching coordinates/state; only mode `$02` succeeds after the 8-bit subtract-two step. Carry, flag/DP writes, and return/boundary PCs are checked. Authored values and caller timing remain open. Aggregate runner passes 58 strict-warning C harnesses plus resource smoke (59 C programs total).
- Added `world_map_tile_class_lookup_test.c`, exercising the actual `$86:9A71` reader on eight synthetic primary/secondary-list cases. It checks all four X/Y parity offsets, 16-bit list-index sign selection, the tile-ID `5*n+1` class-record address, `$F0` mask, DBR restoration, and stack. This does not identify authored list/table values or terrain meaning. Aggregate runner passes 57 strict-warning C harnesses plus resource smoke (58 C programs total).
- Added `world_map_move_gate_test.c`, exercising the actual `$86:98DB` east-step and move-check source on eight synthetic gate cases. It checks `$30/$40` special-button branches, nonzero vehicle-kind bypass, `$30` direct acceptance, the `$31` helper/restore call boundary, movement byte, carry, coordinates, and stack. The `$86:9AB8` stub bypasses tile lookup; `$86:A1EC` is stub-returned, so tile-table values and internal restoration are not tested. Aggregate runner passes 56 strict-warning C harnesses plus resource smoke (57 C programs total).
- Added `menu_nmi_input_bridge_test.c` for the real `$82:8B4B` menu sampler. Four cases check matched low/high masks, held-gate rejection, pending-bit consumption, output clearing, and carry. This confirms the consumer contract for the shared NMI-held/pending words, not button labels or live menu repeat feel. Aggregate runner passes 55 C harnesses plus resource smoke (56 programs total).
- Added `nmi_pad_repeat_test.c` with five source-execution cases for the `$80:8770` NMI pad step. It checks changed input, held input before/at countdown expiry, release, second-pad indexing, exact pending-word writes, carry, and `$0010/$0004` countdown values. The test uses synthetic `$4218` words and does not infer player-facing button meanings. Aggregate runner passes 54 C harnesses plus resource smoke (55 programs total).
- Added `event_leader_occupancy_test.c` with five actual-handler synthetic cases for `$B6/$B7`. It checks state bit `$02`, first/second cell attribute bit `$01`, the long-state threshold, sprite exclusion, and restoration of the current event slot. The cell index comes from a seeded synthetic multiplier result; the handler table and map/script reachability are not tested. Aggregate runner passes 53 C harnesses plus resource smoke (54 programs total).
- Traced field event handlers `$B6/$B7` through leader slot-0 state and map-occupancy helpers. The new report records the exact bit-0 writes, sprite/state gate, temporary actor-slot selection, and source evidence limits; no authored dispatch-table bytes or gameplay data were available, so this is static source analysis without a new runtime test.
- Added `battle_turn_queue_removal_test.c` for the real queue invalidation/removal functions. Synthetic cases cover first/middle/last compaction, zeroing the final occupied slot, an unchanged miss, and duplicate actor invalidation to `$FF`; five grouped checks pass. The aggregate runner passes 52 C harnesses plus resource smoke (53 programs total). No native turn execution or ROM queue data was used.
- Added `battle_turn_queue_capacity_test.c`, executing the real turn-queue insertion wrapper for eleven synthetic actors and a twelfth malformed append. It checks descending 16-bit priorities, stable ties, caller DB/stack restoration, the normal zero terminator, and the 65,536-index wrap sweep / bank `$86` write boundary; 26 checks pass. This does not establish collector reachability, ROM priorities/RNG, or original-ROM parity.
- Refreshed the cached desktop build with `cmake --build build/audit-linux-runtime-gl --parallel 3`; it completed successfully. Python tool tests pass 41/41, and the aggregate runner reports 55 C test harnesses plus the resource-codec smoke program (56 total C programs). These are build/tool checks only; no ROM gameplay runtime was exercised.
- Expanded the full event-timer tick fixture to all eight due slots, each with a synthetic one-byte end script. The recording bus confirms 16 writes in ascending slot order (`$81→$80`, then `$80→0` for each event), all timers clear, return at `$80:CC25`, and stack restoration. Six grouped assertions pass; aggregate runner passes 50 C test harnesses plus resource smoke (51 programs total). No authored event scripts or ROM cadence were tested.
- Expanded the `$63` start-and-end event harness to all eight possible current-slot positions under full occupancy. Each fixture checks the newly staged slot-0 pointer/bank, all eight resulting timer bytes, dispatch return and restored CPU state. It passes 32 grouped assertions; aggregate C runner passes 50 C test harnesses plus resource smoke (51 programs total). These remain synthetic event records and do not establish authored reachability.
- Extended the `$80:E722` event allocator harness with first-free cases at all eight slots. Each case arms all earlier slots, leaves the selected timer nonzero but unarmed, and checks timer, script pointer/bank, event key, bit byte, and probe context. The harness passes 18 checks and the aggregate runner passes 50 C test harnesses plus resource smoke (51 programs total). These are synthetic lists/slots; authored event-block data and ordinary-play occupancy remain unknown.
- Exhausted the field-event timer step for all 256 initial byte values at each of the eight slots (2,048 state/slot cases). Only `$81` reports due (after decrement to `$80`); high-bit values decrement and low-bit values remain unchanged, with `$80` disarming to `$7F`. The timer-step harness passes 2,060 checks, and aggregate runner passes 50 C test harnesses plus resource smoke (51 programs total). This is source execution on synthetic memory; script reachability and real-time cadence remain unverified.
- Exhausted the `$9D/$9E` field-event point-variable index addend: all 256 byte-3 values were run through both copy directions using `$FB` passthrough, covering the full 8-bit `(value-$E0)+addend` wrap domain. The event harness passes 516 checks and the aggregate runner passes 50 C test harnesses plus resource smoke (51 programs total). Indexes above the declared 64-entry point tables are synthetic address behavior only; authored map usage and runtime safety remain unverified.
- Added zero-divisor cases for unsigned `$55` (dividend 1) and signed `$10` (positive dividend 20). The pinned `snesrecomp` `$4206` handler confirms quotient `$FFFF` and remainder=dividend on a zero divisor; the game's helper stores `$FEFF` for both fixtures after its two-stage division. The Battle VM harness passes 756 scenarios and the aggregate runner passes 50 C test harnesses plus resource smoke (51 programs total). This confirms pinned emulator/source behavior, not physical-console behavior, authored operands, ROM bytes, or gameplay reachability.
- Consolidated the `Lufia2ResetRuntime` write set in the reset/persistence audit: startup/resume/counter fields are reset, raster and pending extension-state buffers are invalidated by flags, while SRAM, INI files, core state, and the NMI video observer are outside this callback. The upstream checkout and every derived Lufia artifact remain archived together under `projects/lufia2/`; see README/HANDOVER for the exact clone pins and archive boundary. This is source inspection only, not a live reset or ROM test.
- Exhaustively tested Ancient Cave random-below for all 256 bounds × 256 draw bytes and the random-mean helper for all 65,025 pairs of reachable scaled bytes 0–254. Every result matches the Mode 7 product or wrapped-byte-mean formula and advances the RNG index the expected number of times. The Cave helper harness passes 130,568 checks; aggregate runner passes 50 C test harnesses plus resource smoke (51 programs total). This covers synthetic helpers only, not generator sequences or authored RNG tables.
- Exhaustively exercised all `$40` output-selector bytes 0–255: bytes 0–127 write global variables, and 128–255 write local slots through the `$BE/$C1` bases with selected context. Both local tables are seeded and destinations are checked. The battle VM harness passes 754 scenarios; the aggregate runner passes 50 C test harnesses plus resource smoke (51 programs total). Retail actor bases and authored selector usage remain open.
- Tested `$40` selector addressing at global `$7F` and local `$80/$FF`: the VM writes `$0005` to global `$7F:F50C` and seeded local destinations `$7E:0115/$7E:0313`. Fixtures seed script context `$0A13` separately from local-base choice `$0A52`. Battle VM harness passes 501 scenarios; aggregate runner passes 50 C test harnesses plus resource smoke (51 programs total). Retail actor bases and authored selectors remain open.
- Exhaustively exercised `$40`'s selected-form slice with each of 16 one-hot source bits against forms 1–6. Results match the source three-bit group formula; `$FFFF` at forms 6, 7, and 255 yields `$01`, `$00`, `$00`. The Battle VM harness passes 498 scenarios and the aggregate runner passes 50 C test harnesses plus resource smoke (51 programs total). Retail learned flags and reachable form range remain unverified.
- Added populated-slot filter cases for `$4B/$4C`: type `$03` with explicit mode `$01` increments popup count, while fixed mode `$04` rejects it. The VM harness checks parent cursor and CPU restoration. Battle VM harness passes 399 scenarios; aggregate runner passes 50 C test harnesses plus resource smoke (51 programs total). Other slot-type/mode cells and visible popup output remain open.
- Exhaustively covered all 256 `$3F` capsule-ability jump operands under synthetic ability mask `$05`: indices 1 and 3 branch; zero produces `$80`; indices 1–8 produce one-hot masks; indices 9–255 shift out to zero. Both cursor outcomes are checked. The battle VM harness passes 397 scenarios; the aggregate runner passes 51 C harnesses plus resource smoke. Authored operands and capsule records remain open.
- Completed `$3D` boundary coverage: success consumes one effect byte and returns from child `$81:895E`; no child callback hands off at `$85:B470` before consuming that byte; child unwind returns at `$85:BD57` after it; non-M8 child return hands off at `$85:BD5B`. The three-byte child-frame success, cursor positions, and state exits are synthetic. Battle VM harness passes 143 scenarios; aggregate runner passes 51 C harnesses plus resource smoke.
- Added an actual-VM `$3D` PLAY_EFFECT call fixture: effect byte `$2A` is consumed, child target `$81:895E` receives the expected three-byte frame, and a synthetic RTL return restores caller CPU state before the following end opcode (cursor `$8003`). Battle VM harness passes 140 scenarios; aggregate runner passes 51 C harnesses plus resource smoke. Rendering, assets, and retail effect IDs remain open.
- Added invalid-marker handoff cases for `$44–$46`: all reach `$85:C0D8`; `$44/$45` consume both bytes first (cursor `$8003`), while `$46` hands off after only its offset byte (cursor `$8002`), leaving the branch word unread. Script bank `$96` is retained and DBR is `$85` at the boundary. Battle VM harness passes 139 scenarios; aggregate runner passes 51 C harnesses plus resource smoke.
- Added four actual-VM `$44–$46` party-byte cases using synthetic lookup `$97:FE26[0]=1`, selected actor marker 0, and record offset 4. `$44` writes `$A5` at `$7E:14F0`; `$45` reads it into global variable 0; `$46` takes the relative `$0010` branch for zero and falls through when nonzero, consuming the branch word either way. Battle VM harness passes 136 scenarios; aggregate runner passes 51 C harnesses plus resource smoke. Invalid-marker handoff and retail data remain open.
- Added four actual-VM `$3C` EXTEND_JUMP cases with synthetic stat `$08=7`: zero is unchanged, positive `$0010→$0017`, negative `$FFF0→$FFE9`, and `$8000→$7FF9` under 16-bit modular arithmetic. It consumes no operand bytes. Battle VM harness passes 132 scenarios; aggregate runner passes 51 C harnesses plus resource smoke.
- Closed the missing `$30` nonzero-context branch: marker `$01` and context 1 select `$7E:153C` and publish synthetic result `$09`. Together with existing negative-marker and zero-context cases, all three source branches have VM coverage. Battle VM harness passes 128 scenarios; aggregate runner passes 51 C harnesses plus resource smoke.
- Continued battle-script byte-write coverage through `$27`: `$26/$27` use a synthetic byte-offset table row `$00 → $40`; both consume selector plus byte, and `$26` stores `$5A` at `$F490` while `$27` stores it at `$F48E`. Neighbor bytes stay unchanged in both fixtures. Retail table rows and authored selectors remain open. Battle VM harness passes 127 scenarios; aggregate runner passes 51 C harnesses plus resource smoke.
- Continued battle-script record-write coverage through `$25`: with synthetic selector offset `$40` and CPU D register zero, `$25` consumes two bytes, writes zero at `$F490`, and zero-extends operand `$A5` to `$00A5` at `$F492`; `$F48E` remains unchanged. Nonzero D and retail selector rows are open. Battle VM harness passes 125 scenarios; aggregate runner passes 51 C harnesses plus resource smoke.
- Continued battle-script record-write coverage through `$24`: a synthetic selector row maps selector 0 to offset `$40`; value `$1234` and byte `$A5` land at `$F48E/$F490`, with four operand bytes consumed. The selector offset is synthetic, so retail table values and authored use remain unknown. Battle VM harness passes 124 scenarios; aggregate runner passes 51 C harnesses plus resource smoke.
- Continued battle-script setup coverage through `$23`: the `$23` VM case confirms the operand word `$1234` is consumed in two bytes and modular-negated to `$EDCC` at `$F462`; `$F45A/$F464` become `$20`, while action code and `$F45C` remain unchanged. The handler's final `A=$0005` load is not an action-code store. Battle VM harness passes 123 scenarios; aggregate runner passes 51 C harnesses plus resource smoke.
- Continued battle-script setup coverage through `$21`: a synthetic boundary case confirms `$FFFF` copied to `$F45C`, modular negation of `$7FFF` to `$8001` at `$F462`, fixed `$20` fields/action `$05`, and five-byte operand consumption. The interpreter harness now passes 122 scenarios and the aggregate runner passes 51 C harnesses plus resource smoke. These remain source-execution checks; authored retail operands, exact-ROM comparison, and animation behavior are unresolved.
- Continued battle-script coverage through `$20`: `$1C` leader copy, `$1D` action-work clear, and `$1F/$20` action-record setup writes now have actual-VM boundary fixtures, bringing the interpreter harness to 121 scenarios. `$1D` clears 132 bytes in the zero-fill case; `$1F/$20` write the expected word/bytes while preserving neighbors. `$12`'s `$FFFF/3 → $FF` result remains a documented scratch-contract discrepancy. The aggregate runner passes 51 C harnesses plus resource smoke; authored action data and exact-ROM comparison remain unresolved.
- Consolidated the current battle-VM continuation in this archive: the real `$85:B452` interpreter now has 17 action-writer cases, `$42/$43` call/return paths, `$49` wait-counter zero/nonzero paths, `$4A` repeat-count 1/0 cases, `$4B/$4C` popup-mode cases, two `$4D` living-mask cases, two `$50` mask-gate cases, and three `$51/$52` result-flag cases. CALL checks `$96:FADD` lookup arithmetic and caller cursor/base/bank restoration; WAIT_COUNTER yields at `$85:BE1A`; REPEAT_FRAMES verifies 2 child calls for count 1 and 512 for byte count zero; popup modes verify fixed `$04` versus the explicit operand byte, plus one populated type `$03` accept/reject pair; LIVING_MASK checks pointer presence, down bit `$04`, side bit, and intersection with the incoming mask in both roster domains; F450_MASK checks its positive formula and negative skip; result flags test `$51`'s `$F45A` bit-0 gate and `$52`'s unconditional `$04` OR at `$7F:F4D0`. The `ShowsSlot` source predicate is fully inventoried; only type `$03` modes `$01/$04` have populated-row integration checks, and visible popup output remains unverified. A separate direct `$85:AB28` message-tick harness checks zero, decrement, and expiry at `$7E:1264`; the NMI callback-table row connecting it to polling remains unknown. Authored call records, retail table contents, native loop execution, and visible effect behavior remain open. The pinned clone, reports, harnesses, and progress notes all live under `projects/lufia2/` as the durable project home.
- Fresh workspace recheck: the aggregate runner passes 51 C harnesses plus resource smoke (52 executables). The previous workspace refresh rebuilt the configured `build/audit-linux-runtime-gl` tree, identified `Lufia2Recomp` as an x86-64 ELF with no missing shared libraries, and passed all 41 archive Python tests. These source-level helpers do not establish original-ROM/runtime validation.

- Earlier resource-index entries below were superseded by the 2026-12-31 correction: primary resource is `map_id + $3F`. The index at DP `$22` is doubled for the separate section-flags word table; the current A value remains the original map ID before adding `$3F`. Event bases use a different three-byte table at `$8F:8000`.
- Added `tools/rom_map_event_index.py`, which extracts map parameter, event base, header pointer, primary resource and optional second-section fields from a 2.5 MiB LoROM image, with optional 512-byte copier-header handling and an SHA-256 comparison to the asset's intended reference. The exact ROM is still absent under `/workspace`, so no retail rows were extracted.
- The optional second-section flags lookup uses 8-bit `ASL`/`TAX`, so its table index is `(map_id * 2) & $FF`; the extractor now preserves this wrap for IDs `$80`–`$FF`. Four synthetic tests cover address conversion, independent table domains, the `$FFFF` event sentinel, copier-header normalization and the wrap. The archive suite passed 35/35 before the audio callsite scanner was added; these tests validate parser mechanics only, not retail data.
- The audio audit now records 11 world-scene child calls to `$86:D378` and their eight distinct A values. `tools/world_sound_wrapper_callsites.py` reproduces the inventory and has a fixture test for immediate numeric loads and same-file named constants. Full archive Python suite after this addition: 36/36 passed; authored scene reachability and SPC output remain open.
- Refreshed the cached Release host with `cmake --build build/audit-linux-runtime-gl --parallel 3`; it completed successfully and the executable remains an x86-64 ELF with no unresolved shared-library dependency. The aggregate runner now passes 47 strict-warning C harnesses plus `resource_codec_smoke.c`. CTest still reports no registered tests. This is build/helper verification only; the original game was not run and the exact ROM remains absent.
- Extracted the 256-word battle-effect dispatch table at `$81:8C5C` from the checked-in USA listing. It has 136 distinct destinations; 99 IDs enter the `$81:8C5A` self-branch, and ID `$70` joins to `$81:9E13` (`Lufia2BattleEffectSendSoundCommand`). Ten destinations lack function-metadata joins, but all lie in type-0 code-omitted runs (nine in run 220, one in run 222). Across the 136 unique destinations, assembled listing bytes classify nine as BRK entrypoints and two as BRA -2 self-branches (`$81:8C5A` fallback and `$81:A1CA`); the remaining 125 join to named function metadata. The unresolved table IDs are `$24–$26`, `$29–$2B`, `$32`, `$35`, `$40–$4F`, `$58`, `$86`, `$8A–$8D`, and `$92–$93`. These bytes have not been independently compared with the retail ROM, and authored-stream reachability/semantics remain open.

Updated 2026-12-30. This is a source audit and reconstruction archive, not a claim that Lufia II has been fully decompiled or that a 1:1 PC port is complete.

## What is actually in scope

The authoritative home for all durable Lufia findings and work products is this `projects/lufia2/` directory. The pinned source clone is kept as `upstream/Lufia2SNESRecomp`; research, tools, tests, patches, and progress notes sit alongside it. The separate workspace clone and scratch binaries are caches, not independent project state. The latest consolidation check is recorded in [HANDOVER.md](HANDOVER.md).

The checked-out project is `Cellenseres/Lufia2SNESRecomp`, a recompilation/runtime project with the standalone `Lufia2Decomp` and `snesrecomp-platform` submodules pinned in [SOURCE_BASIS.md](SOURCE_BASIS.md). It contains a large set of native semantic routines, emulator/platform code, UI and widescreen assets, and documentation. This is the cloned technical basis currently available to continue from.

It is not a recovered original C source tree. SNES behavior comes from 65816 code and data represented in the project/decompilation; source-level C names and comments are reconstruction interpretations. The checkout does not contain the commercial ROM, and this continuation did not inspect the uploaded ROM blob.

## Confirmed progress from the source checkout and carried notes

- The root and two submodule revisions are recorded in [SOURCE_BASIS.md](SOURCE_BASIS.md).
- Existing project documentation includes a native runtime audit, verification notes, rendering runtime notes, settings, capture notes, a function index, memory map, architecture overview, SPC driver documentation, and decompilation status.
- World-map and area coverage is now partially documented in [the resource/room report](research/world-map-resource-and-room-data-inventory.md): resource-row binding, bank-$7F tile/block upload, streamed rows/columns, region/entry consumers, map resource selection and transition records. The checked-in L2RD v6 widescreen asset has 98 map metadata entries and a verified internal CRC; its embedded intended ROM hash has not been checked against a ROM file. The report links a small inventory tool. These metadata are not a full map or room catalog.
- The host widescreen path now has a traced runtime map-ID conversion: `$05AC == 0` is the overworld bypass; otherwise metadata key is runtime ID minus one and is compared exactly. Existing L2RD keys are 1–74 and 85–236 (no key 0), so runtime ID 1 has no metadata row. Retail mapping and intent remain unverified without the exact ROM; this is not classified as a defect.
- The pinned `ENHANCEMENTS.md` describes an older L2RD v5/76-map inventory and calls `0x0D` (Foomy Woods) the missing key; the checked-in v6 asset has 98 rows and includes key `0x0D`. This is a confirmed documentation/version mismatch; the exact retail location pairing remains unverified.
- The v6 inventory now records each BG1/BG2 fill mode and source-cell/block values, plus extension and repeat settings. Key `0x0D` has zero sparse patches but both layers source fill from cell `(0,0)`, so the data row still changes edge rendering. The enhanced validator parses all 2,706 paint records and its 23 Python tests pass.
- The 98 L2RD headers use no explicit-block fill or `EXTEND_VISIBLE`; BG1/BG2 source-cell fill counts are 97/96, and each layer uses `EXTEND_FILL` on 65 maps and `EXTEND_MAP` on 33. Repeat-step counts and renderer branch semantics are recorded in the world-map report. These counts describe host metadata only.
- The world-map special encounter gate was rechecked against `$80:8299`: its bound-100 result is the high byte of an 8×8 product, hence 0–99; the compare immediate is decimal 40 (`$28`), not hex `$40`. The report now records rejected `$28..$63` and accepted `$00..$27`; because scaling is `floor(byte × 100 / 256)`, that is 103/256 raw-byte inputs rather than exactly 40%.
- The special encounter group lookup is now bounded to indices 0–14 (`$7E:9DC7..$7E:9DD5`): its clamped level base ranges 0–9 and the scaled random offset ranges 0–5. The source does not expose the table bytes here. The scripted-battle text opcode `$CC` reads the copied `$7F:D4F7` candidate under a zero guard and compares it against `$0B62+X` before updating `$0B62`. The `$0BBB` party-level label has a second source-level consumer at scripted battle command `$80:B909`, which copies it to `$7F:D4F7`; no direct constant-address writer was found in the pinned native C.
- Equipment modifier item words at `$1E..$2A` now map by ordinal to party accumulators `$86..$92` and derived consumers `$29,$2B,$2D,$2F,$31,$33,$35`. Their direct source readers are inventoried: full-vector rebuild/preview consumers and the `$82:BB6E` two-word weighted score pair. The synthetic harness passes 64 checks for sums/wrap, width handoff, six-slot iteration, empty-slot skips, item-ID masking, child-driven item loads, and preview prepare/add/subtract arithmetic. Ordinal 5 contributes to confirmed Agility `$33`; the other semantic names and actual item values remain open.
- The unequip source path now has a separate 14-check synthetic fixture: insertion into an empty slot, merge into an existing quantity-4 stack, rejection at quantity 99, and rejection when all 96 slots are occupied. Failure cases preserve equipment/inventory and skip empty-slot lookup as appropriate. It does not supply original item tables. All 34 archived synthetic C harnesses pass with strict compiler warnings enabled.
- The equipment transfer fixture now passes 30 checks across `$82:F925` and `$82:F97D`: it covers selected-stack decrement/removal, old-item stack merge/free-slot return/direct swap, shop replacement with empty/existing/full inventory routes, and state preservation on capacity failures. All 34 harnesses pass with strict warnings enabled.
- The `$66` equipment-record cross-system scan found the Ancient Cave entry writer: it carries qualifying blue equipment from up to four active party records, appends the packed item to the Cave carry list, and writes `$0200 | 9-bit ID` at the source equipment offset before snapshotting. Save pack/unpack serializes the `$66..$85` party-record span; battle attack setup reads the first equipment word. These are distinct from ordinary menu transfers; computed/LLE paths remain unproven.
- A 19-check fixture now runs `$82:FD15` with the actual packed-count increment routine: all six equipment words clear, and IDs 5, 9, 7 plus two empty ID-zero slots produce the expected packed counter bytes. This confirms literal source behavior, not the player-facing purpose of ID-zero counter changes. The full strict-warning runner passes all 35 C harnesses.
- The packed four-bit counter's five direct increment contexts are now joined with exact A/X inputs: shop sale quantity, discarded inventory stack quantity, one item for equipment discard, one per slot during clear-all, and one on the gated Capsule-feed route. Only the sale path has a confirmed mode-3 stock interpretation; the purpose of the other writers remains unknown.
- The Capsule-feed counter gate is now joined to `$82:C647`: its carry-set route means the item is neither ID `$35` nor that Capsule's table-selected reversion food. Only that route tests item-record bit `$80` at `+$0E`; clear adds one to the packed counter, set skips only the counter update, and both continue through food-tier selection. The bit's authored meaning and the counter's feeding purpose remain unknown.
- The 233-byte `$FF` fill at `$7F:F080..$7F:F168` is now attributed to the list-index-6 path in `$82:A432`'s main-menu input helper, not `$82:A4BE`'s separate selected-item inline-table dispatcher. The gated shortcut indices also add five items, add spells to member IDs `0,4,1,3,6`, credit 10,000 gold, and change scene mode. `$7E:057C` is toggled by a second-pad input in field developer controls, cleared during boot/runtime-default setup, and gates field, map, controller and capsule routes. Its user-facing labels and exact retail reachability remain unknown; see [the shared control-gate report](research/shared-wram-057c-control-gate.md).
- The seven party base-growth accumulators are now joined through `MemberFinish` to stored offsets `$51,$53,$55,$57,$59,$5B,$5D` and, in that order, to derived outputs `$25,$27,$2D,$2F,$31,$33,$35`. Maximum HP/MP are confirmed at `$25/$27`; `$33` is confirmed as Agility by `TARGET_AGILITY` in menu-target eligibility and is capped at 199.
- Party derived-stat consumers confirm record offsets `$25/$27` are maximum HP/MP: restore paths copy them into current HP/MP, and the character summary compares current HP with `$25`. Other derived fields remain unnamed by the inspected source.
- The battle recovery scan now records a concrete register consequence: if the `$20` status is present and its roll misses, the returned 0–6 random byte makes the later `$10`/`$08` `BIT` tests both false; those rolls are skipped. The success/message-return route remains open.
- Added and ran an exhaustive synthetic check of `$80:8299`: all 65,280 bound/input-byte pairs matched the high-byte product, consumed exactly one draw, and restored CPU stack/width state; the bound-100 / output-below-40 predicate accepted 103/256 raw bytes, while bound 7 yields battle recovery result 4 for 36/256 raw bytes. The aggregate run now passes 30 `*_test.c` harnesses plus the resource-codec smoke program (31 executables total); the check does not validate retail RNG data or multiplier timing.
- The special world-map encounter condition shares `$7E:09E1/$09E0` with vehicle activation/movement state. Vehicle activation sets `$09E1=$FF`, vehicle restore clears it, and `$09E0` is used as a song-table index by the vehicle path but as an encounter rejection lock by the special branch. The reports now record this alias and keep the actual authored mode/table meaning unresolved.
- The source paths mapped in this continuation include graphics PPU capture/offload, host settings and resets, original save/SRAM records, capsule progression, Ancient Cave generation, and startup/frame/interrupt ownership. Each is in a separate research report linked from the [archive index](README.md). The Arek/Daos report now distinguishes the title-logo `IntroNmi` from the narrative opening and maps Daos Shrine resources `0x126–0x12A` separately from unrelated shrine graphics repair assets; none of those port/import references proves an additional Arek scene or rules one out in the original ROM.
- Earlier notes carried in the conversation describe actor/object script lifecycle dispatch, pending object records, map object condition checks, and sound command/SPC transfer boundaries. Those notes are preserved as scoped research reports. They do not prove every opcode, caller, or runtime path.
- Host settings and reset behavior are now mapped at source level: config initialization/persistence is separate from console reset; Ctrl+R loads a power-on snapshot and preserves SRAM. The generic launcher's Restore Defaults button is gated by a non-null `default_settings` pointer, which Lufia's zero-initialized game-info does not set; its Lufia-specific reset hooks therefore are not reachable through that button in this configuration. `config.ini` and `platform.ini` are default-created only when absent. The exact first-run template is documented in the host-settings report (OpenGL, CleanHD/2x, VSync on, and listed launcher/gamepad/keymap defaults); an existing file is never replaced by that creation path. Lufia passes literal `config.ini` to the generic and local readers; its own CLI does not implement `--config`, and a separate following path is treated as the positional ROM.
- Original game save handling is mapped through the four 2 KiB SRAM records, read/decrypt, write/encrypt, checksum, validation, clear paths, and the 18-byte menu preview byte contract. `$80:91D3` resolves file indices to bank-$70 bases `$0000/$0800/$1000/$1800`; fixed accesses to `$70:0000` read the first byte of slot 0, which title-selection and save-write code also use as the source for persisted selection/header bits. Writes to slots 1–3 copy that byte's low nibble to their own header. The bits `$02/$03` transfer through `$1559`, but that WRAM byte is context-reused: title save-menu mode 0 uses it for initial cursor row/style lookup, and the first scene-actor rebuild on the traced new-session path resets all 32 object-kind slots to `$FF` before field-loop entry. It does not survive in object-kind slot 0 on that path. The USA listing references a style table at `$82:EF AF` but omits the six-byte region through `$82:EF B4`; three 16-bit entries are only a layout hypothesis. The code has no visible index clamp, so value 3's table read remains unresolved. Direct writers now distinguish normal menu slot-index replacement of bits 0/1, alternate-display setting of bits 2/3, a diagnostic menu's same low-bit update, the boot-time temporary SRAM mirror check, and erase followed by `$F0` empty-header writes. The diagnostic runtime reachability and boot-failure hardware behavior remain open; authored bit meanings remain unknown. Host battery SRAM and emulator savestate slots are documented as distinct layers; real-record compatibility remains untested. The `0x0435`-byte payload tail at `$7E:3BC8` is now mapped to its field-state/item-count copies, seven party records, capsule record, and two saved tails; party six-bit compression and its `$3F` to `$FF` sentinel are identified. Full semantic labels and remaining cursor details are open. Direct write accounting resolves 61 bytes per party and 23 capsule bytes, but leaves 36 bytes of the declared `$0435` checksum span with no identified writer; the pack and restore routines checksum-cover but neither directly writes nor consumes this span. The shared buffer can preserve prior decrypted bytes on a continuation save; the clear-slot path zeroes the full 2 KiB buffer. Pinned PC cold `SnesInit` zeroes all WRAM, so the buffer starts zero on that path; exhaustive pre-save writes through unbound paths remain unverified. The host layer is now traced further: migration is attempted twice during Lufia startup, existing `saves/save.srm` suppresses legacy copy, and normal shutdown uses direct-write `RtlWriteSram`; the dependency's sync/temp/backup `RtlTryWriteSram` is not the desktop call path. The full failure-path evidence and caveats are in the save report. A synthetic 41-check harness also confirms all 36 bytes at offsets `$411..$434` affect the checksum and the routine preserves A/X/Y/DBR/stack; their writer and meaning remain unknown.
- Capsule saved fields, table-driven progression, food/form transitions, ability masks, and save bit packing are mapped at source level. The [capsule data and feeding report](research/capsule-monster-data-growth-and-feeding.md) traces selected-item handling, special-form validation or normal tier selection, branch-specific quantity subtraction, amount lookup, and per-Capsule food-unit meter. Source consumers also separate the per-ID form-state, mapped form, and selected/menu form; adjacent table bases bound several layouts but not the threshold count or data values. Full menu/particle caller order and ROM/runtime verification remain open. [Capsule battle participation](research/capsule-monster-battle-link-and-turn.md) distinguishes `$0A7F` caller-context state and producer sites (default/reset/menu/session; capsule mode checks and battle `$FF` absent gate), `$0A6C` battle record pointer, `$0A88` character/action pointer, turn-status gate, and experience path. Complete action/target behavior remains open.
- Capsule combat now has a second bounded source trace in [the turn/action routing report](research/capsule-turn-queue-and-action-routing.md): queue eligibility, actor marker `$10`, three-byte priority insertion, turn-record selection through `$85:CDFA` (bit index 4, table entry `$85:9EEC + 8`), action-type dispatch, the Capsule handler guard, and `$97:F63B`'s low-byte message/high-byte action-effect use. The selected table word, 12-byte record contents and producer, parameter reachability, text IDs, effect-ID meanings, target/effect contract, formulas, random draws, and runtime validation remain open.
- Ancient Cave floor generation, grid/header layout, random helper arithmetic, item filtering, entry/exit blue-item carry, and defeat reset are mapped from source. Exact table data and deterministic original-runtime reproduction remain open.
- Desktop initialization order, first reset-vector run, NMI/resume boundary, and host frame loop are now mapped at source level. Exact boot/runtime behavior across all build variants remains open.
- The field-menu item-use path is now partially mapped in [the item-use report](research/item-use-and-consumption-flow.md): context flag gates, zero/nonzero effect branches, target check, application, one-unit consumption, and reverse-order stack search are documented. Relative menu item/spell and battle item/equipment script addressing now links to the shared $85:B452 battle VM. Native opcode families and LLE fallback boundary are mapped; the opcode ledger now separates 80 explicit IDs, five unannotated handler constants, and eight IDs without named constants from the historical route count; exact ROM table mapping and item-script data/runtime fixtures remain open.
- The selected inventory discard path `$82:FC1F` now has an archived 19-check synthetic harness at [item_inventory_discard_test.c](tools/item_inventory_discard_test.c). Against the pinned decomp library, it validates the protected-item `$20` flag, 16-bit slot clear, per-item packed-counter update and saturation, empty-slot rejection, and stack restoration. This covers the modeled source path only; original-ROM/runtime parity remains unverified.
- The shop-sell path `$82:DEA4` now also has an 8-check synthetic harness at [item_shop_sell_lock_test.c](tools/item_shop_sell_lock_test.c), covering `$20` refusal, packed-slot preservation, empty-slot refusal, and stack restoration. The allowed interactive sale path remains outside this small fixture.
- The direct item-record flag gates are now consolidated in [item-record-flag-consumers.md](research/item-record-flag-consumers.md): `$20` blocks selling/discarding; `$40/$01` gate item-use routes by context; `$02` gates shop paths that count equipped copies and prepare equipment previews; and `$08` is tested by the equipped-item predicate. Those are caller effects, not a fully decoded flag schema; record values and the remaining meanings are still open.
- The item loader and record representation are partially mapped in [the item record report](research/item-record-layout-and-loader.md): 9 direct bytes, 4 masks controlling up to 32 decoded words, 9-bit ID lookup, name stride, and source-backed field consumers. Full field semantics and item data values remain open.
- Equipment mutation is now partially mapped in [the transfer report](research/equipment-inventory-transfer-paths.md): equip, replace, swap, unequip, inventory-capacity failure ordering, discard-lock check, and stat-refresh callers. The inventory ID/quantity fields and 99-item stack cap are mapped, along with one saved 4-bit counter per item ID (two item counters per byte, cap 15). The counter is used as mode-3 shop stock and to build a nonzero-count shop list; the reason equipment removal, discard, and Capsule paths increment it remains open. Strongest-item score arithmetic and equal-score ordering are mapped, but human-readable score meanings and pointer-table contents remain open. Item class bit selection, member-mask intersection, row eligibility, and the zero-mask nontermination case are now mapped; concrete mask meanings still need item data/runtime confirmation. Source mechanics for limit checks, empty-slot scans, and stack subtraction are now mapped.
- Equipment modifier flow is now partially mapped in [the equipment report](research/party-equipment-modifier-rebuild.md): six member slots, seven 16-bit item modifier words, all-record and active-party rebuild ordering, and the separate comparison preview region. Explicit equip/replace/unequip/discard/strongest-item callers and their refresh timing are documented in [the transfer report](research/equipment-inventory-transfer-paths.md); indirect writes, exact modifier names/data, and ROM/runtime confirmation remain open.
- Party, field actor and battle roster capacities are distinguished in [the roster report](research/party-field-actor-and-battle-roster-capacities.md): active menu/battle party capacity 4, equipment stat traversal of 7 records, five scanned field scene actor-ID slots, a separate five-byte follower trail, 40 shared actor slots, a separate capsule pointer, and six enemy pointer slots. Text add/remove commands operate on the five scene slots; their relationship to four menu/battle records remains open.
- Party progression is partially mapped in [the level report](research/party-level-thresholds-and-stat-growth.md): per-member fixed-point experience thresholds, level-check flow, seven random-scale calls with slot 5 overwritten (six effective random gains), cap limiting, and derived-stat refresh. [Base and derived stat arithmetic](research/party-base-and-derived-stat-calculation.md) records the table stride, seven base accumulators, modifier sums, one cap, and override words. Table bytes, semantic stat labels, and original-ROM fixtures remain open. The level-threshold harness now passes 795 synthetic checks: all encoded levels `$62..$FF` yield `$98967F`, tested X/DBR/stack are restored, and a synthetic level-1 start-step fixture yields 10. These do not validate original growth tables or reachability. A separate 16-check stat-growth harness confirms the Y=6..0 loop makes seven random-scale calls before slot 5 is zeroed, and checks cap/zero handling plus the synthetic BRK boundary; its child outputs are fixtures. A separate 24-check level-up harness confirms threshold-cache mismatch returns 2, one-below-cap returns 0, cap equality at level `$62` increments to `$63` and refreshes the cache, and max level `$63` does not increment. The battle-results caller retries the one-level operation while carry is set, requests sound `$44`, then consumes nonzero gain bytes `$0A38..$0A3E` for acknowledgement-gated result lines.
- The battle script VM is documented in [the VM routing report](research/battle-script-vm-and-item-script-routing.md), [opcode ledger](research/battle-script-opcode-ledger.md), and new [listing-table join](research/battle-opcode-table-listing-and-handler-join.md): the 93 words in the pinned USA listing map to 85 named handler targets and eight BRK targets, and all 85 named targets have current C switch cases. This does not independently verify the listing against the absent exact ROM or establish authored script reachability; individual cases can still hand off internally.
- The previously unknown RNG subsystem is now partially mapped in [the RNG report](research/random-generator-state-and-callsites.md): 55-byte table seed/refill and wrap rules, multiplier scaling, guarded boot seed, major caller families, and separate Ancient Cave and battle-drift paths. Original-ROM output fixtures and a complete semantic callsite inventory remain open.
- The spell subsystem is partially mapped in [the spell report](research/spell-learning-field-use-and-data-contract.md): bank-$95 record lookup, per-member 36-slot learn lists and eligibility checks, and a stable in-place two-group menu partition by record bit `$40`. The member-switch path resolves `WRAM_MENU_SPELL_MEMBER` through `$82:9971` and sets DP `$2A` to that member's record `+$96`; first-open setup and whether every sort entry uses that path remain open. Field-use cost/flag/target/script ordering, separate MP deduction, and battle-script entry are also mapped. Table bytes, effect-script catalog, and original-ROM runtime verification remain open.
- Field dialogue/text control is now partially documented in [the text VM report](research/field-dialogue-text-vm-and-cursor.md): per-map eight-byte scene-record selection, facing interaction probe through point record into a scheduled event slot, event-VM scene-control operand through keyed record lookup into text-pointer installation; it also maps banked script pointers, byte classification, opcode-table dispatch, subscript and return flow, choice target selection, dictionary-pointer lookup and pre-measurement, glyph upload and print pacing. Actual text, per-NPC target records, full opcode semantics, and ROM/runtime confirmation remain open.
- The field-event interpreter is now documented in [the field-event VM report](research/field-event-vm-execution-and-pointer-contract.md): banked byte/word reads, opcode-table dispatch, eight event slots, WAIT/END behavior, variable operands, relative GOTO, and execution-budget handoff. [The trigger-to-slot report](research/field-trigger-to-event-slot-path.md) adds the field update order, contact scan, pending-event gates, and slot initialization. [The list/condition report](research/field-event-list-and-condition-records.md) maps the source-level 8-bit key/16-bit relative target list shape and condition dispatch loop. [Map-ID to event-block mapping](research/map-id-to-field-event-block.md) documents the separate per-map event-base table and 10-byte header-record attribute publish path. [Map object record analysis](research/map-object-records-and-runtime-slots.md) distinguishes those records from the 3-byte pending-position list and two placement/shape lists, all using the shared $7E:F000 work window in different phases. A specific consumer now confirms map-record byte 8 bit 4 gates one object-actor reaction path; the separate opcode-controlled object-state bitmap has a bit-index lookup but broader bit meanings remain open. [Map-change event reset scope](research/map-change-field-event-reset-scope.md) records the map install call order, exact WRAM ranges cleared by $83:B581, the TDC/D-register dependency, and the distinct text-opcode-$AA and field-save transfer for script flags D100-D103. Session setup separately TDC-initializes the eight timer bytes; this is not generalized to ordinary map changes. Higher flag-ID semantics and full slot lifecycle remain open. The central reset/timer/save-transfer instruction sequences were cross-checked against the cloned `recomp/program/usa.asm` listing, not against a fresh ROM dump. The listing has no $8F section, so it does not supply the map-specific `$8F:8000` table bytes. The [Arek/Daos inventory](research/arek-daos-evidence-inventory.md) finds shrine-map/asset evidence but no readable source evidence of a further Arek story appearance or secret trigger; compressed ROM data is not covered by that search. This is source-level coverage only; ROM table/data verification and complete event-to-map linkage remain open.
- Battle source paths are partially mapped across separate reports: [encounter/turn flow and outcome](research/battle-encounters-turn-order-and-outcome.md), [target HP/MP/stat/status application](research/battle-target-action-hp-mp-and-status.md), [actor markers and record-pointer slots](research/battle-battler-identities-and-record-pointers.md), [script action requests](research/battle-script-action-requests.md), and [enemy rewards and drops](research/battle-enemy-rewards-exp-gold-and-drops.md). Findings cover encounter generation, target-count scaling, standard attack setup, status ticks, dispatch, reward accumulation and distribution. They remain bounded source evidence, not full battle coverage.
- Field movement and collision are partially mapped: fine-position math, occupancy, directional masks, height probes, vehicle fallback, object/script push, listed-actor steps, actor-to-point movement with bank-$91 secondary-script install, and primary opcodes `$11/$2E` for listed-point approach and target/blocked-event dispatch. Exact script rows, complete flag meaning, authored map/event records, caller/runtime composition, and ROM-backed cases remain open.
- The item-reward overflow route is now traced through its cursor setup: `$82:9D55` loads cursor-grid ID `$E0`; `$82:89C4` reaches `$82:891E`, which reads the row-count byte from `$A6:F518+$E0+3` into `$14F7+X`. Since `$14ED` starts at row 1 and shared input bounds rows by that count, row 4 needs a count of at least 5. The authored layout byte is absent, so the possible discard route is still not proven reachable. Details and branch caveats are in [the field input/reward report](research/field-player-input-to-movement.md).
- The two item `$20` tests in that path are distinct: `$82:B104` checks bit `$20` of item-record byte 0 returned by `$81:F194`; cross-callers show the same bit blocks sale and equipment discard, and the Ancient Cave collector names it `ITEM_FLAG_EXCLUDED` and skips marked records. `$82:FC1F` checks bit `$20` at full-record offset `$0D`, named `INVENTORY_NO_DISCARD`. These source labels do not establish which authored items carry the bit or their visible descriptions.
- The first item-record byte now has a partial consumer ledger in the field/item report: `$02` is Ancient-Cave field usability, `$08` is the equipment-slot test, `$20` is Cave exclusion plus sale/discard protection and a special row attribute, while `$01/$40` participate in separate row-attribute branches. The bits are source-consumer facts, not a complete schema; record values and the UI meanings of draw attributes are unavailable.
- Inventory discard and shop stock now share a mapped saved per-item counter: `$82:FC1F` supplies selected stack quantity to `$82:FC97`, which adds at most 15 and saturates the nibble before 16-bit `STZ` clears the full packed inventory word. `$82:FC7D` reads that nibble, `$82:E433` builds a nonzero-count shop list, mode-3 purchase preparation limits purchases from that stock, and successful mode-3 transactions decrement it. Other increment callers (equipment removal, discard, and a gated Capsule path) still need intent/transaction analysis. Main-menu list index 6 also writes `$FF` over `$7F:F080..$7F:F168` (233 bytes), short of the full 256-byte save span; that write's purpose and user-facing label are unknown. The strict-C11 helper harness now passes 19 synthetic checks, including ID-zero read/write asymmetry and list construction; the underflow case does not establish a reachable game input. See [the shop-flow report](research/item-packed-count-shop-flow.md) and [README](README.md).
- Current validation: the incremental `cmake --build build/linux --parallel 2` succeeds in the separate workspace cache at the same pinned upstream revision. CTest reports no registered tests. The archive's Python utility suite passes all 9 tests (`python3 -m unittest discover -s projects/lufia2/tools -p 'test_*.py' -v`); these cover opcode/room inventory tools. The synthetic action-message harness passes 10 checks: seven parser/dictionary/remap cases and three formatter cases for one-line pad, newline row pad/final pad, and control+payload column accounting. It verifies output bounds, NUL/sentinel, and CPU/stack restoration. The bus uses immediate multiplication and separate synthetic formatter source/output buffers; this does not establish SNES timing, the original caller layout, or ROM text. A fresh configure completed decomp manifest/CFG analysis but stopped at missing OpenGL development libraries after using SDL's headless configuration flag. See [SOURCE_BASIS.md](SOURCE_BASIS.md).

On 2026-12-30, refreshed checks against the archived source: a clean configure and full `lufia2_decomp` static-library build succeeded; the existing full host executable rebuilt successfully and has no missing shared libraries; all 35 strict-warning C synthetic harnesses passed; all 23 Python utility tests passed. CTest still reports no registered tests. These checks cover source-defined logic and synthetic fixtures, not original ROM data or full gameplay. Exact commands and artifact limits are in [SOURCE_BASIS.md](SOURCE_BASIS.md).

- The field-script flag save path is now traced end to end in [the reset report](research/map-change-field-event-reset-scope.md): save-game call order captures D100-D103 into the 2-KiB work buffer, packs the record/checksum, then writes/encrypts the selected SRAM file; load reverses the path. This is pinned-source evidence only; there is still no fresh ROM or real-save runtime comparison.

## Current blockers to stronger completeness claims

1. The exact US ROM is absent from the present workspace, so ROM hash, raw asset extraction, and ROM-to-source comparisons cannot be independently repeated here.

Latest host validation: a clean SDL headless configure and full `Lufia2Recomp` build succeeded after explicitly passing CMake the installed versioned `libOpenGL.so.0`, `libGLX.so.0`, and `libGL.so.1` paths plus `OpenGL_GL_PREFERENCE=LEGACY`. The native analyzer processed 34 roots / 1,552 exact variants / 100,980 edges and emitted 1,543 AOT / 9 LLE variants. The x86-64 executable links with no missing shared libraries. CTest reports no registered tests, and no ROM runtime check was possible because the ROM is absent. Exact configure/build commands and the GLVND link-target detail are in [SOURCE_BASIS.md](SOURCE_BASIS.md).
2. Runtime behavior is only covered where tests/replays and fixtures exist. Prior notes are not a substitute for re-running those artifacts.
3. Full map/event, dialogue, battle, item, save, RNG, sound, and graphics coverage is not yet demonstrated. Capsule, Ancient Cave, and movement/collision are partially mapped but lack complete catalogs and independent ROM runtime validation. Use [COVERAGE.md](COVERAGE.md) as the conservative ledger.
4. Some paths depend on live PPU/APU state, caller context, or unavailable asset payloads. Keep these classified as unknown until evidence closes the gap.

## Working rules

For each next subsystem, state the exact source revision/files and evidence; classify conclusions as confirmed, inferred, or unknown; preserve original 65816 width, flags, ordering, and memory effects; add no guessed original values; and record the smallest reproducible build/test result. Do not equate function inventory size, an emulator build, or a successful sample replay with whole-game completeness.


## Event VM bounded source audit

The existing event VM report includes the dispatch-budget audit: 174 distinct IDs are explicitly named or ranged in opcode comments in the pinned source enum, `$80:E5A4` is indexed by `opcode*2`, and a weighted 4096 per-tick budget can hand off at `$80:CC3F`. An earlier count of 155 omitted the expansion of the END and point-arithmetic ID ranges. Heavy opcode families add 63 or 255 units. This is source-comment coverage only; full ROM table values, every operand contract, event data joins, and reachability remain open.

A targeted follow-up checked the pinned USA listing and decomp metadata/docs/source for the 17 handler constants lacking byte-ID comments. The game-data run map places `$80:E5A4` inside `tables.dat`; its remaining table-type run has capacity for 191 word slots. Subtracting the 174 annotated IDs leaves 17 candidate IDs (`06 0B 0E 1A 1F 7A 8C–92 A8 B9 BB BE`), equal in count to unannotated handler constants. This is a structural inference only; absent pointer bytes prevent pairing candidates to handlers or proving actual table extent/reachability. See [the evidence-boundary report](research/event-opcode-unannotated-handler-routing.md) and [the candidate-span tool](tools/event_opcode_data_span.py).

## Text VM interpreter pass

Expanded the dialogue report with byte-class thresholds, the `$80:CA14` indexed command dispatch, subscript/pointer-bank handling, glyph-to-VRAM upload and delay order, and choice/variable branching. Coverage is still source-only: the exact US-ROM text/command tables and concrete NPC dialogue graph were not examined. This pass used no ROM and ran no build/tests/emulator.

Mapped the pinned `scripts/text_tool.py` export surface and its dependencies in [the text-data report](research/text-data-catalog-and-export-pipeline.md): nine statically sized name/label tables, metadata for 112 unique US menu roots, and a 242-scene extraction loop. `text_strings.json` contains addresses and usage kinds, not text bytes; exact strings and per-scene runs are read from first-start `gamedata`, which is absent in this workspace. The report records this as a precise data boundary, not a closed dialogue catalog.

Followed the host's first-start data path through `LoadVerifiedRom` and `Lufia2GameDataExport`: the US input is size- and SHA-1-allowlisted (expected source SHA-1 recorded in the report), the image is split into six CRC-checked L2GD files, and the packed layout covers `0x2804C8` bytes with code runs omitted. Added `tools/gamedata_run_inventory.py` and regression tests; the report records per-type run and serialized-byte counts. No source-run table values or actual ROM-derived data were inferred.

The new inventory validates all 1,237 packed runs sum to `0x2804C8`; its three focused parser tests passed and the full Python suite reached 26 tests. The event-span tool then added five candidate-domain cases; the latest full Python run passes 31 tests. These are source-layout checks only; they do not validate any ROM digest or exported file payload.

## Enemy action decision pipeline boundary

The battle queue's randomized priority determines when an enemy is scheduled. At execution, `$81:B1C9` resolves a per-battler script offset from record `+$4A` and character key at `+$50`, or uses the bank-$85 fallback `$EF20`; `$81:FAC9` enters the `$85:B452` VM. VM handlers can write action-code/argument requests at `$7F:F454/$7F:F456`. This confirms the queue and action-selection path are separate, but the per-enemy scripts, bank-$96 table bytes, fallback contents, and complete choice policy remain unknown. The `$7F:F5A6` staging-array producer gap is separate. Source/listing audit only; no ROM/runtime validation in this pass. See [battle report](research/battle-encounters-turn-order-and-outcome.md) and [action-request report](research/battle-script-action-requests.md).

The target-action source-pointer audit also bounds `$85:CE21` as the direct recovered-C caller of `$85:CE6F`: it does not assign DP `$B5..$B7`, so the 136-byte action source remains inherited/unknown at that boundary. The separate 12-byte action and turn copies through `$B8` and `$B5` do not establish its producer. See [target-action report](research/battle-target-action-hp-mp-and-status.md).

The battle-script VM's direct `$7F:F454/$7F:F456` action-request writers are now fully enumerated within `battle_script.c`: 14 opcodes write action codes, with each argument path and write width recorded. This does not establish which opcode streams occur in original battle scripts or cover indirect writers outside that file. See [action-request report](research/battle-script-action-requests.md).

The consumer boundary is also mapped: opcode `$01` calls `$81:A832`, which saves the action-work span, re-resolves target mask `$F450`, then reads `$F454 & $1F` and dispatches through `$81:A867`. Handler paths read `$F456` as a byte or word. The checked-in USA listing at `$81:A867` provides all 32 table words; an inventory joins every index to one of 18 named handlers. Retail-ROM comparison and authored type occurrence remain open; see [action-type table](research/battle-action-type-dispatch-table.md).

Party action staging independently confirms that type/parameter fields at `$1B83/$1B85` copy to selected-record offsets `+6/+8`, matching dispatcher field offsets `$F454/$F456`. The exact long-pointer initialization connecting that selected record to dispatcher work remains unverified. Source-defined party type codes now join to the `$81:A867` listing table: attack, begin spell, begin item, defend, and IP. See [action-request report](research/battle-script-action-requests.md).

At `$81:A79A`, a party actor with status bit `$10` is explicitly assigned dispatch type `$0F` and skips the normal action-record reload before `$81:A832`. The USA listing table maps `$0F` to `Lufia2BattleFollowupAction`; exact caller context and full behavior remain open. See [action-type table](research/battle-action-type-dispatch-table.md).

## Latest bounded field audit

The new trigger/condition report records source-defined interaction point-record structure, the selector-byte-to-event-start path, position-event selector entry, a distinct rectangle-search helper, and event conditions over leader positions, map cells and object lists. This improves the field trigger execution model but does not close the data side: exact ROM point/event/scene records, their loaders, concrete NPC and map joins, full operands and reachability still require data evidence. No ROM-byte read, build, test, or runtime work occurred in this pass.

## Latest map-data staging finding

Follow-up on the Object-VM push branch: the header byte `+5 >= 2` path resolves a pending slot by matching probe X/Y, derives `key-$10`, and calls the field push handler. The handler applies secondary-probe and map/ground checks (attribute bit `$80`, cell values `$01/$09`, tile-height equality); only its allowed path performs actor claim/update work. It returns normally after a denied move, and the caller proceeds without reading a distinct success flag. These conditions are source facts; gameplay labels and authored-map reachability remain unknown. Details: [map object records](research/map-object-records-and-runtime-slots.md).

The adjacent object-record transition is also bounded: header byte `+6` optionally spawns an actor; header byte `+9` optionally routes a placed-object update. A found pending slot is invalidated when header bytes `+7 OR +8 == 0`; the update sequence copies and renders object tiles, adjusts object height, refreshes attributes, and clears occupancy bit `$08`. Concrete records and ROM-backed reachability remain open in the same report.

The pending-list offset contract is now source-mapped: `$7E:F028` feeds a 16-bit X offset to the 3-byte `slot/X/Y` scan at `$7E:F000 + X`, and map install invokes that initializer at `$83:B575`. The map-header loader is the candidate source of the bytes, but concrete map values, copy length and buffer lifetime remain unverified.

Consumer inventory for maprecord bytes 7/8 now covers state masks `$02/$20/$08/$10` and property masks `$02/$04`: point-record/jump gating, object-apply actions 1/2, interaction selection, leader reaction, and movement event/height branches. These are caller effects, not semantic field names; details and callsite limits are in [map object records](research/map-object-records-and-runtime-slots.md).

The field-event cell-type branch is another confirmed state consumer: state bit `$01` is tested by the IF/UNLESS cell-type opcode pair after the attribute-key gate; a clear gate returns A=`0`. This is a raw predicate mapping, not a decoded map-object label.

A WRAM lifetime alias also surfaced: the byte-8 maprecord array at `$7F:D386..$7F:D465` overlaps the declared world-scene stream buffer beginning `$7F:D400`; the world-scene reset explicitly stores at `$7F:D400` (Properties slot 122). This proves physical reuse, not concurrent corruption. Whether map properties must remain live during that scene phase is unverified; see [map object records](research/map-object-records-and-runtime-slots.md).

`Lufia2EventMapObject` now joins the maprecord key to an offset-`$16`, stride-10 search and publishes record bytes `+1` (flags), `+2..+3` (source X) and `+4..+5` (16-bit width). The Object-VM `byte+5 >= 2` test is therefore the width field's high-byte threshold (`>= $0200` as an unsigned word); its units and gameplay interpretation remain unknown.

Selected downstream consumers establish Source-X/Y as tile-copy inputs, Width plus object-height as pending-region bounds, record flags `$02` as a region mark/remove/restore gate, and mask `$22` as an object-attribute refresh gate. The region bounds are formed and compared in 8-bit arithmetic with no explicit wraparound interval path. Save/restore paths show these are mutable working fields after load. Exact units, overflow cases, map values and full flag names remain open.

Static maprecord bytes and script object bits are confirmed separate: inspected MapHeaderPublish is the only explicit writer of the byte-7/byte-8 arrays; Event bit test/set/clear changes the nine-byte save-state pool at `$7F:D095`. The ID-to-byte helper has no bound check; IDs 0–71 fit the saved pool, while authored use of higher IDs is unknown. The reset helper's two 8-bit stores per iteration cover pool bytes 0–7 from D's low byte and leave byte 8 untouched. Its transition caller and conditional map-session caller are traced in [the object-bit pool report](research/object-bit-pool-boundary.md); save/restore copies all nine bytes. Pool byte 8 aliases `$7F:D09D`, also used for player movement direction/object facing. Whether authored IDs `$40..$47` exercise this shared byte, and its first-use initialization, remain open.

Event bit operands preserve literal bytes `$00..$BF`, remap `$C0..$FA` to `$00..$3A`, and route `$FB..$FF` through event variables. Variable results load one byte, remap `$C0..$DF` to `$00..$1F`, and leave `$E0..$FF` unchanged; the static result domain remains `$00..$FF`. Text `TEST_OBJECT_BIT` passes its next byte directly. Both interfaces can exceed the nine-byte saved pool's ID range `$00..$47`; actual ROM/text values remain unavailable, so no runtime defect is claimed.

Source cross-reference shows `$7E:F000` is reused by different field record families rather than defining one universal record type. `Lufia2FieldLoadMapHeader` selects normal map or Cave header pointer/bank and copies the header to Y=`$F000` through `$83:057D`, bound to `Lufia2RamBlockMove` (`A+1` bytes). For the initial-position lookup, `$80:C05C` enters `$80:BFAA` with X=`$0E`; BFAA reads the 16-bit list offset from `$7E:F00E`, then scans key/X/Y triples at `$7E:F000 + offset` with stride 3. Other confirmed callers use offset slots `$02/$04/$06/$10/$14/$16/$22/$26` with separate record strides and payload uses. Pending-object initialization separately reads its direct list offset from `$7E:F028`, walks 3-byte coordinate records, and calls `$83:FB51`. Under its `$F0` gate, the probe leaves the attribute key in X and reads the state byte at the map-record array index `key - $10`; downstream object/event consumers subtract `$10` before re-finding or dispatching that header record. `ObjectChooseInteractionRecord` then branches on state masks `$10/$08`, properties mask `$02`, and header byte `+5` versus 2 (raw meanings unresolved). Actual map values and branch reachability remain open; see [map-record staging](research/field-map-record-staging-and-wram-aliases.md) and [map object records](research/map-object-records-and-runtime-slots.md).

## Latest map event pointer join

Source cross-reference confirms that `Lufia2FieldInitializeMapEvents` writes `$91:B8B5 + mapID*2` into `$7F:D1A0`, the same WRAM location declared as `WRAM_FIELD_OBJECT_CONDITION_LIST_OFFSET` and consumed by the object-condition list readers in bank `$91`. Event-script-base lookup is a separate `mapID*3` table at `$8F:8000`, with `$FFFF` sentinel and offset/bank rebasing. Added the dedicated report and index entry. ROM values and complete per-map joins remain open.

## Scene lookup and text installation

Source tracing now connects map-selected scene base/bank (`$87:8010/$87:8012`, stride 8) to field scene-control request-byte lookup and target text-pointer installation. The record reader handles relative targets and bank advance in the pinned source. This closes a source-level architectural path while preserving the unresolved data layer: no exact table bytes, per-map keys, NPC callers, dialogue text or full runtime reachability was verified. The expanded source chain is recorded in the dialogue VM and event-trigger reports.

## Scene-text reference expansion contract

Added the source-defined `$0A` scene-text dictionary reference format: two offset bytes masked to 12 bits plus a third byte whose upper nibble encodes length minus two; dictionary bytes are copied from bank `$87` into `$7E` output and the expanded result ends with NUL. Dictionary contents and concrete text records remain unavailable; the finding does not provide any full dialogue extraction.

## Scene resource path distinction

The map-record report now includes the indexed scene-graphics resource list: normal map index table `$CFFBA6`, resource pointer table `$CFFC98`, Cave-specific WRAM pointer, bank `$A1`, count mask `$7F`, offset array and two-byte per-record header staging. This is distinct from `$87` dialog scene blocks and the other map/event data paths. No resource table values or actual assets were verified.

## Actor-keyed Scene search

Source cross-reference adds an actor-keyed Scene lookup: `ObjectReactToMapRecord` passes an Actor ID to the shared Scene selector with X=`6`, and handles no record by setting actor flag `$04` and timer `$09`. Event-control uses X=`4` with a script request byte. This expands the known source call graph, but the selector meanings, concrete records and displayed behavior remain unverified.

## Scene lookup format and cursor boundary

The keyed scene search reads a group-relative directory word, then searches entries containing one key byte and one 16-bit target offset, terminating on `$FF`; miss is `$FFFF`. Scene operands are little-endian byte reads. Pointer wrap after reading `$FFFF` advances the bank and resets the cursor to `$8000`. The search body lacks an explicit iteration counter, so concrete terminator/data verification remains an open ROM-level task.

## Session reset and pointer refresh

Documented field-session sequences in `map-change-field-event-reset-scope.md`: the resume-setup path initializes map events, selects map scene base/bank, loads header and then performs actor installation; the `LoadSessionMap` path orders transition/actor work before event and scene-base initialization. Event call records are written with TDC fill and map-specific script/condition pointers are recomputed. Scene base/bank are overwritten, while script-bank/cursor are not cleared by the selector routine itself. Exact TDC value remains dependent on CPU direct-page state.

## Scene-bootstrap text lifecycle

Added source-traced start/transition/resume record codes, map-text pointer pair and temporary base restore, plus exact `SceneResetTextState`/`SceneBootstrapClearText` field lists. This improves the map-reset and text-state audit without claiming all scene WRAM is cleared: script bank, cursor, return pointers, choice state and actor data remain separately open.

## Battle turn queue audit

Added source-traced queue ordering: actor plus 16-bit priority records, descending sort, stable equal-priority insertion, enemy/capsule status gating, randomized spread path (`$0D`, two draws), and party base+bonus path. Recorded D-register-dependent underflow correction and left full-capacity queue behavior unverified. No battle runtime or ROM fixture was used.

## Battle turn queue capacity follow-up

Bounded normal collection to four party slots, six enemy slots and one capsule slot (11 active maximum with a 12-slot turn queue). Documented `$FF` invalidation tombstones, left-compacting removal and final-slot zeroing. The insertion primitive itself is unguarded for nonstandard duplicate/extra insertions; no universal overflow claim is made.

## Latest battle continuation

Queue consumption is now linked to the prior insertion/removal audit in [the battle report](research/battle-encounters-turn-order-and-outcome.md): the turn executor's `$00` end marker, `$FF` tombstone skip, live-action load/stage path, carry-controlled early exit, and post-queue cleanup are documented. The action dispatcher rechecks the no-turn mask for non-`$20` actor markers and routes masked actors to the immediate skip handler. These findings are source-only; the side effects behind the follow-up child, timing of status changes, full table bytes, and runtime outcome remain open.


## Battle status-gate continuation

The turn-gate mask is now cross-referenced with the source status-recovery path in [the battle report](research/battle-encounters-turn-order-and-outcome.md). It is composite `$2C`, covering `$04`, `$08`, and `$20`; `$04` is named downed, while `$08` and `$20` are processed by per-status cure checks alongside `$10`. Their original names and exact status data remain unresolved. This connects queue eligibility and dispatch/presentation gates to status processing without claiming full status semantics.


## Timed status expiration continuation

The battle report now maps the per-target expiration timer: selected record flag `$80`, countdown byte `+6`, and timer-zero branch clearing actor-status bit `$80` before the expiration message. The scan skips downed/unresolved targets and walks two selector-mask groups. The no-turn bits `$04/$08/$20` are not cleared by this expiration path. `Lufia2BattleExecuteTurns` calls expiry `$85:9099` followed by recovery `$85:8F67` after the zero terminator; an early carry exit bypasses it. Runtime behavior remains unverified.


## Status target-slot mapping

The status scan now joins to the battle roster pointer table: $81:B2B5 maps party-side bits to four party pointers plus Capsule at index 4, and enemy-side bit 7 offsets six enemy indices by five. Exact scan masks and addresses are recorded in the battle and roster reports. This confirms the Capsule is included in party-side target scanning despite having a separate declared pointer.


## Status UI to roster alignment

The five status-marker records and five icon sprite states align with pointer indices 0–4: four battle party members plus Capsule. Source maps marker activation, status-byte copy, hidden conditions and table-driven icon cycling. The icon tables and rendered parity are not audited, so this is a structural mapping only.


## Status icon table evidence limit

The USA listing shows icon/period table references but omits their data locations. Its generated code-only image cannot supply the values, so icon-to-status names and period mappings remain unknown until a matching ROM or data dump is available. The structural five-slot UI mapping remains source-confirmed.


## Status recovery dataflow limit

Status cure order and roll inputs are source-mapped, including the unusual live-A behavior across iterations. The USA listing does not contain the $85:8Fxx recovery routine, so the register behavior has not been verified against a raw US-ROM execution trace. Keep status semantics partial.


## Status marker lifecycle continuation

Marker synchronization occurs in the status-message path; shared frame-input upkeep advances the five status icons before waiting for the frame counter. The 45-frame status-message loop uses this upkeep. Battle results clears marker sentinels and five sprite-state words, not all marker bytes or the underlying status fields. This is now recorded in the battle report; other reset/lifecycle contexts remain open.


## Battle status marker reorder

Party formation swaps move IDs, battler pointers and complete four-byte marker records together, while Capsule slot 4 remains outside party reorder. This closes the source-level question of whether an ordinary party swap leaves an actor's status marker behind. Visual/runtime confirmation remains open.


## Command and turn status masks

Source distinguishes no-command mask $3C from no-turn mask $2C. The party turn builder tests bit $10 and stages action type $0F, but status recovery also processes bit $10; its semantic meaning is therefore not established as pure selection bookkeeping. The report now records consumers without assigning a player-facing name. Runtime behavior remains untested.


## Host INI fallback follow-up

Local Lufia INI readers' case handling, comment trimming, first-key behavior, boolean literals, truncation, and per-setting defaults are now documented in the host settings report. Missing files get defaults; existing malformed files are not regenerated. Generic launcher ParseConfigFile behavior remains outside the local reader trace.


## Generic host INI parser boundary

The host settings report includes the `snesrecomp` parser at revision `678b0656de909ffb9b762ff32dabc9e13425c811` and Lufia's generated config overlay. The generic parser accepts `[Lufia2Features]` as a host-owned section through that overlay, then ignores its values; Lufia's later local reader consumes them. A headless startup confirmed this section is not warned as invalid. Five graphics keys still trigger generic “Can't parse” diagnostics because only three game-owned keys are whitelisted there; the later local visual reader consumes the five warned keys. The dummy video driver could not create the OpenGL window, and no ROM/runtime reset was exercised.

Added regression coverage for the field-event route inventory. The test verifies all 162 enum handler names appear across the main, actor/object, condition, compare, and cell-operation routes; verifies per-route counts `57/71/17/12/9`; and checks that the only multi-route names are the four script-cost-prefixed actor/object handlers. The full Python inventory suite passed 12 tests. This is a source inventory check, not a byte-level `$80:E5A4` ROM table or authored-script reachability test.

Extended the L2RD v6 inventory CLI with `--details` and captured all 98 metadata rows in `research/l2rooms-v6-map-records.csv`. Each row includes the host metadata's map ID, dimensions, kind, paint band, codec, patch count, payload size, and BG1/BG2 void-mode codes. The CSV is explicitly not an original-ROM map catalog; a regression test re-derives and compares it against the checked-in asset. All 14 Python inventory tests passed.

Added a synthetic Ancient Cave random-helper test against the pinned decomp library. Seven checks cover Mode 7 scale (`$FF*$FF -> $FE`), the random-index helper's 8-bit doubling/wrap into X16 (`$FE -> $FC`), the wrapped two-draw mean (`$FE+$FE -> $FC >> 1 = $7E`), two RNG-index increments, and the wrong-bank handoff. This exercises the extracted helpers with a minimal synthetic register model, not the complete floor generator or ROM RNG state.

Traced Ancient Cave entry/exit snapshot mechanics through the same five-byte descriptor table at `$84:$8B20`: destination word, bank byte, length word, terminated by `$FFFF`. Entry streams selected source ranges into `$7F:B000` through `$2180`; exit replays those packed bytes to each descriptor destination. The named backup count is 1,931, but the loops are table-terminated and do not enforce it. The exact table rows and copied-byte sum remain unverified without ROM data. The separate saved-item list begins at `$7F:BF00`.

The Cave item-list source path now has a precise count boundary: it scans 466 two-byte item-pointer slots, appends selected IDs with 16-bit list-end pointers, then the chest selector reads only the end pointer's low byte and divides by two. With the even list bases, the selection limit is candidate count modulo 128; the source can append beyond 127, but exact ROM item flags are needed to know if either list reaches that boundary. This is a confirmed source arithmetic fact, not a confirmed retail-game defect.

Added `tools/run_synthetic_c_harnesses.py` because the pinned decomp CTest project registers no tests. Against the freshly built decomp/resource-format libraries, it compiled and ran all 28 `*_test.c` files plus `resource_codec_smoke.c`: 29 C harnesses passed. The Python inventory suite also passed all 14 tests. These are synthetic source checks only; no ROM-backed game session was available.


## INI write-side follow-up

The host settings report now maps both key-scoped Lufia setting persistence and generic runner config writes. Each reconstructs config.ini directly through `wb`; duplicate active keys beyond the first are retained, and the Lufia write helper does not return file-write success. Crash-safe/atomic persistence has not been established, and no fault-injection or live config test was run.


## SRAM migration follow-up

The save report now records `saves/lufia2.srm` → `saves/save.srm` migration guards, the Japanese-root exclusion, and the difference between normal shutdown's direct SRAM write and the checked temp/backup variant. A readable but partial generic SRAM file suppresses migration by source rule; actual corrupt/partial compatibility and failure recovery remain untested. No ROM/save fixture was used.


## Test availability and focused capsule harness

`cmake --build build/linux --parallel 2` passed in this pass. `ctest --test-dir build/decomp-tests -N` still reports zero registered tests; the embedded decomp CMake does not register its top-level resource-cli test and the root disables optional platform smoke tests. To add a reproducible check despite that gap, archived `tools/capsule_resume_test.c` and documented a standalone build/run command in `README.md`. A fresh standalone `lufia2_decomp` build succeeded, and the harness compiled with `-Wall -Wextra -Wpedantic -Werror` and passed 213 synthetic checks for capsule offset math, saved level/24-bit experience/stat load/store, record-pointer math, level cap, ability unlock conditions, all seven food-meter pointers, food classification, and per-ID form-state-to-mapped-form lookup. It also checks selected/menu form-field separation. It does not test the full feeding threshold/animation loop and is not a ROM runtime test. The coverage ledger records both the zero-test CTest status and this harness result.


## Manifest coverage metric

The current local generated manifest reports 2,307 verified and selected function records and zero unmatched bindings at source revision `8c0c315d036ce38f48c18c1c766c78c7082e180b`. This is a static replacement-integration count only; it does not close data-table, map/event, runtime or original-ROM gaps. See `SOURCE_BASIS.md` and `COVERAGE.md` for the precise evidence boundary. No ROM was mounted.


## Resource decoder pass

Source tracing now covers the 680-entry SNES resource pointer table and `$80:8E9D` stream decoder format, including its non-consuming literal tokens, high-token flag bits, compact/extended references, overlap copy, and empty-stream edge. The extractor CLI's ROM gate is only size/title/region; exact ROM hash validation belongs to the separate host verifier. No ROM file is mounted now, so no compressed game resources were extracted or cross-checked. See the world-map/resource report.


## Resource decoder smoke evidence

A synthetic C smoke check passed against the resource decoder for literal output, overlapping back-references, bad-reference detection, and the zero-length stream edge. The test source is archived under `tools/resource_codec_smoke.c`; it is not part of CTest and does not validate any actual ROM stream. The ROM remains absent from the current workspace.


## Enemy formation reorder follow-up

Source tracing now covers the `$85:E174` enemy reorder and its target-mask/turn-queue remapping. Display, auxiliary, battler and action records follow the six-slot permutation; bytes marked with bit 7 are preserved by the target remapper, live queue actors are remapped, and `$FF` tombstones are skipped. This is a data-identity path, not enemy AI behavior. Runtime and ROM data validation remain open.


## Enemy action-selection boundary

The shared loader boundary is clarified: `$85:CCCE` clears the action work area; `$85:CDFA` selects a pointer-table entry from A.low's first set bit and bit-7 offset; then 12 staging bytes are copied from `$7F:0000+X` through the direct-page pointer at `$B8`. The slot-reorder path keeps six enemy records aligned and remaps targets. The staging producer, pointer-table contents, AI choice policy and field semantics remain unresolved.


## Action pointer selector follow-up

Mapped all four direct `$85:CDFA` calls in the USA listing and linked party-derived selectors and generic B5/B8 record-copy paths to the C model. The selector arithmetic is known (first set bit, bit-7 base offset 6, 16-bit pointer fetch at `$85:9EEC+2*index`); table bytes remain unavailable. Enemy AI selection is still not established.


## Enemy battler-script route

Enemy-side action dispatch is now connected to script execution: actor high-bit route loads its action record and calls `$81:B1C9`; battler record offset `$4A` selects a relative script offset, with character ID at `$50` resolving the bank-$96 base. Zero offset falls back to `$85:EF20`; `$81:FAC9` builds the banked pointer and invokes `$85:B452`. This maps script delivery, not the enemy's action-choice rules or script/table contents.


## Battler record pointer continuation

The enemy script path now has a source-traced actor-to-record step: enemy turn collection produces `$80 | one-hot-slot`; `$81:C5CF` decodes that to a pointer from `$85:9EC8`. Non-enemy markers resolve party slots 0–3 and Capsule slot 4 through `$0A64`. This connects the queue identity to the battler script record before script dispatch; raw pointer data and zero-marker runtime behavior remain unknown.


## Enemy battler-record source

The `$50` script-related record field is now tied to its source: active enemy slot keys at `$1345` flow through the six-slot setup and `$81:FC0B`, which stores the key at `$50` and resolves the bank-$96 source record through `$96:85C0`. Empty `$FF` slots zero their pointer. The `$4A` script-offset source and its concrete data values are still unknown.


## Script offset producer narrowed

The `$4A` word read by battler-script dispatch is written by the `$81:FC0B` record builder when its bank-$96 source contains selector 7 in a zero-terminated selector/word list. The copied 16-bit payload becomes destination offset `$4A`. This traces the producer mechanism; actual payload values, presence in each enemy record, and referenced script contents remain data/runtime gaps.


## Archive and source checkout verified

The archive was freshly cloned at commit `9115bd990abed37c8363acce84a2f70f1d00d473`. Recursive submodule materialization succeeded: `projects/lufia2/upstream/Lufia2SNESRecomp` is pinned to the analyzed `8c0c315d036ce38f48c18c1c766c78c7082e180b`, and both dependencies match their listed revisions. This confirms the cloned source used by the audit is reachable from this separate Lufia project area and reproducible with its attribution intact. It is a pinned upstream gitlink, not a second copy of the source tree. No ROM was mounted or executed during this check. Details: [SOURCE_BASIS.md](SOURCE_BASIS.md).


## Enemy action staging remains unresolved

The pinned battle C source confirms a six-row, 12-byte-per-enemy action staging region at `$7F:F5A6`, used by formation reorder and target remapping. A targeted search of the checked-in battle C sources found no producer for those rows; the shared action loader's 12-byte copy from `$7F:0000+X` also has no identified producer there. Enemy AI selection, action-record fields/values, and raw data/runtime confirmation remain open. See [the battle report](research/battle-encounters-turn-order-and-outcome.md).


## Enemy action row field boundary

The checked-in USA listing cross-checks the source-defined six-row/12-byte enemy action permutation. Its target-bit remap touches only bytes at row offsets `+0` and `+2` when bit `$80` is set; all other row bytes are moved unchanged by that pass. Field meanings and producer remain unresolved. See [the battle report](research/battle-encounters-turn-order-and-outcome.md).


## Reproduced room metadata check

The L2RD v6 inventory tool completed successfully from the recursive archive checkout: 98 unique metadata entries, valid CRC32, 81 raw paint encodings and 17 codec-2 entries, with 2,706 total paint records. Its embedded ROM hash was not verified against a ROM. See the [world-map inventory report](research/world-map-resource-and-room-data-inventory.md).


## Vehicle movement boundary

The blocked/region movement fallback `$8E:BBAF` now has its current/destination attribute checks and two player callers mapped in the movement report. Both cells must return attribute byte `$06`; the source does not establish a player-facing terrain name for `$06`. It queues actor update script `$48` or `$49` under distinct saved-state checks. Runtime and script meaning remain open.


## World-map movement and vehicle state

Added a separate [world-map vehicle/movement report](research/world-map-vehicle-movement.md). It documents directional target steps, the high-nibble tile-class lookup, `$30/$40` gate branches, and activation/restore routines. Bytes `$7E:09E0/$09E1` are shared with world-scene target-state/pending fields; their meanings are contextual. Original table values and semantic names remain open.


## World-map encounter selection

The new [encounter report](research/world-map-encounter-selection.md) maps the tile-center call, camera-cell counter and saturation edge, normal/special RNG gates, weighted group selection, and battle handoff. Source table values and semantic names for encounter kinds remain unresolved; the exact ROM was not used.


## World encounter to battle-loader join

The encounter report now follows staged world fields into battle loading: $7F:F8A0 becomes the battle-background ID; world sets source $7F:F8A3 to 1 and group/resource $7F:F8A4; the loader therefore calls the group generator and loads generated slot 0. Its source-$FF special-record path is distinct from the world special group-selection branch. The generator's six group bytes flow through $7F:F756..$7F:F75B into enemy group slots $1345..$134A. Table contents and background semantics remain open. See [world encounter report](research/world-map-encounter-selection.md).

## Generated battle encounter construction

The group generator reads four table words per selected group, shuffles candidate group bytes, skips `$FF`, expands selected group/count pairs into enemy keys, pads to six slots, shuffles the result and derives a packed count/flag byte. It adds groups under the accumulated width limit `$19`, with widths obtained from child routines `$81:FBC6/$81:FB8E`; per-enemy flags use `$81:FB79` plus an RNG draw. Concrete tables and semantics remain unknown. See the [world encounter report](research/world-map-encounter-selection.md).

## Enemy-group dimension lookup chain

The group generator's width input now traces to `$81:FBC6` (group key -> bank-$96 sprite word lookup) followed by `$81:FB8E` (sprite key minus one -> packed bank-$97 word masked with `$1F1F`). The loader stores low byte as encounter width at `$1339..$133E`, high byte as height at `$133F..$1344`, and group keys at `$1345..$134A`. Table contents and actual measurements remain unverified. See [world encounter report](research/world-map-encounter-selection.md).

## Field encounter record load and persistence

Direct source-zero battles select a field record at `$7F:F756 + 10 * $7F:F8A4`; the loader consumes six group bytes plus the following flag/work byte. After battle, `$85:EEA1` collects retained group keys, packs their group flags, pads six slots with `$FF`, and writes seven bytes back at that record index. This write is skipped for source 1 and `$FF`; other source meanings remain unresolved. Actor contact stages resource as actor ID minus `$50`, but contact-mode semantics/data population remain open. See [battle report](research/battle-encounters-turn-order-and-outcome.md).

## Battle outcome and field return

Outcome scan `$85:9418` checks four party and six enemy pointers; non-null records with status bit `$04` clear count as present. It writes result 0 when no enemy remains, or 1 when no party remains while enemies do. The field transition routes result 1 on maps `$F0/$F1` through `$84:8B9C` and otherwise to `$83:ACEF`; non-1 results return through field fade, source-dependent `$83:B8BF`, and `$80:E722`. Exact special-map/event semantics remain open. See [battle report](research/battle-encounters-turn-order-and-outcome.md).

### Battle exit contact-rescan link

The `$83:B8BF` call in field return is indexed as `Lufia2FieldProbeActorContact`; the field-trigger implementation scans actor slots 8–39 for contact/overlap and checks contact edges. Ordinary non-`$FF` source return therefore re-enters this scan before `$80:E722` resumes the field path. The exact actor/event is map-data dependent. See [battle report](research/battle-encounters-turn-order-and-outcome.md) and [field trigger report](research/field-event-trigger-and-condition-paths.md).

### Post-battle event list entry

After the field contact rescan, the transition calls `$80:E722` with `X=0`, `Y=$000C`; the event VM uses `Y/2`, so this selects list entry 6 relative to the current field event base. If the base bank is active and a matching condition/script exists, the VM allocates a free event slot and stages its pointer/bank and context. Map-specific script contents and conditions remain open. See [battle report](research/battle-encounters-turn-order-and-outcome.md) and [event VM report](research/field-event-vm-execution-and-pointer-contract.md).

### Map-dependent event base

`$80:E844` initializes the current event base from map ID: table `$8F:8000` is indexed at stride 3 for offset word plus bank byte; `$FFFF` produces base `$FFFF:$FF` (inactive), otherwise base is offset + `$8000` and bank + `$8F`. It also clears event-call records and loads a separate map parameter from `$91:B8B5`. The post-battle selector 6 is therefore resolved in map-specific event data. Concrete table entries/script body remain open. See [battle report](research/battle-encounters-turn-order-and-outcome.md) and [map event mapping](research/map-id-to-field-event-block.md).

### Fixed field event-start callsite selectors

The event VM report now indexes fixed-X callsites to `$80:E722`: map header `Y=$1E` → entry 15; pending init `$04` → 2; probe dispatcher `$02` → 1; position event `$06` → 3; session paths `$00/$20/$00` → 0/16/0; menu reload `$14/$22` → 10/17; battle return `$0C` → 6. These are decoded `Y/2` keys only; X selects a base-relative list-table offset and script meanings/data remain map-dependent. See [event VM report](research/field-event-vm-execution-and-pointer-contract.md).

### Map event base listing cross-check

`recomp/program/usa.asm` independently shows the `$80:E844` `$8F:8000,X` compare/rebase path and bank read at `$8F:8002,X`. The listing has no `org $8F` segment, so it confirms consumer instructions but not per-map event table values. Concrete event bases remain a ROM/data gap. See [map event report](research/map-id-to-field-event-block.md).

## L2RD inventory parser tests

Added `tools/test_l2rooms_inventory.py` with five synthetic cases: valid raw and codec-2 maps, duplicate IDs, payload CRC mismatch, and compressed decoded-size rejection. The exact current test file and archived parser ran via unittest in `/tmp`; all 5 passed. This validates structural checks only and does not verify original ROM identity or map payload correctness. Reproduction command: `python3 -m unittest discover -s projects/lufia2/tools -p 'test_*.py' -v`.

## Special loss fade path

For result 1, high-bit source, and resource other than 11/37, the battle exit uses `$85:EAEF`: it requests message index `$F22A`, sends sound calls `$80:96CC/$80:9692` with A=`$D2`, fades battler IDs `$0F..0` through `$81:B444` using palette level `$40` down by 2, copies CGRAM buffer to `$7F:F1DB`, holds 45 frame-upkeep calls, then performs a final `$0E..0` screen-brightness sequence. Message/sound data and visual parity remain open. See [battle report](research/battle-encounters-turn-order-and-outcome.md).

## Ancient Cave battle defeat linkage

Result 1 on map `$F0/$F1` invokes `$84:8B9C` (`Lufia2AncientCaveDefeat`). Session destination `$F0` invokes the Ancient Cave floor generator `$83:9E31`; when floor is `$63` (99), that generator writes map ID `$F1`. The defeat path marks inventory mode `$FF`, calls the Cave party reset, increments a 16-bit defeat counter with wrap clamp, and stages field/reload flags. This confirms the map-ID relationship; player-facing presentation/runtime remains open. See [battle](research/battle-encounters-turn-order-and-outcome.md) and [Ancient Cave](research/ancient-cave-generator-and-state.md) reports.

### Ancient Cave defeat reset details

Defeat mode `$FF` makes `Lufia2AncientCaveResetParty` skip the Cave initial-item grant, then call default party-record reset and conditional Capsule reset (`$0A7F == 7`). If the Cave exit later runs, nonzero inventory mode selects the saved pre-Cave item list after backed-up state restoration; mode 0 instead selects Cave carry-items. The route to normal Cave exit after every defeat is not established without runtime/map data. See [Ancient Cave report](research/ancient-cave-generator-and-state.md).

### Enemy action staging whole-checkout search

A whole-checkout search found the WRAM declaration and one direct C use: `battle_followup.c` copies/permutates six 12-byte action rows with enemy formation order, then remaps target bits at row offsets +0 and +2. The USA listing has corresponding copy/store/fixup instructions. No other direct symbol/address reference or producer was found across recovered C, metadata, and the listing. Computed-pointer writes or runtime/data-driven paths are not excluded; producer and AI choice policy remain unknown. See [battle report](research/battle-encounters-turn-order-and-outcome.md).

## Latest capsule action and Arek evidence checks

The Capsule battle report now traces the action work parameter at `$7F:F456` through the doubled-word lookup at `$97:F63B`, the low-byte message lookup, and the high-byte effect-ID consumers. The shared consumer has a `$FF` 60-frame pause branch and a separate `$72` result/presentation branch. The expanded synthetic turn-eligibility check passes for a null pointer plus all 224 status-byte values intersecting the no-turn mask (225 checks total). Original table values and a Capsule-specific producer/reachable record are not established; no ROM/runtime validation was performed.

The readable-text scan for `Arek/Arec/Daos` was rerun on the pinned checkout and returns the same four files already listed in the Arek report. This confirms only the checkout's readable names and comments; encoded ROM text, numeric event references and hidden runtime triggers remain untested.

These additions are archived in [the Capsule battle report](research/capsule-monster-battle-link-and-turn.md), [Coverage](COVERAGE.md), and [Work log](WORK_LOG.md).

The Capsule action-pointer helper also has six passing strict C11 synthetic checks for parameter doubling, 16-bit wrap, bank-crossing lookup, and result arithmetic. No original table words were used; source-data reachability is still unknown.


Battle target-action preparation now has one synthetic empty-target-mask check: flag `$0100` plus zero selected targets stores count zero and exits without child calls or division. This closes only the source control-flow edge; real action producers, nonempty target scaling, and ROM/runtime confirmation remain open.


Battle target preparation now has a synthetic two-target scaling fixture (11 passing checks) using factor `$80`; it validates signed and positive scaling/truncation, the second field range, status-chance word division at offset +120, divider and multiplier call counts, and copied working fields. Target bias/application children are stubs. The empty-mask test checks both stored count fields. Original factor table, real action producers, and target outcome/runtime evidence remain open.


The target-action report now traces the `$85:D025` action-bias producer: script-context and action-flag gates, two actor-marker resolver calls, byte addition and six shifts, conditional `$60` addition, and `DAMAGE_FACTOR` storage. Five synthetic wrapper checks pass with resolver return values stubbed. Actor-index and enemy-group data plus gameplay meaning remain unresolved.


The actor-bias resolver now has four synthetic checks for its non-enemy lookup, active-enemy scan/group-flag complement, and no-enemy fallback. Its source-defined table-derived group index has no local bounds check; original data and valid index domain remain unknown.


The target-action report now details the HP/MP application clamp order at 16-bit width: original nonzero changes are recorded before bounds, HP clamps at max/zero, and MP adjusts its working delta at max/zero. This is a source trace only; no full parent-path fixture or original-ROM runtime check was added. A separate exact-pointer ledger for the cloned technical basis and archive boundary is in [HANDOVER.md](HANDOVER.md) and [SOURCE_BASIS.md](SOURCE_BASIS.md).


The target-action report now maps the eight-step add/remove status chance mask path and its merge algebra. A four-case synthetic first-step fixture passes against the pinned local decomp library; full-loop, random-child, authored-table, and original-ROM evidence remain open. The test and reproduction command are in the archive README.


The status-roll analysis is now connected to the `$80:8299` RNG scaling contract: a limit-100 call returns `0..99`, and the add/remove merges use a sample-below-chance threshold for chance bytes `0..100`. This establishes operation order, not original frequency or table values. The synthetic four-case step fixture uses in-range values and passes locally.


A local synthetic regression sweep reran the eight listed battle/capsule harnesses and passed 268 checks total (5 action bias, 4 actor bias, 11 multi-target scaling, 1 empty target mask, 6 Capsule action-pointer arithmetic, 225 Capsule turn eligibility, 4 status-roll first-step checks, 12 action-record pointer checks). These fixtures do not use original ROM data or validate live gameplay.


The action-record pointer report now follows `$85:CDFA` slot arithmetic and the party staging writes to `$7F:0000+X`. Its 12-case synthetic lookup test checks arithmetic against fixture table pointers; the table contents and handoff from the 12-byte command record to the 136-byte DP `$B5` source action remain open.


Status chance provenance is partially mapped: eight chance words live in the copied 136-byte source action; negative HP changes overwrite two removal offsets based on side-marker difference, and multi-target flag `$0100` divides the whole chance-word range by target count. The pointer setup for authored source action records and other chance producers remain open.


The new [battle status lifecycle report](research/battle-status-tick-expiry-and-recovery-cycle.md) maps the after-queue order of HP ticks, timed-status expiry, and recovery scans. It records source-level masks and timer fields, while keeping status names, chance tables, and the incoming DP `$54` tick-scratch state unresolved. No live ROM path was tested.


The status-tick report now traces the immediate caller chain (`BattleRunFrame` → `$81:890A` → `$81:C600`) and confirms neither wrapper seeds DP `$54` before the tick. Its first-tick value depends on predecessor state not yet closed across all action paths; the report leaves it unknown.


## Battle status tick scratch producer

The [status tick report](research/battle-status-tick-expiry-and-recovery-cycle.md) records the 16-bit width flow and `$85:DCEA` producer. Three bounded draws form a 16-bit fraction; the high-word multiply gives `F=floor(L*R/65536)`, with `L=ceil(HP/20)` and `F` in `0..L-1`. The tick amount is `max(1, F+floor(L/2))` for the mapped source path. The ceiling uses `D=0`, initialized at boot with no later source-level direct-page/TCD write found. Previous-turn scratch provenance is closed; original ROM tables, exact RNG sequences, and runtime parity remain open.

## Latest local build check

The pinned source checkout rebuilt successfully with `cmake --build build/linux --parallel 2`. CTest still registers zero tests. Four existing standalone harnesses passed 235 synthetic checks total: 213 capsule-resume, 4 event point-variable, 6 event set-point, and 12 event timer-step checks. These are narrow source-helper checks and provide no original-ROM/runtime parity evidence.

## Save-payload suffix call-site boundary

The [save/load report](research/save-load-erase-menu-flow.md) now records a whole-source caller search for the generic save-buffer and tail-copy APIs: only the known pack/restore field/item-count and Capsule/submenu tail call pairs were found. No extra API caller accounts for the checksum-covered 36-byte suffix. Direct computed writes and unmodeled runtime paths remain possible; the suffix is still unknown.

## Platform test-suite boundary

The source CTest configuration registers no decomp test because its `resource-cli` registration is gated on a missing test script. Platform CMake test generation is blocked by five referenced test files absent from the pinned submodule. Runtime-policy and ROM-verification smoke sources pass when compiled directly. The original Mode 7 smoke has fixture setup errors; an archived, unapplied test-only patch sets OBJ capacities, clears stale OBJ subscreen enable before null-OBJ renders, and aligns native window coordinate checks with a 256-pixel canvas. The corrected temporary copy passes. The source submodule remains pinned and unchanged.

## Music resource path

The [audio report](research/audio-spc-command-and-data-paths.md) now traces text song de-duplication, the `$80:941A` loader, `$3253` header check, header `+1A` branch, fixed/dynamic sample-list passes, 32-entry cache, header upload and mode `$12` handoff. The distinct prepare and play wrappers issue modes 7 and 2 after successful loading. A strict C11 synthetic test passes 39 checks for the 32-slot cache clear/reverse lookup helpers, including the `$FFFF` miss sentinel; authored sample values and PCM parity remain unverified. Static caller tracing bounds sample-list iteration to 32 bytes and shows the two-byte cache count is read as X16 but only its low byte increments in M8 on a unique value; `$FF` table-value reachability remains unknown. The audio source report also distinguishes field/text byte readers from the battle wrapper DP-pointer source and the world wrapper incoming-A boundary; those last two exported wrappers have no direct C callers found in the pinned source search. Song/sample IDs, table bytes, SPC timing and PCM equivalence remain unknown.

## Arek evidence check and archive location

A bounded source-only search found no positive trace of another Arek scene, secret trigger, dialogue, or named asset in the pinned checkout. The result is not proof of absence because encoded script/text IDs, anonymous art, and a mounted exact ROM were not checked. Details and follow-up checks: [Arek appearance and hidden-trigger evidence](research/arek-appearance-and-hidden-trigger-evidence.md).

All durable Lufia work remains grouped in this repository's separate `projects/lufia2/` area. The source basis, exact pinned root/submodule commits, clone instructions, and upstream submodule pointer are documented in [SOURCE_BASIS.md](SOURCE_BASIS.md). This project folder is separate from the CMS area.


## Ancient Cave chest and room-generation bounds

The Ancient Cave report now records exact source thresholds for six ordinary chest-content branches (raw byte bucket counts 82/45/30/5/58/36), dynamic floor-filtered item lists, story/scroll/treasure gates, nominal scaled-draw semantics, room-rectangle limits, and the floor-99 direct route to map `$F1`. The control flow returns when the accepted-room count reaches eight before filling that rectangle, so the fill helper receives at most seven. A small arithmetic check verified the chest buckets cover all 256 byte values. This is pinned-source evidence only; ROM table contents and seed-by-seed original execution remain unverified. Full notes: [Ancient Cave generation and state](research/ancient-cave-generator-and-state.md).

## Event value alias joined to object probes

The event VM report now establishes a cross-module alias: value operand `$BF` indexes `$7F:D133`, adjacent to 31 ordinary global value bytes `$A0..$BE`. Object probe routes `$86/$87` write mode 0/1 there before event startup; event opcode `$A7` writes the probed cell value there; map-event reset clears the full 32-byte span. This reconciles the 31-value count with operand range `$A0..$BF` without assigning one global semantic to the alias. Authored `$BF` uses and map/runtime context remain open.

## Object-bit pool boundary check

The new [object-bit boundary report](research/object-bit-pool-boundary.md) and [synthetic harness](tools/object_bit_pool_boundary_test.c) call the pinned exported Test/Set/Clear/reset helpers. Five checks passed: ID `$47` maps to byte 8 / mask `$80`, set-test-clear works there without changing sentinels, ID `$48` computes an access to byte 9 beyond the nine-byte saved span, and reset writes bytes 0–7 while preserving byte 8. This confirms helper indexing/reset behavior only; ID `$48` authored reachability and byte-8's shared direction/facing use remain unknown without ROM-backed data/runtime evidence.

Lifecycle follow-up maps both `$83:B512` callers: normal field-map transition setup at `$83:8546`, and conditional session map load at `$83:B2A5` when reload-flags bit `$20` is clear. The reset's 8-bit stores cover offsets 0–7 only, while save/restore transfers all nine pool bytes. The last byte therefore survives these reset calls and aliases the separately named movement/facing byte `$7F:D09D`; authored object-bit IDs `$40..$47` and first-use initialization remain open.
Latest pinned-source maintenance check: `cmake --build build/linux --parallel 2` passed; `ctest --test-dir build/linux --output-on-failure -N` found zero registered tests. Git checkout remained clean at root commit `8c0c315d036ce38f48c18c1c766c78c7082e180b` with both expected submodule pins.

Latest fresh build check (2026-12-29): clean CMake configure and `lufia2_decomp` target build both passed from the pinned `lib/lufia2-decomp` subproject. This confirms the static decomp library compiles in this workspace. No desktop executable, ROM, or runtime path was exercised; see [SOURCE_BASIS.md](SOURCE_BASIS.md).

Host-build follow-up: the native analyzer completed 34 roots / 1,543 exact AOT variants / 9 LLE variants. SDL console mode selected dummy/offscreen video and removed the X11/Wayland configure requirement. The full launcher still stops in pinned `recomp-ui` at unconditional `find_package(OpenGL REQUIRED)`. OpenGL development headers/libs are absent and no `sudo` executable exists here; no host executable was produced. Diagnostic root-CMake edits were reverted; the upstream submodule is clean.

Save-menu follow-up distinguishes the outer callers of the name editor: title mode `$00` and field state `$05` both return through `$82:E8B2`, then execute their own wrapper finish path. Those wrappers do not directly call default-record initialization, a save writer, or field-session setup. The shared `$82:F660` snapshot and `$82:838F`/`$82:93C2`/`$86:8DBB` post-dispatch cleanup are now source-mapped; the checked-in title entry clears DP `$30` and calls `$82:E746` with state `$00`; title state `$00` → `$82:E75D` → empty-slot name entry → `$82:E77B` return is joined; empty-slot result now follows session selection by slot index: `$00/$01` to map `$03`, `$02/$03` to map `$68`, then `$83:8000` (`Lufia2FieldRunLoop`); default-record initialization is now confirmed before title selection via `$83:ADCA` → `$81:EC35` → `$81:EC56`; later mutations and ROM/runtime confirmation remain open; see [save/load/erase flow](research/save-load-erase-menu-flow.md).
## Event opcode handler/comment inventory

A reproducible inventory tool now counts 162 `EVENT_OP_*` handler constants, 145 constants with inline opcode-byte labels, 17 without labels, and 174 distinct byte IDs explicitly documented/ranged in comments. Two handlers have multiple byte IDs (END: 11; point arithmetic: 20); no ID in the comments is assigned to multiple constants. This is source-comment coverage only, not a reconstruction of the `$80:E5A4` ROM table; the 82 unlabeled byte values are not thereby proven unsupported. See [inventory report](research/event-opcode-byte-label-inventory.md) and [tool](tools/event_opcode_inventory.py).
## Battle HP-change integer path

Source tracing of `$85:D0CD` now records the signed HP-delta transformation, random variance call order, exact two-stage 24-bit multiply/truncation, 16-bit intermediate wrap, defense underflow behavior at D=0, and damage-factor reduction. The formulas and limits are in [battle-hp-change-integer-path.md](research/battle-hp-change-integer-path.md). Parent target-action verification exists in pinned upstream records, but this pass did not rerun it; full action-record/script input provenance and ROM RNG sequence checks remain open.

## Battle MP and attribute integer paths

The new [MP, attribute, and resource application report](research/battle-mp-attribute-resource-application.md) traces the source arithmetic and application order. MP uses a signed-delta path distinct from HP, including complement-without-increment for negative deltas, an unsigned 16×8 variance product, defense subtraction with zero on underflow, and a negative-path re-negation. Attribute fields use seven relative offsets, a sign bit in the low byte, 16×8 multiplication, hardware 24/8 division by 100, then a rounded half-step before applying the sign. Resource application records requested deltas before clamping, applies HP first, skips ordinary MP/attribute updates on the defeat branch, and keeps scripted and non-scripted attribute destinations separate. These are source-level operation facts; semantic labels, original table values, ROM-backed inputs, and runtime outcomes remain open. The new report is indexed in [README](README.md).


## Field event opcode lookup and dispatch boundary

The new [opcode table and dispatch report](research/field-event-opcode-table-and-dispatch.md) traces the next script byte through `X=2*A`, the 16-bit read at bank-$80 `$E5A4+X`, and the source dispatcher. It separates byte IDs from target offsets and distinguishes the public one-op handoff boundary from the full interpreter loop. The per-tick opcode work cap and 1/63/255 accounting are source facts. Exact table words, authored-script reachability, and ROM/runtime confirmation remain open.


Width-aware analysis of the code-only USA listing from `$80:CC35` at entry M1/X0 resolves the apparent event-index discrepancy: the sequence decodes as `ASL A; XBA; LDA #$00; ROL A; XBA; TAX`, preserving the ninth index bit from ASL carry and yielding full `opcode*2` through `$01FE`. This confirms consistency between the pinned listing and C model, but not fresh exact-ROM bytes. The code-only listing contains no identified `$E5A4` table data rows. See [the opcode dispatch report](research/field-event-opcode-table-and-dispatch.md).


## Event opcode handler-family coverage

A new [route inventory report](research/event-opcode-handler-family-routing.md) and [reproducible tool](tools/event_opcode_route_inventory.py) compare the 162 enum handler targets against the script, actor/object, and condition dispatch functions plus the 12-entry compare and 9-entry cell-condition tables. All 162 named constants are accounted for in source routing; four appear in both script and actor/object dispatch because the outer loop charges heavy work before semantic handling. This is source coverage only, not a byte-level `$E5A4` ROM-table map or authored-script reachability proof.


## Event VM budget and resume boundary

The new [shared-budget report](research/field-event-vm-shared-budget-and-handoff.md) clarifies that one zeroed `EventRun` is shared across due slot scripts and fork-nested runs within a timer-body invocation. The 4096 check follows opcode-byte fetch/index preparation but precedes table-word/handler execution; at the limit the native path hands off at `$80:CC3F` with the opcode index prepared. Nine weighted dispatch sites add fixed 63/255 units, so the value is not a hard post-handler ceiling or measured SNES cycles. Original runtime continuation timing remains unverified.


## Latest actor-capacity clarification

The field-session actor installer scans descriptor indices 62–0, then checks descriptor 63's map byte separately. A match routes through `$8E:BC99` and emits reserved actor `$FD`; the helper consumes descriptor-63 bytes at `$091D/$08DD/$085D` for actor sprite/tile coordinates. Both regular and reserved emission use the active-slot counter without an explicit 40-slot guard. This tightens the source-capacity gap but cannot establish a real overflow because per-map bank-$87 descriptor payloads are absent. See [the roster capacity report](research/party-field-actor-and-battle-roster-capacities.md).

## Actor descriptor persistence boundary

The [actor map-record/save lifetime report](research/field-actor-map-record-and-save-lifetime.md) traces descriptor loading from bank `$87`, mutation by `RevealActor` and `SetObjectLocation`, and consumption by actor scene rebuild. The 0x22C-byte capture span beginning at `$7E:077E` extends through `$09A9` and includes all four descriptor arrays `$081E..$091D`; the matching load helper restores that span. Both traced startup title-load and in-field save-menu load continuations restore the saved descriptors and then reload/rebuild the map without calling `$83:ADCA` to reread them from bank `$87`. Text-handler targets `$A63A/$B2B1` are identified, but their `$80:CA14` script-byte IDs are not. The separate actor runtime block at `$05D2..$0735` is also saved.

## Battle pointer-table cross-consumer

The party-status detail path also reads the `$85:9EEC` pointer table used by `$85:CDFA`: the status panel resolves a `$7F:0000` slot and reads its byte `+6` for the icon tile lookup, while action-record loaders copy 12 bytes from the selected slot. This source cross-reference is recorded in the [battle report](research/battle-encounters-turn-order-and-outcome.md). Table contents, exact selector domain, and complete enemy AI selection remain unresolved.

Follow-up narrowed the staging-producer gap: `$85:92D8` (`Lufia2BattlePublishPartyAction`) calls `$85:CDFA` with a staged party actor marker and writes four 16-bit fields at selected-slot offsets `0, 2, 6, 8`. This confirms a party-side producer only. The bit-7 enemy-slot producer and population of the six `$7F:F5A6` enemy action rows remain unknown.

## Bank-$96 character record parser

The new [record-loader report](research/bank96-character-record-loader-contract.md) traces `$81:FC0B` from the `$96:85C0` pointer table through fixed source reads and destination offsets, then the zero-terminated selector/payload list. Enemy creation invokes this same constructor; selector 7 writes the record word at `$4A` used as a relative battler-script offset. Character records, selector values, payloads, and full field meanings remain data-dependent.

## Event sound request bridge

The new [immediate sound report](research/event-immediate-sound-command-path.md) maps the field event operand through `Lufia2SendImmediateSound`, the map-flags bit `$02` gate, command threshold `$8F`, `$2140` write, mode-4 `$2142/$2143` writes, and the `$CD/$EF` reply/clear sequence. The handler address `$80:D2BB` remains distinct from an unknown script opcode byte; event sound IDs and exact SPC output are not established.

## Event party refresh handlers

The new [party-refresh report](research/event-party-refresh-and-clear-mode.md) maps both handler variants through actor-slot update, sprite/OAM rebuild, and record-offset setup. The clear-mode handler clears DP `$72` bit 0 first; the sprite routine later reads that bit and can set `$72` to `$80`. The data byte's semantic name, script opcode IDs, and map-specific actor contents remain unknown.

## Event center-layers handler

The new [center-layers report](research/event-center-layers-operands.md) maps the two unsigned byte operands into DP `$56/$58` cell inputs, the four-layer scroll setup, the helper's zero/scaled/default target branches, coarse-cache updates, sprite rebuild, and the named scripted-camera flag `$08`. Script byte IDs, authored operands, section tables, and rendered behavior remain unresolved.

## Event area-transition handler

The new [area-transition report](research/event-apply-area-transition.md) maps one event key through `$7E:F006`'s 16-bit list offset into a 9-byte-stride record scan, then follows record fields `+5..+8` into destination parameters, coordinates, map override, and reload flags. Low-nibble branches 0/1/7 and their child targets are source-mapped; exact data and completion of those child continuations remain open.

## Console reset follow-up

The host reset path is now followed through its caller and pinned runner callback boundary. Ctrl+R loads a snapshot captured after the first guest frame, preserves current SRAM around that load, and on successful load invokes `on_state_loaded` plus host generation-based cache/rewind invalidation. It does not call the `hardware_reset` hook and does not rewrite either INI file. If snapshot load fails, the host logs and still restores SRAM; the caller does not set `g_fail`, while the runner skips the load hook and generation increment. Partial core-state effects on a malformed snapshot remain untested. See the reset/failure subsection in [the host settings report](research/host-settings-console-reset-persistence.md). No ROM or runtime reset test was used.

## Ancient Cave RNG sequence follow-up

The `$83:9E31` generator entry consumes 1–32 main-RNG bytes from `(DP $40 & $1F)+1` before checking the floor-99 special route; DP `$40` is the D=0 field-loop NMI frame counter, so the exact prelude length depends on that counter's low five bits, not the cave floor. The floor-99 route therefore advances RNG before leaving for map `$F1`. Ordinary floor generation then follows a fixed phase order from grid clearing and item/chest setup through room linking, object placement, tile/decoration application, and finish. Internal branches and child calls still make total draws data- and state-dependent. Exact transition-time counter and child-side RNG effects remain open. See [the Ancient Cave report](research/ancient-cave-generator-and-state.md). No ROM or runtime generator fixture was available.

## Capsule feeding continuation follow-up

The source call sequence from item selection through ordinary tier handling, food description, particle application, selected meter check, and possible form advancement is now joined. Ordinary-route item removal precedes classification/tier handling; accepted food reaches `$82:CBD2` and `$82:CB10`, particle updates cap the meter at `$20`, and the form path is taken only after the caller reads exact `$20`. Successful special-form food uses a separate eligibility/table path and removes the item only after a match. Data tables and rendered/runtime timing remain open. See the feeding continuation subsection in [the Capsule report](research/capsule-monster-data-growth-and-feeding.md). No new ROM/runtime test was run.

## Capsule food-unit synthetic validation

Extended the archived capsule harness with a synthetic child dispatcher for `$82:C492` and `$82:D150`, then directly exercised `Lufia2CapsuleApplyFoodUnit`. A strict `-Wall -Wextra -Wpedantic -Werror` compile against the pinned-source build cache succeeded; all 241 checks passed. New assertions cover all seven ID-to-meter offsets, odd/even particle-counter behavior, `$1F→$20` increment, and no increase above `$20` while staged amount drains. This is a unit-level synthetic test, not the integrated menu/animation path or a ROM runtime check.

## Packed inventory consumption synthetic validation

Added `tools/item_inventory_consume_test.c` for the item-menu one-unit marker, the 96-slot reverse scan, and the packed quantity removal helper. The strict C11 warnings-as-errors build passed and the synthetic harness passed 17 checks: highest matching slot selection, duplicate stack preservation, decrement and exact depletion, no-match preservation, bulk partial/exact removal, and caller stack restoration. This does not execute item target/application or use original item data. See the reproduction command in [README.md](README.md) and limits in [the item-use report](research/item-use-and-consumption-flow.md).

## Save-file cipher and main RNG state

Correction to the earlier save-menu count: `$82:F22B` calls `$80:905F` (`Lufia2SaveTestFileHighFlags`), a raw header probe, then decodes once at `$80:914B` only when carry is clear. Four-slot preview construction invokes zero to four whole file decodes, and its final RNG state is from the highest-index decoded slot; if all four raw high nibbles are nonzero, it leaves RNG unchanged. `$80:9073` is the distinct decoded-header validation routine. The save and load routines themselves still each consume 2,044 scaled payload draws after reseeding, with save also scaling one `$70`-bound seed draw. Source references and coverage were corrected; exact slot bytes and original-ROM sequence parity remain open.

The RNG audit now records 12 direct source calls to `Lufia2RandomScale` and 10 calls through the native-call wrapper helpers, with pinned-source file/line references and caller roles. Literal `$80:8299` child-target references form an additional indirect/native layer and are not included in that count; exhaustive runtime call-graph coverage and per-branch draw counts remain open. See [the RNG report](research/random-generator-state-and-callsites.md).

A lexical scan finds 87 matching source lines with native target `$80:8299` across 34 pinned C/header files; this includes adapters, comparisons and dispatch cases, not 87 calls. The references surface RNG use in card games, poker and board-game flows alongside battle, party, field, world and save paths. They are indexed as a broad search boundary; exact dynamic sites, execution conditions and runtime draw totals are still open.

The board-game RNG paths use inclusive M16 counters with negative termination: initialization is 50 bodies / 250 draws; cell shuffle is 25 swaps / 50 draws; draw-order shuffle is 81 swaps / 162 draws plus two special rolls. The draw-order function includes the nested cell shuffle, totaling 214 draws on normal completion. Its clear loop writes 13 words from line totals through the adjacent completed-lines field. The reports correct prior shorthand counts of 49 iterations, 24 swaps, and 80 swaps; later complete-session totals and ROM trace parity remain open.

Poker opponent action and stake matching now have six RNG sites joined to their gates and A bounds: one rank-derived bound, three profile-bound call sites, and two bound-100 call sites. Branches determine which draws execute. Each executed call advances the shared main RNG once; exact probability outputs and full-session consumption remain data- and history-dependent. See the poker and RNG reports.

The card-table native RNG sites now have source-mapped bounds/gates: three initialization rolls at 21, optional mode roll at 5, jackpot/bonus bounds from `$84:F2F0/$84:F2FC`, selection chance `4 - selection`, round rolls at 6/12/4, regular outcome at 6, alternate loop at 5, symbol attempts, and a session command at 10. Table bytes, unjoined command input A, and complete-session draw totals remain unknown; see the card-table and RNG reports.

The formerly unjoined `$84:DC55` input has five direct callers. Four pass through attribute-timer helpers that produce A=30 on expiry or preserve inherited A; the `$84:DE71` frame-wait path returns A=0 or 16 according to repeat bit `$10` and delay underflow. The zero-bound case still consumes a draw. Exact inherited A on non-expiry attribute paths and native runtime behavior remain open.

Enemy/capsule turn-priority jitter now has an exact source-level RNG budget: from the wrapped 16-bit base-plus-bonus `P`, spread `$0D` yields `H=floor(P*13/256)` and range 1 if `H=0`, otherwise `H+2`; two random fractions each consume bounds `[128,128,4]`, totaling six main-RNG draws on normal completion. The result is `P-range+draw1+draw2` with 16-bit clamp branches. Boot sets D=0 and the traced queue/priority helper path does not reassign it, so normal source-path underflow clamps to zero; arbitrary indirect-entry and runtime states remain open. See the battle and RNG reports.

Capsule post-battle skill learning now has a caller and draw-budget trace: `$0A7F` negative-bit and non-downed gates, bound-8 result-zero check, then bound-3 slot selection with 86/85/85 raw-byte buckets; the selected slot must still pass form mask, unlearned-bit, and nonzero skill-record checks. It consumes one draw on the failed odds branch and two after the odds pass. `$0A7F` is context-dependent: battle setup treats `$FF` as no-Capsule and field setup uses `7` for its Capsule-enabled branch, while menu code reuses the byte for scene/selection state; the selected Capsule ID is separately `$11A3`. Exact form-specific success distribution and persistence lifetime remain data-dependent; see the Capsule and RNG reports.

On successful Capsule skill learning, returned A is used by `$85:95C6` as an index into 78 bank-$A5 message pointers at `$DF00`; the pointed-to terminated name is copied into the battle text buffer, then separate `$7E:$F1CD` result text is displayed. The source does not prove all skill IDs are below the loader's 78-entry bound because the authored skill table values are unavailable. Exact names and result wording remain open.

The five bytes at `$7E:09A1..$09A5` are now traced as a gated, newest-first history of marked per-actor action values: index 0 receives the actor's `$7FE466` action latch OR `$80`, and older entries shift toward index 4. Actor script opcodes `$19/$1F` consume the high-bit marker. This array is not a five-member party capacity; exact command semantics remain open.

The history gate is `$7E:09A6` bit 0: internal text-state handler `$80:ADEC` (`SetActorControl`) reads one byte operand at continuation `$80:ADEE`, sets bit 0 for zero, and clears it for nonzero input; the movement history writer runs only while clear. Field presentation reset and map reload clear the byte. The text dispatch table is indexed at `$80:CA14`, but its data row is absent, so the actual script opcode byte, authored-script reachability, and user-facing control label remain unknown. This is not the separate `$B5` text opcode handler at `$80:ADD1`.

Battle sprite construction is now separately mapped from host PPU capture: final battle setup calls `$81:B5C4`; the actor path scans 64 `$2D`-byte records and gates on present/visible state, calculates screen bounds, and assembles tile/palette/priority/size OAM data. The shared `$81:B705` appender packs five-byte source records into four-byte OAM entries, and the builder applies configured position overlays. Full animation producers, source tables/assets, complete OAM-to-PPU joins, and ROM visual parity remain open; see the battle sprite OAM report.

One animation producer is joined: effect actor slots share the `$7E:54B7`, 64×`$2D` layout. The actor-slot countdown starts at 64; moving spawns store `$40-countdown` at `+$25`, giving their own slot index 0–63, while stationary spawns store `$FF`. The effect processor adds that indexed slot's velocity to position with 16-bit arithmetic. `Lufia2BattlePlayEffect` clears each actor-slot active byte, then loops script slots → actor slots → upload/render changes; it ends on zero active count and has a 4096-iteration handoff limit at `$81:8A76`. The effect frame then rebuilds sprite lists and requests a sprite rebuild on the relevant path. This is one effect mechanism, not a complete animation catalog; authored command streams and timing relative to the outer battle loop remain open.


Battle effect VM dispatch is now mapped at the source boundary: 30 script slots and 64 actor slots use a shared banked cursor and a doubled-byte handler lookup through `$81:8C5C`; known command families cover control, spawn/routing, and PPU/background work, with unknown handlers handed to the child executor. Yield persists pointer and timer in the slot; repeat state uses slot offsets `+7/+8`. Exact handler table bytes and authored streams remain unavailable. See the dedicated effect VM report.


The effect graphics command is joined to NMI VRAM transfer: it reads resource/destination/length words, resolves a source pointer through `$85:EF53`, decompresses to `$7E:DF00`, and queues a 6-byte row in one of 16 slots at `$7E:1A8F`. Battle NMI drains rows in descending slot order through DMA channel 6 to `$2118`, then clears the row length. Resource table values and runtime timing remain data-dependent.

Conditional effect sound is joined to the SPC command boundary: `$81:9F8B` consumes one byte, and only sends it to `$80:953B` when the first inactive script slot is at/after `$7E:4FE7` and the special-party state is zero. `$80:953B` accepts values below `$8F`, writes `$2140` and mode 4 to `$2142/$2143`, then waits for the sound-driver handshake. The condition's game meaning and actual sound IDs remain unknown; see the effect VM and audio reports.


Correction/extension to the effect graphics join: `$85:EF53` is the effect/display local key-to-resource-ID table, not the compressed stream pointer table. `$80:8E9D` takes that resource ID, indexes the shared 680×3-byte resource-address table at `$A7:8000`, then decompresses the located stream to `$7E:DF00`. The host extractor implements the shared-table contract but supplies no original table/payload data. Repository `assets/` has no raw effect resource table or stream dump.

## Latest field-control continuation

Added a source-backed join from actor-slot traversal and joypad state through action priority, direction decode, collision/vehicle fallback, and walk start. The A/L branch covers actor scan and no-actor reward lookup; reward tag/announcement routing joins operation 4 to `$82:E746` state 4 → `$82:E80C` → `$82:F9F2` inventory-add. Result `$02` takes packed insertion; 99-stack/no-empty-slot failures set carry and gate further item-selection setup when quantity is below 2. Exact UI intent, reward rows and map data remain open. The Select branch with `$057C` nonzero writes source `$FF` and enters `$83:83EB`; boot/screen clear `$057C`, and its only nonzero source store found is second-pad Select in the diagnostic-exposed routine, so retail reachability remains unproven. No original ROM/runtime fixture was used. See `research/field-player-input-to-movement.md` and `research/battle-encounters-turn-order-and-outcome.md`.


## Reward overflow selection continuation

Followed the capacity carry path from `$82:E80C` through `$82:E8B2` and the `$82:E8CB` inline mode dispatcher. Mode 4 targets `$82:B104`, whose item-list loop handles cursor/navigation, checks a nonzero selected ID through `$81:F194` bit `$20`; the clear-bit branch additionally requires `$7E:1562` to be zero before it can return through `$86:8B32`. `$82:E80C` copies DP `$31` to `$1562` immediately before dispatch. The object-reward caller sets DP `$31=0` and DP `$30=4` before `$82:E746`; the checked `$82:E80C` setup preserves these values, so the selector dispatch reaches `$82:B104` and `$1562=0`. `$82:8069` is a grid-fill routine that leaves `$31` alone. Other callers reuse DP `$31` for save-member results, selection-kind bytes, and Capsule IDs, so it remains context-local. The `$82:B14B` action table routes list indexes 0–4 to close selection, pending-item actions, list selection, inventory sort, and list selection; it contains no direct discard entry; indexes 2/4 can reach `$82:AB9A` through list selection when both slots match and `$7E:14ED=4`. That handler calls `$82:FC1F`; on its eligible path, `$82:FAF4` leaves the selected stack quantity in A, `$82:FC97` adds the clamped quantity to the saved per-item four-bit counter, and 16-bit `STZ` clears the full packed inventory word. `$82:B183` loops through pending-item actions; `$82:B1CE` calls the packed inventory add helper with quantity 1 for a nonzero selected ID, with no removal in that handler. The selector loop contains no packed-inventory write. The object-reward caller sets DP `$30=4` and `$31=0` before `$82:E746`; `$09CF` holds the reward ID and survives the initial capacity failure. After the conditional discard path, list index 0 calls `$82:B1CE`, which retries `$82:F9F2` using that staged ID in the checked path. Success depends on an available slot and eligible item classification. `$7E:14ED` is the cursor row for item index 2, initialized to 1 by item-selection setup and changeable through shared cursor input; whether the configured bounds permit 4 and authored row visibility remain open; `$82:E80C` itself does not retry after `$82:E8B2`. No ROM image/runtime session was used. Details are in `research/field-player-input-to-movement.md`.
## Packed-counter initialization boundary

The source path for `$81:EC56` (`Lufia2InitializeDefaultRecords`) calls `InitializeRecordBuffers`, which writes zero through WMDATA `$2180` after setting the WRAM port `$2181/$2183` to address `$09F0`, bank 0. Its `$7E8` writes cover `$7E:09F0..$7E:11D7`, exclusive end `$7E:11D8`; the packed item counter at `$7F:F080` is outside this direct clear. Separately, the pinned PC runtime's `SnesInit` hard-reset path zeroes all `$20000` WRAM bytes, so a fresh PC cold start begins with the counters zero; host console reset is a snapshot restore path instead. This does not establish original-hardware power-on contents or all writes before a new-game save. Report and coverage ledger updated. Source-only evidence; no new test or ROM/runtime check.
## Capsule feed item-record bit location

The `$82:C683` packed-counter gate tests `$8000` on a 16-bit word starting at decoded item-record offset `+$0D`; the tested high bit is therefore bit 7 of adjacent direct byte `+$0E`. This ties the feed condition to the loader's first-nine-direct-byte record layout but assigns no semantic label. The packed-counter, item-record, and Capsule feed reports are cross-linked through their existing index entries. Source-only trace; no ROM/runtime check.
## Capsule-feed adjacent-byte gates

The feed routine reads the item-record start at `+$0D` in two modes: an 8-bit `$20` test on byte `+$0D` and a later 16-bit `$8000` test on the word starting there, which reaches bit 7 of adjacent byte `+$0E`. These are distinct source conditions; their semantic names remain unassigned. The item-record and Capsule-feed reports now record the two-width relationship.


## Field actor capacity boundary

The session actor installer has no visible destination bound while scanning up to 63 ordinary descriptors and a separate reserved `$FD` descriptor. The 40-byte sprite array at `$7E:05D2` ends exactly where actor IDs begin at `$7E:05FA`; destination 40 therefore aliases sprite output onto actor ID slot 0. The parallel identity write lands at `$7E:0622`, actor-state slot 0. This makes the first overflow effect concrete at the source layout level, but there is still no per-map bank-$87 payload to show that a retail map reaches destination 40. See `research/party-field-actor-and-battle-roster-capacities.md`. The exact upstream clone and all derived Lufia records remain consolidated under `projects/lufia2/`; no changes were made to the pinned upstream source.


## Field actor capacity alias harness

Added `tools/field_actor_capacity_alias_test.c`; a fresh decomp-library configure/build passed, strict C11 harness compilation passed, and all 11 synthetic checks passed. Ordinary destination 40 writes sprite data to actor-ID slot 0 and identity to actor-state slot 0; `$80:C1A7` then clears flags at `$075E`, modifies object-state slot 0 at `$064A`, and writes tile X/Y at `$070A/$0732`. The reserved `$FD` helper writes `$FD` to actor-state slot 0, then its sprite overwrites actor-ID slot 0; its state-byte operation reaches object-state slot 0. These synthetic helper checks do not prove any retail scene can reach 41 matching actor descriptors. See the actor capacity report and README reproduction commands.


## Project location and first spell-list entry

The Lufia project hub is `/workspace/Arcanorum-worker/projects/lufia2/`. Its reports, tools, patch archive, and progress files are tracked by the Arcanorum-worker repository; `upstream/Lufia2SNESRecomp` is the pinned Git submodule at `8c0c315d` (upstream tag `v1.0.2`). The separate `/workspace/Lufia2SNESRecomp` checkout is a clean same-revision duplicate, with no source divergence; project documentation already identifies it as a workspace cache. The Arcanorum branch is pushed to its configured GitHub origin.

Spell-list first-open trace is now connected: `$82:B370` validates and stores the selected member, calls `$82:B5ED` to build DP `$2A` as that member's record base plus `$96`, then calls `$82:9984` and `$82:A658` to enter list input. The mapped sort action later reaches `$82:B3AD`; member switching returns through `$82:B5ED`. This closes the source-level initial pointer setup for the normal spell-list route. A separate indirect CONFIG MUSIC-left table bug can misdispatch to `$82:B3AD`; DP `$2A` on that route is unknown. Original-ROM/runtime outcomes remain unverified. No code change or test was needed for this source trace.


## Spell sorter indirect CONFIG misdispatch

Cross-checked `$82:B3AD` call coverage against the pinned upstream assembly and feature notes. The normal list route reaches the sorter through `$82:A6EB` after `$82:B370` has called `$82:B5ED` to bind DP `$2A`. However, `patches/RECOMP_FEATURES.md` documents a separate indirect route: the supported US CONFIG menu left table for MUSIC resolves to `$82:B3AD` because the `$82:BF51` table pointer overlaps the next instruction and produces `$AD $B3`. The host feature corrects the target to `$82:BFAD`; disabling it preserves the bad dispatch. DP `$2A` at that malformed route is not established, so do not project the normal spell pointer invariant onto it. Updated spell report and coverage. Source/patch documentation only; no runtime test or ROM file was available.


## CONFIG misdispatch inherited direct-page pointer

Traced the malformed CONFIG path into `$82:B3AD`. `$82:BF13` (`Lufia2MenuRunOptionsScreen`) dispatches selected rows through `$82:BF4F`/`$82:BF5B`; `Lufia2MenuDispatchInlineTable` stages the inline table pointer/target in DP `$5D/$5F/$60`, not `$2A`. Neither recovered local routine writes `$2A` before handing off to the selected target. The bad MUSIC-left row therefore enters the sorter with inherited DP `$2A`; prior callers and child setup do not yet establish its exact value. The sorter then uses that word as its 36-slot list base, so any precise corruption extent is unknown. Address note: upstream feature notes call `$82:BF3F` the CONFIG dispatcher, distinct from `$81:BF3F`, which the binding inventory identifies as battle item-command code. Spell report updated to remove a stale unresolved-first-open note and to record this distinction. Source-only trace, no ROM/runtime validation.


## CONFIG sound setting to SPC port request

Traced the correct `$82:BFAD` CONFIG sound target alongside the misdispatch. It toggles bit 0 of `$7E:0B54`, passes the new byte to `$80:9623` (`Lufia2SoundDriverWrite0D`), writes that byte to `$2140`, publishes mode `$0D` to `$2142/$2143`, then waits through `$80:9A0A` before options refresh. Exact audible meaning, original-ROM interaction, and SPC timing remain unverified. Updated audio report and coverage. Source-only trace; no additional test was needed.


## Erase path validation service correction

Corrected the save erase report: `$80:9037` is `Lufia2ValidateSaveFiles`, not a host SRAM-write service. After `$82:EE28` zeroes `$700000..$701FFF`, the validator checks four files from slot 3 down to slot 0. It calls `$80:90E5` for each checksum; on mismatch it calls `$80:911C`, which clears the work buffer and writes `$F0` to that slot's first SRAM byte. Its direct-page invalid-file byte is updated by one rotate per slot. The exact all-zero checksum results are not inferred. Updated save-flow report and persistence coverage; no runtime validation.


## Zeroed SRAM checksum determination

Resolved the all-zero erased-slot checksum: `$80:90FC` starts its 16-bit word sum at `$6502` and adds bytes `$700000 + slot*$0800 + $0004..$07FE` as little-endian words. After clearing, all added words and stored checksum bytes `$0002..$0003` are zero, so every slot produces `$6502` versus `$0000`. The validator therefore takes its mismatch/clear branch for slots 3..0; each gets header `$F0`, and its four rotate inputs yield invalid mask `$0F`. Added `tools/save_zero_sram_checksum_test.c`; a fresh decomp static-library build succeeded and all 30 archived C harnesses passed, including 4 zero-slot cases. This validates source routines with synthetic SRAM, not original-ROM runtime or host-file persistence. Updated save-flow report, README and coverage.


## Reset behavior comparison

Added a compact action matrix to the host reset report: startup reads/creates INIs and loads/migrates SRAM; Lufia's launcher Restore Defaults button is unavailable because its game-info has no `default_settings`; Ctrl+R restores the first-frame console snapshot while preserving SRAM; in-game Erase zeroes 8 KiB SRAM then validates all four slots and writes `$F0` empty headers. The matrix is scoped to the inspected call paths and does not treat external INI deletion as an in-app reset. Documentation-only consolidation; no test or runtime interaction.


## Party-stat display cross-check

The `$82:E4D5` shop-party renderer reads seven 16-bit member-record values beginning at offset `$29` and advancing by two, covering `$29,$2B,$2D,$2F,$31,$33,$35`. This confirms all derived outputs are displayed in a shared stat row but does not identify label text or remaining stat meanings. Maximum HP, maximum MP, and Agility remain the only named outputs supported by current source consumers. See `research/party-base-and-derived-stat-calculation.md`; exact label payload and ROM/runtime confirmation remain open.


## Capsule-to-party derived-stat join

`$82:D270` points the shared stat routine at capsule work record `$7E:10DF`, clears primary modifiers `$74..$84` and secondary modifiers `$86..$92`, then `$82:D283` writes six base-plus-growth values at `$51,$55,$57,$59,$5B,$5D` and calls `$81:F4D5`. These feed shared outputs `$25,$2D,$2F,$31,$33,$35`; no write to base offset `$53` appears in this six-value loop, so Capsule `$27` remains unexplained. Updated capsule and party stat reports, coverage, and this state note; code/source table values and UI meanings remain unresolved.


## Ancient Cave RNG counter reset boundary

The Cave floor prelude reads DP `$40`; the normal NMI path increments it and alternate-display routines reset it. Battle entry calls `ClearBattleWorkArea`, which writes `STZ DP+$40`; this aliases the named NMI counter only when D=0. The battle helper does not establish that register locally, so the possible effect on Cave's 1–32 prelude draws is conditional. Updated the Ancient Cave report and coverage; no transition runtime state was inferred.


## Battle caller direct-page join

Joined both battle routes to `$81:8821`. The world-map caller enters with D=0 but runs `$86:9DD6`/`$86:D32D` through a wrapper that does not recheck D. The field-player route is `$83:C1CC` → `$83:83E0` → `$83:83EB` → `$83:845B` → `$83:8474`; those wrappers also do not establish or check D. `BattleBeginSession` clears DP+$40, but an NMI-counter reset is proven only if D=0 at the actual battle entry. No Ancient Cave field-battle reset is established. Updated the Cave report and coverage with the call paths and limits.

The `$83:C1B4` function metadata explicitly labels DP/DB as dynamic and notes that its children preserve live boundaries. This rules out assuming D=0 for the player-triggered field path; it still does not provide the concrete D value for a particular encounter. The battle-start write aliases `$7E:0040` only for D=0.


## Unannotated event handler targets

Joined all 17 `EventOpcodeHandler` constants without byte-ID comments to their pinned target addresses and dispatcher family. Fourteen are handled by explicit `EventScriptOpcode` branches; three are selected by `Lufia2EventActorOpcode` after the fallback. See [the route table](research/event-opcode-unannotated-handler-routing.md). The target addresses do not reveal the original script-byte values; the `$80:E5A4` table payload and authored script reachability remain open.


## Save party output cursor

Traced the seven pack/unpack calls to exact output ranges. Each writes/reads `$3D` bytes, with the first at `$01F4..$0230` and the seventh at `$0362..$039E` relative to `$7E:3BC8`. Operation/source segments are recorded in the [save report](research/game-save-sram-and-state-separation.md). This closes the party cursor arithmetic, not the semantic labels for all packed fields or the trailing `$0411..$0434` gap.


## Save codec bit mapping

The save report now gives the exact 4-to-3 six-bit group formula/inverse, identifies the three stat lanes and their TDC-sourced eighth input, and maps the seven equipment bits plus high-pair/status slices. Algebra checks passed for the six-bit group domain, status byte, in-range two-bit pairs and equipment masks. These checks do not prove authored value ranges or the caller's live D; semantic labels and the 36-byte payload gap remain open.


## Save codec caller D

The field-diagnostics save call at `$85:83CA` has D=0, established by the menu entry guard and per-child return checks. The ordinary menu save caller at `$82:EB61` and the normal load path have no D contract in the inspected metadata; save/restore wrappers do not assign D locally. The codec's live-D behavior is therefore caller-dependent until the normal menu path is traced farther.

The ordinary save chain is now bounded through `$82:E95D` → `$82:EAF4` → `$82:EB61`; these parents only declare M/X conditions, and the nested children leave the caller's exact D unestablished. Do not treat this as proof of D=0.

## Latest bounded battle update

The shared outcome predicate `$85:93B7` is now joined to its three recovered call contexts: loop entry, after a prepared queued action, and one action-presentation checkpoint. Carry behavior and branch-specific continuation are recorded in the battle report and coverage. This sharpens the timing of the existing result scan without assigning result names or proving every battle-end cause. It remains source-only; the uploaded ROM is not present in this workspace, and runtime parity has not been tested.


The latest battle follow-up resolves the finish flag: `$85:93B7` sets `$80` in the battle-control byte via TSB. The main frame clears mode flags `$01/$02` while finished and exits after turn-processing; result-0 has a separate finalizer path. Result labels and child presentation semantics remain unverified.

A further result-path join shows result 0 enters the optional battle transition and `$81:D9E1` reward/report routine (party/Capsule experience, gold, item reward and a battle counter); nonzero skips that finalizer route. This supports the no-enemies result branch's reward continuation without claiming every exceptional exit or localized text meaning.


The result-zero sequence also sets A to decimal 29 for `$80:93FE` (`Lufia2PlaySong`) before entering battle rewards. This confirms a request value in the source path, not its authored track name or audible behavior.


Battle reward scaling is now stated as an exact source condition: low mask `$03` of `$7E:0B51` nonzero. The byte is also reused for save/session flow; its player-facing meaning and value at every battle-result caller are not proven.


Correction: the four empty-slot values `$00..$03` all clear resume bit `$80`, but they do not all clear destination mask `$02`. Indices 0/1 route to map `$03`; indices 2/3 route to `$68`. This is source-confirmed; map names and the rationale remain open.


The corrected startup destinations map to existing host L2RD metadata rows through the renderer's `runtime ID - 1` lookup: runtime `$03` → key `$02` (48×50, 16 paint records), and runtime `$68` → key `$67` (50×50, 45 paint records). This does not establish original map names, retail correspondence, or full room contents.

A cross-system census of `$7E:0B51` now links cold startup clear, title/field save-menu writes, session routing, alternate-display SRAM flags, and battle reward scaling. On the direct title empty-slot path, selected index 0/1 routes to map `$03`, 2/3 to `$68`, and indices 1–3 pass the reward scaler gate. This relationship is source-derived; it does not establish a named mode or eliminate computed/indirect writes.


The `$0B51` cross-system census now also traces its alternate-scene consumer: ``RunAlternateScene` at `$80:BACE` and text-command case `$80:BAC9` / child call site `$80:BAD1` reach `$8E:B2EE`, whose entry conditionally updates SRAM `$70:0000` using `$0B51` mask `$02` and low bit 0. Visible labels and complete SRAM flag semantics remain unknown.

The SRAM header trace now joins alternate-display bits `$02/$03` to title selection: those bits are shifted/masked into `$7E:1559`, the first slot of a 32-entry object-kind array later consulted by field object-parameter matching. Save writing carries the header low nibble into record byte 0 and slot selection replaces only bits 0/1. Semantic names and scene-rebuild lifetime for slot 0 remain unconfirmed.

The follow-slot review now closes the source-side writer census: `$7E:09A1..$09A5` is an action-history queue populated from three per-actor `$7F:E466 + actor_slot` latch writers, with the current value ORed with `$80` when a gated step completes. The queue retains no actor slot/member ID. The scene-party array has five scanned slots, with `$FF` marking unused entries; its relation to four menu/battle records remains open. Authored scene population and runtime action meanings still require bank-$87 records or a runtime trace. See `research/party-field-actor-and-battle-roster-capacities.md`.

Capsule form-state follow-up maps the seven `$11BB..$11C1` writer paths: selection writes `1`, reset normalizes nonzero to `1`, set-all clears the array, and successful special evolution/reversion sets/clears bit `$08`. The form refreshers use the complete state byte as a direct `$8E:E485` index; an evolved state `9` therefore reads `$8E:E48E`, adjacent to the next named table at `$8E:E48A`. The source and a synthetic harness confirm this address path, but original bytes, intentional overlap, and visible meaning remain unknown. See `research/capsule-monster-data-growth-and-feeding.md`.

The Capsule battle trace now separates queue scheduling from parameter loading: the queued actor `$10` selects a turn record through `$85:CDAA`/DP `$B5`, then the Capsule action route loads through `$85:CDD0`/DP `$B8` before reading the 16-bit field at `$7F:F456`. Turn marker and priority do not establish that value. The selected pointer words, record contents, and authored parameter range remain unknown. See `research/capsule-turn-queue-and-action-routing.md`.

- The battle item-command builder `$81:BF3F` now has two additional raw item-record consumers documented: it forwards bytes at offsets `+$10` (before the 12-byte name) and `+$0F` (after quantity/unit output) to `$2118`; `+$0D` contributes a high-bit gate. These are confirmed PPU stream positions only; field meanings and the rendered tilemap remain unresolved. See [item record layout](research/item-record-layout-and-loader.md).
- A follow-up to the item-record consumer census maps battle action reads at `+$18`/`+$16` (the primary word and its zero-value fallback passed to the message builder) and `+$30` (an effect-path byte). Exact message contents and effect mapping remain unavailable. These battle callers do not prove that the menu application's separate `+$16` use has the same semantic meaning. Details: [item record layout](research/item-record-layout-and-loader.md).
- Added the normal battle attack's `+$1A` item-record consumer: `$81:A8A8` reads its word for an attack message, uses an actor-dependent bank-$85 fallback when zero, and repeats the read for a target-record item. Message data and pointer values remain unavailable. See [item record layout](research/item-record-layout-and-loader.md).
- Added `tools/item_record_loader_test.c`, exercising the actual `$81:F1C5` loader on synthetic banked data with SNES low-WRAM mirrors. The harness passes 84 checks for name copy/termination, nine direct bytes, mask-bit slot routing, sparse/full records, little-endian words, and repeated-load behavior: slots 0–15 are cleared but inactive slots 16–31 retain bytes beyond the `$0B77..$0BAC` clear range. This tests the source decoder with fixtures only, not retail record contents or ROM parity. The complete strict-warning C runner now passes all 36 harnesses.
- The loader's retained upper-slot behavior now has a focused follow-up: with all 32 words loaded and all masks then cleared, slots 0–15 read as zero after the next load, while slots 16–31 retain their earlier values because the loader clear stops at `$0BAC` and those slots begin at `$0BAD`. Whether any consumer can read an inactive stale slot remains an open consumer/mask-gate join.
- Joined the loader's highest fixed-offset consumer at `+$34`: the item description path reads it as a secondary-description ID and uses a nonzero ID to select a six-byte record through bank-$84 table `$84:8F10`. It falls within the cleared range. The checked decomp C reference census found no named fixed consumer beyond `+$34`, and none of optional slots 16–31; native-listing-only or unimplemented paths are not excluded.
- The item-record `+$10` byte now has a named source consumer: `$80:8B73` `MenuItemName` reads `$0B87` as `ITEM_ICON` and stores it in the low byte of an item-name tile. `$81:BF3F` emits the same byte before each battle item name. The icon/tile role is source-confirmed; authored icon values and graphics remain unavailable.
- Continued battle encounter reconstruction: field map selection resolves a map-indexed table base at `$97:B9AC`, then indexes encounter slot; Ancient Cave map `$F0` instead indexes `$7F:F966` directly. The generated encounter input indexes four words at `$97:BE93`, and the ordinary battle loader writes six group keys plus a packed group-flag byte into a 10-byte field record (zeroing its last three bytes). The special `$FF` source route resolves `$97:C53D` rows and reads six group keys, six coordinate pairs, a skipped byte, experience/gold words, and three control bytes. Table contents and authored meanings remain unavailable. See the [battle report](research/battle-encounters-turn-order-and-outcome.md).
- Added `tools/field_encounter_selection_test.c` for `$81:8351`. Its 22 checks exercise the normal-map pointer-base-plus-slot lookup, the Ancient Cave direct table path, the slot-times-10 hardware multiplier result, selected index/DB and child call, state restoration, and rejection of slot `$20`. The full strict-warning C runner now passes all 37 harnesses; fixtures are synthetic and do not supply authored table values.


The `$FF` special battle encounter loader now has `tools/battle_special_encounter_test.c`: 19 synthetic checks cover the table-pointer/row reads, interleaved X/Y bytes, `$FF` group skips, enemy counts, EXP/gold, trailing control bytes, background, child calls, and caller stack/DB restoration. The strict-warning aggregate runner passes 38 C harnesses. This validates the source routine against controlled inputs only; bank-$97 authored row data, actual dimension child behavior, and ROM/runtime parity remain open. Project files and the pinned clone remain under `projects/lufia2/` in this workspace repository.


Followed the `$FF` row's three control bytes beyond loading. Setup call order confirms row `$18` reaches `BattleApplyScenario` as values 1/2/3 (two party layouts and an encounter flag); `$19` feeds battle mode/finished bits; `$17` gates special-party palette/grid and conditional-sound behavior. Documented context-dependent WRAM aliases and preserved the distinction between source consumers and unavailable authored row values. No runtime or ROM data was used.


The special encounter harness now invokes the real `$81:FBC6` and `$81:FB8E` source routines with synthetic tables instead of returning hard-coded packed dimensions. This verifies the table-index chain and stored width/height slots while keeping every input synthetic; actual table payloads remain unavailable. All 38 harnesses still pass.


Extended the same synthetic special-row harness through `BattleApplyScenario`: row selector 2 applies the mapped fixed party layout, and selector 3 writes the encounter flag. The special row's other synthetic selector values remain fixture choices. All 38 harnesses pass.


Added `tools/field_battle_return_test.c` for `$83:83EB`. Twenty-eight assertions exercise result-0 returns for ordinary sources and `$FF`, including that `$FF` skips the actor-contact rescan but still starts event-list entry 6 with X=0/Y=$0C. Result-1 tests cover the `$F0` Cave defeat route and the ordinary `$83:ACEF` handoff. The bus simulates fade completion by clearing the flag on read; it does not test NMI cadence or visual behavior. The aggregate runner now passes 39 C harnesses.


The field battle-return harness now calls the actual `Lufia2FieldStartEvent` routine from its synthetic `$80:E722` child. With the no-event-block bank sentinel `$FF`, the nested routine returns at `$80:E72A` and leaves all event-slot timers untouched. This adds a checked no-op return case; map-specific event list contents and reachable event starts remain open. The field transition harness now passes 28 checks; the aggregate still passes 39.


`tools/field_event_start_list_test.c` now runs `Lufia2FieldStartEvent` on a synthetic event block. It verifies battle-return selector Y=`$0C` resolves list key 6, follows the relative pointer to a staged script, initializes one slot and copies the probe context; a missing key ending in `$FF` leaves the slot unused. Ten checks pass after adding first-free and all-armed allocator cases; the aggregate runner passes 40 C harnesses. No authored event block data was available or inferred.


The field event-start harness now tests allocator boundaries as well as pointer lookup: nonzero timer `$7F` is treated as free by the sign-bit gate, and an all-eight-armed fixture wraps to slot 0 and writes a new event there. Ten checks pass. Source behavior is confirmed; whether all slots can be armed in ordinary play and the consequences of replacing slot 0 remain open. Aggregate: 40 C harnesses pass.


Added `tools/event_active_slot_start_end_test.c`, which runs the real event script dispatcher on synthetic opcode `$63` with all eight timer slots armed. It confirms the nested start runs before current-slot end: the new event is staged in slot 0, then the current slot is disarmed; when current slot is 0, the new pointer remains but its armed timer is cleared. Ten assertions pass. This is a source behavior under controlled state; actual script bytes and all-eight reachability remain unknown. Aggregate C harnesses: 41 pass.

## Current continuation: event timer full-tick dispatch

Added [`event_timer_tick_dispatch_test.c`](tools/event_timer_tick_dispatch_test.c) under the Lufia II project archive. It invokes the actual `Lufia2FieldEventTimerTick` source path with two synthetic `$81` timers and two synthetic `$00` end scripts. Its recording bus confirms sequential same-tick behavior and timer writes: slot 0 decrement/end, then slot 1 decrement/end. Ten assertions pass. The run is source/harness evidence only; no commercial ROM or runtime capture was used, and authored slot occupancy/frame cadence remain unknown. The aggregate runner currently includes 41 C harnesses plus the resource codec smoke executable.

## Workspace verification (2026-12-30)

- Aggregate synthetic C runner: 42 `*_test.c` harnesses plus `resource_codec_smoke.c` all pass.
- Python tool suite: 31 tests pass.
- Fresh full PC-project configure in `/tmp/lufia2-pc-build` completed native static analysis and emitted/reused all nine banks (34 roots, 1,543 exact AOT variants, 9 LLE variants), then stopped because the host is missing OpenGL development headers/libraries. `CMakeLists.txt` forces `SNESRECOMP_PLATFORM_ENABLE_OPENGL=ON`; SDL console mode does not remove that renderer dependency. The fresh configure was blocked, but the already configured `build/audit-linux-runtime-gl` tree was incrementally rebuilt successfully: `Lufia2Recomp` is an x86-64 ELF and `ldd` reported no missing libraries. This is an incremental build of an existing configured tree, not a clean configure in the current container.


The full-project analyzer input at `/tmp/lufia2-pc-build/generated/program/usa.bin` was assembled by the pinned `scripts/program_listing.py` from `recomp/program/usa.asm`. That script explicitly leaves graphics, text, maps, and sound zero-filled, so this is a code-analysis image, not the commercial ROM or a playable game image. The analyzer completed 34 roots / 1,552 exact variants / 100,980 edges; code generation emitted nine banks (1,543 exact AOT variants and nine LLE variants). No fresh ROM hash or gameplay run was performed.

Added [`party_menu_membership_capacity_test.c`](tools/party_menu_membership_capacity_test.c): 411 synthetic checks pass for four member insertions, duplicate/full rejection, middle removal and pointer rebuild, a final-member removal guard, and all `$00..$7F` duplicate-ID inputs. This directly validates the source-level menu-party capacity and duplicate path; the 40 field actor slots remain a different shared NPC/actor capacity.

Added [`capsule_stat_growth_test.c`](tools/capsule_stat_growth_test.c): 9,504 assertions pass across 2,376 synthetic combinations. Source arithmetic is now explicit: rate index `stat*8 + floor(counter/16)`, compare that group with the selected form, apply 0/1/2 right shifts, accumulate in 16 bits, then shift the sum right four. Expanded [`capsule_experience_threshold_test.c`](tools/capsule_experience_threshold_test.c) to 258 passing synthetic checks: 16 levels under two fixture factors, 20 experience-range cases, and four level-up branch cases. It covers the 24-bit threshold accumulator, Mode 7 multiplier recurrence, wrap-before-cap behavior, direct cap at level 98+, the context-dependent `$113E/$1141` fields, level-up comparison/carry paths, and saved-state writes. Original factor/stat table values and retail thresholds remain unknown. Aggregate count is 44 C harnesses plus the resource-codec smoke executable.

Previous workspace recheck: `tools/run_synthetic_c_harnesses.py` passed all 44 C harnesses plus the resource-codec smoke executable (45 total), and `cmake --build build/audit-linux-runtime-gl --parallel 3` completed. This remains an incremental build and synthetic source validation; the clean-configure prerequisites and original-ROM runtime checks are still open.

## Bank-$96 character record selector parser

Added `tools/bank96_character_record_selector_test.c`, which calls the actual `$81:FC0B` constructor against synthetic bank-$96 records. It verifies selector 5 consumes but does not copy its `$BEEF` payload, selectors 6/7/8 write destination words `$48/$4A/$4C`, high selectors 133/134/255 exercise the 8-bit shift and carry into 16-bit addition, and the character ID/name plus return/DBR/stack state. The aggregate runner passes 46 C harnesses plus resource smoke (47 executables). The fixture models `$96:09F2` as the low-WRAM mirror `$7E:09F2`, resolving the apparent caller/DBR mismatch from the USA listing plus the pinned SNES memory map. No authored record bytes or ROM runtime were used.

## Spell menu stable partition

Added `tools/spell_menu_stable_partition_test.c` around the actual spell-member preparation, member-pointer resolver and `Lufia2MenuSortSpells` routine. A synthetic member slot confirms DP `$2A` resolves to the selected record base plus `$96`, and the member MP byte is published. A synthetic 36-slot list with four spell IDs, a hole and remaining `$FF` entries is then stably partitioned by fixture record flags. All 44 assertions pass, including every output slot, child calls, return PCs and CPU context. Aggregate runner passes 47 C harnesses plus resource smoke (48 executables). Fixture flags are invented test inputs, not retail spell data or a claim about group labels.

## Enemy battler-script route

Added `tools/battle_enemy_script_route_test.c` around `$81:B1C9` and `$81:B1A3`. It invokes actual battler-pointer lookup `$81:C5CF`, character pointer helper `$81:FCE2`, and relative-script adapter `$81:FAC9`. Synthetic battler offset `$4567` plus character key `$37` resolves to VM pointer `$96:EB27`; zero battler offset selects `$85:EF20`. Configured offset `$0102` plus base `$A000` selects `$96:A102`; configured zero selects `$85:EF20`. All four cases pass with expected return and CPU state. This is a controlled source-call-chain check, not an authored enemy AI/record/script result. Aggregate suite has 48 C harnesses plus resource smoke.

Added `tools/battle_script_vm_action_request_test.c`, which calls the actual `$85:B452` interpreter with synthetic `$21`, `$22`, `$28`, `$29`, `$2A`, `$2B`, `$2C`, `$2D`, `$2E`, `$37`, `$3E`, `$41`, `$53`, and `$54` streams. It checks action-code/argument values, operand widths, movement-record writes, `$22` arithmetic over two fixture stats, both `$37` branches, both `$2D` capacity outcomes, both `$2C` spell-usability branches using synthetic spell/stat data. All seventeen cases return through the end opcode with stack, DBR, widths, and cursor verified. For `$2D`, the unavailable branch preserves the prior action code and argument while setting condition 2. Authored spell-table and actor values remain unknown. This is source-level behavior with synthetic bytes; authored streams and retail handler-table values remain unknown. The aggregate runner passes 49 C harnesses plus resource smoke. The VM entry/cursor precondition is recorded in the [action-request report](research/battle-script-action-requests.md).

## Enemy script table data boundary

`$96:85C0` resolves to image offset `$0B05C0`, packed game-data run 1220 (`tables`, `[0x0A8000,0x0B8000)`). The code-only USA listing's zero bytes at that address are placeholders, not evidence that the bank-$96 character/script pointer table is empty. Exported `gamedata/tables.dat` and the exact ROM are absent, so entries and script content remain open. The reusable `gamedata_run_inventory.py --address 96:85c0` lookup and the battle report record this boundary.

## Bank-$96 character pointer arithmetic

`$81:FCE2` masks the byte ID in 16-bit A, doubles it to a 0..`$01FE` table byte offset, reads a 16-bit bank-$96 relative word, and adds `$85C0` with 16-bit arithmetic. It has no local table/ID/pointer bound check and restores Y/DBR; the actual relative words remain unavailable. New `bank96_character_pointer_test.c` checks the actual helper for all 256 synthetic IDs and register/stack state (1,792 assertions); it does not validate authored data.


## Latest save and event-variable work

- `field_save_state_transfer_test.c` passes 1,892 synthetic checks over the five field-state spans, scalar copies, CPU restoration, and the `$7E:3BAA` destination overlap. Source intent is unresolved.
- The raw `$7E:09DF..$09E7` save window has context-specific world-map, text-command, and field-reset uses; `$09E5` remains unidentified.
- `event_slot_variable_operand_normalization_test.c` passes 35 source-execution checks. `$FB..$FE` read four declared variable planes; `$FF` computes `$7F:D17C`, the event-slot X array. `event_object_bit_slot_x_alias_test.c` invokes the actual `$A0` handler, then capture and restore: fixture masks at `$7F:D09D` are overwritten at `$7E:3BAA` by `$7E:09DF` and restored as that scene byte. This verifies the composed source path, not authored use or intent.
- The full aggregate passes 89 C harnesses plus resource-codec smoke (90 programs). No ROM runtime was used.


Lufia host config follow-up: `run_lufia_ini_reader_harness.py` compiles against configured target flags and the source-including harness passes 22 checks on actual `ReadIniText`/`ReadIniBool`, `EnsureDefaultConfig`, and `EnsureDefaultPlatformConfig`. The POSIX directory-stream fixture confirms an immediate read error becomes no text match or the Boolean fallback. Injected two-byte reads are joined correctly by glibc `fgets`; an injected error after partial matching-line bytes makes this glibc `fgets` return `NULL`, which the helper maps to no match. This is libc-specific observed behavior. Duplicate-first, comments, empty/invalid fallback, truncation, open failure, absent-only default creation, partial-file preservation and long-line chunk behavior are covered. Generic `ParseConfigFile` remains outside the harness.

## SPC song-start command

`tools/spc_song_start_test.c` executes the native SPC driver command `$02` with a synthetic song header and order list. Seven checks confirm host acknowledgement, MUSIC_PLAYING/idle return, active percussion-track setup, transpose/order cursor advancement into the selected pattern, initial track wait state, tempo/effect timer targets, and acknowledgement clear. Fixture values are explicit; boot handshake is isolated and no authored song header, original timing, or PCM output is established. The strict-warning aggregate now passes 160 C harnesses plus resource-codec smoke (161 programs total). Exact-ROM runtime comparison remains blocked by the unavailable matching ROM image.

## SPC pattern note decoding

Added `tools/spc_pattern_note_test.c`, which runs the native `SpcMusicTick` and `SpcProcessTrackEvents` path on a synthetic pattern. Five checks confirm a four-byte long-note event, a one-byte short-note event that reuses prior duration/gate/velocity, transpose addition, pattern cursor movement, and track wait scheduling. Gate time is zero in this fixture so no note-on is queued; this isolates event decoding and does not test pitch-table/audio output or authored patterns. The strict-warning aggregate passes 161 C harnesses plus resource-codec smoke (162 programs total).

## SPC pattern command sequencing

Added `tools/spc_pattern_command_test.c` around the native `SpcProcessTrackEvents` parser. Four checks confirm `$F1` volume and `$F2` pan values, their command widths, `$F3` wait duration, and immediate chaining when a command writes zero wait. A sequence of zero-wait volume/pan/wait commands advances from the first to the positive-wait command in source order. Synthetic bytes only; authored pattern inventory and audio output remain unknown. The strict-warning aggregate passes 162 C harnesses plus resource-codec smoke (163 programs total).

SPC pattern-command harness expansion: the same actual parser test now covers `$F0` vibrato phase reset/amount, `$F4` tempo and effects-timer reload/control writes, and `$F6` pitch scaling in addition to `$F1/$F2/$F3`. It passes six strict-warning checks. These remain synthetic command fixtures, not authored song or SPC timing evidence. Full aggregate: 162 harnesses plus codec smoke (163 programs), all passing.

## SPC finite loops and pattern end

Added `tools/spc_pattern_loop_end_test.c` around native `$FB/$FC/$FD` handling. Four checks verify a three-pass loop records the body and clears its loop level at completion, resumes after `$FC`, advances the order cursor into a following pattern at `$FD`, increments the per-track pattern counter, and deactivates the final track when the order list reaches `$FF`. An infinite-loop fixture is intentionally not run because it has no terminating event; all tested bytes are synthetic. Strict-warning aggregate: 163 harnesses plus resource-codec smoke (164 programs), all passing.

## SPC note-to-pitch arithmetic

Added `tools/spc_note_pitch_test.c`, executing actual `SpcSetNotePitch` against synthetic ARAM tables. Three checks cover semitone table lookup, an octave-7 right shift from a fixture base value, the source behavior when octave is 8 (repeated shifts reach zero), and a zero-high-byte table entry that bypasses octave shifting. Synthetic tune bytes `$01/$00` preserve the selected pitch in this fixture; this does not identify the meaning or authored values of instrument tuning bytes. The exact ROM pitch tables are unavailable for comparison. Aggregate strict-warning C run passes 164 harnesses plus resource-codec smoke (165 programs).

## SPC scaled and modulated pitch output

Added `tools/spc_pitch_output_test.c` around actual `SpcWritePitches`. Five checks cover `$80` pitch scale with low-nibble clearing, zero scale's 16-bit doubling, a nontrivial split-byte scale, positive/negative sign-magnitude vibrato deltas, and emitted DSP pitch bytes for an active voice. Fixtures are synthetic and do not establish authored tables or audible equivalence. The strict-warning aggregate passes 165 C harnesses plus resource-codec smoke (166 programs).

## SPC volume and pan output

Added `tools/spc_volume_pan_output_test.c` around actual `SpcWriteVolumes`. Four checks verify music fade truncation, center-pan halving, left/right biased pan byte rounding, mono channel output, and suppression of stereo inversion in mono mode. Synthetic active-track and mixer settings only; authored volume/pan values and audible parity remain unknown. Aggregate strict-warning C run passes 166 harnesses plus resource-codec smoke (167 programs).

## SPC echo setup and voice ownership

Added `tools/spc_echo_setup_test.c` around actual `SpcSetupEcho` and `SpcWriteEchoEnable`. Five checks verify delay-zero setup, one-delay-unit selection of ESA `$F8` and clearing pages `$F8-$FF`, the 8×3340-cycle clear delay, DSP flags restoration, and the combined mask `(music & owned) | effects`. Delay values and voice masks are synthetic; original song echo-delay distribution and audible echo behavior remain unverified. Aggregate strict-warning C run passes 167 harnesses plus resource-codec smoke (168 programs).

## Current persistence/config recheck

Re-ran `run_lufia_ini_reader_harness.py` (22 checks), `run_lufia_ini_writer_harness.py` (5 checks), and `run_generic_config_roundtrip.py` (passed) against the configured pinned build/dependency, then rebuilt `Lufia2Recomp` with `cmake --build build/audit-linux-runtime-gl --parallel 3 --target Lufia2Recomp` successfully. The source distinction is confirmed: missing INIs receive compiled defaults at startup; existing partial/malformed files are preserved and parsed; per-key writes update settings in place. The default `Ctrl+R` binding is `ResetConsole`, which loads the captured power-on snapshot while preserving SRAM and does not write either INI. Lufia's launcher does not provide a live whole-file reset route because its game-info leaves `default_settings` null. See `research/host-settings-console-reset-persistence.md` for exact call paths and generic parser boundary.


## INI default-file flush error handling

The local INI reader harness now passes 70 checks, including injected buffered write failures for both compiled-default creators. These checks first failed against the pinned source because both functions ignored `fclose` errors; the local source change now reports failure when buffered output cannot flush. Writer harness passes 5 checks, console-reset harness passes 8, and the Linux host build links successfully. The source is a pinned Git submodule, so this Walker repository records the change as [`patches/host-ini-flush-error.patch`](patches/host-ini-flush-error.patch); the local submodule checkout used for the successful build is modified but no upstream/submodule commit was created. Applying it requires the submodule at its pinned revision and `git -C projects/lufia2/upstream/Lufia2SNESRecomp apply ../../patches/host-ini-flush-error.patch`. This is a host configuration error-reporting correction, outside the SNES game logic.


## Dialogue prompt timer strict-expiry case

Expanded `tools/text_prompt_tick_test.c` from five to six actual-handler scenarios. The new timer 3 / elapsed 3 / state `$08` fixture confirms the increment to 4 crosses the unsigned compare, clears the close-request text state, and returns with stack and program bank restored. The equality case remains a wait; the `$FF` elapsed wrap and the documented `$FF` timer stall are still synthetic source observations, with authored script usage unknown. Full aggregate: 178 direct harnesses, three dedicated harnesses, and one codec smoke program passed (182 programs total).


## Dialogue prompt button gating

Extended the prompt-tick harness to nine scenarios. Newly pressed A (`$80`) and L (`$20`) with corresponding held bits take the close path; X (`$40`) with held/pressed bits stays waiting. The timer-expiry and modulo-wrap cases remain covered. These checks call the actual prompt handler with synthetic direct-page input state; they do not establish authored scripts or retail input timing. The strict-warning aggregate passed 178 direct harnesses, three dedicated runners, and one resource-codec smoke program (182 programs total).


## Exhaustive dialogue timer byte-domain check

The prompt tick fixture now covers every timer/elapsed byte pair (65,536 combinations) by calling the actual handler and checking elapsed mutation, expected wait-versus-close result, stack and program-bank return. Timer zero preserves elapsed and waits absent a matching newly pressed button; nonzero timers increment modulo 256 and take the source comparison branch. Separate fixtures check A/L acceptance and X rejection. The dedicated harness reports 10 groups passed; the full aggregate passed 182 programs. This exhausts this handler's byte-domain decision table only; it does not establish authored timer values, scripts, or original runtime data.


## Battle effect yield boundary

Added `tools/battle_effect_yield_test.c` with two actual-handler cases. It verifies resume cursor save from DP `$C3`, reload delay to frame timer, accumulator composition, DBR restoration and opcode-call-frame drop returning to `$81:8C59`; the zero-delay fixture also preserves timer zero. Full synthetic C aggregate: 179 direct harnesses + 3 dedicated runners + resource-codec smoke, 183 programs total. Authored effect operands, command table contents and original visual timing remain open without ROM data.


## Battle effect delay-to-yield composition

The ordinary yield fixture now composes actual `$81:917F` (`DELAY`) with `$81:9169` (`YIELD`). A synthetic operand 5 at bank `$95`, pointer `$8123` is consumed; the stream pointer advances to `$8124`, the slot reload-delay field becomes 5, and yield saves `$8124` and copies 5 into the frame timer before returning through `$81:8C59`. The zero-delay direct-yield boundary remains separately covered. The 183-program strict-warning C aggregate passes.


## Battle effect repeat counter

Added an actual-handler three-case test for effect repeat: count 1 decrements to zero and continues after the command; count 2 decrements to 1 and restores the loop target; count 0 underflows to `$FF` and also restores the target. It checks cursor, flags, slot X, DBR and return PC. The full synthetic C aggregate passes 180 direct + 3 dedicated + 1 codec smoke program (184 total). Authored loop conventions and nested-loop data remain unknown.


## Battle effect jump and counted loop

Added a two-route actual-handler fixture: the word JUMP replaces the DP `$C3/$C4` stream cursor with its 16-bit operand; counted LOOP_START consumes its 8-bit count, records the post-count cursor at slot offsets `+$07/+08`, and the first Repeat decrements the counter and restores that saved cursor. The uncounted REPEAT_START/REPEAT_JUMP pair is source-mapped separately at slot offset `+$05` and has not yet received an actual-handler fixture. Full strict-warning C aggregate: 181 direct + 3 dedicated + 1 resource-codec smoke (185 programs).


## Battle effect uncounted repeat pair

Extended the effect flow fixture to directly execute REPEAT_START and REPEAT_JUMP. The synthetic stream word `$9000` becomes the live cursor, the cursor after the two-byte operand (`$8125`) is saved at slot offset `+$05`, and REPEAT_JUMP restores `$8125`. Combined with the counted-loop and word-jump cases, the effect control fixture now has three passing routes; aggregate remains 185 C programs. Both effect loop families now have actual-handler fixtures, though authored table/stream values are still unknown.


## All counted effect loop levels

Expanded `battle_effect_flow_test.c` to exercise all four independent counted-loop levels: each actual `LOOP_START` variant consumes the count byte, writes its separate count/target slot span, and each corresponding next handler decrements and restores the loop cursor on a nonzero count. The existing level-1 path uses `Lufia2BattleEffectRepeat`; levels 2–4 use their dedicated next handlers. The harness now has six route groups including word JUMP and uncounted repeat start/jump. The 185-program aggregate passed.


## Battle effect field-conditional branch

Extended the actual effect-flow harness with equality/mismatch cases for `$81:91B7`. It verifies the staged branch target, selector-plus-slot field address, low-byte compare, branch to `$9000` on equality, and saved continuation `$8127` on mismatch, plus return stack/DBR. Values are synthetic; the compared slot byte's gameplay meaning and authored stream fields are unknown. The full aggregate passes 181 direct + 3 dedicated + 1 codec smoke (185 programs).


## Battle effect skip-argument operand

Added an actual-handler check for `$81:9BA3`: the synthetic effect stream operand byte is consumed once, moving the cursor from `$8123` to `$8124`; return PC and accumulator-width restoration are verified. The broader flow harness now has nine route groups. No authored operand stream is claimed.


## Portrait stream selection table index

Added an actual-handler 18-case fixture for `$81:94C1`: all 4 target-slot indices × all 4 synthetic party IDs resolve the expected word through the active stream-base table, while selector 4 and `$80` hand off without changing the cursor. The source reads party IDs via the bank-$00 mirror at `$153D+index`, a nuance captured by the fixture. This does not identify real party/portrait table values or graphics.


## Stationary battle effect actor presets

Expanded `battle_effect_actor_preset_test.c` to cover ten actual stationary/moving actor command wrappers under a 94-slot full-pool fixture: default, half-turn, stream angle, diagonal, rightward `$10`, upward `$F0`, and stream vertical speed `$37`. It verifies the spawn-script word, staged bytes, stream cursor, unchanged active count and allocator boundary. This does not test successful render/animation or authored values.


## Battle effect script spawn wrappers

Added two actual-wrapper fixtures for zero-position and centered script spawning. Each consumes the script ID; zero-position writes `(0,0)`, centered writes `(x=$80,y=stream byte)`, and both reach the expected full 30-slot handoff without changing the active count. The centered form advances by one extra operand byte. This does not verify successful allocation or authored script IDs/positions.


## Moving actor allocation and signed velocity

Added an actual successful moving-actor spawn fixture at the first free actor slot. Synthetic input bytes `$80/$FF` sign-extend to 16-bit velocities `$FF80/$FFFF`; copied parent parameters, script pointer, attributes, initial zero positions and active-count increment are verified. This establishes source-level storage behavior, not authored stream values or visible motion.


## Battle effect scripts for selected targets

Added actual-source zero-target and single-target fixtures for `Lufia2BattleEffectSpawnScriptsForTargets`, including the real free-slot finder. The one-target case checks child script pointer, copied parameters, signed-byte position bytes, adjustment, target record byte minus one, active count, and caller Y/stack. The zero-target route consumes its script operand but allocates nothing. All target/enemy bytes are synthetic; authored target lists remain unknown.


## Multi-target effect script iteration

Expanded the selected-target script test to synthesize two enemy records. The actual wrapper and slot finder allocate the first two free script slots, increment the shared count twice, step enemy records by 11 bytes, and copy both records' positions/adjustments and decremented target bytes, while preserving parent parameters and returning the caller Y/stack. Zero-target path remains covered. No authored target count/list is inferred.


## Target-script full-pool boundary

Added a 30-active-script fixture for selected-target spawning. It verifies handoff at `$81:8FC2`, preserves the staged stream pointer and leaves the active count at 30. The zero-target and two-target routes remain passing.


## Enemy battle-effect script loop count boundary

The separate `Lufia2BattleEffectSpawnEnemyScripts` source path reads the target byte at `+$0A` in 11-byte enemy records and uses an 8-bit do/while counter. Its actual-source harness confirms count 1 reads one row and a synthetic count 0 wraps through 256 rows, without allocating children when every target byte is zero. Authored count values, valid WRAM extent for the wrapped path, and retail reachability are unknown. See the battle-effect VM report and `tools/battle_effect_enemy_script_loop_test.c`.


## Current clean-tree PC-port build

Rebuilt the desktop executable with `cmake --build build/audit-linux-clean-gl --parallel 2`; Ninja regenerated native continuations, compiled the affected decomp/host sources, and linked `Lufia2Recomp` successfully. The aggregate synthetic harness run recorded immediately before this build passed 187 direct C harnesses, 3 dedicated programs, and the resource-codec smoke (191 total). The separate `build/lufia2-pc` directory has only a CMake cache and no generated build file; it is not the successful build tree. This verifies compilation and source-level fixtures, not launching against a retail ROM or 1:1 gameplay parity.


## Audit test registration boundary

Ran Python unittest discovery from the archive root; all 42 tool tests passed. `ctest --test-dir build/audit-linux-clean-gl -N` reports zero registered tests because `SNESRECOMP_PLATFORM_BUILD_TESTS=OFF` in the build cache, and the pinned root CMake forces that option off. The dedicated source-level C aggregate remains the executable check path (last run: 187 direct + 3 dedicated + 1 codec smoke = 191 programs); zero CTest registrations should not be reported as those harnesses having run under CTest.


## Reproduced semantic/native inventory counts

Added a small inventory tool and report based on the active source pins. `functions.toml` contains 2,307 unique entries, all metadata status `verified`; the successful build manifest contains 1,552 mode-specific CFG variants (1,521 AOT-eligible, 31 LLE-only) across 34 root contexts. Their instruction-count sum is 329,275 across variants and may double-count ROM addresses across M/X states. These are separate inventory units, not completion percentages or runtime coverage. The pinned upstream `NATIVE_RUNTIME_AUDIT.md` names different root/decomp revisions and its replay metrics are not attributed to this checkout. See `research/native-coverage-inventory.md`. The tool and its tests pass against the active manifest.


## LLE-only native CFG boundary details

The 31 LLE-only mode variants group into 30 entry addresses; 21 match named `functions.toml` entries and nine are one-instruction BRK nodes absent from that function metadata. Overlapping analyzer reasons include structural poison/BRK sites (27 variants), truncated call continuation (10), unproven callee exit/direct-call edge (9), and suppressed indirect-call edges (2). In the pinned analyzer, AOT is refused for structural poison, unproven callee exits, unstable exit facts, or truncated continuations; the suppressed indirect edge alone is not a refusal condition. This is native CFG status, not a claim of missing semantic C or reachable retail behavior. The inventory tool now prints these families and address matches; exact-ROM validation remains open.

Follow-up on `Lufia2MainNmi` (`808638:M0X0`): NMI calls `$80:0067` and `$80:006C` conditionally based on DP bytes `$6A/$6F`. Those bank-$80 low addresses alias WRAM callback stubs. Runtime initialization creates `JSL $000000; RTS` templates, then scene setup writes target word and bank byte. The native bridge allowlist maps six callback targets to Intro, Menu, Field, Battle, Select Screen, and World Map NMI routines. `nmi_wram_callback_test.c` checks runtime template initialization, scene target installation, both callback dispatch/return routes, stack restoration, and primary/secondary callback gates (17 checks). Source census found no explicit nonzero `$6F` installer; field reload copies D low byte into the gate, while boot/setup paths clear it. This does not prove the secondary callback is unreachable because native/data-driven or uncovered writes remain possible. Allowlisted targets are source/bridge facts; retail timing and target occurrence remain unverified.

Extended the `$6F` census to the checked-in USA listing. Its six direct textual references are three zero stores in startup/default setup, one `LDA $6F` at NMI gate `$80:8653`, the field-reload `TDC; STA $6F`, and one `ADC ($6F)` indirect read in bank `$85`. No other direct store to `$6F` was found in that listing. The field-reload store copies D low; its nonzero/zero value depends on the exact caller state. This adds listing-level evidence for the absent explicit installer, not proof of retail unreachability.

Separated guest callback semantics from the host native NMI optimization. The bridge requires live in-NMI/non-IRQ state, matching RAM, PB `$80`, valid JSL/RTS stub bytes, and one of six targets. The direct child path also requires scheduler clear, quiet frame range, stack `$1F02..$1FFB`, a compiled/untracked target, and remaining step budget. A failed optimization gate leaves the normal instruction path in control. These host-only gates are not extra original-game behavior.


## Function metadata source-file inventory

The reproducible inventory groups the 2,307 metadata entries by source folder: menu 607, battle 538, field 411, world 297, party/system 121 each, actor 77, item 46, cave 39, text 29, title 21. All 2,307 entries specify a path spanning 565 distinct files; every path exists in the pinned decomp source checkout. These are source-folder counts, not canonical gameplay-system coverage. See `research/native-coverage-inventory.md` and `tools/decomp_coverage_inventory.py`.


Spell-action follow-up: the actual `$85:B452` `$2C` handler now has four synthetic usability combinations: below-cost rejection, above-cost success, exact-cost success, and sufficient MP blocked by status. Successful paths check the 120-frame wait; rejected paths check no wait. The focused Battle VM harness passes 777 scenarios. Authored spell values and retail runtime remain unverified.


Spell-record loader follow-up: new `tools/spell_record_loader_test.c` runs actual `$81:F414` for all 256 spell-ID bytes with synthetic relative pointers and record data. It checks the pointer result, eight bytes + TDC terminator + eleven bytes, the trailing guard byte, and CPU/DBR/stack/width restoration. Full aggregate: 202 direct harnesses, 3 dedicated runners, resource smoke; 206 C programs. Authored spell data and retail runtime remain unverified.


Item-record loader follow-up: `tools/item_record_id_sweep_test.c` now calls actual `$81:F1C5` for all 512 masked IDs `$000..$1FF` with distinct synthetic pointer entries and 12-byte name rows. All cases check the nine direct bytes, zero masks, name trimming, decoded pointer, and caller CPU/DBR/stack/width state. The strict-warning aggregate now passes 203 direct harnesses, 3 dedicated runners, and one resource smoke program (207 total). No authored item records are available.


Capsule ability-bridge follow-up: new `tools/capsule_unlock_battle_vm_integration_test.c` composes actual `Lufia2CapsuleUnlockAbility`, its mask/flag/record helpers, and battle VM opcode `$3F` on a shared SNES WRAM-mirrored bus. The two synthetic cases verify an available ability sets `$11CE=$0008` for ID 2/form 2 and branches on its form-group bit, while an absent record leaves the word zero and falls through. The strict-warning aggregate now has 204 direct harnesses, 3 dedicated runners, and one resource smoke program (208 total). Authored availability masks, ability records, and active battle Capsule mapping remain unknown.
## Current continuation — 2027-01-02

Both shop-sale permission branches now call the actual `$81:F194` item-record byte reader. Synthetic bank-$96 relative pointers route an allowed record through the complete sale commit and a `$20` record through the protected-item refusal path. The item-record values and pointer entries are synthetic; authored sale-price prep and runtime shop UI remain open. Focused warnings-as-errors checks pass; the full aggregate passes 319 direct + 13 dedicated + 1 resource smoke (333 C programs), and the Linux-GL target builds successfully.
Extended `field_tick_text_engine_bridge_test.c` so the actual field tick and text VM also run a synthetic `$0B` CHOICE opcode through the real handler-table dispatch. Pressed A selects index 1 and forms target `$87:9130` from table offset `$0030` plus script base `$9100`; an explicit unsupported next opcode stops at `$80:9D3B`. The prior WAIT_FOR_BUTTON fixture still passes. Focused strict C11 test and the full 340-program aggregate pass; authored table values, follow-up script semantics, and rendering remain unverified.
Extended the NPC interaction success harness so actual actor-keyed Scene selection flows into actual field-tick choice handling. Synthetic actor `$23` selects `$87:8100`; A confirms choice 1 and forms `$87:8130` from offset `$0030` plus base `$8100`, where a synthetic unsupported-opcode sentinel stops at `$80:9D3B`. Focused strict C11 run passes. This is a source-path composition; authored NPC/dialogue data and follow-up semantics remain unverified.
Advanced the actor-to-text composition one real opcode past the choice target. The selected synthetic target `$87:8130` contains actual `$01` (`WAIT_FOR_BUTTON`); the field tick returns at `$80:9DB2` with pointer `$87:8131`, state `$82`, DBR `$7E`, and balanced stack. Focused strict C11 test and the full 340-program aggregate pass. This remains synthetic source-path coverage, not original NPC/dialogue data validation.
The NPC choice path now executes two real follow-up text opcodes: `$1A` sets synthetic event flag 11 using an 8-byte one-hot mask table, then `$01` waits and exits at `$80:9DB2`. Final pointer `$87:8133`, event flag byte `$077F=$08`, text state `$82`, and restored frame are checked. Focused strict C11 run passes; retail masks and authored quest semantics remain unknown.
Added actual `$15 GOTO_IF_FLAG` to the composed NPC path after setting flag 11. The true branch reaches synthetic `$87:8150`; a fallthrough `$FF` sentinel at `$87:8136` is not executed. Actual `$01 WAIT_FOR_BUTTON` returns with pointer `$87:8151`, flag byte `$077F=$08`, text state `$82`, and caller state restored. Focused strict C11 test and the full 340-program aggregate pass; authoring and flag masks remain synthetic.
## Current continuation — 2027-01-02

Reconciled the host INI flush-fix patch with the active workspace. The pinned upstream submodule's working tree already contains the patch's exact `fwrite` + `fclose` result checks in both default-file creators; this is why `git apply --check` fails as already-applied context. The submodule remains locally modified and was not changed in this continuation. Corrected the report so it no longer instructs a second application. The existing source harness covers buffered close failures; no retail ROM is involved.
## Current continuation — 2027-01-02

Corrected the overview of the `$80:E5A4` machine: the independent disassembly identifies it as map logic, not the narrative dialog VM. The report now calls out separate narrative text VM addresses and keeps local names `EventRunScript`/`EventScriptOpcode` explicitly as local identifiers. Reproduced 162/162 handler constants routed across five source families; 174 locally annotated command IDs, plus 17 externally cataloged unannotated command IDs, form the 191-ID map-logic domain. The 17 local unannotated handler targets are still not joined to IDs without the exact table bytes. Eight focused Python checks passed; this update changes documentation only.
## Current continuation — 2027-01-02

Mapped the narrative text VM's speaker-selection handler family from source: one operand-based speaker selector, one refresh handler, and seven fixed actor-slot selectors (0, 1, 2, 3, 5, 4, 6). Documented that their local enum addresses are handler targets, not known text opcode bytes; the `$80:CA14` table and authored scene/dialogue data are missing here. Their shared speaker update looks up an actor and derives a typing-sound value from `$7E:1291` by five right shifts plus `$45`; the field semantics remain unnamed. Documentation-only source tracing; no live dialogue or ROM table.
## Current continuation — 2027-01-02

Extended the field/text integration fixture beyond choice target formation. Actual `$0B CHOICE` confirms entry 1, then actual `$1A SET_FLAG` sets synthetic flag `$0B`; actual `$15 GOTO_IF_FLAG` takes the branch using the synthetic mask at `$80:BE48`, and actual `$01 WAIT_FOR_BUTTON` exits at `$80:9DB2` with text pointer `$87:9111`. The selected path checks `$7E:077F` bit `$08`, choice index, and restored caller state. Focused strict C11 warnings-as-errors passes, and the full synthetic C suite passes 328 direct + 13 dedicated + 1 resource smoke (342 programs). All authored data and mask values are synthetic; no ROM/runtime claim.
## Current continuation — 2027-01-02

Extended the choice integration one stage earlier: the fixture now calls actual `Lufia2FieldBeginEventControl` with synthetic request key `$42`, uses the source Scene-record lookup to install text pointer `$87:8060`, then runs the actual field tick/text VM. Choice entry 1 resolves to `$87:8090`, actual `$1A` sets synthetic flag `$0B`, actual `$15` branches using synthetic mask `$80:BE48=$08` to `$87:8010`, and actual `$01` waits at final pointer `$87:8011`. The focused strict-warning harness and full aggregate pass: 328 direct + 13 dedicated + 1 resource smoke (342 programs). Authored map, NPC, script, and flag data remain unverified.
## Current continuation — 2027-01-02

Extended `field_save_state_transfer_test.c` with all 256 event-flag IDs. For each synthetic one-hot flag, the fixture calls actual `Lufia2CaptureFieldSaveState`, clears the live 32-byte flag array, calls actual `Lufia2RestoreSavedFieldState`, then checks all 256 flag bits. Focused strict C11 warnings-as-errors passes 67,940 checks. The full aggregate also passes 328 direct + 13 dedicated + 1 resource smoke (342 programs). Updated the save/field reports and README; the source copy's persistence is confirmed, while original mask-table bytes and quest meanings remain unverified.
## Current continuation — 2027-01-02

Updated `tools/field_flag_sram_roundtrip_test.c` to invoke the actual outer `Lufia2SaveGameFile` and actual `Lufia2SavePackState` in the same fixture as actual field capture, save-file encryption/checksum, and read/decryption. Synthetic party/capsule record providers and deterministic RNG/seed callbacks satisfy unresolved child services. The focused strict-warning run passes, and all payload bytes `$04..$07FF` plus the 0x22C-byte captured field block survive the complete source-level roundtrip. No authored ROM/SRAM, real RNG stream, host file persistence, or runtime comparison is used.

## Current continuation — 2027-01-02

Extended the actual outer-save/SRAM roundtrip to invoke `Lufia2RestoreSavedFieldState` after decryption. The test poisons the full 0x22C-byte live destination and verifies the source restore repopulates it exactly, including event flags. Focused warnings-as-errors passes; aggregate passes: 329 direct + 13 dedicated + 1 resource smoke (343 C programs). Only nested data providers and RNG remain synthetic in this path; no retail ROM or authored state was tested.

## Current continuation — 2027-01-02

Expanded the composed save path to execute actual party record packing/stat-bit packing, Capsule packing, and packed-record checksum in addition to the outer save, field capture/restore, SRAM encryption/decryption, and file checksum. Only the `$85:CC69` party prefix-preparation helper and SRAM RNG/seed providers remain stubbed. Focused strict-warning test passes; full aggregate passes: 329 direct + 13 dedicated + 1 resource smoke (343 C programs). Record contents remain synthetic, so authored values are unverified.

## Current continuation — 2027-01-02

Integrated actual `$85:CC69` party stat derivation and actual `$81:F87F` base-stat calculation into the end-to-end save fixture. Party stat/table bytes remain synthetic, but there is no longer a stub at the `$85:CC69` call. Focused strict-warning test passes; full aggregate passes: 329 direct + 13 dedicated + 1 resource smoke (343 C programs). SRAM RNG/seed remain synthetic.

## Current continuation — 2027-01-02

The composed save roundtrip now calls actual RNG scaling and seed-table initialization routines. The test bus implements the 65816 SNES multiply port behavior; the initial PRNG table is synthetic zero state. A saved seed initializes the actual generator for matching write/read byte streams. Focused warnings-as-errors passes; aggregate passes: 329 direct + 13 dedicated + 1 resource smoke (343 C programs). No ROM-seeded or hardware-timed RNG comparison is claimed.

## Current continuation — 2027-01-02

A sentinel probe confirms bytes `$411..$434` of the `$0435` save payload remain unchanged through the actual outer packer, are included by the actual record checksum, and survive actual SRAM encrypt/decrypt. Their initialization and meaning remain unknown. Focused test passes; full aggregate passes: 330 direct + 13 dedicated + 1 resource smoke (344 C programs).

## Current continuation — 2027-01-02

A second actual outer save after SRAM read/decrypt and field restore preserves the same 36-byte tail marker. The modeled sequence now covers initial save, readback, field restore, and follow-up save. Focused test passes; aggregate rerun pending. Initial provenance and meaning of the tail remain unresolved.

## Current continuation — 2027-01-02

Map-reset bridge analysis now records the inner D=0 gate and native fallback at `$83:B581`: a nonzero D is retained and `TDC` writes its low byte, consistent with the C reset path at D=0. Outer `$83:B53B` does not itself require D=0. Caller-specific D values remain open for native entry routes. This is a source/bridge/listing cross-check, not ROM runtime evidence.

## Current continuation — 2027-01-02

Added an actual-source map-install/reset test for D=0 and D=`$12A5`, checking complete reset ranges, low-byte TDC fill, D and stack preservation. Other resource/installer children are synthetic, and the host bridge fallback is not executed by this test. Focused strict-warning compile/run passes; full aggregate passes: 330 direct + 13 dedicated + 1 resource smoke (344 C programs).

## Current continuation — 2027-01-02

Expanded the map-install D test to execute actual `Lufia2FieldLoadMapResources` between the installer and controlled resource services. Both D=0 and D=`$12A5` still pass through actual reset; resource data and decoder/section children are synthetic. Full aggregate passes: 330 direct + 13 dedicated + 1 resource smoke (344 C programs); authored resource contents and the host native-fallback execution remain untested.


## Current continuation — 2027-01-02

Extended `tools/rom_event_list_index.py` so `--y` is optional. With no Y it returns every keyed row for the selected map/X list and leaves `key`/`match` null; with Y it preserves the source-derived `(Y low byte) >> 1` lookup and first-match behavior. The six focused synthetic tests pass, including the no-Y inventory and CLI JSON path. Retail rows are still unextracted because the exact US ROM and exported `gamedata/` are not present in this workspace.


## Current continuation — 2027-01-02

Re-ran the complete source-execution C aggregate from the current checkout: 330 direct harnesses, 13 dedicated runners, and one resource-codec smoke program passed (344 programs total). The configured `Lufia2Recomp` Linux-GL target built successfully. Python unittest discovery passed all 61 tests. `ctest --test-dir build/audit-linux-runtime-gl -N` reports zero registered CTest tests; the synthetic C aggregate is the relevant C verification command here. Workspace ROM inventory still finds no `.sfc` or `.smc`, so these results validate the checked-in source paths, test fixtures and build only, not retail data or runtime parity.


## Current continuation — 2027-01-02

Added `research/field-event-list-caller-selectors.md` to join source-staged X/Y inputs at `$80:E722` to the Y/2 list key. It records nine explicitly staged initialization, field, object-VM, opcode, battle-return and pending-object paths plus the dynamic point-trigger route. These are selector facts only; no authored map, NPC, text, or script payload is available in this workspace. The report explicitly excludes a complete native callsite census.


## Current continuation — 2027-01-02

Cross-checked the caller-selector table against existing source-execution fixtures. Map-header X=0/Y=`$1E`, point/position trigger routes, pending-init X=0/Y=`$04`, battle-return X=0/Y=`$0C`, and opcode `$63` key 0 already have synthetic harness coverage. Object-graphics Y=`$1C` and the three object-VM header offsets remain source-traced without a dedicated caller-pair assertion. Added this coverage split to the report; no authored selector/list rows or retail runtime behavior are claimed.


## Current continuation — 2027-01-02

Added `tools/field_object_event_start_test.c`. It executes `Lufia2FieldStartObjectEvent` with actual-source actor-tile probe extraction and actual `$80:E722` lookup. The fixture verifies X=0/Y=`$1C`, key `$0E`, relative target `$9200`, saved probe coordinates `(9,14)`, active slot timer and caller PB/DB/stack/Y. Focused strict C11 warnings-as-errors passes. The full aggregate passes 331 direct + 13 dedicated + 1 resource-codec smoke program (345 total). The list and actor rows are synthetic; no authored retail record or object-VM header route is claimed.


## Current continuation — 2027-01-02

Added `tools/object_vm_leader_event_start_test.c`. The harness seeds the object opcode and subdispatch tables plus a synthetic object script containing `E0` and a terminating despawn command. The actual object-script VM enters `ObjectStartLeaderEvent`, stages X=0/Y=`$12` (key 9), calls actual event lookup, publishes synthetic target `$9200`, then terminates through the staged despawn handler. Focused strict C11 warnings-as-errors passes; full aggregate passes 332 direct + 13 dedicated + 1 resource-codec smoke program (346 total). This verifies the source route with synthetic tables/records only. Position/mode object-VM event paths remain open.


## Current continuation — 2027-01-02

Expanded and renamed the object-VM event harness to `tools/object_vm_header_event_start_test.c`. The actual VM dispatcher now covers synthetic bytecodes E0/E1/E2 through leader, position and mode event handlers, staging X=0 with Y=`$12/$0A/$1A` and selecting keys 9/5/13. The strict-warning focused run passes all three paths, and the full aggregate passes 332 direct + 13 dedicated + 1 resource smoke program (346 total). Synthetic scripts and event rows only; authored table data remains unavailable.


## Current continuation — 2027-01-02

Added `tools/field_point_event_selector_sweep_test.c` to compose point-record matching with `$80:E722` for every selectable leading byte `$00-$FE` across caller-Y/X selectors `0`, `$000A`, and `$8000`. All 765 actual-source runs pass, including the X-indexed pointer-table bank rollover. The sweep confirms the 8-bit doubled selector maps to `selector & $7F`; `$FF` cannot be a matched selector because it terminates the point list. The separate miss fixture covers that sentinel. These are synthetic data/source checks only, not authored map records or NPC meanings.


## Current continuation — 2027-01-02

Re-ran the complete C aggregate with the new composed point-trigger selector sweep. All 333 direct harnesses, 13 dedicated runners and one resource-codec smoke program passed (347 total). The sweep's 765 source cases cover selectors `$00-$FE` with X 0/`$000A`/`$8000`; the `$FF` point-record terminator takes the separately checked miss path. Results validate source behavior under synthetic list/record bytes only.


## Current continuation — 2027-01-02

Scanned the pinned USA assembly listing for direct `$80:E722` calls and verified all 23 matching source lines. Twenty have explicit nearby constant X/Y pairs, two are computed point-trigger routes (one with X inherited from saved Y, one with X=`$0002`), and line 42,048 has no safely inferable nearby X/Y staging. The direct-token census is not a full call graph or SNES-address mapping. Added the counts and evidence boundary to the selector report and coverage ledger.


## Current continuation — 2027-01-02

Resolved the previously unknown listing call at source line 42,048 to guest address `$83:8233`. The continuation enters at `$83:822D`, inside the sequential disassembly of an instruction beginning at `$83:822C`; from the alternate entry, bytes stage X=0/Y=0 before the event call. The actual `field_pending_event_continue_test.c` captures that pair from `Lufia2FieldContinueTriggerChecks`. The listing census is now 21 constant pairs plus two computed point-trigger pairs, still without fresh ROM-byte validation.

## Current continuation — 2027-01-02

Added `tools/field_event_callsite_inventory.py` to reproduce the direct `$80:E722` call census with guest-address mapping from the pinned listing's `org` directives and instruction encoder. It maps all 23 source lines, including line 42,048 to `$83:8233`. Added a one-case Python regression test that checks all 23 line/address pairs. The focused test passes; this remains a listing-derived static inventory, not ROM-byte or runtime validation.

Updated the selector report table to pair each of its 21 constant X/Y sites with the guest address emitted by the inventory tool. The two dynamic point-trigger rows now also include their listing-derived guest addresses (`$80:E80D` and `$80:E83E`).

## Current continuation — 2027-01-02

Corrected the `$7F:D133` row in `research/map-logic-wram-state-crosscheck.md`. Later source tracing shows `$BF` indexes this byte as the 32nd global event value, the map-event reset clears it, and event/object probe paths also write the same location. The revised wording treats it as a context-dependent alias rather than an unexplained unused byte. Re-ran the existing actual-source event value/position chain test (6 checks) and map-event initialization test (3 checks); both pass. Authored `$BF` usage and runtime alias consequences remain unverified.

Extended that cross-check with a source-writer table for `$A7` cell-value capture, object probe mode, mode-event header lookup, wake/apply, movement-start and actor-placement paths. The two rerun tests validate the variable-resolution/reset boundary only; the listed writers are static source traces and their authored runtime ordering is not established.

## Current continuation — 2027-01-02

Re-ran the complete source-execution C aggregate from the current checkout: 333 direct harnesses, 14 dedicated runners, and one resource-codec smoke program passed (348 C programs total). Python unittest discovery passed all 62 tests. `cmake --build build/audit-linux-runtime-gl --parallel 3` completed successfully for the configured cached host build. These checks cover source fixtures and the configured build only; no retail ROM/runtime parity check was possible.

## Current continuation — 2027-01-02

Found and ran the pinned dependency's `tests/data_pack/check_sram.py` against actual extracted `common_rtl.c` SRAM path/writer functions. A temporary compiler wrapper supplied `_POSIX_C_SOURCE=200809L` so strict C11 exposes `fileno`. The test passes: it publishes two `RtlTryWriteSram` generations, injects a temporary-file open failure by creating a directory at `save.srm.tmp` and verifies current/backup contents are preserved, then checks normal `RtlWriteSram` success. It does not inject short writes, sync/close or rename failures, nor test failure of the Lufia desktop's active direct-write path. Updated persistence and coverage reports to narrow this open gap.

## Current continuation — 2027-01-02

Added `tools/host_sram_write_failure_test.c` and `tools/run_host_sram_write_failure_test.py`, wired into the synthetic harness aggregator. The runner extracts actual pinned `RtlWriteSram` and its path helpers. A nonempty `save.srm.bak` directory forces the backup rename to fail; the harness confirms the routine still overwrites `save.srm` with the new bytes and leaves the obstruction. The focused run passes. This confirms the direct function's source behavior under that temporary filesystem condition, not the complete desktop shutdown caller or short-write/close failures.

Re-ran the complete synthetic C aggregate with the new dedicated runner integrated: 333 direct harnesses, 14 dedicated runners, and one resource-codec smoke program passed (348 total C programs). The new test was compiled and executed by the aggregate.

Extended the same host writer fixture with a Linux `/dev/full` case. An independent probe confirms the sink rejects the output at write or close; with the `.bak` obstruction still forcing rename failure, actual `RtlWriteSram` leaves the symlink in place and has no failure result. The focused runner passes. This establishes that source helper behavior for this sink failure, not the exact short-write behavior on every C library or platform.

## Current continuation — 2027-01-02

Traced the `$91 put_hidden` candidate through `EVENT_OP_COPY_OBJECT_REGION` to `Lufia2FieldCopyEventObjectRegion`. The helper calls the tile copier, conditionally refreshes attributes when the object flags intersect `$22`, and returns without an explicit `Lufia2FieldRenderLayerPair` call. Added a synthetic 2×2 source-execution case to `field_copy_object_tile_rectangle_test.c` for flags `$11`; it verifies layer-0 non-priority tile copy, destination priority preservation, adjacent-cell canary, and PB/DB/stack return at `$80:D135`. Focused strict C11 warnings-as-errors check passes. Full aggregate passes again: 333 direct + 14 dedicated + 1 resource smoke (348 programs). This is local source-path evidence only; it does not prove that the copied map state is invisible, identify authored `$91` records, or verify the absent ROM table word.

## Current continuation — 2027-01-02

Extended the existing `decomp_coverage_inventory.py` rather than adding a second manifest summarizer. With the current runtime-GL manifest and generated C files, the audit finds 31 `lle_only` CFG variants at 30 addresses; 21 addresses have verified/selected semantic bindings and all 21 binding calls occur in generated `bank*_v2.c`. The remaining nine addresses have no function metadata and are the one-instruction BRK entries already isolated in the battle-effect inventory. The report now keeps these address-level bridge facts separate from CFG disposition and retail reachability. Four focused inventory tests pass; full Python discovery passes 63 tests. The generated bridge-text check proves emitted call presence only, not runtime execution or exact-ROM reachability.

## Current continuation — 2027-01-02

Used the pinned listing's `org` directives and instruction encoder to map 15 direct calls to `Lufia2PartyDerivedStats` (`$81:F4D5`). The listing also contains `SED` at `$82:ED17` and a later call at `$82:EE13`; no `CLD`/`PLP` is printed between them in the sequential listing, and the immediately preceding `$82:F846` helper preserves P with `PHP/PLP`. Branch reachability and other intervening service effects are unresolved, so this is recorded as a Decimal-mode candidate, not confirmed caller state. Added the callsite census and evidence limit to the derived-stat report. This is listing-derived static analysis; it does not compare the exact ROM or establish a runtime route.

## Current continuation — 2027-01-02

Resolved that initial Decimal-mode candidate more narrowly. Function metadata and source map `$82:ED17` to the `$82:ECF3` save-selection region and `$82:EE13` to `Lufia2MenuApplyAlternateSelection` at `$82:EDDF`. Its `SelectionSupported` guard requires `cpu->decimal == 0`, and returns an execution handoff before the derived-stat child otherwise. Therefore the native C call at `$82:EE13` is modeled only with Decimal clear; the preceding SED is not evidence that this child call receives Decimal set. Original fallback behavior and other caller contexts remain open. Corrected the report to withdraw the proximity-based hypothesis; this is source/metadata evidence, not exact-ROM/runtime proof.

## Current continuation — 2027-01-02

Repeated verification from the current checkout: configured Linux-GL host build succeeds; all 348 synthetic C programs and all 63 Python tests pass. No `.sfc`/`.smc` is present under `/workspace`, so no retail-ROM execution or exact data comparison is claimed. A read-only check also found the pinned nested `upstream/Lufia2SNESRecomp` working tree has a local `src/main.c` edit (default `config.ini`/`platform.ini` creation now includes `fclose` status). Preserved its exact diff as `research/preserved-local-main-config-close-check.patch`, verified the patch reverses cleanly against the current nested working tree, and left the nested file untouched. This archive record does not make the edit part of the pinned upstream commit or establish close-failure behavior under test.

Current continuation: `research/party-equipment-modifier-rebuild.md` now joins the lifecycle of record fields `$66..$72`, `$74..$84`, and `$86..$92`: stored and bare member restore, fresh-record zeroing/template copy, capsule primary/secondary clearing, and equipment modifier rebuild. This is a source-level lifecycle map only. Semantic names, authored table contents, indirect write aliases, and retail runtime timing remain unresolved.

Current continuation: `$81:FC0B`'s computed selector destination can address party-record offsets `$66..$92` for selector bytes `$15..$2B`. This source arithmetic overlaps equipment/modifier fields; actual authored selector occurrence is unknown. The synthetic parser harness now checks both endpoints and passes 26 checks. Refreshed aggregate: 333 direct C harnesses, 14 dedicated runners, and one resource smoke program pass. This remains source-fixture verification without the exact ROM.

Current continuation: source call edges for `$82:F846` and `$82:994E` are inventoried in `research/party-equipment-modifier-rebuild.md`, including the fixed service-target arrays used by default/reset, save restore, and shop paths. No computed target expression was found in the scoped pinned C source; native fallback/runtime reachability remains outside this evidence. Documentation-only check: occurrence search and `git diff --check` passed; no tests were run in this pass.

Current continuation: refreshed persistence verification passed: 70 local INI reader checks, 7 INI writer checks, generic config round-trip plus 37 semantics, 9 production console-reset checks, 59 production snapshot serializer checks, 57 Lufia snapshot-extension checks, and the host SRAM write-failure runner. Expected reset/snapshot/parser diagnostics came from injected negative fixtures. These do not validate live settings or retail ROM behavior. The pre-existing nested `src/main.c` `fclose` change remains untouched and archived separately.

Current continuation: corrected the persistence row in `COVERAGE.md` so the stubbed eight-check reset caller fixture is separate from the nine-check production loader/serializer integration. No test code changed; `git diff --check` passed.

Current continuation: the checked-in Arek/Daos raw-asset scanner again examined 22 files (3,506,133 bytes) and found zero ASCII `arek`/`arec`/`daos` hits; both regression tests pass. Encoded text, numeric event IDs, unlabelled artwork, and retail runtime appearance remain unknown without the exact ROM.
