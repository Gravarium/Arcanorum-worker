## 2027-01-02 — Check shop capacity rejection before debit

Expanded `tools/shop_insufficient_gold_test.c` with a full-inventory `$60` quantity fixture. Actual `$82:E02C` and `$82:9855` reject at `$82:E0A8` with Y=`$8007` before receive/payment calls; gold 500 and caller stack remain unchanged. The prior 501-price case still returns Y=`$8006` with no debit. Full aggregate passes 319 direct + 13 dedicated + 1 resource smoke = 333 C programs; Linux-GL build succeeds.

## 2027-01-02 — Compose sale price preparation

Added `tools/shop_sale_price_prepare_test.c`. Actual `$82:D970` and `$82:DA13` use actual `$82:9918` adjustment with a synthetic packed inventory slot and item-record price. Item 5 / quantity 3 / price 1001 in adjustment mode 0 yields display and purchase price 501, clears the purchase-price high byte, and sets default sale quantity to 1. Record-loader and UI services are controlled. Full aggregate passes 319 direct + 13 dedicated + 1 resource smoke = 333 C programs; Linux-GL build succeeds.

## 2027-01-02 — Test exchange-balance arithmetic

Added `tools/shop_exchange_balance_test.c` for actual `$82:9867/$98B5/$989D` helpers. Eight synthetic cases verify credit, `$98967F` saturation, checks, spends, 24-bit carry/borrow, insufficient no-mutation, and the source wrap `$FFFFFF + 1 → 0`. Authored reachability of the wrap remains unknown. Full aggregate passes 318 direct + 13 dedicated + 1 resource smoke = 332 C programs; Linux-GL build succeeds.

## 2027-01-02 — Exhaust purchase-price adjustment

Added `tools/shop_price_adjust_test.c` with 65,540 actual-source checks for `$82:9918`: every 16-bit price under unconditional adjustment and conditional discount/bypass fixtures. Odd prices round up; discount requires nonzero mode, first party ID 1, and item `$0167`. Authored retail reachability remains open. Full aggregate passes 317 direct + 13 dedicated + 1 resource smoke = 331 C programs, and Linux-GL build succeeds.

## 2027-01-02 — Trace the sale price handoff

Source inspection of `$82:D970` shows the selected packed slot supplies item ID and quantity limit; the routine calls equipped-count preparation, then copies the two-byte `WRAM_MENU_DISPLAY_PRICE` to `WRAM_MENU_PURCHASE_PRICE` and clears its high byte. The item-record price source is at offset `$12` before child `$82:9918`. That child's adjustment semantics and authored item records remain unresolved; the allowed-sale harness continues to use a synthetic prepared price.

## 2027-01-02 — Compose allowed shop sale

Added `tools/shop_sale_flow_test.c`. Actual `$82:DEA4` sale logic invokes the packed-count increment, slot-quantity subtraction, and gold-credit helpers in order. The synthetic two-unit sale clears its inventory slot, increments the item's saved count by 2, credits 50 gold (200→250), and restores stack state. Eligibility, price preparation, and list rebuild are controlled; this does not establish retail sale pricing. Full aggregate passes 316 direct + 13 dedicated + 1 resource smoke = 330 C programs; Linux-GL build succeeds.

## 2027-01-02 — Trace exchange-unit purchase

Added `tools/shop_exchange_purchase_test.c`. Actual `$82:E0A9` purchase logic composes the gold check, unit-value lookup, gold debit, and exchange-balance credit. Synthetic quantity 3 × unit value 7 yields 21 exchange balance; a 120-gold price reduces 500 to 380. The lookup table is synthetic and the SNES multiply endpoint is modeled. Focused warnings-as-errors passes; full aggregate passes 315 direct + 13 dedicated + 1 resource smoke = 329 C programs, and Linux-GL build succeeds.

## 2027-01-02 — Compose a successful ordinary shop purchase

Updated `tools/shop_purchase_flow_test.c` to execute actual `$82:FAA0` inventory quantity increment inside the actual `$82:E140` receive wrapper, along with `$82:E02C`, `$82:9855`, and `$82:983D`. The existing-slot case grows from two to five units; the empty-slot case creates a new stack of three. Both reduce gold 500→380. `$82:FB1F` now executes actual `Lufia2ItemPossessionCount` against a synthetic bank-$97 sentinel table and selects the existing-stack versus empty-slot path. Empty-slot search/store are actual routines; the existing-stack X and UI services remain controlled. The full aggregate passes 319 direct + 13 dedicated + 1 resource smoke = 333 C programs, and Linux-GL build succeeds. The updated full aggregate passes 319 direct + 13 dedicated + 1 resource smoke = 333 C programs; Linux-GL build succeeds.

## 2027-01-02 — Join shop payment check and debit helpers

Added `tools/shop_gold_payment_test.c` to compose actual `$82:9855` and `$82:983D`. Four synthetic cases cover affordable and exact payments, low-word borrow across the 24-bit balance, and rejection without debit when the price exceeds gold. Focused C11 warnings-as-errors passes. Full aggregate passes 313 direct + 13 dedicated + 1 resource smoke = 327 C programs; Linux-GL build succeeds. This establishes helper behavior; purchase inventory commit and authored data remain untested.

## 2027-01-02 — Trace shop insufficient-gold purchase return

Added `tools/shop_insufficient_gold_test.c`, composing actual `$82:E02C` shop-buy and `$82:9855` selection-gold routines. A synthetic 500 balance against price 501 returns rejection at `$82:E0A8` with carry set and Y=`$8006`, while preserving gold and caller bank/stack. Focused warnings-as-errors passes. The full aggregate passes 312 direct + 13 dedicated + 1 resource smoke = 326 C programs; `Lufia2Recomp` Linux-GL build succeeds. Successful purchase, exchange mode, and authored prices remain open.

## 2027-01-02 — Test gold counter arithmetic

Extended `gold_arithmetic_test.c` to sixteen actual-source cases covering `$80:BF12`, `$80:BF43`, `$81:F577`, `$81:F59B`, `$82:9808` (`Lufia2MenuCreditSelectionGold`), and the `$82:A432` menu-input parent. Three helper cases verify credit, carry, and cap; three composed parent cases verify the enabled shortcut plus disabled-shortcut and button-up bypasses. The original ten cases cover ordinary/staged add and spend, including cap, borrow, insufficient-funds rollback, and staged overflow/underflow. The first strict-warning compile exposed that the fixture wrote bank-0 addresses while DBR was `$7E`; correcting the fixture to use mirrored WRAM made all cases pass. The full strict-warning aggregate passes 311 direct + 13 dedicated + 1 resource smoke = 325 C programs, and the Linux-GL build succeeds. Values remain synthetic; staged caller labels and retail boundary reachability are not claimed.

## 2027-01-02 — Compose battle item result through inventory receive

Extended `battle_capsule_reward_loop_test.c` with actual `Lufia2InventoryReceive` and `Lufia2InventoryAdd` calls nested under the actual `Lufia2BattleResults` item-reward child. A synthetic `$0205` reward is inserted and reported with an empty inventory; with 96 occupied synthetic slots it remains in `$0A06` and the item-result line is skipped. The `$81:F1C5` record loader remains a controlled child. Focused warnings-as-errors compile/run and the full strict-warning aggregate pass (310 direct + 13 dedicated + 1 resource smoke = 324 C programs); Linux-GL build succeeds. Authored reward and item records remain unavailable.

## 2027-01-02 — Test battle gold scaling and cap

Extended `battle_capsule_reward_loop_test.c` with three calls through the actual `$81:D9E1` result parent. With synthetic empty-party/absent-Capsule state, the cases verify unscaled gold addition (`$0B51 & 3 == 0`), the fourfold scaling branch when low bit `$01` is set, and the 9,999,999 cap after scaling. Focused warnings-as-errors compile/run passes. This tests the numeric gate only; `$0B51`'s user-facing meaning and authored runtime values remain unknown.

## 2027-01-02 — Exercise enemy item-drop record and RNG path

Added `battle_enemy_drop_roll_test.c` for actual `Lufia2BattleRollEnemyItemDrop`. Five synthetic cases check skipped non-3 tags, first-roll strict-below chance (`$B1 >> 1 = 88`), equality failure, mandatory second roll equal to 1, packed output `($B155 & $01FF) | $0200 = $0355`, zero drop record, and zero terminator. The callback validates bounds `$64` and `$04`, exact call sites/frames and caller state. Focused warnings-as-errors passes all five. The full strict-warning aggregate passes 310 direct + 13 dedicated + 1 resource smoke = 324 C programs, and the Linux-GL build succeeds. Enemy pointer rows and payload bytes are synthetic.

## 2027-01-02 — Resume map startup event after WAIT

Extended the map-header startup integration to run synthetic `[WAIT,2,END]` through the actual event timer/VM. The first `$81` tick stores continuation `$92:9436` and timer `$82`; the next tick changes it to `$81` without resuming; the third resumes at END and disarms the slot. The header callback, slot pointer and pending-object probe route remain checked. Focused strict-warning compile/run passes. The full strict-warning aggregate passes 309 direct + 13 dedicated + 1 resource smoke = 323 C programs, and the Linux-GL build succeeds. These are synthetic script bytes, not authored map data.

## 2027-01-02 — Execute map startup event through timer and END

Extended `field_map_header_copy_pending_offset_test.c` to run actual `Lufia2FieldEventTimerTick` after the map header starts event key `$0F`. A synthetic `$00 → $80:CC42` opcode table row dispatches the one-byte `$00` event body; the initial `$81` timer reaches zero and the script disarms the slot. The existing pending-object/map-cell probe checks then continue. Focused strict-warning compile/run passes. The full strict-warning aggregate passes 309 direct + 13 dedicated + 1 resource smoke = 323 C programs, and the Linux-GL build succeeds. This proves one source route under synthetic table/script bytes only.

## 2027-01-02 — Run map-header startup event through actual event start

Extended `field_map_header_copy_pending_offset_test.c` so the map-header loader's actual `$80:E722` child calls `Lufia2FieldStartEvent`. Synthetic map 1 resolves through `$8F:8003` to base `$92:9234`; the loader's X=0/Y=`$001E` selects key `$0F`, and relative target `$0200` installs `$92:9434` in slot 0 with timer `$81`. The test then continues the existing pending-object/map-cell probe route. Focused warnings-as-errors passes. This tests source integration with synthetic table/header/script bytes, not authored retail map data.

## 2027-01-02 — Compose map event base through point trigger

Extended `field_map_event_initialization_test.c` with a fourth actual-source composition: map ID 2 indexes the 3-byte event-base table at `$8F:8006`, map initialization sets `$92:9234`, a synthetic point record at `(5,6)` yields selector 2, and the keyed event list stages script `$92:9434` in slot 0. The case checks timer, pointer, coordinates, selector/bits, bank and stack. Focused strict-warning compile/run passes all four cases. The full strict-warning aggregate passes 309 direct + 13 dedicated + 1 resource smoke = 323 C programs, and the Linux-GL build succeeds. Map/list/script bytes remain synthetic; the event body and retail authored records are not exercised.

## 2027-01-02 — Exhaust field pending-event gate bytes

Expanded `field_pending_event_gate_test.c` from seven examples to 1,287 source-execution cases: five full 0..255 sweeps over actor-state, control flags, field flags, trigger state and pending ID, plus the original combined examples. The sweeps verify the `$40` required / `$80` rejected actor gate; control `$04` bypass of `$38` and trigger `$08`; field bit `$02` and zero pending-ID rejection; and `$40` clearing on acceptance. Focused strict-warning compile/run passes all 1,287 cases. The full strict-warning aggregate passes 309 direct harnesses + 13 dedicated harnesses + 1 resource smoke (323 C programs total), and the Linux-GL build succeeds. Inputs remain synthetic; the continuation child and authored map data are not included.

## 2027-01-02 — Exhaust battle target-count effect gate

Expanded `battle_capsule_effect_pause_test.c` to all 256 `$81:B139` target-count bytes with ordinary effect `$72`. Count zero calls only `$72`; all nonzero counts call `$9A` then `$72`. The same harness retains `$FF` pause cases at counts 0 and 2. Focused warnings-as-errors passes 260 cases. The full strict-warning aggregate passes 309 direct + 13 dedicated + 1 resource smoke = 323 C programs, and the Linux-GL build succeeds; IDs and count bytes are synthetic.

## 2027-01-02 — Compose eligible ordinary actor into presentation

The enabled `$81:B057` case now runs both actor `$20` (special bypass) and ordinary enemy actor `$82`. For `$82`, actual `$81:B2B5` resolves a synthetic pointer-table row to record `$3000`, status `$00` passes, and the five ordered services lead into actual `$81:B08A` and its `$72` presentation route. Focused warnings-as-errors passes twenty-one route groups; full strict-warning aggregate passes 309 direct + 13 dedicated + 1 resource smoke = 323 C programs, and the Linux-GL build succeeds. The pointer row, record, effect ID, and services remain synthetic.

## 2027-01-02 — Use actual target-record resolver in status sweeps

Replaced the controlled index return in the `$81:B057` status/alternate sweeps with actual `Lufia2BattleTargetRecord` (`$81:B2B5`). A synthetic bank-$97 target-pointer entry resolves enemy actor `$82` to record offset `$3000`; the source routine computes index 6 and the actor status reads from `$97:300F`. The sweeps retain all 256 status bytes and all 256 alternate bytes. Focused warnings-as-errors passes twenty groups; full strict-warning aggregate passes 309 direct + 13 dedicated + 1 resource smoke = 323 C programs, and the Linux-GL build succeeds. Pointer/record contents remain synthetic.

## 2027-01-02 — Sweep RunActorAction disabled byte

Every nonzero byte in `$81:B057`'s action-disabled field (`$01..$FF`) now returns at `$81:B089` without invoking any child; the existing zero-disabled enabled path remains covered by the composed presentation route. Each case checks caller CPU/stack context. Focused warnings-as-errors passes twenty route groups; full strict-warning aggregate passes 309 direct + 13 dedicated + 1 resource smoke = 323 C programs, and the Linux-GL build succeeds. These are source-level tests, not ROM observations.

## 2027-01-02 — Sweep RunActorAction alternate gate

Added all 256 alternate-byte values with actor `$82` and a blocking synthetic status `$20`. At alternate `$00`, actual `$81:B057` performs the target-record lookup then skips; every nonzero byte bypasses that lookup/status gate and reaches the five ordered services. Focused warnings-as-errors passes nineteen route groups; full strict-warning aggregate passes 309 direct + 13 dedicated + 1 resource smoke = 323 C programs, and the Linux-GL build succeeds. Alternate, actor, status, record, and child responses are synthetic.

## 2027-01-02 — Sweep RunActorAction status byte

Expanded the direct `$81:B057` status check to all 256 byte values. The actual handler calls one controlled target-record resolver; values intersecting mask `$2C` return before setup/message/presentation, and every other value makes the five ordered calls. All cases preserve caller stack, bank, width, decimal, and direct-page state. Focused warnings-as-errors passes eighteen route groups; full strict-warning aggregate passes 309 direct + 13 dedicated + 1 resource smoke = 323 C programs, and the Linux-GL build succeeds. Record pointers, status values, and child services are synthetic.

## 2027-01-02 — Verify RunActorAction status skip

Added a direct actual `$81:B057` case with non-special actor `$82`, target-record offset `$3000`, and status `$20`. The actual routine resolves the record and exits at `$81:B089` before setup/message/presentation calls. Target-record resolution is a controlled child, while actor/status bytes are synthetic. Focused warnings-as-errors passes eighteen route cases; full strict-warning aggregate passes 309 direct + 13 dedicated + 1 resource smoke = 323 C programs, and the Linux-GL build succeeds.

## 2027-01-02 — Check presentation follow-up carry branch

Paired `$81:B08A` finish-presentation cases now return carry clear to `$81:B0C1` or take the source handoff `$81:88D5` when the controlled `$81:93B7` child returns carry set. Both target-count cases retain the exact `$9A/$31/$DC` checks. Focused warnings-as-errors passes seventeen route cases; full strict-warning aggregate passes 309 direct + 13 dedicated + 1 resource smoke = 323 C programs, and the Linux-GL build succeeds. Carry and target inputs remain synthetic.

## 2027-01-02 — Exercise finish action target effect

Extended the finish-presentation case with target count one. Actual `$81:B139` now takes its target-effect route `$9A` before effect `$31`; actual `$81:B174` then takes its target-effect route `$DC` before the shared portrait/queue/status sequence. Paired zero/one-target cases verify the optional calls appear only for a nonzero synthetic target count. Focused warnings-as-errors passes sixteen route cases; full strict-warning aggregate passes 309 direct + 13 dedicated + 1 resource smoke = 323 C programs, and the Linux-GL build succeeds. Effects and target data remain synthetic.

## 2027-01-02 — Join finish-action effect branch

Added the alternate-clear ordinary effect route: actual `$81:B08A` enters actual `$81:B139` then actual `$81:B174`. The test checks `$81:B174`'s seven ordered services (popup, clear, portraits, queue turn, input, 16-bit status sprites, input), then B08A's frame setup/input/follow-up and return at `$81:B0C1`. Target count is synthetic zero, so the optional `$DC` target effect is not entered. Child hardware-facing services and effect ID `$31` remain controlled synthetic inputs. Focused warnings-as-errors passes fifteen route cases; full strict-warning aggregate passes 309 direct + 13 dedicated + 1 resource smoke = 323 C programs, and the Linux-GL build succeeds.

## 2027-01-02 — Join ordinary action effect presentation

Added an ordinary non-`$72` branch case for actual `Lufia2BattleRunActionPresentation`: it enters actual `$81:B139` `Lufia2BattleRunActionEffects`, checks popup values `1` and `3` and effect `$31`, then follows the alternate `$DE` effect, frame setup, input, and carry-clear child path to `$81:B0C1`. Child services remain controlled and all effect/alternate bytes are synthetic. Focused warnings-as-errors passes fourteen route cases; full strict-warning aggregate passes 309 direct + 13 dedicated + 1 resource smoke = 323 C programs, and the Linux-GL build succeeds.

## 2027-01-02 — Join enabled RunAction to Capsule $72 presentation

The enabled `$81:B057` case now enters actual `$81:B08A` and actual `Lufia2BattleRunActionPresentation` with synthetic effect `$72` and special-result flag `$FF`. It verifies the `$81:AFC4` prepare call, effect `$72` dispatch, previous-result message index `$F1F0`, one message, 30 ordered sprite/input frame pairs, and the `$81:B0F7` return before B057 resumes to `$81:B089`. Prepare/effect/message/sprite/input endpoints remain controlled services and the input values are synthetic. Focused warnings-as-errors passes thirteen route cases; full strict-warning aggregate passes 309 direct + 13 dedicated + 1 resource smoke = 323 C programs, and the Linux-GL build succeeds.

## 2027-01-02 — Check enabled RunActorAction call order

Added a separate focused case that executes actual `$81:B057` with the source special-actor value `$20`, action disabled clear, and five controlled service returns. It verifies the ordered calls at `$81:B075/$B079/$B07D/$B081/$B085` and the `$81:B089` return, plus caller CPU/stack context. The queued route keeps its disabled-path composition. Focused strict C11 warnings-as-errors passes thirteen route cases; full strict-warning aggregate passes 309 direct + 13 dedicated + 1 resource smoke = 323 C programs, and the Linux-GL build succeeds. The child services and all authored data remain synthetic; the `$81:B08A` presentation routine and actual graphics/message/effect services are not part of this case.

## 2027-01-02 — Execute RunActorAction from the queued enemy route

Closed one more controlled-child seam in `battle_enemy_script_route_test.c`: the actual `$81:B057` `Lufia2BattleRunActorAction` now runs inside the existing queue → enemy script VM → dispatcher → Continue route. The fixture supplies the routine's disabled-action flag, so the real `$81:B057` early-return at `$81:B089` is checked without claiming the enabled effect/presentation services. Focused strict C11 warnings-as-errors passes all twelve route cases. Full strict-warning aggregate passes 309 direct + 13 dedicated + 1 resource smoke = 323 C programs. All queue/script/record bytes and service callbacks remain synthetic.

## 2027-01-02 — Test turn follow-up carry branch

Extended the turn-executor integration with a second live enemy entry and paired `$85:93B7` child results. Carry clear processes both enemies, advances the cursor to the zero terminator and executes the three post-queue services. Carry set stops after the first enemy before advancing to or loading the second entry, skips post-queue services, and still performs common cleanup. Both runs keep the full actual queue→enemy VM→Continue route. Focused warnings-as-errors passes all twelve route cases; full aggregate recheck follows. Inputs and callbacks remain synthetic.

## 2027-01-02 — Join turn queue to enemy action route

Extended `battle_enemy_script_route_test.c` through actual `$81:890A` `Lufia2BattleExecuteTurns`. Its synthetic queue contains a `$FF` invalidated entry, a live enemy marker, then the zero terminator. The executor skips the first three-byte record, loads the enemy, runs actual `$81:A79A` → `$81:B1C9/$81:FAC9` → VM opcode `$21` → `$81:A832` → Continue `$81:AB07`/RunAction, executes `$85:93B7` as a controlled carry-clear child, processes post-queue services, and returns at `$81:895D`. The focused warnings-as-errors harness passes all eleven route cases. Queue/script/record data and service children are synthetic, so authored occurrence and retail behavior remain unverified.

## 2027-01-02 — Exercise full enemy action-preparation route

Extended `battle_enemy_script_route_test.c` with actual `$81:A79A` action preparation. The full route follows a synthetic enemy record/script through `$81:B1C9/$81:FAC9`, actual `$85:B452` opcode `$21`, `$81:A832`, and `$81:AB07` Continue/`$81:B057` RunAction. It checks bank-$97 record reads, cursor `$EB2E`, action type `$05`, preserved argument, target request and CPU restore. A second fixture sets status `$20` and confirms preparation returns at `$81:A7E2` without loading the enemy script or dispatching. Focused warnings-as-errors passes all ten route cases. Fixtures and callbacks remain synthetic; authored occurrence and retail data/effects are not established.

## 2027-01-02 — Join battle VM request to Continue dispatch

Extended `battle_script_vm_action_request_test.c`: both opcode `$21` movement-boundary cases now feed the VM-written action type `$05` into actual `$81:A832` dispatch, the table-listed `$81:AB07` Continue handler, and its controlled `$81:B057` RunAction child. The focused strict-warning harness passes 777 checks. The complete strict-warning suite passes 309 direct + 13 dedicated + 1 resource smoke = 323 C programs. The stream, action table, copy/target services and RunAction result are synthetic; this proves source-level VM request-to-handler composition, not authored script occurrence or retail runtime parity.

## 2027-01-02 — Join action type 5 to Continue handler

Extended `battle_action_dispatch_request_test.c` so synthetic table row `$05` follows the checked-in USA listing to actual `Lufia2BattleContinueAction` (`$81:AB07`) and its controlled RunAction child (`$81:B057`). All 256 high/low action-type bytes are checked; other synthetic rows still select Skip, and the separate no-turn route still reaches actual Skip. Full strict-warning aggregate passes: 309 direct + 13 dedicated + 1 resource smoke = 323 C programs. This validates the listing-backed type-5 join and source handler flow only; it does not connect an authored VM script or validate retail table bytes/runtime effects.

## 2027-01-02 — Test battle dispatcher no-turn guard

Extended `battle_action_dispatch_request_test.c` with a second route through the actual `$81:A832` dispatcher. A synthetic non-`$20` actor resolves to battler index zero; status `$20` then sends execution to actual `$81:A8A7` without reading a synthetic action-table row. Focused case and full harness aggregate pass: 309 direct + 13 dedicated + 1 resource smoke = 323 C programs. This confirms the source guard only; actor/status data and child service behavior remain synthetic.

## 2027-01-02 — Test Capsule form advance body

Added `capsule_advance_form_test.c` to execute actual `$82:C78E`. Its synthetic bus checks 85 ordered source calls, the 64-frame wait loop, selected/saved form increments, mapped-form refresh through `$8E:E485`, zeroed selected food meter, stat-refresh handoff, return PC and restored caller state. The focused strict-warning C11 build/run passes. The full harness aggregate passes 307 direct + 13 dedicated + 1 resource smoke = 321 C programs. Fixture data and rendering children are synthetic; original form table contents and runtime rendering remain unverified.

## 2027-01-02 — Join Capsule learning to battle-result presentation

Extended `battle_capsule_reward_loop_test.c` with valid and invalid skill-index paths inside actual `Lufia2BattleResults`. The valid case calls actual `Lufia2CapsuleTryLearn`/`Lufia2RandomScale` and actual `$85:95C6`, then checks the learned flag, zero-terminated name copy, message count, and `$F1CD` line. The invalid case supplies skill ID 78: the loader boundary produces child unwind at `$81:DCC4`, after the learned bit is stored and before the result line. The battle level-up responses and rendered-message service remain controlled children. Focused strict C11 compile/run passes. The full aggregate passes 306 direct + 13 dedicated + 1 resource smoke = 320 C programs, and the configured host build passes. Synthetic cases verify routing, not authored skill IDs or retail behavior.

## 2027-01-02 — Exercise Capsule post-battle skill learning

Added `capsule_try_learn_test.c` for actual `$82:CD1F` and its actual `Lufia2RandomScale` calls. The synthetic bus models SNES multiply-high registers and seeds the two RNG entries. Six cases verify the first-roll raw-byte boundary (31 passes, 32 fails), second-roll slot selection with raw bytes 0/86/171, a valid learned flag and returned skill ID, rejection when the chosen flag is already set, rejection when the record's after-learning skill byte is zero, one-vs-two RNG-byte consumption, and restored stack/bank/width state. Focused C11 warnings-as-errors compile/run passes. The full aggregate passes 306 direct + 13 dedicated + 1 resource smoke = 320 C programs; the configured host build passes. Fixtures prove reconstructed source behavior only; original masks, Capsule records, RNG state and retail runtime are not verified.

## 2027-01-02 — Verify chained recovery checks across all three masks

Added `battle_status_recovery_multistatus_test.c` for the actual `$85:8F67` scan with one synthetic actor carrying `$20|$10|$08`. Each bound-7 callback returns 4. Message-state restore callbacks return A=`$18`, `$08`, then `$00`, matching the expected actor status after each clear and making the source's next `BIT` check pass. This verifies that source can process all three cure branches in order when child-returned A preserves the next mask bit; it also checks each status service chain, 141 sprite/frame-input pairs, total calls, final status, and caller CPU/stack state. Focused warnings-as-errors build/run passes. Inputs and callbacks are synthetic, so the result demonstrates reconstructed source flow only, not retail status data, RNG behavior, or UI runtime. The full aggregate passes 305 direct + 13 dedicated + 1 resource smoke = 319 C programs, and the configured host build passes.

## 2027-01-02 — Exercise status recovery success and UI service chain

Added `battle_status_recovery_success_test.c` for the actual `$85:8F67` recovery scan with one synthetic live ally carrying status bit `$20`. The callback returns scaled random result 4 from bound 7, following which source clears the bit and enters `Lufia2BattleShowStatusUpdates`. The fixture checks one cure roll/name/phrase; save, display, clear, and restore service calls; status-marker synchronization and sprite queue; 47 sprite/frame-input pairs (45 countdown iterations plus the leading and trailing frames); total child count; return PC and restored caller stack/banks/widths. Focused `-std=c11 -Wall -Wextra -Wpedantic -Werror` compile/run passes. This is a source harness with synthetic records, RNG and UI service callbacks; it does not prove authored status data, game RNG behavior, rendered presentation, or retail-ROM runtime. The full aggregate passes: 304 direct + 13 dedicated + 1 resource smoke = 318 C programs; the configured host build also passes.

## 2027-01-02 — Exhaust battle target-mask preparation

Added `battle_targeted_action_mask_sweep_test.c` for actual `Lufia2BattlePrepareTargetedAction`. All 64 six-bit initial target masks pass with multi-target scaling disabled to isolate mask iteration. Target count and dispatch target count match popcount; selected slots are visited low-to-high with the expected bias/apply/effect child triplet, the 136-byte source record copies to the working buffer, and the final dispatch marker matches the highest selected bit. Zero mask returns without children or record copy. The fixture uses controlled source/work pointers and child stubs; it does not establish authored source records or action effects. Focused strict-warning compile/run and full aggregate pass: 297 direct + 13 dedicated + 1 resource smoke = 311 C programs.

## 2027-01-02 — Join battle request to action dispatcher

Added `battle_action_dispatch_request_test.c` for actual `Lufia2BattleDispatchAction`. Across all 256 action-type bytes, controlled child stubs stage actor `$20` and a target mask; all 32 synthetic pointer-table rows select known skip handler `$81:A8A7`. The test confirms low-five-bit type masking, target-mask forwarding to `$7E:0A5D`, two child calls, return address, and stack/bank/width state. This composes request-record consumption with dispatch selection using synthetic table/child data; it does not prove retail table rows or a complete VM-to-action runtime route. Focused strict-warning compile/run and full aggregate pass: 296 direct + 13 dedicated + 1 resource smoke = 310 C programs.

## 2027-01-02 — Exhaust text subtract-variable behavior

Added `text_subtract_variable_test.c` for actual `Lufia2TextExecuteStateCommand` `$80:A3FF`. All 16,777,216 selector × initial-byte × operand-byte combinations pass. The selected variable at `$7E:079E + selector` becomes `initial - operand` modulo 256; previous/next variable canaries, two-byte cursor advance, selector X, DBR/PB/stack and width state are checked. This confirms the C source arithmetic, not the native opcode-table byte or authored script values. Focused strict-warning compile/run and full aggregate pass: 295 direct + 13 dedicated + 1 resource smoke = 309 C programs.

## 2027-01-02 — Bound palette opcode-table evidence

Traced the palette handlers to the interpreter dispatch boundary. `TextOpcodeIndex` computes `opcode*2`; `TextEngineRun` reads a 16-bit handler from `$80:CA14 + X`. Repository search finds the `JMP ($CA14,X)` at `$80:9D3B` in `recomp/program/usa.asm`, but no table definition or contents in the available pinned source/listing. The palette harnesses pass native handler addresses directly and therefore cannot establish script opcode IDs. Documented `$80:B7A6/$80:B7B4/$80:B7C2` opcode bytes and authored reachability as unknown; no opcode number was inferred. This is a source inventory pass, no code or test behavior changed.

## 2027-01-02 — Verify text palette-word state commands

Added `text_palette_word_test.c` for `$80:B7A6` add, `$80:B7B4` subtract and `$80:B7C2` set. It passes 879,616 cases: all 256 selectors crossed with six boundary current words and six boundary operands for all three commands; all 65,536 operand words for add and subtract against four current words; and all 65,536 set payloads at five selectors. Checks cover selector shift/index, 16-bit wrap, selected CGRAM word only, DP `$73` update, three-byte cursor advance and CPU/stack return. Arithmetic uses decimal mode clear, matching the test CPU setup. These are source/synthetic results; authored script operands and original palette bytes remain unknown. Focused strict-warning compile/run and full aggregate pass: 294 direct + 13 dedicated + 1 resource smoke = 308 C programs.

## 2027-01-02 — Exhaust text glyph-offset arithmetic

Added `text_glyph_offset_test.c` for actual `Lufia2TextExecuteStateCommand` `$80:B7EF`. All 65,536 selector/operand pairs pass with a synthetic Mode-7 multiply-register bus: the first operand is doubled in 8-bit A (so selector bit 7 is discarded), the second operand is multiplied by `$40`, and the scaled values are added into the 16-bit glyph offset. The routine clears typing sound and advances the text cursor by two while restoring bank/stack and preserving X. The register model implements only the writes and product read used by this handler; no original hardware trace or ROM visual result is claimed. Focused strict-warning compile/run and full aggregate pass: 293 direct + 13 dedicated + 1 resource smoke = 307 C programs.

## 2027-01-02 — Verify text state no-op dispatch

Added `text_state_noop_test.c` for actual `Lufia2TextExecuteStateCommand` `$80:B33E`. All 256 accumulator low-byte patterns with varying legal CPU flags, DBR, X/Y and stack values preserve the complete CPU-state struct and produce zero bus writes; an unknown handler is rejected without writes. This is a dispatcher/source contract check and does not establish authored script usage. Focused strict-warning compile/run and full aggregate pass: 292 direct + 13 dedicated + 1 resource smoke = 306 C programs.

## 2027-01-01 — Verify text mosaic-transition state writes

Added `text_mosaic_transition_test.c` for actual `Lufia2TextExecuteStateCommand` `$80:BA00`. Across 256 initial-byte patterns, it confirms writes of `$F8` to `$7F:D0F2`, `$00` to `$7F:D0F3`, `$01` to mirrored `$7E:09AA`, `$00` to `$7E:0582`, and `$88` to `$7E:0581`; surrounding canaries and CPU/stack return state are checked. The handler consumes no script operands. The separately implemented battle transition uses a different fade-control constant (`$C4`), so `$88` is documented only as this handler's source value. These are synthetic source-model checks, not ROM runtime or visual parity. Full aggregate pending.

## 2027-01-01 — Exhaust text layer-section writes

Added `text_layer_section_test.c` for actual `Lufia2TextExecuteStateCommand` `$80:B67D`. All 16,777,216 selector/two-byte payload combinations pass. The first operand becomes 16-bit X, then the next two bytes are written to `$7F:D020 + X` and the following address; Y advances by three and CPU/stack state returns. Source declares a four-word layer-section area but the handler contains no selector range guard; writes outside indices 0–3 are confirmed in the synthetic source model, while authored reachability is unknown. Full aggregate passes: 290 direct + 13 dedicated + 1 codec smoke = 304 C programs.

## 2027-01-01 — Exhaust text actor-control state

Added `text_actor_control_test.c` for actual `Lufia2TextExecuteStateCommand` `$80:ADEC`. All 65,536 combinations of the actor-control byte and operand byte pass: operand zero sets bit 0; any nonzero operand clears bit 0; all other state bits are preserved. Each case checks script pointer, DBR/stack and CPU-width return. Full aggregate passes: 289 direct + 13 dedicated + 1 codec smoke = 303 C programs. Script opcode mapping and authored uses remain unverified.

## 2027-01-01 — Exhaust text region-coordinate selector

Added `text_region_coordinates_test.c` for actual `Lufia2TextExecuteStateCommand` `$80:ABF9`. All 65,536 selector/next-byte pairs pass. Selector `$00/$01` clears `$7E:09E7` and stores the second byte at `$7E:09E6`; `$02-$FF` stores the pair at `$7E:05C0/$05C1`. Both routes consume two bytes and preserve caller bank/stack/width state. Full aggregate passes: 288 direct + 13 dedicated + 1 codec smoke = 302 C programs. These field names and values are source facts; user-facing meaning and authored use remain unknown.

## 2027-01-01 — Exhaust text brightness-fade state

Added `text_brightness_fade_test.c` for actual `Lufia2TextExecuteStateCommand` fade-out and fade-in handlers. All 131,072 combinations of direction, operand byte and initial screen-effect byte pass. The operand low nibble becomes frames per step, high nibble becomes brightness step; fade-out starts at brightness 15 and sets effect bit 0, fade-in starts at 0 and sets effect bit 1. Both set the frame counter to zero and preserve other effect bits. Script Y/DBR and stack return are checked. Full aggregate passes: 287 direct + 13 dedicated + 1 codec smoke = 301 C programs. These are source/synthetic results, not authored fade-rate or visual-runtime values.

## 2027-01-01 — Sweep text sound-suppression command

Added `text_sound_suppression_test.c` for actual `Lufia2TextExecuteStateCommand` at `$80:AC73`. All 256 starting map-flag bytes crossed with all 256 operand bytes pass (65,536 cases): operand `$FF` clears map flag bit `$02`; `$00-$FE` set it. Each case checks script pointer advance, stack/width/bank return state. At Y `$8100`, the pointer advances to `$8101`; bank-wrap behavior is not used by these fixtures and remains covered separately by the shared operand-reader harness. Focused strict-warning compile/run and full aggregate pass: 286 direct + 13 dedicated + 1 codec smoke = 300 C programs.

## 2027-01-01 — Cover next-scene actor child unwinds

Expanded `text_next_scene_actor_test.c` from two to five cases. It retains both reload-bit routes and now forces an unwind at all three child sites (the one new-slot route and both existing-actor lookups), checking exact PC, call count, and outstanding JSR frame. The focused strict-warning run and full aggregate pass: 285 direct + 13 dedicated + 1 codec smoke = 299 C programs. Actual map reload records and actor values remain unavailable.

## 2027-01-01 — Correct palette-copy and unwind evidence

Expanded `text_window_mode_test.c` to four cases. Mode `$03` sets the tested `$02` bit (the previous `$05` fixture did not), so the palette route is now actually executed. Based on `OpMoveNext(dst, src)`, the 32-byte transfer is from `$A6:BFE0` to `$00:0500` (WRAM mirror `$7E:0500`). Both child unwind sites now check their exact outstanding frame and state; the second leaves DBR `$00` and Y `$0520` before the native continuation. Full aggregate passes: 285 direct + 13 dedicated + 1 codec smoke = 299 C programs.

## 2027-01-01 — Sweep scene-setup entry guards

Added `text_scene_setup_guard_test.c`. Thirty-one actual-source checks cover seven invalid CPU contexts (PB, M/X widths, D, decimal, and both stack bounds) for each of the four scene-setup routines, plus null-child gates for the three child-driven routines. Every case hands off at the source entry address without calling a child. Focused strict-warning compile/run and the full aggregate pass: 285 direct + 13 dedicated + 1 codec smoke = 299 C programs. This validates entry contracts, not authored scene reachability.

## 2027-01-01 — Cover scripted actor child unwinds

Expanded `text_place_actor_from_script_test.c` from four to nine cases. Each of the five child-call positions now has a forced-unwind fixture that checks `CHILD_UNWOUND`, the exact caller site, and the still-pushed JSR/JSL frame depth; the four successful ID/write/carry cases remain. Focused strict-warning compile/run and the full aggregate pass (284 direct + 13 dedicated + 1 codec smoke = 298 C programs). The callbacks are synthetic and do not establish original scene reachability.

## 2027-01-01 — Verify text window-mode dispatch

Added `text_window_mode_test.c` for actual `Lufia2TextSetWindowMode`. Two synthetic modes verify the bit-2 branch: the clear path makes one selector call; the set path copies 32 bytes from `$A6:BFE0` to `$00:0500` (WRAM mirror `$7E:0500`), sets the upload request to `$80`, and makes the second service call. The expanded four-case harness also forces unwinds at both child sites and checks the outstanding frames; the second unwind preserves temporary DBR `$00` and Y `$0520`, while the successful path restores DBR/Y. Full aggregate passes: 284 direct + 13 dedicated + 1 codec smoke = 298 C programs. The palette source bytes and authored scene mode values are synthetic.

## 2027-01-01 — Verify scripted scene actor placement

Added `text_place_actor_from_script_test.c` for actual `Lufia2TextPlaceActorFromScript`. Four synthetic actor-ID cases check five ordered children and their exact targets/sites/frames, actor and sprite writes at slot 5, and the 8-bit `actor_id - $4F` result/carry boundary including `$4E/$4F`. Combined with the preceding 41-case free-slot sweep, the full strict-warning aggregate passes: 283 direct + 13 dedicated + 1 codec smoke = 297 C programs. No authored scene records or retail runtime path was available.

## 2027-01-01 — Sweep text actor-slot allocation

Added `text_free_actor_slot_test.c` for actual `Lufia2TextFindFreeActorSlot`. A focused strict-warning run passes 41 cases: each of the 40 actor sprite slots as the first free slot plus the full-table path. It checks slot scan order, carry/result PC on full, DP `$A7`, 2× and 3× slot-offset preparation, JSL stack restoration, and caller CPU widths/banks. The complete aggregate passes: 282 direct + 13 dedicated + 1 codec smoke = 296 C programs. These synthetic cases do not establish authored scene actor populations or user-facing slot meaning.

## 2027-01-01 — Verify next scene actor selection

Added `text_next_scene_actor_test.c` for actual `Lufia2TextPlaceNextSceneActor`. Two synthetic cases verify the reload-bit split: bit `$10` clear calls the new-actor path then increments DP `$A7`; bit `$10` set performs two actor lookups and leaves the slot unchanged. Both check ordered child targets/sites/JSR frames, return bank, stack, and actor-slot state. Full strict-warning aggregate passes: 281 direct + 13 dedicated + 1 codec smoke = 295 C programs. Actual map/scene records and retail reachability remain unavailable.

## 2027-01-01 — Verify extra card-table line rectangles

Added `card_table_extra_lines_test.c` for actual `Lufia2CardTableMarkExtraLines`. Its strict-warning callback checks all three ordered calls, X/Y loop progression, layout width/origin words, three-row operand, `$0C00` attributes, exact child target/site/frame, and CPU/stack restoration. Full aggregate passes: 280 direct + 13 dedicated + 1 codec smoke = 294 C programs. Operands are synthetic; authored layout contents and ROM/runtime rendering parity remain unverified.

## 2027-01-01 — Verify alternate card-table payout arithmetic

Added `card_table_alternate_payout_test.c` for actual `Lufia2CardTableCalculateAlternatePayout`. Four strict-warning cases check leading-seven amount and line-counter increments, type-2 symbol-count 2/3/4 branches, repeated-doubling results, 16-bit counter wrap, CPU return state, and the fixed-$300 child target/site/frame. Focused test and complete aggregate pass: 279 direct + 13 dedicated + 1 resource-codec smoke program (293 C programs). Alternate jackpot/bonus branches and authored tables remain unverified.

## 2027-01-01 — Verify card-table jackpot-round setup

Added `card_table_jackpot_round_setup_test.c` for actual `Lufia2CardTableEvaluateMatches` through the type-2/count-1 branch. One synthetic fixture verifies the bound-6 random call and countdown value, three setup-service calls, all 420 `$84:A5A8` animation waits, jackpot state writes, exact sites/targets/frames, and CPU/stack restoration. Focused test and complete aggregate pass: 278 direct + 13 dedicated + 1 resource-codec smoke program (292 C programs). Authored odds values and the earlier jackpot-selection gate remain open.

## 2027-01-01 — Verify card-table bonus-round setup

Added `card_table_bonus_round_setup_test.c` for actual `Lufia2CardTableEvaluateMatches` through a type-2/count-2 match into `BeginBonusRounds`. It verifies the source state writes, displayed-number staging, song value, and two ordered animation children with exact targets/sites/frames and caller-state restoration. Focused test and complete aggregate pass: 277 direct + 13 dedicated + 1 resource-codec smoke program (291 C programs). This is one synthetic entry fixture; authored bonus tables and the full round lifecycle remain unverified.

## 2027-01-01 — Verify regular card-table match evaluation

Added `card_table_regular_match_eval_test.c` for actual `Lufia2CardTableEvaluateMatches`. Four strict-warning cases cover leading-seven handling, regular seven match, ordinary type-2 `+8` payout, non-seven type-1 no-op, counters and variant-countdown behavior. The child fixture fails if any service is called on these ordinary routes. Focused test and complete aggregate pass: 276 direct + 13 dedicated + 1 resource-codec smoke program (290 C programs). Jackpot/bonus routes, authored data and retail parity remain open.

## 2027-01-01 — Verify card-table paired-line marking

Added `card_table_mark_paired_lines_test.c` for actual `Lufia2CardTableMarkPairedLines`. Eight strict-warning cases verify normal scan lengths 1/3/5 from selection values 1/2/3 and alternate direct scan lengths 1/3/5, type-2 plus nonzero-symbol gating, 16-bit line-counter wrap, preserved CPU state, and both X8 entry handoffs before memory reads. Focused test and complete aggregate pass: 275 direct + 13 dedicated + 1 resource-codec smoke program (289 C programs). This is synthetic source execution, not authored round or ROM parity.

## 2027-01-01 — Verify card-table stake payment

Added `card_table_stake_payment_test.c` for actual `Lufia2CardTableTryPayStake`. Four strict-warning fixtures cover ordinary subtraction, borrow from a nonzero high word, exact balance, and the insufficient-balance early return. They check balance preservation/mutation, service and text-mode gating, the child target/site/frame, and CPU/stack restoration. Focused test and complete aggregate pass: 274 direct + 13 dedicated + 1 resource-codec smoke program (288 C programs). This is synthetic source execution; authored economy values and retail parity remain open.

## 2027-01-01 — Verify board-game shuffle draw order

Added `board_game_shuffle_draw_order_test.c` for actual `Lufia2BoardGameShuffleDrawOrder`, including its nested real cell-shuffle helper. A deterministic synthetic child verifies 25 cell swaps, 81 draw-order swaps, the exact 214 RNG call sequence and bounds, two special draws, 13 cleared line/completed-line words, and CPU/stack restoration. Focused test and complete aggregate pass: 273 direct + 13 dedicated + 1 resource-codec smoke program (287 C programs). The complete session RNG sequence and authored tables remain unverified.

## 2027-01-01 — Verify board-game payout calculation

Added `board_game_payout_calculation_test.c`, which directly calls the actual static `CalculateBoardPayout` routine from `board_game_results.c`. Eight strict-warning cases check the 101/108 line-total thresholds, all twelve line slots, bonus progression from both zero and nonzero prior bonus, one/two completed-line scaling, resulting payout scratch state, and CPU-state preservation. Focused test and complete aggregate pass: 272 direct + 13 dedicated + 1 resource-codec smoke program (286 C programs). This is synthetic source execution; authored payout data and retail parity remain open.

## 2027-01-01 — Verify board-game payout-step arithmetic

Added `board_game_payout_step_test.c` to call the actual `Lufia2BoardGameCreditPayoutStep` source routine. Six strict-warning cases check 24-bit addition, carry into the high byte, the `$98` threshold with `$967F` low-word cap, preservation of a higher balance byte, and byte wrap at `$FFFFFF + 1`. The fixture also checks the actual child target/site/frame and caller stack/CPU widths. Focused test and complete aggregate pass: 271 direct + 13 dedicated + 1 resource-codec smoke program (285 C programs). These synthetic source checks do not establish authored payout data or retail parity.

## 2027-01-01 — Recheck host INI and reset paths

Reran the focused host-persistence fixtures: the Lufia INI reader/default creator passed 70 checks, the INI writer passed 7, the production `ResetConsole` integration passed 9, and the generic config round-trip/parser semantics runner passed 37. The parser and reset failure diagnostics were emitted by intentional negative fixtures. These tests use synthetic files/snapshots and do not exercise a live desktop or a game ROM. Updated the reset coverage and host-config report's parser-check count.

Reran the complete strict-warning C aggregate after adding Ancient Cave candidate-list, duplicate-link, start/stair, and treasure-room gate harnesses: 270 direct harnesses, 13 dedicated runners, and one resource-codec smoke program passed (284 C programs total). The cached `Lufia2Recomp` target also built successfully. The synthetic tests exercise all 466 item-pointer slots, all six duplicate-link selection combinations, one five-cell start/stair trace, and five treasure-room routes including an accepted all-zero room and a capacity-capped fixture that places all eight chests; authored table contents, thirteen-object insertion to capacity, and generated-floor reachability remain unknown. These checks measure source/host fixtures rather than whole-game or ROM-runtime parity.

## 2027-01-01 — Anchor actor-loader direct page at startup

Checked the listing entry at `$80:8000`: under the startup sequence's 16-bit accumulator width, `LDA #$0000; TCD` establishes D=0 before the jump to `$80:8035`. `CallChildWithFrame` passes the same mutable CPU state to children, and a source-tree census found boot initialization is the only explicit assignment to `cpu->direct_page`. The actor-scene caller additionally requires D=0 at entry; its immediate children are all `verified/selected` in the build manifest, so they do not take direct missing-entry fallback. Deeper handoffs remain unclosed. Recorded this boundary in the actor primary-script loader report and project state. No tests were needed for this documentation-only change.

## 2027-01-01 — Close actor-scene loader DP in listing model

Added `tools/actor_loader_dp_path_audit.py`, an in-memory adapter that seeds direct-page state without editing the pinned analyzer. It finds `$80:8035 → $83:B3F7 → $83:A82E` with D=0 and M8/X16. Starting `$83:A82E` at D=0 explores 190 states with zero stops/truncation and eight `$83:D416` occurrences, each with D=0. This closes the call site's DP in the generated code-listing model only; exact ROM bytes and retail runtime behavior remain unverified. The utility ran successfully.

Extended the same utility across the other four caller roots with D=0. `$80:A74D`, `$83:C947`, `$84:8204`, and `$8E:BB2E` each analyze without stops or truncation; all five remaining unique call sites return DP=0, including both calls from `$84:8204`. This proves preservation within those seeded listing paths, not their actual runtime entry values. The updated utility passes.

Extended the utility with a zero-seeded census over all 2,307 metadata roots. It reports 2,376 return outcomes, no outcome with nonzero D, 249 roots without a statically reachable return, and zero truncated roots. The census therefore supports D preservation on normal returning generated-listing paths while keeping tail/handoff roots explicitly unresolved. The utility ran successfully in approximately three seconds.

## 2027-01-01 — Execute the sprite bridge fallback seam

Added a focused test that compiles the actual `Lufia2DecompBridge_83ABE9` implementation and intercepts `interp_tier_dispatch_tail`. An X16 call invokes the tail once with target/site `$83:ABE9`, original S and HRV=3; the tail result passes through. Focused runner passes 2/2: the X16 handoff and supported X8 C-helper/RTL return. The full aggregate passes 258 direct + 12 dedicated + 1 smoke (271 programs). This executes the bridge handoff, not the interpreter; registered it as a dedicated aggregate runner.

## 2027-01-01 — Combine the map-offset child with object assembly

Replaced the `$83:F9EE` child stub in the full `AssembleObjectGraphics` harness with actual `Lufia2MapCellOffsetLong`. The fixture uses source X=8/Y=6 and section width 20; the modeled SNES multiply records operands 6 and 20, product 120, and byte offset `$0100`. It checks the helper's inner return and the child's outer JSL unwind. Focused runner passes all 20 checks, including the complete object output path; the full aggregate passes 258 direct + 11 dedicated + 1 smoke (270 total). Allocation, VRAM-base and tile-child seams remain stubs; the `$83:ABE9` runtime fallback is still open.

## 2027-01-01 — Bound the native-fallback test gap

Compared the existing scene object harness and snapshot-extension runner with the `$83:ABE9` bridge path. The object harness has only the semantic bus; the snapshot harness stubs interpreter rollback and performs no 65816 execution. A genuine fallback test needs the host bridge/interpreter, a `CpuState`, initialized guest RAM/stack, and a LoROM `Cart` backed by the generated listing image. Documented these prerequisites and the remaining retail-ROM boundary; no runtime behavior or tests changed.

## 2027-01-01 — Resolve world-map NMI listing decode

Checked the build-generated listing image at `$86:D323`; bytes `A2 F6 CE 86 68 A9 86 85 6A 60` match the source's target-install sequence under M8/X16. The printed `LDA #$8586 / ROR A / RTS` comes from decoding those bytes at M16, which consumes the `STA dp` opcode as part of the immediate. Updated the native coverage inventory and project state. This resolves the generated-listing interpretation only, not exact retail bytes or runtime reachability.

## 2027-01-01 — Execute the map-cell offset child

Added a direct synthetic execution of actual `Lufia2MapCellOffsetLong` at `$83:F9EE` to the existing object harness. With A=`$0203` and section width 10, the SNES multiply fixture records operands 3 and 10, product 30, and X=`$0040`; wrapper return PC and stack restoration are checked. Focused runner passes all 20 checks. This closes an isolated child-level coverage gap; the full object pipeline still uses child stubs and native fallback execution remains open.

# Work log

## 2027-01-01 — Exercise complete object graphics routine

Added one complete synthetic `AssembleObjectGraphics` route with four stubbed child seams, and direct tests of the real slot allocator and VRAM-base helper. The 1×1 record calls sprite allocation, VRAM allocation, source-position resolution and metatile copy in order, then returns `$80:F1E0` after two-plane DMA setup. Fixture results are slot allocation 2, VRAM base `$6000`, palette 1, plane source `$D010`, destination `$6100` and length `$10`; direct helper tests reserve two `$85` slots and map `$1200` to `$2120`. The real VRAM helper's X16 entry guard is also tested; bridge source indicates that this parent context falls back to native code. This test does not execute that native fallback, so child interoperability and visible graphics remain unverified.

## 2027-01-01 — Check object layer and row stride

Added two actual `AssembleLocateSource` cases for the object record layer bit. At synthetic record offset `$40`, width 3 and field section width 20, flag-clear selects cell base `$1000`, flag-set selects `$0800`, and both calculate byte stride `$22` and clear the tile-attribute scratch. These are source-model fixtures; authored layer-flag values remain unknown.

## 2027-01-01 — Trace one object metatile copy

Extended the synthetic object graphics harness through actual 1×1 and 2×2 `AssembleCopyMetatiles` loops. Map word `$0005` resolves to `$7F:2028` from base `$2000` and 8-byte stride; the first metatile word reaches child `$80:F35B`. The 2×2 path checks four tile addresses, first-word attribute retention, row stride and final cursor. This aligns with the independent `field_cell_view.c` metatile-stride source path; full graphics allocation/upload remains open.

## 2027-01-01 — Trace scene object-list sentinel

Added a strict-warning synthetic harness for `$80:F058` and `AssembleReadRecord`. Five width/height pairs confirm the byte-wrapped shape formula `(height-1) | (2*(width-1))`, dimensions, and slot-count lookup; additional checks cover both tile-use masks, tileset DMA, `$FF` end, and 10-byte non-graphics skip. DBR/stack return is checked. Graphics-positive record assembly and metatile composition remain open.

## 2027-01-01 — Exercise scene-graphics selectors

Added a strict-warning harness for the actual `$80:EF8E` normal/Cave selectors, Cave auxiliary reset, and normal auxiliary resources-present/resources-absent routes. Seven synthetic cases pass; the loaded route verifies both resource IDs/destinations, derived offsets, VRAM destination, DMA length and palette skip using stubbed loader returns, while the empty route performs no child calls. The complete C aggregate passes 258 direct harnesses, 10 dedicated runners and one resource-codec smoke (269 programs). Exact authored table values and rendered graphics remain unknown without the retail ROM.

## 2027-01-01 — Exercise battle VRAM queue bounds

Added a strict-warning harness around `$85:ECDB`. It verifies first and last free-row selection, full 16-row handoff at `$85:ECEE` with Y advanced to 96, and the X8 guard before bus access. The focused four-case run passes. Authored queue pressure and battle NMI timing remain unverified.

## 2027-01-01 — Exercise enemy graphics-group capacity

Added a strict-warning harness around the real `$85:DF44` routine. Three distinct synthetic keys fill the group slots and each runs the expected sprite, dimensions and attribute child seams; the fourth distinct key returns at `$85:DF73` with the first three IDs intact. The focused harness passes. Fixture keys and stubbed child results do not establish authored encounter composition.

## 2027-01-01 — Trace enemy graphics-group capacity handoff

Joined the `$85:DF44` LLE BRK at `$85:DF73` to the three-slot source search. A new group ID fills an available `$FF` slot; a distinct fourth key with all slots occupied takes the explicit C handoff. The listing shows the same three-entry scan and BRK. Authored reachability and exact retail bytes remain open; no dedicated harness was added in this pass.

## 2027-01-01 — Exercise special-action guard boundaries

Mapped the `$81:A832` dispatcher poison sites `$81:AB6A/$81:AD8C` to the IP-zero-parameter and Capsule-actor-marker guards. Added a strict-warning harness for zero IP parameter, wrong Capsule marker `$0F`, and negative marker `$80`; all three pass before child dispatch. The full aggregate passes 256 direct C harnesses, 9 dedicated runners, and the resource-codec smoke (266 C programs total). Authored state occurrence and retail behavior remain unverified.

## 2027-01-01 — Trace battle formation-selection LLE boundary

Joined `$81:C739`'s `$81:C8BC` BRK to the party formation selection scan. The source accepts the first two set bits across four party positions; a non-cancel result with fewer than two hands off at the BRK. The listing's successful branch targets `$81:C8BD`, inside the BRK operand continuation. The selector's malformed-mask reachability and exact retail bytes remain open; no test or source behavior changed.

## 2027-01-01 — Classify stat-growth BRK boundary

Joined `$81:F7ED`'s listing branch to `$81:F87E` with the source's cap-limited gain boundary. The existing strict-warning harness passes 24 checks: the four-point case returns normally, and the five-point case yields to the BRK continuation. Authored record reachability and exact retail bytes remain open; no production logic changed.

## 2027-01-01 — Trace layer-scroll width poison site

Compared the two `$83:8D42` LLE variants with its scroll/scale child metadata and source sequence. Both report the BRK at `$83:8DAE`, which is the immediate high byte of `ADC #$0080`; source helper exits lead back to M16 before that operation on the scaled path. Logged the bounded normal-path proof while retaining unverified child/caller and retail-ROM cases. No test or CFG change was made.

## 2027-01-01 — Trace portrait-stream selector LLE boundary

Joined the `$81:94CA` analyzer poison site at `$81:94EA` to the source routine's exceptional target-byte checks. The C path hands off there for negative bytes and exactly `$04`, while normal tested selectors 0–3 return at `$81:94E9`. Rebuilt and ran the existing strict-warning `battle_effect_selection_test.c`; all 18 checks passed. Other positive selector values, authored selector data, and exact retail bytes remain unverified.

## 2027-01-01 — Classify compact menu-selection LLE context

Compared `$83:B82F` (`Lufia2FieldRefreshMenuSelection`) across the active manifest, function metadata, C width guard, source caller wrappers, and listing-derived image. The only emitted node is `M1X1`; metadata and the area-transition wrapper specify `M1X0`, while the menu caller has M1X0 metadata but no X-width guard in its C wrapper. `$83:B845` is the listing-derived BRK site. Exact retail bytes and X8 reachability remain open, so the report classifies the evidence without changing CFG or gameplay behavior.

## 2027-01-01 — Trace field scene-graphics resource routing

Added the scene-graphics resource-routing report for normal/Cave list and tileset/palette selection plus the two auxiliary-resource nibble paths. Added a direct-source harness around static `IndexSceneRecords`: count 1 writes one offset/header and a terminator; masked count 0 wraps through 256 iterations and writes the post-array terminator into the neighboring WRAM header region. Focused runner passes both cases. Rebuilt the cached host port successfully; the full strict C aggregate passes 254 direct + 9 dedicated + 1 resource-codec smoke (264 total), and Python discovery passes 51 tests. The unusual count-0 result is source behavior with synthetic records; authored use and retail parity remain unknown.

## 2027-01-01 — Refresh build and aggregate validation

Rebuilt the cached host PC port with `cmake --build build/audit-linux-runtime-gl --parallel 3`; it succeeded. `run_synthetic_c_harnesses.py` passed all 254 direct harnesses, 8 dedicated runners, and the resource-codec smoke program (263 C programs total). Python `unittest` discovery passed all 51 tests. These are source/synthetic checks; this run did not execute a ROM-backed game.

## 2027-01-01 — Inventory field-condition indirect targets

Corrected the table-index model after matching the instruction order: `$60` is added to the loaded list byte in A, then the saved caller X is restored and used by `JSR ($E59E,X)`. The actual C callsites set X to `$00/$02/$04` for the leader/cell/object list families. The tool and regression now distinguish all 128 static even table slots from those three source-confirmed indices. The 103 unique targets still fully join: 100 named `EVENT_OP_*` destinations, each present in a C routing group, and three direct condition handlers. This correction does not establish reachability of the other slots or authored retail data.

Made the three live X-index claims reproducible by extracting `LoadX16` and the following `EventConditionList` call from the pinned `field_event_conditions.c` source. The regression now checks all three return-address/family pairs alongside the listing target addresses. It still treats every other table index as static-only.

## 2027-01-01 — Exercise scene-record bank wrap

Extended `tools/scene_record_find_test.c` with a fourth case around actual `Lufia2SceneScriptFindRecord`. A nonmatching record ends with key `$87:FFFC`, its word payload reaches `$87:FFFD/$87:FFFE`, and the next matching key is `$87:FFFF`; the matching record's offset word is placed at `$88:8000`. The reader crosses to the next bank for that word, returns Y=`$8040`, then restores the original scene bank and caller PB/DB/stack. All four grouped strict-warning cases pass. This confirms the modeled operand cursor rollover with synthetic data only; no authored scene record or retail boundary use was established.

## 2027-01-01 — Exercise full enemy turn collection

Added `tools/battle_enemy_turn_collection_test.c` around actual `Lufia2BattleQueueEnemyTurns`. A six-slot synthetic battle marks slots 1, 3, and 5 with statuses intersecting `$2C` and leaves slots 0, 2, and 4 eligible. Equal priorities yield markers `$81/$84/$90` in slot order. A second run with base priorities 20/40/60 and zero RNG bytes produces 19/39/59 and queues `$90/$84/$81` in descending order. Both cases preserve the zero terminator, consume six random-table bytes per eligible enemy (index `$00→$12`), and restore caller PC, DBR and stack. All 12 grouped assertions pass. The full strict-warning aggregate passes 238 direct harnesses, 7 dedicated runners, and the resource-codec smoke program (246 total). This verifies only source scheduling under controlled state; it does not determine enemy action choice, per-enemy script content, authored priorities, or retail RNG results.

## Exercise actual Lufia snapshot callbacks

Added `lufia_snapshot_extension_test.c` and `run_lufia_snapshot_extension_test.py`, registering the fixture in the aggregate runner. The test compiles actual `lufia2_runtime.c` and calls `Lufia2SaveExecutionState`, `Lufia2LoadExecutionState`, and `Lufia2ApplyExecutionState`. The real runtime's PPU-port and movie-mark serialization/load/apply remain active, and the real MSU save/load/apply implementation is linked. Synthetic service records isolate runner residue, native SPC, APU clock, and achievements. Nineteen checks cover record order/consumption, the 16-byte MSU record, staged then applied PPU latches, movie-mark round-trip, resumed PC, and `g_fail` refusal on invalid PPU/MSU versions. The focused callback harness passes all 19 checks; the full aggregate now passes 207 direct + 7 dedicated + 1 codec smoke program (215 total). This does not validate the full real service payloads or live state contents.

## Map Lufia-specific snapshot extension

Traced `Lufia2SaveExecutionState`, `Lufia2LoadExecutionState`, and `Lufia2ApplyExecutionState` against the pinned runtime helpers. The Lufia game-info rejects core snapshot versions below 9, despite the generic runner accepting 6–9. For v9, documented the ordered runner residue, fixed MSU state, variable native-SPC queue, APU frame clock, PPU port latches, movie mark, and conditionally compiled achievements payload. Recorded each magic/version/range check, optional 48-byte record, queue bound, and the apply-failure rule (`g_fail` when runner execution or MSU state is invalid). The exact trailer size is dynamic and the real callback is not yet linked into the synthetic serializer harness; this entry is a source trace only.

## Exercise legacy DMA and SNES-tail layouts

Extended the production snapshot fixture to synthesize the v6/v7 legacy wire forms by shrinking the production current-format DMA span from 222 to 216 bytes and encoding the legacy 40-byte Snes tail. The actual loader accepts both versions and the harness verifies CPU, DMA timer/busy/channel, selected legacy tail fields, PPU, cart RAM, SNES RAM and callback continuation. Two added bounds checks confirm the old four-byte multiply/divide copies fit within the current `Snes` object. Two further assertions verify the synthetic raw 4-byte multiply/divide member mapping as well as object bounds. The production serializer fixture passes 59 checks, and the full C aggregate passes 207 direct + 6 dedicated + 1 codec smoke program (214 total). Historical meaning of those old result bytes remains unverified.

## Verify production snapshot versions 6–9

Expanded the production SNES serializer fixture from 12 to 35 assertions. It now generates and loads actual-serializer snapshots for every version accepted by the runner (6–9), checks core/RAM restoration and callback reachability for each, and verifies v7 adds seven bytes, v8 adds exactly `joypad_state_blob`'s size, and v9 adds no further bytes when no SuperFX is attached. The production truncation-at-PPU test remains included. Focused test passes; the full aggregate passes again at 207 direct + 6 dedicated + 1 codec smoke program (214 total). This is synthetic core state, not Lufia extension data or retail snapshot compatibility.

## Exercise production SNES snapshot serialization

Added `snapshot_production_serializer_test.c` and `run_snapshot_production_serializer_test.py`, then registered the fixture in the aggregate runner. It links the pinned `common_rtl.c` decoder with actual production CPU, APU, DSP, SPC, DMA, PPU, cart, joypad and SNES serializer sources. Twelve checks cover a complete synthetic-state round-trip and truncation exactly at the serialized PPU header; CPU/APU/DMA bytes are already applied, the PPU/cart/RAM requests do not change state, and post-load reconciliation is skipped. Optional cartridge coprocessor serializers are stubbed behind null synthetic cart pointers. This still does not exercise Lufia extension state, a retail snapshot, or live reset. The full aggregate passes 207 direct harnesses + 6 dedicated runners + one resource-codec smoke program (214 total).

## Production snapshot serializer source trace

Extended the reset/persistence report with the actual pinned `snes_saveload` order and version-specific state: CPU, APU, DMA, PPU, cart, Snes tail, 128 KiB RAM, RAM address, two-pad fields from v7, joypad-module blob from v8, and cart SuperFX state from v9 when present. Recorded the 216-byte legacy versus 222-byte current DMA detection, legacy 40-byte versus current 96-byte Snes tail, and the public v6–v9 load range. Marked variable absolute offsets and production truncation behavior as unverified; the existing loader harness intentionally retains its synthetic serializer. Source review only; no ROM/runtime or new test run in this documentation-only update.

## 2027-01-01 — Exercise the pinned in-memory snapshot decoder

Added `snapshot_decoder_test.c` and `run_snapshot_decoder_test.py`. The harness compiles the pinned runner `common_rtl.c` itself and calls the actual `RtlLoadSnapshotFromMemory` and `MemorySli`; it stubs `snes_saveload` to emit three synthetic four-byte chunks and uses a synthetic Lufia extension callback. Nineteen assertions cover null/short/bad/unsupported/minimum-version headers, whole-request chunk copies, sticky error behavior, earlier-chunk partial mutation, skipped later/extra/post-load callbacks after core truncation, truncated extension handling, and complete-load post-callback order. The full strict-warning aggregate passes 207 direct harnesses + 5 dedicated runners + 1 codec smoke program (213 total), including the new test. This executes the runner loader, but not the production SNES serializer or real ROM snapshot bytes; no gameplay/reset runtime was run.

## 2027-01-01 — Inject INI writer output failures

Expanded the pinned launcher INI writer harness from five to seven checks. The harness wraps the implementation's `fopen`/`fclose` calls, injects an output-open failure, and supplies a buffered cookie stream whose write callback returns ENOSPC; the cookie confirms `fclose` also fails. In both cases `launcher_ini_kv_write` returns to its caller without a status because its API is `void`. The focused strict-warning harness passes. Updated the host settings report, coverage ledger, and project state. This confirms the helper's error-reporting limitation under controlled libc fixtures; atomicity, crash safety, and live desktop fault behavior remain untested.

## 2027-01-01 — Expand generic host-config conversion coverage

Expanded `generic_config_semantics_test.c` from 23 to 37 checks for WindowSize, adaptive/off VSync, OutputMethod, DisplayAspect aliases, graphics/audio booleans, controller sources/gestures, rewind fields, Netplay PlayerName, and Video/Emulation RunAhead aliases. The new invalid duplicate source case confirms a valid `SourceP1` value survives a later invalid assignment within the same parse. A failed first draft expected the value to survive across two `ParseConfigFile` calls; source inspection showed player sources are explicitly reseeded to keyboard/none before every call, unlike unseeded fields such as Fullscreen. Corrected the fixture to match that source order. The focused runner and full strict-warning aggregate pass; the aggregate remains at 207 direct harnesses + 4 dedicated runners + 1 codec smoke program (212 total). The other generic parser keys/ranges and injected filesystem failures remain open; no game logic or port behavior changed.

## 2027-01-01 — Revalidate aggregate harnesses and port build

After routing `generic_config_semantics_test.c` through its host-parser runner, the complete strict-warning aggregate passes 207 direct harnesses, four dedicated runners, and one resource-codec smoke program (212 C programs total). Python unittest discovery passes all 47 tests, and `cmake --build build/audit-linux-runtime-gl --parallel 3 --target Lufia2Recomp` succeeds. The aggregate now exercises the parser fixture instead of attempting to compile it with decomp-only include paths. These are source/tool/build checks; the exact US ROM is absent and no gameplay runtime was exercised.

## 2027-01-01 — Exercise generic host INI conversions

Added `tools/generic_config_semantics_test.c` and extended `run_generic_config_roundtrip.py` to link it against the active generated Lufia parser object and pinned host utility source. The focused run passes 23 checks for numeric clamps/narrowing, malformed numeric input, invalid boolean retention, include/parent assignment order, seeded defaults on a missing file, and preservation of unseeded fields across repeated `ParseConfigFile` calls. Expected diagnostics are emitted for invalid test keys and the missing-file case. The existing dependency roundtrip test also passes. This covers representative generic conversions; not every key/range or injected file error is exercised.

Followed the actual snapshot loader to the underlying serializers. Header rejection occurs before guest mutation. After a valid header, `MemorySli` rejects an overflowing chunk before copying that chunk, latches error, and ignores later copy requests; `snes_saveload` has already applied preceding CPU/APU/DMA/PPU/cartridge chunks. The memory loader skips Lufia's extra-state callback on error, returns false without the post-load callback/generation increment, and performs no rollback of prior core copies. Updated the reset report to distinguish this source-derived partial-load state from the existing stubbed caller test; no real decoder fault injection was possible in this local harness.

## 2027-01-01 — Trace the ordinary Capsule FeedItem tier gate

Expanded `capsule_feed_item_tier_gate_test.c` to ten cases using a synthetic 15-word nondecreasing threshold list ending at `$FFFE/$FFFF`. It checks `$FFFD`, `$FFFE`, and `$FFFF` map to tiers 13, 13, and 14 without 16-bit scan wrap, plus minimum/equality/above thresholds, equal-tier acceptance, the `$80` packed-counter gate, nonzero-tier decrease and zero-amount restore, and `$20` form-advance handoff. The caller composes actual `$82:FAD0` quantity subtraction: packed item `$40` at byte offset 6 decreases from quantity 2 to 1 in each case. The full strict-warning aggregate passed **207 direct harnesses + 3 dedicated runners + 1 resource-codec smoke program (211 total)** at this point. The source scan has no local bound; this fixture does not prove the authored ROM table terminates.

Extended the same harness to execute actual `$82:FBEE` selected-item reading and `$81:F1C5` item-record loading. Ten occupied-slot cases confirm `$0A06` is derived from the selected packed slot, resolves through a synthetic pointer/name table, loads synthetic record bytes, and then enters the feed logic; an empty-slot case confirms carry-set early return with no loader or consumption. `$82:FBEE` contains no separate second-ID comparison, so no selected-slot/item-ID mismatch branch was found in that routine. The loader source has no explicit invalid-pointer/error result check; only its valid synthetic pointer path is covered. Focused strict-warning compile/run and full aggregate pass: **207 direct harnesses + 3 dedicated runners + 1 resource-codec smoke program (211 total)**. Authored threshold-list termination remains unverified.

Followed `$82:C6E0` through `REP #$20`, the two `JSR $C683` references, and the `$82:C672` branch to `$C683`. Verified metadata for `$82:AAFF`, `$82:C0AC`, `$82:C672`, and `$82:C683` gives M1X0, confirming 16-bit X for all three known native entry routes. The loop increments X by two; a no-match scan therefore repeats after 32,768 threshold-word positions. Added this bounded call-site result and the data limitation to the feeding report. No malformed-table runtime test was added; the current harness still uses a terminating synthetic table.

Checked the actual local USA/Japan assembly listings for the threshold payload. USA has only the `$8E:E466,X` code reference; its next explicit origin is `$8E:E5EF`, so bytes `$8E:E466..$8E:E5EE` are not represented there. Japan has no `$8E:E466` table declaration. Recorded this evidence boundary in the feeding report: the current files can confirm loop logic, but cannot provide authored threshold values.

## 2027-01-01 — Integrate ordinary Capsule food animation

Added `capsule_food_animation_pipeline_test.c` to compose actual `$82:CB10` food animation, `$82:CB8C` particle stepping, `$82:CBAF` unit application, and `$82:C492` meter-address resolution. Fifty-five cases cover staged amounts 0–10 against five initial meter values from `$00` through `$20`; checks include the capped `4*amount+4` particle count, odd-count applications, amount depletion, meter saturation, four post-loop steps, nested frame-wait call counts, and CPU return state. Sprite spawn and frame advancement are controlled children. Focused strict-warning compile/run passes, and the refreshed full strict-warning aggregate passes 206 direct harnesses + 3 dedicated runners + 1 resource-codec smoke program (210 total). No authored ROM values or rendered timing are established.

## 2027-01-01 — Exercise Capsule special-food form transitions

Added `capsule_special_food_transition_test.c` for the actual `$82:CC58` special-food routine, composing the actual `$82:C482` status-address child with synthetic table and UI/inventory children. Twenty-one fixtures cover evolution, reversion, and mismatch for all seven IDs; they verify state-byte transitions (`$01→$09`, `$0D→$05`), selected-form output, exactly-once versus no item removal, child target/site/frame order, and stack restoration. The fixture revealed and corrects the report's `$8E:E4B6` indexing: the source indexes its one-byte reversion-form entries at `2*CapsuleID`, yielding seven populated source positions in a 14-byte span. This is a synthetic source check; the original table bytes and retail behavior remain unknown.


## Execute center-layers byte arithmetic

Added `event_center_layers_byte_wrap_test.c`, which executes the actual `$DB9D` center-layers handler with the actual local reader flow and controlled scroll/sprite child returns. Three boundary cases confirm 8-bit modular addition, zero-extended cell inputs, exactly two operand fetches, one scroll setup and one sprite refresh, plus cursor/stack/DBR restoration. This conflicts with the external catalog's “signed offset” description if that means sign-extended 16-bit arithmetic; the local source does not sign-extend. Exact authored inputs and intended edge behavior remain unverified without ROM map data.

## Execute area-transition mode preparation

Added `map_area_transition_mode_test.c` around the actual `$83:B76E` helper. Six source-execution cases verify normal parameter propagation, dynamic high-nibble substitution, explicit map override and reload flags, mode-0 deferred sound gating, mode-7 child selection, and map-$F0 reload handling. The child body and map records are synthetic; the parent event operand fetch and `$80:BFAA` authored record search remain untested here.

## Integrate the map exit operand and header lookup

Added `event_area_transition_integration_test.c` to run the actual `$1A` handler through the actual byte reader and `$80:BFAA` record finder, then through `$83:B76E` and actor-slot restoration. The matching key and two `$FF` terminator-miss cases pass. With zero terminator payload bytes, the route prepares zero map/coordinates/parameters and reload flags `$02`; with payload `$02,$34,$56,$FF`, it prepares current map `$04`, coordinates `$34/$56`, parameters `$02`, and reload flags `$06`. The handler does not branch on the finder's carry and consumes the terminator payload. This is source-local behavior with constructed header data, not evidence about authored terminator payload or reachability.

## Refresh external map-logic audit handoff

Updated the external map-logic reference's next-work section: the local timer/resume/dispatch comparison is already complete in `map-logic-thread-scheduler-crosscheck.md`; exact `$E5A4` pointer checking remains ROM-dependent. This prevents the project handoff from repeating a completed audit and keeps the exact missing-ROM requirement explicit.

## Map-logic call-frame overlap write-order audit

Expanded the `$A9/$AA` call-frame boundary note using the actual local handler write order. `map_logic_call_depth_overlap_test.c` runs 13 nested synthetic calls, then executes `$AA` with a condition-clobbered depth tag that matches no frame. Three checks confirm the 13th frame tag, unmatched return, and zero-tag write at offset `$82` (`$D4E8`) beyond the `$80` clear/scan span. Strict C11 warnings-as-errors compile/run passes. This confirms source-model behavior; authored nesting reachability and retail effects remain unknown without ROM/map data. No mechanics were changed.

## Map-logic condition and depth lifetime cross-check

Confirmed `$7F:D19B` is the last condition/value operand byte, not a second result byte: several condition paths resolve a value operand and store it there. The local value helper passes raw literal `$E0–$FA` through unchanged; extended `event_value_position_slot_chain_test.c` to check all 27 literals. Changed the call-depth overlap fixture to use `$E0`, yielding unmatched tag `$00` without depending on a `$FF` coordinate. Since frame 13 saves `$D19B` over slot-1 depth and `$D19A` over slot-0 depth, actual operands and thread nesting determine any retail effect. Extended `field_map_event_initialization_test.c` to confirm `$80:E844` clears the 128-byte frame span but leaves depth slot 0 outside it, while `$80:E733` resets the selected thread's depth from D on start; strict-warning focused runs pass. Synthetic D is zero. Full session and authored-script values remain unverified.

## Execute successful text party membership changes

Added `text_party_command_membership_integration_test.c`. It executes the real text add/remove handlers, script operand reader, menu party helpers, character-pointer refresh, and five-slot scene-list updates for adding ID 2 and removing ID 1. It also confirms two synthetic boundary cases: menu-capacity rejection does not stop append into scene slot 4, and a full five-ID scene list overwrites slot 0. The render-heavy actor-rebuild child alone is replaced by a test stub. Strict C11 warnings-as-errors build/run passes; this does not validate authored membership scripts or full actor presentation.

## Execute text party command early returns

Added `text_party_command_early_return_test.c` to call the actual public text party handlers with synthetic script operands. Duplicate add and missing remove both return the next-command sentinel without changing scene/menu IDs or count, and preserve stack, program bank, and the incremented script cursor. Strict C11 warnings-as-errors compile/run passed both cases. Successful mutation/rebuild and five-slot-full behavior remain source-traced but not integrated in this harness.

## Text party command list handoff trace

Mapped the add/remove command's ordering from operand fetch through the four-slot menu helper and five-slot field scene-ID list. Documented menu-child unwind, scene duplicate/miss early returns, add-slot selection, full-list slot-0 overwrite, removal compaction, and post-mutation actor-rebuild unwind. The text parent does not branch on the menu helper's carry/status before scene-list work. This is pinned-source control flow; whole-command composition, authored list values, and reachability remain unverified. No game logic changed.

## Execute field party scene slot loop

Added `field_party_scene_slots_test.c` around the actual `Lufia2FieldRebuildPartyActors` implementation. With controlled child-service returns, a five-ID list causes actor initialization at slots 0–4; a sparse list with `$FF` holes initializes only its two nonnegative IDs. Both strict C11 warnings-as-errors cases pass. The test does not claim authored scene occupancy or graphics/movement parity.

## Field scene party slot-count correction

Rechecked the prior four-plus-terminator description against `field_scene_reset.c`, `actor/party_scene.c`, and `text_party_commands.c`. The source declares five scene actor-ID slots: reset fills all five with `$FF` and sets slot 0 to ID 0; rebuild scans slots 0–4 and initializes each nonnegative byte. Text add/remove also scan five slots, and removal writes `$FF` at slot 4 after compaction. Therefore slot 4 is not a fixed terminator. The add routine's full-list fallback writes slot 0, and the command does not test the menu helper's carry/status before continuing; authored reachability and the relation between five field slots and four menu/battle records are unresolved. Corrected current coverage summaries and the roster report without changing game logic.

## Menu-party duplicate ID byte sweep

Expanded `party_menu_membership_capacity_test.c` from 27 to 411 source-execution checks. It runs the actual add helper with every existing ID byte `$00..$7F`, confirming duplicate status 2 and preservation of count, ID list, and record pointers. The source branches on the existing ID's sign before equality, so high-bit bytes take the empty-slot branch; this harness does not assign them to the authored ID domain. Focused strict C11 warnings-as-errors build/run passed.

## Music sample-list bounds

Added `music_sample_list_bounds_test.c` around the actual `MusicLoadSamples` source body. A full 32-entry high-bit sample list returns at X=32 without reading index 32; a first-byte `$FF` list returns at X=0 without reading later entries. Both focused strict C11 warnings-as-errors cases pass. The synthetic lookup table is terminated immediately, so these cases validate only the list bound/sentinel path and make no claim about authored sample lookup results. The full strict-warning aggregate now has 149 C harnesses plus one resource-codec smoke program (150 programs total).

## Current host build recheck

Ran `ninja -C build/audit-linux-runtime-gl Lufia2Recomp` from the existing configured Release tree. Ninja completed successfully and refreshed the generated build-identity header. This is an incremental target build, not a clean configure/build; no ROM-backed gameplay or runtime comparison was available.

## Exhaustive music sample-cache helper domains

Expanded `music_sample_cache_test.c` from 39 examples to 9,351 checks. All 32 clear start slots are swept with every slot and both surrounding sentinels checked. `Lufia2MusicFindSample` is checked for all 32 starting slots × 256 byte values against a descending reference scan; explicit duplicate, slot-zero, miss, and `$FF`-equals-empty cases remain. Strict C11 warnings-as-errors compile/run passed. The test is synthetic cache-helper validation, not authored sample-list, SPC, or PCM validation.

## Full strict-warning aggregate after sound gate sweep

Re-ran `tools/run_synthetic_c_harnesses.py` after expanding the sound command boundary fixture. All 148 C harnesses and the resource-codec smoke passed (149 programs total), including all 256 sound request byte values. This is synthetic source-level coverage and does not test SPC timing, original sound tables, or audible output.

## Exhaustive sound command byte gate

Expanded `sound_command_threshold_test.c` from four boundary examples to all 256 input bytes. It verifies 143 accepted values `$00..$8E` write `$2140` and mode `$04` to `$2142/$2143` and invoke the wait child; 113 rejected values `$8F..$FF` preserve seeded ports and skip that child. Every case checks accumulator and stack restoration. Strict C11 warnings-as-errors compile/run passed. The wait child remains a stub, so SPC acknowledgement timing and audible output remain outside this test.

## Shared sound-command caller census

Rechecked references to `$80:953B` and the world-map wrapper `$86:D378`. Eleven world-map callsites stage eight fixed values: `$2B`, `$2C`, `$53`, `$6B`, `$73`, `$74`, `$81`, and `$8E`. The text immediate-sound path consumes a one-byte text operand; battle effects read from DP `$C3` and increment that 24-bit stream pointer after the child returns; field-event sound uses the immediate/shared wrapper path. Updated the audio report and project state. This is static source evidence only; authored sound IDs, data-driven values, audible mappings, and ROM/runtime behavior remain open.

## Full strict-warning aggregate after actor sweep

Re-ran `tools/run_synthetic_c_harnesses.py` against the existing decomp/resource libraries after expanding the field actor capacity helper test. All 148 C harnesses and the resource-codec smoke passed (149 programs total). In particular, `field_actor_capacity_alias_test.c` passes 651 checks in the aggregate. Updated the latest workspace validation lines; no ROM runtime comparison was performed.

## Field actor capacity helper sweep

Expanded `field_actor_capacity_alias_test.c` from destination-40 examples to all 64 destination values 0–63 for both `Lufia2FieldRestoreSessionActor` and `Lufia2FieldRestoreReservedActor`. The strict C11 warnings-as-errors compile and run passed 651 checks total, including all source/destination mask and sprite writes for normal actors and reserved `$FD` identity/sprite/tile/state effects. This covers the helper destination arithmetic across the entire descriptor-index range but does not execute `InstallSessionActors` or identify any authored map population.

## Battle turn queue capacity boundary

Joined the `$85:937A` insertion fixture with the source producer bounds: enemy setup visits six pointers, Capsule setup visits one, and party setup visits the active party count, sourced from the four-slot menu capacity except that the two scripted scenario layouts set it to two. These builders insert at most 11 actor records, fitting the 12 three-byte queue slots plus the zero-actor terminator. The insertion harness passes 23 checks; the four-slot party membership harness passes 27; the scenario fixture passes 20, including the two party-count overrides. All three were compiled with strict C11 warnings-as-errors. `BattleInsertTurnBody` has no guard for an extra/malformed insertion: with 11 nonzero entries it selects slot 11, while its Y-decrement-before-compare loop cannot reach insertion offset `$21` until 16-bit wrap. This edge is not exercised; no ROM/runtime behavior was claimed.

## Item-record and Ancient Cave filter cross-reference

Followed `CaveCollectItems` into the raw bank-$96 record layout and compared its direct fields with the common `$81:F1C5` decoder. Raw offsets `$00/$01/$05..$06/$07..$08` correspond to common decoded buffer offsets `+$0D/+$0E/+$12/+$14`. The Ancient Cave filter requires raw byte `$00` bit `$02`, rejects bit `$20` in raw `$00` or `$01`, excludes prices `>= 1000*(floor+1)` below floor `$3C`, and sends raw word `$07` bit `$0001` to list B. At floor `$3C+`, it uses the `$FFFF` limit. The loop scans 466 two-byte pointer entries and appends IDs from `Y >> 1`. Updated the item-record and Ancient Cave reports plus project state. These are source-only findings; no authored ROM rows or Cave build output were available for validation.

## Aggregate verification and status correction

Re-ran the repository's strict-warning aggregate against the existing `build/lufia2-decomp` libraries. All 148 C harnesses and the resource-codec smoke program passed (149 C programs total), including the 65,539-case world-map region search, 1,285 leader-occupancy checks, and 691 field opcode `$85` checks. Updated the README's older aggregate count from 74/75 to the verified 148/149. This validates the source harnesses only; it does not establish ROM-backed behavior or whole-game completeness.

## World-map region search coordinate sweep

Extended `world_map_region_search_test.c` with a full 8-bit X/Y Cartesian sweep against a synthetic rectangle `[64,192) × [32,224)`. All 65,536 pairs call the actual `$86:9EDD` search and verify match/terminator carry, record X, DBR, stack, width state, and resolved resource bank. Together with the three original cases, 65,539 focused checks pass in a strict-warning build. The full strict-warning aggregate passes 148 harnesses plus resource smoke (149 programs). This establishes half-open comparison behavior for the source helper, not authored bounds or overlap priority.

## Field event direct-page mirror fixture correction

The `$85` VM harness now initializes DP actor-slot `$A7` through its canonical `$7E:00A7` WRAM mirror. The prior zero-filled fixture also behaved as slot zero, but its write targeted the noncanonical bus address `$00:00A7`; correcting it makes the fixture's intent explicit. The focused `$85` test (591 cases) and full strict-warning aggregate (147 harnesses plus resource smoke, 148 programs) pass. No game-source code changed.

## `$85` slot-selector source resolution chain

Traced the operand path before adding more local-selector fixtures. `$85` calls `$80:E9ED` (value resolution) and `$80:EA09` (position resolution); the former can resolve `$FC..$FF` into a slot value and then resolve a returned `$A0..$BF` through the global table, while the latter resolves the result again before choosing current slot, point, or actor. `$FF` reaches the adjacent slot-X array in the first resolver. Added the concrete source contract and test limits to the field VM report. No new runtime claims or test cases were added; the 591-case `$85` harness and 148-program aggregate remain the latest passing runs.

Extended the `$85` synthetic actor-list sweep to all 192 list keys `$00..$BF`. Direct operands `$20..$9F` cover keys `$00..$7F`; `$C0..$DF` cover `$A0..$BF`; the middle keys `$80..$9F` are reached through the `$A0` global-value selector with a controlled second lookup. The focused harness now passes 687 cases and the full aggregate passes 147 harnesses plus resource smoke (148 programs). The two-stage slot-local `$FC..$FF` chain remains explicitly unverified.

Added `tools/event_value_position_slot_chain_test.c` to isolate the actual `$80:E9ED`, `$80:E9BC`, and `$80:EA09` resolver entries. Six checks confirm a `$FC` local value selecting point `$E5`, `$FD` resolving local `$A3` through global slot 3 to `$37`, `$FE` reading global index `$1F` at `$7F:D133`, and `$FF` reading the slot-X alias and then selecting point `$E8`. This is helper-level evidence with synthetic values, not a complete `$85` VM composition or authored-event proof. The full strict-warning aggregate passes 148 harnesses plus resource smoke (149 programs).

Fixed the `$85` harness bus model after the composed local-selector case revealed `$FC` reading slot-variable zero instead of variable one. `EventVariableBody` uses SNES `$4202/$4203`; the fixture had not modeled that multiplication, unlike `event_value_position_slot_chain_test.c`. Added multiplier register behavior and four full-VM `$FC..$FF` cases with all eight slot positions seeded consistently: local `$E5`, local `$A3`→global `$E5`, local `$BF`→global `$E8` at index `$1F`, and `$FF` via slot X `$E8`. The focused `$85` harness passes 691 cases; the full aggregate passes 148 harnesses plus resource smoke (149 programs). Values are synthetic and do not establish authored use.

Expanded `event_leader_occupancy_test.c` to 1,285 direct-handler checks. Both B6 set and B7 clear sweep all 256 initial leader-state bytes; each handler also sweeps all 256 actor long-state values to verify the `<2` versus `>=2` occupancy-byte boundary. B7 additionally sweeps all 256 sprite bytes to confirm only `$71..$73` suppress the second occupancy-bit write. Each case verifies cell-bit preservation and current-slot restoration. The full strict-warning aggregate passes 148 harnesses plus resource smoke (149 programs). Authored reachability and retail map behavior remain unknown.

## Field numeric actor opcode `$85`

Extended `tools/event_opcode_85_state_write_test.c` through the actual field VM to cover current-slot positions, all 27 direct point operands `$E0..$FA` plus global-value-indirected inputs, and all 128 direct actor IDs `$20..$9F` plus global-value-indirected inputs against synthetic actor-list records. The harness now passes 591 checks, including every byte copied to `$7E:05BF`, coordinate boundaries, stair-reset state, and VM return state. The full strict-warning aggregate also passed: 147 harnesses plus resource smoke (148 programs). Slot-local indirection, authored event data, ROM behavior, and the semantic meaning of `$05BD..$05BF` remain open.

## Field small-state opcodes `$79/$AB/$B5/$B8`

Added `tools/event_small_state_opcode_test.c` and ran the actual field VM for every byte input to `$79`, `$AB`, `$B5`, and `$B8` (1,024 cases). It confirms `$79` stores the operand at `$7F:E316`, `$AB` writes `$FF` to `$7F:D0BF`, `$B5` clears only bit 3 of screen effects, and `$B8` sets only bit 0 at DP `$72`; adjacent sentinels and return cursor/stack are checked. The fixture models bank-$90 WRAM mirroring. Focused strict-warning run passed; these are source-path effects, not authored-use or semantic labels.

## Field-flag setter opcodes `$86/$A2`

Added `tools/event_field_flag_set_test.c` around the actual field VM. The harness covers all 256 initial field-flag bytes for `$86` and `$A2`, each with four reload-flag patterns (2,048 cases); it checks the expected OR masks, unrelated byte preservation, END/cursor/stack state, and SNES WRAM mirroring from DBR bank `$90`. The focused strict C11 warnings-as-errors run passed. This validates source bit operations and the explicit mirror model, not authored meaning or gameplay reachability.

## Field slot-bit branch opcodes

Added `tools/event_slot_bit_branch_test.c` for actual event VM opcodes `$19`, `$1E`, and `$2B`. Twelve combinations cover every pair of bit-0/bit-7 values, asserting branch target versus operand skip, `$1E`'s first/second target selection, END cursor, slot disarm, and CPU stack return. Focused strict C11 warnings-as-errors run passed. These cases validate the source formulas, not authored flag meanings or ROM script reachability.

## Field opcode `$14` flag-or-cell branch

Added `tools/event_flag_or_cell_goto_test.c`, which runs the actual `$14` event handler through the field VM with synthetic script flag 0 set. The three checks confirm the handler resolves the flag/value operand, takes the relative goto, reaches END at the target, and does not enter the cell-evaluation branch. The source report now records the full branch family: selector `<$60` uses cell-at, `$60..$7F` cell-box, and `≥$80` cell-list before the false-goto tail. Focused strict C11 warnings-as-errors run passed. This is synthetic source execution; authored uses and the false-flag cell paths remain open.

## Field event VM budget boundary

Added `tools/event_vm_budget_boundary_test.c` and executed the actual event interpreter with synthetic NOP bytes through its exact `$1000` work limit. Fourteen checks verify the 4,097th opcode is fetched, handoff occurs before its handler at `$80:CC3F`, Y points beyond that byte, X retains `$00AE`, and DBR/stack match the standalone and timer-slot continuation contracts. A two-slot fixture confirms the same budget persists after slot 0 completes. A nested `$27` fork fixture begins with one parent opcode charged and verifies the child receives the remaining 4095 units before the shared handoff. Focused strict C11 warnings-as-errors compile/run passed; the full strict-warning aggregate passed 142 C harnesses plus resource-codec smoke (143 total). This is source execution with synthetic script bytes, not authored-event or ROM-runtime validation.

## Lufia-local INI startup fallback inventory

Enumerated the actual local configuration reads in `src/main.c`: graphics options, Lufia feature flags, language/FRUE selection, achievement key, room visibility, and platform VSync. Added each missing/invalid outcome and accepted override to `research/host-settings-console-reset-persistence.md`. This closes the Lufia-local fallback inventory; generic host-parser conversions and filesystem fault injection remain open. No runtime setting was changed and no ROM was needed.

## Ancient Cave floor-entry RNG prelude

Added `tools/ancient_cave_floor_prelude_test.c` around actual `$83:9E31`. All 256 DP `$40` bytes are tested at floor 99 and again at floor 1. Both cases verify `(frame & $1F)+1` main-RNG calls via index advancement, including refill from starting index 54; floor 99 checks the early `$F1` destination/map-flag clear, while floor 1 checks the `$83:B5D3` child handoff and controlled unwind under a synthetic zero table row. Floors 1–98 also run with DP `$40=$1F`; a modeled SNES divider plus tagged `$839F4F` rows verifies `(floor-1)/10` band selection. Ten band representatives verify distinct derived music-row values hand off to `$8093FE` before session setup. Focused 620-case test and full aggregate pass. This is a synthetic floor-99 early-return plus floor-1 child-boundary check, not a complete generated-floor or ROM runtime test. Updated the Ancient Cave report, coverage ledger, and project state.

## Default initializer tail-service integration

Removed the remaining three callback stubs from the default-initializer paths in `save_state_restore_recovery_test.c`. `$81:F1C5` now executes the item-record loader; `$82:994E` executes full equipment/stat rebuilding and nested slot/item/modifier children; `$82:C261` executes Capsule-stat loading. Added separate counters to assert each service runs once per initializer invocation, both pre-check and mismatch-fallback. The four focused routes pass; the full aggregate passes 140 C harnesses plus resource-codec smoke (141 programs). `ninja -C build/audit-linux-runtime-gl Lufia2Recomp` also passes. All data tables and default bytes remain synthetic; this is composition evidence, not original-ROM parity.

## Default initializer level-mismatch fallback integration

Enabled the second actual `$81:EC56` call when `$85:C932` detects the synthetic saved-level mismatch. Updated assertions to distinguish pre-fallback decoded evidence (level 20, experience `$010000`, threshold `$000194`) from post-fallback synthetic defaults: party count 3, IDs 0–3, four default member pointers, cleared equipment, and zeroed saved experience. All four focused restore routes pass. The aggregate passes 140 C harnesses plus resource-codec smoke (141 programs). The three initializer tail services remain controlled; all member, inventory, and stats input bytes are synthetic, so this is not ROM parity.

## Default initializer in save-restore parent

Replaced the `$81:EC56` pre-check stub in `save_state_restore_recovery_test.c` with actual `Lufia2InitializeDefaultRecords`; nested `$81:F7BD` and seven `$81:ED8E` children also execute actual source. Seeded the omitted `$85:B2A1` fixture payload and seven terminated inline member records so the test exercises the intended path instead of scanning through stack memory. Kept `$81:F1C5/$82:994E/$82:C261` tail services controlled during default initialization, and kept the second initializer call on mismatch fallback stubbed. The four focused restore routes pass; the aggregate passes 140 C harnesses plus resource-codec smoke (141 programs). Documented these boundaries; no retail payload or runtime parity is claimed.

## Default initializer fixture correction

Traced member-unpack entry X values to inline sources `$85:B2AC,$85:B2C9,$85:B2E6,$85:B303,$85:B320,$85:B33D,$85:B35A`, a `$1D` stride. The earlier synthetic bus had no member payloads, so the identity name scan ran until an unrelated `$FF` and wrote over the stack mirror, changing the saved DB byte. Seeded seven synthetic 29-byte sources with a name terminator at offset 10 and added a DBR `$7E` postcondition to `default_records_initialize_test.c`. The focused strict-warning test passes; the aggregate passes 140 C harnesses plus resource-codec smoke (141 programs). Updated project state and the save/load report. These are synthetic payloads and do not establish the omitted retail bytes or ROM parity.

## Default initializer fixture-boundary diagnosis

Revisited the temporary initializer trace. The WRAM stack-address writes came from `MemberRecordByte` during identity restoration; the synthetic harness initializes the lookup-pointer table but leaves returned member-source bytes zero-filled. Because the identity decoder scans until `$FF`, the missing source terminator is now the leading explanation for the oversized destination-field writes. This remains a fixture-defect hypothesis: the trace did not capture dynamic source/field offsets, and no original ROM is available. Updated the save/load report and project state; next step is a minimally terminated synthetic source payload plus exact argument capture. No production code changed and no test was rerun in this documentation-only update.

## Default initializer register-boundary follow-up

Instrumented temporary copies of `default_records_initialize_test.c` while checking whether actual `$81:EC56` can be composed into the `$85:C60E` restore harness. With the synthetic fixture entering DBR `$7E`, the current helper reaches its first bounded tail-service callback at DBR `$FF` (S returns to `$1FF0`); the standalone harness does not assert this register postcondition. The tail services are stubs and the exact ROM is unavailable, so this is recorded as a current helper/fixture observation, not an original-game guarantee. The parent integration attempt was reverted after its route expectations failed. Added the open register/stack boundary to `research/save-load-erase-menu-flow.md`; further work must localize the writes before treating the value as correct.

## Ancient Cave chest RNG ledger

Counted random-byte calls in `CaveFirstChests` and `CaveChestContents`. Each filled chest word draws one category byte; selection adds one draw except the common-item branch, which uses a two-draw mean. A duplicate spell lookup uses that same common fallback, while the party-list check itself draws none. Derived the content count `2N + 2C + 2D`, with N=7/8 depending on whether a special chest was placed. Enumerated the 256 category bytes against the five source thresholds; counts are 82/45/30/5/58/36. Added the bounded count and exclusions to the Ancient Cave report. No ROM/runtime data was used.

## Netplay guest SRAM routing

Traced the guest save-root switch and shutdown path in the pinned runtime. A guest redirects SRAM and savestate files to `saves/netplay`; shutdown flushes the guest-side SRAM there, switches back to `saves`, clears the in-memory SRAM, and reloads the personal file. The clear prevents sandbox SRAM from surviving when the personal file is missing, since `RtlReadSram` is then a no-op. Added the bounded call flow and evidence limits to the persistence report; no live session or injected file failure was run.

## Host SRAM short-read initialization

Followed `RtlReadSram` into the pinned runner's cartridge allocation and Lufia desktop startup order. On a fresh ROM-backed `SnesInit`, `cart_load` zeroes the entire SRAM allocation before `RtlReadSram`; the netplay shutdown caller also explicitly clears SRAM before rereading the personal file. The generic helper preserves an unread suffix, but both inspected desktop call paths begin with zeroed bytes. Recorded the source paths and limits in `research/game-save-sram-and-state-separation.md`; this was static source inspection, not an injected I/O test.

## Arek/Daos candidate map cross-check

Compared the shrine resource group against the primary map-resource formula in `Lufia2FieldLoadMapResources` and the host L2RD directory keys. Resource IDs `$126` and `$129` yield candidate runtime map IDs `$4D/$4E`; the corresponding L2RD keys 76/77 are absent. This narrows the metadata cross-check but does not identify shrine map assignments or event content: the other resource IDs do not fit the primary formula, and the exact map/resource/event rows require the absent US ROM. Added this distinction and its limits to the Arek evidence report. Verified by source inspection and a deterministic CSV key lookup; no ROM or runtime comparison.

## Base-stat restoration in restore parent

Replaced the `$85:CBDC` callback stub with actual `Lufia2SaveRestorePartyBaseStats`. The harness seeds synthetic growth/base-stat tables and a SNES multiply-register model, then dispatches actual `$81:F87F` and `$81:F9E9` children under the actual parent. Seven records receive computed base stats and three-byte thresholds. For member 3, level 20 produces threshold `$000194` and the packed record supplies experience `$010000`; the real `$85:C932` comparison triggers fallback. Assertions verify seven calls of each actual child type, decoded level, computed threshold, and representative base-stat output. The focused restore test and full strict-warning aggregate pass (140 harnesses plus resource-codec smoke, 141 programs); `Lufia2Recomp` builds and `git diff --check` passes. Table bytes are synthetic, with no authored growth values or retail parity claimed.

## Packed mismatch route in restore parent

Removed the final `$85:C754` stub from the mismatch route in `save_state_restore_recovery_test.c`. All checksum-valid routes now execute the actual party unpacker from the parent payload cursor `$7E:3DBC`. The mismatch fixture writes the three-byte saved experience and packed level byte at member 3 in its 61-byte payload, and seeds equipment bytes for members 0/1. At `$85:C932`, the harness observes decoded member-3 level 20 and experience `$010000`; the actual `$85:CBDC` path computes threshold `$000194`; the actual unsigned mismatch helper then triggers the parent's default-record fallback. Four focused routes pass, including the checksum-fail early return. Data remains synthetic; the later base-stat restoration entry in this log records replacing the `$85:CBDC` stub with the actual parent and controlled growth/experience children, completing decode-to-threshold-to-check composition without claiming authored save compatibility.

## Default-record initialization path

Added `tools/default_records_initialize_test.c` around actual `$81:EC56`. Its bus models the SNES WRAM data/address port used to clear the default workspace. Synthetic bank-$85 data drives four actual `$81:F7BD` table lookups and seven actual `$81:ED8E` member unpack calls; assertions cover the child sequence, party IDs, seven destination pointers, capsule work pointer and `$FF` sentinel, gold/inventory staging, and stack return. The final item-record, equipment-stat, and Capsule-stat services are deliberately controlled child boundaries, so no authored defaults or item values are claimed. The focused test and full strict-warning aggregate pass (140 harnesses plus resource-codec smoke, 141 programs); the `Lufia2Recomp` target and `git diff --check` pass.

## Equipment modifier path in restore parent

Replaced the `$82:F846` modifier-rebuild stub with the actual source call and its real secondary-clear, six-slot select/load, and seven-word accumulation helpers. The mismatch fixture equips IDs 5 and 9 on the first two member records; `$81:F1C5` now executes the actual `Lufia2LoadItemRecord` decoder over synthetic bank-$96 pointers/records and bank-$9E names; its decoded slots feed the real accumulator. Fixture words are deterministic, but no authored item values are claimed. Assertions verify load order and representative sums in both records. The clean payload routes still run the same actual helper with empty equipment. Focused strict-warning restore harness passes four routes. Full aggregate passes 139 harnesses plus resource-codec smoke (140 programs total); `ninja -C build/audit-linux-runtime-gl Lufia2Recomp` and `git diff --check` pass.

## Checksum in restore parent

Replaced the `$85:DE6C` callback stub in `save_state_restore_recovery_test.c` with actual `Lufia2SaveRecordChecksum`. The harness seeds the helper's direct-page source pointer `$7E:3BC8` and length `$0435`, computes the expected fixture checksum from the source helper, stores that checksum on valid routes, and stores a one-bit mismatch on the early-return route. The actual parent call recomputes the value and the trace asserts it matches the fixture expectation. This integrates checksum sequencing and mismatch branching, while independent algorithm checks remain in `save_record_checksum_tail_test.c`; no authored SRAM record is used. Focused strict-warning restore harness passes; aggregate passes 139 harnesses plus resource-codec smoke (140 programs total), the `Lufia2Recomp` target builds, and `git diff --check` passes.

## Party record unpack in restore parent

Extended the save-restore parent harness to execute actual `$85:C754` party unpack and `$85:C8CF` Capsule unpack on clean checksum-valid routes, using synthetic packed bytes at the parent's advancing `$7E:3DBC` party cursor. The mismatch route initially retained a direct predecoded fixture; the later packed-mismatch follow-through below replaces that stub. Existing behavior passes in all four routes, including active Capsule modes 6 and 7. This adds parent-plus-unpack composition coverage but does not validate authored save records. Focused strict-warning restore harness passes; aggregate passes 139 harnesses plus resource-codec smoke (140 programs total), the `Lufia2Recomp` target builds, and `git diff --check` passes.

## Capsule restore parent integration

Updated the save-restore harness child dispatcher to set PB from the JSL target before running each source helper, matching the existing harness callback convention. Added SNES low-WRAM canonicalization for banks `$00-$3F/$80-$BF` at offsets `<$2000`. Ran actual `$82:C515/$82:C261` inside actual `$85:C60E`; the capsule context is seeded at save-header `$7E:3BCD`, because the field-state restore copies header bytes `$3BCD-$3BD1` to `$0A7F-$0A7B`. Four routes now pass: context 6 leaves `$C1=$1021`, context 7 leaves `$C1=$10DF`, mismatch fallback, and checksum-fail early return. The Capsule child leaves DBR `$82` through active stat and mismatch checks; the parent restores `$7E` at its epilogue. Actual party/Capsule unpack and checksum run on clean routes; `$82:F846` and its `$81:F1C5` item-record decoder execute against synthetic item tables for the two mismatch-fixture items. Full aggregate passes 139 harnesses plus resource-codec smoke (140 programs total), and `ninja -C build/audit-linux-runtime-gl Lufia2Recomp` plus `git diff --check` pass.

## Capsule stats context gate

Added `tools/capsule_stats_context_gate_test.c` around actual `$82:C515` and `$82:C261`. A context-6 fixture preserves DP `$C1=$1234`; a context-7 fixture reaches Capsule stat construction and leaves `$C1=$10DF`. The test also records that `$82:C261` leaves DBR `$82`, and uses saved Capsule level 1 to keep the synthetic growth walk bounded. The subsequent save-restore parent integration now covers these child calls under a target-bank callback and synthetic WRAM mirror. Focused strict-warning harness passes 2 routes. Full aggregate passes 139 strict-warning harnesses plus resource-codec smoke (140 programs total); `ninja -C build/audit-linux-runtime-gl Lufia2Recomp` and `git diff --check` pass.

## Restore active-stat pointer input

Compared `$85:C70E` with the pinned bank-$81 `$F4E9` routine: the restore loop loads each candidate pointer into Y and skips zero, but the far helper is `JSR $F4ED; RTL`, and `$F4ED` loads its record pointer from DP `$C1`. There is no Y-to-C1 write in that loop. Extended the harness to execute actual `$82:994E` and its seven `$81:F4D5` calls (record pointers `$0BAD` through `$1021`), then actual `$81:F4E9` under the resulting DP state. In the fixture Y-selected `$0C6B/$0BAD` calls update `$1021`; the C1 coupling remains an unresolved intent/parity question, not a confirmed defect. `$82:F846` equipment modifier, checksum, unpack, and Capsule children remain controlled stubs. Focused restore harness: 3 routes passed. Refreshed aggregate: 138 strict-warning harnesses plus resource-codec smoke (139 C programs total). `ninja -C build/audit-linux-runtime-gl Lufia2Recomp` and `git diff --check` passed.

## Save restore recovery parent integration

Added `tools/save_state_restore_recovery_test.c` around actual `$85:C60E`. Three routes verify that checksum mismatch returns before party/capsule unpack, a valid checksum with clean party thresholds completes without a second default-init call, and one saved member at threshold triggers the seven-record check pass plus a second `$81:EC56` default-init call. The test stubs checksum, unpack, Capsule, equipment/stat preparation, and active-stat-total children; it runs actual `Lufia2PartyPointersFar` with two synthetic IDs/table rows, checks four pointer entries and two nonempty stat-total calls in reverse slot order, and runs the actual `$85:C932` helper for each synthetic record. This establishes parent ordering and pointer scan behavior only, not full payload decode or retail compatibility. The refreshed aggregate passes 138 C harnesses plus resource-codec smoke (139 programs total); the configured port target builds and `git diff --check` passes.

## Save-load party threshold validation

Added `tools/save_party_level_mismatch_test.c` around actual `$85:C932`. Six cases test the low 24-bit borrow boundary, exact and above threshold, level 99 versus synthetic level 100, and 8-bit direct-page counter wrap. The parent clears the counter and checks only seven records before taking the default-record fallback. Updated the save/load report, coverage ledger, and project state; no authored save or retail load was tested. Focused strict-warning compile/run passed. The refreshed aggregate passes all 137 C harnesses plus resource-codec smoke (138 programs total); `Lufia2Recomp` builds and `git diff --check` passes.

## Save-restore child entrypoint inventory

Resolved the address-only entries in the save restore parent against source definitions: `$81:F789` → `Lufia2PartyPointersFar`, `$82:994E` → `Lufia2PartyRebuildAllEquipmentStats`, `$82:C515` → `Lufia2CapsuleSetForms`, `$82:C261` → `Lufia2CapsuleLoadStats`, and `$81:F4E9` → `Lufia2PartyStatTotalsFar`. Updated the save/load report and project state so address identity is separated from still-open authored data and full runtime effects. Source-only audit; no test was added for this naming pass.

## Save-menu direct-page boundary

Checked the normal title/field save-menu roots through their wrapper contracts. The wrappers require A8/X16 and decimal clear but neither guard nor normalize D; descendants access direct-page bytes `$22` and `$5F`. Documented that D=0 synthetic fixtures establish only the fixture state and that ordinary menu caller D remains unknown. The diagnostic D=0 result is kept separate. Source-only refinement; no runtime behavior changed.

## Capsule reset test runtime bound

The active reset test fixture now sets a valid monster index before `CapsuleRefresh`, then samples presence values 0, 1, 2, `$80`, and `$FF` at each of seven slots. This keeps the full source path while avoiding the prohibitively slow 291-run sweep; the 255 non-`$07` mode gate cases remain exhaustive. The focused harness passes 2,250 checks in about 7.5 seconds. Authored Capsule records and retail stat/visual refresh remain unverified.

## Battle vitals to saved party record

Followed target-record resolution through `battle_target_action.c`: current HP and MP updates write record offsets `$11/$13`, and status updates write `$0F`. Joined the standard and scenario-selected battle-party pointers to `$85:CA22`'s later save pack, which reads HP, MP and experience `$5F-$61` from the party record and stores status as `status & $05`. Updated the battle outcome report and project state. Existing HP arithmetic and save-pack harnesses cover source helpers separately; no full damage-to-SRAM integration or retail runtime was exercised.

Validation: the `Lufia2Recomp` target built; focused status-tick, party-record-pack, and special-encounter harnesses passed (4, 10, and 20 checks). After bounding the Capsule reset fixture, the full aggregate passed all 136 strict-warning C harnesses plus resource-codec smoke (137 programs total), and `git diff --check` passed. No retail ROM/runtime comparison was used.

## Battle result to field/save lifecycle

Joined `battle_outcome.c`, `battle_loop_internal.c`, `battle_results.c`, `field_battle_transition.c`, and the existing save-pack report. Confirmed source flow: result 0 enters reward processing; eligible party records receive 24-bit experience and threshold-driven level/stat updates, Capsule experience is separate, gold is added, and `$0B74` battle count only stores the sum when 16-bit carry is clear. Battle finish then follows result/source-specific field-record writeback, fade, contact rescan, event selector 6, Cave defeat, or game-over handoff. The return routine has no direct SRAM writer call; later save packing is a separate path. Updated the battle report and project state. This remains a source join; no retail/runtime data confirms all record pointer aliases or reward values.

Followed the standard battle party pointer producer through `BattleCopyPartyFormation`: active member offsets are placed directly in `WRAM_BATTLE_PARTY_RECORDS`, and result processing dereferences those entries when writing experience. Formation helpers reorder pointers rather than producing a distinct reward record. The report limits this conclusion to the recovered standard route; alternate/scripted setup remains open.

Followed `BattleApplyScenario` and extended `battle_special_encounter_test.c` with the source's selector-1 layout alongside selector 2 and selector 3. Selectors 1/2 replace the battle pointer list with fixed party-record offsets `$0BAD/$0EA5` and `$0D29/$0C6B`; selector 3 sets an encounter flag and leaves the pointer list as set by preceding setup. The focused strict-warning test now passes 20 assertions. This maps the two recovered scenario layouts, not the authored encounter distribution or every scripted battle entry.

Refreshed full validation: 136 strict-warning C harnesses and resource-codec smoke passed (137 programs total), the configured port target built, and `git diff --check` passed. No retail ROM or runtime session was used.

The existing focused `field_battle_return_test.c` was recompiled with strict C11 warnings and passed all 28 checks after the report update. `git diff --check` passes. No new executable behavior changed in this work unit; no ROM/runtime comparison was possible.

## Bare member-unpack integration

Added `tools/party_unpack_bare_integration_test.c` around actual `Lufia2PartyUnpackMemberBare` with synthetic member bytes/tables, a `$97` low-WRAM mirror and SNES multiply-register fixture. Forty checks pass across record decode, equipment zeroing, nine bonus words, base-stat/experience/derived helper composition, full HP/MP initialization and CPU return state. Tracing the final record confirms that `MemberFinish` writes the 24-bit experience threshold at `$62-$64`, replacing the high byte of the trailer word at `$61-$62`; the test asserts this source-level overlap without assigning it an authored meaning. This closes a source-helper integration gap for the bare path; the stored-equipment entry and authored data are not covered. The strict-warning harness passes standalone.

After adding the final overlap assertion, the strict-warning aggregate passes all 135 C harnesses plus the resource-codec smoke program (136 C programs total). The configured `Lufia2Recomp` target builds, and `git diff --check` passes. No retail ROM/runtime comparison was involved.

## Stored member-unpack integration

Added `tools/party_unpack_stored_integration_test.c` around actual `Lufia2PartyUnpackMember`. The harness now chains actual `Lufia2PartyRebuildEquipmentModifiers` and `Lufia2PartyDerivedStats`; its controlled item-record child supplies seven synthetic words per loaded ID. Fifty-nine strict-warning checks pass for header/name, seven copied equipment words, `$BC`, preserved `$74/$76`, 9-bit ID masking, empty-slot skips, seven modifier sums, seven derived outputs and HP/MP. This mirrors the source-mapped save-restore sequence, where `$82:994E` rebuilds equipment after `$85:CBDC` restores base stats. It is not a full save restore and uses synthetic item vectors rather than authored item records. The bare path retains its separate 40-check integration harness; original values and runtime parity remain unknown.

Final validation after composing stored equipment through derived stats: aggregate passes all 136 C harnesses plus resource-codec smoke (137 programs total); `Lufia2Recomp` builds and `git diff --check` passes. No retail ROM or runtime session was used.

Validation after adding both member integration programs: all 136 strict-warning C harnesses and the resource-codec smoke passed (137 programs total); `Lufia2Recomp` built and `git diff --check` passed. No ROM runtime test was run.

## Stored and bare party member initialization

Traced `Lufia2PartyUnpackMember` (`$81:ED8E`) and `Lufia2PartyUnpackMemberBare` (`$81:EE94`) through the shared `MemberFinish` tail in `party/stats.c`. The stored form restores three header words, variable-length identity/name/trailer fields, seven equipment words and a trailing source word. The bare form starts identity at the source cursor, clears seven equipment words, copies nine bonus words at `$74..$84`, and copies one source byte to `$BC`. Both calculate base stats and the 24-bit experience threshold from the record's stored level, derive totals, and set current HP/MP from max HP/MP. Updated the party calculation report, coverage matrix and project state. This trace is verified against checked-in source only; authored records/tables and end-to-end unpack execution remain open.

Validation after this trace: the aggregate passed 134 synthetic C harnesses plus resource-codec smoke (135 programs); `Lufia2Recomp` built incrementally; INI reader (22), INI writer (5), and generic config round-trip passed; `git diff --check` passed. No retail ROM or game runtime was used.

## Generic host config round-trip

Added `tools/run_generic_config_roundtrip.py` to compile the pinned dependency's `tests/host/config_roundtrip_test.c` against the active Lufia-generated `mmx_config.c.o`, matching `util.c`, and configured SDL3 library. The test passes for fullscreen and player-source persistence, VSync legacy and adaptive values, a bare config file, display aspect/shader, and rewind opt-in preservation/round-trip. This exercises the generic host parser/writer with this Lufia overlay. It is separate from `ReadIniText`/`ReadIniBool` and does not implement or test a whole-INI reset.

## INI reader short-read and partial-error behavior

Extended the existing source-including reader harness with two `fopencookie` cases. Successful underlying reads capped at two bytes are transparently joined by the platform's `fgets`. A second stream returns `EIO` only after delivering bytes within the matching key line; the tested glibc `fgets` returns `NULL`, so actual `ReadIniText` reports no match and leaves its output empty. The runner passes 22 checks; the libc-specific result is documented as observation, not a portable guarantee. The generic host parser remains outside this harness.

## Party derived-stat arithmetic and overrides

Added `tools/party_derived_stats_test.c` around actual `Lufia2PartyDerivedStats`. A synthetic record exercises 16-bit wrap, the carry-in to a second modifier, the `$33` `>=200` to 199 clamp, composed `$29/$2B` values, nonzero override words at `$78/$7A`, and BCD `$0099+$0001=$0100`. It also verifies the caller's accumulator, X, Y, status flags, DBR and stack are restored in both binary and decimal modes. Eighteen focused checks and the full aggregate pass with strict C11 warnings-as-errors; aggregate count is 134 C harnesses plus resource-codec smoke (135 programs total). Fixture arithmetic does not identify original table values or remaining UI stat labels.

## Party base-stat table arithmetic

Added `tools/party_base_stats_table_math_test.c` around actual `Lufia2PartyBaseStats`, with a synthetic SNES multiply-register model and invented table bytes. Member 2 resolves the growth offset through the `$70` product and the initial-value offset through `$0E`; at level 9, seven growth additions use the selected row, then the divisible-by-eight step advances the row by eight before the ninth level's addition. The test checks the seven 16-bit accumulators after right shift by four plus the seven strided initial values, as well as return register/stack state. Thirteen checks pass under strict C11 warnings-as-errors. It does not establish original table contents or retail execution.

## Party stat-growth exact limiter threshold

Extended `tools/party_stat_growth_limits_test.c` with paired limit cases. When a stat is four above its cap and the roll is zero, the real growth routine returns normally at `$81:F87D` and leaves the stat at cap+4. At five above, it returns the instrumentation boundary `$81:F87E` with DBR `$97` and stack `$1FED` still in the intermediate state. The four-point fixture also confirms the displayed gain slot is zero after apply because the stat already equals cap+4; the routine overwrites the temporary limited roll with the actual applied delta. All 24 checks pass with strict C11 warnings-as-errors; the full aggregate passes 132 C harnesses plus resource-codec smoke. Authored stat tables and runtime remain untested.

## Party save stat-bonus derivation

Added `tools/save_party_stat_bonus_test.c` around actual `Lufia2SaveDerivePartyStatBonuses`. Its controlled `$81:F87F` child records the selected level and supplies seven synthetic base-stat words. The actual parent computes seven 16-bit record-minus-derived-stat results, including underflow wrap, increments the member index through `$FF→$00`, and restores the normal DBR/stack state. A second case confirms the unwind returns at `$85:CC7B` with the intermediate DBR and child frame still present. The child growth algorithm and authored values remain outside this check. Focused strict-warning run and full aggregate passed; aggregate is 132 harnesses plus resource-codec smoke (133 programs total).

## Party save-record pack path

Added `tools/save_party_record_pack_test.c` around actual `Lufia2SavePackPartyRecord`. Ten traces verify one stat-derivation child then eight calls to the actual `Lufia2SavePackStatBits`, all unwind sites, the party-record pointer and the `$3D` output span. A patterned record checks the first 23 raw output bytes. Exhaustive values `$00..$3F` at all 36 six-bit field positions round-trip through actual pack/unpack, except the documented `$3F→$FF` sentinel expansion; eight two-bit high-pair fields round-trip all values `$0..$3`. All 256 status-byte inputs map through Pack→Unpack to `status & $05`. A synthetic D=0 probe shows equipment bit `$80` at `$67` is dropped; since the eighth stat lane comes from TDC and actual caller D is unresolved, this is not a retail conclusion. Stat derivation remains controlled. Focused strict-warning execution and refreshed aggregate passed; aggregate is 131 harnesses plus resource-codec smoke (132 programs total).

## Capsule save-record packing roundtrip

Added `tools/save_capsule_record_roundtrip_test.c` around the actual pack and unpack entrypoints. A synthetic fixture checks the 23-byte serialized span and round-trips seven split form fields plus seven two-byte fields at high-byte values `$00/$7F`. A second probe sets one packed word's second byte to `$80`; unpack returns it as `$00`, confirming that source path drops bit 7 for this synthetic value. Valid authored range is unknown. No real SRAM/ROM record was used. Focused strict-warning execution and refreshed aggregate pass; aggregate is 130 harnesses plus resource-codec smoke (131 programs total).

## Save-state pack pipeline

Added `tools/save_state_pack_pipeline_test.c` around actual `Lufia2SavePackState`. Ten traces verify the seven party-record pointers and `$3D` cursor advances, Capsule child boundary, tail-copy cursor and checksum handoff/store, plus the nine child-unwind boundaries. Synthetic children only advance X by the source-recorded sizes and supply a checksum word; this verifies parent sequencing and ranges, not child packers' authored values or an original record. Focused strict-warning execution passes; refreshed aggregate passes 129 harnesses plus resource-codec smoke (130 programs total).

## Save-game outer pipeline

Added `tools/save_game_file_pipeline_test.c` around actual `Lufia2SaveGameFile`. Six traces check the `$8090C9` checkpoint, field capture → serialization pack → SRAM file writer order, frame widths, controlled unwind sites, caller register/stack restoration, and rejection of missing child/decimal-mode entry states before checkpoint. The entry clears carry before it pushes status. Child internals are stubbed, so the test establishes only outer source orchestration; record compatibility and host persistence remain outside its scope. Focused strict-warning execution passes; aggregate remains at 128 C harnesses plus resource-codec smoke (129 programs total).

## Music song-ID gate

Added `tools/music_song_id_gate_test.c` around actual `Lufia2LoadSong`. Synthetic input IDs 99, 100 and `$FF` verify the two initial JSL children run before comparison; 99 reaches the checkpoint at `$80942E` and is controlled-unwound before decompression; 100 and `$FF` return at `$80944D` with carry set and skip checkpoint/header/sample/APU work. Child frames, returned A, DB and stack are checked. This proves the source boundary only; no actual song resource was loaded. Focused strict-warning execution passes; the refreshed aggregate passes 127 C harnesses plus resource-codec smoke (128 programs total).

## PPU raster-history helper harness

Added `tools/ppu_raster_history_harness.c` with `tools/run_ppu_raster_history_harness.py`, source-including the real runtime helper. Valid BG2 rows verify little-endian H/V scroll plus mosaic extraction for three rows. Rejection cases cover invalid history, null returned rows, BG index 4, each null output, line count 225 and stride one byte short of `PPU_SAVESTATE_REGS_SIZE`, and check output sentinels remain unchanged. Runner passes. The test does not cover the history producer, caller fallbacks or pixel parity.

## PPU raster-history validity and caller behavior

Traced `Lufia2DrawPpuFrame` in both compile-time paths: native timeline records its return as `s_line_regs_valid`; fallback copies 225 rows before line execution/HDMA and marks the history valid after the loop. `Lufia2LineRegisters(y)` and `Lufia2PpuRasterHistory` expose row 1 as the first visible row; the latter returns validity separately from its output pointers. `Lufia2CapturePpuRasterEffects` checks BG/output pointers, count, validity and stride before copying scroll/mosaic fields. Connected the helper to post-draw `ObserveHandoffRaster` and intro consumers, which have different failure fallbacks. Confirmed runtime reset and state-load application invalidate the cache flags without clearing backing rows. Updated the graphics report and coverage. Added `tools/ppu_raster_history_harness.c` and its runner to call actual `Lufia2CapturePpuRasterEffects` over controlled rows; extraction plus invalid validity/null/width/count/stride cases pass with output sentinels preserved. Native producer timing, caller-specific fallback execution and visual parity remain untested.

## Text WAIT_FOR_BUTTON to prompt timer

Added `tools/text_wait_button_opcode_test.c` around actual `Lufia2TextEngineStepBody`. A synthetic script containing opcode `$01` and a synthetic bank-$80 dispatch word route through the real text-engine loop to `$80:9DB3`. The handler clears elapsed `$1266`, preserves prompt timer `$1265`, saves the advanced script pointer `$09B7`, and returns with caller PB/DB/stack state. This joins the prompt timing path at source level without claiming original table contents or authored opcode reachability. Focused strict-warning execution passed.

## Text prompt timer wrap boundary

Added `tools/text_prompt_tick_test.c` around actual `Lufia2TextPromptTickWithServices` (`$80:9C80`). Five strict-warning source-execution cases verify timer increment and wait, equality behavior, `$FE→$FF` and `$FF→$00` byte wrap, plus a zero-timer/no-new-A/L return. Because the source compares configured timer against elapsed with unsigned 8-bit CMP and waits on carry, a timer of `$FF` never leaves the wait branch. Opcode `$49` writes an 8-bit value to this timer, but authored use of `$FF` is unknown. This is source behavior only, not ROM/runtime confirmation. Updated dialogue and coverage reports.

## Refreshed aggregate and host-config checks

Reran the strict-warning synthetic C aggregate: 124 harnesses plus resource-codec smoke passed (125 C programs total). Ran the separate pinned launcher INI writer harness: all 5 checks passed. Built the configured `Lufia2Recomp` target successfully from `/workspace/Arcanorum-worker/build/audit-linux-runtime-gl`. The initial build attempt used a stale `upstream/.../build/audit-linux` path and failed because it had no `build.ninja`; rerunning against the active root build directory succeeded. These checks validate source helpers and synthetic fixtures only; no retail ROM or game runtime was used.

## Cave defeat and Capsule reset gate linkage

Traced the direct `$0A7F` stores and compared them with the Cave entry/defeat routines. Three direct source stores set `$FF` and two conditional paths set 7; Cave entry clears separate inventory mode `$7F:E759`, while Cave defeat calls Capsule reset without assigning `$0A7F`. The helper's `$07` reset branch therefore depends on reused prior session/menu state, with no established guarantee across all Cave histories. Updated the Ancient Cave and Capsule reports and coverage ledger. Static source search only; no new runtime test or authored-state claim.

## Ancient Cave defeat handler boundary cases

Added `ancient_cave_defeat_test.c` for `$84:8B9C`. Four synthetic boundary cases confirm mode `$FF`, reset marker `$F0`, ORed reset/reload flags, party-then-Capsule child order, and defeat-count saturation at `$FFFF` for inputs 0, 1, `$FFFE`, and `$FFFF`. The child implementations are stubbed at their mapped call boundary. The full aggregate passes 77 strict-warning C harnesses plus resource smoke (78 programs total). No ROM tables or retail runtime were used.

## Capsule reset gate boundary

Added `capsule_reset_gate_test.c` for `$82:C2FD`. The original active-reset fixture repeated the complete reset 291 times and became too slow because every run also enters the Capsule stat refresh. Current fixture uses a valid active monster index and 35 representative presence inputs (five boundaries at each of seven slots), preserving the exhaustive 255-mode gate check. It runs 2,250 assertions covering seven saved levels set to 1, 21 experience bytes cleared, `$11A5` and `$11C2..$11D5` cleared, 0/1 presence normalization, and return state. Authored Capsule data and retail refresh outputs remain unverified.

## Ancient Cave party reset versus fresh initialization

Corrected the reset audit after comparing `$81:ED35` (`Lufia2PartyResetDefaultRecords`) with `$81:EC56` (`Lufia2InitializeDefaultRecords`). The Cave reset unpacks seven default party records and calls two refresh services but does not clear `$09F0..$11D7`; that clear belongs to fresh default initialization. Added `ancient_cave_reset_test.c` to verify the child order, stack/DBR restoration, and that representative seeded bytes remain untouched. Full aggregate passes 75 strict-warning C harnesses plus resource smoke (76 programs total). The callback and memory contents are synthetic; original default-record payloads remain unavailable.

## Last free battle-effect script slot

Extended `battle_effect_script_spawn_test.c` with the last-free-slot boundary: 29 active script slots plus 64 active actor slots seed count 93; the spawn allocates script slot 29 and advances the shared count to 94 (`$5E`). The test checks slot activation, pointer/position fields, return boundary, and stack restoration. The complete aggregate passes 74 strict-warning C harnesses plus resource smoke (75 C programs total). Static source execution only; no authored stream or retail runtime case is claimed.

## Shared effect count correction

A follow-up cross-check found eight C increment statements for `$7E:1BEC`; the USA listing has ten `INC $1BEC` instructions because two shared helpers have paired entrypoints. Producers use 30 script slots and 64 actor slots; the shared END handler clears a slot and decrements the same counter. The resulting 94-slot structural bound does not establish simultaneous occupancy. Corrected the report's earlier script-only interpretation. Extended `battle_effect_actor_lifetime_test.c`: the normal spawn/END changes `1→2→1`, and a synthetic state with all 30 script and 64 actor slots active hands off a further actor spawn at `$81:8FA8` without changing count `$5E`. The full aggregate passes 74 C harnesses plus resource smoke (75 programs total); exact authored stream reachability remains unknown.

## Spawned battle-effect script slot allocation

Traced `Lufia2BattleEffectSpawnScript` from its ascending 30-slot active-byte scan through parent-parameter copy, staged stream pointer/position, zero velocity, active/timer/reload-delay initialization and `$7E:1BEC` increment. When all slots are occupied, the routine hands off at `$81:8FC2` without changing the count. Added `battle_effect_script_spawn_test.c` for a synthetic first-free slot and full-pool case. The combined aggregate now passes 73 strict-warning C harnesses plus resource smoke (74 programs). No authored pointer/data values or runtime path are claimed.

## Battle effect root lifetime and END handler

Traced `$81:895E` effect initialization through `$95:8000` pointer selection into root slot `$7E:4F8F`, including root timer/delay initialization, initial active-script count, and clearing the other script/actor active bytes. Followed spawned-script count increments and `$81:915B` END behavior: with DP zero it clears the current slot and decrements `$7E:1BEC`, with no zero-count check in the source routine. Added a two-case harness; it confirms `1→0` and synthetic `0→$FF`. Also recorded the 65,536-command and 4,096-frame caps as C implementation guard limits, not verified original-game limits. The full aggregate passes 72 harnesses plus resource smoke. No ROM payload/runtime was available.

## Aggregate synthetic harness recheck

Re-ran `python3 projects/lufia2/tools/run_synthetic_c_harnesses.py` against the current pinned decomp libraries. All 71 strict-warning C harnesses and the resource-codec smoke executable passed (72 programs total). Updated the README's stale latest-run counts and the project-state checkpoint. These are synthetic source-execution checks; no retail ROM/data or gameplay runtime was involved.

## World-region caller and staged-destination boundary

Extended `research/world-map-region-transition.md` through the caller and adjacent field-session consumer. `$86:9E4F` runs from the centered-tile block in `RunWorldMapFrames`, followed by `$86:9C71/$86:9ADB`; its fade/reset sequence returns to world-map frame processing. Mapped the separate generic session consumer of `$05AC/$05B0/$05B2` but left the connection from a world region update to later field loading explicitly unresolved. Updated `COVERAGE.md` and `PROJECT_STATE.md`. Static pinned-source analysis only; authored transition records, exact reload-flag writer, and retail runtime linkage remain open.

## World-map entry consumes staged destination bytes

Resolved the generic consumer path in more detail: when reload bit 4 is clear and `$05AC < 2`, `PrepareSessionMap` calls `EnterWorldMap`, which calls `$86:919E`. That setup routine consumes `$05B0` and `$05B1` separately as inputs to `$86:91FE` for world position X/Y and reads `$05B2` to select the initial player-pose value. Updated the region-transition report, coverage ledger, and project state. The live region-update path still returns to its active world-frame loop; no source evidence yet proves that it triggers this entry setup again. No authored records or retail runtime were used.

## World-map destination cell-center conversion

Added `tools/world_map_cell_center_test.c` for the real `$86:91FE` routine. All 256 byte inputs satisfy `Y = input * 16 + 8`, with the expected return PC and M/X width state; decimal mode produces the source boundary handoff. The aggregate runner passes 66 strict-warning C harnesses plus resource smoke (67 C programs total). Extended the region transition report with this converter and linked the test in the coverage description. Synthetic execution; no authored destination values or ROM runtime.

## Field-loop reload gate comparison

Compared `$86:9E4F` stores and return path to `Lufia2FieldPrepareFrame` (`$83:8000`). The field dispatcher requires field-flags/reload conditions to select transition or map-change actions; the region routine does not set those fields in its mapped body and returns through the world frame loop after fade/reset. Recorded this as evidence against a direct reload from the inspected path, not proof against indirect child effects or a later external caller. Updated region report, coverage ledger and project state. Static source only.

Followed known field-side writers for the same dispatcher gate: event VM `EVENT_OP_86` sets field flags `$80` and reload flags `$08`; `EVENT_OP_A2` sets field flags `$20`; event `ApplyAreaTransition` also sets field-flags `$80` and stages reload flags. Added these distinctions and the missing world-to-event link to the region report. Static call/source analysis; no authored event reachability was established.

## World-session yield and ordinary return boundary

Followed `$86:919E` through `PrepareWorldMapFrames`/`RunWorldMapFrames`: the bounded source pass hands off at `$86:925C`, and `Lufia2WorldMapContinueSession` resumes from the same world-loop head. Thus the `$83:B220` code after `EnterWorldMap`'s `$83:B21C` call is not reached through the modeled ordinary world-session return. Recorded child-unwind and retail runtime limitations, and distinguished the port bridge's host scheduler from original-game evidence. Updated region report, coverage and project state.

## Listed region pose-class table

Read `recomp/program/usa.asm` at the code immediately after `$86:9ED8`: its `db 40 20 00 60` matches the source constant base `$86:9ED9`. Updated the report with all four listing-derived classes and expanded `world_map_region_apply_test.c` to seed that table and run all four pose indices through the actual apply/search/index/fade path. With record parameter `$F3`, all four outputs match `$43/$23/$03/$63`. The aggregate runner passes 66 strict-warning C harnesses plus resource smoke (67 C programs total). Listing evidence only; no mounted ROM comparison. Updated the coverage ledger and project state.

## World-map resource pointer arithmetic

Added `world_map_resource_pointer_test.c` for `$86:CDF5` and `$86:9F35`. It runs actual binding and resolution against synthetic resource IDs 0, 1 and 255, checks 18-byte row offsets, source/tile pointers, table-index × 3 pointer lookup, bank return and CPU/DP state. The aggregate runner passes 67 strict-warning C harnesses plus resource smoke (68 programs total). Extended the region report with the resolver and row-offset formula, and updated coverage, README and state. No authored pointer-table values were available.

## `$09EA` source alias audit

Enumerated direct `$09EA` writes and reads in the pinned world source modules. Documented resource-binding callers, vehicle and scene setup writes, and the world-load, flagged-block, perspective, math-resource and encounter consumers. The contextual aliases show that the byte affects more than resource-table selection; no single semantic label or retail reachability is inferred. Added cross-links to the region/resource reports and latest project state. Static source analysis only; no ROM data or runtime was used.

A follow-up search across the entire pinned decompilation source tree found no `$09EA` users outside the already listed world modules and WRAM definition. Cross-checked the USA listing occurrences against the bank `$86` setup/consumer routines. The listing is not a mounted-ROM comparison; indirect writes and retail runtime behavior remain unverified.

## Capsule action-record parameter copy

Traced the generic `$85:CDE5` action-record loader's 12-byte copy through DP `$B8`: `$85:CDFA` selects a source-record offset from `$85:9EEC`, and the copied action work places record byte `+8` at `$7F:F456`, the Capsule handler's 16-bit parameter. Added `battle_action_record_parameter_copy_test.c` to run the extracted copy spans as 5+5+2 synthetic bytes and verify all destination bytes, both parameter bytes, cursor/return boundary, and an untouched trailing byte. The full aggregate runner passes 68 strict-warning C harnesses plus resource-codec smoke (69 programs total). The test does not identify a retail record, the real DP `$B8` setup, the `$85:9EEC` contents, or Capsule-turn reachability.

A local data-presence check found only the `$97:F63B` lookup instructions in `recomp/program/usa.asm`, with no `$97` data segment/table rows, `tables.dat`, game-data payload, or mounted `.sfc`/`.smc` file in the accessible workspace. Added that boundary to the Capsule report. The resulting message/effect values cannot be recovered from the current local source/data set.

## Capsule follow-up Attack versus CapsuleAction

Cross-joined `$81:A79A`'s selected-turn type `$0F` to `$81:AF37` and the `$81:A867` action table. The follow-up handler's marker `$10` branch transfers register D to `$F456` with `TDC`; its entry/child context checks require D=`$0000`, then it sets ordinary Attack type `1`. The table maps actual CapsuleAction handler entry `$81:AD3B` to types `$0B/$1B`. Documented this actor-specific follow-up producer without conflating it with the unresolved producer for the CapsuleAction lookup parameter. Static source/listing analysis; authored reachability remains unknown.

Added `battle_capsule_followup_parameter_test.c` and exercised the real `$81:AF37` body with synthetic child callbacks. Two cases confirm Capsule marker `$10` writes `$0000`, while a party marker reads a synthetic weapon word and applies `$01FF`; both set Attack type `1` and restore the caller boundary state. The aggregate runner passes all 69 strict-warning C harnesses plus resource-codec smoke (70 programs total). This is source-execution coverage only; no authored records or live Capsule battle were used.

## 2026-12-30 — Trace world-map region transition gates

Added `world_map_region_gate_test.c` for `$86:9E4F` and `research/world-map-region-transition.md`. Two synthetic cases cover the pending/state-2 early return and the carry-set no-region branch, including current-region clear and move-phase preservation. Static tracing records the pose-class table lookup, region record offsets, `$F0` parameter-prefix composition, field destination staging, last-region tile save and child-call order for the path that was not runtime-tested. The aggregate runner passes 63 strict-warning C harnesses plus resource smoke (64 total programs). Authored region data, helper `$86:9EDD`, found-region branch execution and retail runtime remain unknown.

Then added `world_map_region_search_test.c` and traced the actual `$86:9EDD` implementation plus resource-pointer resolution. Three synthetic records test `[min,max)` X/Y bounds, one 9-byte scan step, sentinel miss, carry/X results, DBR and stack. The full aggregate runner now passes 64 strict-warning C harnesses plus resource smoke (65 programs total). No authored region payload or retail runtime was used.

Extended the region work with `world_map_region_apply_test.c`, chaining the real search into `$86:9E4F` over synthetic resource and record bytes. It checks the found-region path through map ID, destination word, `$F0` parameter/class combination, tile-byte pair, phase clear, child order, and saved stack/DBR/status restore. All 65 strict-warning C harnesses plus resource smoke pass (66 programs total). Transition children remain stubbed, and no authored region or ROM runtime data was used.

Replaced the three region-transition child stubs in `world_map_region_apply_test.c` with actual start-fade, wait-fade, and reset-display APIs; the latter also dispatches the real second-object target reader and blank-display routine. The actual disable-display and frame-wait children now run too; synthetic memory read behavior advances NMI counter `$0040` and clears fade control to model completion of one frame. `$86:E709` still receives a fixture object pointer. The aggregate runner passes all 65 C harnesses plus resource smoke (66 programs total). Retail NMI timing and region data remain unverified.

Traced and integrated `$86:E709` as the real world-object indexer: active ID × `$1D` through the SNES multiplier, plus table base `$1469`. The region application fixture now invokes it with synthetic multiplier behavior instead of assigning X directly; the selected object pose then drives the synthetic class-table lookup. All 65 C harnesses plus resource smoke pass again (66 programs total). Authored object IDs/table bytes and retail runtime remain unverified.

## 2026-12-30 — Trace world-map vehicle restoration

Added `tools/world_map_vehicle_restore_test.c` for `$86:A1EC`. Two synthetic source-execution cases verify restoring the active player selector, copying saved X/Y/pose from the return-object record, child-call order and animation input, clearing vehicle-active and move-phase bytes, zero-A sound reset, return PC, and CPU state. The aggregate runner passes 62 strict-warning C harnesses plus resource smoke (63 C programs total). Child internals, authored object records, vehicle song/animation data, and retail runtime behavior remain unverified. All material is stored under the Lufia archive; the pinned upstream clone remains unchanged.

## 2026-12-30 — Map vehicle-scene phase flow

Extended the world-map vehicle report with the shared scene 03/07 wrapper path: `$11FC` depth convergence, distinct target-state/control initialization, animation setup and motion-record handoff, phase `$17` plane-offset updates, palette-buffer restore, map-mode clear, object animation/control restoration, and the scene-control-3 call into `$86:A1EC`. This is a static trace of source order and constants only; table contents, child semantics and actual runtime reachability remain unknown. No source was changed and no new harness was needed for this report-only pass.

## 2026-12-30 — Join world-map input to vehicle transitions

Extended the same report through `$86:9766`, `$86:981D`/`$86:9835`, and the input-bit dispatch into enter/leave bodies, moving-arrival check, activation and alternate-scene call. Recorded the tile-center guard and explicit byte predicates while keeping controller labels, target-mode semantics, authored combinations and ROM reachability unknown. This is a source-only branch census; no new test was added.

## 2026-12-30 — Trace vehicle activation

Added `world_map_vehicle_activation_test.c` for `$86:A1C5`. Two synthetic kind/song cases execute the real activation body and check the active-object Y field, selector, phase and active flag, byte-indexed song lookup, child order, and register widths. The test exposed the 65816 `SEP #$10` effect: Y becomes `$00FF` after its earlier `$FFFF` load. The full runner passes 61 C harnesses plus resource smoke (62 programs total). No authored song table, ROM runtime, or actual vehicle transition was tested.

## 2026-12-30 — Trace motion summing and tile-position saves

Added `world_map_motion_state_test.c` for `$86:994C` and `$86:9A44`. Five synthetic byte triples verify the 16-bit sum and carry over the two words beginning at `$1244/$1245`; their overlap at `$1245` means they are not independent operands. A tile-position case verifies copies `$11F2→$11F6` and `$11F4→$11F7`. All 60 C harnesses plus resource smoke pass (61 programs total). The discarded `$16CF` read, a scene caller for each helper, and all open semantic/runtime limits are documented; no ROM data was used.

## 2026-12-30 — Trace the world-map motion record loader

Added `world_map_motion_records_test.c` and a source report for `$86:9470`. Two synthetic fixtures pass through the real five-record loop and validate the ten motion pointer/value words, DP loop endpoints, register transfer, and optional seven-word copy/mirror path. The source's terminal `PLX` transfers the input Y value into X; a nonzero value supplies the base for the optional copies, while Y remains the last loaded record pointer. All 59 C harnesses plus resource smoke pass (60 programs total). Caller table meanings, authored records, ROM bytes, and gameplay cadence remain open.

## 2026-12-30 — Exhaust the moving-arrival mode byte

Extended `world_map_arrival_test.c` across all 256 possible mode bytes for `$86:9AB1`, with state clear and matching target coordinates. The real source subtracts 2 in M=8; only `$02` then reaches arrival success, while every other byte takes no-arrival. The complete aggregate runner passes 58 strict-warning C harnesses plus resource smoke (59 programs total). This is exhaustive source arithmetic on synthetic input, not evidence that retail gameplay uses a particular mode byte.

## 2026-12-30 — Add moving-arrival entry cases

Extended the arrival harness to execute `$86:9AB1` as well as `$86:9AB8`, then renamed it `world_map_arrival_test.c`. Eleven synthetic cases pass, including moving mode `$02` match, mode `$03` nonmatch, mode `$01` 8-bit wrap, and a nonzero state gate. The aggregate runner remains at 58 C harnesses plus resource smoke (59 total programs). This confirms source behavior only; authored mode values, caller timing, and ROM/runtime behavior remain open.

## 2026-12-30 — Trace stopped world-map arrival

Added the arrival report and `tools/world_map_stopped_arrival_test.c` for the real `$86:9AB8` stopped-arrival path. Seven synthetic cases pass: mode/state/coordinate gates, success flag and DP writes, carry/return path, and boundary stops. The aggregate runner passes 58 strict-warning C harnesses plus resource smoke (59 C programs total). The paired moving-arrival entry, authored motion values and real-time cadence remain unverified; no ROM/runtime data was used.

## 2026-12-30 — Trace the world-map tile-class lookup

Added `tools/world_map_tile_class_lookup_test.c` for the real `$86:9A71` implementation. Eight synthetic cases pass across all four target X/Y parity offsets in primary and secondary lists, confirming 16-bit block-index shift/add, sign-based list selection, tile-ID `5*n+1` class-record indexing and `$F0` mask, plus DBR and stack restoration. The aggregate runner passes 57 strict-warning C harnesses plus resource smoke (58 C programs total). The chosen words, tile IDs and class bytes are synthetic; no authored tables, terrain semantics, ROM bytes or gameplay runtime were verified.

## 2026-12-30 — Exercise world-map movement gates

Added `tools/world_map_move_gate_test.c`, which calls the actual `$86:98DB` east-step and source move-check path for eight synthetic cases. The full aggregate runner passes 56 strict-warning C harnesses plus resource smoke (57 C programs total). The cases confirm the `$30/$40` comparisons and gated acceptance paths, nonzero vehicle-kind bypass, the `$31` helper/restore call boundary, movement byte, carry, target X, and stack. The fake arrival helper skips tile lookup; `$86:A1EC` is stub-returned, so table bytes, terrain semantics, and restore internals are not tested. No ROM data or gameplay runtime was used.

## 2026-12-30 — Re-run archived source harnesses

From the canonical archive root, `python3 projects/lufia2/tools/run_synthetic_c_harnesses.py` passed all 55 strict-warning C harnesses plus the resource-codec smoke program (56 C programs total). The battle VM fixture now reports 756 synthetic scenarios and the Ancient Cave RNG helper 130,568 checks. These execute the pinned source with synthetic inputs; they do not validate retail ROM data or gameplay parity.

## 2026-12-30 — Reconcile archive handover with current contents

Rechecked the user-requested project boundary in `/workspace/Arcanorum-worker`: `projects/lufia2/` is the canonical archive, the upstream source is preserved as the recursive submodule pinned at `8c0c315d036ce38f48c18c1c766c78c7082e180b`, and the repository remote is `Gravarium/Arcanorum-worker`. The live archive contains 99 research files and 77 tool/test/utility files. Updated `HANDOVER.md` to reflect those counts and current aggregate verification totals (55 strict-warning C harnesses plus resource smoke); the previous counts are retained in earlier historical work-log entries. No source or ROM data was moved or copied.

## 2026-12-30 — Refresh project build and Python tools

The cached desktop build completed with `cmake --build build/audit-linux-runtime-gl --parallel 3`. Python unittest discovery passed all 41 tool tests. The aggregate runner now labels 50 C test harnesses separately from the one resource-codec smoke program (51 total executables). These checks validate the available build and analysis utilities, not ROM runtime behavior.

## 2026-12-30 — Exercise all due event timers in one tick

Expanded the timer tick integration harness from two to eight synthetic `$81` slots, each with a bank-$90 end script. The bus captures all 16 timer writes in ascending slot order, verifies every timer clears, and checks return PC and stack restoration. Six grouped assertions pass; the full aggregate runner passes 50 C test harnesses plus resource smoke (51 programs total). This is synthetic script/runtime-source evidence, not authored ROM scheduling or frame-cadence validation.

## 2026-12-30 — Cover all current slots for event opcode `$63`

Expanded the active-slot start/end harness from two current-slot examples to all eight positions. With all eight timers armed, opcode `$63` always stages the new event in wrapped slot 0 before `EventOpEnd` clears the original current slot. The test checks the complete timer array and pointer table for each case and passes 32 grouped assertions; aggregate runner passes 50 C test harnesses plus resource smoke (51 programs total). Event data remains synthetic and authored reachability is unknown.

## 2026-12-30 — Cover all event allocator slots

Extended the `$80:E722` event-start harness with one first-free case at each slot index 0–7. Every earlier slot is armed; the selected slot is `$7F`; the harness verifies allocation publication, key and context copy, and preservation of earlier timers. The start-list harness passes 18 checks; the aggregate runner passes 50 C test harnesses plus resource smoke (51 programs total). The event lists are synthetic, so campaign event records and ordinary slot occupancy remain open.

## 2026-12-30 — Exhaust event timer byte transitions

Extended `event_timer_step_test.c` over every 8-bit initial timer value at all eight timer-slot positions (2,048 cases). Only `$81` reaches the due handoff after becoming `$80`; other armed bytes decrement, `$80` disarms to `$7F`, and unarmed bytes remain unchanged. The timer-step harness now passes 2,060 checks; the aggregate runner passes 50 C test harnesses plus resource smoke (51 programs total). This verifies the reconstructed step contract on synthetic memory, not map-script reachability or real-time cadence.

## 2026-12-30 — Exhaust event point-index byte arithmetic

Extended the `$9D/$9E` actual-interpreter harness across all 256 third-operand byte values in both copy directions, using the `$FB` value passthrough. This covers all 256 calculated 8-bit point indexes under `($FB-$E0 + addend) mod 256`; the harness now passes 516 checks. Aggregate runner passes 50 C test harnesses plus resource smoke (51 programs total). Computed indexes outside the declared 64-entry point tables are synthetic address checks only; original script usage and runtime memory safety remain unknown.

## 2026-12-30 — Exercise battle division by zero

Added actual-VM zero-divisor cases for unsigned `$55` with dividend 1 and signed `$10` with positive dividend 20. Inspected the pinned `snesrecomp` `runner/src/snes/snes.c` handler: `$4206=0` sets the quotient to `$FFFF` and the remainder to the dividend, confirming the fixture's model. The game's two-stage 24/8 helper stores `$FEFF` in both fixtures. Updated the scenario-count guard so new cases must pass, not just print a failure. The VM harness passes 756 scenarios; the aggregate runner passes 50 C test harnesses plus resource smoke (51 programs total). No physical SNES or ROM test was performed.

## 2026-12-30 — Record the runtime reset write set

Added the exact static-field write set for `Lufia2ResetRuntime` to the host settings/reset report and coverage ledger. The callback resets adapter startup/resume/counters and invalidates raster and pending extension-state flags; it leaves their backing buffers, the NMI video observer, SRAM, emulated core state, and INI files untouched. The report distinguishes this callback from the desktop Ctrl+R snapshot path and marks the result as source inspection rather than live runtime evidence. All Lufia project records and the pinned clone remain under `projects/lufia2/`.

## 2026-12-30 — Exhaustive Ancient Cave mean arithmetic

Extended the Cave RNG harness across all 65,025 pairs of reachable scaled outputs 0–254. At bound `$FF`, random bytes 1–255 realize those outputs; the mean helper matches `((first + second) mod 256) >> 1` for every pair and advances the RNG index twice. The complete Cave helper harness passes 130,568 checks; aggregate runner passes 51 C harnesses plus resource smoke. The test verifies helper arithmetic, not authored generator sequences.

## 2026-12-30 — Exhaustive Ancient Cave RNG scaling

Extended the Cave random helper harness across every byte bound and draw byte (65,536 pairs). The result always matches the Mode 7 high-byte product `floor(bound * draw / 256)` and advances the table index once. Together with index, mean-wrap, and entry-context cases, the harness passes 65,543 checks; all 51 aggregate C harnesses pass. The synthetic test does not establish generator draw sequences or original-table distributions.

## 2026-12-30 — Exhaustive Capsule output selectors

Extended `$40` selector coverage across all 256 bytes. Selectors 0–127 write global words; 128–255 map through local `$BE/$C1` bases and low-seven-bit slot indices. Both local base tables/context paths are exercised with seeded rows. Boundary writes include `$7F→$7F:F50C`, `$80→$7E:0115`, and `$FF→$7E:0313`. The Battle VM harness passes 754 scenarios; aggregate runner passes 51 C harnesses plus resource smoke. Actual battler bases and retail selector usage remain open.

## 2026-12-30 — Capsule ability variable selectors

Added actual-VM `$40` writer cases for global selector `$7F` and local selectors `$80/$FF`. They write `$0005` to `$7F:F50C` and seeded destinations `$7E:0115/$7E:0313`. Fixtures seed script context `$0A13` separately from local-base choice `$0A52`, confirming the two source roles. The battle VM harness passes 501 scenarios; aggregate runner passes 51 C harnesses plus resource smoke. Retail actor bases and selector occurrences remain unverified.

## 2026-12-30 — Capsule ability group extraction

Added actual-VM `$40` checks for every one-hot packed source bit 0–15 across forms 1–6. Outputs match the recovered three-bit group slice; `$FFFF` at forms 6, 7, and 255 yields `$01`, `$00`, `$00`. These validate source arithmetic with synthetic words, not retail flags or reachable form range. The battle VM harness passes 498 scenarios; the aggregate runner passes 51 C harnesses plus resource smoke.

## 2026-12-30 — Populated battle popup filters

Added actual-VM popup-slot cases with type `$03`: explicit mode `$01` is accepted and increments `$7E:4F0A`; fixed mode `$04` rejects it and leaves the count at zero. Both check cursor and CPU restoration. The battle VM harness passes 399 scenarios; the aggregate runner passes 51 C harnesses plus resource smoke. Other type/mode combinations and visible popup output remain unverified.

## 2026-12-30 — Exhaustive battle opcode `$3F`

Extended `$3F` capsule-ability jump coverage across every operand byte (0–255) with synthetic ability mask `$05`. Only indices 1 and 3 branch; zero yields `$80`, indices 1–8 produce one-hot masks, and 9–255 shift out. Taken and fallthrough cursor positions are checked. The battle VM harness passes 397 scenarios; the aggregate runner passes 51 C harnesses plus resource smoke. Authored script operands and capsule records remain unverified.

## 2026-12-30 — Battle opcode `$3D` child boundaries

Added the three actual-VM `$3D` boundary cases: without a child callback, execution hands off at `$85:B470` before consuming the effect byte; child unwind returns at `$85:BD57` after consuming it; and a child returning with M16 hands off at `$85:BD5B`. Together with the synthetic child-return success case, the battle VM harness passes 143 scenarios. The aggregate runner passes 51 C harnesses plus resource smoke. These fixtures establish wrapper control flow only; native effect rendering and retail effect IDs remain unverified.

## 2026-12-30 — Battle opcode `$3D`

Added actual-VM PLAY_EFFECT coverage with synthetic effect byte `$2A`; the callback receives child `$81:895E` and a three-byte frame, simulates RTL, and the parent reaches the following end opcode at cursor `$8003`. Caller CPU state is restored. Updated the action/call/wait report, coverage, handover and current state. The aggregate runner passes 51 C harnesses plus resource smoke; battle VM total is 140 scenarios. Rendered effect behavior and retail effect IDs remain unverified.

## 2026-12-30 — Party-byte invalid-marker handoffs

Added `$44–$46` invalid-marker fixtures with Battler B marker `$80`. Each reaches `$85:C0D8`: `$44/$45` consume both operands first (cursor `$8003`), while `$46` stops after its offset byte (cursor `$8002`) and leaves the branch word unread. At the boundary, PBR is `$85`, DBR is `$85`, and the script bank remains `$96`. Updated the variable/group report, coverage, handover and current state. The aggregate runner passes 51 C harnesses plus resource smoke; battle VM total is 139 scenarios. No original ROM/runtime was used.

## 2026-12-30 — Battle party-byte opcodes `$44–$46`

Added actual-VM cases for party-byte write/read and both `$46` outcomes. With synthetic `$97:FE26[0]=1`, selected actor marker 0, and record offset 4, `$44` writes `$A5` at `$7E:14F0`; `$45` reads it into global variable 0; `$46` branches by `$0010` when the byte is zero and falls through when nonzero, consuming the branch word either way. Updated the variable/group report, coverage, handover and current state. The aggregate runner passes 51 C harnesses plus resource smoke; battle VM total is 136 scenarios. Retail lookup values and invalid-marker handoff remain open.

## 2026-12-30 — Battle opcode `$3C`

Added four actual-VM `$3C` cases using synthetic stat `$08=7`: zero stays zero; positive `$0010` grows to `$0017`; negative `$FFF0` grows by magnitude and restores sign as `$FFE9`; minimum word `$8000` becomes `$7FF9` under 16-bit modular arithmetic. The handler consumes no script operand. Updated the movement report, coverage, handover and current state. The aggregate runner passes 51 C harnesses plus resource smoke; battle VM total is 132 scenarios. No original ROM/runtime was used.

## 2026-12-30 — Side-leader context branch

Reviewed the existing `$2F/$30` VM fixtures and found `$30`'s nonzero-context branch was described but not exercised. Added marker `$01`, context 1, and a synthetic `$7E:153C` value `$09`; the handler publishes that byte through the requested selector. Existing negative-marker `$15FE` and zero-context `$0A7A` cases remain. Updated the variable/group report, coverage, handover and current state. Aggregate runner passes 51 C harnesses plus resource smoke; battle VM total is 128 scenarios. This verifies branch plumbing with synthetic values only.

## 2026-12-30 — Battle opcodes `$26/$27`

Added actual-VM tests for both byte-record writers with a synthetic byte-offset row `$00 → $40`. `$27` writes operand `$5A` at `$7F:F48E`; `$26` adds 2 and writes it at `$7F:F490`. Both consume two operand bytes and leave the neighboring byte unchanged. Updated the movement report, coverage, handover and current state. The aggregate runner passes 51 C harnesses plus resource smoke; battle VM total is 127 scenarios. The synthetic row does not establish retail offsets or authored selectors; no original ROM/runtime was used.

## 2026-12-30 — Battle opcode `$25`

Added actual-VM `$25` coverage with synthetic selector row `$00 → $40` and CPU D register zero. The opcode consumes two operand bytes, stores zero at `$7F:F490`, writes `$00A5` at `$7F:F492`, and preserves `$F48E`. Only the zero-DP fixture is asserted; nonzero D behavior and retail selector rows remain open. Updated the movement report, coverage, handover and current state. The aggregate runner passes 51 C harnesses plus resource smoke; battle VM total is 125 scenarios. No original ROM/runtime was used.

## 2026-12-30 — Battle opcode `$24`

Added actual-VM `$24` coverage with a synthetic selector row mapping selector 0 to record offset `$40`. The script's `$1234` word and `$A5` byte land at `$7F:F48E/$7F:F490`, with all four operand bytes consumed. The fixture explicitly does not claim that the offset or selector is present in retail data. Updated the movement report, coverage, handover and current state. The aggregate runner passes 51 C harnesses plus resource smoke; battle VM total is 124 scenarios. No original ROM/runtime was used.

## 2026-12-30 — Battle opcode `$23`

Added an actual-VM `$23` step-setup case using operand `$1234`. It confirms `$F462=$EDCC` by 16-bit negation, `$F45A/$F464=$20`, two operand bytes consumed, and no write to the pre-seeded action code or `$F45C`. The source's final load of A=`$0005` is therefore kept distinct from a stored action code. Updated the movement report, coverage, handover and current state. The aggregate runner passes 51 C harnesses plus resource smoke; battle VM total is 123 scenarios. No original ROM/runtime was used.

## 2026-12-30 — Archive consolidation and battle opcode `$21`

Rechecked the archive boundary requested by the user: `projects/lufia2/` is the authoritative project area in `Gravarium/Arcanorum-worker`; it contains the source/provenance records, 98 research files, 72 tool files, and the initialized recursive upstream submodule pinned at `8c0c315d036ce38f48c18c1c766c78c7082e180b`. The separate `/workspace/Lufia2SNESRecomp` checkout is at that same root revision and clean, so it remains only a local build cache. Updated the movement report to include `$21` and added a real-VM synthetic boundary fixture: word `$FFFF`, value `$7FFF`, trailing byte `$FF`; confirmed `$F45C=$FFFF`, `$F462=$8001`, `$F45A/$F464=$20`, action `$05`, and the expected cursor after five operand bytes. Aggregate strict-warning runner passed all 51 C harnesses plus resource smoke; battle VM total is 122 scenarios. No ROM-backed script or gameplay runtime was used.

## Archive location and current checkpoint

All durable Lufia II findings and artifacts are under `projects/lufia2/` in `Gravarium/Arcanorum-worker`; `upstream/Lufia2SNESRecomp` is the pinned source submodule, and `SOURCE_BASIS.md` records its provenance and exact revisions. The archive currently contains 98 research files and 72 tool/test/utility files. The exact commercial ROM is not stored here or mounted in this workspace. The handover and coverage index distinguish implemented/source-backed findings from synthetic tests, hypotheses, and ROM/runtime gaps.

## Workspace build and archive verification

The existing `build/audit-linux-runtime-gl` tree previously refreshed successfully, and `Lufia2Recomp` remains an x86-64 ELF with no missing shared-library dependencies. The current archive runner passed 49 `*_test.c` C harnesses plus `resource_codec_smoke.c` (50 executables total); the previous `python3 -m unittest discover -s tools -p 'test_*.py'` run passed all 41 Python tests. These confirm the configured cached host build and source-level helper/tool suites; they are not a clean configure, ROM-backed test, or gameplay parity check.

Added `tools/battle_enemy_script_route_test.c` to bridge battler/configured script offsets into the VM. It invokes actual `$81:B1C9`, `$81:B1A3`, `$81:C5CF`, `$81:FCE2`, and `$81:FAC9` helpers through a child callback. Four cases confirm battler `$4A=$4567` resolves to `$96:EB27`, battler zero selects `$85:EF20`, configured `$0102` plus `$A000` selects `$96:A102`, and configured zero selects `$85:EF20`. All reach the VM and restore caller state; aggregate strict-warning runner passes 48 C harnesses plus resource smoke. Fixture values validate wiring only; authored enemy records, data scripts, and choice semantics remain unresolved.

Added `tools/battle_script_vm_action_request_test.c`, exercising the actual `$85:B452` VM on synthetic `$21`, `$22`, `$28`, `$29`, `$2A`, `$2B`, `$2C`, `$2D`, `$2E`, `$37`, `$3E`, `$41`, `$53`, and `$54` streams and handler-table rows. The seventeen cases verify operand consumption and writes at `$7F:F454/$7F:F456`, movement fields, `$22` arithmetic over synthetic stat values, both `$37` branches, and both `$2D` capacity outcomes, and both `$2C` spell-usability branches; the `$2D` unavailable branch keeps the prior action code/argument and sets only condition 2. `$2C` uses synthetic spell/stat data. They also verify preserved high bytes and untouched arguments for code-only writes. `$00` ends each script; the harness checks caller stack, DBR, widths, and final cursor. The complete aggregate run passed 49 C harnesses plus resource smoke (50 executables). This confirms fourteen distinct source-defined opcodes, not authored opcode occurrence, retail table bytes, or downstream battle execution. The test establishes that the VM entry consumes a caller-seeded DP cursor at `$BB..$BD`; its per-loop helper prepares variable bases but does not initialize that cursor from the caller-save fields.

## Bank-$96 character selector parser and archive placement

Continued the Lufia work inside the canonical Arcanorum archive, alongside the pinned `upstream/Lufia2SNESRecomp` source checkout. Added `bank96_character_record_selector_test.c` to call the actual `$81:FC0B` constructor with synthetic records; it checks the skipped selector-5 payload, selector 6/7/8 writes at `$48/$4A/$4C`, ID/name copies and CPU return/DBR/stack state. Updated the record-loader report, coverage ledger, project state and README index. The routine reads absolute `$09F2` with DBR `$96`; the pinned memory map confirms `$96:09F2` aliases low WRAM `$7E:09F2`, matching the caller's staged ID. The test models that alias. Aggregate strict-warning runner passed all 46 C harnesses plus resource smoke (47 executables). This is synthetic source verification; no ROM bytes or gameplay runtime were used.

Extended the same real-constructor harness across the selector's upper byte range. The 8-bit `ASL` carry survives the `REP #$20` width change and feeds the 16-bit `ADC #$0048`; synthetic selectors 133, 134 and 255 confirm writes at `$0146`, `$49` and `$013B`. The test passes under the aggregate strict-warning runner. These values establish the parser's arithmetic only; whether such selectors occur in the absent character/enemy records remains unknown.

Added `tools/spell_menu_stable_partition_test.c`, exercising the actual selected-member preparation and `$82:B3AD` sorter. Its child callback invokes the real `$82:9971` member-pointer resolver, then supplies fixture spell-record flags for a synthetic 36-slot list. The harness verifies DP `$2A` becomes record base plus `$96`, MP publication, stable partition, `$FF` fill, child counts and CPU/return state: 44 assertions pass. The aggregate runner now passes 47 C harnesses plus the resource smoke program. These results validate source control flow with synthetic list/record values; authored spell flags and visible category labels remain unknown.

## Spell-menu grouping and list mutation

Traced `Lufia2MenuSortSpells` at `$82:B3AD` beyond the existing two-group note. It scans the 36-byte array through DP `$2A`, temporarily clears occupied bytes to `$FF`, resolves each record through `$81:F404`, tests byte `$08` mask `$40`, appends the ID to one of two scratch groups, then copies group 1 followed by group 2 back to the source array. This is a stable in-place partition in original order within each group, not a name/cost sort; the helper does not deduplicate. The caller binding for DP `$2A` and whether every member-list caller uses this path remain open. Updated the spell report and coverage. No ROM data was needed; no test was added for this documentation-only trace.

## Spell-menu selected-member pointer binding

Followed input states 9/5 from `Lufia2MenuRunListInput` to `$82:B60A`. In spell mode 2, the handler cycles/wraps `WRAM_MENU_SPELL_MEMBER`, skips member records with byte `+$0F` bit `$04`, publishes the selected list index, and reads `$8E:D8BB` into `WRAM_MENU_SPELL_LIST_ID`. Its child `$82:B5ED` stores the selected index in DP `$22`, calls `$82:9971`, which writes the corresponding `WRAM_MENU_PARTY_CHARACTER_OFFSET` entry to DP `$2A`, reads member MP at `+$13`, and advances DP `$2A` by `$96`. This confirms that after the member-switch path DP `$2A` points to that member's learned-spell array. Initial menu-open setup and coverage of all sorter invocations remain open. Updated spell report, project state and coverage; no ROM data/test was needed.

## Full L2RD sparse-paint validation

Extended the v6 archive validator to parse every codec-0 signed-coordinate record and codec-1/2 gap-coded record, including zlib framing for codec 2. It checks in-band coordinates, strictly increasing cell positions, supported block/sentinel values, canonical gap termination, and exact decoded-stream consumption. The checked-in asset's 2,706 sparse paint records across 17 maps all validate; codec 1 is covered by synthetic fixtures because this asset currently uses codec 0 and codec 2. Added raw, gap-coded, zlib, sentinel, corrupt-value, and trailing-byte unit cases. All 23 Python inventory tests pass. This validates host metadata structure only; no retail ROM hash or map identity was checked.

## L2RD per-layer fill inventory

Extended the archive inventory parser to decode and validate each MAP6 layer's void-fill mode, source cell or explicit block, plus the two extension bytes and repeat byte. Expanded the 98-row CSV to 19 fields and added synthetic checks for fill decoding, invalid source coordinates, out-of-range block IDs, invalid mode, and repeat bits. The v6 record key `0x0D` is 32×40 with no sparse paint records, but both layers use source-cell fill from `(0,0)`; therefore it is not an absent room entry or a no-op record. Its identity as the Foomy Woods referred to by stale v5 prose remains unverified against the exact USA ROM. All 19 Python inventory tests pass.

## L2RD renderer setting distribution

Cross-checked the 98-row fill/extend/repeat inventory against `Lufia2MapVoidMode`, `LUFIA2_ROOM_EXTEND_*`, `RepeatSteps`, `RepeatAxis`, and `ResolveWideCell`. BG1 fill is source-cell on 97 maps and transparent on 1; BG2 is source-cell on 96 and transparent on 2; no explicit-block fill occurs. Both layers use fill extension on 65 and map extension on 33, with no visible-extent mode. Directional repeats are 1/2/3 steps in counts left 87/9/2, right 86/10/2, up 85/2/11, down 87/1/10; no field encodes 4. Added the source behavior and these asset-only counts to the world-map report. The implemented block-fill and visible-extent branches are not exercised by the checked-in v6 data.

## Aggregate synthetic C harness runner

Added `tools/run_synthetic_c_harnesses.py` to compile each `tools/*_test.c` and `resource_codec_smoke.c` with `-std=c11 -Wall -Wextra -Wpedantic -Werror`, both public/private decomp headers, and the built decomp/resource-format libraries. Against the fresh `build/lufia2-ancient-cave-rng` library it passed all 29 C harnesses; the 14 Python inventory tests also passed. CTest remains empty, and none of these synthetic checks establishes ROM runtime parity. Added the reproduction commands and current result to README, state, and coverage.

## Ancient Cave candidate-list selector bound

Traced `CaveCollectItems` and `CaveChestFromList`: 466 two-byte item-pointer slots are examined; accepted IDs are appended at two-byte strides to 16-bit ends based at 0 and `$1000`; chest selection reads only the low end byte and shifts right once. Thus selection limit is candidate count modulo 128. This confirms the representational boundary but not whether original item-table flags produce a list at or above 128. Updated the Ancient Cave report, project state, and coverage without asserting a retail defect.

## Ancient Cave random helper arithmetic check

Built the pinned `lufia2_decomp` library from a fresh `build/lufia2-ancient-cave-rng` configure and added `tools/ancient_cave_random_test.c`. A synthetic bus emulates the Mode 7 multiplier and seeds controlled random-table bytes. Seven checks passed: scaled `$FF*$FF` gives `$FE`; the random-index helper shifts `$FE` in 8-bit A to `$FC` and transfers that zero-extended value into X16; two `$FE` scaled draws wrap their sum to `$FC` before halving to `$7E`; the random index advances by the expected number of draws; and a wrong-bank call hands off at `$83:9E1B`. Updated the Ancient Cave report, project state, coverage, and README. No ROM or full floor-generation path was run.

## Ancient Cave snapshot table trace

Compared the entry snapshot loop in `cave_entry.c` and exit restore loop in `cave_exit.c`. Both consume five-byte descriptors from `$84:$8B20` (destination word, bank byte, length word) until destination `$FFFF`; entry copies source ranges to the WRAM port at `$7F:B000`, and exit restores those packed bytes to the descriptors. The declared `WRAM_ANCIENT_CAVE_STATE_BACKUP_COUNT` is 1,931, but neither loop enforces or derives that count. The saved-item buffer begins separately at `$7F:BF00`. Updated report/state/coverage; exact descriptors and total bytes remain ROM-data unknown.

## Archive consolidation and current source location

Confirmed that `projects/lufia2/` contains the complete durable Lufia work product and that `upstream/Lufia2SNESRecomp` is the canonical pinned clone (root commit `8c0c315d036ce38f48c18c1c766c78c7082e180b`, with the pinned decomp and platform submodules initialized). The separate `/workspace/Lufia2SNESRecomp` checkout is the same commit with no tracked edits; it is a cache, not a second archive. Updated the README and source-basis wording to make this boundary explicit. Removed an untracked Python bytecode cache; no source or analysis artifacts were removed.

## Headless config-parser smoke follow-up

Resolved the apparent `[Lufia2Features]` parser discrepancy by checking the Lufia-generated `mmx_config.c`: `cmake/Lufia2ConfigOverlay.cmake` adds that section as host-owned, so startup emits no invalid-section warning and Lufia's later local read still consumes its keys. The generated default `config.ini` does produce five generic “Can't parse” warnings for `HDMode7Filter`, `HideBottomScanline`, `MotionInterpolation`, `PresentRate`, and `PresentRateHz`; the local `LoadVisualConfig` reads them afterward. Recorded the source/runtime distinction in the host-settings report, coverage ledger, and project state. The SDL dummy driver still cannot create the OpenGL window, and no ROM/gameplay/reset run occurred.

## Event opcode route inventory regression test

Refactored the route inventory tool to expose a reusable source-root collector and added tests for full 162-name coverage, the five source-family counts, and the four constants intentionally referenced from both the main script and actor/object routes. The CLI still reports zero missing or out-of-enum handlers. All 12 Python inventory tests passed; the check remains limited to pinned source routing and does not establish ROM table bytes or script reachability. Linked the test from the project README.

## L2RD per-map metadata listing

Added `--details` to `l2rooms_inventory.py` and generated `research/l2rooms-v6-map-records.csv` from the checked-in L2RD v6 asset. It lists all 98 unique host-side records with dimensions, kind, paint band, codec, patch count, payload size, and both void-mode codes; totals remain 2,706 paint records, 81 codec-0 and 17 codec-2 rows. Added a consistency test that re-parses the asset and matches every CSV field. All 14 Python inventory tests passed. This remains widescreen metadata, not original SNES map data or map naming evidence.

## Runtime map ID to L2RD lookup

Traced the host renderer from `g_ram[$05AC]` to `Lufia2RoomDataFindMap`: ID 0 exits as overworld; otherwise the call key is the byte value `runtime_id - 1`, and the L2RD directory compares that key exactly. The metadata inventory has no key 0 and contains keys 1–74 and 85–236, so the exact host lookup range is now documented. This establishes code and asset behavior only; it does not identify retail maps or establish a defect. The ROM name-table source has a distinct documented entry `N+1` → map `N` convention and is not sufficient to label L2RD records. See the [world-map/resource report](research/world-map-resource-and-room-data-inventory.md) and coverage ledger.

## L2RD coverage note version drift

Compared the pinned `ENHANCEMENTS.md` text (v5, 76 maps, key `0x0D` named as missing Foomy Woods) with the actual checked-in L2RD v6 inventory (98 records; key `0x0D` is present as a 32×40 no-paint record). Updated the world-map report and ledgers to distinguish the stale v5 prose from current v6 asset facts. This does not independently verify the retail map identity of the row because the exact ROM is unavailable.

This is a record of work represented in this archive. “Mapped” means source or project documentation was inspected for a bounded path; it does not mean the entire system is complete or that original-ROM behavior has been verified.

## Archive location check

Verified the Walker project root is `/workspace/Arcanorum-worker`, the Lufia archive is `projects/lufia2/`, and its initialized upstream submodule is pinned to `8c0c315d036ce38f48c18c1c766c78c7082e180b`. The extra `/workspace/Lufia2SNESRecomp` checkout has the same root commit and a clean tracked worktree; documented it as a local build/work cache, not the archive of record. New Lufia notes, tools, patches, and progress records belong under `projects/lufia2/`.

Rechecked mounted files under `/workspace`, `/mnt/data`, and `/mnt`; no ROM or archive file is available in this environment. Recorded that prior-chat upload references do not provide a local ROM path for byte comparison or gameplay execution.

Cross-referenced `$85:9EEC` consumers: besides `$85:CDFA` action/turn-record pointer selection, the party-status detail path uses the same table to get a `$7F:0000` slot pointer and reads slot byte `+6` for the status-icon tile lookup. Recorded only this shared use; table bytes and complete enemy AI selection semantics remain unknown.

Follow-up correction to earlier “no producer” wording: `$85:92D8` (`Lufia2BattlePublishPartyAction`) is a confirmed party-side writer to a `$85:CDFA`-selected `$7F:0000 + X` staging slot, at word offsets `0, 2, 6, 8`. This does not identify a bit-7 enemy-slot producer or writes to `$7F:F5A6`; those remain unresolved.

Mapped the shared `$81:FC0B` character-record constructor's fixed bank-$96 source reads and destination offsets, plus its zero-terminated selector/word loop. This narrows the source-data contract used for both new party records and enemy battlers: selector 7 writes destination `$4A`, which the enemy script path reads as a relative offset. Added a dedicated report and left all payload bytes, field meanings, selector-list lengths, and script contents explicitly open.

Traced the unannotated `EVENT_OP_IMMEDIATE_SOUND` handler from its next-byte operand through the map-flag gate, `$2140` command port, mode-4 writes, reply polling and clear path. The source enum target `$80:D2BB` is not a script byte ID; operand meanings and authored values remain unresolved. Added the event/audio bridge report without asserting soundtrack content or original runtime output.

Traced `EVENT_OP_REFRESH_PARTY` and `EVENT_OP_REFRESH_PARTY_CLEAR_MODE`: both preserve actor state/slot around actor-slot update, sprite rebuild, and record-offset calls; the latter clears DP `$72` bit 0 before that sequence. Followed `$83:A21A` to its later DP `$72` bit-0 read/write, leaving its semantic name and all authored opcode IDs unresolved.

Traced `EVENT_OP_CENTER_LAYERS`: its two operands are unsigned 8-bit additions to actor tile X/Y, stored as low-byte DP cells `$56/$58` with zeroed high bytes. The scroll helper walks four layer entries, applies zero/scaled/default target branches, caches 16-pixel coarse offsets, rebuilds sprites, and sets `SCREEN_EFFECT_SCRIPTED_CAMERA` bit `$08`. Exact opcode ID, operands, layer data, and visual behavior remain open.

Traced `EVENT_OP_APPLY_AREA_TRANSITION`: one byte selects a 9-byte-stride header list through the 16-bit list offset at `$7E:F006`; its found record supplies transition parameters, destination coordinates, and an optional map override. Mapped the source/reload flags and low-nibble 0/1/7 branch targets, while preserving `$84:8766` and `$83:B82F` child continuations as boundaries. Added a focused report; map record values and the authored handler byte remain unavailable.

## Latest source audit

Traced field actor descriptor lifecycle end-to-end across the reset loader, text commands, scene actor rebuild, and field-save capture. The 64 four-byte bank-$87 entries are staged in `$081E/$085E/$089E/$08DE`; `RevealActor` and `SetObjectLocation` mutate selected WRAM entries, and actor scene rebuild consults map/record IDs for `$10..$4F`. Correction after checking `WRAM_EVENT_FLAGS=$077E`: the field-save capture's `$022C`-byte block runs through `$09A9` and includes all four descriptor arrays; the load helper restores the same span. A separate actor runtime block at `$05D2..$0735` is also copied. The command executor targets are `$A63A` and `$B2B1`, but the corresponding byte IDs in `$80:CA14` were not established. Those command bodies do not themselves write `WRAM_EVENT_FLAGS`; set/clear flag handlers are separate, though their broad capture span also includes the descriptor arrays. Both startup title-load and in-field save-menu load continuations restore these descriptors and proceed through map/actor setup without rerunning `$83:ADCA`; exact authored commands and runtime behavior remain unverified.

Revisited the field actor capacity boundary in `field_session_setup.c`. Confirmed the loader reads 64 four-byte descriptor entries, the ordinary descending installer scans only indices 62 through 0, and a distinct follow-up checks descriptor 63's map byte at `$7E:089D`. If that map matches, the route calls `$8E:BC99` and emits reserved actor `$FD` at the current `$A7` destination; its restore helper uses the other descriptor-63 bytes at `$091D/$08DD/$085D` for actor sprite and tile coordinates. No explicit destination bound appears in either path before actor-slot writes. Updated the roster report and coverage ledger. This proves a source-level capacity gap, not an actual map overflow: authored map payload counts and descriptor populations are missing from the available source snapshot. No ROM or runtime comparison was available.


## Recorded investigations

| Area | Work recorded | Remaining boundary |
| --- | --- | --- |
| Source provenance | Recorded root project and both submodule URLs and pinned revisions; added clean checkout steps in [SOURCE_BASIS.md](SOURCE_BASIS.md). | The source is not original recovered C; no raw ROM file is in the workspace. L2RD metadata embeds an intended ROM hash, but it is not independently verified. |
| Host configuration and reset | Mapped host INI initialization/persistence, console reset snapshot and SRAM preservation, and the launcher Restore Defaults availability gate. Lufia does not assign `default_settings`, so the generic UI action is hidden for this game; per-file defaults are created only when the file is absent. | INI parser malformed/missing-key fallbacks, full runtime variants, and low-level save compatibility remain open. |
| Game saves and persistence | Mapped four 2 KiB SRAM records, read/decrypt, write/encrypt, checksum, validation, clear, battery-file path, and distinction from host savestates. | Full schema and compatibility against real save records are not independently validated. |
| Capsule monsters | Mapped saved fields/strides, table-driven progression, food/form transitions, ability masks, save packing, and the [capsule battle report](research/capsule-monster-battle-link-and-turn.md) for `$0A7F` producer sites, battle pointer, status eligibility, action pointer, and experience routing. Added [capsule turn/action routing](research/capsule-turn-queue-and-action-routing.md): actor marker `$10`, 3-byte priority queue insertion, turn consumption, `$85:CDFA` selection of table entry 4 and its 12-byte record copy, action dispatch table, Capsule handler guard, and `$97:F63B` low-byte message/high-byte effect-ID use. | Full original tables, Capsule-specific action-parameter producer/reachability, decoded action records, target/effect semantics, pointer synchronization, and ROM/runtime confirmation remain open. |
| Ancient Cave | Mapped grid/header construction, random helpers, item filtering, entry/exit carry, and defeat reset. | Full table values, deterministic seed fixtures, and runtime distributions remain open. |
| World map and area resources | Mapped world resource rows and pointer binding, tile/block upload targets, streamed row/column processing, region/entry record consumers, field map resource selection, and transition-record dispatch. Inspected the checked-in L2RD v6 room metadata and added a validating inventory tool. | No full original map/room/event table catalog or raw ROM comparison; the 98 L2RD entries are host widescreen metadata only. See [world-map report](research/world-map-resource-and-room-data-inventory.md). |
| Startup and frame execution | Mapped desktop initialization order, first guest reset-vector entry, NMI/resume boundary, and host frame loop. | Build variants and fresh ROM runtime/cycle checks remain open. |
| Field movement and collision | Mapped fine/tile coordinate arithmetic, occupancy, directional masks, and height probes. | Full flag meanings, all callers, pushes/vehicles, and runtime cases remain open. |
| Graphics | Mapped PPU line history, frame capture, eligibility, ownership, and fallback boundaries. | Original asset completeness and full visual parity remain unverified. |
| Audio | Mapped host/APU boundary and SPC command/data transfer paths. | No complete ROM-backed track/sample inventory or PCM parity evidence. |
| Actors, objects, scripts | Preserved the bounded VM dispatch/object lifecycle investigation; mapped battle actor markers to the four party, one capsule, and six enemy pointer slots. Added the [dialogue text VM report](research/field-dialogue-text-vm-and-cursor.md) for per-map scene-record base selection, facing interaction point-record to event-slot flow, and the field-event scene-control handler/operand to text-pointer bridge, per-tick text dispatch, banked pointers, byte classes, subscript return, choices, dictionary lookup/pre-measurement, glyph upload and pacing. | Full opcode/operand semantics, visible dialogue content, concrete NPC/map script targets, caller coverage, and runtime population remain incomplete. |
| Item use and consumption | Mapped field-menu flag gates, target validation, application-before-consume order, one-unit marker, and reverse-order 96-slot stack search/subtraction. | Relative script pointer construction and shared battle-VM routing are mapped; full opcode-to-table reconciliation, direct-use helper details, retry paths, and runtime fixtures remain open. The opcode ledger records annotated IDs and unannotated routes separately. |
| Item record loader | Mapped item ID lookup, 12-byte name addressing, 54-byte scratch clear, nine direct record bytes, four word-presence masks expanding up to 32 optional words, and concrete consumer offsets. | Full semantic field map, table values, decoder fixtures, and ROM validation remain open. |
| Equipment inventory transfers | Mapped equip, replace, swap, unequip, capacity failure order, discard-lock branch, and recalculation callers from the menu and transfer routines. | Packed inventory ID/quantity fields and the 99-item stack cap are mapped, as is a separate saved 4-bit-per-item counter region (cap 15). The counter is used as mode-3 shop stock and in the nonzero-count shop list; intent of non-sale increment callers, possession-bit conventions, strongest-item score semantics, exact tables, and runtime fixtures remain open. Item class extraction, member-mask gating, candidate row availability, stack-limit checks, empty-slot scan order, and stack subtraction are mapped. |
| Equipment modifiers | Mapped six equipment slot offsets, item record lookup/load path, seven independent 16-bit modifier additions, all-party and active-party refresh order, and comparison preview storage/arithmetic. | Modifier labels and values, full equip mutation callers, and ROM/runtime fixtures remain open. |
| Party/actor capacities | Added the [roster capacity report](research/party-field-actor-and-battle-roster-capacities.md) separating 4 active party IDs, 7 stored records traversed by an equipment rebuild, 4 scene party IDs plus an `$FF` terminator maintained by text add/remove commands, a separate 5-byte follower trail cleared during party actor rebuild, 40 field actor slots, the separate capsule pointer, and 6 enemy pointers. | Story-specific party population and exact party-ID to follower-trail mapping remain open. |
| Party progression | Mapped per-member 24-bit experience thresholds, encoded level checks, six random stat rolls plus one forced-zero slot, seven base-stat accumulators, derived totals/modifier order, cap and override words, and derived-stat refresh. | Exact table bytes, semantic stat labels, all level-cache/caller cases, equipment-modifier producers, and ROM fixture validation remain open. |
| RNG / arithmetic | Mapped the 55-byte table storage, binary/decimal-aware seed fill, in-place lagged-XOR refill, next-index rollover, SNES multiply-high scaling, guarded boot seed, and caller families across field, actors, battle, world map, capsule and Ancient Cave. The current trace confirms save-file transforms reseed and consume the same game RNG; battle drift's 88-bit register is separate. | No exact-ROM sequence fixture, full semantic operand inventory, or original runtime comparison. See [RNG report](research/random-generator-state-and-callsites.md). |
| Spells / skills | Mapped bank-$95 record lookup and 20-byte name copy shape, member eligibility/list insertion, 36 spell slots with `$FF` sentinel, two-group partition by record bit `$40`, field menu affordability/flag/target path, and battle spell action entry. | Raw record values, full semantic field map, complete spell/effect-script catalog, battle semantics, and original-ROM runtime fixtures remain open. See [spell report](research/spell-learning-field-use-and-data-contract.md). |
| Battle script VM | Mapped $85:B452 fetch/table dispatch, 24-bit cursor, relative jump base, native opcode families, LLE handoff, and 4096-dispatch boundary. Added an 80-ID explicit annotation ledger with unannotated handlers and unresolved route counts separated. | Exact ROM table reachability, five unannotated handler IDs, BRK byte mapping, and full opcode semantics remain open. |
| Field event VM | Mapped $80:E5A4 dispatch, banked event-byte and word readers, eight-slot timer scheduling, WAIT/END pointer behavior, slot-variable operands, relative GOTO, and weighted run-budget handoff. | Opcode-to-ROM table bytes, full operand catalog, map/trigger linkage, and independent ROM runtime verification remain open. |
| Field trigger-to-slot flow | Mapped timer/contact/pending-event ordering, Actor 8–39 touch scan, state/flag gates, nonactive-slot selection, and saved pointer/bank/probe coordinates. | Complete map event-list/condition record formats and concrete ROM script IDs remain open. |
| Field event list/condition records | Mapped the source-level byte-key plus 16-bit relative target scan, $FF termination, list pointer base addition, and condition dispatch loop. | Exact US-ROM records, all caller key semantics, and concrete map/NPC script targets remain open. |
| Arek/Daos evidence | Checked readable project references and shrine resource notes: they establish authored shrine maps/assets, not an extra Arek appearance or hidden USA trigger. | Compressed ROM script/text data and concrete shrine event pointers remain uninspected. |
| Map-to-event linkage | Mapped map-ID strides for event-base/parameter/header tables, $FFFF no-event sentinel, relative script base construction, 10-byte header records, and two published attribute bytes. | Raw US-ROM pointer values and concrete header-object/list-key/script-target joins remain open. |
| Map object records | Distinguished 10-byte map-header records, 3-byte pending-position entries, and placement/shape lists; mapped 48 pending slots and the state-probe/runtime-index path. Confirmed map-record byte 8 bit 4 gates one object-actor reaction; separated it from the script object-state bitmap. | Concrete ROM records, full cross-list object ID semantics, and remaining state/property bit meanings remain open. |
| Map-change event reset | Mapped the $83:B581 call in map installation, cleared WRAM ranges, separate event call-record reset, TDC dependency on caller D, text-opcode-$AA write to script-flag bytes D100-D103, four-byte save-state transfer for those flags, and separate SessionSetup initialization of all eight event timers; cross-checked the native instruction sequences against `recomp/program/usa.asm` (which contains no $8F section or `$8F:8000` table entries). | Meaning of the unknown 48-byte block, legal higher flag IDs/aliasing, exact caller D state, and timer/pointer lifecycle on ordinary map changes remain open. |
| Battle flow | Mapped encounter generation/loading, party/enemy/capsule turn queueing, three-byte queue execution, descending 16-bit insertion with stable equal-priority ordering, selected script action-request producers, action-type dispatch, standard attack setup, target-count scaling and per-target work-copy flow, HP/MP/stat/status application, status-tick presentation, source-level outcome checks, enemy EXP/GOLD accumulation, drop-record scan, and result distribution. | Full script opcode/caller coverage, remaining action handlers, target rules, RNG consumption, input tables, and ROM runtime behavior remain open. |

## Validation actually recorded

- This continuation reran `cmake --build build/linux --parallel 2`: exit 0.
- This continuation reran `ctest --test-dir build/linux --output-on-failure`: exit 0, with `No tests were found!!!`.
- No playable ROM or ROM-backed run was performed from this checkout; a workspace search found no `.sfc` or `.smc` file.
- Fresh configure: analyzer completed with 34 roots, 1,543 exact AOT variants, 9 LLE variants; final CMake setup was blocked by unavailable OpenGL development libraries after SDL headless configuration.
- No playable ROM or ROM-backed run was performed from this checkout.

See [COVERAGE.md](COVERAGE.md) for the current system ledger and [PROJECT_STATE.md](PROJECT_STATE.md) for current limitations. The reports are linked in [README.md](README.md).


## Host SRAM migration and shutdown write path

Inspected the Lufia entry call sites and the pinned `snesrecomp` RTL source. Documented the two startup migration calls, generic-file precedence, legacy-copy error handling, short-read behavior, and the difference between `RtlWriteSram` (the desktop shutdown call) and `RtlTryWriteSram` (temp/sync/backup implementation not called by the desktop path). Updated [the save report](research/game-save-sram-and-state-separation.md) and [project state](PROJECT_STATE.md). This was source inspection only; no filesystem fault-injection or runtime save test was performed.


## Save payload pack/unpack structure

Traced the `$85:C954` state-packer and `$85:C669` restore path plus party/capsule helpers in the pinned decompilation. Recorded the `$7E:3BC8` payload start and `$0435` length, the two 5-byte copies, 234-byte field-state copy, 256-byte packed item-count copy, seven `$BE`-stride party input records, party six-bit compression/sentinel behavior, capsule field regions, and 63+28-byte raw tails. Updated the save report, coverage table, and project state. Exact compressed output cursors, several semantic labels, ROM-backed fixtures, and runtime validation remain open; this pass did not run tests or modify game behavior.


## Save payload cursor reconciliation

Counted sequential output writes in the pinned party and capsule serializers. The party routine emits 61 bytes per input record and capsule packing emits 23; combined with the previously mapped prefix and 91 raw-tail bytes, these account for 1,041 bytes of the declared 1,077-byte payload, leaving 36 bytes with no writer identified in the traced helpers. Checked the stat-bit and party-stat child routines for X cursor changes; they do not account for the difference. Updated the save report, coverage, and project state. The remaining span is marked unknown, not padding; no fixture or runtime test was available/performed.

Checked the enclosing `$80:90C9` sequence as well: field-save capture `$8E:BA0D`, state packing `$85:C954`, then SRAM encryption/write `$80:9184`. Field capture reaches `$7E:3BBA`, below payload start `$7E:3BC8`; it does not explain the trailing 36-byte span. Added this scope check to the save report.


## Arek/Daos shrine evidence scope

Rechecked the existing project references and separated five Daos Shrine map resources (`0x126–0x12A`) from the shrine graphics repair resources (`0x10E`, `0x130`, `0x147`, `0x15C`). Confirmed the documented BPS leaves scripts, actor records, palette and code untouched. Also distinguished `$80:92A4` `Lufia2IntroNmi` (logo/title sequence) from the narrative opening. Updated the Arek/Daos report and project state. The original US ROM is not mounted here, so no complete encoded text/event sweep was performed; no claim that Arek's absence from other original-ROM paths is proved.

Followed the length into `$85:DE6C`: the checksum helper loads `$0435`, decrements to `$0434`, and sums indices `$0434..$000`. The 36-byte unresolved tail is therefore definitely included in checksum calculation; this does not establish whether it is reserved or carries prior buffer bytes. Added this proof and caveat to the save report.

Compared the restore path at `$85:C60E`: it validates the same `$0435` checksum span first, then unpacks the same region sequence. Its cursor ends at relative `$410` and leaves `$411..$434` unread after a valid checksum. Updated the report, project state and coverage; the bytes are checksum-covered but semantically untouched by the current pack/restore routines.


## Save-menu preview contract

Traced `$82:F22B` preview construction: four 18-byte records at `$7E:A5F3 + slot*$12`, including validity/read flow, five bytes from `$7E:3BC8..3BCC`, the roster source at `$7E:3BCE..3BD1`, derived level previews, and the three trailing bytes from `$7E:3BF4/$3BF7/$3BF8`. Their source uses are mapped without guessing all gameplay labels. Updated save report, coverage, and project state.


## Save-buffer reuse and trailing-byte provenance

Cross-referenced all source references to the 2 KiB `$7E:3800` buffer. The load decrypt loop populates offsets `$0004..$07FF` (including the tail) and separately copies byte `$00`; clear-slot path zeroes the full 2 KiB buffer, battle command setup writes only `$7E:3800..$7E:38BF`, battle tile copying reads it as source, and menu alternate-graphics selection reads `$7E:3810`. Normal state packing leaves the checksum-covered trailing 36-byte span untouched. Updated the save report, coverage and project state; new-game initialization is still unresolved.

Correction from byte-level review of `$80:914B`: the game read/decrypt routine writes decrypted offsets `$0004..$07FF` and copies byte `$00`, leaving work-buffer offsets `$0001..$0003` untouched. The trailing 36-byte span is inside the decrypted range and is refreshed from SRAM on load. Corrected the report and coverage wording.


## Cold-start save-buffer initialization

Inspected the pinned `snesrecomp` startup: `SnesInit` calls `snes_reset(g_snes, true)`, which zeroes all `0x20000` WRAM bytes. Lufia's boot clear only covers mirror offsets `$0000..$1DFF`; the buffer at `$7E:3800` is outside it. Thus the pinned PC runtime's fresh hard-start buffer begins zero, while continuation loads refresh bytes `$0004..$07FF` from SRAM. Exhaustive unbound game writes between cold start and a new-game save remain unverified. Updated save report, coverage and project state.


## Event-VM dispatch budget and source coverage

Audited the pinned field VM dispatch source read-only. The handler enum has 155 unique opcode IDs in comments (`$00..$BD`); this measures documented enum mappings only, not the original 256-word ROM table. Traced the `$80:E5A4 + opcode*2` lookup, weighted per-tick budget of 4096, limit handoff `$80:CC3F`, and extra 255/63 costs assigned to heavy graphics/object/party/scroll/spawn families. Added these findings and evidence boundaries to the [event VM report](research/field-event-vm-execution-and-pointer-contract.md). No build, test, emulator run, or ROM-byte check was performed.

## Text-Interpreter byte classes and execution order

Continued source audit in `text_engine.c`/`text_script_commands.c`. Documented `$10..$7F` glyph bytes, `$80+` subscript entry, low-byte control dispatch through `$80:CA14 + opcode*2`, bank/pointer and subscript-return handling, countdown/queued glyph upload timing, and choice/variable-branch setup. Added evidence limits to the [dialogue text VM report](research/field-dialogue-text-vm-and-cursor.md). These are pinned-source facts only; no ROM table bytes, text records or concrete NPC dialogue route were verified. No build/test/emulator run was done.

## Field trigger and condition path

Added [field-event-trigger-and-condition-paths.md](research/field-event-trigger-and-condition-paths.md). It maps the source-defined point-record search, selector-to-event-start mapping, separate position-event entry, and condition families for leader position, map cells, and object groups. Concrete map tables, staged record bytes, NPC/script joins, ROM opcode values, and runtime reachability remain open. Source-only inspection; no ROM, build, tests, or emulator run.

## Map-record staging and alias audit

Added [field-map-record-staging-and-wram-aliases.md](research/field-map-record-staging-and-wram-aliases.md). It distinguishes uses of `$7E:F000` by record family and documents the ordinary/Cave map-header source selection, `$83:057D` load call, and later 10-byte header-record traversal. The loader child’s full copy semantics and concrete original data offsets remain open; no ROM/runtime/build/test validation was performed.

## Map-indexed script and object-condition pointers

Cross-referenced `Lufia2FieldInitializeMapEvents` with object-condition consumers. The setup reads a 16-bit value from `$91:B8B5 + mapID*2` into `$7F:D1A0`; the same WRAM address is declared `WRAM_FIELD_OBJECT_CONDITION_LIST_OFFSET` and is consumed by field object-condition and conditional-event paths as a list base in bank `$91`. A separate map script path indexes `$8F:8000` by `mapID*3`, uses `$FFFF` as no-script, and composes a banked pointer using `$8000` and `$8F`. Documented in [map-event-block-and-object-condition-pointer.md](research/map-event-block-and-object-condition-pointer.md). Exact table contents and map-specific targets remain open.

## Scene-record to text pointer join

Traced the source-defined downstream side of field event requests. `Lufia2FieldSelectSceneRecordBase` selects a map-specific Scene base/bank via `$87:8010/$87:8012` using `mapID*8`. The field-event scene-control opcode reads a request byte, stores it at `$7E:120A`, and `Lufia2FieldBeginEventControl` looks up that key in the selected Scene record block. On a match, the relative target is bank-adjusted and installed in `TEXT_SCRIPT_POINTER`. Extended the [dialogue VM report](research/field-dialogue-text-vm-and-cursor.md) and [trigger-path report](research/field-trigger-to-event-slot-path.md). No concrete ROM joins or runtime checks were performed.

## Scene text reference codec

Inspected `text/scene_text_resources.c`. `Lufia2TextExpandSceneString` scans source bytes at `$87:8000 + X` until NUL and writes to destination Y in WRAM bank `$7E`, preserving a NUL at the expanded end. A literal byte is copied directly. Byte `$0A` consumes three following reference bytes: first two form a 16-bit value masked with `$0FFF` for the dictionary byte offset; the high nibble of the third byte plus 2 gives the number of bytes copied. Thus this source routine supports expansion lengths 2–17 and advances X by three reference bytes while Y advances by expanded length. Actual dictionary values and decoded strings are absent here; no claim about particular dialogue content or complete caller reachability.

## Scene-Grafik-Record-Index

Erweitert den Map-Recordbericht: `IndexSceneRecords` wählt bei normalen Maps über `$CFFBA6`/`$CFFC98` eine Scene-Grafikressource, bei Cave-Maps aus WRAM; der Block wird in DB `$A1` gelesen. Ein maskierter Count und 16-Bit-Offsets werden in WRAM-Offset-/Headerlisten indiziert. Dieser Grafikpfad ist getrennt von Dialog-Scene-Records in `$87`, Eventskriptblöcken in `$8F` und Object-Condition-Listen in `$91`. Konkrete Assets und Headersemantik bleiben offen.

## Actor-keyed scene lookup

Cross-referenced `ObjectReactToMapRecord`: after selecting the actor at the probe, the source passes its actor ID to `Lufia2SceneScriptSelectRecord` (`X=6`). A missing scene pointer (`$FFFF`) sets actor flag bit `$04` and primary timer `$09`. This establishes a separate actor-keyed route into the Scene finder alongside the event-control key route (`X=4`). Updated the dialogue VM report with the call distinction and unknowns.

## Scene finder record shape and LoROM wrap

Source review confirmed keyed scene list records use a byte key followed by a 16-bit offset; `$FF` ends the search, and misses return `$FFFF`. The read-word helper is two little-endian operand-byte reads. Operand cursor wrap from `$FFFF` to `$0000` increments the current Scene bank and resets Y to `$8000`. No explicit iteration budget is present in `FindRecord`; ROM lists and their terminators were not inspected.

## Map-session scene and event pointer lifecycle

Extended the [map-change reset report](research/map-change-field-event-reset-scope.md) with two observed session-call sequences. `Lufia2FieldResumeSessionSetup` calls event initialization (`$80:E844`), map-specific scene base selection (`$83:B5AD`), map-header loading (`$83:B5D3`), then actor installation. `LoadSessionMap` has a separate order including transition/actor paths before event and scene initialization. Event initialization rewrites the map script base and condition-list pointer and writes all event call records with TDC fill; the fill value is not assumed to be zero. Scene-base selection overwrites `$7E:099E/$7E:09A0`; it does not itself clear the script-bank or scene cursor fields.

## Scene-bootstrap record and text resets

Cross-referenced `scene_bootstrap.c` with the map-session reset trace. Initial/transition/resume wrappers pass record codes `0/1/2` into a shared X=`2` Scene search. A found pointer is installed at `$7E:09B7`; the path resets selected text fields, calls the text engine, and clears text state/control afterward. Map text uses a separate mapID-indexed pointer/bank pair at scene table offsets `+3/+5` and temporarily overrides/restores `WRAM_SCENE_RECORD_BASE`. Added to both dialogue and reset reports; other Scene WRAM lifetimes remain open.

## Battle turn queue ordering

Traced turn-entry insertion and priority staging. Queue entries are actor + 16-bit priority (3 bytes), sorted descending; insertion advances past equal values, so ties are stable. Enemies and capsule use base+bonus plus a spread factor `$0D`, two random fraction draws and explicit 16-bit correction; selected party turns use base+bonus without the jitter call. The underflow branch loads D into A, so zero-clamp interpretation still depends on caller D. Full queue-capacity edge behavior remains open. See [battle turn report](research/battle-encounters-turn-order-and-outcome.md). No runtime battle/ROM fixture was run.

Queue bound follow-up: fixed battle-party and enemy arrays expose four and six slots, plus one Capsule queue entry. Thus the ordinary one-per-slot collection has at most 11 active entries against 12 turn-queue slots. Actor invalidation changes matches to `$FF` tombstones; removal compacts subsequent 3-byte records and zeroes the last slot. Insertion has no explicit bounds check, so this is not a universal proof against repeated/extra insertions.

## Battle queue consumption and dispatch gate

Connected queue construction to its consumer in `$81:890A`: zero ends the queue and runs post-queue children; `$FF` skips the dead/tombstoned actor slot; other markers load and stage an action, call a follow-up child, then advance by three bytes unless carry exits early. `$81:A867` performs a second no-turn status check for non-`$20` actors and skips before type-table routing when `$2C` is set. Added the details and boundaries to [the battle report](research/battle-encounters-turn-order-and-outcome.md). No build, test, emulator, or ROM comparison was performed in this source-only pass.


## Battle no-turn status mask

Cross-checked the composite no-turn mask against status recovery and action presentation. `$2C` combines bits `$04/$08/$20`; the source separately labels `$04` as downed and processes `$08/$10/$20` in cure rolls. This confirms `$08` and `$20` are status flags handled by recovery, but not their player-facing names. Queue eligibility, dispatcher recheck, and presentation all use the composite mask. Updated the battle report; no tests, build, emulator, or ROM were run for this source-only pass.


## Timed status expiry

Traced the status expiration scan and per-target timer path. The source checks a selected record's timed marker, decrements the record timer at offset +6, and on zero clears actor status bit $80 and displays expiration text; no-turn status bits are not cleared by this routine. The executor calls expiry `$85:9099` then recovery `$85:8F67` after the queue's zero terminator; an early carry exit skips this sequence. Updated [battle report](research/battle-encounters-turn-order-and-outcome.md). No build, test, emulator, or ROM comparison was performed.


## Status scan to roster pointer join

Mapped the two status-scan target mask groups through $81:B2B5: bits 0–4 resolve to party indices 0–3 plus Capsule at index 4; enemy-side bit 7 adds five, yielding enemy indices 5–10. The shared pointer sequence begins at $0A64; Capsule is at $0A6C, immediately after four party pointers, and six enemy pointers occupy $0A6E–$0A78. Added the mapping to the battle report and roster report. No runtime or ROM fixture was used.


## Status icon and roster alignment

Mapped the status UI's five four-byte marker records and five 13-byte sprite-state entries to the first five battle pointers: four party members and Capsule. The updater copies each battler's status and initializes/clears the marker sentinel; animation hides absent/downed/no-display-mask entries and cycles icons through ROM mask/tile tables. Exact table data and rendering parity remain open. See the [battle report](research/battle-encounters-turn-order-and-outcome.md).


## Status-icon table boundary

Checked the referenced USA listing locations: the status mask/tile tables in bank $85 fall in an omitted listing gap, and the period table references in bank $97 have no corresponding org/data segment. The code-only listing generator leaves non-code regions zero. This confirms table values cannot be recovered from that listing image. Updated the battle report and source-basis note; no ROM/runtime test was done.


## Status recovery register dataflow

Mapped the cure sequence ($20,$10,$08), RNG scale bound 7, success comparison 4, per-bit clear and phrase/message routes. The C implementation intentionally leaves later BIT tests operating on child-returned A and does not reload battler status each iteration. This makes the dataflow conditional across RNG/message calls; do not model it as three independent checks of a cached status byte. The USA listing omits the $85:8Fxx routine, so no raw-listing cross-check was possible. No ROM/runtime validation was performed.


## Status marker lifecycle

Connected marker synchronization to the status-message path, the shared frame-input upkeep, and battle-results cleanup. The status-message routine requests 45 frame-input iterations; each upkeep call runs the five-record icon animator before waiting on DP $40. At battle-results entry, the clear routine resets each marker record's first byte and five sprite-state words, but does not zero all four marker-record bytes or battler statuses. Added the path and boundaries to the [battle report](research/battle-encounters-turn-order-and-outcome.md).


## Battle party reorder and marker association

Mapped the battle formation swap: it exchanges party IDs, two-byte battler pointers, and both halves of each complete four-byte status marker record before swapping formation blocks and redrawing. Capsule slot 4 is outside the party swap selection. The source supports marker ownership following the party actor through reorder; no runtime/UI case was run.


## Party command gate versus queued turn gate

Compared the party command-selection/priority filter ($3C), party turn-builder test (bit $10, source-named TURN_SELECTED), queue/action no-turn checks ($2C), and the recovery path's test of bit $10. The evidence supports different phase-specific consumers, but does not support describing $10 as pure queue bookkeeping or naming its player-facing status. Updated the battle report accordingly. No ROM or runtime case was used.


## Host INI fallback behavior

Traced Lufia's local config.ini/platform.ini readers: defaults are generated only for absent files; existing malformed files remain. Local text/bool reads are case-insensitive, strip #/; comments, use the first matching key, and return per-setting fallback values on absence or invalid bool literals. Documented graphics and feature defaults. ParseConfigFile's generic launcher parsing is external to this checkout and remains unresolved. Updated the [host settings report](research/host-settings-console-reset-persistence.md); no parser code or runtime config was changed.


## Generic host INI parser boundary

Read `ParseConfigFile`, `ParseOneConfigFile`, `GetIniSection`, and `ParseBool` in the pinned `snesrecomp` dependency. Confirmed seeded defaults; recognized `[Video]`/`[Emulation]` host sections; `[Lufia2Features]` rejected by the generic parser but subsequently read by Lufia's local parser; sequential assignments and relative `!include` handling; depth cap 10; and exact generic boolean spellings. Updated the host settings report and coverage ledger. Source audit only; no build, test, ROM, or runtime check.


## INI persistence write path

Mapped Lufia's feature-key writes through pinned `recomp-ui` and generic config writes through pinned `snesrecomp`. Both rewrite files directly with `wb`; the Lufia helper returns no status and the runner checks only open failure, not write/close results. First-match duplicate behavior and pass-through of Lufia feature settings are documented. No tests or fault injection run.


## SRAM migration and normal-shutdown write

Traced the generic SRAM migration guard and precedence: only root `saves` migrates `saves/lufia2.srm` to `saves/save.srm`, and any readable destination blocks migration. Japanese save roots are excluded. Mapped the unchecked 4096-byte copy loop and distinguished shutdown's direct `RtlWriteSram` from the checked temp/backup `RtlTryWriteSram` path. Updated the save report and coverage ledger. No fixture or fault injection run.


## Test registration audit

Ran `ctest --test-dir build/decomp-tests -N`: zero tests are registered. Source inspection explains the gap: the decomp library only includes CTest/resource-cli when it is configured top-level, while this host build embeds it; root CMake forces `SNESRECOMP_PLATFORM_BUILD_TESTS=OFF`; optional root battle test source is absent. `BUILD_TESTING=ON` alone therefore does not produce runnable tests in this checkout. Updated the coverage ledger. No tests were run in this pass because none are registered.


## Generated decomp manifest snapshot

Inspected the generated manifest under `build/audit-linux` at source revision `8c0c315d036ce38f48c18c1c766c78c7082e180b`: 2,307 function entries, all marked verified/selected, 0 unmatched bindings, 0 HLE entries. The cache uses reference-only OFF and draft replacements ON, but no emitted record is draft. Added the bounded metric and caveat to SOURCE_BASIS and COVERAGE. It does not establish ROM data coverage or runtime parity; ROM was not present.


## ROM resource decoder audit

Mapped the `$80:8E9D` resource stream behavior from the checked-in decoder: 16-bit output length, interleaved high-token flag consumption, compact/extended back-reference fields, forward overlap copying, consumed-byte reporting, and empty-stream edge behavior. Documented that the 680-entry CLI checks size/title/region but does not hash the ROM; exact asset extraction remains unavailable because the USA ROM is absent from this workspace. Updated the resource inventory report and coverage ledger. No CLI run or ROM data check was performed.


## Resource codec synthetic smoke check

Ran a temporary C harness against `liblufia2_resource_format.a`; literal output, overlapping back-reference output, invalid pre-output reference rejection, and empty-stream result all matched the implementation's documented contracts. Added the standalone reproducible source at `tools/resource_codec_smoke.c` and updated the resource report/coverage. This is not a ROM fixture, not an original behavior test, and is not registered in CTest.

Archive index check: all 81 research reports are named in `README.md`; found one existing standalone tool, `tools/resource_codec_smoke.c`, missing from the index. Added its scope and limits to the README so all 30 tools in this project folder are discoverable there. No source behavior or test result changed.

## Battle sprite/OAM construction

Traced the battle finalization call into `$81:B5C4`, its enabled sprite groups and overlay path, the `$81:B705` five-byte-record to four-byte-OAM packing helper, and actor-record traversal at `$81:8E92/$81:8EEA`. Documented present/visible gating, stride `$2D`, coordinates/size bounds, tile and attribute assembly, packed high-OAM size, and the known `$15AB` kind-zero selector. Kept animation producers, source table contents, asset identity, and final PPU parity open. Added a focused report and README entry; this is source-only with no ROM, build, runtime, or visual test.

Follow-up joined one animation producer to that renderer path: the effect actor slots share the `$7E:54B7` base and `$2D` stride, and a slot's nonnegative motion-target byte selects another slot whose position/velocity words are added into the current slot's X/Y positions. The actor-slot frame pass advances timers and command streams, then the effect frame requests sprite rebuilding. Recorded this narrow path while leaving exact authored stream use and frame cadence open.

Bounded the effect-frame orchestration around that update: initialization clears each actor slot's active byte, and the outer effect loop processes script slots, actor slots, then upload/render changes in that order. The frame counter advances after those steps; active-count zero exits, and a 4096-iteration limit hands back at `$81:8A76`. Added this source order to the sprite report without assigning actual frame timing or data-dependent stream behavior.

Resolved the effect actor motion-target producer: the actor-slot loop starts with countdown 64 and visits slots 0–63, decrementing after each. A moving actor spawn stores `$40 - countdown` as its motion target, i.e. its own current slot index; stationary spawns store `$FF`. Added the spawn parameter and signed axis initialization contract, then corrected the prior “unknown target range” wording. Other indirect writes and actual authored effect streams remain unverified.


## Enemy formation reorder and target identity

Traced `$85:E174`: six-slot column-order detection, sort permutation, record copies (display, auxiliary, battler, action), pointer rebuilding, per-old-slot target-bit mapping, fixed action/scratch target fields, and live turn-queue actor remapping while skipping `$FF` tombstones and stopping at zero. The report calls out unstable equal-column swaps and keeps enemy AI choice semantics unknown. Updated battle report and coverage; no ROM/runtime check.


## Enemy action record producer boundary

Traced the shared action loader: it calls child `$85:CCCE`, then copies a 12-byte record from `$7F:0000+X` to the pointer at DP `$B8`. The enemy reorder keeps six 12-byte action records aligned and remaps targets, but does not expose the action-record producer or AI choice rules. Recorded unknowns without extrapolating from record layout; updated battle report/coverage. No ROM or runtime case was used.


## Action loader clarification

Followed `$85:CCCE` through its implementation and corrected the earlier summary: it clears 132 bytes of action work. `$85:CDFA` then selects a pointer-table entry via A.low's first set bit and the bit-7 offset; the loader copies 12 staging bytes from `$7F:0000+X` to the DP `$B8` record. The staging producer and `$85:9EEC` table values remain unknown. Corrected the battle report and coverage ledger so the clear child is not described as an AI selector.


## Action pointer selector callsites

Mapped the four USA listing `JSR $CDFA` sites: two in party-turn staging and two in turn/action-record copy loops. Followed source selector math (A.low first-set-bit scan, +6 for bit7, `$85:9EEC + 2*index` pointer lookup) and record destinations `$B5`/`$B8`. The pointer table values and enemy action staging producer remain unresolved; did not infer AI rules. Updated battle report and coverage.


## Enemy battler-script dispatch path

Connected the enemy-side branch in `$81:A79A` to `$81:B1C9`: high-bit actor path loads the action record, resolves the battler, and reads its `$4A` word. Nonzero `$4A` is used as a relative offset from the `$96` record found by character ID at `$50`; zero uses `$85:EF20`. `$81:FAC9` then forms the final banked pointer and calls VM `$85:B452`. Updated battle report/coverage. Script bytes, table values, and action-selection semantics remain unverified.


## Battler record pointer resolution

Traced `$81:C5CF` from enemy turn actor markers: low one-hot bits select slot, bit 7 chooses the enemy pointer table; non-enemy bits 0–3 select party pointers and bit 4 selects Capsule from the contiguous `$0A64` WRAM table. Enemy queue creation emits `$80 | (1 << slot)`. This closes the actor-marker-to-live-record link used before per-battler script lookup. Added the chain to the battle report and coverage; raw pointer data/runtime markers remain unverified.


## Enemy record construction linkage

Traced six enemy slots from `$85:9EC8` pointer initialization and `$1345` slot keys through the `$FF` empty-slot branch and `$81:FC0B` record builder. The builder writes the slot key at record offset `$50` and resolves the matching bank-$96 source record through `$96:85C0`, confirming the script path's character key. Offset `$4A` is read as a script-relative offset, but its source field/value is not identified. Updated battle report/coverage.


## `$4A` script-offset producer

Parsed the dynamic field-copy loop in `$81:FC0B`: zero-terminated 3-byte entries carry an 8-bit selector and 16-bit value; selectors >=6 write to destination `$48 + 2*(selector-6)`. Selector 7 therefore supplies the word consumed at `$4A` by `$81:B1C9`. This closes the producer mechanism for the battler script offset but not its data values or per-enemy presence. Updated battle report/coverage.


## Archive source materialization check

Fresh-cloned `Gravarium/Arcanorum-worker` at `9115bd990abed37c8363acce84a2f70f1d00d473` and ran a recursive submodule checkout. The `projects/lufia2/upstream/Lufia2SNESRecomp` link resolved to the exact analyzed root commit `8c0c315d036ce38f48c18c1c766c78c7082e180b`; both pinned dependencies also checked out at their recorded SHAs. Updated [SOURCE_BASIS.md](SOURCE_BASIS.md) with the reproducible evidence. The source remains attributed upstream content referenced by a gitlink; no duplicate source blobs were copied into the archive. No ROM or gameplay test was involved.


## Enemy action staging producer coverage boundary

A targeted search of the pinned battle-source directory confirmed the six 12-byte enemy action rows at `$7F:F5A6..F5ED` are referenced by the enemy formation reorder/remap consumer; the shared action loader separately copies a selected 12-byte record from `$7F:0000+X`. No producer for either staging source was identified in the checked-in battle C sources. Updated the [battle report](research/battle-encounters-turn-order-and-outcome.md) and [coverage ledger](COVERAGE.md) to retain this as an explicit unknown, not an inferred AI rule. No ROM, build, test, or runtime trace was used.


## Native listing cross-check: enemy target bytes

Compared `$85:E174` in the checked-in USA listing against the pinned C routine. The 72-byte six-row table is permuted at a 12-byte stride; the subsequent target remapper examines/remaps only row bytes at offsets `+0` and `+2` (conditional on bit `$80`). Other row bytes are moved unchanged by this pass. Added the byte-level boundary and indirect-pointer caveat to the [battle report](research/battle-encounters-turn-order-and-outcome.md). This remains static source/listing evidence; it does not identify row field meanings, producers, or AI policy.


## Reproduced L2RD v6 metadata inventory

Ran the archived `tools/l2rooms_inventory.py` against the recursively materialized upstream asset from the archive root. It exited 0; it reported 98 unique maps, all paint band 8, codec counts 81 raw and 17 codec-2, 2,706 paint records, 7,650 total payload bytes, and valid CRC32. Asset SHA-256 matched the existing recorded value. The header's ROM SHA-256 remains unchecked (`rom_file_was_checked: false`). Added the exact command and metrics to the [world-map/resource report](research/world-map-resource-and-room-data-inventory.md) and [coverage ledger](COVERAGE.md). This validates the L2RD metadata, not original ROM map contents.


## Vehicle terrain probe and movement integration

Traced `$8E:BBAF` through `$83:FB71` (metatile attribute reader) and `$83:FB12` (cardinal one-tile probe step). The routine requires current and destination metatile attribute byte `$06`, then uses a saved-state branch: hidden-party/sprite state `$7F:D0FE` nonzero queues actor update script `$48`; otherwise saved map/tile coordinates must match before it queues `$49`. Mapped the two player callers at `$83:BD67` (after movement-region check) and `$83:C1FE` (after a blocked-direction probe); accepted transition ends the current movement, rejection falls through to existing blocking/turn logic. Added the source-only path to the [movement report](research/field-movement-and-collision.md) and [coverage ledger](COVERAGE.md). The semantic terrain name, actor-state names, scripts' meaning, and runtime behavior remain unverified; no ROM/test/build was run.


## World-map vehicle and tile-class paths

Audited `world_map_player.c`, `world_frame_callers.c`, and world-scene entry/restore code. Four directional routines adjust one target tile and choose fixed 16-bit headings. `$86:9A71` resolves a tile class through the selected map block/list and masks the class-table byte with `$F0`. The move check applies separate `$7E:09E1` zero/nonzero branches and compares class `$30/$40`; nonzero `$7E:09E0` changes one branch. Activation/restore write the same bytes and reset object/scene state, while `world_scene.c` also names them TARGET_STATE/PENDING. Added a new [world-map movement report](research/world-map-vehicle-movement.md), indexed it from README and coverage. No semantic names were inferred for map classes or vehicle kind; no ROM/runtime check.


## World-map encounter gate and table selection

Traced `$86:9C71` from its tile-center caller in `RunWorldMapFrames`, through `$7E:11E3/$11E4` camera-cell counters, disabled/mode/lock gates, and `$80:8299` chance arithmetic. Mapped the normal region selector formula, five group/weight entries with stride 2, zero-weight path, weighted choice and class-derived encounter kind. The `$7E:09E1` special path has its own lock, 40/100 gate, party-level-derived table index and kind 3. Mapped staging at `$7F:8A0..8A4`, transition call `$81:8821`, and return handling. Added [world-map encounter report](research/world-map-encounter-selection.md) and index links. Table bytes, player-facing kind semantics, and ROM/runtime confirmation remain open.



## World encounter to battle-loader join

Followed world encounter staging through Lufia2BattleLoadEncounter at $81:81E6: $7F:F8A0 is copied into battle background ID, world source $7F:F8A3=1 routes $7F:F8A4 into group generation at $81:839F, and generated slot 0 is loaded. Confirmed this differs from the battle loader's source-$FF special-record path. The six generated group bytes are stored in $7F:F756..$7F:F75B and loaded into enemy group slots $1345..$134A. Updated the [world encounter report](research/world-map-encounter-selection.md), project state, and coverage ledger. This is static source tracing only; no ROM/runtime verification or build was performed.


## Generated battle encounter construction

Traced `$81:839F` and its helpers in `battle_encounter_generation.c`: four group-table words are loaded per selector, candidate group bytes are shuffled and `$FF` entries skipped; selected group/count pairs expand to enemy keys, fill a six-slot output with `$FF` padding, and are shuffled. Further groups are selected under accumulated width limit `$19` using dimensions returned by `$81:FBC6/$81:FB8E`; flag selection calls `$81:FB79` and RNG. Added the bounded control-flow summary and explicit data/runtime limits to the [world encounter report](research/world-map-encounter-selection.md), project state and coverage ledger. No ROM/build/runtime test was used.


## Encounter group dimension lookup chain

Traced the width helper calls to their table readers: `$81:FBC6` maps a group key through `$96:85C0/$96:85CF`; `$81:FB8E` indexes `$97:CA64` using the returned byte minus one and masks the word with `$1F1F`. The loader splits low/high bytes into encounter width `$1339..$133E` and height `$133F..$1344`; group keys occupy `$1345..$134A`. Added the lookup sequence to the [world encounter report](research/world-map-encounter-selection.md), project state and coverage ledger. This establishes the source path, not concrete sprite dimensions; no matching ROM data/runtime test was used.


## Field encounter record load and post-battle persistence

Traced source-zero field-record selection in `$81:81E6`: resource × 10 selects a record at `$7F:F756`; six group keys are consumed followed by one flag/work byte. Traced `$85:EEA1`: it gathers eligible remaining enemy keys, packs per-group flags, pads with `$FF`, and writes seven bytes back at the 10-byte stride index. The writer bypasses source 1 and `$FF`. Field actor contact derives the resource from actor ID minus `$50` and stages a contact mode, whose values remain unresolved. Added the path and limits to the [battle report](research/battle-encounters-turn-order-and-outcome.md), project state and coverage ledger. Static source only; no ROM/runtime check.


## Battle outcome and return-to-field path

Traced `$85:9418` pointer/status scan and result-byte writes, then `$83:83EB` field-return handling. No living enemies writes 0; no living party while enemies remain writes 1; when both sides remain, the function leaves the result byte unchanged. Result 1 routes map IDs `$F0/$F1` through `$84:8B9C` and other maps to `$83:ACEF`; non-1 proceeds through fade, source-gated `$83:B8BF`, and `$80:E722`. Documented the special fade predicates for result/source/resource without assigning encounter names. Added the path to the [battle report](research/battle-encounters-turn-order-and-outcome.md), project state and coverage. Static source only, no ROM/runtime check.


## Battle-exit field contact rescan

Cross-referenced `$83:B8BF` from the post-battle transition against the field-trigger implementation. It is the field actor-contact scan over slots 8–39, using overlap and contact-edge tests; the call occurs before `$80:E722` field continuation and is skipped for source `$FF`. Updated the battle report, project state and coverage ledger with the map-data boundary. No runtime test was used.


## Post-battle event list selector

Traced the `$80:E722` call at `$83:8456`: the caller sets `X=0`, `Y=$000C`; event-list lookup shifts Y right and selects key 6 against the current event base. A found entry initializes a free event slot, script pointer/bank and direct-page context. Added the selector and data limits to the [battle report](research/battle-encounters-turn-order-and-outcome.md), project state and coverage. Cross-linked the existing [event VM report](research/field-event-vm-execution-and-pointer-contract.md). The map-specific script and conditions remain unknown; no ROM/runtime check.


## Map event base used by battle return

Followed `$80:E722`'s current base to map initialization at `$80:E844`. Map ID indexes a three-byte row at `$8F:8000` (offset word and bank byte); `$FFFF` disables the base, otherwise values are rebased by `$8000/$8F`. Initialization clears 13 four-byte event-call records and fetches a distinct map parameter from `$91:B8B5`. Documented that post-battle list entry 6 resolves against that map-specific base in the [battle report](research/battle-encounters-turn-order-and-outcome.md), project state and coverage, with a cross-link to the [map event block report](research/map-id-to-field-event-block.md). Table values and script content remain data gaps.


## Fixed field event-start callsite inventory

Compared fixed-X `$80:E722` callers and decoded each Y/2 selector: map header 15, pending initialization 2, probe dispatcher 1, position-event starter 3, session setup paths 0/16/0, menu reloads 10/17, and battle return 6. Recorded the source callsites and the fact that X selects a base-relative table location while dynamic object/event callers remain separate. Updated the [event VM report](research/field-event-vm-execution-and-pointer-contract.md), project state and coverage. Selector values do not identify script semantics; map-specific event data is still needed.


## Map event base USA-listing cross-check

Checked the `$80:E844` consumer in `recomp/program/usa.asm`: it loads `$8F:8000,X`, compares `$FFFF`, applies the `$8000/$8F` rebase on present entries, and reads the bank byte at `$8F:8002,X`. The listing has no `org $8F` data section, so it supplies no table rows. Added this limited cross-check to the [map event report](research/map-id-to-field-event-block.md), project state and coverage. No ROM table values were claimed.


## L2RD inventory parser tests

Added `tools/test_l2rooms_inventory.py` with synthetic fixtures for valid raw and codec-2 structures, duplicate map IDs, CRC mismatch, and compressed decoded-size range rejection. Fetched the archived parser and current test file and ran them in `/tmp` using `python3 -m unittest discover -s /tmp/l2rd-inventory-tests -p 'test_*.py' -v`: all 5 passed. The test only checks parser structure; no original ROM or real map payload is used. Added the reproducible archive command to README, state, and coverage.


## Special battle loss fade path

Mapped the branch predicate (result 1, source bit 7 set, resource not 11/37) and the `$85:EAEF` sequence: message index `$F22A`, sound-service entries with A=`$D2`, battler loop `$0F..0` through `$81:B444` with palette level `$40` descending by 2, CGRAM buffer staging at `$7F:F1DB`, 45 upkeep frames, and final brightness levels `$0E..0` with four frame calls per level. Added source-level detail and asset/runtime limits to the [battle report](research/battle-encounters-turn-order-and-outcome.md), project state and coverage. No ROM or visual runtime was used.


## Ancient Cave battle defeat map linkage

Cross-checked the battle transition's `$F0/$F1` exception against Cave/session source. `$84:8B9C` is `Lufia2AncientCaveDefeat`; map destination `$F0` invokes floor generator `$83:9E31`, and floor `$63` (99) assigns map ID `$F1`. The defeat handler marks inventory mode `$FF`, runs Cave party reset, increments/clamps a 16-bit defeat count, and stages field/reload flags. Updated the battle and Ancient Cave reports plus project state and coverage. This is static source evidence, with original display/runtime behavior still open.


## Ancient Cave defeat reset and item branch

Followed `$84:8B9C` through `Lufia2AncientCaveResetParty`: mode `$FF` skips the saved initial-item grant, then `$81:ED35` resets default records and `$82:C2FD` conditionally resets Capsule state when `$0A7F == 7`. Followed the separate Cave exit branch: nonzero inventory mode returns the saved pre-Cave item list after backup restoration, while mode 0 collects/returns Cave carry-items. Added the exact conditional paths and no-runtime boundary to the [Ancient Cave report](research/ancient-cave-generator-and-state.md), project state and coverage.


## Enemy action staging whole-checkout search

Searched the entire recovered source tree, metadata, and USA listing for `WRAM_BATTLE_ENEMY_ACTION_RECORDS` and `$7F:F5A6`. The direct C use is the formation reorder in `battle_followup.c`, with matching listing loads/stores; it permutes six 12-byte rows and remaps target bits at offsets +0/+2 per row. No direct producer or additional address reference appeared. Updated the battle report, state and coverage, retaining the caveat that computed-pointer/runtime writes are not excluded.

## Arek exact-name scan across pinned source

Materialized checkout and verified root/submodule pins with a clean worktree. A case-insensitive whole-word search for `Arek`, `Arec`, and `Daos` across readable checkout text returned only `ENHANCEMENTS.md`, `scripts/frue_import.py`, `scripts/european_import.py`, and `patches/SHRINE_GRAPHICS.md`. No matching name appears in the readable decomp source/metadata. Added the precise command scope and result to the [Arek/Daos report](research/arek-daos-evidence-inventory.md). This narrows the source-text finding but cannot inspect ROM-embedded strings, numeric event links, or runtime-only paths; no ROM/runtime check was made.


## Capsule food selection and inventory path

Traced `$82:C683` from selected-record load through its special-form and normal-food branches, cross-checking C with the USA code listing. Confirmed the branch-specific `$82:FAD0` quantity decrement order, table-driven tier selection at `$8E:E466`, amount lookup at `$8E:E48A`, special-form tables `$8E:E49A/$E4A8/$E4B6`, and the `$7E:154F` amount buffer feeding per-Capsule meter bytes at `$7E:11C2+ID`, capped by `$20`. Added the bounded path and clear unknowns to the capsule report and coverage ledger. Table values and complete menu/particle caller order remain unverified; no ROM/runtime check or tests were run.


## Capsule food table layout bounds

Cross-referenced feeding table base constants and index widths. Recorded a 16-byte amount region; seven two-byte positions for each per-Capsule evolution/reversion item map; and seven-byte regions for reversion forms and initial levels, each bounded by the next named table base. Left the food-threshold table count explicitly unresolved: word reads advance by two, but the next named base is at an odd offset and the loop itself has no range check. Updated the capsule report and coverage. These are source-layout deductions only; no ROM bytes or values were read.


## Capsule form-state consumer cross-check

Followed the initial-level and form-type table bases to their setup/refresh consumers. New Capsule creation writes form-state 1 and selects an initial-level byte by Capsule ID; the seven-ID form refresh loop maps each nonzero per-ID form-state through `$8E:E485` into the separate mapped-form array. Recorded that the selected/menu form value is distinct from the per-ID form-state. Updated the capsule report and coverage. Full index domain and mapping values remain table-data unknowns; no ROM/runtime check was made.


## Capsule resume harness preserved and rerun

A pre-existing local synthetic harness in the ignored build directory was copied byte-for-byte into `tools/capsule_resume_test.c` so it is now durable in the archive. `ctest --test-dir build/decomp-tests -N` confirms zero registered tests. Separately configured and freshly built `lufia2_decomp` with tools/CTest disabled, compiled the archived harness source with `-std=c11 -Wall -Wextra -Wpedantic -Werror`, and ran it: **178 checks passed**. Coverage includes seven-ID offset formulas, saved level/24-bit experience/stat load and store, seven-ID/four-form record pointers, level-experience cap, and ability unlock/reject/already-learned states. It uses synthetic memory, not ROM data; no feeding or ROM runtime behavior is tested. Added exact reproducible commands to README and updated coverage/project state.


## Port build cross-check

Reran `cmake --build build/linux --parallel 2` after the standalone decomp build; the full Linux target completed with exit 0. No gameplay or ROM runtime was started.


## Capsule food classifier harness extension

Extended the archived synthetic C harness with ten checks: all seven selected Capsule IDs resolve to the food-meter byte at `$7E:11C2+ID`, item ID `$35` classifies into the special branch, a synthetic per-ID reversion-table match classifies special, and a different item classifies ordinary. Rebuilt/linked against the fresh standalone decomp library with warnings-as-errors and reran: **198 checks passed**. Updated README, capsule report, coverage, and project state. The fixtures are synthetic and establish no original item/table values; the full feeding threshold and animation path remains untested.


## Capsule form mapping synthetic boundary checks

Added seven test cases over Capsule IDs `0..6` with deliberately synthetic form-state values/table bytes. The harness verifies each per-ID state selects the mapped-form byte at the table base and writes to the corresponding per-ID mapped-form field; it also checks the separate selected/menu form value remains unchanged. Recompiled with warnings-as-errors against the fresh decomp library and reran: **213 synthetic checks passed**. Uploaded the exact tested source and updated README, report/coverage and project state. The fixture confirms index/dataflow only; it does not assert which form-state values occur in the original game or validate ROM contents.


## Menu party membership and record refresh

Added a source/listing trace for the four-entry menu party list: add/remove scan and shift behavior, `$85:9EBA` record-pointer rebuild, status-byte clear, and HP/MP recovery copies. The report keeps this four-slot working list distinct from stored roster and field follower capacities. Evidence is the pinned recovered C plus USA listing around `$81:F5ED-$F7BD`; character-table values, caller/story population, status meaning, and runtime behavior remain unresolved. No ROM/save fixture was used. See [the menu party report](research/menu-party-membership-and-record-refresh.md).


## Ancient Cave spell-chest fallback

Followed the `$83:9192` spell-chest path through `$83:C652`: a 0..34 candidate is checked against 36 bytes at offset `$96` in up to four menu-party records; a match falls back to one of nine entries in the common-item table, and a miss writes the candidate with the `$80` chest marker. The helper resolves record pointers via `$85:9EBA` and skips `$FF` party IDs. Player-facing spell names, candidate-table meaning, concrete fallback items, and ROM/runtime confirmation remain open. See [the Ancient Cave report](research/ancient-cave-generator-and-state.md).


## Party spell insertion path distinction

The spell report now separates the text-event grant handler (`$80:A489` → `$82:FD3D`) from the shop storage helper (`$82:E1DE`). The event grant checks member applicability and existing entries before inserting into the first `$FF` of the 36-byte list; the shop helper's own body scans for the first `$FF` and stores the selected spell, while upstream duplicate/eligibility gating remains a caller-data question. Both use the member-record list at `+$96`. No ROM-backed event/shop records were available. See [the spell report](research/spell-learning-field-use-and-data-contract.md).


## Shop member spell eligibility and duplicate state

Traced `$82:E691->$82:E6BE`: the selected spell is checked for each active menu-party member against that member's applicability mask and 36 spell-list bytes at `+$96`. The exact state bytes passed to child `$86:8CF5` are 2 when inapplicable, 3 when already present (stored bytes are masked with `$7F` for comparison), and 0 when applicable but absent from the list. This resolves the shop's per-member presentation/check states; the subsequent purchase/commit caller's full gating and user-facing state names remain open. See [the spell report](research/spell-learning-field-use-and-data-contract.md).


## Spell shop purchase commit order

The `$82:E167` route checks the selected price against 24-bit gold via `$82:9855` without mutation. If the subtraction leaves carry set, it calls `$82:983D` to charge, `$82:9971` to resolve the selected member record, `$82:E1DE` to insert the selected spell at the first `$FF` of the `+$96` list, then `$82:DE75` for post-transaction handling. This confirms price-check/charge/write order. Duplicate and applicability checks exist in per-member preparation, but input/UI enforcement connecting that state to every commit route remains open. See [the spell report](research/spell-learning-field-use-and-data-contract.md).


## Shop spell-state commit gate closed

A whole-source callsite trace closes the normal shop member gate: `$82:E691` preparation assigns state 2 for ineligible, 3 for already present, or 0 for eligible/absent through `$86:8CF5`, which stores the supplied value in the member's animation slot. `$82:E167` reads that slot for the selected member and explicitly continues member selection on 2 or 3 before reaching price check, charge, or spell insertion. Thus neither disabled state can commit through this route. Other entry routes, stale-state behavior, and original runtime confirmation remain open. See [the spell report](research/spell-learning-field-use-and-data-contract.md).


## SPC startup and payload handshake

Expanded the audio report with source-level port constants and order: boot startup source `$90:C000`, `$2140=$AB`/`$2141=$CD` handshake and marker writes, then pair-based payload transfer across `$2140-$2143`. The payload path publishes a 7-bit sequence and waits for its high-bit acknowledgement, advances source by pairs, handles source-bank wrap, and sends `$FF` on the mode port at completion. Reconstruction poll limits are distinguished from the original's waiting behavior; no live SPC or exact-ROM payload was tested. See [the audio report](research/audio-spc-command-and-data-paths.md).


## SPC progress harness and reference-test availability

Searched the full pinned checkout: the `tests/spc_driver` comparative suite named by `SPC_DRIVER.md` is not present, and no SPC-specific CTest is registered. Added `tools/spc_progress_test.c` to the archive and compiled it against the already built decomp static library with strict C warnings; all 12 synthetic checks passed. Coverage is limited to header/payload cursor and remaining-count arithmetic, source/sequence wrap, and pair continuation threshold. It does not execute SPC port traffic, uploaded code, or ROM data. The README contains the exact compile/run command. See the [audio report](research/audio-spc-command-and-data-paths.md).


## Poker hand evaluation pass

Added a source map for the five-word hand preparation, rank-byte sorting, repeated-rank counting, straight/flush detection, class/row score fields, four-seat rank ordering, and the tie-versus-pot-award branch. It preserves raw machine class codes and does not invent all poker labels or imply ROM/runtime parity. The archive README now links the report. Raw card/deck tables, full opponent policy, class-name cross-checks, and deterministic ROM fixtures remain open. See [the poker report](research/poker-hand-evaluation-source-map.md).


## Poker opponent decision and stake paths

Extended the poker report from hand ranking into opponent behavior. Source initializes three profile index/value pairs and the decision helper uses rank order, round count, profile value, current stake, and `Lufia2RandomScale` to select action byte 0/1/2. The caller maps those bytes to fold, accept/call, or raise; raised stake is bounded at 99. The response helper independently decides whether an opponent matches a changed stake or folds. Exact profile meanings, random sequence/odds, and game-facing opponent styles remain unknown. See [the poker report](research/poker-hand-evaluation-source-map.md).


## Card-table rounds and payouts

Added a source map for paired-line marking, multiword stake subtraction, regular match and bonus/jackpot round setup, regular payout presentation, alternate line selection, alternate payout branches, and three-column stop state. The report keeps source values and internal match codes literal, and leaves table contents, probability distribution, board-game rules, and ROM/runtime parity open. Linked the report from the archive README and updated the mini-game coverage row. See [the card-table report](research/card-table-round-and-payout-source-map.md).


## Board-game session and payout

Added a source map for initialization and tilemap loading, round reset, cell/draw-order shuffles, session draw routing, bounded completed-line scans, stake selection, payout calculation, credit steps, and the balance clamp branch. Raw tables, line/group semantics, special-draw roles, replay/exit paths, and ROM/runtime confirmation remain open. Linked the report from README and updated the mini-game coverage row. See [the board-game report](research/board-game-session-and-payout-source-map.md).


## Field condition opcode and result flow

Added a source map for the field condition dispatcher: opcode-byte families and handler routes, condition operand/result storage, keep/goto/invert behavior, leader position, map-cell masks, placed-object scans, same-tile and block comparisons, and the actor-list bit test. The report keeps the condition result byte as a multi-bit source value and leaves map/script contents and ROM/runtime confirmation open. Linked the report in README and the actors/events coverage row. See [the condition report](research/field-condition-opcode-and-result-flow.md).


## Menu grid input and cursor

Added a source map for controller edge generation, the ordered input mask table, cursor actions, row/column movement and wrap paths, edge returns, per-frame polling, wait helpers, and saved cursor restoration. Internal codes remain literal and the report leaves player-facing labels and runtime behavior unresolved. Linked the report in README and expanded the Menus/UI coverage row. See [the menu cursor report](research/menu-grid-input-cursor-and-scroll.md).


## Main-menu selection and dispatch

Added a source map for main-screen initialization, menu input return-code handling, selected-list dispatch, shortcut branches, scene/auxiliary transitions, and the common inline handler-table pointer contract. It records numeric indices, source tables, and addresses without inventing user-facing labels. Linked it from README and expanded the menu coverage row. Handler-table contents, screen text/assets, complete action paths, and ROM/runtime confirmation remain open. See [the main-menu report](research/main-menu-selection-and-dispatch.md).


## Save, load, and erase menu flow

Added a source map connecting the slot-selection UI with the previously documented SRAM record layer. It maps four 18-byte previews, source-field extraction, save selection and header-slot mutation, confirmation/action branches, name-entry handoff, and the full 8 KiB erase branch. The report avoids claiming preview contents are initialized or assigning prompt text. Linked it from README and updated persistence coverage; real-SRAM and host I/O failure checks remain open. See [the save-menu report](research/save-load-erase-menu-flow.md).


## Save slot load path

Extended the save-menu report into the actual load caller and decoder. The slot high-nibble probe now distinguishes the `$F0` empty marker from a valid slot; the valid branch reaches `$80:9099`, which calls the `$80:914B` decoder. The report records seed-byte loading, random-assisted decode of bytes `$0004..$07FF`, header restoration, and the two post-decode child calls without assigning their meaning. It also maps title-menu selection bits to saved cursor state, separate from game load state. Coverage now reflects that slot decode is traced while final handoff, child effects, and runtime fixture checks remain open.


## Post-load state restoration

Traced both direct child calls following save decode. `$8E:B993` restores saved field flags, actor/object state, scene/script bytes, map/layer/background values; `$85:C60E` gates restore on the payload checksum, then unpacks seven party records, capsule state and saved tails before party preparation and record checks. The report preserves unresolved child addresses and explicitly remains static. Coverage now distinguishes mapped direct handlers from open downstream effects and ROM fixture validation.


## Save restore helper follow-through

Mapped additional restore targets to local source routines: default-record initialization, record checksum accumulation, party unpack, capsule unpack, party level/experience consistency flagging, and seven-record base-stat reconstruction. The report retains addresses for helper calls that still lack a complete source map and separates these source facts from runtime behavior. Coverage now lists the resolved helper boundaries.


- Save/load follow-up: resolved the five `$85:C60E` post-unpack calls against the pinned function index. The restore sequence includes party-pointer setup, all-seven-record equipment/derived-stat rebuild, present-capsule form and conditional stat rebuild, then active-party stat totals and record checks. Detailed call ordering and limits are in [the save/load report](research/save-load-erase-menu-flow.md). No ROM was mounted or run.


- Save payload follow-up: pinned the field-state prefix to exact WRAM ranges and its `$1F4`-byte payload extent: five pointer-target bytes, five party-header bytes, `$EA` field-state bytes, and `$100` packed item-count bytes. The exact mapping and semantic limits are in [the save/load report](research/save-load-erase-menu-flow.md). No ROM/runtime comparison was available.


- Whole-submodule search follow-up: searched the pinned decomp source for the save payload base and size identifiers. Direct uses are confined to the pack/restore implementations; this narrows but does not close the 36-byte gap because computed or indirect accesses are not excluded. Recorded the limit in [the save/load report](research/save-load-erase-menu-flow.md).


- Save cursor accounting: derived the exact payload ranges through the sequential pack path. The modeled writers cover offsets `$000..$410`; checksum span continues through `$434`, leaving `$411..$434` (36 bytes) with no identified producer/consumer. The offset table and evidence boundary are in [the save/load report](research/save-load-erase-menu-flow.md).


- Event VM follow-up: resolved source effects for six opcodes that remain numeric labels: `$19/$1E/$2B` branch on current event-slot bits, while `$86/$A2/$B8` set specific field/reload/direct-page bits. Kept their story-facing names, concrete script operands, and ROM-table reachability open. Details: [field-event VM report](research/field-event-vm-execution-and-pointer-contract.md).


- Event VM follow-up: traced three more numeric IDs. `$85` resolves/stores a position, a byte, and a stair-reset value; `$B6/$B7` set/clear the leader state bit and update map occupancy while restoring the event-slot context. This expands source behavior coverage but does not assign authored names or map-script reachability. See [field-event VM report](research/field-event-vm-execution-and-pointer-contract.md).


- Event-slot state follow-up: exhaustive direct-reference search found three slot-bit writers: list-entry allocation (TDC/D-derived byte), condition result storage, and call/fork argument-context setup. Mapped readers include `$19/$1E/$2B`, fork bit-0 gating, store-condition bit-7 gating, and object-result bit 7. END only disarms the timer; it does not clear slot bits. See the [event VM report](research/field-event-vm-execution-and-pointer-contract.md). D-dependent initialization is recorded without assuming all callers set D to zero.


- Event-variable follow-up: corrected the earlier shorthand: `$FB-$FE` are four current-slot local rows, while `$FF` computes an address in the adjacent slot-X array. A loaded `$C0-$DF` byte becomes index `$00-$1F` for variable-array callers. The separate Value operand path maps `$A0-$BF` into `$7F:D114...`, with `$BF` touching the byte just outside the declared 31-byte range. `$A9/$AA` preserve and restore four locals plus both condition bytes; forks share the argument expansion path. Full detail is in the [event VM report](research/field-event-vm-execution-and-pointer-contract.md).


- Event state/reset follow-up: resolved the Value operand `$BF` address boundary with the map-reset loop. `$A0-$BF` addresses `$7F:D114-$D133`, and `$83:B581` explicitly writes 32 bytes there (also covered by its overlapping `$D104-$D133` clear). Slot pointers, slot bits, locals and timers start after `$D133`; the map reset body does not clear them directly. `$80:E844` separately clears 32 four-byte call records; session setup separately resets eight timers. Details are in the [event VM report](research/field-event-vm-execution-and-pointer-contract.md).

## Event timer slot order and delay semantics

Traced `RunEventTimerBody` and `EventTimerSlotDue` in the pinned source. Each tick scans slots 0 through 7. Armed timer bytes decrement first; the slot resumes only if the post-decrement low seven bits are zero (`$81 → $80` resumes, `$80 → $7F` disarms without resuming). A normally returning due script does not end the pass, so multiple slots can resume in one tick. Changes to higher-numbered slots can be observed later in that same pass; already-scanned lower slots are not revisited. A final reverse scan checks for any still-armed slot. Recorded in the [event VM execution report](research/field-event-vm-execution-and-pointer-contract.md) and [coverage index](COVERAGE.md). This is source-level behavior only; frame cadence and ROM-reachable combinations remain open, and no commercial ROM/runtime capture was used.

## Clean source build and event-timer audit continuation

Continued from the pinned source root `8c0c315d036ce38f48c18c1c766c78c7082e180b`. The event timer source trace is now recorded in the event VM report and coverage index. `cmake --build build/linux --parallel 2` completed successfully for the existing Linux build tree. `ctest --test-dir build/linux -N` reports zero registered tests; no timer-specific regression test was run. The local checkout has no ROM file, so these results verify compilation and source structure only, not runtime timing or original-ROM behavior.

## Event timer step harness

Added `tools/event_timer_step_test.c` to the archive and documented its one-command reproduction in the README. Configured and built the pinned decomp library from a fresh `build/lufia2-event-timer-tests` directory, then compiled the harness with `-std=c11 -Wall -Wextra -Wpedantic -Werror` and ran it: all 12 synthetic checks passed. The cases verify decrement-before-due handoff, `$80` disarm, `$82` countdown, ascending pairwise continuation PCs, and reverse scanning for an armed slot. This does not execute event scripts or validate a ROM/frame cadence. CTest remains unregistered in the existing root build.

## Event point-offset opcode pass

Traced `$83/$84` in the pinned event-actor source. Both consume a point selector and an 8-bit offset; `$83` reads the X point table and stages the sum at `$7F:D223`, while `$84` reads Y and stages at `$7F:D263`. The helper subtracts `$E0` from the selector with 8-bit arithmetic; the opcode clears carry before adding the offset, with no bounds check in this handler. Added a synthetic interpreter harness with two passing wrap cases. The source declares 64 point entries, but the contiguous `$E0-$FF` encoding covers indices 0–31; original authored coverage for the remainder is still unknown. No commercial ROM or runtime data was used.

## Event point-variable transfer pass

Traced the `$9D/$9E` path through `EventPointVariableOperands` and `EventOpCopyPointX`. It reads three operand bytes; byte 2 resolves through `EventValue`, then `(value - $E0) + byte3` is calculated as an 8-bit point index. Byte 1 passes through `EventVariable` as a variable-table index, with `$FB-$FE` selecting current-slot locals and `$FF` entering an adjacent slot-based stride position. The copy direction differs by opcode between `$7F:D1A3` and `$7F:D074`. Expanded the synthetic interpreter harness to check both directions with literal/passthrough and global value-table operand cases; all four checks pass. Table bounds and authored event use remain open.

## Event point-box setters

Traced `$55/$69` through `EventOpSetPoint` and `$80:E92A` area resolution. `$55` uses its target byte directly; `$69` resolves it through `EventValue`; both subtract `$E0` and write X, Y, copy-X, and copy-Y arrays. The second operand can select the active-slot box, another point box, a five-byte list record, or the position resolver. The found/missing list path starts from `$7E:F024`; actor-position lookup is a separate three-byte list path from `$7E:F022`. The position resolver supplies X/Y while leaving the scratch tail untouched. Expanded the synthetic harness to six passing checks including these list and slot paths; authored ROM operand use remains open.

Capsule battle eligibility follow-up: added a synthetic 24-bit bus test for the reconstructed turn queue. Zero pointer plus all 224 status-byte values intersecting the shared `$2C` no-turn mask leave the 36-byte queue span unchanged; the strict local C11 run passed 225 checks. This covers the early rejection branches only. No ROM battle data, random eligible-turn path, or runtime action was tested. See [capsule battle report](research/capsule-monster-battle-link-and-turn.md) and [test instructions](README.md).

Capsule action parameter boundary: traced handler input at `$7F:F456`, the shared 12-byte action-record copy path, and the parameter-to-`$97:F63B` lookup (word index doubled; low byte used for message lookup, high byte staged as action-effect ID). Searches found no Capsule-specific writer that establishes reachable original parameter/table values. Party command parameters (staged-action record offset +6) and a separate type-1 zero-parameter follow-up are distinct paths. Table contents and actual Capsule record production remain unresolved; see [capsule battle report](research/capsule-monster-battle-link-and-turn.md).

Capsule effect-ID consumer follow-up: the shared runner maps `$FF` to a 60-frame input/sprite pause in the generic effect path; `$72` takes a distinct result/presentation path with its own message and counter handling. These consumer branches are source-confirmed; Capsule table entries, visual meaning, and original data values remain unknown. See the [capsule battle report](research/capsule-monster-battle-link-and-turn.md).

Capsule action-pointer arithmetic: added a synthetic-bus harness for `Lufia2CapsuleActionRecordPointer`. Six parameter fixtures check doubled 16-bit index wrap, a table fetch crossing from bank `$97` to `$98`, and the 16-bit base-plus-offset result. Strict C11 compile/run passed 6 checks. This verifies helper arithmetic only; fixture words are not original table data and do not establish Capsule action reachability. See [capsule battle report](research/capsule-monster-battle-link-and-turn.md) and [README](README.md).

Battle target preparation edge: added a synthetic empty-mask fixture with the multi-target scale flag set. It returns at `$85:CF67`, stores target count zero, and makes no child call, confirming this path does not divide by zero or apply a target action. One strict C11 check passed. This does not establish that original data reaches the empty-mask case. See [battle target-action report](research/battle-target-action-hp-mp-and-status.md) and [README](README.md).

Battle multi-target scaling: a new synthetic 2-target fixture with action flag `$0100` and factor `$80` passes 10 checks. It exercises the extracted 16×8 multiplier, the parent scaling loops, 32 modeled divider operations, signed truncation, second-range division, and working-record copy; target bias/application children are stubbed. The zero-mask fixture now checks both target-count storage fields. See [battle target-action report](research/battle-target-action-hp-mp-and-status.md) and [README](README.md). Original factor-table data and action outcomes remain unverified.

Battle action-bias producer: traced the script-context and action-flag gates, two actor/target resolver inputs, 8-bit add then six 8-bit shifts, conditional `$60` addition, and store to action-work offset +4 (`DAMAGE_FACTOR`). Five synthetic wrapper checks pass with actor-resolver outputs stubbed; bank-$97 actor-index/enemy-group data and gameplay meaning remain unknown. See [battle target-action report](research/battle-target-action-hp-mp-and-status.md) and [README](README.md).

Actor-bias resolver follow-up: traced the non-enemy `$97:FE26` lookup bit and enemy slot scan, active/status/group-flag gates, mapped table index and XOR-1 output, plus the DP=0 fallback. Four synthetic checks pass with fixture table/group values. The code has no local bound check on the table-derived enemy-group index; authored domain and meanings remain unknown. See [battle target-action report](research/battle-target-action-hp-mp-and-status.md).


HP/MP application clamp follow-up: traced the 16-bit apply order at `$85:D0CD` into the static HP/MP helpers. The `APPLIED_*` words are written from the original nonzero change before current/max bounds are applied; HP clamps positive change at max and negative change at zero, while MP adjusts its working delta at both bounds. Zero changes return before those fields are written. No full parent-action fixture or ROM/runtime test was added because the path also depends on script, random, status, and defeat children. See [battle target-action report](research/battle-target-action-hp-mp-and-status.md).


Battle status-roll step follow-up: traced the add/remove status mask initialization, alternating chance-byte offsets, compare carry insertion, eight rotations, and merge algebra. Added a four-case synthetic test for the exported first-step boundary; strict C11 compile/run passed against the pinned local decomp library. The test does not execute the full loop or verify ROM chance tables/random behavior. See [battle target-action report](research/battle-target-action-hp-mp-and-status.md) and [README](README.md).


Status/RNG threshold link: connected the `$80:8299` limit-100 call to `Lufia2RandomScale`, which returns a value in `0..99`. The action applies an added or removed status when that sample is below its corresponding chance byte (for chance values in `0..100`); exact chance-table data and distribution are still unverified. Replaced the synthetic remove-path edge cases with in-range values and reran all four strict C11 step checks successfully.


Synthetic battle/capsule regression sweep: reran the action-bias (5), actor-bias (4), multi-target scaling (11), empty-target mask (1), capsule action-pointer (6), capsule turn-eligibility (225), status-roll step (4), and action-record pointer (12) harnesses. All **268 synthetic checks** passed. They use fixture buses/tables and do not establish original-ROM or gameplay behavior.


Multi-target status-chance follow-up: extended the existing synthetic two-target fixture with action-record offset +120, a status-chance word, and verified the source word `99` becomes `49` under the two-target divide and that the working-action copy receives `49`. The fixture now passes 11 checks; it still uses synthetic source data and does not establish a ROM chance value or end-to-end status result.


Action-record slot resolver follow-up: mapped `$85:CDFA` from one-hot low-bit marker and optional bit-7 base 6 through doubled slot index to the 16-bit `$85:9EEC` lookup. `Lufia2BattlePublishPartyAction` writes staged actor, target mask, type, and parameter at `$7F:0000+X` offsets 0, 2, 6, and 8. The 12-byte command record to 136-byte DP `$B5` source action join remains open. Added a 12-case synthetic pointer-table harness; strict C11 compile/run passed. Across eight battle/Capsule harnesses, **268 synthetic checks** now pass; no original ROM/runtime behavior is established.


Status-chance provenance boundary: documented the eight alternating chance-word offsets as fields in the copied 136-byte action record, the signed-HP cross-side override of work offsets +110 and +114 (20 vs 100), and multi-target division of the full +92..+134 range. The compact request record does not hold these values; the per-action source pointer setup and other authored producers remain unresolved.


Battle end-of-queue status lifecycle: mapped the exact post-queue call order (`$81:C600` tick, `$85:9099` timed expiry, `$85:8F67` recovery), the five non-enemy/six enemy scan masks, tick bit `$01`, timed flag `$80` and timer offset +6, and the recovery masks `$20/$10/$08` with limit-7/value-4 rolls. Documented the literal HP tick update and its uninitialized incoming DP `$54` scratch dependency, plus the accumulator-flow caveat in recovery. No ROM/runtime validation or new test was performed for this source-only report.


Status tick scratch caller trace: confirmed `BattleRunFrame` calls `$81:890A` at `$81:88C1`, and the executor enters `$81:C600` only at the zero turn-queue record. Neither wrapper initializes DP `$54` before the tick. The tick reads/writes it; the generic scratch alias has other battle-script and UI users, so a single first-tick value is not assigned without closing all predecessor action paths.


## Status-tick scratch-width and producer correction

First corrected the 65816 width: after REP #$20, the tick arithmetic operates on direct-page word $54/$55 through the status-preserving random helper. A follow-up trace of that helper ($85:DCEA) found it explicitly writes its 16-bit input limit to $54/$55 before generating the random fraction. The current actor’s HP-derived ceiling is therefore the source of the scratch input; the tick then overwrites it with the computed nonzero amount. This supersedes the earlier caller-state uncertainty. A further pass mapped the three scaled draws (`$80/$80/$04`) into a 16-bit fraction and the high-word multiply. With `L = ceil(HP/20)` and `F = floor(L*R/65536)`, `F` is in `0..L-1`; the fixed-width combine yields `max(1, F + floor(L/2))`. The ceiling depends on `D=0`, which boot sets and no later game-path TCD/direct-page write was found in the pinned source. These are source-derived bounds, not ROM/runtime results. Updated [battle status lifecycle report](research/battle-status-tick-expiry-and-recovery-cycle.md). No build or test was run.

## Linux build and existing harness pass

Rebuilt the pinned checkout with `cmake --build build/linux --parallel 2`; it completed successfully. `ctest --test-dir build/decomp-tests -N` reports zero registered tests, so ran the existing standalone binaries directly: capsule resume passed 213 checks, event point-variable 4, event set-point 6, and event timer-step 12 (235 synthetic checks total). These validate bounded source helpers with synthetic data, not the original ROM or gameplay. The source worktree remained clean.

## Save-payload suffix call-site follow-up

Repeated the whole-source call-site search for both generic save-copy APIs. The only callers are the two pack/restore field-state and packed-item-count calls, and the two pack/restore record-tail calls for Capsule stats and battle submenu choices. This closes the possibility of an additional API caller filling the 36-byte suffix. It does not exclude arbitrary computed writes or unmodeled paths, so the suffix remains unknown rather than being labeled padding. Updated [save/load report](research/save-load-erase-menu-flow.md). No ROM/runtime check was made.

## Platform smoke-test availability and Mode 7 fixture

The standalone decomp CTest target registers no test because its sole `resource-cli` test is gated on an absent `lib/lufia2-decomp/tests/test_resource_cli.py`. The platform test CMake configuration also cannot generate: five CMake-referenced test sources are absent (`margin_pack_smoke.c`, `presenter_bench.c`, `present_timeline_smoke.c`, `snes_obj_continuity_smoke.c`, and `snes_bg_continuity_smoke.c`). Three present platform smokes were compiled directly against the built libraries: runtime-policy and ROM-verify passed; the unmodified Mode 7 smoke failed nine assertions. Inspection found three fixture issues: two OBJ frames had count 1 with capacity 0, OBJ remained enabled on the subscreen for null-OBJ renders, and native window coordinates were checked on a widened canvas without the intended offset. A temporary copy with those fixture changes passed all cases. Archived the unapplied test-only patch at [Mode 7 smoke fixture patch](patches/snesrecomp-platform-mode7-smoke-fixture.patch). The pinned upstream checkout was not modified; this is not evidence of ROM/gameplay parity.

## Music load and request path

Traced text command `$B887` through `$80:969F` and the separate play wrapper `$80:93FE` into `$80:941A`. The loader accepts A values below 100, stages a song resource from `$7E:2020`, checks header word `$3253` at `+2`, branches on header byte `+1A`, scans the 32-entry sample list, uses lookup addresses `$9A34/$9A59` and a 32-byte cache, sends header/data through `$80:9911` and mode `$12`, then returns for the caller's mode 7 (prepare) or mode 2 (play) request. Authored IDs, lookup values, byte meanings, SPC execution and PCM remain open. See [audio path report](research/audio-spc-command-and-data-paths.md). Source-only pass; no ROM/runtime check was made.

## Arek appearance and hidden-trigger evidence check

Searched the pinned checkout's searchable USA/Japan program listings, text-support data, decomp metadata/source, and project-side asset index for Arek/Arec and related Daos, intro, and deity terms. No positive trace of another Arek scene, secret trigger, dialogue, or named asset was found. The only relevant name hit outside this report is the enhancement/location list's “Arek Daos Shrine”; the intro NMI routine at $80:92A4 covers title/logo state progression and is not the full narrative intro. Encoded text, numeric event IDs, anonymous art, and absent ROM assets remain unexamined, so the result is “no evidence found in this source-only pass,” not proof of absence. See [Arek evidence report](research/arek-appearance-and-hidden-trigger-evidence.md).

## Archive placement

Confirmed the user-requested location is the separate repository folder `Gravarium/Arcanorum-worker/projects/lufia2/`, outside the CMS. The exact upstream clone basis and pinned submodule revisions are recorded in [SOURCE_BASIS.md](SOURCE_BASIS.md), and the upstream root is represented by the pinned Git submodule pointer under `upstream/Lufia2SNESRecomp`; this archive stores reports and provenance rather than copying the upstream source files into the report tree.


## Ancient Cave generator thresholds

Expanded the existing [Ancient Cave report](research/ancient-cave-generator-and-state.md) with the source's ordinary-chest roll intervals, table-entry counts, story/scroll/treasure gates, floor price limit, room rectangle bounds, and floor-99 early exit. A small arithmetic check confirmed the six inclusive 8-bit roll buckets partition all 256 byte values with counts 82/45/30/5/58/36. Source inspection also caught a control-flow detail: the accepted-room counter returns at 8 before the fill call, so no more than seven rectangles reach the room-fill helper. These are pinned-source facts; no exact ROM seed replay, live distribution measurement, or player-visible verification was available.

## Event VM `$BF` alias

Joined the event value resolver to object-probe and field-cell paths. The 31 ordinary global value bytes are `$A0..$BE` at `$7F:D114..$D132`; operand `$BF` indexes the adjacent `$7F:D133` byte. Object VM routes `$86/$87` seed it with probe modes 0/1 before event-at-probe startup, while field opcode `$A7` writes a probed cell value there. Map-event reset clears the 32-byte span including this alias. This is a context-sensitive shared byte; authored script uses and caller-specific meaning remain data-dependent. Updated the event VM report and coverage ledger.
## Event VM follow-up build check

Rebuilt the pinned checkout with `cmake --build build/linux --parallel 2`; it passed. `ctest --test-dir build/linux --output-on-failure -N` reports zero registered tests in this build tree. No source file changed; the new `$BF` alias finding is static source analysis and has not been exercised through a ROM/runtime fixture.
## Event opcode inventory tool

Added `tools/event_opcode_inventory.py` and its [results report](research/event-opcode-byte-label-inventory.md). Against the pinned header, it reports 162 handler constants, 145 constants with opcode-ID comments, 17 without, and 174 distinct byte IDs explicitly named/ranged. `$00/$07/$2C-$2E/$56/$62/$93/$9B/$AC/$AD` share the end handler; `$41-$54` share point arithmetic. No differently named constants share a documented byte ID. A separate source search found every handler constant referenced in field C source. This inventory does not parse the ROM dispatch table or establish runtime reachability; the missing ROM/table data leaves that closure open.
## Battle HP-change arithmetic trace

Traced `$85:D0CD` into the signed HP scaling path and shared 16×8 multiplier. The report records inputs and widths, random variance order, both 24-bit multiply/right-shift stages and high-byte handoffs, the exact variance contribution `floor(b*v/4096)`, 16-bit add wrap, D=0 defense-underflow behavior, and factor-byte reduction. Added it to the README and battle coverage row. This is a source-level operation trace; no original ROM/runtime fixture was present and no combat code was changed.

## 2026-12-29: Battle MP and attribute application

Added [battle-mp-attribute-resource-application.md](research/battle-mp-attribute-resource-application.md), documenting the signed MP-delta path, MP variance and defense arithmetic, seven attribute-field offsets and their integer scaling, and the target resource application order. The report separates directly observed source operations from unresolved field semantics and original values. It used the pinned source checkout only; no ROM or emulator was available for a runtime comparison. The top-level README already links the report.


## 2026-12-29: Field event opcode lookup

Added [field-event-opcode-table-and-dispatch.md](research/field-event-opcode-table-and-dispatch.md). It distinguishes script byte IDs from the 16-bit handler target offsets, records the `$80:E5A4 + 2*A` lookup and the separate public one-op handoff/full-script loop paths, and traces source work-cap accounting. The original table bytes, authored-script reachability, and emulator/runtime behavior were not checked.


## 2026-12-29: Event dispatch width caveat

Compared the event-dispatch C model with the raw textual listing. The listing shows `ASL A; XBA; LDA #$2A00; XBA; TAX; JMP ($E5A4,X)` but omits M-width state, so the C `A*2` model's high-bit behavior is not yet confirmed at original-instruction level. The table data rows also remain unlocated in the code listing. Added this evidence boundary to [the dispatch report](research/field-event-opcode-table-and-dispatch.md); exact ROM/runtime evidence is still absent.


## 2026-12-29: Event dispatch width resolved from listing

Reassembled the pinned code-only USA listing and ran the 65816 CFG walker from `$80:CC35` at metadata entry M1/X0. The sequence decodes as `ASL A; XBA; LDA #$00; ROL A; XBA; TAX`; the ASL carry is transferred into A's high byte before the 16-bit index transfer. This confirms the C `opcode*2` index for all 256 byte values at listing/source level. Exact ROM bytes and the `$E5A4` data table remain unavailable. Corrected the report, project state, and coverage note; see [dispatch report](research/field-event-opcode-table-and-dispatch.md).


## 2026-12-29: Event opcode handler-family inventory

Added [event-opcode-handler-family-routing.md](research/event-opcode-handler-family-routing.md) and [event_opcode_route_inventory.py](tools/event_opcode_route_inventory.py). The tool was run against the pinned checkout and found all 162 enum handler constants represented by the main script, actor/object, condition, compare-table, or cell-condition route. Four constants overlap between outer dispatch and actor/object handling due to work accounting plus semantic dispatch. This does not establish original table contents or actual script reachability.


## 2026-12-29: Event VM shared budget

Added [field-event-vm-shared-budget-and-handoff.md](research/field-event-vm-shared-budget-and-handoff.md). It maps the 4096 weighted limit, its shared `EventRun` lifetime across due slots/fork recursion, the opcode-read-before-check ordering, exact `$80:CC3F` handoff, fixed 63/255 charges, and distinction from `WAIT`. No ROM/runtime timing claim is made.

## 2026-12-29: Pinned decomp library build

Configured the pinned `lib/lufia2-decomp` project into a clean temporary build directory and built target `lufia2_decomp` with two jobs. Configure and build both succeeded; the generated build directory was removed afterward. This is a fresh library build only, not a desktop executable build or ROM/runtime test. The result and limits are recorded in [SOURCE_BASIS.md](SOURCE_BASIS.md).

## 2026-12-29: Object-bit pool boundary harness

Added [object-bit pool boundary](research/object-bit-pool-boundary.md) and a synthetic harness that calls the real pinned Set/Test/Clear/reset helpers. A fresh static-library build succeeded and all five checks passed: ID 71 reaches the final saved byte, round-trips its bit, leaves neighboring sentinels unchanged, ID 72 reaches the following byte outside the saved span, and reset writes offsets 0–7 from D low while preserving offset 8. This is not authored-data or ROM/runtime evidence.

## 2026-12-29: Host configure dependency boundary

Retried the full root configure with SDL console mode. SDL selected dummy/offscreen video, avoiding X11/Wayland development headers, and the native analyzer completed 34 roots with 1,543 exact AOT variants and 9 LLE variants. A temporary root-CMake diagnostic adapter let the platform omit OpenGL, but the pinned launcher UI still stopped at unconditional `recomp_resolve_gl()` / `find_package(OpenGL REQUIRED)`. No OpenGL development package is installed and the guest has no `sudo` executable. No desktop executable was produced. The temporary upstream edit and build directory were removed; detailed evidence is in [SOURCE_BASIS.md](SOURCE_BASIS.md).

## 2026-12-29: Save-menu outer return boundary

Mapped the title mode-$00 and field state-$05 wrappers above the shared save-menu dispatch. Their normal return paths run `SelectionCallerFinish` and return to their respective parents; neither wrapper directly invokes default-record initialization, save writing, or field-session setup. The full children inside `$82:E8B2` remain open, so the first new-game scene handoff is not claimed. Details are in [save/load/erase flow](research/save-load-erase-menu-flow.md).

## Battle opcode table and handler join

Added [battle-opcode-table-listing-and-handler-join.md](research/battle-opcode-table-listing-and-handler-join.md), its reproducible [inventory tool](tools/battle_opcode_table_inventory.py), and four focused [inventory tests](tools/test_battle_opcode_table_inventory.py). It extracts 93 words from the checked-in USA listing at `$85:B483`, maps them to 85 unique named handler addresses and identifies all eight missing-handler routes as BRK targets. The five handler constants without inline opcode IDs are now table-confirmed as `$1E`, `$2C`, `$2D`, `$3D`, and `$47`. Every non-BRK table target has a corresponding C switch case in the current pinned source; helper-level fallbacks and exact-ROM identity remain separate open questions. The table was not compared to the absent mounted ROM, and no game build/runtime run was done. The focused unittest discovery command passed all four tests; the JSON output summary and `git diff --check` also passed.

Follow-up added [battle-script-internal-handoff-boundaries.md](research/battle-script-internal-handoff-boundaries.md). It maps the explicit case-level resume/handoff and child-unwind paths for selection, grouped stats, party-byte operations, clear helpers, action dispatch, summon, message/effect, frame-repeat, wait-counter, and the 4096-dispatch/default boundary. The selector path also records supported internal choices, bounded random retry exits, and its unsupported-choice resume calculation. This is pinned source/listing evidence; authored reachability and original-ROM differential checks remain open.

Added [battle-script-cursor-and-value-encoding.md](research/battle-script-cursor-and-value-encoding.md) to record the common `$85:B452` fetch contract: 24-bit cursor representation, opcode advance, byte/word read order, 16-bit cursor increment behavior, and the bit-15 literal/variable plus bit-7 local/global selector encoding. The note includes concrete jump, binary-math, and unary examples, while leaving per-handler lengths and bank-boundary parity explicitly open. No ROM-backed or runtime claim was added.

Operand tracing corrected one detail in that cursor note: unary handlers use one in-place variable selector, and the binary compare/math helper also reads its left operand from the selector it later writes. Added [battle-script-control-and-math-operands.md](research/battle-script-control-and-math-operands.md) with fixed byte counts for jump/conditional flow, set/arithmetic/bitwise/unary, movement setup, and selected record writes. Conditional comparison paths consume the same two-byte branch-or-skip field on both outcomes. This remains source/listing-derived; encounter script samples and exact-ROM checks are still open.

Added [battle-script-variable-group-operands.md](research/battle-script-variable-group-operands.md) for multiply/divide/random-scale, group-stat, party-byte, capsule ability, and related state-setting instructions. It records fixed byte counts, the conditional branch-or-skip consumption, operand reads before a zero-group handoff, and the current unknown name of the party-byte backing storage. No authored script reachability or exact-ROM claim is made.

Source details retained in that map include signed and unsigned divide taking the low byte of their encoded value as the divisor, `$36` conditionally writing a scratch word rather than a single byte to `$0A62`, and the capsule-ability mask loop's decrement-to-zero behavior. These are source facts; content values and live ROM behavior remain unverified.

Added [battle-script-action-call-wait-operands.md](research/battle-script-action-call-wait-operands.md) for action setup, summon/spell/message/effect, `CALL`/`RETURN`, wait, repeat, popup, result-flag, and fade operations. It records that `CALL` saves the cursor after its two-byte index, `WAIT_COUNTER` has no script operand, and `REPEAT_FRAMES` executes at least once (zero underflows through 256 passes). Those repeat semantics are source-derived; authored use and ROM confirmation remain unknown.

Added [battle-script-selection-record-operands.md](research/battle-script-selection-record-operands.md) for `$32` selection and `$24–$27` record writes. It separates the one-byte selection-table selector from the internal choice word and maps the record offset table/index operands, fixed cursor lengths, and the clear-then-write behavior of `$25`. Selector and offset table values remain unverified ROM data.

Added [battle-script-movement-and-scaling-opcodes.md](research/battle-script-movement-and-scaling-opcodes.md) for `$22`, `$37`, `$3C`, and `$57`. It records the `$22` operand sequence and action-record writes, zero-operand state updates for `$37/$3C`, and the fixed three-byte `$57` layout across match/fallback paths. The scaling helper's signed field handling, 24-bit multiply/shift, and saturation are source traces; field names, units, authored values, and animation parity remain open.

Added [battle-script-mask-result-reset-opcodes.md](research/battle-script-mask-result-reset-opcodes.md) for no-operand masks, result flags, clear helpers, and small state-reset handlers. It records exact byte formulas and storage targets for `$4D/$50/$51/$52/$5B/$5C`, and separates those from helper-backed clear operations and the `$4F` VM termination. Player-facing meanings and authored reachability remain open.

Consolidated the distributed operand findings into [battle-script-complete-operand-width-matrix.md](research/battle-script-complete-operand-width-matrix.md). Its non-overlapping ID ranges account for all 93 table IDs `$00–$5C`: 85 native source-model operand lengths and eight BRK routes with no native operand contract. Conditional branch/skip consumption and pre-handoff operand reads are summarized separately. This establishes source-level width coverage only; it is not raw-ROM content validation or runtime parity evidence.

Added [capsule-ability-battle-script-bridge.md](research/capsule-ability-battle-script-bridge.md) to connect the battle `$3F/$40` opcodes to Capsule ability learning. It confirms both paths use the same per-ID learned-flags word at `$11CA + 2*ID`, with three learned bits selected per positive form, while keeping ROM availability masks and record skill slots separate. It also documents an unchecked zero-form decrement loop and the unresolved join between menu-selected ID/form and active battle Capsule pointer `$0A6C`.

## Empty-slot and new-game handoff boundary

Extended [save/load/erase flow](research/save-load-erase-menu-flow.md) with the concrete `$82:EA3B` branch from empty versus populated slot, the empty-slot name-entry setup, and the name-entry confirmation return at `$82:EC53`. Searched all source callers of `$81:EC56` (`Lufia2InitializeDefaultRecords`): the mapped direct calls are in saved-state restoration, not the empty-slot action function. The new-game handoff after name entry therefore remains open; this avoids conflating default-state preparation during load validation with new-game initialization. Evidence is source/listing level from the pinned clone only, without exact-ROM or runtime validation.

Followed the field save-menu wrapper one level upward: `$83:8386` writes title-state byte `$05` to DP `$30` and dispatches through `$82:E746`, which reads an inline target table. The output target depends on table data and current DP state, so this adds a confirmed boundary but does not close the post-name-entry/new-game path. Added the call chain and remaining dependency to the save-flow report.

Resolved the `$05` title-state table entry from the checked-in USA listing. `$82:E746`'s inline dispatcher indexes the table at `$82:E74B`; state 5 uses offset 11 and reads `$82:E755 = $E861`. The verified function index maps `$82:E861` to `Lufia2MenuOpenAlternateSaveSelection`, whose source prepares and runs the alternate save-selection loop. Added the reproduction command and retained the still-open post-name-entry state as a distinct gap.

Followed the alternate field-save path one more dispatch layer. `$82:E8B2` reloads DP `$30` after `$82:F660` and dispatches via `$82:E8CB`; the USA listing's state-5 entry at `$82:E8D8` is `$EAF4`, mapped as `Lufia2SaveRunSelection`. The report marks this edge conditional because `$82:F660` remains an opaque child and its possible DP `$30` side effects are not established. This path remains distinct from `$82:EA3B`'s empty-slot name-entry branch.

Mapped the empty-slot name editor's direct state effects. The `$82:EA84–EA94` branch selects a party record through `$82:9971` and tail-jumps to `$82:EBF2`; `$82:F523` writes selected glyph bytes through the DP `$2A` record pointer with a five-character limit, and `$82:F585` removes/clears the last byte. `$82:EC53` is the native `RTS` back to the `$82:EA35` caller, whose dispatcher branches on carry. The editor does not itself call the save writer or default-record initializer. The external post-return action remains open; this is not evidence for a new-game route.

Mapped the mode-$00 parent chain around empty-slot name entry. The `$82:E8CB` listing table maps mode 0 to `$82:E941` (`Lufia2SaveOpenMenu`); that routine calls `$82:E9D5`, which calls `$82:EA3B`. On name-editor `RTS` at `$82:EC53`, `$82:E9D5` checks carry and either returns to `$82:E95C` or resumes its input loop. Kept the mode-$05 path to `$82:EAF4` separate and retained uncertainty about `$82:F660` mode side effects and the confirmation child’s carry meaning.

Corrected the mode-$00 parent map after resolving its empty-slot sentinel branch. `$82:E9D5` skips `$82:EA3B` when `$7E:09C2 == 6`; `Lufia2TitleLoadSaveSelectionBits` sets that sentinel for an empty selected slot. On confirmation, E9D5 itself tail-jumps to `$82:EBF2`, so `$82:EC53` RTS returns to `$82:E95C` (the E941 caller), not `$82:EA38`. The `$82:EA3B` path remains a separate route when the sentinel is not 6. Updated the report and coverage row to keep these distinct.

Refined the state-$00 empty-slot route: title-selection setup sets `$7E:09C2` to 6 for an empty chosen slot; in that state `$82:E9D5` skips `$82:EA3B` and tail-jumps into name entry, whose RTS goes to `$82:E95C`. If the sentinel differs, E9D5 instead calls EA3B, which has its own slot probe/name-entry tail path and returns to `$82:EA38`. The report now records these as distinct native stack return edges rather than one generic E9D5→EA3B chain. No new-game or first-scene claim is made.

Mapped the boot-time title-state gate: boot checks DP `$46 == $3000`; on equality it sets DP `$30` to 6 and dispatches `$82:E746`. USA listing table entry 6 resolves `$82:E757 = $E87B` (`Lufia2MenuOpenClearedSaveSelection`). That caller enters `$82:E8B2`; if its mode remains 6 after `$82:F660`, the `$82:E8CB` mode table entry at `$82:E8DA = $EE28` leads to `$82:EE28` (`Lufia2SaveRunEraseSelection`). Documented as a conditional save/erase menu route, not normal boot/new-game behavior; input label and child effects remain open.

Traced normal field-session setup after boot. `$80:8281` hands to `$83:ACB7`; the session routine resets scene state and branches on DP `$47` bit 7. Clear initializes destination map `$02`; set enters title/save selection with DP `$30=0`, which table-dispatches through `$82:E75D` and conditionally `$82:E941`. The session then branches on `$7E:0B51` bit 7: set resumes saved field state; clear selects destination map `$03` or `$68` from bit 2 and runs `PrepareSessionMap` to `$83:8000`. Connected empty-slot name entry's list-index write and valid-load bit set to this fork. Raw values are recorded without assigning meanings to DP `$47` or `$0B51` bits; exact ROM/runtime scene validation remains unavailable.

Extended startup tracing through `PrepareSessionMap`: it selects world-map entry below map ID 2 or map load at/above 2 when reload bit 4 is clear, then resolves position and conditionally installs matching-map actors. `InstallSessionPosition` writes resolved tile X/Y to `$05BD/$05BE` and DP `$9F/$A1`; destination X is not equated with final tile coordinates because `$80:C05C` and reload state participate. `StartSessionMap` transfers tile/facing state, runs map/actor/window/NMI setup, and returns to `$83:8000` field loop on its ordinary and several branch exits. Added these boundaries and limits to the startup report.

Corrected and deepened the initial-position mapping: `$80:C05C` is `Lufia2SceneReadActorCell`, which selects a scene record through `$80:BFAA` and copies record offsets `+1/+2` to pending X/Y (or zeros them on failed lookup). The map-2 setup's destination X `$06` is passed as this record selector under reload flag `$01`; it is not established as a final tile coordinate. Updated the startup report and coverage ledger; record bytes are unavailable, so no coordinates were invented.

Followed the initial map-2 position selector into `$80:BFAA`: `$80:C05C` passes key `$06`, stride `$03`, and X `$0E`; `$80:BFAA` reads the list offset from `$7E:F00E`, then scans key/X/Y triples from `$7E:F000 + offset` until match or `$FF`. A hit provides X/Y from record offsets +1/+2; a miss zeros pending coordinates. The map-specific offset value, key-6 presence and payload bytes remain unknown, so no tile coordinate is stated.

Resolved the map-header producer boundary for the initial-position list. `Lufia2FieldLoadMapHeader` chooses an ordinary map header through `$CF:FCBC/$CF:FCBE` (map ID times three), or a staged cave header, then copies from X to Y=`$F000` through `$83:057D`, bound to `Lufia2RamBlockMove`; the first word supplies a copy count of A+1 bytes. Corrected the selector detail: `$80:C05C` sets X=`$0E`, so `$80:BFAA` reads its list offset at `$7E:F00E` before scanning key/X/Y triples from `$7E:F000 + offset`. The map-2 pointer/bank, offset value and header bytes are unavailable, so key-6 presence and position payload remain unknown. Kept the separate field-graphics metadata indexes out of this path; source-only inspection, no ROM/runtime validation.

Cross-checked fixed `$80:BFAA` callers to separate selected header offset slots from record formats. Added source-backed examples for `$0E/3` actor-cell, `$10/8` actor-attributes, `$14/5` actor-pair, `$22/3` event actor, `$06/9` event area, `$16/10` object, `$26/4` action, `$02/15` control, and `$04/10` region records. These are selected caller contracts, not an exhaustive map-header schema; concrete slot values and authored data remain unavailable.

Traced pending-object initialization from the mapheader workspace: `$7E:F028` supplies its direct start offset, followed by 3-byte index/X/Y records terminated by `$FF`. The routine fills pending coordinate arrays, sets flag `$80`, and calls `$83:FB51` with source X/Y in DP `$8F/$91`; returned X is stored in the pending-object record field. Concrete map record values and the exact gameplay meaning of that probe result remain open.

Resolved the `$83:FB51` child boundary: `Lufia2FieldProbeObjectState` reads a metatile attribute at the staged coordinate, checks `$F0` bits, and conditionally loads the map-record state byte; otherwise A becomes zero. The pending initializer stores X after the child, not this A value. Kept X's gameplay label unresolved pending the caller and data join.

Refined the pending probe's X behavior: when `$F0` bits are set, `Lufia2FieldProbeObjectState` copies the attribute value to X and reads state at `WRAM_FIELD_MAP_RECORD_BYTE7 - $10 + X`; when the gate is clear, A is zero and X remains the value returned by the cell-value helper. The pending initializer stores X in either case. Which branch authored pending placements take remains a data/runtime question.

Joined the pending key to downstream consumers. Header record byte 0 indexes the published byte-7/byte-8 arrays. The object VM reads those arrays at base-minus-`$10` plus key and subtracts `$10` before re-finding a 10-byte header record; the pending-event path also subtracts `$10` before `Lufia2EventMapObject`. This confirms `pending key = header record index + $10` on the attribute-gated branch, while map-specific values and actual branch reachability remain open.

Mapped `ObjectChooseInteractionRecord` after the biased key lookup. Recorded the exact state/property branch masks (`$10`, `$08`, `$02`), the fallback finish/jump branches, and the `$16`/stride-10 header relookup with record byte `+5 >= 2` selecting the pending-object push path. These remain raw source conditions; no gameplay names were inferred.

Followed the selected push path into the pending-object finder and `$83:DD` handler. The finder compares pending X/Y against the current probe and returns a slot; the push handler derives the header index as `key-$10`, checks secondary probe, attribute bit `$80`, cell values `$01/$09`, and tile-height equality, then only claims and updates the actor when the raw `allowed` flag is true. The handler returns normally on a rejected move, and the calling Object-VM path proceeds to follower-offset handling and interaction finish without inspecting a separate result. The exact gameplay meaning and authored-map reachability are unknown.

Extended the same source trace through object-record application: header byte `+6` gates actor spawn, byte `+9` gates the placed-object update, and byte `+7 OR +8 == 0` invalidates an existing pending X/Y slot and clears its flags. The subsequent update copies/renders object tiles, adjusts height, refreshes attributes, and clears occupancy attribute bit `$08`. Record identities and map-specific consequences remain unknown without ROM-backed data.

Closed the source-side pending-list offset contract: `$7E:F028` is loaded into 16-bit X and used against the `$7E:F000` base; records are 3-byte `slot/X/Y` entries with `$FF` terminator. `Lufia2FieldInstallMap` calls the initializer at `$83:B575`. The selected map-header source and copy helper are the candidate producer, but exact map values, copy length and buffer lifetime through initialization remain open; the coverage/open-question text was narrowed accordingly.

Enumerated additional byte-7/byte-8 consumers. State mask `$02` gates point-record lookup in one branch and action-2 record application in another; `$20` gates action-1 application; `$08/$10` feed interaction selection. Properties mask `$04` gates leader reaction and movement height comparison; `$02` selects the movement event path or, in interaction selection, a jump/push branch. No complete gameplay labels or exhaustive runtime set are inferred.

Added the field-event consumer of byte-7 bit `$01`: IF/UNLESS cell-type opcodes test this bit after the `$F0` attribute-key gate, with gate-clear returning zero. This confirms another raw predicate caller while leaving the underlying map meaning unresolved.

Checked direct WRAM literals against the byte-7/byte-8 array extents and found a cross-system alias: world-scene window streams begin at `$7F:D400`, inside the byte-8 array, and the scene reset writes that exact address. Recorded the byte overlap and its unresolved temporal lifetime; did not label it a bug without a concurrent-use path.

Traced `Lufia2EventMapObject` to the same offset-$16/stride-10 maprecord search. It copies bytes `+1`, `+2..+3`, and `+4..+5` into flags, 16-bit source-X, and 16-bit width fields. Joined the Object-VM byte-`+5 >= 2` branch to the high byte of that width field (`>= $0200` unsigned); kept units and game meaning unknown.

Followed the loaded fields into event-region routines. Source-X/Y feed tile copying; Width and object-height form pending-region right/bottom bounds in 8-bit arithmetic; active pending entries passing the unsigned half-open byte comparisons get flag bit `$01`. No wraparound interval special case appears in the scanned loop. Record flag `$02` gates region mark/remove/restore, while mask `$22` gates attribute refresh. Save/restore code confirms these fields are mutable working state. Concrete map geometry and semantic flag labels remain unresolved.

Checked write-side separation: the inspected maprecord byte-7/byte-8 arrays are explicitly stored only by map-header publication. Event bit test/set/clear opcodes instead mutate the distinct nine-byte saved `WRAM_FIELD_OBJECT_STATE_BITS` pool. Its helper maps `id >> 3` without a bound check (IDs 0–71 fit the saved span). The reset helper's loop writes pool bytes 0–7 from the direct-page low byte and leaves byte 8 untouched. Recorded this as source behavior, not a bug; byte-8 initialization and authored bit-ID range remain unresolved.

Follow-up mapped the reset helper's call contexts: `$83:8546` in field map transition and conditional `$83:B2A5` in session map loading (only with reload flag bit `$20` clear). Verified the width-sensitive loop writes pool offsets 0–7 from D low and not offset 8, while the save/restore descriptor copies nine bytes. The final pool byte survives these resets, but its intentional lifetime and startup initialization remain unresolved.

Joined pool offset 8 to `$7F:D09D`: `player_controller.c` and `field_player_actions.c` write it as the player's direction, and `field_item_regions.c` reads it under the `OBJECT_FACING` name. IDs `$40..$47` would address bits in that same byte. Recorded the physical alias and callers without asserting authored use or a gameplay defect.

Traced the EventBitOperand encoding and text-party `TEST_OBJECT_BIT`: event literals `$00..$BF` pass through, `$C0..$FA` map to `$00..$3A`, `$FB..$FF` select a variable, and text supplies a direct next-byte operand. Since the bit helper has no bound guard and the save block is nine bytes, IDs above `$47` are a possible out-of-pool access by source contract; actual authored reachability is unknown without ROM/text payload data.

Followed the `$FB..$FF` variable branch: it loads a byte, maps `$C0..$DF` to `$00..$1F`, and preserves `$E0..$FF`; static output can still reach `$FF`. Updated the range note and kept actual variable contents/reachability unknown.


Mapped the shared `$82:F660` helper used by title and field save-selection dispatch. It snapshots 4,312 bytes from `$7E:0100` to `$7E:93C0` and 347 bytes from `$7F:F080` to `$7E:A498`; `$82:F682` restores both spans. The destinations are disjoint from dispatch mode `$7E:1558` and the adjacent save-menu preview at `$7E:A5F3`, so this helper cannot change the mode that the caller reloads. Updated the save/load menu flow, project state, and coverage notes. This closes only the F660 uncertainty; later menu children and first gameplay-scene handoff remain open. No ROM runtime comparison in this pass.

Mapped the remaining post-handler children in `$82:E8B2`: `$82:838F` clears two 0x800-byte tile layers and requests redraw; `$82:93C2` saves/restores A and status around the NMI frame-counter poll; `$86:8DBB` clears HDMA and menu request bytes. Documented that these execute after the selected mode handler returns, so this is teardown rather than evidence for the initial new-game scene handoff.

Joined the outer title state `$00` to the empty-slot route. The `$82:E746` listing table maps 0 to `$82:E75D`; that caller loads slot state, enters mode 0 through `$82:E8B2`, dispatches to `$82:E941`, and routes empty-slot confirmation through `$82:E9D5` to the name editor. The `$82:EC53` return unwinds through `$82:E95C`, `$82:E8B2` cleanup, and `$82:E75D` to `$82:E77B`. This still ends at the title-state caller boundary; no first gameplay-scene handoff is established.

Confirmed the outer title entry in the checked-in USA listing: it clears DP `$30` and `$31`, then calls `$82:E746`; state `$00` therefore selects `$82:E75D` from the mapped inline table. The code after that call remains outside this specific new-game continuation map.

Traced the title empty-slot return into `Lufia2FieldBeginSessionSetup` at `$83:ACB7`. Bit `$80` of `$7E:0B51` selects resume versus destination; all four save-slot index values `$00..$03` clear it. Destination mask `$02` is clear only for indices `$00/$01`, selecting map ID 3, parameter 2, position 3; indices `$02/$03` select map `$68` with the same parameter and position. `PrepareSessionMap` reaches `Lufia2FieldRunLoop` at `$83:8000`. Map names, the reason for the split, direct default-record initializer reachability, and ROM/runtime parity remained unresolved. The original note incorrectly said all four indices selected map 3; corrected in the later session-destination follow-up.

Updated the startup/session report with the map-3 position lookup: destination X `$03` is a scene-record selector passed to `$80:C05C` on the reload-bit-0 path, not a confirmed tile coordinate. The map-3 header/record bytes are absent, so the first tile remains unknown even though the path reaches `$83:8000`.

Corrected the earlier default-record reachability gap. `$83:ACB7` unconditionally calls `$83:ADCA` before its title/session branch; `$83:ADCA` calls `$81:EC35`, whose child sequence invokes `$81:EC56`. The default initializer therefore runs before title/save selection and the empty-slot name editor. Documented its default party/inventory and seven-record unpack stages, and kept later session mutations and runtime data verification open.

Checked the initializer data boundary: `$85:B2A1` is not included in the USA code listing, whose first bank-$85 origin is `$85:B452`; unlisted payload bytes are zero-filled by the listing assembler. A workspace-wide ROM-file search found no mounted `.sfc`, `.smc`, or archive. Recorded that control flow is proven while original default names/stats/inventory bytes remain unavailable.

Mapped the map-3 startup script lookup: after scene-base selection, `StartSessionMap` calls `$80:C12E` with key `$02` and list offset selector X=`$0004`, stores returned Y at `$7E:09B7`, prepares event control, and runs `$80:9CB8` before `$83:8000`. The record key match and script payload remain data-dependent and unavailable.

Confirmed the initial scene-record payload boundary: `SCENE_RECORD_TABLE` is `$87:8010`, indexed by map ID, but the USA listing has no bank-$87 origin. Map 3 scene base/bank, key-$02 record, and script pointer therefore remain unresolvable without the ROM/data payload.

Mapped the first field-loop iteration: `$83:8000` starts `RunFieldFrames(wait_first=true)`, so it waits at `$83:900C` before evaluating the controller/actor/request/reload/field flags. Documented the branch priority and the 4,096-iteration bound; the concrete first action remains data/runtime dependent.

Cross-checked `InstallSessionActors` against field actor capacities: it scans descriptor indices 0–62, filters by map ID, and increments the output actor slot for every matching descriptor, while general actor arrays have 40 slots. The inspected loop has no local 40-slot bound. Logged this as a source/data capacity gap, not a confirmed overflow, because the per-map descriptor payload is unavailable.

## 2026-12-30: Archive consolidation and conditional object-region handler

Audited the durable project boundary: findings, tools, synthetic test sources, patch notes and the exact upstream clone pointer are under `projects/lufia2/`. The standalone workspace clone is the same pinned upstream revision with a clean tracked tree; scratch test-source copies add no unique content. Recorded this boundary in `HANDOVER.md` and `PROJECT_STATE.md` so future continuations use one archive of record.

Traced `EventOpConditionalObjectRegion` at `$80:D5F2`: event byte read, `$91:B8B5` three-byte list scan from the `$7E:D1A0` offset, missing-object message path, action/region header loading, condition selector/resolver, selected-record fields, and region update call. Added [the focused report](research/event-conditional-object-region-handler.md), indexed it, and marked data-dependent values and visible effects unresolved. No ROM/runtime validation was available.

## Field event object-region and area opcode family

Traced the operand routing for ten related source handler constants through the shared event position/value/variable/area readers and the update, copy, and render paths. Documented the `$7F:D048` region-record staging, object flag tests, save/mark/remove/restore order, tile copy, attribute refresh, endpoint subtraction for area size, and the renderer-only draw route. Added [the opcode-family report](research/event-object-region-area-opcode-family.md), coverage note and index entry. Original dispatch-table bytes, authored operands, and map-specific results remain unverified; no gameplay code or runtime behavior was changed. `event_opcode_route_inventory.py` was rerun and still accounts for 162/162 named handler constants with zero unrouted constants.

## Scene-selector direct caller audit

Expanded the dialogue/scene trace after a complete source-text search found three direct callers of `Lufia2SceneScriptSelectRecord` (all use X=`6`): actor interaction, actor contact, and object-VM actor reaction. Recorded each caller's distinct no-match/match continuation and separated the player callback service dispatcher from direct search callers. Corrected the report's prior two-caller scope; no caller result proves that a found pointer always starts a visible dialog. Concrete Scene table data and runtime behavior remain unavailable.

## Battle status-message opcode loader

Followed the table-confirmed `$1E` handler `$85:B90B` from its one-byte script read through the `$7F:F458` action-work write, status-message pointer lookup at `$85:F2D7`, buffer copy, and 120-frame wait. The opcode writes one byte but the loader reads a 16-bit word at offsets `$0A-$0B`. Follow-up producer search found the containing-area clear at `$7F:F452` from opcode `$1D` and after opcode `$01`'s action child, plus 136-byte save/restore copies that preserve both offsets. The actual preceding opcode on authored paths, pointer data and message values are still unresolved. Added [a focused report](research/battle-status-message-opcode-loader.md) and a 24-bit synthetic-bus harness. Fresh static-library build succeeded and all three harness checks passed, including WRAM mirror behavior, one-based table selection and exact 37-byte copy. No ROM message table or runtime comparison was available.

## Battle display-message opcode and renderer

Traced table-confirmed opcode `$47` from its 16-bit `BattleScriptValue` operand into the battle wait counter and `$85:95FE`. Follow-up source search mapped `$81:E73B` to the `$1269` encoded-text loop, `$85:9A7D` measurement, and `$81:EA35` glyph child; `$81:E792` loads resource `$023F` into `$7E:3000` via the shared decompressor. Preserved the wait-vs-message-ID distinction and left the authored `$1269` producer, original text bytes and runtime tile output open. The outer renderer's 120-frame signed fallback, descriptor writes, frame-input and cleanup remain documented. Cross-linked operand, coverage and index.

## Battle action-message resource expansion

Mapped `$85:9906` action-message ID selection into `$85:C4F1`: the `$97:8000` resource table, action-ID remap, short/long dictionary branches, literal/newline/terminator classes, and `$7F:F000` expansion buffer. Documented `$85:C5B5` 18/36-column formatting and the caller's opaque `$81:E7A5` child. Upstream `DECOMP_STATUS.md` records parser test metrics; they were not rerun here. Original table/dictionary bytes, exact strings, and a `$47`-to-parser join remain unverified. Added [the action-message report](research/battle-action-message-resource-expansion.md) and index/coverage links.

Follow-up cross-reference found `$81:E7A5` only at the action-message call site (plus a separate card-table flow), with no exact function metadata or bridge. The adjacent `$81:E7A6` is a verified rectangle-clear body using `$09F2/$09F3` and X as the row pointer. Recorded that as a possible but unproven alternate-entry relation; the call stays unresolved until matching ROM bytes establish its first instruction and contract.

## Battle message buffer producer inventory

Searched the complete pinned source/listing for the battle text buffer at `$7E:1269`. Mapped source-confirmed writes by `$85:9150`, `$85:94E7`, `$85:9510`, `$85:9532`, `$85:9578`, and `$85:95C6`, with representative status, action-name, indexed-result, and special-action call paths. This shows `$1269` is shared transient message storage rather than one message-ID slot. Linked the inventory from the renderer report; exact ROM-resident text and all authored caller/data joins remain open.

## Validation availability check

Rebuilt the separate workspace checkout at the identical pinned root commit with `cmake --build build/linux --parallel 2` (exit 0). `ctest --test-dir build/linux --output-on-failure` reports no registered tests. Ran the archive utility suite: all 9 Python tests pass for opcode-table and L2RD inventory tools. No local C4F1/action-message parser fixture was found, so these checks do not validate native message parsing or ROM behavior; the upstream `DECOMP_STATUS.md` metrics remain separately attributed.

## Battle action-message parser synthetic test

Added `tools/battle_action_message_parser_test.c` using the pinned `Lufia2Decomp` library and a 24-bit synthetic bus. The two cases passed: literal/newline/NUL expansion and the `$0300` action-ID remap to doubled table index `$0460`. Assertions cover the exact output, terminator/sentinel boundary, and CPU register, data-bank and stack restoration. This does not cover dictionary entries, the formatter, original ROM data or display output. The earlier test-availability entry records the state before this harness was added.

Extended the harness with synthetic short and long dictionary tables. Five cases passed: literal/newline, high-byte short dictionary `$81`, low-command short dictionary `$05` with zero operand, long dictionary `$10` with zero operand, and the `$0300` remap. A subsequent expansion added `$06`/`$11` cases that exercise nonzero 8×8 multiplier products; all seven now pass. The synthetic bus returns products immediately, so this still does not test hardware timing, original data, or formatting.

Added three `$85:C5B5` synthetic formatter cases: one-line final padding, newline-to-18/final-to-36 padding, and control+payload column accounting. All 10 combined parser/formatter checks pass. The control fixture verifies that two encoded bytes advance one visible column and therefore produce 37 output data bytes for a 36-column line. Formatter input is kept at `$7F:E000` with output at `$7F:F000`; the actual source/destination placement at its original caller remains unverified.

## Console reset snapshot and callback boundary

Followed the host Ctrl+R command from `HandleHostCommand` through `ResetConsole`, the first-frame `KeepPowerOnState` snapshot, and pinned runner `RtlLoadSnapshotFromMemory`. Confirmed that successful snapshot loads call Lufia's `on_state_loaded` hook and increment state generation, after which the desktop loop invalidates derived presentation/game UI state and rewind history. The reset command preserves current SRAM around the snapshot load and does not call `hardware_reset` or rewrite INI files. Recorded the failure boundary: a failed load is logged, SRAM is still restored, and this caller does not set `g_fail`; runner skips callback/generation increment on failure, while partial core-state mutation on malformed data was not tested. Added the details to the host settings report and project state. Source-only trace against pinned Lufia and `snesrecomp` revisions; no ROM or runtime test was used.

## Ancient Cave floor-entry RNG prelude

Traced the `$83:9E31` entry before and through `Lufia2CaveBuildFloor`. DP `$40` is masked to five bits and incremented to create a 1–32 draw count; that many main-RNG bytes are consumed before the floor-99 special-route check. Therefore floor 99 advances RNG before dispatching to map `$F1`. Recorded the ordinary builder's fixed phase order and the early handoff boundary before floor increment, while keeping total draws open because phases and child calls branch. Updated the Ancient Cave report and project state. Pinned-source analysis only; DP `$40` producer, original tables, ROM comparison, and deterministic runtime fixture remain unavailable.

## Capsule feed-item to form-check sequence

Joined the pinned source path from `$82:C683` item handling through food tier selection, `$82:CBD2` description, `$82:CB10` particle animation, `$82:C492` meter pointer, and the `$20` threshold/form branch. Documented distinct ordinary and special-form item-removal points, the table-derived amount index, particle count `min(4*amount+4,$20)`, odd-counter unit application, meter saturation, and the exact post-animation form check order. Existing ROM table values and user-visible frame timing remain open; no new tests, ROM, or runtime session were used. Updated the Capsule report and project state.

## Capsule food-unit synthetic validation

Extended `tools/capsule_resume_test.c` with a synthetic child dispatcher for `$82:C492` and a no-op success child for the follow-up refresh call. Direct tests of `$82:CBAF` cover all seven selected IDs, odd/even particle counters, meter saturation at `$20`, and the `$1F` increment boundary. The strict C11 warnings-as-errors build against libraries from the separate workspace checkout at the exact pinned root revision passed; the harness reports 241 checks. Updated the README, coverage ledger, project state, and Capsule report. The integrated feeding/menu/animation flow, original table values, and ROM behavior remain untested.

## Packed inventory consumption synthetic harness

Added a 24-bit synthetic-bus harness for `Lufia2InventoryConsumeMenuItem` and its `$81:F15B` / `$81:F114` child chain. A strict C11 warnings-as-errors compile against the pinned decomp build cache passed; 19 assertions cover reverse scan precedence among duplicate stacks, one-unit partial decrement and depletion, no-match behavior, direct bulk subtraction, and stack restoration. Updated the item-use report, README, coverage ledger, and project state. The test does not execute target selection/item application or compare against a ROM.

## Save checksum trailing-span harness

Added `tools/save_record_checksum_tail_test.c` against the extracted `$85:DE6C` checksum routine. With a synthetic 24-bit bus and length `$0435`, the test toggles all 36 bytes at offsets `$0411..$0434` one by one and verifies every change affects the checksum. It also checks A, X, Y, DBR and stack preservation. Strict C11 warnings-as-errors build and execution passed: 41 checks. This establishes checksum coverage only; it does not reveal who writes the bytes or their intended meaning. The durable reproducer and commands are in [README](README.md#save-checksum-coverage-of-the-trailing-span).

## Music sample cache harness

Added `tools/music_sample_cache_test.c` for the extracted cache helpers in `src/system/music.c`. On a synthetic 24-bit bus it checks all 32 `$FF` clear writes, preservation of bytes on each side, descending duplicate selection, slot-zero matching, the `$FFFF` no-match sentinel, and equality against `$FF`. Strict C11 warnings-as-errors compilation and execution passed: 39 checks. Updated the audio report, README, coverage ledger and project state. The cache helper test does not use ROM sample data or exercise SPC/audio output.

## Sound command input-boundary inventory

Searched the pinned decompilation's C sources and public headers for `Lufia2SendSoundCommand`, `Lufia2SendImmediateSound`, and the world/battle wrappers. Recorded four distinct shared-command input contracts in the audio report: field event stream byte behind the map-flag gate, text stream byte routed through that same gate, battle effect byte through DP `$C3..$C5` with pointer increment, and world-map wrapper's incoming A value. The battle and world exported wrappers have definitions/declarations but no direct C caller found in the search; this does not exclude indirect dispatch or assembly/runtime references. No semantic names were assigned to the command bytes. Updated coverage and project state; this was static source inspection only.

## Music sample-list bound and count trace

Followed `MusicLoadSamples` around the tested cache helpers. Source layout declares a 32-byte sample list and 32-byte cache. The first pass stops at the first high-bit entry or index 32; the second starts there and stops on `$FF` or index 32. The two-byte count at DP `$58..$59` is cleared in both bytes and read as X16, but increments only its low byte in M8 on a lookup hit absent from cache; the input bound caps it at 32. Since reverse lookup scans all cache slots marked `$FF`, a lookup value `$FF` would look already cached; whether that value occurs in original lookup data is unknown. Recorded bounds and evidence limits in the audio report, coverage and project state. Static source analysis only; no ROM/SPC run.

## Party experience cap boundary harness

Added `tools/party_experience_cap_test.c`. It invokes the extracted experience-threshold function for every encoded level `$62..$FF` and verifies the 24-bit cap `$98967F` plus X/DBR/stack restoration. A level-1 fixture with a synthetic start step `$1400` checks the byte-exchanged fixed-point result of 10. Strict C11 warnings-as-errors compilation and execution passed: 795 checks. Updated the level report, README, coverage and project state. The fixtures do not establish original growth-row values or whether high encoded levels are reachable in play.

## Party stat-growth roll and cap-limit harness

Added `tools/party_stat_growth_limits_test.c`. Source review corrected the prior summary: `LDY #6` followed by a do/DEY/negative loop executes at Y=6,5,4,3,2,1,0, so seven random-scale calls occur; slot 5 is overwritten with zero afterward, leaving six effective random gains at slots 0..4 and 6. The synthetic harness verifies seven child calls, all seven resulting stats, zero-cap handling, a limited gain, restored CPU state on the normal path, and the reconstructed BRK boundary for a five-point overshoot with zero roll. Strict C11 warnings-as-errors run passed 16 checks. Added details and reproduction commands to the party report, README, coverage and project state. The fixtures do not validate original tables or RNG data; the BRK return is a reconstruction boundary.

## Party level-up threshold and cache harness

Added `tools/party_level_up_check_test.c` and a synthetic bus that maps `$80..$BF:$0000..$1FFF` to WRAM, allowing the actual level-up and threshold routines to run against a synthetic member-table pointer. Four scenarios validate stale cached threshold → result 2; one experience below cap → result 0; exact cap at `$62` → level `$63`, cache refresh and result 1; and exact cap at `$63` → result 0. Each checks cap calculation plus stack/DB restoration. Strict C11 warnings-as-errors run passed 24 checks. Updated the party report, README, coverage and project state. The fixtures do not validate original member tables or player-visible runtime.

## Party level-up battle-result caller join

Searched the pinned decompilation for the level-apply entry and joined its explicit battle-results caller at `$81:DB3B`. `ResultAwardPartyMemberExperience` repeats the call for a member until carry clears; each successful level iteration requests sound `$44`, displays the level-up line, then scans `$0A38..$0A3E` and presents each nonzero gain before retrying. The seven-byte scan therefore consumes the growth outputs and zeroed slot documented in the prior work unit. The source also exposes a separate Capsule display mode that skips index 1. Added this caller/consumer path and its evidence limits to party progression docs; no ROM/runtime validation.

## Facing-action versus object push path

Reviewed `field/field_leader_interaction.c`, `actor/object_vm.c`, and `field/field_event_objects.c` to resolve whether direct player action pushes objects. The leader-action routine routes facing actor/cell checks and action-button bit `$20`; the traced push instead comes from `ObjectChooseInteractionRecord` → `ObjectPushInteractionRecord` → `$80:DCDA`, with destination validation at `$83:C079`. The push handler updates/claims the actor only on allowed carry, while its object-VM caller proceeds without branching on a separate push result. Updated the movement report, coverage ledger, and project state; concrete ROM map records and visible runtime outcomes remain unknown. This is pinned-source analysis only, without an exact-ROM or gameplay run.

## Event-script callers of the shared push primitive

Followed event opcode IDs `$5A..$5D` through `field_event_actors.c` and `field_event_objects.c`. Each routes to `Lufia2EventOpPushObject`, which supplies one of four direction constants, decodes a value operand into a pending-object index, consumes another byte into DP `$22`, and calls the same `$80:DCDA` primitive used by the object VM. Added this second caller to the event opcode and movement reports, and revised coverage. The second byte's semantics and any authored USA script/map references remain unresolved; this source trace has no ROM-backed or runtime validation.

## Push operand consumer trace

Followed the event push handler's second byte through DP `$22` to the shared push routine's write to actor field `$7F:E4DE`, then to `actor_secondary.c` at `$83:DC78`. There it is added to the actor's walk-counter byte before progress checks. Updated the event and movement reports with this concrete consumer and retained a neutral field name. No authored byte values or runtime movement timing were validated.

## Listed-actor event step path

Traced event IDs `$97..$9A` through `EventOpStepActor`. One raw operand is biased by `$4F` and resolved by `Lufia2EventFindActorId`; the selected actor's tile coordinates are copied to probe bytes, adjusted by one cardinal cell, and staged in actor claimed-coordinate arrays. The handler sets `$7E:070A=$20`, clears actor-state bit 0, zeros the primary timer, and reloads the actor primary script. It has no direct call to the regular directional collision helper or push validator, so collision behavior after this boundary remains open. Updated the event-dispatch and movement reports. No ROM/script data or runtime case was used.

## Actor-to-point movement opcode path

Traced event IDs `$AF..$B2` through `EventOpMoveActor` and `EventActorTarget`. The target operand resolves through `Lufia2EventArea`; `Lufia2ActorMovementStep` advances only the probe coordinate by one table-selected tile, then the updated coordinates are written to an event point. The handler reads an actor-slot value, invokes its primary action with `$74 +` the direction-family byte, writes a raw operand to `$7F:E4DE`, and sets actor flag bit `$10`. Recorded the call chain and the fact that the one-tile probe step is not itself a collision test; the actor's subsequent script behavior and ROM-authored values remain open.

## Event actor action to bank-$91 secondary script

Joined the `$AF..$B2` action values `$78/$74/$76/$7A` to `actor_action.c`. `Lufia2ActorPrimaryActionCore` treats these as actions `>=4` and calls the secondary-script installer (the actor-state `$28` gate also reaches that installer). The installer indexes `$91:8000` by `action*2`, rebases the fetched 16-bit word by `$8000`, writes the secondary-script pointer/bank `$91`, and sets actor-state bit `$80`. Updated the movement and event-dispatch reports. Pointer-table rows, script bytes, and runtime behavior are not available in the code-only source evidence.

## Primary target-step and blocked-event branch

Traced primary-script opcode `$2E` at `$83:CA29`: it compares actor tile coordinates with target bytes `$7F:E5A6/$7F:E5CE`, selects a direction through `$83:CA93` and `ROM_FACING_STEP_TABLE`, advances a probe one tile, and tests map-cell mask `$0B`. A clear mask dispatches the selected actor action and commits the script cursor; a nonzero mask calls `$83:CA68`, which checks field-control bit `$40` and otherwise resolves a blocked-event script from `$91:8F2B` plus base `$8EC7` using the blocked-event index. Added this bounded path and unresolved data/semantic labels to the movement report. No original table rows, scripts, or runtime cases were available.

## Blocked-event selector producer and index arithmetic

Joined `ObjectMarkBlockedEventObject` (object opcode `$1D`) to the actor-primary blocked-event path. In the object VM, `$7E:1724/$7E:1725` receives `DP_SLOT_WORD_OFFSET = 2 * DP_ACTOR_SLOT`; `$83:CA68` multiplies it by three to index `$91:8F2B`, yielding byte offset `6 * object_slot`. Object interpolation also uses the latch to index `WRAM_OBJECT_FINE_X/Y`. Corrected the report to preserve the object-slot context; table schema and lifetime remain unknown.

Checked the latch's direct references and compared it with the documented map-event reset. The only symbol-named store is object opcode `$1D`; actor primary `$83:CA68` and object interpolation read the latch. The map-event reset writes bank-$7F ranges starting at `$D104`, so it does not directly clear `$7E:1724`. Kept bulk WRAM initialization/copy paths explicitly outside this negative finding; full reset lifetime remains open.

Followed the boot and field-save bulk paths. `Lufia2RunBootSequence` invokes `$80:8117` first; that function clears `$7E:0000..$7E:DFFF`, including the latch. `TransferFieldSaveBlocks` does not include `$7E:1724/$7E:1725`, so the field save/restore helper does not preserve it. Documented this separately from map reset and host emulator snapshots; post-boot latch lifetime still depends on later object VM execution and uninspected bulk writes.

## Primary listed-point approach

Traced primary-script opcode `$11` through `$83:D0AA`: it takes a script radius operand, builds a search box, scans the `$7E:F000` work area to `$FF`, checks candidate X/Y bounds, chooses a direction with `PrimaryApproachProbe`, and passes it to `Lufia2ActorPrimaryActionCore`. A successful action advances the script cursor by four and yields as stepped; otherwise it scans by `$04` (`$11`) or `$0F` (`$13`). Recorded the exact asymmetric X/Y bound tests and kept record schema/runtime meaning open. Updated the movement report only; no ROM table or runtime fixture was available.

## Ancient Cave floor-entry caller boundary

Joined the `$83:9E31` floor generator to its recovered direct caller in `LoadSessionMap` at `$83:B26D`. The call is in destination map `$F0` setup after a nonzero transition-source test and a zero `$7F:E696` gate; the branch sets map-flag bit 0 first. It does not write DP `$40` locally, so the generator's `(DP[$40] & $1F) + 1` RNG prelude remains 1–32 draws with the incoming count unresolved. Documented that this is a recovered-source caller boundary, not a complete native/indirect call graph. No ROM or runtime register capture was available.

## Ancient Cave RNG prelude source clarified

Resolved the meaning of the generator's DP `$40` input: `system/wram.h` defines offset `$40` as `DP_NMI_FRAME_COUNTER` for the D=0 field loop, and `system/nmi.c` increments it at NMI return. The floor prelude therefore draws `(NMI frame counter & $1F) + 1` bytes, 1–32 total, independent of floor depth; session/NMI timing sets the current count. Alternate-display code has separate counter-reset stores, so a monotonic lifetime is not assumed. Updated the Ancient Cave report; exact transition-time counter and full timing remain unverified without a runtime capture.

## Save-file cipher and main RNG state

Revisited the RNG/save boundary and corrected the earlier “separate cipher state” interpretation. `$80:8299` is `Lufia2RandomScale`, not the raw-byte entry. `Lufia2ReadGameFile` reads the file seed at offset 1, calls `$80:82E7` to seed the same main 55-byte generator, then scales one table byte with bound `$FF` for each payload byte `$0004..$07FF` (2,044 draws). `Lufia2WriteGameFile` calls the scaler once with bound `$70` for its stored seed (result `$00..$6F`), reseeds with `$80:82E7`, then scales another 2,044 draws with bound `$FF` for the payload transform. Updated the RNG report and save coverage: file save/load changes the gameplay PRNG state; exact higher-level reachability and original-runtime parity remain unverified.

## Save-menu preview calls into the RNG

Correction to the preceding entry: `$80:905F` is `Lufia2SaveTestFileHighFlags`, a raw SRAM-header probe; the decoder-validating `Lufia2SaveCheckGameFile` is `$80:9073` and is not called by `$82:F22B`. The four-row builder therefore performs zero to four reads, one only for each slot whose raw header high nibble is zero. Its final RNG state comes from the highest-index decoded slot, or is unchanged when no slot is decoded. Updated the save-menu and RNG reports and coverage accordingly. No original-ROM runtime check was performed.

## Main RNG direct-call inventory

Searched the pinned decompilation source for direct calls to `Lufia2RandomScale` and its `Lufia2CallRandomScale/Byte` wrappers. Recorded 12 direct scale-helper sites and 10 wrapper sites with source locations and observed caller roles in the RNG report. Clarified that this does not count native child-target edges such as literal `$80:8299`, so it is not an exhaustive runtime call graph or semantic draw count. No tests or ROM runtime trace were involved.

Follow-up lexical scan found 87 matching source lines containing exact `$80:8299` literal references in 34 pinned C/header files. Recorded the reproducible query, called out that references include adapters and comparisons rather than only call edges, and added card games, poker, and board-game paths to the RNG consumer-family inventory. Dynamic site arguments and branch-dependent actual draws remain unresolved; no runtime call count is claimed.

Rechecked the board-game initialization loop while following its native RNG target. Corrected “49 particle iterations”: DP `$22` is initialized to 49 in M16 and decremented after the `do` body until the result is negative, so values 49..0 execute (50 iterations). Five unconditional random calls per body use bounds 96, 5, 1, 16, and 7, yielding 250 draws on normal completion, including the bound-1 draw. Full-session totals and runtime parity remain open.

Applied the same inclusive-counter audit to board shuffles. `$84:D860` starts its M16 counter at 24 and `$84:D892` at 80; the shared `do` loop decrements then exits on negative, giving 25 and 81 swaps, not 24 and 80. The nested draw-order shuffle therefore consumes 50 cell-shuffle draws + 162 draw-order draws + 2 special-draw rolls = 214 on normal completion. Its clear loop also stores 13 words from `$7E:71B2` through `$7E:71CA`, including the adjacent completed-lines field. Corrected the board and RNG reports; no runtime fixture was available.

Cross-checked the distinct reset-round clear and payout/count scans: those loops terminate on the zero flag from a counter initialized to 12 and therefore process 12 line-total words; reset-round then clears the completed-lines word explicitly. Kept this separate from the shuffle clear, whose negative-flag test produces 13 stores.

Traced the six poker opponent-decision native RNG sites to their caller branches and A bounds. `$84:BDF9` uses a rank-derived transformed bound; `$84:BE32/$84:BFAB` use a selected profile value; `$84:BE60/$84:BF88` use 100. Documented their gates and the one-draw-per-call effect in the poker and RNG reports, without assigning probabilities or personality labels.

Mapped card-table RNG operands and branch gates from the pinned source: three speed rolls at 21; optional random-mode bound 5; jackpot/bonus table-derived bounds; selection chance `4 - selection`; round bounds 6/12/4; regular-outcome bound 6; alternate-loop bound 5; symbol-attempt byte; and session command bound 10. Kept raw table values, unresolved incoming command A, and total session draws explicitly open.

Resolved the five direct callers of `$84:DC55` to their immediate preceding helpers. Four pass through accent/line attribute helpers that return A=30 on timer expiry and preserve inherited A otherwise; the remaining `$84:DE71` path follows frame wait `$84:E9B1` with no fixed A return bound established. Added this call-site boundary to the card-table and RNG reports; exact non-expiry A and runtime behavior stay open.

Followed `$84:E9B1` through the final repeat-flag/timer branch: it returns A=`$10` when repeat bit `$10` is set or its delay underflows, and A=0 when the bit is clear and the delay has not expired. Corrected the `$84:DE71` RNG bound to 0 or 16; the zero-bound path still consumes one draw. Four attribute-preceded callers retain the 30-or-inherited-A boundary.

Expanded the battle turn-priority RNG trace through `battle_turn_priority.c`, the 16×8 product helper, and `BattleRandomFractionBody`. For staged 16-bit priority `P`, the spread-13 product gives `H=floor(P*13/256)` and the native arithmetic selects range 1 when H is zero, otherwise H+2. Two fractions each use three shared-generator draws (bounds 128, 128, 4), for six draws on a normally completed eligible enemy/capsule path. Recorded the final 16-bit subtract/add clamp paths and preserved the unresolved caller D-register and ROM-sequence limits in the battle and RNG reports.

Followed the priority underflow D-register dependency into its callers. Boot sets D to zero with `LDA #$0000; TCD`; the native listing's battle queue parent saves D with `PHD`, and the queue, priority, random-fraction and 16×8 helper paths contain no direct-page reassignment. Narrowed the normal source-path result to a zero underflow clamp while keeping nonstandard/indirect entry state and runtime capture explicitly open.

Traced the Capsule post-battle skill-learning caller into `$82:CD1F`. The attempt is gated by `$0A7F`'s negative bit and the Capsule battler's downed mask, then runs once after its experience/level loop. Bound 8 continues only on result zero (32/256 possible byte inputs); bound 3 selects one of three slots with 86/85/85 byte buckets. The slot then has form-availability, already-learned, and nonzero skill-record checks before its learned bit is stored. Recorded one-or-two-draw consumption and left exact per-form success rates open because the ROM tables/flags are unavailable.

Followed the `$0A7F` gate through the adjacent source callers. Battle finalization increments it and clears the Capsule battler pointer on wrap, exposing `$FF` as its no-Capsule sentinel; field-session setup writes `7` on its Capsule-enabled branch, and Capsule-stat setup also gates on equality to `7`. Other menu code uses the same WRAM byte as a scene/selection mode, while the actual selected Capsule ID is `$11A3`. Documented this as a context-dependent alias instead of a global identity/presence field.

Followed successful Capsule skill learning into battle-result text. The returned skill ID is passed to `$85:95C6`, whose indexed-message loader checks A<78, reads a word pointer from bank `$A5:$DF00+2*A`, and copies the zero-terminated name bytes to the battle text buffer. The caller then displays separate string `$7E:$F1CD`. The source only checks that the post-learning skill byte is nonzero, not `<78`; the original skill table must satisfy the renderer bound, but its values/text are unavailable in this workspace. Documented this caller/data boundary in the Capsule report.

Resolved the five-byte follow-slot capacity ambiguity. `$7E:09A1..$09A5` is cleared to `$FF`, shifted from indexes `3..0` to `4..1` on a gated actor step, and slot 0 receives the current per-actor primary-action latch ORed with `$80`. Actor-script opcodes `$19/$1F` inspect the marker and one path feeds an indexed slot value into actor action dispatch. Documented that this is a five-entry action-history state, not extra party members, while leaving its exact user-facing command semantics open.

Traced the adjacent `$7E:09A6` bit gate. The text-state helper named `SetActorControl` sets bit 0 when its operand is zero and clears it for nonzero input; actor-step code shifts/updates the follow-slot history only while this bit is clear. Field presentation reset and field reload both clear the byte. Added this limited control-flow meaning and kept its script byte ID/player-facing label open.

Pinned down the text-side boundary for that gate: `SetActorControl` is the internal `$80:ADEC` handler, dispatched through the text-state command family, and consumes one byte from the current script at continuation `$80:ADEE`. The handler table is indexed from `$80:CA14`, but its data row is absent from the source listing, so the actual script byte and authored-script reachability remain unknown. Explicitly separated this handler from the unrelated `$B5` text opcode.


## Battle effect VM dispatch and yield

Mapped the top-level battle effect VM dispatch boundary: script family 30×`$2C`, actor family 64×`$2D`, shared DP `$C3..$C5` stream pointer, opcode-byte ×2 handler lookup at `$81:8C5C`, known native command families, child-executor fallback, and yield pointer/timer persistence. The USA listing has indirect calls through `$8C5C` but no usable table entries there, so exact effect byte IDs and authored stream reachability remain unknown. Added the focused report, README index, and coverage entry; no runtime or ROM fixture was used.


## Battle effect graphics-to-VRAM path

Joined the effect graphics helper to the battle NMI queue consumer. A stream operand group contains resource/destination/length words; the resource key indexes `$85:EF53`, decompression targets `$7E:DF00`, `$85:ECDB` allocates among 16 six-byte rows, and channel-6 NMI DMA drains nonempty rows in reverse order then clears their length. Added this boundary to the effect VM report and state/coverage. Table values, asset payloads, and authored use remain unknown; no ROM/runtime check was performed.


Clarified the two-level graphics lookup after following `$80:8E9D`: the effect/display table at `$85:EF53` returns a resource ID; the common decompressor then resolves that ID through the 680-entry, three-byte `$A7:8000` table to the packed stream address. The host resource extractor documents the latter table layout but contains no game resource payload. Confirmed the pinned `assets/` directory has no raw table or effect-stream dump. Updated the effect report and status to distinguish both tables.

Traced the conditional battle-effect sound caller at `$81:9F8B`: it consumes one stream byte regardless of suppression, sends it through `$80:953B` only when the first inactive script-slot address is at least `$7E:4FE7` and the special-party field is zero, and otherwise skips the request. `$80:953B` accepts command bytes below `$8F`, writes `$2140` plus mode 4 at `$2142/$2143`, and waits through the `$809A0A` handshake. Added this source-level link to the effect/audio report, preserving the unknown slot/special-party meaning and ROM sound values.
Traced field player control from the pinned joypad helpers and actor-slot traversal into the player controller. The source checks text-state first, processes A/L interaction before the conditional Select branch, decodes direct-page direction `$47` through `$83:D437` and `$83:C1B0`, then branches through running-step/input-allowed, collision and vehicle fallback, obstacle turn, and walk-start/action acknowledgement. Followed NMI `ReadPad`: it stores `$4218` in the held word, compares the prior word at `$055E`, updates pending state and repeat countdown `$055A`, and applies `$0562` on repeat expiry. `TakeButtonPress8` itself only reads held/pressed state. Pending-word polarity/clear semantics, direction-table bytes, authored map paths, and runtime parity remain unknown; no ROM/runtime case was run. Added `research/field-player-input-to-movement.md` and linked it from README and coverage/state.
Followed the joypad repeat mask across three mode transitions: battle opening writes `$0F20` to `$0562`, battle results ORs `$0080`, and field reload writes the current D value (TDC) to `$0562/$0563`. Kept caller D and the mode-specific repeat set open. Field camera's `ConsumePressed*` helpers test held/latch bits without clearing them. Updated input report and coverage ledger; no runtime or ROM fixture was used.
Joined the A/L action probe through `$83:BA06`/`$83:BAC2` into actor interaction `$83:BB08`: facing-cell map-attribute gating, candidate scan over slots 8–39, actor-state filters, horizontal/vertical position predicates, Scene group X=6 lookup, actor-state update/facing, text-control preparation, and variant calculation. A found actor causes the controller to mark input handled before object rewards. Kept ROM direction/map bytes, actor/Scene records, semantic flag labels, and actual text reachability open. Extended the field input report and coverage/state; no ROM/runtime case was used.
Traced the no-actor A/L fallback through `$8E:C05F`: field input-lock offset `$17AA`, point-record search at `$83:B851` starting cursor `$26` with stride 4 over `$7E:F000`, and record X/Y matching against the current facing probe. A found record routes through `$05B6` `BIT #$01` context state or a `$1F`-masked key scan in 3-byte condition records rooted at `$7F:D1A0` in `$91:B8B5`. The four-byte search stride is distinct from the three-byte event-trigger caller. Added this bounded join; reward payloads/map records and visible results remain unknown. No ROM/runtime case was used.
Closed the Select branch call-site: when `$057C` is nonzero and the Select press check succeeds, `$83:83E0` writes source sentinel `$FF` to `$7F:F8A3` and calls `$83:83EB` field transition/battle flow; the controller marks the path handled. Cross-searched `$057C` aliases as developer-input, world-movement, battle-pause, and main-menu-shortcut bytes. The field developer-control routine is exposed through diagnostics but no normal field-loop call was found. Preserved the alias/context limitation and did not label Select as an ordinary gameplay command. No ROM/runtime case was used.
Followed `$057C` writers: boot and screen setup clear it; the only nonzero store in the checked source is an XOR toggle in `Lufia2FieldRunDeveloperControls`, triggered by second-pad Select (`$20`). The function is exposed by the diagnostic bridge, with no normal field-loop caller found. Updated the Select branch classification to a likely developer/diagnostic gate while leaving retail reachability unproven.
Followed resolved object rewards through their shared tag/description and announcement path. The sign bit of reward high byte selects spell-ID staging at `$0A0B` plus `$81:F414`, or item-ID staging at `$0A06` plus `$81:F1C5`; both pass the `$0B77` record buffer to `$8E:B5FB`. Mapped announcement-byte/animation selection, `$E000` bank-$7E message pointer, position `$0440`, timer `$C4`, 4096-frame-loop guard, and post-announcement nonnegative route to `$82:E746` with ordinal 1/operation 4. Actual reward table values, child meanings, grants and text/assets remain open. No original ROM/runtime fixture was used.
Resolved reward operation 4 through `$82:E746`'s inline table in the checked-in USA listing: state 4 at `$82:E753` is bytes `0C E8`, targeting `$82:E80C` (`Lufia2MenuOpenItemSelection`). The target calls `$82:F9F2` (`Lufia2InventoryAddMenuItem`), whose source tries packed inventory quantity merge or an empty slot and returns carry; subsequent selection-menu setup is gated by carry and quantity. The reward caller writes quantity 1. Recorded the exact table bytes via `program_listing.py`; this is a listing/source join, not a separate-ROM comparison. Actual reward rows and carry-path UX remain open.
Resolved the helper carry branches: `$82:FA2E` classifies an ID; result `$02` checks the 96-slot packed inventory, increments an existing stack unless it is exactly 99, or finds an empty slot. Capacity failure returns with carry set. Other classification results skip packed insertion and finish carry clear. Since the reward caller writes quantity 1, `$82:E80C`'s additional setup gate is true for that quantity when add carry is set. Kept UI intent unnamed; documented exact branching in the field input report.

Followed reward inventory-capacity failure through the `$82:E8B2`/`$82:E8CB` selection dispatcher into `$82:B104`. Mode table value 4 points to the item-list selector. Its source loop handles input/cursor results and item record bit `$20`, then closes via `$86:8B32` on an eligible path; no packed-inventory write occurs in that loop. Kept the inherited `$30` caller mode, result consumer, and full-inventory replacement/drop policy unresolved. Updated the field-control report, coverage ledger, and project state; no ROM/runtime check was used.
Correction to the item-selector summary: `$82:B104` permits a result-3 close with no selected ID, or after a nonzero item ID only when `$81:F194` bit `$20` is clear and `$7E:1562` equals zero. The bit-set branch repeats the selector loop. Corrected the report/state summary; no change to the open replacement-policy conclusions.

Address correction from the WRAM symbol header: `WRAM_MENU_SELECTION_REFERENCE` is `$7E:155E` (not `$1556`), and `WRAM_MENU_LIST_MODE` is `$7E:09D1` (not `$0A7A`). The reward path also copies DP `$31` to `$7E:1562` before entering `$82:E8B2`; this is documented as a dataflow fact without assigning a semantic label. Corrected the report, coverage, and project state.

Followed the `$82:B104` list-index action dispatch through `$82:B14B`. The USA listing table and source index map route entries 0–4 to `$82:B1CE` close item selection, `$82:B183` pending-item actions, `$82:A711` list selection, `$82:A9B5` inventory sort, and `$82:A711` list selection. The table has no direct discard handler; this does not prove which displayed entries are reachable during reward overflow because menu data/caller state are unavailable. Updated field report and coverage/state.

Traced item-action entries 0/1 further. `$82:B183` runs the pending-item screen/action loop; confirm result calls `$82:B1FE`, which loads the selected item record and tests a context-dependent `$01/$40` eligibility flag before effect handling. `$82:B1CE` sets quantity 1 and calls `$82:F9F2` for a nonzero selected ID, taking an early feedback path on carry and otherwise continuing to close helpers; no inventory removal occurs in this handler. Kept downstream child effects and reward-overflow reachability open. Updated the audit report and status ledger.

Correction/extension to the item-action conclusion: although the `$82:B14B` table has no direct discard entry, indexes 2/4 route to `$82:A711` list selection. Its two-selection confirm calls `$82:AAFF`; with mode `$FF`, equal selected slots, and `$7E:14ED==4`, `$82:AAFF` dispatches `$82:AB9A`, which calls `$82:FC1F` and clears the selected slot low byte on its eligible path. This establishes a conditional code route from the overflow selector to a slot mutation, but not authored choice labels or whether the reward is granted afterward. Updated report and status ledger.

Return-path check: after `$82:E8B2`, `$82:E80C` tests the selected-item high-byte bit and play-time flag, then returns; it does not directly retry `$82:F9F2`. `$82:B1CE` is a possible later add route, but the selected-ID identity after an indirect discard remains unresolved. Updated the report/state summary to state this boundary precisely.

Traced the `$82:8069` child called before the DP `$31` copy: it fills the menu tile grid and does not write `$31`. A neighboring Capsule-selection caller also invokes it, then consumes DP `$31` as the selected Capsule ID. Recorded this as cross-context selection-scratch evidence only; it does not prove the item reward path's `$31` producer or selected value. Updated the report and status ledger.

Cross-searched DP `$31` consumers/producers: the checked source uses it for a save-member list result, a selection-kind byte, and a Capsule ID in different caller contexts. Added this alias boundary so the item reward copy to `$7E:1562` is not assigned a global semantic label.

Closed the staged reward-ID retry chain for the mapped object reward. `$8E:C2EA` sets DP `$31=0` and DP `$30=4` before `$82:E746`; the dispatch enters `$82:E80C`. The packed-add capacity failure leaves `$09CF` staged, the checked setup/list/discard path has no direct `$09CF` writer, and `$82:B1CE` (list index 0) calls `$82:F9F2` again. If the conditional discard makes a slot available and the same ID remains eligible, the helper can add the reward and clear `$09CF`. Kept `$7E:14ED` producer, item flags, indirect child effects, and authored row visibility open. Updated report and status ledger.

Traced the `$7E:14ED` discard predicate back to menu cursor state. `$82:9D55` setup stores row 1 at `$14EB+X` with X=2, so the target byte is `$14ED`; the generic `$82:8B08` input path updates row bytes through up/down movement using each item's row bound. The exact layout bound and whether this item slot can reach row 4 in the reward path remain open. Updated the discard-route report and ledgers.

Resolved where that row bound comes from. `$82:9D55` assigns cursor grid `$E0` and calls `$82:89C4`, which builds the cursor pair and invokes `$82:891E`; that loader reads the seven-byte layout at `$A6:F518+Y`, with byte 3 stored in `$14F7+X` as the row count. The discard predicate requires `$14ED=4`, and setup starts that byte at 1, so a row count of at least 5 is necessary. The authored `$A6:F5FB` byte (bank offset `$F518+$E0+3`) is not present in the checkout, and the ROM was unavailable; actual reachability remains unknown. `$82:8C9C` is the scroll-sprite initializer, not the row-bound loader. Updated report, coverage and project state.

Separated two previously adjacent bit tests: `$82:B104` calls `$81:F194` and checks bit `$20` of item-record byte 0; `$82:FC1F` loads the full item record and tests bit `$20` at offset `$0D`, whose mask is explicitly named `INVENTORY_NO_DISCARD`. This names the discard protection only; the selector-close byte-0 condition remains semantically unidentified. Updated the report and ledgers without assigning absent ROM data values.

Cross-checked the distinct byte-0 bit against more callers. `$82:DEA4` rejects shop selling when `$81:F194` returns bit `$20` set; `$82:BC46` uses the same mask under `EQUIPMENT_DISCARD_LOCK` before equipment discard. This supports a source-level destructive-action restriction for byte 0, while the separate `$0D` bit remains `INVENTORY_NO_DISCARD`; their exact data patterns and displayed descriptions are unavailable. Updated the report and coverage/state ledgers.

Joined the byte-0 flag to Ancient Cave filtering. `$81:F194` resolves item pointers through bank `$96:$CF69`; `$83:9034` iterates the same table and checks the pointed record's byte 0, naming `$20` `ITEM_FLAG_EXCLUDED` and skipping matches from both generated lists. Together with shop-sale rejection and equipment-discard locking, this confirms a source-level exclusion/protection use for the flag while keeping its concrete item membership and menu wording open. Updated the item-flow report, coverage and project state.

Built a partial byte-0 flag ledger from the same pointer table's consumers: `$02` is named `ITEM_FLAG_FIELD_USABLE` and gates Cave eligibility; `$08` is named `EQUIPMENT_ITEM_FLAG` and is tested for equipment slots; `$20` is the Cave exclusion/protection/display bit; `$01/$40` affect separate item-row draw-attribute branches at `$82:841E`. Did not infer names for `$01/$40` or assign item categories from absent bytes. Added the ledger to the field/item report and coverage/state notes.

Closed the discard mutation details and corrected an old width/packing note. `$82:FAF4` returns the selected stack quantity in A; `$82:FC97` uses item ID X and adds `min(quantity,15)` to the item's saved four-bit counter, saturating at 15. Item IDs are halved to select a byte in `$7F:F080`; even IDs use its low nibble, odd IDs its high nibble. `$82:FC1F` then performs a 16-bit `STZ` of the selected packed inventory word, not a byte-only clear. Corrected the stale `PROJECT_STATE` claim that there are two counters per item ID (there is one nibble counter per item, two items per byte), and documented the discard effects in report/coverage.

Added `tools/item_packed_count_test.c` for the extracted `$82:FC97` helper. A clean decomp-only CMake build and strict C11 warnings-as-errors compile succeeded; the synthetic test passed 7 checks for nibble selection, neighbor preservation, amount clamp, saturation, max item ID, zero amount, and stack restoration. Documented its exact reproduction command and limits in the archive README/report. No ROM or runtime data was used.

Extended the counter audit across all source callsites and the save/debug aliases: increment inputs come from inventory discard, shop sale, individual equipment removal, the six-slot equipment-clear loop `$82:FD15`, and a gated Capsule-feed branch. The clear loop increments once for every slot and has no zero-item guard before the counter call. The only direct decrement caller initially found was shop transaction finish when price-adjust mode is 3. That pass did not locate the shop read/list paths; this negative conclusion is superseded by the later [packed item counter shop-reader correction](#packed-item-counter-shop-reader-correction). Save transfers copy 256 bytes for item IDs 0–511; a wider 347-byte menu snapshot aliases the same base; main-menu dispatch `$82:A4BE` list-index 6 fills 233 bytes with `$FF`.

The decrement helper `$82:FCC7` has no lower-bound guard. Extended the synthetic counter test to cover normal subtraction and a low-nibble over-decrement wrap; it now passes 9 checks. This describes helper arithmetic, not proof that an over-decrement is reachable in game. Updated the report, README, coverage and current state.

## Inventory discard synthetic path check

Added `tools/item_inventory_discard_test.c` to invoke the pinned `$82:FC1F` selected-item discard routine through synthetic child dispatch. A fresh configure and full `lufia2_decomp` static-library build completed from the archived submodule, then the harness compiled with C11 `-Wall -Wextra -Wpedantic -Werror` and passed all 19 checks. It confirms the test fixture's allowed path reads the selected item record, clears the full 16-bit packed slot, updates the saved per-item nibble from the stack quantity, and restores the stack; the `$20` item-record flag blocks mutation, empty slots are rejected, and quantity 99 saturates the nibble at 15. This is source/decomp behavior under synthetic inputs, not a ROM or runtime comparison. Added exact reproduction commands to README and updated coverage.

## Item-record flag gate inventory

Cross-checked direct consumers of the decoded item flag byte `$0B84` in item, menu, and shop source. Added the flag report and extended the item-record offset table. The mapped masks are `$20` (blocks sale and discard), `$40/$01` (selected item-use route according to the aliased byte at `$7E:153E`), `$02` (several shop branches), and `$08` (equipped-item predicate). Corrected the context address after checking `WRAM_BATTLE_PARTY_IDS=$153D`, and recorded its menu list/row/shop aliases without claiming a complete producer lifetime. Kept exact item data, user-facing labels, and complete flag meanings open. The `$0B84` address is also reused as spell MP-cost scratch in spell contexts; those reads are not item-flag consumers. This was a static-source pass and ran no additional test or ROM/runtime comparison.

## Shop equipment-flag follow-up

Expanded the `$02` item-flag trace. `$82:DA13` uses the set branch to derive equipment class/member-mask state and count matches between the selected item ID and each active menu-party member's selected equipment slot; `$82:E522` prepares the same kind/member data before equipment preview; `$82:E02C` has a separate quantity-one branch. This establishes equipment-related behavior across those shop callers, while the complete item taxonomy and authored flag values remain unknown. Updated the flag report, state and coverage index; no test or ROM/runtime check was needed for this source-only clarification.

## Shop sell-lock synthetic check

Added `tools/item_shop_sell_lock_test.c` for `$82:DEA4`. Compiled against the already built pinned decomp library with C11 `-Wall -Wextra -Wpedantic -Werror`; all 8 synthetic checks passed. The protected-item route loads a synthetic item flag, returns the refusal carry, preserves the packed inventory slot, dispatches the rejection message, and restores the stack. The empty-slot route rejects without loading an item record. No allowed sale, exact ROM record, or runtime session was tested. Added exact compile/run commands and linked the harness from the archive index and coverage.

## Packed item counter shop-reader correction

The earlier counter audit said no gameplay reader of the decoded nibble had been found. Follow-up source search found `$82:FC7D` (`Lufia2MenuCountOwnedItem`), called by mode-3 purchase preparation at `$82:D7BE`; its result becomes the shop stock limit. `$82:E433` scans all 512 item IDs and builds a terminated `$7E:97E0` list from nonzero counts, and the mode-3 shop list path uses that buffer. Successful sale increments the counter and rebuilds the list; successful mode-3 purchase calls `$82:DE75`, which decrements by purchase quantity. Updated the counter meaning to the confirmed shop-stock/list role while leaving the exact UI label and intent of non-sale increment callers unresolved. Expanded `tools/item_packed_count_test.c` to include direct read and list construction; strict C11 compile and execution passed 19 synthetic checks. Updated the shop-flow report, item-transfer report, field-player report, state, README, and coverage.

## Default-record clear boundary for packed item counters

Followed the `$81:EC56` default-record initialization entry into `InitializeRecordBuffers`. It selects WRAM target address `$7E:09F0` and performs `$7E8` zero writes, ending at `$7E:11D8` exclusive; the loop does not touch `$7F:F080`. Updated the packed-counter report and coverage ledger to distinguish that narrow fact from whole-system cold-start behavior. No ROM bytes or runtime data were available, so global WRAM initialization and later phase-specific counter state remain open. No test was added because this pass documents a direct source range rather than changing behavior.

## Packed-counter fresh PC start boundary

Joined the counter report to the existing pinned-PC startup evidence in the save/SRAM report: `SnesInit` takes a hard-reset path that zeros the full `$20000`-byte WRAM, which includes `$7F:F080`. Thus the counter region starts zero on that fresh PC cold-start path, even though the game's default-record buffer clear does not touch it. Host console reset follows the snapshot restore path instead. Original-hardware power-on contents and all writes before a new-game save remain unverified. No test or ROM/runtime check was added.

## Capsule-feed counter increment gate

Refined the non-shop counter writer at `$82:C6D0`: after the selected stack removal at `$82:FAD0` and the `$82:C647` carry branch, the caller tests loaded item-field bit `$8000`; only the clear-bit route increments the selected item counter by one before continuing into food-tier selection. Updated the packed-counter report with the call ordering and explicit unknown semantic label/reason. This is a source-level branch trace; no gameplay table values, test, ROM or runtime comparison were added.

## Capsule-feed item-field bit location

Joined the `$8000` feed gate to the item-record decoder layout: it reads a 16-bit word starting at decoded offset `+$0D`, so bit 15 is bit 7 of adjacent direct-record byte `+$0E`. Added this as a raw observed use in the item-record table and clarified it in the Capsule feeding report. The semantic name remains unknown; this does not redefine the separate byte-mask consumers at `+$0D`. Source-only; no test or ROM/runtime comparison.

## Capsule-feed adjacent-byte gates

Compared both `CAPSULE_ITEM_FIELDS` reads inside `$82:C683`: the earlier 8-bit `$20` test reads byte `+$0D`, while the later 16-bit `$8000` test reads the word from `+$0D` and therefore tests bit 7 of adjacent byte `+$0E`. Updated the item-record and feeding reports to show that the masks touch different byte bits and leave their meanings unresolved. Source-only trace; no test or ROM/runtime comparison.
## ID-zero packed-counter asymmetry check

Source tracing of `$82:FD15` shows it calls `$82:FC97` for all six equipment slots without skipping ID zero. `$82:F721` identifies zero as an empty-slot result. The increment helper updates the low nibble for ID zero, while `$82:FC7D` returns zero for ID zero without reading storage and `$82:E433` therefore does not list it. Added a synthetic assertion for the direct ID-zero write/read behavior; rebuilt the decomp library, compiled with strict C11 warnings-as-errors, and ran the harness successfully with 17 checks. This is helper/source behavior only, not a confirmed gameplay bug or original-ROM runtime result.

## Fresh full-host configure retry

The current task workspace did not have the earlier `build/linux` cache, so retried a fresh headless configure from the pinned upstream submodule with `cmake -S . -B build/audit-linux -G Ninja -DCMAKE_BUILD_TYPE=Release -DSDL_UNIX_CONSOLE_BUILD=ON`. The native CFG analyzer completed 34 roots, 1,552 exact variants and 100,980 edges (1,521 AOT-eligible, 31 LLE-only); the emitter published nine banks with 1,543 exact AOT variants and 9 LLE variants. SDL selected dummy/offscreen video. Configure then failed at `lib/snesrecomp-platform/CMakeLists.txt:180` because OpenGL development headers and the `OPENGL_opengl`/`OPENGL_glx` libraries are absent. No host executable or test run resulted. Updated source basis, project state and coverage; no pinned source changes were made.


## Field actor first-overflow address

Refined the scene actor-count mismatch into exact destination writes. `RestoreSessionActorIdentity` writes sprite data at `$05D2+destination` and actor ID at `$05FA+destination`; with 40-entry arrays, destination 40 aliases actor ID slot 0, while the identity store lands at `$0622`, actor-state slot 0. The reserved `$FD` actor path shares the destination counter after ordinary descriptor installs. Updated the actor capacity report, coverage ledger, and project state. The conclusion is a source-derived boundary only: authored map records are unavailable, so no actual map overflow is claimed. No ROM or runtime test was run.


## Field actor capacity alias harness

Expanded the synthetic harness to eleven checks and exercised `$80:C1A7` after ordinary and reserved session-actor restore helpers at destination 40. The ordinary path aliases actor-ID slot 0 with sprite data and actor-state slot 0 with identity; `$80:C1A7` also writes the first `$070A` array byte, the sprite-upload cursor at `$0732`, object-state slot 0 at `$064A`, and `$075E` beyond the named actor-flags range. The reserved path writes `$FD` into actor-state slot 0, then overwrites actor-ID slot 0 with sprite data, and its state clear reaches object-state slot 0. Configured and freshly built `lufia2_decomp` in `build/lufia2-field-actor-tests`, then compiled with `-std=c11 -Wall -Wextra -Wpedantic -Werror`; all 11 checks passed. These checks cover source helper arithmetic with synthetic WRAM only and do not show authored-map reachability or original-ROM behavior. Updated report, coverage, state and README.


## Host build option follow-up

Reviewed the pinned root/platform CMake and launcher integration after the fresh host configure blocker. The platform library’s own OpenGL option defaults off, but the game root unconditionally forces it on; the desktop host-boot target attaches `recomp-ui`, whose CMake requires OpenGL. Runtime SDL-software output does not remove this build dependency. No supported root-level option to bypass OpenGL was found, and no upstream file was changed. The host executable remains blocked on OpenGL development headers/libraries; the static decomp build remains independently reproducible. Updated `SOURCE_BASIS.md`, `PROJECT_STATE.md`, and `COVERAGE.md`. Source-only audit; no additional build was run because the existing configuration already fails at the confirmed dependency.

## Full desktop host build with installed GL runtime paths

The prior GL development-package blocker was rechecked against installed runtime libraries. The host has `/usr/lib/x86_64-linux-gnu/libOpenGL.so.0`, `libGLX.so.0`, and `libGL.so.1`, but no OpenGL headers or unversioned dev symlinks. A clean SDL headless configure succeeded with explicit `OPENGL_opengl_LIBRARY`, `OPENGL_glx_LIBRARY`, `OPENGL_gl_LIBRARY`, `OPENGL_INCLUDE_DIR=/usr/include`, and `OpenGL_GL_PREFERENCE=LEGACY` cache hints. The native analyzer emitted 1,543 AOT / 9 LLE variants; a full Ninja build completed and linked `Lufia2Recomp`. `file` reports an x86-64 ELF and `ldd` reports no missing shared libraries. CTest exited 0 with no tests found. No original ROM/runtime test was possible. Updated source basis, project state, coverage, and this work log; upstream source remains unchanged.


## Lufia project archive and first spell-list entry

Confirmed all durable Lufia audit artifacts are under `projects/lufia2/` in Arcanorum-worker, with the upstream repository present there as a Git submodule pinned to `8c0c315d` (`v1.0.2`). The separate `/workspace/Lufia2SNESRecomp` checkout is the same clean upstream revision and contains no source changes missing from the submodule. The Arcanorum work branch is present at its GitHub origin.

Closed the recovered source-level spell-list initial pointer setup: `$82:B370` checks selected-member eligibility, binds `WRAM_MENU_SPELL_MEMBER`, sets the spell-list ID from `$8E:D8BB`, calls `$82:B5ED` to prepare DP `$2A` at member record `+$96`, then enters `$82:A658` after `$82:9984`. This is the only direct `$82:A658` caller found in the recovered C sources; its sort-action route reaches `$82:B3AD`, while member changes also prepare the pointer through `$82:B5ED`. Updated the spell report and coverage. No source code or tests changed; runtime/ROM confirmation remains open.


## Spell sorter indirect CONFIG caller

A complete caller check found a non-spell indirect route to `$82:B3AD`. The pinned upstream `RECOMP_FEATURES.md` and USA assembly document the CONFIG menu MUSIC-left table overlap at `$82:BF51`, which resolves to `$82:B3AD` instead of `$82:BFAD`. The recomp feature corrects that target when enabled; with the feature disabled the bad dispatch remains. The ordinary spell-list entry binds DP `$2A` through `$82:B5ED`, but its value at the malformed CONFIG route is unknown. Updated the spell report and coverage so the pointer guarantee is scoped only to the normal list route. No test was run; runtime outcome remains unverified.


## CONFIG dispatch DP `$2A` inheritance

Traced the option screen at `$82:BF13` and inline dispatch at `$82:803D`. Row handlers use `$82:BF4F`/`$82:BF5B`; dispatcher scratch is DP `$5D`, `$5F`, and `$60`. These recovered local routines do not initialize DP `$2A` before dispatch, so the malformed call to `$82:B3AD` inherits it. Its value from the complete options-entry caller chain is still unknown; no exact overwrite/corruption range is asserted. Also recorded that the upstream note's `$82:BF3F` CONFIG address is distinct from `$81:BF3F` battle-item handler. Corrected stale wording in spell report and documented the new trace. No test or ROM/runtime check was available.


## CONFIG sound-setting command path

Joined the corrected option target `$82:BFAD` to the SPC port request. `ChangeOption` toggles bit 0 at `$7E:0B54`, calls `$80:9623` with that byte, and `Lufia2SoundDriverWrite0D` writes the value to `$2140`, sends mode `$0D` to `$2142/$2143`, then waits via `$80:9A0A`. The exact setting label/audible interpretation and SPC response timing remain open. Updated audio report and coverage; no ROM/runtime check or extra test.


## Save erase then checksum-validation path

Corrected the `$80:9037` label: it is the four-slot save validator, called immediately after the erase branch writes zero across 8 KiB of memory-mapped SRAM. It visits slots 3, 2, 1, 0; a checksum mismatch routes through `$80:911C` (`Lufia2ClearGameFile`) and writes empty header `$F0` at that slot's first byte. The validator records one carry-derived bit per processed slot. Exact checksum outcomes for all-zero contents and host persistence remain unverified. Updated save-flow report, coverage, and project state; no ROM/runtime test.


## Synthetic zero-SRAM checksum check

Added `tools/save_zero_sram_checksum_test.c` to call the extracted `$80:90FC` checksum helper for slot indices 0 through 3 on an all-zero 24-bit SRAM bus. Each result is `$6502`, while each stored checksum is `$0000`; the source validator therefore takes its mismatch branch for all four and calls `$80:911C`, leaving `$F0` headers. The validation routine's four ROL inputs yield `$0F`. Configured and built a fresh static decomp library at `build/lufia2-save-zero-tests`, then ran the archived C harness suite; all 30 passed, including the new four-slot test. Updated save erase report, coverage, README and state. Synthetic/source-level only; no ROM/runtime or host SRAM persistence check.


## Reset behavior action matrix

Consolidated the distinct reset effects into a comparison table in `research/host-settings-console-reset-persistence.md`: startup INI/SRAM handling, unavailable launcher Restore Defaults, SRAM-preserving Ctrl+R snapshot restore, and in-game 8 KiB SRAM erase plus four-slot checksum validation. The table keeps these different scopes explicit and lists its inspected-source boundary. No code change or test; source-derived documentation only.


## World-map special encounter threshold notation correction

Rechecked `$80:8299` in `system/random.c`: the helper multiplies its 8-bit bound by the next random byte through `$4202/$4203` and returns the product high byte, yielding 0–bound−1. `ChooseSpecialEncounter` compares this 0–99 value with decimal immediate 40 (`$28`). The gate rejects `$28..$63` and accepts `$00..$27`. Because the scaled output is `floor(byte × 100 / 256)`, accepted raw byte values are 0–102 (103/256 inputs), not exactly 40%. Corrected the report's prior `$40..$63` range, which mixed decimal and hexadecimal notation, and made the actual raw-byte probability explicit. This is pinned-source arithmetic only; no ROM/runtime test. Updated coverage and project state.


## World-map encounter and vehicle-state alias

Joined the special encounter selector to the movement/vehicle state consumers for `$7E:09E0/$09E1`. `$86:A1C5` sets `$09E1=$FF` on vehicle activation and uses `$09E0` as the `$86:A410` song-table index; `$86:A1EC` clears `$09E1` on restore. The special encounter path reads `$09E1` as its branch condition and `$09E0` as a rejection lock. Added a cross-reference to the vehicle report and documented the shared-state interpretation while leaving the exact authored vehicle/mode and group-table meaning unresolved. Source-only trace; no ROM/runtime validation.


## Special encounter table index bounds

Expanded the source-derived arithmetic for the `$7E:9DC7` special group table. The level subtraction/clamps produce base indices 0–9, with base 0 for level bytes 0–31, bases 1–8 for two-level bands 32–47, and base 9 for 48–255. The bound-6 random call adds 0–5, so only bytes `$9DC7..$9DD5` (indices 0–14) can be selected. Kept the authored values and the semantic identity of `$0BBB` open. Updated the encounter report, coverage, and state. No runtime test or ROM data was available.


## Exhaustive main scaled-random helper check

Added `tools/random_scale_exhaustive_test.c`, which calls the pinned `$80:8299` routine for all 255 nonzero bounds and all 256 random-byte values. A synthetic bus models the multiplier high byte; all 65,280 cases matched `floor(bound × random_byte / 256)`, advanced the RNG table index once, and restored the saved stack and M/X width state. Strict C11 warnings-as-errors compilation passed. The test checks the decomp helper with synthetic memory, not SNES timing or ROM-seeded RNG output. Added its reproduction instructions and refreshed the aggregate harness count.

Aggregate validation: `python3 projects/lufia2/tools/run_synthetic_c_harnesses.py --library-dir build/lufia2-ancient-cave-rng --build-dir build/lufia2-all-harness-bins` passed all 30 `*_test.c` harnesses plus `resource_codec_smoke.c` (31 executables total), including the exhaustive RNG test. The runner's default library path was absent, so the existing built library was supplied explicitly. No production source changed.


## Special encounter acceptance count assertion

Extended the exhaustive RNG harness with an explicit count assertion for the encounter's bound-100 result and `<40` test. It confirms 103 accepted raw inputs out of 256; the standalone harness passed all 65,280 output cases plus this predicate. Linked the test from the encounter report and recorded the exact synthetic check. No ROM/runtime comparison.


## Party-level source-field consumer cross-check

The byte read by special encounter selection at `$7E:0BBB` is named `WORLD_PARTY_LEVEL` in `world_scene.c`. A second direct read occurs in text-menu command `$80:B909` (`START_SCRIPTED_BATTLE`), which copies it to `$7F:D4F7`; text opcode handler `$CC` reads that field and compares it with `$0B62` on a guarded path. A lexical search of the pinned native C found no direct constant-address writer to `$0BBB`. Documented this as corroborating source naming, while leaving its producer, lifetime, and exact data semantics open. No runtime test or ROM data was used.


## Text opcode consumer semantics for `$0BBB` copy

Expanded the second consumer path: `$80:B909` (`START_SCRIPTED_BATTLE`) copies `$0BBB` into `$7F:D4F7`; text opcode byte `$CC` dispatches to `$80:B69F`. The handler checks that `$0B62` is zero, compares `$7F:D4F7` with the byte at `$0B62+X`, and stores the candidate at `$0B62` when the unsigned comparison carries. Added this to the text-VM report and corrected the encounter cross-reference. The selector/index meaning, data producer, and authored script reachability remain unknown. Source-only; no runtime test.


## Recovery scan low-byte branch consequence

Resolved a specific consequence of the register-flow caveat in the status recovery report. After a present `$20` mask receives a bound-7 roll that is not 4, the loop's `continue` retains A in 0–6. The next `BIT #$10` and `BIT #$08` both test zero for that entire range and skip; those later status masks receive no roll on this route. If `$20` is absent, the selected actor's status byte remains in A for the next mask; if `$20` is cured, the message children determine the later A value, which is still unknown. Source arithmetic/flags only; no runtime validation.


## Party derived-stat consumer labels

Joined the derived-stat outputs to named consumers. `party_records.c` calls record offsets `$25/$27` maximum HP/MP and copies them into current HP/MP `$11/$13` on restore paths; `menu_field_dispatch.c` independently uses `$25` in current-versus-maximum HP summary thresholds. Added those two confirmed labels to the base/derived report and coverage. Other derived outputs remain offset-only. Documentation-only; no new test run.


## Battle recovery roll quantization

Extended the exhaustive `$80:8299` synthetic test with the battle recovery predicate: for bound 7, exactly 36 of 256 input bytes produce output 4. The test still passes all 65,280 output cases and now asserts both this count and the world special-encounter 103/256 count. Added the quantization result to the recovery and RNG reports, with a clear limit that raw-input counts do not establish the RNG table's long-run distribution.


## Party base-growth output mapping

Joined `MemberFinish`'s seven stored base accumulators with the `kStatTotals` consumers. Accumulator order maps `$51,$53,$55,$57,$59,$5B,$5D` to derived output offsets `$25,$27,$2D,$2F,$31,$33,$35`. Maximum HP/MP are confirmed for the first two; `$33` is clamped at 199; the remaining semantic labels stay unknown. Documented the mapping in the party-stat report, project state, and coverage. Source-only documentation update; no test run.


## Agility output field cross-consumer

A source search in `battle/menu_target_eligibility.c` found `TARGET_AGILITY = $33`; its menu-effect eligibility loop applies a 199 threshold to that field, matching the derived-stat cap in `party/stats.c`. Updated the base-growth/output mapping to label `$33` as Agility. No semantic names were inferred for `$2D/$2F/$31/$35/$29/$2B`. Documentation-only; no test run.


## Equipment modifier ordinal join

Closed the equipment report's structural ordinal-to-output mapping. Item words at record offsets `$1E,$20,$22,$24,$26,$28,$2A` accumulate at member offsets `$86,$88,$8A,$8C,$8E,$90,$92`; the derived routine consumes them as `$29,$2B,$2D,$2F,$31,$33,$35`. The first two affect constructed totals with addends/overrides; ordinal 5 contributes to Agility `$33` (cap 199). Added a mapping table and cross-reference. Actual item bytes and remaining semantic labels are not available. Documentation-only; no test run.
## Equipment mutation caller closure

Mapped the explicit menu callers for normal equip/replace, selected-slot unequip, unequip-all, discard, strongest-item selection, shop close, and save restore. Documented when each invokes per-member modifier rebuild plus derived stats, or all-seven-record refresh. Updated `research/equipment-inventory-transfer-paths.md`; indirect/computed writes and exact-ROM/runtime confirmation remain open. Documentation-only; no test run.

## Strongest-equipment comparator details

Clarified the two 16-bit comparison columns used by the reconstructed strongest-item selector (`+$00` / `+$02`), strict-greater replacement rule, and first-row tie retention. Kept score meaning and the `$82:BB66` slot-to-handler table unresolved because original data/runtime evidence is absent. Documentation-only; no test run.

## Canonical project and ROM availability check

Rechecked `/workspace` for `.sfc` and `.smc` files: none are mounted in this workspace. Updated `SOURCE_BASIS.md` and `PROJECT_STATE.md` so the canonical destination and current equipment progress are accurate. The pinned source clone and its submodule revisions remain under `projects/lufia2/upstream/`; no source-table or runtime confirmation can be added from an unavailable ROM. Documentation-only; no test run.

## Packed item counter fill boundary

Traced the `$82:A4BE` main-menu dispatcher branch to numeric list index 6 and bounded its `$FF` write to exactly 233 bytes (`$7F:F080..$7F:F168`). Compared it with the 256-byte save counter span and the 347-byte menu snapshot alias. The UI label and purpose remain unknown. Updated both counter lifecycle reports; documentation-only, no test run.

## Packed counter storage access ledger

Consolidated direct access directions for gameplay nibble operations, shop reads, 256-byte save pack/restore, 347-byte menu snapshot, 233-byte menu fill, default-record clear boundary, and PC cold-start/reset. The address is phase-reused across distinct meanings. Updated the packed-count report; source inventory only, no test run.

## Menu snapshot callsites for packed-counter alias

Joined the 347-byte `$82:F660/$82:F682` snapshot helper to its direct save-menu callsites: snapshots at `$82:E8B7` and `$82:E98F`, restores at `$82:EBED` and conditional `$82:F096`. Added those edges to the storage ledger; this narrows menu-buffer lifetime without assigning a semantic meaning to the overlaid bytes. Documentation-only; no test run.

## Equipment modifier reader inventory

Searched the pinned decomp source for direct reads of item-record modifier offsets `$1E..$2A` and documented the rebuild, preview, item-stat-copy, and `$82:BB6E` strongest-item score readers. Corrected the weight helper description: it reads four words and rewrites two. Semantic field names and original values remain open. Documentation-only; no test run.

## Equipment refresh lifecycle callers

Extended the direct refresh caller inventory to include default-record initialization/reset, save restore, alternate selection apply, and the equipment-shop transaction, alongside direct menu mutations, active-party refresh, and shop close. Kept computed/indirect call edges explicitly open. Documentation-only; no test run.

## Equipment modifier arithmetic harness

Added `tools/party_equipment_modifier_test.c` for the source-defined seven-word accumulator helper. All 18 synthetic checks pass for normal per-word sums, independent 16-bit wrap, and boundary handoff without writes. The shared runner compiled/passed all 32 C harnesses with strict warnings as errors. No ROM or runtime data was used; six-slot rebuild and transaction fixtures remain open.

## Six-slot equipment rebuild fixture

Extended the same harness with child dispatch for clear modifiers, select/load slot, synthetic item-record load, and accumulation. It now checks slot-order item IDs, empty-slot skips, nine-bit ID masking, the six-slot loop, seven output sums and state return. All 33 harness checks pass; all 32 C harnesses pass. Updated README, coverage, state and report. Original item-table values and transaction behavior remain unverified.

## Equipment preview arithmetic fixtures

Extended the equipment modifier harness with `$82:F76B/$82:F7B4/$82:F7FD` prepare/add/subtract preview calls. The new cases check all seven words, 16-bit add wrap, subtraction, and that prepare leaves the equipped modifier array untouched. The harness now passes 64 checks; all 32 C harnesses still pass. Preview arithmetic is synthetic and does not establish UI rounding or authored item values.

## Unequip transfer fixture

Added `tools/inventory_equipment_unequip_test.c` against the pinned `$82:F8DC` source routine. Synthetic cases check insertion into an empty entry, incrementing an existing quantity-4 stack, rejecting a matching stack at 99, and rejecting a full 96-entry inventory. The failure cases preserve records and skip the empty-slot scan where appropriate. The harness now passes 14 checks, and the full strict-warning runner passes all 33 C harnesses. These are source-only synthetic cases; authored tables, original ROM behavior, and equip/replace/swap transactions remain open.

## Empty-slot equipment equip fixture

Added `tools/inventory_equipment_equip_test.c` for `$82:F925` and `$82:F97D`, dispatching the actual `$82:FAD0`, `$82:FAF4`, `$82:FAA0`, `$82:FB94`, and `$82:F9B6` helper implementations as synthetic children. Thirty checks cover ordinary equip, old-item stack merge, free-slot return, direct swap at full inventory, shop replacement into empty/existing/free/full cases, and preservation on capacity failures. The full strict-warning runner passes all 34 C harnesses. Other computed callers and authored item records remain open.

## Equipment record cross-system census

Searched the pinned decomp source for the party-record equipment base `$66`. Added the Cave entry blue-item carry mutation, party save pack/unpack byte span, and battle attack consumer to the transfer report. The Cave helper scans six equipment entries for each of four active party IDs; a table match appends the packed item to the Cave carry list and replaces the record word with `$0200 | (ID & $01FF)` before the subsequent snapshot. The serialized save loop spans `$66..$85`, so only `$66..$71` is identified here as the six equipment words. Documentation-only; no test run. Computed/LLE writers and exact ROM-backed cases remain open.

## Clear-equipment and counter fixture

Added `tools/party_clear_equipment_test.c` to run `$82:FD15` against a synthetic party record and the source's actual packed-count increment. It checks all six slot clears and packed counter bytes for IDs 5, 9, 5, masked ID 7, and two empty slots. The empty slots increment ID-zero's low nibble; that literal source behavior is tested, while its gameplay intent remains unknown. The full strict-warning runner passes all 35 C harnesses.

## Packed-counter producer census

Joined every native-C direct use of `$82:FC97` with its input amount, item-ID source, and immediate mutation sequence: shop sale, inventory discard, equipment discard, clear-all equipment, and the gated Capsule-feed branch. The sale route is confirmed as feeding the shop's mode-3 stock count; other count producers still lack evidence for their visible purpose. Documentation-only; no test run.

## Packed-counter menu-clear address correction

Rechecked the 233-byte `$FF` fill against `src/menu/menu_main_dispatch.c` and the function index. It is the list-index-6 branch inside `MenuMainShortcut`, reached from `$82:A432` (`Lufia2MenuRunMainInput`) only after `$7E:057C` is nonzero and DP `$46` has bit `$20` set; the path calls `$82:80953B` before writing. A cross-file search shows this address is called `DEVELOPER_INPUT_ENABLED` in field developer controls and is also read by field-probe, field-session, world-map, player-controller, and capsule-menu paths; boot and screen setup zero it, and field developer controls toggle it. The main-menu local name `MAIN_MENU_SHORTCUTS` therefore does not establish a globally stable meaning. `$82:A4BE` is separately indexed as `Lufia2MenuDispatchMainSelection` and dispatches the selected item through the inline table. Corrected the report and storage ledger to distinguish these paths. This supersedes earlier work-log entries that attributed the fill to `$82:A4BE`; documentation-only, no test run.

## Packed-counter direct-address search bound

Repeated a symbol/literal search across the pinned decomp source and checked the USA listing. Seven source files contain the named/literal address, with the direct readers/writers and save-restore selector all accounted for in the report. Save-pack reaches the region through its save-buffer enum and shared copy helper; the USA listing contains seven explicit `$7FF080,X` instructions. This is a bounded census of named/literal accesses, not a proof against computed pointers, generic copies, or LLE paths; documentation-only, no test run.

## Capsule-feed counter gate join

Joined the `$82:C647` carry result to its exact branches: it is clear for item `$35` and a match in the selected Capsule's reversion-food table, and set otherwise. Only the carry-set route reaches the 16-bit item-record `$8000` test; its bit `$80` at record offset `+$0E` gates only the packed-count increment, since both outcomes continue into food-tier selection. A targeted source search found no other explicit consumer of item-record byte `+$0E`. Updated the Capsule feeding, item-record, item-flag, and packed-counter reports. Table meaning remains unknown; documentation-only, no test run.

## Shared `$7E:057C` input gate

Mapped direct reset/toggle sites and reader effects for `$7E:057C`. The source-named developer-controls toggle is driven by second-pad high bit `$20`; the gated main-menu route adds items/spells, credits gold, changes scene mode, and clears only the first 233 bytes of the packed-counter region. Capsule, field-probe, field-loop, player-controller, and world-map paths also read the byte. Added a dedicated cross-path report and links; retail input mapping and reachability remain unverified. Documentation-only; no test run.

## Enemy action decision pipeline boundary

Joined the enemy queue's randomized-priority pass, `$81:B1C9` per-battler script entry, bank-$96 selector-7 record offset/fallback `$85:EF20`, `$85:B452` VM, and the script VM's `$7F:F454/$7F:F456` action-request writers. This distinguishes scheduling from action choice and locates a data-driven script-to-action path without claiming the absent script/table contents or a complete AI policy. Updated the battle report and coverage; the `$7F:F5A6` enemy-row producer gap remains separate. Documentation-only; no test run.

## Battle target-action source-pointer boundary

Bound the direct recovered-C caller of `$85:CE6F` to `$85:CE21` and checked that caller's setup writes: it clears result records and sets work flags but does not assign DP `$B5..$B7`. Distinguished that inherited 136-byte source pointer from the 12-byte `$B8` action-record copy and the 12-byte `$B5` turn-record copy. Updated the target-action report and coverage; pointer ownership, actual data, and the action-to-record join remain unknown. Source/listing audit only; documentation-only, no test run.

## Battle VM action-request writer census

Searched all direct writes to `$7F:F454/$7F:F456` in pinned `battle_script.c` and joined them to the USA opcode/handler table. Fourteen script opcodes directly write action codes; the report records code, argument write/no-write, branch conditions, and byte/word width, including stale-argument paths. Authored occurrence and indirect/external writers remain outside this source census. Updated action-request report and coverage. Documentation-only; no test run.

## Battle request-to-dispatch consumer join

Joined script opcode `$01` at `$85:B53D` to `$81:A832`: the dispatcher saves the 136-byte action-work span, re-resolves the target mask, reads `$F454`, masks it to five bits, and indexes `$81:A867`; handler modules read `$F456` at path-dependent widths. The dispatcher switch alone does not reveal the authored table entries, so the complete type-to-handler mapping remains unknown. Updated action-request report and coverage; source only, no test run.

## Party action-type producer cross-check

Joined `battle_party_commands.c`, `battle_party_actions.c`, the WRAM record layout, and dispatcher offsets. Party action type/parameter staging at `$1B83/$1B85` is copied into selected action-record offsets `+6/+8`, which match dispatcher work fields `$F454/$F456`; the long-pointer destination connection remains unverified. Recorded source-defined party type values and parameter construction for attack, spell, item, IP, and defend, separately from menu command IDs and unknown `$81:A867` pointer-table values. Updated action-request report and coverage; documentation-only, no test run.

## Selected-party turn dispatch override

Followed the `$81:A79A` branch for `BATTLE_STATUS_TURN_SELECTED` (`$10`): it writes action type `$0F`, sets `route=false` (skipping `$85:CDD0`), leaves the previously cleared `$0A5B` target-request gate clear, and proceeds to `$81:A832`. This prevents equating party menu action constants with the later dispatch-table index. The `$81:A867` entry at index `$0F` and complete route semantics remain unverified. Updated action-request report and coverage; documentation-only, no test run.


## Archive-boundary recheck

Rechecked that the durable clone and all Lufia-specific work live under `projects/lufia2/` in the Walker repository. The archive tracks 88 research files, 43 tools/test sources, one unapplied patch, project index/status documents, and the `upstream/Lufia2SNESRecomp` submodule pointer; the initialized source is pinned at `8c0c315d036ce38f48c18c1c766c78c7082e180b`, with both direct submodules initialized. The separate workspace clone is the same clean revision. Compared every source file in `/workspace/scratch` with the archived tools: six exact matches, two final-blank-line-only differences, and one older `l2rooms_inventory.py`; no unique source or finding was missing. Updated the handover boundary note. Documentation-only; no tests or runtime checks.


## Party-stat display cross-check

Followed the `$82:E4D5` shop-party renderer in `menu_screen.c`: for each selected party member it starts at record offset `$29` and reads seven 16-bit values in sequence through `$35`. This joins all seven derived totals to a visible numeric-stat consumer while preserving the unresolved label semantics; no unsupported Attack/Defense/etc. names were added. Updated the stat report, coverage ledger, and project state. Source-only documentation; no test run.


## Capsule-to-party derived-stat join

Crossed `capsule_stat_callers.c`, `capsule_stat_growth.c`, WRAM offsets, and `party/stats.c`. Capsule rebuild points the common routine at `$7E:10DF`, clears primary/secondary modifier fields, writes six base-plus-growth values at `$51,$55,$57,$59,$5B,$5D`, then invokes `$81:F4D5`. These feed shared derived outputs `$25,$2D,$2F,$31,$33,$35`; `$53` is not written by this six-stat builder and the value of Capsule output `$27` is left unresolved. Updated capsule and party stat reports, coverage, and project state. Documentation-only; no test run.


## Ancient Cave RNG counter reset boundary

Searched the named NMI frame-counter consumers and writes. The main NMI restore increments DP `$40`; alternate-display fade/strip phases reset it; battle entry's `ClearBattleWorkArea` also writes `STZ DP+$40`. That is the same NMI byte only when D=0, which is not established by that helper itself. Added this conditional reset boundary to the Cave floor-entry RNG report, coverage, and project state; no ROM/runtime state was inferred. Documentation-only; no tests run.


## Battle caller direct-page join

Joined both battle routes to `$81:8821`. The world-map caller enters with D=0 but runs `$86:9DD6`/`$86:D32D` through a wrapper that does not recheck D. The field-player route is `$83:C1CC` → `$83:83E0` → `$83:83EB` → `$83:845B` → `$83:8474`; the player standard-update and field wrappers do not establish or check D. `BattleBeginSession` clears DP+$40, but an NMI-counter reset is confirmed only if D=0 at battle entry. Updated the Ancient Cave report, coverage, and state to keep this boundary explicit. Documentation-only; no tests run.

## Dynamic field direct-page metadata

Checked the `$83:C1B4` function metadata: it explicitly marks DP/DB dynamic and says children preserve live boundaries. Added that evidence to the field-battle/Cave RNG boundary so the field path is not described as having a default D=0. A specific battle call's D value and actual `$7E:0040` alias remain unverified. Documentation-only; no tests run.

## Archive checkpoint recorded

Confirmed the latest report commit `e10ffbe` exists on the remote `codex/lufia2-battle-opcode-table` branch in `Gravarium/Arcanorum-worker`, with PR #34 open. Added that location and the latest direct-page finding to `HANDOVER.md`. The durable report/tool archive and pinned upstream submodule remain under `projects/lufia2/`; no commercial ROM is present in this workspace. Documentation-only; no tests run.

## Unannotated event handler targets

Joined the 17 enum constants with no byte-ID comments to their pinned handler addresses and native dispatcher families. Fourteen are explicitly routed by `EventScriptOpcode` to region, area, copy-record, party-refresh, or scene-control helpers; three enter through its actor/object fallback and are selected in `Lufia2EventActorOpcode`. Added a dedicated inventory and cross-linked it in the event coverage and README. Handler target addresses do not reveal script byte IDs; the `$80:E5A4` ROM pointer payload and authored script reachability remain unknown. Source-only documentation; no test run.

## Save party cursor ledger

Followed `$85:CA22` pack and `$85:C754` unpack X movement. Each of seven party records consumes exactly `$3D` bytes, with source-group ranges from raw HP/MP/experience/equipment/saved bytes through the six-bit groups, three-byte tail, level, stat accumulators and high-pair bytes. Absolute payload-relative ranges are `$01F4..$0230`, then stride `$3D` through `$0362..$039E`; they agree with the existing 427-byte total. Updated the save report and persistence coverage. Semantic field names and the checksum-covered `$0411..$0434` gap remain open; source-only documentation, no test run.

## Save codec bit-lane mapping

Derived the exact four-to-three-byte six-bit group equations and inverse, the three transposed stat bit lanes, the seven equipment-bit positions, high-pair slices and status bits 0/2 from the paired pack/unpack source. One algebra check found and corrected the status byte's LSR carry contribution; follow-up checks pass for all 16,777,216 six-bit group tuples, 256 status bytes, 256 valid two-bit high-pair tuples, and 128 equipment-bit masks. These are mathematical checks of the documented transform, not executions against ROM bytes or the decomp routines. The eighth TDC-derived lane bit, direct-page call value, and high-pair source range assumptions remain open.

## Save codec direct-page callers

Joined `$80:90C9` save callers in the USA listing and pinned source. The field-diagnostics route at `$85:83CA` is reached with D=0 because its entry and each service-call return check D; the ordinary save-menu caller at `$82:EB61` has no entry-D contract in the inspected metadata/call trace. Pack and restore wrappers declare M/X widths only and do not initialize D locally. Updated the save report and persistence coverage; the normal menu save/load D value remains unresolved, and the diagnostic D=0 result is caller-specific. Documentation-only; no ROM/runtime test.

## Save-menu parent boundary

Followed the ordinary menu save caller through `$82:E95D` → `$82:EAF4` → `$82:EB61`. These three wrappers and `$80:90C9` impose M/X entry conditions but make no local D assignment. The initial D and state after nested children remain uncontracted; no D=0 conclusion was added. This tightens the evidence boundary only; source-only documentation, no runtime test.

## Battle outcome call contexts

Cross-referenced `$85:93B7` into the pinned main-loop, turn execution, and action-presentation callers. It runs at loop entry, after a prepared turn action (carry stops queue consumption), and at one presentation checkpoint (carry hands off to result setup). Documented that carry-clear means both sides retain a non-null record without status bit `$04`; carry-set writes result 0 for no eligible enemy or result 1 for no eligible party and clears party statuses. Updated the battle report and coverage. Meaning of the control-bit `$80` test, other exit causes, and result labels remain unknown. Source-only trace; no ROM/runtime validation.


## Battle finished-bit propagation

Resolved the `$80` control-byte operation in `$85:93B7`: `OpTestBits(..., set=1)` is TSB, so it sets `BATTLE_CONTROL_FINISHED`. Joined that write to `BattleRunFrame`, which clears mode bits `$01/$02` while finished and returns `BATTLE_FRAME_FINISHED` after frame/turn processing; `BattleFinishMainLoop`'s result-zero continuation is also recorded. Corrected the earlier wording that described `$80` as a test. Result labels and downstream child behavior remain unknown. Source-only trace, no ROM/runtime test.

## Battle result-zero follow-through

Followed the `$81:88F4` result-byte branch through `BattleFinishMainLoop`, the optional transition `$85:E7BC`, and `$81:D9E1`. Result 0 enters the reward/report routine, which performs party and Capsule experience, gold and item-reward processing; nonzero skips that routine. The transition is gated by its enable byte. This aligns result 0 with the source's no-enemy-remaining branch but does not assign localized win/loss labels or close exceptional routes. Updated the battle report and coverage. Source-only trace, no ROM/runtime check.


## Battle reward music request

Resolved the `$80:93FE` child in the result-zero finalizer as `Lufia2PlaySong`. The preceding `LDA #29` means this route requests song value 29 after the optional transition and before `$81:D9E1`. The authored song name/resource bytes are not available, so no track label is inferred. Updated the battle result trace and coverage; source-only, no audio/runtime validation.


## Battle reward-scaling gate

Replaced the vague “battle-state bit” note with the exact source predicate in `$81:D9E1`: `(WRAM $7E:0B51 & $03) != 0` gates independent EXP/gold scaling. The 24-bit values double once, double again only if the first shift does not carry, and clamp. Cross-referenced existing `$0B51` save/session writers and readers; byte meaning and the value at all battle-result call sites remain unresolved. Updated the reward report and coverage; no ROM/runtime check.


## Corrected empty-slot destination split

Rechecked `$83:AD80` against the four-slot index domain and found the previous note incorrectly treated `$02` as clear for all values `$00..$03`. The exact test is mask `$02`: indices `$00/$01` select map `$03`; `$02/$03` select map `$68`; both share parameter 2 and destination-X selector 3. Corrected the save/session and startup reports plus coverage. The map names and reason for the split remain unknown. Source-only correction; no ROM/runtime validation.


## Empty-slot destination to L2RD metadata join

Cross-joined the corrected source routes with the host runtime-ID conversion (`key = runtime ID - 1`). Runtime maps `$03` and `$68` select L2RD keys `$02` and `$67`; both rows exist, with dimensions 48×50 / 16 patches and 50×50 / 45 patches. This is metadata inventory only, not a ROM map identity or complete map reconstruction. Added the join to the world/map report and coverage. No ROM/runtime validation.

## `$7E:0B51` cross-system census

Joined the startup clear, title/field save-menu writers, field-session checks, alternate-display SRAM-flag consumer and battle reward gate. On the direct title empty-slot path, the stored slot index routes 0/1 to map `$03`, 2/3 to `$68`, and values 1–3 also satisfy the later EXP/gold scaling predicate. This is a dataflow fact, not a named game mode; the low-byte meaning and all indirect/runtime writes remain open. Added the census to save/session coverage and cross-linked existing battle/world findings. Source-only; no ROM/runtime check.


## `$0B51` alternate-scene consumer context

Followed the alternate-display consumer of `$0B51` to its caller: the `RunAlternateScene` call at `$80:BACE` and text-command case `$80:BAC9` / child call site `$80:BAD1` both reach `$8E:B2EE`, and the display routine updates SRAM `$70:0000` before loading its display resource. Mask `$02` gates the update; bit 0 chooses the source-level flag swap between `$04` and `$08`. Labels and full flag semantics remain unknown. Extended the save/session cross-system census; source-only, no ROM/runtime check.

## SRAM header to object-kind slot trace

Joined the alternate-display SRAM writer to title-selection and save-file consumers. Bits `$02/$03` of `$700000` are shifted/masked into `$7E:1559`; the memory map identifies `$1559` as the base of a 32-slot field object-kind array, which `$83:C6AA` scans for object parameter kind matches. Bits 0/1 are independently used as the slot index, and the save writer persists the header low nibble in save-record byte 0. This confirms data movement only; authored meaning, visible label, and survival through every scene rebuild remain open. Updated save/session coverage. Source-only, no ROM/runtime check.

## SRAM slot-base and fixed-header distinction

Traced `$80:91D3` through its `XBA`/16-bit shift sequence: file index 0–3 becomes X `$0000/$0800/$1000/$1800` in bank `$70`, matching the four 2-KiB records. Joined resolved-slot readers/clear/probe to fixed `$70:0000` title-selection and write-source accesses. `$70:0000` is slot 0's first header byte; writes for slots 1–3 copy its low nibble to the selected record, while clear writes `$F0` at the resolved slot base. Added the address table and caveat to the save report, project state, and coverage. Source-only; no ROM or SRAM fixture.

## Fixed SRAM header writer census

Completed a direct-constant-address census for `$70:0000`: normal save-selection and existing-slot load paths replace bits 0/1; the alternate-display path conditionally changes bits 2/3; a field diagnostics controller performs a separate low-bit update with ordinary retail reachability unproven; boot's SRAM-presence check saves, temporarily zeroes, and conditionally restores the byte; erase clears the full 8-KiB SRAM span and validation writes `$F0` at each resolved record header. The save writer reads this fixed byte and copies its low nibble to the selected record. Updated save-flow report, coverage, and project state. No runtime, hardware-failure, or SRAM-file test was performed; computed aliases remain outside the direct-reference census.

## `$1559` title-to-field lifetime

Followed SRAM bits `$02/$03` through title selection into `$7E:1559` and into `Lufia2SavePrepareSlotDisplay`: title mode `$1558=0` sets the initial cursor row to value+1 and indexes the save-window-style table by value*2. Followed the selected new-session path through `StartSessionMap` → `$83:85DC` (`Lufia2FieldReloadMap`) → `$83:A76D` (`Lufia2FieldRebuildSceneActors`); the rebuild visits all 32 slots and `PrepareSceneObject` writes `$FF` to `$1559+X` unconditionally. The stored title value therefore serves the save UI and is overwritten in slot 0 before the field loop on this path. Added the call/order trace and limits to save report, coverage, and project state. No ROM/runtime validation; style-table contents remain unavailable.


## Save-window style-table listing gap

Checked the USA listing around `Lufia2SavePrepareSlotDisplay`: it contains the indexed read `LDA $82EFAF,X` and then resumes at `org $82EFB5`, leaving `$82:EF AF..EF B4` unrepresented. The mapped caller makes X the two-bit value times two and applies no range clamp. The six-byte gap could hold three words, but no bytes are supplied, and value 3 would read from `$82:EF B5`; authored value reachability and actual table data remain unknown. Updated the save report, state, and coverage with the gap and hypothesis separated.


## First-run INI template and reset scope

Re-read `EnsureDefaultConfig` / `EnsureDefaultPlatformConfig` and documented their exact compiled first-run values by section. Existing files return before open/write, so this path is creation-on-absence, not an in-program settings reset. Confirmed the template's default `Reset = Ctrl+r` is the console snapshot reset, which preserves SRAM and does not rewrite either INI. Replaced the stale “Next verification” note after verifying that parser, migration, write-side, and reset traces are already recorded below/in the linked save report. Remaining limits are actual-user-file behavior and fault-injection. Updated host report, project state, and coverage; no files outside the project archive were touched and no runtime test was run.


## Lufia CLI config-path boundary

Compared the generic runner `ParseConfigFile(filename)` comment with Lufia's actual `src/main.c` path. Lufia calls `ParseConfigFile("config.ini")` and its own argument loop only handles `--launcher`, help, and one non-switch positional ROM path; it does not forward `--config` or supply an alternate filename to local readers. A separated `--config other.ini` leaves `other.ini` as the positional ROM candidate, while `--config=other.ini` is skipped and the default config remains selected. Corrected the generic-parser report boundary and coverage; no CLI runtime test or config file fixture was present.

## Event opcode table evidence boundary recheck

Rechecked the 17 event handler constants without byte-ID comments against the pinned USA assembly listing and the complete decomp metadata/docs/source tree. `recomp/program/usa.asm:8066` contains the indirect `JMP ($E5A4,X)` instruction, while the source computes `opcode * 2` and reads the indexed 16-bit handler from bank `$80`; neither the listing nor the checked-in source tree provides the raw table payload. Updated [the bounded event report](research/event-opcode-unannotated-handler-routing.md) with the exact source/listing locations and reproducible searches. The handler addresses/routes remain confirmed source facts; all 17 script byte IDs and authored reachability remain unknown. No ROM bytes or runtime data were read.

## Refreshed archive harness validation

On 2026-12-30, configured and built `lufia2_decomp` from the archived submodule, refreshed the full host executable build successfully, compiled and passed all 35 strict-warning C synthetic harnesses, and passed all 23 Python utility tests. `file` identified the host as x86-64 ELF and `ldd` reported no missing libraries. CTest exited successfully but reported no registered tests. Build artifacts remain in ignored workspace build directories. This confirms the current source/tool baseline only; no ROM or gameplay runtime was exercised. Exact commands and limits are in [SOURCE_BASIS.md](SOURCE_BASIS.md).

## Text data export pipeline inventory

Inspected the pinned text export code and its root-address JSON. The `collect(image)` export walks declared fixed/pointer tables (766 name records and 419 label/text records), description pointers, 112 unique US menu roots with indirect string pointers, map names, and scene indices 0–241 with data-dependent runs and dictionary references. The JSON stores address/kind metadata only; visible text bytes are read from the extracted `gamedata` image. The first-start extraction workflow is documented upstream, but no ROM or `gamedata`/language data file exists in this workspace, so no script text was exported or attributed to a concrete NPC. Added the evidence-bounded report and README/project-state links.

## First-start ROM and L2GD export contract

Traced `LoadGameImage` through `LoadVerifiedRom`, US shrine-graphics repair, `Lufia2GameDataExport`, and the six-file reload path. Recorded supported image lengths, the source allowlisted US SHA-1 (without claiming a local digest), copier-header handling, L2GD validation rules, and exact run counts/payload/serialized sizes decoded from `kGameDataRuns`. Added a small parser and regression tests that verify packed type/length decoding, type bounds and total image length. No ROM data was present or consumed.

Ran the new packed-run inventory against the pinned layout: 1,237 runs cover exactly `0x2804C8` bytes, and per-type byte totals match the report. The expanded Python suite passes all 26 tests, including the three new packed-run parser cases.

## Event opcode candidate domain from packed table run

Crossed the event dispatcher base `$80:E5A4` with the LoROM image-offset formula and the packed game-data run map. The address lands at image offset `$65A4` inside type-6 `tables.dat` run 87 (`$659E..$6722`); its remaining span is `$17E` bytes, 191 word slots. The 174 comment-annotated IDs leave 17 holes in the inferred `$00..$BE` domain: `$06,$0B,$0E,$1A,$1F,$7A,$8C..$92,$A8,$B9,$BB,$BE`. Their count matches the 17 handler constants without byte comments, but that does not prove which target each slot holds. Added an inventory tool plus five unit tests and updated event report/coverage. The raw pointer words and reachable authored scripts remain unverified.

The expanded Python suite now passes all 31 tests, including five candidate-span parsing and bounds cases.

## Follow-slot writer census

Closed the source-side follow-trail trace in [the party/actor capacity report](research/party-field-actor-and-battle-roster-capacities.md). The five-byte `$09A1..$09A5` queue is filled from the current actor's `$7FE466` action latch on a gated tile-step completion; source-wide search found three direct latch writers (primary-action byte, operand-derived byte, and constant `$1C`). The queue stores the marked action value but not the originating actor slot/member ID. Party IDs remain in their separate four-entry-plus-terminator array. Authored actor populations and action meanings still need bank-$87 records or runtime evidence. Documentation-only; no tests or runtime were run.

## Archive consolidation recheck

Recounted the authoritative `projects/lufia2/` archive and reconciled it with the older figures in `HANDOVER.md`: 90 research files, 47 tool/test files, one patch, seven top-level project records, and the pinned upstream submodule. Compared the two materialized upstream checkouts: both are at `8c0c315d036ce38f48c18c1c766c78c7082e180b`, clean, and have identical hashes for their 1,133 tracked path names. No `.sfc`/`.smc` exists under `/workspace`. Updated the handover inventory so the project boundary and missing ROM input are explicit. Documentation-only; no tests or runtime were run.

## Capsule form-state raw-index trace

Mapped the state-byte writers at `$82:E7AA`, `$82:C2FD`, `$82:C352`, and `$82:CC58` against the consumers `$82:C515/$82:C53A`. New selection writes state 1; reset maps each entry to 0/1; set-all clears the seven entries; successful special evolution ORs `$08`, while reversion clears it with `AND $07`. Both refresh consumers index `$8E:E485` with the raw byte, so the state-1 evolution path reaches index 9 at `$8E:E48E`, four bytes into the next named table at `$8E:E48A`. The direct-reference census does not exclude generic save/WRAM-copy writers. The intentional-overlap question remains open without original bytes. Added three warnings-as-errors synthetic checks for raw index 9; a fresh decomp-library build and the complete Capsule harness pass, now 244 checks. Updated the Capsule report, README, coverage, and project state; no ROM/runtime was used.

## Capsule turn/action record separation

Joined `$81:890A` turn consumption to `$85:CDAA` turn-record load, `$81:A79A` action preparation, the `$10` Capsule branch through `$85:CDD0`, and the final `$7F:F456` 16-bit parameter read. The two loaders select records separately and use DP pointers `$B5` and `$B8`; queue marker/priority does not provide the Capsule parameter. Updated the Capsule routing report, coverage, and project state. The original pointer words, record bytes, producer provenance, and reachable parameter range remain unknown. Static source trace only; no test or runtime was needed for this documentation change.

## Full host build and harness recheck

Refreshed the cached full host executable with `cmake --build build/audit-linux-runtime-gl --parallel 3`; it succeeded. `file` reports an x86-64 ELF, and `ldd` found no missing libraries. The aggregate strict-warning runner passed all 35 C harnesses, including 244 Capsule resume checks; Python unittest discovery passed all 31 tests. CTest exited 0 with no registered tests. A fresh ordinary configure failed on SDL's missing X11/Wayland development dependencies; the SDL console-mode retry got past that but failed at the pinned root's forced OpenGL target because development headers/link-time libraries are absent. The successfully refreshed cache was configured earlier with explicit installed versioned OpenGL runtime-library hints. Updated `SOURCE_BASIS.md` and the test/build coverage row. These builds and synthetic tests do not use the ROM or validate gameplay parity.

## Battle item-list raw record consumers

Confirmed the `$81:BF3F` battle item-command builder loads records through `$81:F1C5`, then emits raw record bytes `+$10` before the name and `+$0F` after quantity/unit output to `$2118` (`SNES_WMDATA`); byte `+$0D` supplies a high-bit gate for the first stream byte. Updated the item-record report, coverage, and project state. The PPU stream's visual interpretation and field semantics remain unknown because the authored item bytes and decoded tilemap are unavailable. Documentation-only; no tests or runtime were run.

## Battle item action record consumers

Extended the source consumer census from the item-list builder into battle action handling. `RunItemAction` loads the record, routes byte `+$30` into battle effect state, and selects word `+$16` only when word `+$18` is zero before message construction. The alternate item-parameter route in `$81:AE0F` reads and shifts `+$30` before effect playback. Updated the item-record report, coverage, and project state; item table values, message contents, and effect mappings remain unknown. Documentation-only; no tests or runtime were run.

## Item attack-message record consumer

Traced the remaining battle attack message word at item-record offset `+$1A`: `$81:A8A8` reads it after the staged item load, uses an actor-dependent bank-$85 fallback when it is zero, and repeats the read after loading a nonzero target-record item ID. Added the source paths to the item-record report and synchronized coverage/project state. No message bytes or authored item values were available. Documentation-only; no tests or runtime were run.

## Item record decoder fixture

Added `tools/item_record_loader_test.c` against the pinned `$81:F1C5` implementation. It supplies a synthetic bank-$96 pointer/record, bank-$9E name, and the SNES `$80..$BF:$0000..$1FFF` low-WRAM mirror. Twenty checks verify name copy/termination, all nine direct bytes, one active word in each mask byte, sparse mask slots, and native little-endian word order. The first run exposed a fixture issue: the simple test bus lacked the low-WRAM mirror, so decoder stores appeared missing; the bus was corrected to model the address mirror and the full runner then passed all 36 C harnesses. Updated README, coverage, project state, and item-record report links. Fixtures are synthetic; no ROM data or runtime parity is claimed.

## Item record upper-slot retained bytes

Extended the loader fixture with a dense 32-word load followed by a zero-mask reload. The harness confirms the fixed clear `$0B77..$0BAC` covers optional slots 0–15 (`$0B8D..$0BAC`) but not slots 16–31 (starting `$0BAD`); because a clear mask skips stores, those upper slots retain their previous bytes. The strict-warning runner passes all 36 C harnesses; the item loader now has 84 checks. Updated the report, README, coverage, and project state. The consequence is still unknown until consumers are joined to the mask gates; no ROM data was used.

## Upper item-slot consumer boundary

Completed a source-wide `WRAM_RECORD_BUFFER` consumer census for the stale upper-slot question. The highest fixed item consumer found in checked decomp C is `+$34` in `menu_description.c`, where the word becomes a secondary-description ID used through bank-$84 table `$84:8F10`; this is optional slot 15 and lies within the clear span. Other dynamic accesses are bounded to the item name or six battle-IP words, and the equipment modifier loop stays below `+$2C`. No checked decomp C consumer reads optional slots 16–31 (`+$36..+$54`), so the retained bytes have no named consumer in this source checkout. Updated the item report, coverage, and project state. Native-listing-only paths and runtime reachability remain open; no ROM data was used.

## Item icon field cross-consumer

Cross-checked the root port's name-rendering code in addition to the battle item-list path. `MenuItemName` at `$80:8B73` loads `$0B87`, named `ITEM_ICON`, and writes it to the low byte of an output tile; this is item record `+$10`, which `$81:BF3F` also forwards to the battle PPU stream before the item name. Updated the item-record report, coverage, and project state. The source supports an icon/tile role, while authored icon IDs and original graphics remain unavailable; no ROM data was used.

## Encounter record dataflow and row layout

Extended the battle encounter trace from dispatch into record selection and consumers. Field generation accepts slots `$00..$1F`; normal maps select a base through `$97:B9AC + 2*map_id`, then read the slot's encounter-index byte, while Ancient Cave map `$F0` reads `$7F:F966 + slot`. The encounter index selects four words at `$97:BE93 + 8*index`, then source code expands/shuffles groups and writes six enemy keys, one packed group-flag byte, and three zero bytes into a 10-byte field record. Corrected the encounter table bank from `$81` to `$97` based on the loader's DB setup. The separate source-`$FF` route indexes `$97:C53D` and consumes six group keys, six coordinate pairs, one skipped byte, experience/gold words, and three control bytes. Updated the battle report and project state; table values, row names, and player-facing meanings remain unavailable. Documentation-only; no tests or runtime were run.

## Field encounter selector fixture

Added `tools/field_encounter_selection_test.c` around the source-defined `$81:8351` selector. The synthetic bus models the low-WRAM and I/O mirrors plus the multiplier registers. Twenty-two checks cover a normal map's pointer-base-plus-slot lookup, Ancient Cave's direct `$7F:F966` table, slots 3 and 31, the slot-times-10 product passed as X, child bank/index/frame, caller-state restoration, and rejection of slot `$20`. The complete strict-warning C runner passes all 37 C harnesses. Updated README, coverage, and project state. The table bytes are controlled fixtures; no ROM/runtime claim is made.

## Special battle encounter synthetic row test

Added `tools/battle_special_encounter_test.c` for the `$81:81E6` source-`$FF` route. A controlled `$97:C53D` pointer and row check the six group keys, interleaved coordinate pairs, `$FF` skips, count writes, 16-bit rewards, trailing bytes, battle background/result, child-call counts, and caller state. Sixteen checks pass. The aggregate strict-warning runner now passes 38 C harnesses. Fixture bytes are synthetic and do not identify authored encounters; native values, data-table meanings, and runtime parity remain open. Updated the battle report, coverage, README, and project state.

## Special encounter control-byte consumer follow-up

Followed `$11DE/$11E0/$11E7` from the row loader through setup and battle loop consumers. Setup ordering shows `$11E0` is read by `BattleApplyScenario` after encounter loading: values 1 and 2 apply fixed party layouts; 3 sets an encounter flag. `$11E7` is read as battle mode/finished bits, while `$11DE` nonzero affects special-party presentation/effect-sound paths. Added context-alias caveats for world scene/player uses. Authored bytes and runtime-selected branches remain unknown. Updated battle report, coverage, and project state; this source-only pass needed no test changes.

## Encounter dimension child reconstruction in fixture

Replaced the special encounter test's fixed dimension child return with calls to the actual `$81:FBC6` and `$81:FB8E` source routines. Synthetic lookup tables now exercise group-key → `$96:85C0` → `$96:85CF` sprite-word lookup and sprite-word-minus-one → `$97:CA64` packed `$1F1F` dimension lookup. Assertions verify per-slot widths/heights and that `$FF` group slots remain untouched. The aggregate runner passes all 38 harnesses; no authored lookup bytes or ROM behavior are claimed. Updated the battle report and current test count.

## Special-row scenario consumer test

Extended the special encounter harness through the actual `BattleApplyScenario` consumer. A synthetic row selector 2 validates the fixed slots, pointer assignments and saved-member fields; selector 3 validates the encounter-flag write. The harness is now 19 checks and calls actual lookup and scenario routines. All 38 strict-warning harnesses pass. These bytes are fixtures, not a claim about retail scenario IDs. Updated the battle report, coverage and project state.

## Field battle return transition harness

Added `tools/field_battle_return_test.c` around `$83:83EB`. Its child recorder checks return-call ordering for result 0, verifies non-`$FF` sources rescan actor contact while source `$FF` skips that child, and confirms all result-0 cases proceed to `$80:E722` with event-list selector `$000C` (entry 6). Result 1 checks the `$F0` Ancient Cave defeat child and normal-map `$83:ACEF` handoff. A synthetic bus clears the fade flag on read to model asynchronous completion; no timing, visual or ROM parity claim. Twenty-eight assertions pass; all 39 aggregate C harnesses pass. Updated README, battle report, coverage and project state.

## Battle return into event-start sentinel

Extended `field_battle_return_test.c` so its `$80:E722` child runs the actual `Lufia2FieldStartEvent` source routine. A synthetic event-base bank `$FF` takes the no-event-block return at `$80:E72A` without allocating a timer slot. The harness now passes 28 assertions across the same battle-result/source cases; event table payloads remain unavailable. Aggregate strict-warning runner passes all 39 harnesses. Updated battle report, coverage and project state.

## Field event list-start harness

Added `tools/field_event_start_list_test.c` for `$80:E722`/`Lufia2FieldStartEvent`. A synthetic map event block with base `$90:$9000` follows X=0 and Y=`$0C` to key 6 and relative script pointer `$90:$9200`; eight checks cover slot timer/pointer/bank, key and D-derived bits, probe-context copies, stack/bank restoration, and a missing-key `$FF` terminator that allocates no slot. The fixtures are synthetic and do not claim any map's authored event layout or script. Updated event VM report, README, coverage and project state. The aggregate runner now passes 40 C harnesses.

## Event-slot allocator boundary

Extended `field_event_start_list_test.c` with a later available slot whose timer byte is nonzero but bit 7 clear, and with all eight timer bytes armed. The routine selects the first nonnegative timer; after slot 7 it resets X to 0 and allocates there rather than returning a full-capacity error. Ten harness checks pass. This is confirmed source behavior under synthetic slot states; reachability and overwrite consequences remain open. Updated the event VM report, coverage and project state. The aggregate runner remains at 40 passing harnesses.

## Event opcode-63 full-slot ordering

Added `tools/event_active_slot_start_end_test.c` to execute actual `$80:CC42` event dispatch for opcode `$63` with all eight event timers marked active. The handler attempts a new event start before disarming its current slot. With current slot 0, the event's new pointer is stored in slot 0 and its timer is then cleared; with current slot 3, slot 0 remains armed and slot 3 is cleared. Ten checks pass. This confirms source ordering under synthetic occupancy only; authored opcode occurrence and ordinary-play reachability remain open. The aggregate runner passes 41 C harnesses. Updated README, event VM report, coverage and project state.

## Full event timer tick dispatch harness

Added `tools/event_timer_tick_dispatch_test.c` to exercise the full `Lufia2FieldEventTimerTick` path with two controlled due slots. The scripts and bank-$90 pointers are synthetic; both scripts contain only opcode `$00` mapped to the source `$80:CC42` end handler. A recording 24-bit bus verifies the order slot 0 `$81→$80`, slot 0 end `$80→$00`, then the corresponding two writes for slot 1. The call returns at `$80:CC25`, both slots are disarmed, and stack state is restored. Ten assertions pass. This proves same-tick multi-slot execution for this source fixture, not authored ROM reachability or frame cadence. Updated the event VM report, README and coverage index.

## Workspace-wide verification follow-up

Ran the aggregate strict-warning C runner after adding the event tick harness: all 41 C harnesses and the resource-codec smoke program passed. Python tool tests passed 31/31. Tried a fresh Release configure of the full PC port in `/tmp/lufia2-pc-build`: native static analysis completed for 34 roots (1,552 exact variants, 100,980 edges); code generation published nine banks with 1,543 exact AOT variants and nine LLE variants. Full configure then failed at the pinned renderer's `find_package(OpenGL REQUIRED)` because this container has no OpenGL development libraries/headers. The root `CMakeLists.txt` forces `SNESRECOMP_PLATFORM_ENABLE_OPENGL=ON`, so SDL's console-only mode cannot bypass it. This documents the fresh-configure dependency failure only; the later cached-build recheck is recorded below. Recorded this distinction in `PROJECT_STATE.md`.

## Cached PC build recheck and analyzer input provenance

After finding the preconfigured `build/audit-linux-runtime-gl` tree in the archive workspace, reran `cmake --build build/audit-linux-runtime-gl --parallel 3`; it completed successfully and the existing `Lufia2Recomp` executable is an x86-64 ELF with no unresolved shared libraries. This corrects the fresh-configure-only conclusion: fresh configuration still stops on missing OpenGL development files, but the cached host build is buildable here. Verified the `/tmp` analyzer image provenance: `Lufia2Program.cmake` invokes `scripts/program_listing.py` on `recomp/program/usa.asm`; the script docstring and output logic establish that it assembles code while graphics, text, maps and sound stay zero-filled. Therefore the successful native analysis is based on the checked-in code listing, not a commercial ROM image. No gameplay runtime was exercised.

## Menu party capacity and mutation harness

Added `tools/party_menu_membership_capacity_test.c` around the source implementations of `Lufia2PartyAddMenuMember`, `Lufia2PartyRemoveMenuMember`, and `Lufia2PartyPointers`. Its 27 assertions verify four successful inserts and record-pointer lookups, duplicate and fifth-member rejection, middle removal with compaction/pointer rebuild, and the routine's final-member guard (the sole remaining ID/count/pointer stay unchanged on rejection). All fixture IDs and pointer-table values are synthetic. Updated the membership report, README, coverage index, and project state.

## Capsule growth arithmetic harness

Added `tools/capsule_stat_growth_test.c` for `$82:D31C`. Source tracing shows each counter uses `counter >> 4` as its growth-table group and compares that group with the selected form before applying zero, one, or two sequential right shifts to the byte rate. The routine accumulates in a 16-bit direct-page sum and stores the result after four right shifts. A synthetic reference model checks six stat rows × four forms × levels 1–99; all 9,504 assertions across 2,376 combinations pass. This does not supply original rates or establish the authored growth curves. Updated the Capsule report, README, coverage index, and project state.

## Capsule experience-threshold harness

Added `tools/capsule_experience_threshold_test.c` for `$82:D1B0/$82:D166`. A synthetic 24-bit bus models the Mode 7 multiplier registers and compares the source routines against a width-aware recurrence at 16 selected levels under two fixture factors. All 128 assertions pass, including the direct 98+ cap and an extreme synthetic factor case where the 24-bit accumulator wraps before the source cap comparison. The original factor table is unavailable, so no retail threshold or reachable-wrap claim is made. Updated the Capsule report, README, coverage, and project state. The aggregate strict-warning runner passes 44 C harnesses plus the resource-codec smoke program.

## Capsule experience-range integration check

Extended `capsule_experience_threshold_test.c` to call `Lufia2CapsuleExperienceRange` at 10 selected levels under both fixture factors. The 20 cases verify the previous threshold is copied to `$113E`, the current threshold is left at `$1141`, level 1 starts from zero, and the work level and stack are restored. The combined harness now passes 228 assertions; the aggregate runner still passes all 44 C harnesses plus the resource-codec smoke program. These cases test source behavior with synthetic factor bytes only; retail thresholds remain unknown.

## Capsule level-up and saved-field boundary checks

Traced the shared `$113E..$1140` field through Capsule load/save, the menu experience-range helper, and `$82:CD83`. Saved experience is loaded/stored at `$113E`; the range helper can instead place the previous-level threshold there, while `$1141` receives the next threshold. The level-up routine subtracts `$1141` from `$113E`: carry clear saves and returns carry set, while carry set increments the level and returns carry clear; level 99 bypasses the comparison and saves. Extended the synthetic harness with below-threshold, exact-threshold, above-threshold, and max-level cases. It verifies carry/level branches and the saved level, 24-bit experience, and five stat bytes on the save path. All 258 harness assertions and all 44 aggregate C harnesses plus codec smoke pass. The data values and stat tables remain synthetic; no ROM/runtime claim is made.

## Host reset and persistence test-seam inventory

Checked the pinned platform CMake test block and root targets for isolated reset/config tests. The platform option defaults off; its registered smokes cover policy, ROM verification, margin packing, presentation/VSync/timing/continuity, and Mode 7, but no snapshot or INI fault path. `ResetConsole` is static in `src/main.c`, reads process globals, and directly invokes the snapshot loader; the pinned source exposes no injected loader or file-I/O callback there. Recorded that deterministic failure injection would require a separate harness or source seam, so allocation, corrupt/partial snapshot, and short-write outcomes remain unverified. No fault injection was run against the desktop executable.

## Arek/Daos opaque-asset string scan

Added `tools/scan_arek_binary_assets.py` for repeatable raw ASCII searches of selected opaque project asset files. Against the pinned upstream subtree it scanned 22 files (3,506,133 bytes) and found no raw `arek`, `arec`, or `daos` byte strings. The report now records the command and explicitly limits this result: BPS payloads, encoded text, numeric script IDs, and image pixels are not decoded by this check. No ROM/runtime conclusion is added.

## Shrine resource and event index domains

Cross-checked the Arek/Daos asset identifiers against the map-install and event-base consumers. Normal event bases use `map_id * 3` at `$8F:8000`; primary field map resources use `map_id * 3 + $3F`, with a separate optional second-section resource lookup. For example, map `$4D` selects primary resource `$126`, and map `$4E` selects `$129`. The `0x126–0x12A` shrine identifiers are not direct map IDs and cannot be searched as event-table indices. Added this boundary and required ROM crosswalk evidence to the Arek/Daos inventory; no per-map shrine trigger or character content is inferred.

Added `tools/rom_map_event_index.py` to make the pending ROM crosswalk reproducible. It reads event-base rows, map parameters, header pointer rows, the source-defined primary resource ID and optional second-section fields, and emits JSON including the image SHA-256 and whether it matches the intended reference embedded in `lufia2.l2rooms`. Added three synthetic tests for LoROM offsets, independent table domains, the absent-event sentinel and 512-byte header stripping. `python3 -m unittest discover -s projects/lufia2/tools -p 'test_*.py' -v` passes all 34 tests. No ROM file is mounted under `/workspace`, so this does not produce actual map rows or establish the embedded hash. Added method and evidence limits to the research index and project state.

Rechecked the second-section path in `Lufia2FieldLoadMapResources`: after `SEP #$20`, the routine doubles the map ID in 8-bit A and transfers it to 8-bit X before indexing `$CF:F9FE`. The flags index is therefore `(map_id * 2) & $FF`; map IDs `$80`–`$FF` reuse the first half of that table address range. Updated the extractor to report the wrapped index explicitly, added a synthetic `$80 → 0` test, and corrected the older world-map report that still had the erroneous primary-resource formula. The complete Python utility suite now passes 35 tests. This is source execution behavior only; it does not establish that high map IDs are authored or reachable.

Reconciled the event-opcode comment counts after comparing the byte-label inventory with older event-VM summary text. The reproducible inventory expands `$00/$07/$2C-$2E/$56/$62/$93/$9B/$AC/$AD` and `$41-$54`, yielding 174 distinct commented byte IDs; the older value 155 omitted those multi-ID expansions. Updated active coverage, project state and the dispatch report. This corrects source-comment accounting only; the original 256-word `$80:E5A4` table remains unavailable without ROM bytes.

Rechecked sound-wrapper call sites by fixed target address rather than only by public C symbol. `Lufia2WorldMapSendSoundCommand` at `$86:D378` has 11 direct `Call*Child` sites across world-scene timed windows, motion, window-frame, group-window and menu-return code. Their preceding A values are `$2B`, `$2C`, `$53`, `$6B`, `$73`, `$74`, `$81`, and `$8E`, all within the shared sound sender's accepted `<$8F` range. Added `tools/world_sound_wrapper_callsites.py` to reproduce the callsite/value join, plus a fixture test for numeric loads and named constants. The full archive Python suite passes 36 tests. Corrected the audio report and coverage row, which had said there were no direct C callers. `$81:9E13` remains unreferenced as a child target in decomp source; its bridge registration is separate evidence. Scene entry/reachability, sound identities and SPC output remain unverified.

Refreshed the cached Release host with `cmake --build build/audit-linux-runtime-gl --parallel 3`; it completed successfully. The aggregate strict-warning runner passed all 44 `*_test.c` harnesses plus `resource_codec_smoke.c`. `ctest --test-dir build/audit-linux-runtime-gl --output-on-failure` reports no registered tests. The resulting `Lufia2Recomp` is an x86-64 ELF and `ldd` found no unresolved dependency. No gameplay runtime was exercised because the exact ROM is still not mounted.

Extracted the battle-effect handler table at `$81:8C5C` from the checked-in USA listing using the same code-only assembler pipeline as the existing battle opcode inventory. Both script and actor command paths dispatch through the table after consuming the command byte. Across 256 entries, 99 point to `$81:8C5A` (`80 FE`, a self-branch); byte `$70` points to `$81:9E13`, `Lufia2BattleEffectSendSoundCommand`. That wrapper reads the following stream byte as the sound value, calls `$80:953B`, and advances the stream pointer, so `$70` has a two-byte command footprint. The table has 136 unique destinations; 10 non-fallback targets do not join to function metadata and remain unclassified. Added a reusable inventory tool, two tests, a report and coverage links. Exact retail-ROM comparison, authored effect-stream occurrence and SPC output remain open.

Correction to the preceding note: checking the assembled USA listing directly shows that nine unjoined targets begin with byte `$00` (65816 `BRK`); `$81:A1CA` begins with `$80 $FE` (a self-branch). The layout classifies these addresses as code runs, but does not show that their listing bytes are zero-filled. Updated the inventory to include target entry bytes and tests to lock the observed 9-BRK/1-self-branch split. These remain checked-in-listing facts, not an independent retail-ROM comparison or proof of authored effect-stream reachability.


Rechecked the generated program manifest alongside the assembler output: it labels the nine `$00` entrypoints `brk_at`/`structural_poison` and the `$81:A1CA` self-branch as a one-instruction native node. This records the current generated build's treatment of the listing; it does not establish what values occur in authored effect streams. The inventory output now reports both data-run classification and assembled entry bytes.

Mapped the ten unjoined handler destinations back to their table IDs: `$24–$26`, `$29–$2B`, `$32`, `$35` and `$40–$4F`, `$58`, `$86`, `$8A`, `$8B`, `$8C–$8D`, and `$92–$93`. Added the mapping to the report and regression coverage. These are table routes only; authored-stream use is still unverified.

Freshly reran the aggregate strict-warning suite in the current workspace: all 44 C harnesses plus `resource_codec_smoke.c` passed (45 executables). `cmake --build build/audit-linux-runtime-gl --parallel 3` also completed successfully. These are synthetic source-helper checks and an incremental rebuild of the existing configured tree; no ROM gameplay runtime or clean configure was exercised.

Corrected the item packed-count harness total in `COVERAGE.md` from 19 to 17. The source increments its count for 10 direct cases and adds six owned-item-list checks, plus one final read check, matching the current executable's `item packed count test: 17 checks passed` output and the reproduction notes in README. The older 19-check work-log entry remains historical.

Expanded the battle-effect inventory summary across all unique destinations: 9 assembled listing targets begin with BRK, 2 with BRA -2 self-branches (the `$81:8C5A` fallback and `$81:A1CA`), and 125 are named metadata joins. Added these aggregate classification counts to the tool, regression tests, report, and project state. The distinction remains listing-derived rather than independently ROM-verified.

Decoded the battle action dispatch table at `$81:A867` from the inline USA-listing bytes following `JMP ($A867,X)`. All 32 masked action types join to 18 named source functions; the concrete party producer values map to Attack, BeginSpell, BeginItem, Defend, and IP, and selected-turn `$0F` maps to Followup. Added a reusable inventory, exact-map regression tests, and a report. Corrected stale action-request/coverage text that had said the table words were unavailable. This is listing/source evidence, not independent ROM-byte or authored-script validation.

Bounded the enemy-script pointer-table gap: `$96:85C0` maps to packed data run 1220 (`tables.dat`, image range `[0x0A8000,0x0B8000)`). The code-only listing's zeros there cannot be read as empty table values. Extended `gamedata_run_inventory.py` with LoROM address lookup and added a synthetic run-location test; the full Python suite passes 41 tests. No exported table payload or exact ROM is mounted, so actual pointer and script values remain unknown.

Traced the bank-$96 character pointer helper's register widths and range: the 8-bit ID is masked and doubled in 16-bit A, indexing a relative-word slot at `0..$01FE`; a 16-bit add of `$85C0` produces the returned bank-$96 offset. The helper has no local table/pointer bound guard. Added `bank96_character_pointer_test.c`, which calls the actual source helper for all 256 synthetic byte IDs and verifies pointer arithmetic plus Y/DBR/stack/width preservation (1,792 checks). The aggregate runner now passes 45 C harnesses plus the resource-codec smoke program (46 total). These fixtures do not supply authored table values or prove ID validity.

Extended the battle VM synthetic harness with opcode `$43` (`RETURN`). It seeds the caller-save cursor, bank, and script base, executes the real `$85:B452` handler, then confirms the VM resumes at the parent end opcode and finishes at `$96:8003`; stack, DBR, and width restoration are also checked. The action-writer inventory remains 17 cases across 14 opcodes. `$42`'s table-based caller-save path and concrete `$96:FADD` call records remain unverified. The source clone and all Lufia research, tests, and notes are stored together under `projects/lufia2/`.

Closed the next bounded VM gap with a synthetic `$42`→`$43` call/return route. The test puts `$8623` at `$96:FADF` so `$FADD + $8623` wraps to synthetic child `$96:8100`, where `$43` returns to the parent cursor `$8003`; the parent `$00` then leaves the cursor at `$8004`. It checks CALL's saved parent base/banks/cursor and RETURN restoration. The integrated harness now passes 19 cases (17 action writers plus two call/return cases), and the aggregate runner passes 50 C harnesses plus resource smoke. These fixtures verify source behavior only; retail `$96:FADD` payload, authored index use, and real call targets remain open.

Traced and tested battle opcode `$49` (`WAIT_COUNTER`). With the native WRAM symbol at `$7E:1264` zero, the VM consumes the opcode and reaches the next end instruction; with value 1, it yields a boundary at `$85:BE1A`, retaining the script cursor at `$96:8001` and leaving the counter unchanged. The native polling continuation itself is not executed. The aggregate battle VM fixture now covers 21 scenarios and the 50-harness aggregate passes; all values are synthetic.

Extended the same VM fixture to `$4A` (`REPEAT_FRAMES`) with synthetic child returns. A repeat byte of 1 produces two child callbacks; byte zero produces 512 callbacks (256 two-child iterations), confirming the source's do/while and 8-bit underflow behavior. Aggregate VM scenario count is now 23; the full strict-warning C harness runner passes all 50 harnesses plus resource smoke. These callbacks simulate only pushed return frames, not effect rendering or other native child behavior.

Traced the `$49` native continuation and wait-counter source. The listing alignment at `$85:BE1A` is `LDX $1264; BNE $BE1A; JMP $B45E`; `$85:AB28` decrements the same 16-bit word from the message-effect tick and clears message fields when it reaches zero. Added `battle_message_wait_tick_test.c` to call the real source helper for counter values 0, 2, and 1, verifying zero retention, one-step decrement, expiry cleanup, and CPU frame state. The aggregate runner now passes 51 C harnesses plus resource smoke. The message tick's exact scheduled NMI/callback table row remains unconfirmed because the authored table payload is absent; the harness does not execute the native polling loop.

Extended the VM fixture with `$4B/$4C` popup dispatch. With empty synthetic popup slots, `$4B` passes fixed mode `$04` and consumes no operand; `$4C` passes operand `$02` and consumes one byte. Both return normally with expected cursor and CPU state. The VM harness now has 25 scenarios; popup record generation and visible output remain outside this fixture.

Inventoried the exact `ShowsSlot` predicate for popup slot byte `+0`: `$80` is accepted except modes 1/2; `$04` except modes 1/2/3; `$03` only mode 1; `$02` only mode 2; every other type is skipped. `Lufia2BattlePopups` scans eleven `$1E`-byte rows at `$7F:F60C`, increments `$7E:4F0A` per accepted row, and advances the popup-output cursor by `$0B` before building the record. Added this source-derived matrix and its populated-slot test limitation to the operand report/COVERAGE; commercial row data and visible popup parity remain unverified.

Traced opcode `$4D` (`LIVING_MASK`) through the actual `$85:B452` VM. Its shared active-mask helper scans five party-side pointer entries (four party members plus Capsule) or six enemy entries in descending slot order; null pointer and record status bit `$04` each contribute inactive, and enemy masks carry side bit `$80`. Added two VM fixtures: party pointers/statuses produce `$09` from incoming `$1F`; enemy statuses produce `$35`, intersect incoming `$39`, and retain side bit for `$B1`. Added a focused report with the input/output contract and synthetic limits. The combined VM harness now has 27 scenarios.

Tested `$51/$52` result-flag handlers in the real VM. With synthetic initial result word `$0081`, `$51` ORs `$02` only when `$F45A` bit 0 is clear (`$0083`); when set, it leaves `$0081` unchanged. `$52` ORs `$04` and yields `$0085`. Added three no-operand scenarios and recorded the shared word at `$7F:F4D0`; consumers and player-facing meanings remain unknown. VM harness scenario count is 30.

Tested `$50` (`F450_MASK`) in both sign branches through the real VM. `$0A5D=$5F` and `$F450=$A5` produce `$4F` by `($A5 | $EF) & $5F`; `$0A5D=$80` leaves initial `$F450=$35` unchanged. Added two no-operand cases to the mask/reset report and the VM fixture; scenario count is 32. The authored meanings/reachability of these gate values remain unknown.
Traced battle VM opcode `$4E` (`AVERAGE_ACTOR_STAT`) through its shared group-stat handler. Source evidence establishes two operand bytes, actor-side mask selection, stat-offset-table resolution, a 24-bit unsigned accumulator, an 8-bit slot count, direct-copy behavior for one member, and the empty-group handoff at `$85:C23E`. Added actual-VM synthetic cases for one selected member and the empty group; both pass. A two-member fixture sums 10+11 to `$0015` with count 2, but the subsequent divide result is not yet validated because the synthetic divide-helper call state remains unresolved; it is recorded as an open test gap, not a pass. Updated the group-stat report and coverage ledger. Full aggregate validation is pending.
Closed the `$4E` multi-member fixture gap: the VM test bus now models mirrored SNES divider registers `$4204–$4206` and `$4214–$4217`, so the actual source helper computes the 24/8 division in the two-member case. Values 10 and 11 produce 10, establishing truncation for that synthetic odd-sum case. The `$4E` harness now passes one-member, two-member, and empty-group paths; the aggregate runner passes all 51 C harnesses. Retail table bytes and authored script reachability remain unverified.
Audited battle VM end IDs `$00` and `$4F` next. Their shared epilogue stores D's low byte for `$00` and constant `$FF` for `$4F`, consumes no operand, restores caller state, and returns at `$85:B482`. Added a one-byte `$4F` actual-VM case and a dedicated report; the VM harness now passes 35 scenarios and the aggregate runner still passes 51 C harnesses. The meaning and authored use of the result byte remain unknown.
Audited `$55` (`UNSIGNED_DIVIDE`) through the actual battle VM. The first selector reads and rewrites one 16-bit variable; the following tagged word contributes its low byte as the divisor. Added three synthetic MMIO-backed cases: 20/3, `$FFFF`/1, and `$FFFF`/255; all pass with quotient truncation and expected script cursor. Zero-divisor behavior remains untested. The battle VM harness now has 38 scenarios; the aggregate runner passes 51 C harnesses.
Audited `$56` (`SET_TIMER`) and confirmed it writes the full tagged 16-bit value to `$7E:1264`, shared with `$49`'s wait poll. Added an actual-VM `$1234` case with operand/cursor and CPU-state checks. The battle VM harness now passes 39 scenarios; aggregate validation passes all 51 C harnesses. The timer test does not simulate elapsed ticks; that remains in the separate wait-tick fixture.
Started `$57` (`SCALE_ACTION`): traced its always-consumed bias word and trailing byte, then followed the bit-7-set actor-marker skip. Added an actual-VM case for that boundary; operand consumption, bias write, return, and CPU restoration pass. Documented that actor-slot matching and signed/limited field scaling remain open. The battle VM harness now passes 40 scenarios; aggregate validation passes 51 C harnesses.
Audited `$58/$59` modifier-clear opcodes and ran both through the battle VM. The source loops over five party pointer entries or six enemy entries, skips null pointers, and clears seven 16-bit words at offsets `$37..$43`. Added populated/null-pointer fixtures and verified neighboring `$35/$45` words remain untouched. Both actual-VM cases pass. The battle VM harness now has 42 scenarios; all 51 aggregate C harnesses pass. Modifier gameplay meanings and retail reachability remain open.
Audited `$5A–$5C`: `$5A` writes its one-byte operand to `$7E:1262`; `$5B` writes the low byte of D to `$7F:F8A5`; `$5C` writes `$FF` to `$7F:FAB6`. Added actual-VM cases for all three and verified writes, operand cursor, `$00` return, and CPU restoration. The battle VM harness now has 45 scenarios; aggregate validation passes all 51 C harnesses. Downstream gameplay meanings remain unknown.
Completed the `$57` matching branch fixture. The test bus now models SNES 8×8 multiply MMIO used by `Lufia2Multiply16By8`; actual VM cases confirm signed scaling truncates `-6401 × 32 / 64` to `-3200`, saturates `-32768 × 255 / 64` to `-32767`, and caps the two unsigned fields at 100. The prior bit-7-set skip case still passes. The mismatch branch remains open; authored meanings and reachability remain unknown.
Added the `$57` bias-mismatch case after the matching-path tests: with actor action `$0124` and bias `$0123`, the VM consumes the trailing byte and leaves all three fields unchanged. `$57` now has skip, match, and mismatch actual-VM coverage. The harness total is 48 battle VM scenarios; the aggregate 51 C harnesses pass.
Added actual-VM coverage for `$3F/$40` Capsule ability operations. Synthetic Capsule ID 1, form 2, and packed word `$002D` produce ability mask `$05`; `$40` writes the mask, while `$3F` tests present bit 4 and absent bit 2 to verify taken and fallthrough relative jumps. The VM harness now has 51 scenarios and the aggregate runner passes 51 C harnesses. Form-zero wrap and retail flag-table values remain open.
Extended Capsule-ability coverage with form 0 and packed flags `$FFFF`. The helper performs 65,535 three-bit shifts before the 16-bit decrement wraps to zero, then returns mask zero; this unusual boundary completes the form-zero path test. VM harness total is now 52 scenarios; aggregate validation still passes 51 C harnesses. Retail packed flags and authored `$3F/$40` occurrences remain open.
Extended actual-VM variable opcode coverage: `$1C` writes the synthetic leader word `$0027`; `$2F` verifies the sign-marker zero path and counts two of five synthetic records with status bit `$04`; `$30` checks the `$15FE` path and context-zero `$0A7A` path. All cursor, write, and caller-state checks pass. The battle VM harness now has 57 scenarios; aggregate validation passes 51 C harnesses. Retail field values and gameplay meanings remain unverified.
Audited `$35/$36` conditional state writes. `$35` copies its operand to `$0A62`; `$36` always consumes its operand, then leaves `$0A62` unchanged when `$F42E=0` or writes a 16-bit value combining the operand with the retained adjacent scratch byte when nonzero. Added actual-VM cases for both outcomes and verified `$1234` composition. The battle VM harness now has 60 scenarios; aggregate validation passes all 51 C harnesses.
Added actual-VM `$32` selector-boundary fixtures: synthetic table target `$BBCA` resumes the parent VM, while unsupported target `$BEEF` hands off at `$85:BEEF` after consuming the selector byte. The routing outcomes pass; retail table contents remain unknown. Battle VM harness total is now 62 scenarios; aggregate validation still passes 51 C harnesses.
Added actual-VM `$04` (`JUMP_IF_F42E`) tests for zero and nonzero `$F42E`. Both consume the word; the former falls through and the latter branches relative to `$0A42`. The complete 51-harness aggregate passes, and `cmake --build build/audit-linux-runtime-gl --parallel 2` succeeds. Battle VM harness total is now 64 scenarios. Authored condition/target bytes remain unavailable.
Added actual-VM tests for `$06/$07` equality and inequality branches, each with matching and nonmatching variable/literal pairs. All five operand bytes are consumed on either path, and branch/fallthrough cursors and CPU state pass. Battle VM harness total is now 68 scenarios; aggregate validation passes 51 C harnesses. `$08–$0B` signed comparison cases remain open.
Completed the signed comparison family `$08–$0B` with positive, equal, and sign-boundary fixtures. Negative right values are loaded through variable operands because bit 15 tags variable references; tests set left/right variables accordingly. All four opcodes' taken/fallthrough paths pass, including `$7FFF` versus `$8000` and `$FFFF` versus `$FFFE`. Battle VM harness total is now 78 scenarios; aggregate validation passes 51 C harnesses.
Added actual-VM `$05` random-jump cases with seeded next RNG bytes: thresholds 0, 128, and 255 verify strict `<` comparison, scaled edge values 0/254, relative branch/fallthrough cursor, and random-index increment. Battle VM harness total is now 82 scenarios; aggregate validation passes all 51 C harnesses. Game seeding and authored threshold values remain unverified.
Added actual-VM `$0C–$0E` tests: set from literal/tagged variable, add literal with `$FFFF+1` wrap, and subtract literal/tagged variable including `$0000-1` wrap. Result writes, cursor advancement, and CPU state pass. Battle VM harness total is now 88 scenarios; the aggregate runner passes 51 C harnesses.

Extended the real battle-VM harness to `$0F` multiply and `$10` signed divide. Multiply fixtures confirm the 16×16 source helper's low-word result, including `$FFFF×2=$FFFE` and `$1234×$0010=$2340`; the test bus models SNES 8×8 multiply MMIO used by the source's partial products. Divide fixtures confirm positive `20/3=6`, negative `-20/3=-6`, and `-32768/1=-32768`, establishing truncation toward zero for the tested signed-numerator paths. All six cases verify write-back, instruction cursor, and CPU restoration; the full strict-warning aggregate passes 51 C harnesses plus resource smoke. Divide-by-zero and authored ROM operands remain unverified.

Extended actual-VM math coverage through `$11` (`RANDOM_SCALE`). The source performs three draws bounded by `$80,$80,$04`, assembles a 16-bit fraction, then stores the high word of the selected variable's product with that fraction. Three seeded cases pass (`1000→785`, `$FFFF→$C8FD`, `1200→0`) and verify the RNG index advances exactly three times, script cursor, and CPU-state restoration. The aggregate still passes all 51 C harnesses plus resource smoke. Game seeding, authored operand values, and retail script reachability remain unknown.

Expanded `$12` (`LONG_DIVIDE`) VM coverage to seven cases. The source reads the first selected word as divisor, the second as dividend, clears `$63/$64`, runs the 32/16 shift-subtract helper for 16 iterations, and stores `$64 & $FF` through the first selector. Tested nonzero pairs match unsigned quotient capped at `$FF` (including 762/3→254, 765/3→255, 771/3→255); divisor zero returns `$FF` in the local source. The zero-divisor case records implementation behavior, not a defined mathematical or retail-game meaning. The expanded Battle VM harness passes 763 scenarios; the full strict-warning aggregate passes 178 direct harnesses, 3 dedicated runners, and 1 resource-codec smoke program (182 total).

Extended the existing group-stat VM fixture to `$13` (`AVERAGE_TARGET_STAT`). With target mask `$03` and synthetic target stat values 10 and 11, the opcode writes 10 to the selected global variable, confirming target-mask routing and integer truncation in this case. The `$4E` actor-mask fixtures remain unchanged. The aggregate battle VM suite now contains 101 passing scenarios; `$13` empty-group behavior and actual-VM fixtures for `$14/$15` remain open.

Expanded actual-VM `$14` (`WRITE_TARGET_STAT`) coverage to all six target slots. With source value `$1234`, sparse mask `$2D`, and synthetic offset table entry `$20`, the handler updates slots 0, 2, 3, and 5 while preserving slots 1 and 4 plus every adjacent word. The focused Battle VM harness passes 763 scenarios. The full strict-warning aggregate passes 178 direct harnesses, 3 dedicated runners, and 1 resource-codec smoke program (182 total).

## Battle action-work nonzero fill

Expanded the `$1D` clear test into two explicit contexts: the actual VM dispatch path with D=`$0000`, and the actual `Lufia2BattleClearActionWork` helper called directly with D=`$5AA5`. The helper writes low/high bytes `$A5/$5A` over all 132 bytes and preserves both neighboring sentinels. A full VM run with nonzero D was not treated as an opcode test because the interpreter itself uses D-relative direct-page state. The Battle VM harness passes 764 scenarios; the complete C aggregate passes 178 direct harnesses, 3 dedicated runners, and 1 resource-codec smoke program (182 total).

Closed the `$15` local-side branch fixture. With `$0A:52=0`, the opcode selects `$7F:F44E` mask `$01` and returns the stat from record 0; with `$0A:52=1`, it selects `$7F:F450` mask `$02` and returns record 1's stat. Both one-member means are written to global variable 0; the suite now passes 104 battle-VM scenarios and the 51-harness aggregate plus resource smoke. Authored local contexts and masks remain open.

Extended actual-VM variable operations to `$16–$18` (AND/OR/XOR). Fixtures verify 16-bit in-place results `$F0F0 & $0FF0=$00F0`, `$F0F0 | $0FF0=$FFF0`, and `$AAAA ^ $0F0F=$A5A5`; XOR reads its right operand through the tagged-variable path. All cursor and CPU-state checks pass. Battle VM total is now 107 scenarios; the aggregate passes all 51 C harnesses plus resource smoke.

Extended unary battle VM coverage for `$19–$1B` with nine cases. ABS preserves `$1234`, maps `$FFFE` to 2, and wraps `$8000` to itself; NEGATE checks 1, `$FFFF`, and `$8000`; SIGN checks zero, positive, and negative inputs. All cases verify in-place writes, cursor advancement, and CPU restoration. Battle VM total is now 116 scenarios; all 51 C harnesses plus resource smoke pass.

Extended `$1C` leader-ID coverage to zero and `$FFFF` alongside `$0027`, confirming the source word is copied intact through a byte selector. Added actual-VM `$1D` clear-action-work coverage: 132 bytes `$7F:F452..$F4D5` clear to the CPU direct-page fill value (zero in this case), with boundary bytes preserved. The combined battle VM suite now passes 119 scenarios; nonzero fill and authored `$1C/$1D` usage remain unverified.

Added actual-VM `$1F/$20` fixtures. `$1F` writes little-endian `$1234` to `$F45C/$F45D`; `$20` writes `$34/$C5` to `$F45E/$F460`. Both retain neighboring sentinels and verify cursor/CPU restoration. Battle VM total is now 121 scenarios and the 51-harness aggregate plus resource smoke passes. Retail action-data meaning and authored operand values remain unknown.


## Battle turn queue normal-capacity check

Added `tools/battle_turn_queue_capacity_test.c` to call the real `Lufia2BattleInsertTurn` wrapper eleven times with controlled staged actors and priorities. The fixture verifies descending 16-bit priority order, stable order for equal priorities, stack/DB restoration, eleven active entries and a zero actor at slot 11. All 23 checks pass. The aggregate runner passes 51 C harnesses plus resource smoke (52 programs), and the incremental desktop build succeeds. This confirms the insertion path at the inferred normal maximum only; the maximum still relies on one entry per four party, six enemy and one Capsule slots. The insertion body has no explicit twelfth-entry guard, and no ROM/RNG/collector runtime data was tested.


## Battle turn queue removal and invalidation

Added `tools/battle_turn_queue_removal_test.c` to execute `Lufia2BattleRemoveTurnQueueActor` and `Lufia2BattleInvalidateTurnQueueActor`. Synthetic tests remove the first, middle, and last of four entries, verify record compaction and final-slot zeroing, verify a missing actor leaves all records unchanged, and verify duplicate matching actor markers become `$FF` while other entries and the terminator remain in place. Five grouped checks pass. The aggregate runner passes 52 C harnesses plus resource smoke (53 programs). Fixtures use controlled bank-$85 WRAM aliases and do not establish native turn execution, retail actor markers, or gameplay queue data.


## Field event leader occupancy handler trace

Added `research/event-leader-map-occupancy-toggle.md`. Traced numeric handlers `$B6/$B7` from native handler constants through event-slot save/restore, temporary actor-slot-zero selection, state byte `$7E:0622`, and actor tile cell-index/occupancy helpers. The source distinguishes first attribute byte bit `$01` from a conditional second-byte write, gated by the actor long-state field and sprite IDs `$71..$73`. Updated the README and coverage ledger. Static source analysis only; original `$80:E5A4` table words, authored script/map reachability, concrete values and visible behavior remain open. No runtime test was added because the ROM data needed to establish authored reachability is absent.


## Synthetic execution for leader occupancy handlers

Added `tools/event_leader_occupancy_test.c`, directly invoking the source `EVENT_OP_B6/$B7` handler constants and supplying controlled actor coordinates plus a synthetic `$4216` multiplier result for one map-cell index. Five grouped cases confirm state-bit `$02` set/clear, unconditional first-attribute bit changes, second-attribute clears/sets under the long-state threshold, sprite `$71..$73` exclusion, unrelated-bit preservation, and restoration of the running event slot. The full aggregate runner passes 53 C harnesses plus resource smoke (54 programs total). The fixture bypasses the missing ROM dispatch table and does not establish authored script/map use or retail map bytes.


## NMI pad repeat transition harness

Added `tools/nmi_pad_repeat_test.c` for the real `Lufia2NmiReadPadStep`. Five cases cover a changed pad word, a held word whose countdown remains nonzero, a held word at expiry, a release transition, and pad index 2. They check held/previous/pending words, unsigned compare carry, `$0010` initial and `$0004` repeat reloads, and return boundary. The full aggregate runner passes 54 C harnesses plus resource smoke (55 programs). All controller data and repeat masks are synthetic; the harness does not assign player-facing meanings or confirm later pending-word consumers.


## Menu input bridge from NMI state

Traced `Lufia2MenuButtons` at `$82:8B4B` into its callers in menu cursor and wait paths. It clears output bytes `$14AB/$14AC`, requires each mask in both pending `$4A/$4B` and held `$46/$47` words, consumes matched pending bits and writes the menu result byte. Added `tools/menu_nmi_input_bridge_test.c`; four actual-source cases pass for low/high masks, held gating, consumption, output clearing, and carry. Aggregate runner passes 55 C harnesses plus resource smoke (56 programs). Mode-specific repeat masks, button labels and live menu feel remain unverified.
# 2026-12-30 — CapsuleAction `$0B/$1B` shared handler

Followed the dispatch table's `$0B/$1B` entries into `$81:AD3B`. Both IDs call the same handler, which checks the Capsule actor marker, reads `$F456`, resolves the parameter through `$81:F476` and the omitted `$97:F63B` table, then calls the shared action runner. Added the handler-level convergence and unresolved producer distinction to the Capsule and dispatch reports and the project state. Static source/listing analysis only; no ROM or runtime test was possible.
# 2026-12-30 — CapsuleAction producer census

Joined CapsuleAction types `$0B/$1B` to the exhaustive direct battle-VM action-request writer census. Opcode `$3E` is a confirmed `$0B` producer and writes its argument from one script byte. The direct VM census has no `$1B` writer; the generic 12-byte action-record copy can carry the type/parameter fields, but its selected data is unavailable. Updated the Capsule report, request-writer report, coverage ledger and project state. Static source only; authored script occurrence and ROM runtime remain unknown.
# 2026-12-30 — Capsule lookup output consumers

Followed the `$97:F63B` lookup pair after `$81:AD3B`: the low byte enters the 78-entry `$85:95C6` indexed-message loader, which copies selected text to `$7E:1269`; the high-byte-derived action-effect value is stored at `$1262` and later routed through `$81:B057`/`$81:B139`. `$81:FAC9` uses message pointer/bank fields as the relative-script base. Updated the Capsule report, coverage and project state. The missing table entries, message text, effect meanings and authored/runtime outcomes remain unresolved; no ROM or runtime test was possible.
# 2026-12-30 — Capsule effect-stream boundary

Traced the Capsule effect ID through `$81:B057` and `$81:895E`: the `$72` ID takes a distinct presentation path; other IDs reach the normal effect sequence, where `$FF` pauses and other values invoke the bank-$95 effect-stream table lookup at `$95:8000 + 2*ID`. Recorded that pointer-table values and effect streams are unavailable. Updated Capsule report, coverage and project state. Static source only; no ROM/runtime validation.
# 2026-12-30 — Effect ID index width

Verified the `$81:895E` effect-stream table index operations: the stacked effect byte is zero-extended, shifted left in 16-bit A, and used as a word offset into `$95:8000`; no additional bound check appears in the source path. Documented the 256 byte-addressable IDs and the missing pointer/stream payloads. Updated Capsule report, coverage and project state; no ROM/runtime validation.
# 2026-12-30 — Capsule effect high-byte conversion

Cross-checked the high-byte branch after `$8595C6` against assembled USA listing bytes at `$81:AD70`. Zero maps to `$FF`; nonzero is preserved. The `$F0` load at `$81:AD77` is unreachable from these branches. Updated the Capsule report and current state; whether the dead instruction reflects intended behavior or a decomp artifact is open. No ROM/runtime validation.
# 2026-12-30 — Indexed battle-message loader

Added `battle_indexed_message_test.c` for `$85:95C6`. The synthetic fixture exercises all 78 accepted byte indices and all 178 rejected indices, checking pointer selection, terminated copy, count, state restoration, and rejection without buffer writes. The focused run passed 256 checks; the aggregate runner passed 70 strict-warning C harnesses plus resource smoke (71 programs). Updated the message-buffer report, README, coverage, handover and project state. Synthetic data only; no retail message text or ROM was used.
# 2026-12-30 — Capsule script/text storage separation

Joined `$81:AD3B`, `$85:95C6` and `$81:FAC9` WRAM accesses. The Capsule handler stores relative-script pointer/bank at `$0A42/$0A44`; the indexed-message loader writes count/text at `$1266/$1269` and leaves the script fields untouched. Y=`2` then offsets the relative script cursor from the separate pointer. Updated the Capsule report and current state. Source-only; no authored pointer data or runtime was used.
# 2026-12-30 — Relative battle-script cursor checks

Extended `battle_enemy_script_route_test.c` with direct `$81:FAC9` fixtures. Seven grouped checks now cover base+Y cursor setup, bank retention, 16-bit addition wrap, and the zero-offset early return without VM dispatch. The focused strict C11 run passed all seven; authored pointer data and script contents remain untested. Updated README, coverage and current state.
# 2026-12-30 — Capsule action pipeline harness

Added `battle_capsule_action_pipeline_test.c` to call `$81:AD3B` with synthetic banked lookup/message fixtures and real child routines for `$81:F476`, `$85:95C6`, and `$81:FAC9`. Four high-byte cases verify `$00→$FF` and nonzero preservation, the indexed message, pointer+2/bank cursor and call-state restoration. The final `$81:B057` action runner is stubbed. Focused four-case test passed; aggregate runner passes 71 C harnesses plus resource smoke (72 programs). No ROM or authored data was used.

# 2026-12-30 — Battle VM coverage report correction

Corrected a stale sentence in `research/battle-script-control-and-math-operands.md`: the `$14` and `$15` actual-VM fixtures were already implemented in `battle_script_vm_action_request_test.c`, and the coverage ledger already described them. Reran `python3 projects/lufia2/tools/run_synthetic_c_harnesses.py`; all 81 strict-warning C harnesses and the resource-codec smoke program passed (82 programs). The fixtures use synthetic records and do not establish authored stat-table contents or retail script reachability.

# 2026-12-30 — Battle target-average empty-group case

Extended `battle_script_vm_action_request_test.c` with opcode `$13` and target mask `$00`. The actual VM consumes the one-byte destination selector, hands off at `$85:C23E` with cursor `$8003`, and leaves the selected global unchanged. The focused case is included in a fresh aggregate run: all 81 strict-warning C harnesses and the resource-codec smoke program passed (82 programs). Inputs are synthetic; no authored empty-target script occurrence is established.

Strengthened the empty-target assertion with a nonzero `$A55A` destination sentinel, proving the handoff does not overwrite an existing global value. The focused harness was rebuilt with strict C11 warnings-as-errors and passes all 757 grouped checks.

# 2026-12-30 — Directional field collision harness

Added `field_direction_collision_test.c` for the four directional collision routines. Ten actual-source cases exercise down/left/right/up masks, probe-coordinate updates, the span-2 extra-cell and second-plane paths, child call counts, and caller CPU/stack restoration. The child fixture supplies synthetic map indices/attributes; it does not claim authored map coverage or test real map-index lookup/height semantics. The full aggregate passes 82 strict-warning C harnesses plus resource smoke (83 programs). Updated the movement report, coverage ledger, project state, and README index.

# 2026-12-30 — Lower-height probe cases

Added `field_height_probe_test.c` for the lower-height diagonal helpers. Six strict-warning source-execution cases verify right-down/left-down/three-down coordinate offsets, the early `$03` and direct-page scratch matches, and the final height filter where 8/9 leave carry clear and 7 sets carry. The `$83:F988` / `$83:FB71` children return fixture values, so no map lookup or authored terrain meaning is claimed. Updated movement report, coverage, project state, and README index.

Reran the full strict-warning C aggregate after adding the fixture: all 83 C harnesses and the resource-codec smoke program passed (84 programs total).

# 2026-12-30 — Push destination validator source trace

Followed `$83:C079` from `$83:C07B` through its shared helpers. The source stores the original height in DP `$56`, steps the candidate, scans 32 active secondary-actor slots using state bit `$80` and fine-coordinate >>4 comparisons, then checks the field attribute bit `$80`. If ground validation runs, it calls the blocked-step helper, advances again, checks map tile values `$09/$01` and optional pending-object tiles, and finally allows only candidate height equal to the saved origin height. This is source-level flow only: semantic names, authored table rows, and integration behavior remain unverified. No harness was added because the path needs a jointly seeded actor/map/pending-object fixture.

Follow-up added `field_push_destination_gate_test.c` for the two branches with a bounded fixture: no matching secondary actor plus destination attribute `$80` returns carry set; an active slot whose fine position rounds to the candidate tile returns carry clear. This exercises the real public validator but bypasses ground/tile validation. The fixture uses a synthetic zero-width map/index setup and does not represent an authored map.

Ran the complete strict-warning aggregate after adding the fixture: all 84 C harnesses and the resource-codec smoke program passed (85 programs total).


## Push validator metatile-attribute fixture

Expanded `tools/field_push_destination_gate_test.c` from two bypass/actor cases to six calls through `$83:C079`. The synthetic fixture seeds the indirect metatile-attribute table base and uniform metatile ID 1. It checks field-attribute `$80` bypass, active slot `$1F` rejection, metatile attributes `$01` and `$09` accepted, `$07` rejected, and a field-cell collision bit rejected. Source review confirms `$83:FB71` resolves the metatile attribute; these bytes are not asserted to be authored tile IDs or retail map contents. All passing cases use equal origin/candidate heights. Height mismatch and pending-object metatile lookup remain untested. Updated the movement report, coverage ledger, and project state. The complete strict-warning aggregate passed all 84 C harnesses plus the resource-codec smoke program (85 programs total).


## Push validator height mismatch case

Extended `tools/field_push_destination_gate_test.c` to seven actual-source cases. The fixture now models the SNES 8×8 multiply registers used to compute row offsets, with a 16-cell synthetic row; source and destination heights can therefore differ at distinct map cells. A target height of 1 versus origin height 0 is rejected while matching heights remain accepted in the existing metatile-attribute cases. The focused strict-warning build passes all seven cases. The complete strict-warning aggregate passed all 84 C harnesses plus the resource-codec smoke program (85 programs total). Fixture values remain synthetic; pending-object tile lookup is still open.


## Push validator pending-object tile case

Expanded `tools/field_push_destination_gate_test.c` to eight source-execution cases. For the `$94==$04` path, the fixture seeds a pending object at the saved origin coordinate, a type-0 selector byte of 1, pending tile ID 2, and metatile attribute `$09`; with ordinary map-cell metatile attribute zero, `$83:C079` takes the pending-object tile branch and permits the push. The case also asserts the probe Y ends at the saved origin value after the helper's restore. The focused strict-warning build passes all eight cases. These bytes and records are synthetic; other type/missing-slot branches and authored data remain unverified. The complete strict-warning aggregate passed all 84 C harnesses plus the resource-codec smoke program (85 programs total).


## Pending-object push boundary cases

Expanded `tools/field_push_destination_gate_test.c` to eleven strict-warning source-execution cases. In addition to the passing pending metatile attribute `$09`, a `$07` pending metatile is rejected; a missing pending slot and one unmatched type byte both fall through to equal-height validation and are allowed. The test confirms the direction-$04 probe restore in these paths. These are bounded synthetic fixtures, not authored objects; other pending type bytes and retail reachability remain unknown. The complete strict-warning aggregate passed all 84 C harnesses plus the resource-codec smoke program (85 programs total).


## Movement report count correction

Reconciled the push-gate paragraph with the current fixture: it now describes eleven cases, the 16-cell synthetic row and multiply-register model, plus pending-tile allow/reject and fallback inputs. The prior wording still described an earlier six-case zero-width fixture. No source or test code changed in this documentation correction.


## Event-script push operand contract

Followed `Lufia2EventOpPushObject` through the event dispatcher and generic event-value resolver. Opcode IDs `$5A..$5D` select raw direction bytes `{4,0,2,6}`; the first following script byte is resolved through `Lufia2EventValue` and stored as the pending-object index, while the next byte is copied raw to DP `$22`. The inspected resolver substitutes global-variable operands `$A0..$BF` and slot-variable operands `$FB..$FF`; other byte values pass through as literals. Normal child return restores Y and advances the opcode; a child handoff propagates its PC. Updated the movement report. This is a static source trace and does not establish authored operands or map reachability.


## Event push operand cursor harness

Added `tools/event_push_object_operand_test.c`. Two actual-wrapper cases call `$5A` through `Lufia2EventOpPushObject`: one reads ordinary bytes; the other reads its selector from `$90:$FFFF` and the following raw byte after the Reader advances to `$91:$8000`. Both verify the resolved selector, raw DP `$22` byte, final bank/Y cursor, saved stack and the deliberate `$80:DCDA` child stack-guard handoff. This validates only operand and return-boundary state; the shared push body and authored scripts are not executed. The complete strict-warning aggregate passed all 85 C harnesses plus the resource-codec smoke program (86 programs total).


## Linux PC-port build checkpoint

Built `Lufia2Recomp` successfully with `cmake --build build/audit-linux-runtime-gl --parallel 2 --target Lufia2Recomp`. `ctest --test-dir build/audit-linux-runtime-gl -N` reports zero registered CTest tests for this configured build. The separate `run_synthetic_c_harnesses.py` aggregate passed 85 C harnesses and one resource-codec smoke program (86 total). This verifies compilation and synthetic source paths only; no ROM/runtime comparison was made.


## Scene text dictionary expansion fixture

Added `tools/text_scene_dictionary_expand_test.c` for `Lufia2TextExpandSceneString` at `$80:C9C0`. Three strict-warning cases check literal copy, a two-byte dictionary expansion and a 17-byte expansion with a high pointer nibble masked out. The fixture confirms exact checked-source cursor behavior: the helper restores X to the third metadata byte, then the outer loop rereads that byte (NUL ends the minimal case; `$F0` is copied as a literal in the maximum case). Output NUL and CPU/stack restoration are also checked. This behavior is not confirmed against original bytes: the available USA listing omits `$80:C9C0`, and no exact ROM/dictionary data is mounted. The full aggregate passed 86 C harnesses plus the resource-codec smoke program (87 programs total).


## Exhaustive SPC payload progress domain

Expanded `tools/spc_progress_test.c` with a loop over every 16-bit remaining count. The 65,536 new checks verify `(remaining - 2) mod 65536`, the source gate `remaining >= 3`, and the sequence byte `(sequence + 2) mod 256`; the full sequence-byte domain is covered repeatedly. Existing spot checks still cover source cursor/bank rollover. Focused strict-warning execution passes 65,548 total checks. This is helper-level arithmetic only, not SPC handshake or driver execution.


## Refreshed Arek asset search boundary

Reran `tools/scan_arek_binary_assets.py` against the pinned source checkout: 22 binary/asset files, 3,506,133 bytes, zero raw ASCII hits for `arek`, `arec`, or `daos`. A recursive workspace inventory found no `.sfc`/`.smc`; the only `.rom` suffix files are 32-byte MSU demo test fixtures under build directories. Updated the Arek evidence report and project state to capture this narrower local-evidence boundary. It does not rule out compressed strings, numeric references, unnamed graphics, or runtime-only appearances; original-ROM validation remains unavailable.


## Host INI local-reader edge audit

Expanded the host-settings report with bounded `ReadIniText` / `ReadIniBool` edge behavior from pinned `src/main.c`: 511-byte `fgets` chunks, 64-byte section storage, comment stripping, first-match/empty-value handling, fallback paths and unchecked `ferror`. Kept generic `ParseConfigFile` explicitly separate; no claim was made about its malformed-file behavior. This is source tracing, not file-system fault injection.


## Generic host INI parser boundary refresh

Revisited the parser sections already present in the persistence report against the pinned `mmx_config.c` and `util.c`. Added exact `#` versus `;` comment behavior, full-file buffer use, key split/trimming, invalid-section and malformed-line continuation, key-specific permissive conversions, assignment ordering, and fatal `ReadWholeFile` allocation/short-read paths. Corrected stale wording that had called these parser paths wholly unknown. Exhaustive per-key fallbacks and injected I/O failures remain untested; no dependency test is claimed as run.


## Refreshed source validation

Reran the complete synthetic C aggregate: all 86 harnesses and the resource-codec smoke program passed (87 programs total), including 65,548 SPC progress checks. Python unittest discovery passed all 41 tests. The configured Linux `Lufia2Recomp` target built successfully with `cmake --build build/audit-linux-runtime-gl --parallel 3 --target Lufia2Recomp`. These checks validate the pinned source/build, not retail-ROM data or runtime parity.


## Event timer same-tick cross-slot start

Extended `tools/event_timer_tick_dispatch_test.c` to execute opcodes `$63` (`$80:DDE3`) and `$11` (`$80:D319`) inside `Lufia2FieldEventTimerTick`. The start fixture verifies later-slot same-tick and earlier-slot next-tick dispatch. A `[WAIT, 2, END]` fixture confirms `$82→$81→$80`, saved script pointer/bank, and resume after two countdown ticks. The harness now passes 18 grouped checks under strict warnings. This establishes synthetic source paths only; authored use and retail timing remain unknown.


## Full save checksum-span perturbation

Expanded `tools/save_record_checksum_tail_test.c` from 36 tail-byte probes to independent probes of all 1,077 offsets in the `$0435` checksum span, then compared 36 deterministic payloads (including all `$FF`, ramps, and LCG patterns) against a byte-level ADC/XBA reference model. Five register/stack checks remain. The focused strict-warning run passes 1,118 checks, and the complete aggregate passes all 86 C harnesses plus resource smoke (87 programs total). This is not exhaustive over every payload and does not resolve who initializes the 36-byte serializer gap.


## Save-buffer tail address cross-check

Recomputed payload-relative `$0411..$0434` as WRAM `$7E:3FD9..$3FFC` from buffer base `$7E:3800` and packed record start `$7E:3BC8`. Cross-checked the reader's full `$04..$7FF` decrypt loop, the packer's end at `$0410`, and named aliases in save-menu preview, field-state capture, and battle staging. Those explicit non-save paths stop below the tail; dynamic pointer aliases and unbound runtime writers remain outside this bounded text search.


## Field save transfer spans and overlap

Added `tools/field_save_state_transfer_test.c` around the actual field-state capture and restore routines. The strict C11 harness checks all five copied spans byte-for-byte, scalar save fields, the `$7E:3BAA` shared destination byte, and CPU return-state behavior: 1,892 checks passed. Source order confirms that the later `$7E:09DF..09E7` copy overwrites the final byte of the preceding `$7F:D095..D09D` copy, and restore reads the shared byte into both destinations. This is not labeled a defect; semantic intent and retail values are unknown. The full aggregate now passes 87 C harnesses plus resource-codec smoke (88 programs total). No ROM runtime was used.


## Object-bit selector boundary at field-save overlap

Followed the `$7F:D095..D09D` object-state source through the event object-bit handler. Literal script operands `$C0..$FA` decode to selectors 0..58, so their byte index (`selector >> 3`) is 0..7 and they address `$D095..$D09C`. `$FB..$FF` load a selector from the active event-slot variable area; values `$C0..$DF` are normalized by subtracting `$C0`, and there is no later selector bounds check. Thus the literal path does not reach the ninth copied byte `$D09D`, while variable-driven reachability remains data-dependent and unresolved. Updated the field actor/save report and coverage. This is source-only tracing; event records and ROM runtime were unavailable.


## Field save nine-byte WRAM window aliases

Cross-checked the captured `$7E:09DF..$09E7` span against pinned world-map, text-command, and field-reset source. `$09DF..$09E4` have context-specific target/motion/text/reset uses; `$09E6..$09E7` are world-region cell coordinates; no semantic use for `$09E5` was established. The save routines still copy the whole span verbatim, but this does not prove all aliases are live simultaneously or identify ownership at every save point. Updated the field actor/save report, coverage, and project state. Source-only trace; no authored data or runtime capture.


## Event-variable object-bit boundary harness

Added `tools/event_slot_variable_operand_normalization_test.c`, calling the actual `$80:E9BC` variable resolver under strict C11 warnings. Its multiply-register bus model checks all operands `$FB..$FF` against seven values each (35 passes): `$C0..$DF` subtract `$C0`, with other values unchanged. The address arithmetic confirms `$FF` computes `$7F:D17C`, the first event-slot X byte, beyond the four declared eight-slot variable planes at `$D15C..$D17B`. A synthetic `$40` result maps to object-bit byte index 8, the ninth byte participating in the field-save overlap. This is a reachable source-level arithmetic path only; no authored operand or live X value is claimed. Updated the field actor/save report, project state and coverage.


## Event-variable object-bit boundary harness

Added `tools/event_slot_variable_operand_normalization_test.c`, calling the actual `$80:E9BC` variable resolver under strict C11 warnings. Its multiply-register bus model checks all operands `$FB..$FF` against seven values each (35 passes): `$C0..$DF` subtract `$C0`, with other values unchanged. The address arithmetic confirms `$FF` computes `$7F:D17C`, the first event-slot X byte, beyond the four declared eight-slot variable planes at `$D15C..$D17B`. A synthetic `$40` result maps to object-bit byte index 8, the ninth byte participating in the field-save overlap. This is a reachable source-level arithmetic path only; no authored operand or live X value is claimed. Updated the field actor/save report, project state and coverage.

The full synthetic C aggregate now passes 88 harnesses plus the resource-codec smoke program (89 total), including the new event-variable test. No ROM runtime was used.


## Object-bit handler integration at slot-X alias

Added `tools/event_object_bit_slot_x_alias_test.c`, invoking the actual `$A0` object-bit set handler through its variable resolver and bit setter. With synthetic slot-X values `$40` and `$47`, it writes masks `$01` and `$80` to byte 8 at `$7F:D09D` in two cases. The mask lookup table is fixture data; this validates the composed source path, not authored values or runtime use. The full aggregate passes 89 C harnesses plus resource-codec smoke (90 programs total).


## Event-bit to field-save transfer integration

Extended `tools/event_object_bit_slot_x_alias_test.c` to call the actual `$A0` handler, then `Lufia2CaptureFieldSaveState` and `Lufia2RestoreSavedFieldState`. Two synthetic cases set object-bit masks `$01/$80` via slot-X selector `$40/$47`, capture scene-first-byte fixtures `$5A/$C3` at the overlapping destination `$7E:3BAA`, then restore those scene values into `$7F:D09D`. This verifies the actual source-call composition and order. It does not establish that authored scripts use operand `$FF` or that the scene-byte/object-bit alias is intentional. The full aggregate passes 89 C harnesses plus resource-codec smoke (90 programs).


## Lufia local INI reader harness

Added `tools/lufia_ini_reader_harness.c` and `tools/run_lufia_ini_reader_harness.py`. The harness includes pinned `src/main.c` and calls the actual static `ReadIniText`/`ReadIniBool` helpers. Nine checks pass for case-insensitive lookup, first duplicate, semicolon/hash comments, empty text, empty/invalid boolean fallback, text truncation success, and unreadable files. Its runner reuses compiler defines/includes from the configured Ninja target and stores the temporary fixture under the workspace build tree. Long-line chunking, injected `ferror`, all key-specific defaults, and the generic parser remain open. No gameplay or ROM runtime was used.


## INI first-run and long-line follow-up

Extended the source-including Lufia INI harness with actual `EnsureDefaultConfig` calls and a 511-byte chunk fixture. It confirms the compiled `VisualPreset=CleanHD` appears when the config is absent, an existing partial file is left in place, and the next `fgets` chunk of one overlong physical line is parsed as a key independently. The harness now passes 13 checks total through `tools/run_lufia_ini_reader_harness.py`. `ferror` injection and generic `ParseConfigFile` coverage remain open.


## Platform INI and default-open failure checks

Expanded the source-including host config harness to cover `EnsureDefaultPlatformConfig`, its `[Video] VSync=1` default, preservation of an existing `VSync=0` file, and both config/default creators returning false when their parent path is a regular file. The harness now passes 17 checks. The INI reader and default-creation functions are exercised directly; `ferror` and generic parser injection remain open.


## Local INI read-error behavior

Added a POSIX directory-stream fixture to `lufia_ini_reader_harness.c`. The harness first confirms `fopen` succeeds and `fgets` sets `ferror` on the directory; the actual Lufia readers then return no text match and the supplied Boolean fallback. The standalone harness now passes 20 checks. This covers one concrete read-error case, not arbitrary partial reads or the generic parser.

## Battle turn-priority arithmetic boundary

Added `tools/battle_turn_priority_test.c` around actual `$85:DD19`. A synthetic native-child callback computes the 16×8 product into `$51..$53` and provides controlled results to both `$85:DCEA` calls. Four cases verify `H=0 → R=1`, `H=1 → R=3`, equal range passed to both calls, priority sum arithmetic, below-zero D-load behavior, no-borrow overflow saturation to `$FFFF`, and return PC/DB/stack/A-width. The source and test also make explicit that `$52/$53` are the product bytes read for the high-word range calculation. The strict-warning C aggregate passed 93 harnesses plus resource-codec smoke (94 C programs total); Python unittest discovery passed 41 tests. These are synthetic inputs; no ROM/runtime priority sequence was tested.

## Grouped field object-condition counter

Added `tools/field_group_object_condition_count_test.c` for actual `$8E:B7E2` / `Lufia2FieldCountGroupObjectConditions`. The map-ID-1 fixture returns zero without child calls. The map-ID-2 fixture resolves a synthetic group ID, scans three matching group entries, uses 16-bit condition-list offsets indexed by twice the group-list index, executes 3-byte records until `$FF`, and passes four conditions through controlled selector/resolver stubs. It checks count A's low byte and retained high byte (`$0201`), X/Y return ordering, DB/stack restoration, and child count. This corrected `map-event-block-and-object-condition-pointer.md`: this consumer indexes offsets by group-list index, not directly by map ID. The strict-warning aggregate passed 94 harnesses plus resource-codec smoke (95 C programs total); Python discovery passed 41 tests. Synthetic records only; authored conditions and retail behavior remain unknown.

## Object-condition event-flag resolver

Added `tools/field_object_condition_resolve_test.c` for actual `$8E:C338` and `$8E:C34F`. Two source-execution cases verify tag bit `$80` normalization, flag-ID retention, `flagID & 7` mask selection at `$80:BE45`, and `flagID >> 3` event-flag byte selection; extended records add 32 to the byte index. Synthetic cases check `0x29 → (index 5, mask $02)` and extended `0x2B → (index 37, mask $08)`, plus return PCs, stack, DB and width. The strict-warning C aggregate passed 95 harnesses plus resource-codec smoke (96 C programs); all 41 Python tests passed and the configured incremental port build succeeded. Table entries and flag IDs are synthetic; no authored flags or ROM behavior is established.

## Initial object-region application and validation

Added `tools/field_initial_object_region_apply_test.c` for actual `$83:873F`. Carry clear returns after the header check and leaves working Source-X/Width untouched; carry set consumes synthetic record words at `X+$02/X+$04`, then calls tile-copy and region-tile children in order. The harness verifies both paths, values, return PC, DB and stack. Its header and tile children are stubs, so this does not establish that a retail record is found or that rendered pixels match. The strict-warning aggregate passed 96 harnesses plus resource-codec smoke (97 C programs); Python discovery passed all 41 tests and the configured incremental build succeeded. No retail ROM runtime was used.

## Condition-selected object-region update

Extended the static trace of the conditional-object-region handler through `$80:D0BA`. The resolved event-flag mask/index probes `$7E:093B + X`; a nonzero `BIT` result selects event-record words `+2/+4`, while a zero result selects `+6/+8`. The handler copies record byte `+1` into object flags and invokes the object-region updater. That updater snapshots the working region, follows flag/helper-dependent remove/restore branches, copies object tiles, conditionally refreshes attributes, and finishes with a layer-pair render. Updated `event-conditional-object-region-handler.md` and coverage. This confirms source ordering only; authored flag semantics, map records, touched tiles, and visible parity remain unverified. No new test was needed for this documentation-only trace.

## Saved object-control loop validation

Added `tools/field_saved_object_controls_test.c` for actual `$83:8728` and its `$83:8AC9` query handoff. Empty and sparse-active synthetic runs confirm exactly 64 slot queries, no apply calls for empty slots, and header then region application for slots 0, 17, and 63. The harness checks return PC, DB and stack. This establishes the source loop contract only; authored save controls and their retail map effects are not validated. The strict-warning C aggregate passed 97 harnesses plus resource-codec smoke (98 C programs total), Python discovery passed 41 tests, and the configured incremental port build succeeded. No retail ROM runtime was used.

## Saved object-control ID and persistence boundary

Connected the `$83:8728` loop to its real `$83:8AC9` object-bit test. Loop indices `$00..$3F` resolve to the first eight bytes of the `$7F:D095` state pool, while the field save transfer copies nine bytes; byte 8 is also named as movement-direction/facing state and is not visited by this loop. Updated the actor/object lifecycle report and coverage ledger. This reconciles the 64 control checks with the larger save span but does not establish authored IDs or the intent of the shared byte. No extra harness was needed because the bit mapping, loop, and persistence span already have separate source-execution tests.

## Spell target affordability boundary

Added `tools/spell_menu_target_affordability_test.c` for actual `Lufia2CheckMenuSpellTargets` (`$81:F34D`). Four focused cases exercise MP below cost (carry-set return, no target-child calls, existing target request preserved) and exact-cost acceptance (target child sequence and target-mask staging), plus return context and stack restoration. The test stubs record/target child outcomes and uses synthetic member/cost bytes; it does not prove authored spell data or per-spell target rules. Strict-warning standalone execution passed. The next combined validation rerun included this harness.

## Combined regression rerun with spell target gate

Reran the strict-warning C aggregate after adding the spell target affordability harness: 92 C harnesses plus resource-codec smoke passed (93 programs total). Python unittest discovery passed all 41 tests and the configured incremental `Lufia2Recomp` target built successfully. The separate launcher INI writer harness remains covered by its dedicated runner. `git diff --check` passed. These are source/synthetic/build checks; no retail ROM runtime was run.

## Field loop action-priority harness

Added `tools/field_frame_action_priority_test.c` for actual `Lufia2FieldSelectFrameAction`. Twenty-seven source-execution checks cover sound-command initialization, second-pad wait precedence, transition/map/scene priority, flag consumption and deferral, wrapper handoffs at `$83:8004/$8031/$803D/$8069/$8070`, selector A/Z/V/N state, scene-return continuation, normal service order, and the 4096-frame port budget handoff. The budget is a port guard, not an original-game limit. Synthetic conditions only; the retail first-frame path is not established.

## Spell menu MP subtraction

Added `tools/spell_menu_mp_consumption_test.c` for actual `Lufia2ConsumeMenuSpellMp` (`$81:F3BC`). Three cases verify selected-member resolution, subtraction of the low byte of saved MP cost from the member's 16-bit MP word at `+$13`, modular underflow in the helper, and invalid index-width handoff before mutation. The source caller checks target/affordability before MP subtraction and spell application, so the helper's wraparound alone does not establish a normal-route underflow. The focused strict-warning harness passed; fixture values are synthetic.

## Object-bit on/off event handlers

Extended `tools/event_object_bit_on_off_test.c` across actual `Lufia2EventOpObjectBit` handlers `$A0/$A1`, `$02/$03`, and `$28`. Twenty-five synthetic cases verify literal selectors plus dynamic operands `$FB..$FF` through all four slot-variable planes and the `$FF` slot-X alias; direct set/clear; conditional set/clear transitions and already-satisfied states with a negative brightness byte selecting the immediate branch; `$28` selection of set versus clear from the current slot byte sign bit; `$02` animation enqueue at nonnegative brightness; and three actual `$03` placement/shape row-gate cases. The queue cases confirm the object bit remains unchanged and that an already-active matching object is not queued twice; `$03` row coverage suppresses enqueue while an out-of-span row or column mismatch queues the clear animation. They check lookup masks, preservation of unrelated and adjacent bytes, cursor advancement, and stack/DB/PB restoration. The strict-warning aggregate passes 98 C harnesses plus resource-codec smoke (99 programs total). Animation paths, authored variable contents, slot flags, and event streams remain outside this harness; no ROM runtime was used.


## Nonnegative-brightness object-bit clear trace

Traced the `$03` set/clear family through `EventObjectCoversRow`. The source searches placement list `$02` with stride `$0F`, reads column/row/shape fields at `+1/+2/+$0D`, then (for matching column and a row-start comparison) searches shape list `$04` with stride `$0A` and reads the row span at `+5`. The 8-bit row-end comparison's carry skips or allows the clear animation queue. Both searches only hand off when the 65,536-record guard fails; a `$FF` miss returns with carry set, which this caller does not test before reading record fields. Documented that source path and separated sentinel-following/record validity and authored map behavior as unknown. Documentation-only trace; no map records or ROM runtime were used.


## Header-record search sentinel and stride test

Added `tools/field_header_record_search_test.c` for actual `Lufia2FieldFindHeaderRecord`. A synthetic match in the second stride-`$0F` record crosses offset `$02F8→$0307`; a `$FF` sentinel miss returns its sentinel PC with carry set; a workspace with no key or sentinel reaches the 65,536-record guard and hands off at `$80:BFBC` with DB/stack state intact for the boundary. All three are source/synthetic results. The strict-warning C aggregate passes 99 harnesses plus resource-codec smoke (100 programs total); no authored map header or runtime behavior is established.


## Object-bit clear placement and shape gate

Extended `tools/event_object_bit_on_off_test.c` through the actual `$03` clear handler with synthetic placement-list ID `$02` and shape-list ID `$04` records. Three cases cover matching column plus actor Y within the placement/shape row span (no animation queued), actor Y below the span, and column mismatch (clear animation queued in slot 0). The object bit remains set while the clear animation is queued. This validates the source branch and queue handoff only; authored map records, later animation completion, and visible behavior remain unknown. The strict-warning aggregate includes the expanded handler harness; current count is 99 C harnesses plus smoke (100 C programs).

## Initial object-condition application loop

Traced `Lufia2FieldApplyObjectConditions` (`$83:86EA`) through its entire map-condition loop. It loads the list offset from `$7F:D1A0`, reads 3-byte records from `$91:B8B5 + Y` until first-byte `$FF`, calls the real selector/resolver pair, probes `$7E:093B + X` through bank-$91 low-WRAM mirroring, and for set conditions selects first-byte `& $1F` before action-header `$83:87A3` and region-apply `$83:873F`. Added `field_apply_object_conditions_test.c`, exercising three synthetic records (two matched and one unmatched) against the actual outer, selector and resolver routines. It verifies selected IDs, ordered child calls, sentinel return and CPU context. The strict-warning aggregate passes 100 C harnesses plus resource-codec smoke (101 C programs); Python discovery passes 41 tests; the configured `Lufia2Recomp` incremental target builds successfully. The test data are synthetic; no ROM runtime or authored map-condition semantics are established.

## Map event initialization and condition pointer

Added `tools/field_map_event_initialization_test.c` for actual `$80:E844`. The two synthetic map-2 cases verify 32 four-byte event-call records are cleared, the condition-list pointer comes from `$91:B8B5 + 2*MapID` and is written to `$7F:D1A0`, and the separate script offset path uses `3*MapID`: `$1234` plus origin `$8000`/bank `$03+$8F` becomes `$9234:$92`, while `$FFFF` yields the `$FFFF/$FF` no-script state. A third case passes the computed base/bank into actual `Lufia2FieldStartEvent`; a synthetic key-6 list entry at `$92:9334` starts slot 0 at `$92:9434`, checking armed timer, pointer/bank and copied key/flags. Updated the map/condition report and coverage. The complete strict-warning aggregate passes 101 C harnesses plus resource-codec smoke (102 C programs); all 41 Python tests pass; the configured `Lufia2Recomp` incremental target builds; `git diff --check` passes. These are source/synthetic results and do not establish authored map values or runtime parity.

## Point-trigger to event-slot integration

Added `tools/field_point_event_trigger_start_test.c` to compose actual `Lufia2FieldStartEventAtProbe`, `Lufia2FieldFindPointRecord`, `Lufia2FieldStartPositionEvent`, and `Lufia2FieldStartEvent`. The match fixture scans past a nonmatching first point record, matches selector 2 and probe `(5,6)` in record 2, resolves the event list key and relative pointer to `$92:9434`, then checks slot 0's timer, bank, and probe context. A second fixture reaches `$FF` with no match and allocates no slot. The third starts a position event through list index Y=`6` and stores probe `(9,11)` into slot 0. Updated the trigger and coverage reports. The strict-warning aggregate passes 102 C harnesses plus resource-codec smoke (103 programs); Python tests pass 41; `git diff --check` passes. These are synthetic source-execution paths, not authored map records or ROM runtime evidence.

## Rectangle record search

Added `tools/field_rectangle_record_search_test.c` for actual `Lufia2FieldFindRectangleRecord`. Six fixtures verify the `$54`-byte stride, inclusive left/top and exclusive right/bottom gates, a second-record hit, and a leading `$FF` miss. The source path is kept distinct from the 3-byte point-trigger list; no caller/data join is inferred. Updated the trigger report and coverage ledger. The strict-warning aggregate passes 103 C harnesses plus resource-codec smoke (104 programs); Python discovery passes 41 tests; the configured `Lufia2Recomp` target builds; `git diff --check` passes. These are synthetic Source-C checks, not authored map records or ROM runtime evidence.

## Pending field-event gates

Added `tools/field_pending_event_gate_test.c` for actual `Lufia2FieldPreparePendingEvent`. Seven synthetic cases exercise actor-state `$40/$80`, Field-Control `$04/$38`, Field-Flags `$02`, trigger-state `$08`, pending-byte zero/nonzero, and clearing actor-state `$40` on the eligible handoff to `$83:822A`. Updated the trigger-to-slot report and coverage. The strict-warning aggregate passes 104 C harnesses plus resource-codec smoke (105 programs); Python discovery passes 41 tests; the configured port target builds and `git diff --check` passes. These fixtures do not establish original flag meanings or execute the later pending-event start child.

## Region probe and scene selectors

Added `tools/field_region_probe_gate_test.c` for actual region probe preparation, region-script selection and scene selection. Eleven fixture cases verify the `$10/$80/$08` probe gates, successful clearing of Field-Flags bit `$10`, leader tile coordinate transfer to DP `$8F/$91`, DB save/switch, actor-state/control script gates, and `$0B/$0C/$0D` scene dispatch with the default path. Updated trigger-slot report and coverage. The complete strict-warning C aggregate passes 105 harnesses plus resource-codec smoke (106 programs); Python discovery passes 41; the configured port target builds; `git diff --check` passes. These are source-execution fixtures, not scene or ROM data validation.
## Pending-event continuation order

Added `tools/field_pending_event_continue_test.c` for actual `Lufia2FieldContinueTriggerChecks` at continuation `$83:822A`. Its stubbed child observations confirm pending-event start `$83:C0EF` → reset X/Y → event-position initialization `$80:E722` → timer update `$80:CBAE`, including X/Y zero at the second child and preserved caller stack/PB/DB. The children remain boundary stubs; the event body is not executed. Updated the trigger report and coverage. The strict-warning aggregate passes 106 C harnesses plus resource-codec smoke (107 programs), Python discovery passes 41 tests, configured port build succeeds, and `git diff --check` passes.

## Text-script operand cursor and bank wrap

Added `tools/text_script_operand_cursor_test.c` for `Lufia2TextNextByte` and `Lufia2SceneScriptReadOperand`. Six strict-warning source-execution cases cover 8/16-bit fetches, a 16-bit word across `$92:FFFF→$93:0000`, `$FF→$00` script-bank wrap, and the X8 handoff at `$80:C0CC`. All six pass in the refreshed full aggregate: 107 C harnesses plus resource smoke (108 programs total). Python discovery passes all 41 tests; the configured `Lufia2Recomp` target builds; `git diff --check` passes. These are source/synthetic checks and do not validate authored ROM dialogue or runtime parity.

## Battle status tick application

Added `tools/battle_status_tick_apply_test.c` for actual `Lufia2BattleApplyTargetStatusTick`. Its synthetic bus models WRAM aliases and SNES divider/WRAM ports; actor selection, random fraction, and reward generation remain bounded child stubs. Four cases pass: unmarked skip, 100→98 HP tick, allied 1→0 downed/counter/IP transition, and enemy 1→0 with experience `$00FFFE + 5 = $010003` and gold `$000100 + 7 = $000107`. The harness now also executes actual `Lufia2BattleEffectRecord` with synthetic pointer entries and confirms selected 30-byte result rows at `$7F:F60C` and `$7F:F6A2` receive type `$80`, mode `$04`, negated tick amount, and queued-count update. The previous 108-harness aggregate ran before this actual-resolver/queue expansion, so rerun it before updating the aggregate count. These are synthetic source checks, not ROM runtime evidence.


## Battle status tick resolver and full aggregate refresh

Reran `python3 -u projects/lufia2/tools/run_synthetic_c_harnesses.py` after expanding the status-tick fixture to execute the real effect-record resolver. The full strict-warning aggregate passes 108 C harnesses plus the resource-codec smoke program (109 C programs total). The focused test covers synthetic ally/enemy tick outcomes and selected queue rows; it does not exercise the downstream popup presentation or retail ROM runtime.


## Battle popup queue to output record

Added `tools/battle_popup_queue_record_test.c` around actual `Lufia2BattlePopups` (`$81:C35F`). Four strict-warning cases check one selected type/mode pair and three rejection routes; the selected case executes popup-record construction and checks count, synthetic target position, and CPU return state. Fixture tables/sprites are synthetic and hardware multiply/divide behavior is modeled; all other type/mode cells and visible rendering remain open. The refreshed strict-warning aggregate passes 109 C harnesses plus the resource-codec smoke program (110 programs total).


## Scene-record keyed lookup

Added `tools/scene_record_find_test.c` around actual `Lufia2SceneScriptFindRecord` (`$80:C12E`). Three synthetic cases check the first target, a second target after skipping one key, and `$FF` sentinel no-match. The fixtures verify base-plus-offset target formation, Y/carry outcomes, script bank, stack and CPU widths. They do not validate authored per-map scene records or dialogue content. The focused strict-warning compile/run passes; the refreshed strict-warning aggregate passes 110 C harnesses plus the resource-codec smoke program (111 programs total).


## Scene-record to field event-control integration

Added `tools/scene_event_control_integration_test.c` around actual `Lufia2FieldBeginEventControl`, composing keyed lookup, text pointer/bank installation, event-control reset, speaker sentinel fields, actor-state bit setting and the slot 5–39 marking loop. Two synthetic cases check a match to `$8060` and a `$FF` no-match yielding `$FFFF`; the routine proceeds through setup for both because this source path does not branch on finder carry. Focused strict-warning compile/run passes. Authored scene keys and actual no-match reachability remain unknown; the refreshed strict-warning aggregate passes 111 C harnesses plus the resource-codec smoke program (112 programs total).


## Ancient Cave generated header

Added `tools/ancient_cave_header_test.c` for actual `Lufia2CaveBuildMapHeader`. A controlled fixture covers two room links, room-point zero-column filtering, two chest records with each kind-bit state, section pointer writes, record strides and `$FF` terminators, plus caller bank/stack restoration. Strict-warning focused compile/run passes. This confirms source layout under synthetic data only; generated retail floors and ROM parity remain open. The refreshed strict-warning aggregate passes 112 C harnesses plus the resource-codec smoke program (113 total).


## Menu item target check

Added `tools/item_menu_target_check_test.c` for actual `Lufia2CheckMenuItemTargets`. Two synthetic outcomes drive all five child call sites, verify target mask and item script setup, convert the final child carry into the result byte/return carry, and check saved register/stack/bank state. Strict-warning focused compile/run passes. Child internals and item record data remain fixtures; target eligibility for retail items is still open. The refreshed strict-warning aggregate passes 113 C harnesses plus the resource-codec smoke program (114 total).


## Save-menu selection path

Added `tools/save_menu_selection_path_test.c` around actual `Lufia2SaveRunSelection`. A confirm fixture runs the 19-call save route and checks selected slot 2 reaches the file-writer child and replaces only the SRAM header's low two slot bits; a cancel fixture checks its eight-call route leaves the header untouched. Both validate child order and CPU return state. The file writer and I/O children are stubs, so no SRAM encryption or disk operation is tested. Focused strict-warning compile/run passes; the refreshed strict-warning aggregate passes 114 C harnesses plus the resource-codec smoke program (115 total).


## Save-file write path

Added `tools/save_file_write_path_test.c` around actual `Lufia2WriteGameFile` at `$80:9184`, `Lufia2ResolveSaveFileAddress`, and `Lufia2SaveFileChecksum`. On a synthetic flat bus, selected slot 2 resolves to `$70:1000`; deterministic child stubs supply the initial seed and 2,044 byte-level random values. The test checks the encrypted payload bytes, seed, low-nibble header copy, checksum field produced by the actual checksum routine, two resolver calls, one seed-reset call, 2,045 total random calls, and caller stack/PB/DB return state. Focused strict-warning compile/run passes. The refreshed strict-warning aggregate passes 115 C harnesses plus resource-codec smoke (116 programs total). This tests decomp source execution against fixtures, not the retail RNG, original ROM data, or host file I/O.


## Save-file read path

Added `tools/save_file_read_path_test.c` around actual `Lufia2ReadGameFile` and `Lufia2ResolveSaveFileAddress`. A controlled slot-1 fixture checks the 2,044 byte transformations, seed transfer, header transfer, resolver/RNG/reset child counts, and return state. The source transformation is the encrypted byte minus the generated random byte modulo 256. Focused strict-warning compile/run passes. The full strict-warning aggregate passes 116 harnesses plus resource-codec smoke (117 programs total). The fixture does not establish retail save bytes or original RNG behavior.


## Save-file clear path and X-index observation

Added `tools/save_file_clear_path_test.c` around actual `Lufia2ClearGameFile` and the actual slot resolver. A synthetic slot-3 fixture confirms the selected SRAM header is set to `$F0`, a neighboring slot header remains unchanged, and the resolver/writer handoffs occur in order. It also records a source-path concern: resolver output X=`$1800` remains live when `ClearSaveWorkBuffer` begins; because that loop does not zero X, its long-X writes target `$7E:5000..57FF`, while the named save buffer `$7E:3800..3FFF` remains unchanged. The focused test passes. The strict-warning aggregate passes 117 harnesses plus resource-codec smoke (118 programs). This does not establish whether the checked-in decomp matches original machine code; keep it as a hypothesis about source fidelity and do not patch the behavior without ROM/listing evidence.


## Save-file validation order

Added `tools/save_file_validation_order_test.c` for actual `Lufia2ValidateSaveFiles`. With synthetic invalid slots 3 and 1, it verifies the descending validation order 3→0, clear dispatch order 3 then 1, invalid-bit rotation to `$0A`, and caller state restoration. Checksum and clear are child stubs in this outer-loop harness; separate tests cover the source clear routine and save checksum behavior. Full strict-warning aggregate passes 118 harnesses plus resource-codec smoke (119 C programs total).


## Save-file checksum validation

Added `tools/save_file_checksum_validation_test.c` composing actual checksum validation, checksum accumulation and slot resolution. The test computes a fixture checksum through the source routine, then verifies that stored checksum match yields carry clear and a one-bit mismatch yields carry set. Focused strict-warning compile/run passes. The refreshed full strict-warning aggregate passes 119 harnesses plus resource-codec smoke (120 C programs). Synthetic payload only, not original SRAM data.


## Save-file high flags

Added `tools/save_file_high_flags_test.c` for actual `Lufia2SaveTestFileHighFlags` and slot resolver. Four synthetic cases across slot IDs 0–3 establish the source-level `(header & $F0) != 0` carry result and caller X/stack/bank return state. Focused strict-warning compile/run passes. Header-bit meanings and authored SRAM bytes remain unknown. Refreshed full strict-warning aggregate passes 120 harnesses plus resource-codec smoke (121 programs total).


## System reset entry

Added `tools/boot_reset_system_test.c` around actual `Lufia2ResetSystem`. Native and emulation-entry fixtures verify video blanking, NMI/DMA/HDMA shutdown, previous-page boot-byte clears, stack/direct-page reset, interrupt/decimal state, and handoff to `$80:8035`. Focused strict-warning run passes. Refreshed full strict-warning aggregate passes 121 harnesses plus resource-codec smoke (122 programs total). This does not cover later startup branches or runtime hardware.


## Boot SRAM mirror probe

Added `tools/boot_sram_mirror_test.c` that includes `boot.c` so it can directly exercise static `BootSaveMemoryResponds`. Synthetic alias, first-compare-mismatch, and second-compare-mismatch cases pass. The first mismatch leaves temporary zero at `$70:0000`; the second restores the saved byte before returning failure. The refreshed strict-warning aggregate passes 122 harnesses plus resource-codec smoke (123 C programs). This is verified source behavior, not proof of SNES SRAM hardware semantics or the original runtime result.


## Boot NMI wait step

Added `tools/boot_nmi_wait_step_test.c` for actual `Lufia2BootNmiWaitStep`. Four cases cover the initial probe step and subsequent branch choice for pending versus clear NMI-bank state, checking continuation PCs and zero flag. Focused strict-warning run passes. Refreshed strict-warning aggregate passes 123 harnesses plus resource-codec smoke (124 programs total). Hardware timing/asynchronous NMI is outside this fixture.


## Boot sequence sound-signature routes

Added `tools/boot_sequence_route_test.c` for actual `Lufia2RunBootSequence`. It covers both sound-signature routes, exact `$3000` title dispatch with adjacent `$2FFF/$3001` nonmatches, nonresponding-mirror handoff to `$80:8000`, NMI timeout at `$80:8084` after 4,096 reads, and first-child unwind at `$80:8040`. SRAM and read count are checked. Child routines remain stubs, so this is controller order/branch coverage, not a complete boot run. Focused strict-warning run passes; refreshed aggregate passes 124 C harnesses plus resource-codec smoke (125 programs total).

## Session actor descriptor scan harness

Added `session_actor_descriptor_scan_test.c`, which includes and invokes the actual static `InstallSessionActors` source routine. The no-match case confirms the descending probe order 62..0, followed by the descriptor-63 no-match check. A second case configures 41 synthetic map-matching descriptors and confirms 41 actor setup calls; destination 40 writes the descriptor sprite over actor-ID slot 0 and descriptor identity into actor-state slot 0. The focused harness passes 71 checks under strict warnings. Authored bank-$87 populations and map reachability remain unknown; this does not establish a retail overflow. No ROM/runtime comparison was possible.

## Generated ROM image identity check (2026-12-31)

A workspace search found a ROM-shaped build artifact at `upstream/Lufia2SNESRecomp/build/audit-linux/generated/program/usa.bin`, 2,621,440 bytes. The ROM map/event extractor calculated SHA-256 `977d95faa962a2389ba9c958078a9014b3f06a96601894e4497acac27ce50b92`; the L2RD v6 embedded reference is `7c34ecb16c10f551120ed7b86cfbc947042f479b52ee74bb3c40e92fdd192b3a`, so the candidate fails identity validation. The requested map `$4D/$4E` extraction returned zero table values; these outputs are discarded as target-ROM evidence because the hash gate failed. Inspection of `cmake/Lufia2Program.cmake` and `scripts/program_listing.py` then established that this image is generated from `recomp/program/usa.asm` with only code filled in and graphics/text/maps/sound zero-filled. Updated `SOURCE_BASIS.md`, `PROJECT_STATE.md`, `COVERAGE.md`, and the extractor report to distinguish a code-listing image from a hash-matching ROM. Added `research/rom-image-availability-and-checksum.md` with the reproducible command and evidence boundary. No candidate payloads, graphics, dialogue, or audio were extracted or reused.

## Correction: primary field resource index (2026-12-31)

Re-read the full `Lufia2FieldLoadMapResources` instruction sequence and matched it to the checked-in USA assembly listing. It loads the map ID into A, stores a copy at DP `$22`, executes `ASL $22` on memory (leaving A unchanged), then runs `CLC; ADC #$003F; STA $54`. Therefore the primary resource is `map_id + $3F`; the doubled copy at `$22` is for the independent section-flags table. Earlier archive notes/tool code incorrectly documented `map_id * 3 + $3F` or `map_id * 2 + $3F`. Corrected the extractor to `map_id + $3F`, updated synthetic tests and corrected the world-resource and Arek reports. The five shrine resources `$126..$12A` now map arithmetically to candidate runtime map IDs `$E7..$EB`; queried L2RD keys `$E6..$EA` are absent, which is not evidence of missing original maps. Event-pointer rows, original map headers, and reachability remain unverified because the only local image is code-only and hash-mismatched.

The added primary-index boundary test covers map IDs `$00`, `$4D`, `$E7`, `$EB`, and `$FF`. The full archive Python suite passes 42/42 tests; `git diff --check` is clean. These tests validate the tool against synthetic byte arrays and the source arithmetic only, not original table bytes.

Added `tools/field_primary_map_resource_index_test.c` to execute the actual `Lufia2FieldLoadMapResources` routine with child handoffs controlled at their return boundary. For map IDs `$00`, `$4D`, `$E7`, `$EB`, and `$FF`, the first resource child sees `MAP_RESOURCE_ID = map + $3F`, while DP `$22` contains `2*map` independently. The focused strict-warning C harness passes 15 checks. The rerun strict-warning aggregate passes 154 C harnesses plus the resource-codec smoke program (155 programs total).

## Poker hand-classification source harness

Added `tools/poker_hand_classification_test.c` and a bounded source-map report section. The harness calls actual `Lufia2PokerClassifyHand` with synthetic WRAM and verifies raw outputs for 11 states: rank-1 row branches, rank codes 2/3/4/8, value `$0E` adjustment, neighboring value `$0D`, rank-zero bypass, inactive-seat bypass, and the `$0100` completion marker for visible count 5. It passes 22 checks under strict warnings. It makes no hand-name or card-encoding claims. The full strict-warning aggregate passes 155 C harnesses plus the resource-codec smoke program (156 programs total).


## Poker hand-order source harness

Added `tools/poker_rank_hand_order_test.c` to execute the actual `Lufia2PokerRankHands` ordering loop. Three synthetic fixtures pass 36 checks for descending rank/value order and child-call sequence. The fixture `[10,10,20,0]` with equal secondary values demonstrates a non-stable result: the later rank-20 candidate swaps ahead and reverses the two rank-10 seats. Prepare/classify child routines are stubbed at their call boundary; authored hand inputs and runtime parity remain unverified. Updated the poker report and current state/coverage totals.


## Battle selector retry-cap source checks

Extended `battle_script_vm_action_request_test.c` with two end-to-end synthetic VM cases for selector targets `$BBCD` and `$BC73`. With zeroed battler-selection masks and random lookup data, each retries exactly 4,096 times, then reaches its own low-level continuation (`$85:BBDC` or `$85:BC80`). The checks also verify script cursor `$8002`, random-table next index 26 (`4096 mod 55`), and the VM's suspended stack `$1FE8`. Authored reachability and retail RNG/data remain unknown.


## Host-to-SPC sample upload join

Joined the host resource slot path (`$14` request, eight-byte header, paired payload) with the rebuilt SPC receiver. Source confirms the header's first four bytes decode sample length/loop, the last four bytes populate the current instrument record, directory allocation starts at the current sample end, and payload bytes advance the transfer cursor until the host writes `$FF` to `$2143`. Added this cross-layer contract to the audio report and updated the project state. Resource bytes and live/PCM parity remain unverified because no exact ROM or SPC reference run is available in this workspace.


## SPC command `$14` receiver harness

Added `tools/spc_sample_upload_receiver_test.c` to execute `Lufia2SpcDriverRun` against synthetic CPU/APU ports and ARAM. The 11 checks cover command acknowledgement, the eight-byte header countdown, instrument bytes, directory start/loop and allocation advance, two payload pairs, end marker, and completion. Startup work is cleared after `Lufia2SpcDriverStart` so the fixture isolates `$14`; the host protocol is driven manually and the real host sender, authored resources, SPC timing, and PCM are not tested. Refreshed the strict-warning aggregate to 157 harnesses plus resource smoke (158 C programs total).


## Host/SPC sample upload integration harness

Added `tools/sound_sample_upload_end_to_end_test.c`. It calls the actual host `Lufia2UploadSoundResourceSlot`, header sender, payload sender, and wait routine, coupled to actual `Lufia2SpcDriverRun` with shared synthetic CPU/SPC ports. The fixture passes a synthetic bank-$98 table record, 8-byte header, and 4-byte sample payload; it verifies instrument/directory allocation, payload placement, all three handshakes, completion, and host stack restoration. The SPC startup queue is cleared to isolate the resource command, and the source bytes are synthetic. The full strict-warning aggregate now passes 158 C harnesses plus resource smoke (159 C programs total).


## SPC startup handshake harness

Added `tools/spc_startup_handshake_test.c` to execute the actual queued startup path in `Lufia2SpcDriverRun`. With a synthetic reset-table terminator and 15 synthetic tempo ticks, six checks pass for DSP-reset progression, `$AB/$CD` signature, `$67/$89` host reply, effect timer enable, `$CD/$EF` acknowledgement, and transition to idle after port clear. It does not execute the host boot-block uploader or verify SPC firmware/timing. The strict-warning aggregate now passes 159 harnesses plus resource smoke (160 C programs total).
## Console reset source harness

Added `tools/console_reset_test.c` plus `tools/run_console_reset_test.py`. The harness includes the pinned host `main.c`, calls its actual static `ResetConsole` function, and substitutes a synthetic runner snapshot-loader boundary plus test-local allocation failure. **Eight checks passed**: successful snapshot load receives the captured pointer/size and restores SRAM; a false loader result still restores SRAM; missing baseline and allocation failure skip loading and emit the unavailable overlay. This does not run the real snapshot serializer/decoder, establish post-failure core-state integrity, or perform a live Ctrl+R. Updated the reset report and coverage ledger. Separately reran the full aggregate (**167 C harnesses + 1 codec smoke**) and Python suite (**42 passed**); CTest still registers zero tests in the host target.
## SPC boot loader step harness

Added `tools/spc_boot_step_test.c` and its runner. Twelve strict-warning checks execute the actual `Lufia2SpcBootStep` function against an isolated synthetic APU port bus. They cover hold conditions, stack setup, `$AA/$BB` ready signal, `$CC` request, address receipt and acknowledgement, the no-block jump, two initial indexed payload bytes, then a synthetic 24,576-byte receive over 96 pages followed by the `$80` end sentinel. The test exposed a precise loop bound: X starts at `$EF`, is decremented after each clear, and exits at zero, so `$01..$EF` are cleared while `$00` and `$F0..$FF` remain seeded. This standalone receiver test does not exercise the host uploader or original boot bytes; the paired host/SPC integration is documented below and does not provide cycle-accurate timing or audio. Updated the SPC report, coverage ledger, and current state.

## Host/SPC boot-upload integration

Added `tools/sound_boot_upload_integration.c` with a dedicated runner. It calls the actual `Lufia2UploadBootSoundBlocks` from the pinned decomp library and the actual `Lufia2SpcBootStep` over a synthetic `$2140..$2143` bridge. A synthetic four-byte block header requests `$3000` bytes at `$5030`; the deterministic 12,288-byte payload passes through 96 page handshakes, then a zero-count header terminates and transfers control to `$5030`. All destination bytes, host stack restoration, returned host PC, and final SPC PC pass. The bridge advances one SPC instruction per host port read and is not cycle-accurate; no original sound image or audio output was used. Exact findings are in the audio/SPC report.

## External map-logic reference boundary

Read the public `verdite-project/lufia-2-disasm` docs for map logic, logic commands, and narrative scripts. They identify separate VMs and document 146/242 maps with puzzle/map-logic programs (13,162 commands), separately from 1,322 scripts plus 242 entry scripts (28,736 commands). Added `research/external-map-logic-reference.md` and linked it from project state. These are external-doc claims, not locally verified against raw ROM bytes. This does not resolve the local `$80:E5A4` pointer table or its 17 unannotated event IDs; the exact USA ROM remains absent. No ROM or game assets were downloaded.

## Local map-logic source inventory

Searched the pinned decomp source and archive for a dedicated map-logic/puzzle VM, table, and handler implementation. No named module/table surfaced in the bounded search; the local `$80:CBAE` hit is an event-slot timer boundary comment. Recorded the source-coverage gap and exact reproduction commands in `research/external-map-logic-reference.md` and `PROJECT_STATE.md`. This is not proof that shared code contains no overlapping behavior. No implementation was invented without ROM-backed command IDs or map programs.

## Corrected `$80:E5A4` VM classification and command-ID join

A closer comparison with the public `verdite-project/lufia-2-disasm` documentation corrected an earlier interpretation: `$80:CBAE–EA5B` and table `$80:E5A4` are identified externally as the map-logic VM/table, while narrative scripts are `$80:9C72–CBAE`. The pinned local implementation calls the table loop `EventScriptOpcode`, so local symbol names had caused a false separation. The external `commands.txt` contains 181 unique command IDs; its `$00..$BE` domain plus the ten local `end` aliases reconciles exactly with all 191 slots and resolves the 17 prior local annotation gaps by name. Updated the central reference and affected opcode reports and added scope-correction notes. Re-ran `event_opcode_inventory.py`, `event_opcode_route_inventory.py`, and `git diff --check`: source inventories passed (162 routed enum constants, 17 unannotated prior to external join, 174 annotated IDs). Exact table words, local C handler-target pairing for the 17 IDs, and authored-map runtime reachability remain unverified because the matching ROM is not mounted.

## Map-logic semantic crosswalk

Compared the 17 newly named external command IDs with local handler behavior. Added a crosswalk report separating seven direct/strong semantic matches (`sound`, `exit`, `chest`, `story`, `camera_party`, `persons_step`, `free_picture`) from ten object placement/copy commands that currently match only local handler families. The chest missing-object path is a strong fingerprint: local `$D5F2` reads an ID, scans the condition list and calls `$85:8415` with X=`$8743`; however the local DB at that boundary is `$91`, while the external description calls it `$86:8743`, so the data-bank interpretation remains open. No command-to-target pointer word is claimed without the exact ROM. `git diff --check` passes.

## Map-logic thread scheduler cross-check

Matched the external eight-thread description to local memory/state: resume triplets at `$7F:D134`, answer bits at `$7F:D14C`, slot variables at `$7F:D15C`, timer/state bytes at `$7F:D18C`, and program base/bank at `$7F:D194/$D196`. Local source scans eight slots, decrements armed waits, restores cursor/bank, and runs through next-commands until yield/end (with a local 4,096 opcode cap). A zero wait stores `$80`, ages to `$7F`, disarms, and does not resume, matching external docs. Recompiled and ran `event_timer_step_test.c` (**2,060 passed**) and `event_timer_tick_dispatch_test.c` (**18 passed**) with strict C11 warnings-as-errors. This is synthetic source-level evidence, not ROM runtime parity. Added `research/map-logic-thread-scheduler-crosscheck.md`.

## Map-logic WRAM state cross-check

Joined external map-logic storage names to local addresses: 20-byte flags `$D100`, 32 variable bytes `$D114..$D133` (the local count is 31 with `$D133` still labeled unknown), eight 3-byte resume pointers `$D134`, per-thread answer/locals `$D14C/$D15C`, thread X/Y `$D17C/$D184`, eight timer/state bytes `$D18C`, base/bank `$D194/$D196`, and four 64-byte point/area arrays starting `$D1A3`. The same source confirms 10-byte call frames from `$D466`; the 13th frame starts `$D4DE` and bytes `$D4E6/$D4E7` overlap call-depth slots. This matches the external warning and remains an unsafe capacity boundary, with authored reachability unknown. Recompiled and ran `field_map_event_initialization_test` (3 checks), `event_point_variable_test` (516), and `event_slot_variable_operand_normalization_test` (35): **554 passed**. Added `research/map-logic-wram-state-crosscheck.md`.

## Call-record count interpretation correction

Followed `WRAM_FIELD_EVENT_CALL_RECORDS_COUNT` to its only use in map initialization. The value 32 is multiplied by a four-byte clear stride, zeroing `$80` bytes at `$D466..$D4E5`; it is not a count of 32 ten-byte call frames. The VM uses 10-byte records and an `$80`-byte scan boundary, so the 13th candidate frame still overlaps depth at `$D4E6/$D4E7`. Added this distinction to the WRAM cross-check to prevent the public macro name from being read as a safety bound.

## Map-logic flag persistence and aggregate test-runner repair

Cross-checked the external rule for flag lifetime with local reset/session writes. The map reset helper TDC-writes `$D104–$D133`, so it preserves `$D100–$D103` but only clears the written ranges when caller D is zero. `EnterWorldMap` later TDC-writes `$D100/$D102`, likewise conditional on D being zero. Corrected the initial documentation to leave caller D on the full session path explicitly unresolved and linked the existing reset-scope report. The new `map_logic_flag_persistence_reset_test.c` confirms the helper with D=0 (six checks).

The full aggregate initially exposed that two host/core-specific C harnesses were being compiled with insufficient include flags. Updated `run_synthetic_c_harnesses.py` to route `console_reset_test`, `spc_boot_step_test`, and `sound_boot_upload_integration` through their dedicated build-flag runners. Re-run result: **168 direct C harnesses + 3 dedicated C harnesses + 1 resource-codec smoke passed (172 programs total)**. Python unittest suite: **42 passed**. The suite remains synthetic/source-level and is not a ROM runtime comparison.

## Map-logic call/return integration check

Added `map_logic_call_return_test.c` around the real field-script dispatcher and local `$A9`/`$AA` handler bodies. Its synthetic root/callee fixture checks `$FC..$FE` local/literal arguments, saved return cursor and bank, caller local/condition restoration, depth cleanup, dispatch order, and CPU stack restoration: **7 passed**. The full strict-warning aggregate now passes **169 direct harnesses + 3 dedicated harnesses + 1 resource-codec smoke (173 programs total)**. Added `research/map-logic-call-return-crosscheck.md`. This is source execution with constructed bytes, not proof of authored retail reachability or a ROM-backed runtime comparison.

## Capsule action-effect sentinel handoff

Extended the Capsule action audit through the actual shared `$81:B139` effect runner. The Capsule handler maps a zero lookup high byte to `$FF`; nonzero tested values `$01/$72/$F0` pass through. The shared runner uses `$FF` to skip its ordinary effect child and perform 60 sprite/frame-input iterations, writing `$FF` to frame marker `$7E:12F3`; a non-`$FF` ID calls the effect child. Added `battle_capsule_effect_pause_test.c`; with target count zero, its synthetic `$FF` and `$72` cases pass, including popup order/arguments and caller CPU/stack state. Child services are callbacks; authored table values, target-present entry, retail reachability, and visible timing remain unverified. The full strict-warning aggregate passes **170 direct harnesses + 3 dedicated harnesses + 1 resource-codec smoke (174 programs total)**.

## Capsule action-effect target-count follow-up

Expanded `battle_capsule_effect_pause_test.c` to cross effect IDs `$FF/$72` with target counts 0/2. The actual shared runner calls effect `$9A` first for a nonzero target count, then enters the 60-frame `$FF` pause or calls the selected effect ID. All **4 cases** pass. Re-ran the complete strict-warning aggregate after this expansion: **170 direct + 3 dedicated C harnesses + resource-codec smoke, 174 programs total**.

## Capsule `$72` parent-presentation route

Traced the caller above `$81:B139`: `$81:B08A` treats effect ID `$72` specially, plays `$72` directly, then branches on the action-special-result byte. The nonzero branch loads result-message index `$F1F0`, sets message count one, displays it, and performs a 30-frame wait before return `$81:B0F7`; the zero branch uses `$F1E7`, adjusts the result counter, requests sound `$31`, waits 60 frames and hands off to `$81:8855`. Added `battle_capsule_effect72_result_test.c` for the nonzero branch; it passes with actual presentation logic and callback child services. This does not establish the byte's player-facing meaning or authored Capsule `$72` reachability.

The strict-warning aggregate including that parent-presentation harness passes **171 direct + 3 dedicated C harnesses + 1 resource-codec smoke (175 programs total)**. The existing 42-test Python inventory/extractor suite remains unchanged by this C-only addition.

## Capsule `$72` zero-result branch and counter bounds

Added `battle_capsule_effect72_result_count_test.c` around the actual `$81:B08A` presentation path. With `$72` and special-result byte zero, synthetic starting counters `$0000`, `$FFFE`, and `$FFFF` produce `$0001`, `$FFFF`, and `$FFFF`. Each case checks result-state byte `$7F:F8A2=$02`, message index `$F1E7`, sound `$31`, 60 sprite/frame-input calls, boundary handoff `$81:8855`, and CPU/stack restoration. Child services are callbacks; the user-facing meanings and retail reachability remain unknown.

Full strict-warning aggregate after this addition: **172 direct C harnesses + 3 dedicated C harnesses + 1 resource-codec smoke (176 programs total) passed**.

## Action-special-result encounter producers

Searched the pinned decomp for all named and numeric `$11DD` references. In battle setup, the source-zero/generated field encounter route clears `WRAM_BATTLE_ACTION_SPECIAL_RESULT`, and special-source encounter loading sets it to `$FF`; the special encounter harness already confirms the latter. Added `battle_field_encounter_result_reset_test.c`, which calls the real field encounter loader with six synthetic record entries and a preseeded `$77`, verifies zeroing and six dimension-service calls, and checks return state. The same WRAM address is reused by field/world systems for other values, so this is an encounter-lifetime finding, not a stable global semantic label. Actual special rows and authored Capsule reachability remain unverified.

Full strict-warning aggregate after this addition: **173 direct C harnesses + 3 dedicated harnesses + 1 resource-codec smoke (177 programs total) passed**.

## Map-logic actor wait re-execution

Added `event_wait_actor_reexecute_test.c` to execute the actual VM dispatcher and timer scheduler for `$5F` listed-actor, `$68` direct-actor, and `$6B` leader waits. Each synthetic actor begins busy; the VM yields with timer `$81` and the resume pointer at the wait opcode. A second scheduler pass while still busy re-enters the wait and keeps the cursor at the opcode with timer `$81`; after the actor-state byte changes to idle, the next due pass advances through the following end opcode. All three strict-warning cases pass. The external map-logic description that these waits repeat each frame now has a local cursor-flow test; synthetic command-table words and actor state do not validate retail table bytes or authored list data. The complete C aggregate passes **174 direct harnesses + 3 dedicated harnesses + 1 resource-codec smoke (178 programs total)**.


## SPC pattern instrument command

Extended `spc_pattern_command_test.c` with native `$F7` and `$FF` fixtures. An unmuted track loads synthetic instrument record `$12`, stores tuning and writes DSP source/ADSR registers; an effect-muted track stores ID `$13` but skips tuning/DSP changes. Extended echo-on/off subcommands update the music echo mask and DSP `$4D` through the ownership formula. The focused SPC pattern-command harness now passes 15 checks. The full strict-warning C aggregate passes 178 direct harnesses, 3 dedicated runners, and 1 resource-codec smoke program (182 total). Authored instrument rows, pattern reachability and PCM are not validated.


## SPC extended echo setup commands

Expanded `spc_pattern_command_test.c` with `$FF` subcommands 0–2. Delay stores the setup byte without writing DSP immediately; feedback stores and writes DSP `$0D`; filter selects a synthetic eight-byte FIR record and writes DSP `$0F,$1F,…,$7F`. Together with prior `$FF` echo-on/off coverage, the focused harness passes 21 checks. The full strict-warning aggregate passes 178 direct C harnesses, 3 dedicated runners and 1 resource-codec smoke program (182 total). Preset data and command streams remain synthetic; authored pattern reachability and PCM parity are not established.


## SPC extended envelope commands

Expanded the SPC pattern harness with `$FF` subcommands 8–12. Synthetic DSP state verifies attack low-nibble replacement, decay nibble swap and ADSR mode bit, sustain-level upper-field mapping, sustain-rate low-five-bit replacement, and the envelope marker/value byte. Each case also checks pattern-cursor advance and wait state. The focused harness passes 31 checks; the complete strict-warning aggregate passes 178 direct C harnesses + 3 dedicated runners + 1 resource-codec smoke program (182 total). These tests execute the pinned source against synthetic patterns/DSP state and do not establish authored command reachability or PCM parity.


## SPC echo volume, noise and pitch-modulation commands

Added actual-parser fixtures for `$FF` subcommands 13–20. They check master-scaled combined/per-channel echo volume, preservation of the nonselected channel, the noise-clock five-bit mask, and noise/pitch-modulation on/off masks using the same `(music & owned) | effects` rule as the DSP writers. The focused SPC pattern harness passes 40 checks; the full strict-warning aggregate passes 178 direct C harnesses + 3 dedicated runners + 1 resource-codec smoke program (182 total). Synthetic values exercise source arithmetic and state transitions, not authored song data or PCM parity.


## SPC modulation and phase-inversion commands

Extended parser fixtures cover `$FF` subcommands 21–30 and the no-op routes 5–7. Checks confirm raw tremolo/vibrato depth and speed stores, independent left/right track inversion bits, independent left/right echo inversion bits, preservation of unrelated flags, and no-op operand consumption without state changes. The focused SPC command harness passes 49 checks; the complete strict-warning aggregate passes 178 direct C harnesses + 3 dedicated runners + 1 resource-codec smoke program (182 total). All are synthetic command-stream/state tests, not authored-song or PCM validation.


## SPC extended-command bounds

Added boundary fixtures for `$FF` subcommand values `$1F`, `$20`, and `$FF`. Since the native parser dispatches only values below `EXT_COUNT` (`$1F`), these values skip the command switch while still advancing three bytes and continuing through the next wait command. Tests verify unchanged echo, phase/track flags, and feedback DSP state. Focused SPC pattern-command checks now pass 55; the full strict-warning aggregate passes 178 direct C harnesses + 3 dedicated runners + 1 resource-codec smoke program (182 total). This establishes source behavior for the tested boundary values only, not authored stream presence.


## SPC disabled command-byte route

Added fixtures for pattern bytes `$F5` and `$F8–$FA`, which the source comments identify as stack-corrupting commands unused by songs. The port parser's default route advances one byte; tests confirm that it then processes the next wait and leaves sampled echo/track flags unchanged. Focused SPC command checks now pass 63; the full strict-warning aggregate passes 178 direct C harnesses + 3 dedicated runners + 1 resource-codec smoke program (182 total). This is a source-level behavior check, not evidence about whether retail streams contain these bytes.


## SPC note-event gate and tie routes

Expanded `spc_pattern_note_test.c` through actual `SpcProcessTrackEvents` and `SoundNote`: a positive gate queues a key-on and starts the duration/gate counters; a same-pitch short note while the gate remains open is tied without another key-on; a changed-pitch short note queues a new key-on; an effect-muted track stores its timing without a key-on. Focused note-event checks pass 9 and the full C aggregate passes 178 direct + 3 dedicated C harnesses + 1 codec smoke (182 total). Pitch tables and event bytes are synthetic; authored stream/PCM parity remain unverified.


## SPC gate countdown and DSP key-off timing

Expanded the note harness to capture DSP writes while running `SpcMusicTick`. A synthetic duration-4/gate-2 note queues key-on on its first tick, remains keyed through tick 2, and writes DSP `$5C` key-off on tick 3 while the duration counter still has 2 ticks left; the same tick also consumes the following wait event. Focused note checks pass 12 and the full C aggregate passes 178 direct harnesses + 3 dedicated runners + 1 codec smoke (182 total). The timing route and pitch values are source-tested with synthetic data; original song timing/audio parity remains open.


## SPC percussion lookup path

Added matched and sentinel-miss percussion cases to the actual note-event harness. A matched transposed note selects parallel synthetic pitch/pan/instrument records, writes DSP source/ADSR and tuning directly without updating the normal track instrument ID, then starts note timers. A miss queues key-on before scanning but preserves previous pitch/pan/DSP instrument and does not start timing. Focused note checks pass 17; full C aggregate passes 178 direct + 3 dedicated runners + 1 codec smoke (182 total). Table contents and authored percussion streams remain unknown without ROM-backed data.


## SPC stereo inversion and effect-track fade

Expanded `spc_volume_pan_output_test.c` from four to eight checks. New cases verify stereo per-track left/right inversion, independent echo-channel inversion after the music fade, two’s-complement output bytes, effect-muted per-voice DSP-write suppression, and that an effect track sharing DSP voice 0 bypasses music fade. The focused volume harness and complete 182-program C aggregate pass. All levels and state are synthetic; retail mix/overlap and PCM fidelity remain unverified.


## SPC modulation oscillator carry and phase

Extended `spc_pitch_output_test.c` to execute actual `SpcUpdateModulation`. Synthetic fixtures verify odd-speed carry propagation, vibrato crossing into the sign phase, tremolo 8-bit phase wrap, high-byte sine×depth scaling, zero-tremolo-depth suppression, and zero-vibrato-amount suppression of both oscillator updates. Focused pitch/output checks pass 9; the complete strict-warning C aggregate passes 178 direct harnesses + 3 dedicated runners + 1 codec smoke (182 total). Authored sine data and musical modulation parity remain unverified.


## SPC modulation output overflow boundaries

Added a positive vibrato case where `$FFF0 + delta` wraps to `$1FEE` in the 16-bit pitch output. The volume harness now checks positive and negative tremolo offsets, a post-addition high-bit clamp to `$7F`, and maximal input where 8-bit addition wraps to a low-bit result and bypasses that clamp. Focused checks pass: pitch 10, volume 12; full aggregate passes 178 direct + 3 dedicated C harnesses + codec smoke (182 total). These are synthetic arithmetic cases and not evidence of authored mix or pitch values.


## SPC shared music/effect pitch routing

Added two `SpcWritePitches` cases that follow a shared DSP voice during effect takeover and return. When music track 0 is effect-muted, active effect track 8 supplies the computed pitch to DSP voice 0 and the muted music output buffer remains untouched. Clearing the music mute route sends track 0’s pitch back to that DSP voice while track 8’s own computed buffer remains stored. Focused pitch checks pass 12; the complete C aggregate passes 178 direct + 3 dedicated runners + 1 codec smoke (182 total). Track pitches are synthetic and authored takeover timing remains open.


## SPC shared music/effect volume routing

Added volume takeover and return fixtures to `spc_volume_pan_output_test.c`. Active effect track 8 writes the DSP volume slot shared with effect-muted music track 0 and bypasses music fade; after clearing the mute and deactivating the effect, music track 0 writes the same slot with its fade applied. Focused volume checks pass 14, pitch checks pass 12, and the full C aggregate passes 182 programs. Values and state are synthetic; actual authored effect overlap remains unverified.

## SPC mixed track-volume scaling

Extended `spc_volume_pan_output_test.c` to call `SpcUpdateTrackVolume` for music track 0 and effect track 8, and to check 8-bit wrap when raw `$80` is transformed by `(raw << 1) | 1`. The fixtures verify selection of the separate music/effect group factor and the two high-byte multiplication stages. Focused volume checks pass 17. `python3 projects/lufia2/tools/run_synthetic_c_harnesses.py` passes 178 direct plus 3 dedicated harnesses and the codec smoke program (182 C programs total). All inputs are synthetic; this is not a ROM-backed data or PCM comparison.

Extended the same harness across all 256 pan-byte values at five boundary levels (`$00`, `$01`, `$7F`, `$80`, `$FF`) by calling `SpcWriteVolumes` and checking both DSP channel bytes. This adds 1,280 pan checks; the focused harness now passes 1,297 total checks. The complete strict-warning aggregate passes 178 direct + 3 dedicated C harnesses plus resource-codec smoke (182 C programs total). This checks source arithmetic over selected levels, not authored pan distributions or PCM parity. A follow-up now exhausts all 65,536 raw velocity/music-group byte pairs at raw volume `$FF` and all 256 raw track-volume bytes at a fixed velocity/group pair. The focused harness passes 67,089 checks total; this checks the source transform over the stated input domains, not ROM settings or authored track values.


## SPC pitch-scale byte and word boundaries

Extended `spc_pitch_output_test.c` to run all 65,536 pitch words at scale values `$00`, `$01`, `$7F`, `$80`, `$81`, and `$FF`, covering the two special scales and nearby multiplication boundaries. It also checks all 256 scale bytes at eight pitch edges from `$0000/$0001` through `$FFF0/$FFFF`. This adds 395,264 scale/pitch cases; the focused pitch harness passes 395,276 checks total. The reference calculation uses the documented source interpretation: scale zero doubles modulo 16 bits, `$80` preserves pitch, and other scales compute `(pitch * scale) >> 7`, then clear the low nibble. All data are synthetic; this does not validate authored scale values or SPC hardware output.

## SPC vibrato byte-pair boundaries

Extended `spc_pitch_output_test.c` across all 256 vibrato values × all 256 amounts at five pitch boundaries (`$0000`, `$0100`, `$7FF0`, `$FFF0`, `$FFFF` before the base scale low-nibble clear). The expected path checks the byte-truncated doubled vibrato, 8-bit depth product, pitch high/low contribution, sign branch, and 16-bit wrap. This adds 327,680 cases; the focused pitch harness passes 722,956 total checks with the previous pitch-scale cases. Synthetic values only; this does not establish sine-table contents, authored modulation settings, or DSP audio parity.

## SPC oscillator phase and depth byte domains

Added direct `SpcUpdateModulation` coverage using deterministic synthetic sine bytes. The harness exhausts 256 phases × 256 speeds × both carry states at depth `$D7`, then all 256 phases × all 256 depth bytes with zero speed/carry. It checks phase byte wrap, the 7-bit table index, sign bit, carry update, and high-byte sine/depth product. These 196,608 oscillator cases bring the pitch harness to 919,564 focused checks. This establishes the tested source behavior under synthetic table data, not the retail sine table or audible modulation.

## SPC pan command to DSP output integration

Extended `spc_pattern_command_test.c` with 256 fixtures that feed each possible native `$F2` pan operand through `SpcProcessTrackEvents`, including the following `$F3` wait, then call `SpcWriteVolumes` and assert the two DSP volume channels. This joins operand consumption, pan state, cursor/wait progression, and stereo output in one source-execution path. The focused command harness passes 575 checks; the aggregate C suite is rerun for this update. All pattern values and fixed mixed volume are synthetic, so authored pan usage and PCM remain unverified.

## SPC volume command to DSP output integration

Added 256 `$F1` volume-command fixtures to `spc_pattern_command_test.c`. Each operand runs through the native parser, `SpcUpdateTrackVolume`, music fade, and `SpcWriteVolumes`; assertions check the stored raw volume, group/velocity mixed volume, next wait/cursor, and both centered DSP channels. The command harness now passes 1,087 focused checks after the existing 256 pan integration cases. Inputs use synthetic settings and velocity; authored patterns and PCM remain unverified.


## Battle `$4E` full-width group sum

Extended the actual Battle VM average-actor-stat fixture with all six mask bits set and six synthetic `$FFFF` values. The handler accumulates `$05FFFA` in its 24-bit sum and divides by six through the modeled SNES divider, writing `$FFFF` to the destination. This closes a helper-level input-width gap left by earlier one-/two-member tests. The battle VM harness now passes 765 scenarios. The values and actor records are synthetic; authored group sizes/data and retail VM parity remain open.

The six-member `$4E` audit now also includes a varied-value case: `$FFFF,$FFFE,$FFFD,$FFFC,$FFFB,$FFFA` sums to `$05FFEB`; the actual VM route divides by six and truncates to `$FFFC`. This distinguishes the high-word path and nonzero remainder from the earlier exact all-`$FFFF` mean. Focused battle VM checks pass 766 scenarios total.


## Battle `$12` divider scratch correction

Cross-checked the `$12` operand report against the current source and `dp_scratch.h`. `BattleOpLongDivide` writes the first variable to `DP_SCRATCH_E=$58` (not `$5E`), writes the second variable at `$65/$66`, and uses a 16-bit zero store at `$63`, which clears both `$63` and `$64`. Corrected both report references and made explicit that the opcode does not provide a nonzero `$63/$64` word to the shared 32/16 helper; helper behavior from its other caller is separate evidence. The original-ROM table/bytes and authored operands remain unverified.

The `$12` VM harness now uses its `scratch_high` fixture parameter to seed `$64=$0001` before execution and expects `20/3→6`. The case passes, confirming that the handler’s 16-bit zero store to `$63/$64` clears stale high-word state before entering the shared divide helper. This is a cleanup/boundary check, not a nonzero-high-dividend test. The Battle VM harness now passes 767 scenarios.

## Battle `$12` local selector

Added actual-VM `$12` fixtures with local selectors `$80/$81`. Distinct synthetic battler IDs resolve local bases `$0200/$0300` through `$0A80`; `$0A:52=0` and `$0A:52=1` exercise the `$BE` and `$C1` paths. Both cases read divisor 3 and dividend 20, store quotient 6 only to the selected battler's local slot 0, and preserve slot 1 plus the other battler's sentinel words. The focused strict-warning Battle VM harness passes 769 scenarios. This confirms both local-base branches under controlled fixtures, not authored local operand usage or retail runtime reachability.

## Battle `$13` local result selector

Extended target-average opcodes `$13` and `$15` with destination selector `$82`. `$13` uses `$0A:52=0`, resolving through `$BE` at local base `$1000` to `$7E:1029`; the two-target mean 10 is stored there. `$15` uses `$0A:52=1`, resolving through `$C1` at local base `$1100` to `$7E:1129`; its selected one-target mean 11 is stored there. Both preserve the global destination sentinel. The focused strict-warning Battle VM harness passes 771 scenarios. These fixtures confirm selector/write behavior with synthetic group records, not authored operand usage or retail runtime reachability.

## Battle `$12` divisor-width boundaries

Added `$12` global-selector cases for divisor values `$0100`, `$03E8`, and `$FFFF`, with dividend `$FFFF`, plus `0/1→0`. The actual VM returns `$FF`, `$41`, `$01`, and `$00`, respectively; the previous zero-divisor route remains a separately recorded source behavior. The expanded focused strict-warning Battle VM harness passes 775 scenarios. These fixtures check 16-bit divisor ingestion, quotient truncation at `$FF`, and zero input under synthetic operands; retail operand ranges remain unknown.

## Host-port build check

Rechecked the cached Linux runtime-GL target with `cmake --build build/audit-linux-runtime-gl --parallel 3`; CMake completed successfully and regenerated the build-identity header. The resulting `Lufia2Recomp` is an x86-64 ELF, and `ldd` found no missing shared libraries. This confirms the existing configured host target remains buildable in this workspace; it does not provide a ROM-backed game run.

## Ancient Cave item-price cutoff edge

Made the strict price comparison's threshold discontinuity explicit in the generator report. For floor 59 the cutoff is 60,000 (`$EA60`) and equal price is excluded; at floor 60 the source switches to `$FFFF`, admitting `$FFFE` while still excluding `$FFFF`. This is a source/arithmetic deduction from `CaveCollectItems`, not authored catalog evidence or a ROM-backed fixture.

## INI first-run template checks

Expanded the source-including Lufia INI harness to read back all 46 `config.ini` key/value defaults after `EnsureDefaultConfig` creates the file. Empty defaults are checked as successful matches too. The focused harness now passes 68 checks, including the existing-file-preservation and config/platform creation cases. This verifies the compiled template through the actual static reader; it does not add a live whole-file reset action or test the generic launcher parser.

## INI default-file flush failure

Added a buffered `fopencookie` write-error fixture for both `EnsureDefaultConfig` and `EnsureDefaultPlatformConfig`. The fixture initially failed against the source because each function ignored `fclose` and reported success after the final buffered write failed. Both creators now combine the `fwrite` result with the `fclose` result. The regression fixture fails against the prior implementation and passes with the change; the reader harness now passes 70 checks. The writer harness still passes 5 and the console-reset harness 8. This only changes host config error reporting, not game behavior.


## Dialogue timer strict-expiry regression

Added an actual-source prompt tick fixture for timer 3 / elapsed 3 with close-request state `$08`. The tick increments elapsed to 4, takes the expiry branch, clears the state, and restores CPU stack/bank. Updated the dialogue report and coverage ledger to six cases. The full strict-warning C aggregate passed: 178 direct harnesses, three dedicated runners, and one resource-codec smoke (182 programs total). This remains a synthetic source-level check; authored script operands and retail runtime behavior are open.


## Dialogue prompt button gate

Added actual-handler cases for the zero-timer input branch: held and newly pressed A or L closes a pending prompt, while X leaves it open. This follows the source mask `$80|$20` rather than assuming all face buttons advance. The strict-warning aggregate passed all 182 C programs. Evidence is synthetic and limited to the tick's button gate and close path.


## Exhaustive prompt timer byte pairs

Added an all-pairs actual-handler loop for timer and elapsed bytes (65,536 input pairs). It verifies 8-bit elapsed progression, zero-timer behavior, wait/close selection, and return state. The dedicated harness reports 10 groups passed and the full synthetic C aggregate remains green at 182 programs. Updated dialogue coverage/report with the bounded scope and synthetic-data limitation.


## Battle effect yield handler fixture

Added two direct actual-source tests for the effect VM yield handler: ordinary delay reload and zero delay with a `$FFFF` cursor. Both confirm resume pointer, timer field, accumulator, DBR and stack landing. The strict-warning C aggregate passed 183 programs. Updated the effect VM report and coverage ledger; authored data/runtime timing remain unverified.


## Delay operand to yield composition

Extended the effect yield fixture to run the actual delay command first: it consumes one synthetic operand byte, advances the DP `$C3/$C4` stream pointer, stages slot reload delay, then the yield handler saves the post-operand cursor and reloads the frame timer. The zero-delay direct route remains. Full C aggregate passed all 183 programs; no original effect stream data is claimed.


## Battle effect repeat counter fixture

Added three actual-source repeat cases covering final iteration, repeat-target restoration and zero-count underflow. The strict-warning aggregate passed 184 programs. Updated the effect VM report and coverage ledger; synthetic counter fixtures do not establish authored loop data.


## Battle effect jump and counted loop

Added actual-handler tests for the 16-bit stream jump and the counted LOOP_START→Repeat path. The separate uncounted REPEAT_START/REPEAT_JUMP pair is documented as a distinct cursor field at slot offset `+$05` and remains a future test gap. All 185 aggregate C programs passed.


## Battle effect uncounted repeat pair fixture

Added and verified the source-mapped REPEAT_START→REPEAT_JUMP contract: the 16-bit target replaces the stream cursor, the post-operand cursor is saved at slot `+$05`, and the repeat jump restores it. The complete C aggregate passed all 185 programs. Updated effect documentation to remove the prior untested-pair note.


## All four battle effect loop levels

Extended the actual-handler effect flow harness to cover count-slot and cursor back-edge behavior for all four counted loop levels. Together with word JUMP and the uncounted repeat pair, the six route groups pass. The complete aggregate remains green at 185 C programs.


## Battle effect field branch fixture

Added actual-handler conditional-field branch tests for equal and unequal field bytes. Equal selects the staged branch pointer; unequal restores the saved continuation cursor. Updated the effect VM report and coverage ledger; all 185 C aggregate programs passed. The fixture does not identify authored field semantics or branch values.


## Battle effect skip-argument fixture

Verified that the effect skip-argument handler consumes one byte and advances the DP `$C3/$C4` cursor by one. Updated flow documentation. The source fixture uses synthetic stream bytes; authored data remains unknown.


## Portrait stream selector fixture

Added an 18-case test for valid selector/party-ID combinations and both rejection boundaries. The actual handler resolves the pointer from a synthetic stream-base table; party IDs are supplied through the source's bank-$00 mirror. Updated the effect VM report and coverage ledger. Original table entries/assets remain unverified.


## Stationary actor preset wrapper checks

Added four actual-handler fixtures for stationary, half-turn, stream-angle and diagonal actor presets. The cases verify script operand reads, staged actor fields and post-operand cursor before a full-pool handoff. Authored preset use and rendered behavior remain unverified.


## Moving actor preset wrapper coverage

Expanded the actor preset harness from four to ten actual wrappers by adding unshifted moving, moving half-turn, rightward, upward, stream-angle moving and stream-vertical-speed presets. All use a controlled full-pool handoff and check staged fields, cursor, script pointer and active count. Synthetic-only preset data; successful rendering remains unverified.


## Zero and centered effect-script spawn commands

Added actual-handler fixtures for both script-spawn wrappers, verifying source word, position staging, operand consumption and full-pool boundary. The created script data is synthetic; allocation-to-render behavior remains a separate path.


## Moving actor allocation fixture

Added a successful first-free moving-actor allocation case. It verifies sign extension of `$80/$FF` to `$FF80/$FFFF`, copied effect parameters, script pointer, attributes, zero positions and combined active count. No original stream values or rendered motion are claimed.


## Targeted battle effect script allocation

Added two wrapper-level cases for selected-target script spawning: zero targets and one synthesized enemy. The nonzero case invokes the actual slot finder and validates initialized child fields and counter; all authored target data remain open.


## Two-target script iteration

Expanded the target-spawn fixture to two sequential enemies and slots. It verifies 11-byte enemy record stepping, both child initializations and two count increments; the zero-target case remains. Inputs are synthetic; authored lists are unavailable.


## Target-script pool exhaustion

Added full-pool target-script allocation coverage: all 30 slots active yields the source boundary `$81:8FC2` without incrementing the count. This complements the zero and two-target cases; all inputs remain synthetic.


## Enemy battle-effect script loop boundary

Added `battle_effect_enemy_script_loop_test.c` for the distinct enemy-script dispatch path. Actual source execution confirms one target count reads one 11-byte record's target field; a zero byte count wraps in the do/while decrement and reads 256 synthetic no-target rows. The harness checks stream consumption, Y/stack restoration, no child calls and unchanged active count. This is an abnormal synthetic boundary, not evidence of authored zero-count data or retail reachability; the target records past the known six slots are intentionally not assigned game semantics.


## PC-port rebuild after audit continuation

Ran `cmake --build build/audit-linux-clean-gl --parallel 2`. It regenerated `native_continuations.py` output, rebuilt the changed decomp and host objects, and linked `Lufia2Recomp` successfully. The same workspace's `build/lufia2-pc` path had a CMake cache but no Makefile/build.ninja, so it was not used. The most recent aggregate synthetic run had passed 191 C programs; no ROM-based gameplay run is claimed.


## Python audit suite and CTest registration check

Ran `python3 -m unittest discover -s projects/lufia2/tools -p 'test_*.py' -v`: all 42 tests passed. `ctest --test-dir build/audit-linux-clean-gl -N` reports zero tests. The cache has `SNESRECOMP_PLATFORM_BUILD_TESTS=OFF`, and the root CMake sets it `OFF` with `FORCE`; thus the platform CTests are not part of this build. This is recorded separately from the last passing 191-program C synthetic aggregate. No runtime ROM parity follows from these tool/source tests.


## Refreshed source-data availability check

Repeated the input search across `/workspace`, `/mnt/data`, and `/tmp` for `.sfc`/`.smc` plus `text.dat`, `maps.dat`, and `tables.dat`; no source image or extracted data files were present. Updated the text export report with this active-workspace boundary. Source-only analysis can continue; authored text/map/event extraction and exact-ROM validation still require the ROM file to be mounted in the current workspace.


## Reproducible native/semantic inventory snapshot

Added `tools/decomp_coverage_inventory.py` and fixtures. Against the pinned checkout, it reports 2,307 unique function metadata entries (all `verified`) and, from `build/audit-linux-clean-gl/lufia2-gen/program_manifest.json`, 1,552 M/X-specific native CFG variants: 1,521 AOT-eligible and 31 LLE-only; 34 root contexts. The 329,275 summed instruction observations overlap across variants and are not unique bytes. Cross-checked all three available generated manifests; their node/disposition/root counts agree. Marked the upstream native replay audit's different source revision so its historical 2,305/2,568 figures are not misreported as current. The first fixture run found a test-string mismatch, corrected it; after adding stricter invalid-root validation, the complete Python suite passed 45 tests.


## LLE-only CFG reason breakdown

Extended the inventory tool to group native-manifest rejection reasons and join their entry addresses to function metadata. In the current 31 LLE-only variants, 27 have structural poison/BRK-site reasons, 10 have truncated call continuations, 9 have unproven callee exits/direct-call edges, and 2 carry suppressed indirect-call edges; categories overlap. They group to 30 entry addresses, 21 with named metadata and nine one-instruction BRK entries without a metadata function. Checked pinned `snesrecomp` analyzer logic: structural poison, unproven callee exit, unstable exit, or truncated continuation selects LLE-only; suppressed indirect edge is not sufficient alone. These are generated CFG/AOT reasons, not missing-feature counts. Updated the fixture to use the manifest's actual six-hex-digit address key form after the first run exposed a format mismatch; the final full Python suite passes 45 tests.


## Function source-folder inventory

Extended the metadata counter to validate source references and summarize the first `src/` directory. All 2,307 entries have source paths across 565 distinct files; no referenced path is absent. Folder counts: menu 607, battle 538, field 411, world 297, party 121, system 121, actor 77, item 46, cave 39, text 29, title 21. Explicitly labeled these as source-location counts, since they do not equal feature-completeness totals. The focused test now builds temporary source files and verifies grouping/path existence; the full Python suite passes 45 tests.


## Full PC-port build recheck

Rebuilt the configured Linux Release tree with `cmake --build build/audit-linux-clean-gl --parallel 2`; CMake completed successfully and linked `Lufia2Recomp`. `file` identifies it as an x86-64 ELF, and `ldd` reports no missing shared libraries. `ctest --test-dir build/audit-linux-clean-gl -N` reports zero registered tests, so the existing synthetic harness results remain the available test evidence. No ROM was mounted and no gameplay session was started; this confirms buildability only, not original-ROM parity.


## INI and reset harness recheck

Reran `python3 projects/lufia2/tools/run_lufia_ini_reader_harness.py`; all 70 local reader/default-creator checks passed. Reran `python3 projects/lufia2/tools/run_console_reset_test.py`; all eight caller-boundary checks passed (the expected loader-failure log was emitted by its negative fixture). Full Python discovery with `python3 -m unittest discover -s projects/lufia2/tools -p 'test_*.py'` passed all 45 tests. These results exercise synthetic fixtures and the actual local helper/reset bodies; they do not test the generic runner's actual snapshot decoder or a live game session.


## Arek/Daos scanner regression checks

Added `tools/test_scan_arek_binary_assets.py` with two temporary-fixture tests for supported suffixes, case-insensitive raw ASCII terms, and exclusion of build/Git paths. The pinned checkout scan still covers 22 files / 3,506,133 bytes and finds zero raw `arek`/`arec`/`daos` hits. Full Python `test_*.py` discovery now passes 47 tests. This strengthens scanner reproducibility only; it does not resolve encoded text, numeric trigger references, anonymous art, or the missing exact-ROM/runtime evidence.


## Exhaustive world-map motion arithmetic

Expanded `world_map_motion_state_test.c` from five representative term triples to all 16,777,216 values of the overlapping bytes at `$1244..$1246`. Every actual-source call checks the summed 16-bit A result, carry, return PC, width, DBR and stack; the separate tile-position save case still passes. The focused harness and full strict-warning aggregate both pass; the aggregate remains 189 direct C harnesses + 3 dedicated runners + resource-codec smoke (193 programs). Updated the motion report and coverage ledger. This exhausts the helper's synthetic input domain but does not supply authored motion terms or establish their game meaning.


## Motion-record loader width boundary

Expanded `world_map_motion_records_test.c` with all three invalid M/X-width combinations. Each calls the actual `$86:9470` loader and verifies its boundary result plus unchanged table, DP, destination, registers, DBR and stack. Both existing active-path fixtures still pass. The focused strict-warning executable reports five passing cases; authored table contents remain open.


## Exhaustive world tile-class lookup

Expanded `world_map_tile_class_lookup_test.c` from eight representatives to 2,048 actual-source cases crossing all 256 tile IDs, both primary/secondary list branches, and all four coordinate parities. Synthetic class bytes cover every byte value per branch/parity; the helper's `$F0` mask, index arithmetic, return PC, DBR and stack all pass. This validates the byte-domain lookup mechanics, not retail class-table contents or terrain meaning.


## Exhaustive world-map move gate

Expanded `world_map_move_gate_test.c` to 5,376 actual-source cases. The sweep crosses all staged class bytes with active state, zero/nonzero vehicle kind, special-state zero/nonzero, and button bit `$80`; separate domain sweeps cover every vehicle-kind byte, special-state byte, and button byte in the relevant branches. The test checks the east-step coordinate, accepted/rejected carry/PC, moving flag, child-call count and stack restoration. A child stub returns the actual restore routine boundary on one path, so that child's internals are not included. Inputs are synthetic; the tile-class table and gameplay class meanings remain unknown.
# 2027-01-01 — Exhaust the world-map region pending/state gate

Extended `tools/world_map_region_gate_test.c` from two examples to all 65,536 byte combinations of target-pending and target-state, executing the actual `$86:9E4F` function. The matrix confirms the child search is skipped only for nonzero pending with state 2; the remaining cases take the synthetic no-region route, clear `$09ED`, preserve move phase `$11E3`, and return with the expected PC/stack/DBR. The focused strict-warning build and run passed. Updated the region-transition report and coverage row. This verifies the local source gate with synthetic memory only; it says nothing about retail authored region data or runtime reachability.


## 2027-01-01 — Exhaust world-map object index byte IDs

Added `tools/world_map_object_index_test.c` around actual `$86:E709` and `$86:E6F3`. All 256 possible 8-bit IDs are checked against the source-derived `$1469 + ID * $1D` address, including X-vs-DP output placement and return PC, stack, DBR and width postconditions. The focused test now passes 519 checks. The strict-warning focused test passed. This verifies the helper arithmetic only; it does not establish that every ID points to an authored/valid object record.


## 2027-01-01 — Exhaust vehicle activation selector byte

Expanded `tools/world_map_vehicle_activation_test.c` from two examples to all 256 byte values at `$86:A1C5`. Each test supplies a synthetic song byte at `$86:A410 + selector` and verifies the selected value reaches `$86:D35D`, alongside player-object Y, active selector, phase and flag writes. The strict-warning focused test passed all 256 cases. This does not identify valid authored vehicle kinds or original song-table contents.


## 2027-01-01 — Exhaust vehicle restore value domains

Expanded `tools/world_map_vehicle_restore_test.c` to 65,536 runs through the actual `$86:A1EC` path. The loop covers every 16-bit X word and, through a bijective mapping, every 16-bit Y word; player ID, pose and animation bytes also span their full byte domains. Each run checks the object copies, selector/phase/active clears, child order and CPU return state. The strict-warning focused run passed. This is synthetic source execution, not confirmation of authored return-object records or child internals.


## 2027-01-01 — Exhaust world-map scene-input alignment gate

Added `tools/world_map_scene_input_gate_test.c` around `$86:96BC` with all 65,536 position-byte pairs. It confirms both low nibbles must equal 8 to continue; the centered fixture reaches the expected mode-0 child and off-center inputs return before it. Focused strict-warning test passes. This verifies source-level alignment gating only, not frame timing or retail input reachability.


## 2027-01-01 — Exhaust maybe-read input map-mode gate

Added `tools/world_map_maybe_input_gate_test.c` around `$86:9758`. All 256 map-mode bytes execute; values with bit 7 set skip `$86:9766`, while other values dispatch it. The harness verifies return PC, stack, DBR and width state. Strict-warning focused run passes. This establishes only the source bit gate, not the map-mode meaning or authored runtime states.


## 2027-01-01 — Cover world-map direction-table dispatch

Added `tools/world_map_direction_dispatch_test.c` around public `$86:9766` input handling. All 256 DP `$47` values run with neutral action input and centered coordinates against a synthetic 16-word table. The test verifies index `(input & $0F) * 2`, selected child target, DP `$54` clear and returned CPU state. Strict-warning focused run passes; synthetic table values do not identify original movement targets or valid input combinations.


## 2027-01-01 — Trace view-input action branch

Static-traced `ReadViewInputBody` (`$86:9786`): DP `$46` bits `$10/$80` gate region search `$86:9EDD`; only its carry-set route reaches `$86:9A71`. Class `$40` falls through to view-direction handling, `$30` selects song `$12` and calls `$86:D35D` then `$86:A0C6`, and other classes call `$86:A0B9`. Carry clear from search skips class lookup. Updated vehicle/input report, coverage and project state. This records local source control flow only; class semantics and authored reachability remain unknown.


## 2027-01-01 — Exhaust world-map view-input dispatch

Added `tools/world_map_view_input_dispatch_test.c` around public `$86:9766`. All 65,536 `(DP $46, tile-class)` byte pairs run with synthetic region-search carry and heading-table data. It verifies the `$10/$80` action gate, class `$30` song/scene-07 route, other non-`$40` scene-03 route, `$40` and no-action direction continuation, expected child order and return PC. This is source-model coverage with synthetic responses; original table values, class meanings and retail reachability remain unverified.


## 2027-01-01 — Exhaust target-state-1 input gates

Added `tools/world_map_target_state_one_input_test.c` around public `$86:9766` for all 65,536 DP `$46/$47` byte pairs with target state 1. The controlled tile-class response `$30` allows the real handler to continue; the test checks the `$20/$80` class-query gate, low-nibble direction-table selection, DP `$54` clear, child order and return state. Focused strict-warning test passes. Tile class and direction entries are synthetic, not authored ROM values.


## 2027-01-01 — Cover world-map encounter reject gates

Added `tools/world_map_encounter_gate_test.c` around actual `$86:9C71`. It runs 65,791 rejected-gate fixtures: all disabled/map-mode byte pairs, plus every nonzero encounter-lock byte with disabled and mode clear. Every case checks no child/RNG dispatch, copying `$11E3` to `$11E4`, return PC and CPU state. This verifies rejection flow only; eligible chance and authored encounter selection remain open.


## 2027-01-01 — Cover normal world-map encounter chance gates

Added `tools/world_map_encounter_chance_test.c` around actual `$86:9C71`. All 65,280 `(current step, previous step)` pairs with previous `$00..$FE` run under clear disabled/mode/lock gates and controlled RNG result 0. The harness verifies the six-step minimum, duplicate-count rejection, random call eligibility, `min(current + $D6, $FF)` bound, rejection below `$DC`, previous-count copy, and CPU state. Previous `$FF` is deliberately excluded because it immediately accepts and enters selection, which needs authored table fixtures.


## 2027-01-01 — Cover previous-count `$FF` encounter bypass

Added `tools/world_map_encounter_wrap_gate_test.c` for all 256 current step-count bytes with previous count `$FF`, special-encounter selection enabled, and the `$09E0` special lock set. It confirms the normal chance bypass reaches the special-lock read, then rejects before RNG/group choice and remembers the current count. Focused strict-warning test passes. The unlocked special-selection path remains untested here.


## 2027-01-01 — Exercise special encounter selector arithmetic

Added `tools/world_map_special_encounter_index_test.c` around `$86:9C71` with previous count `$FF` to bypass the bound-100 check. It runs all 256 party-level bytes against scaled RNG values 0–5 (1,536 cases), verifies the `$86:9DC7` synthetic group-table index, kind 3, enabled flag, and then deliberately unwinds at the next encounter child. Formula verified: `random + floor(min(max(level - 30, 0), 18) / 2)`, giving indices 0–14 in this selector. No authored group data or battle execution is claimed.


## 2027-01-01 — Verify region encounter selector and empty weights

Added `tools/world_map_region_weight_empty_test.c` with all 65,536 byte-valued tile coordinate pairs. It verifies the actual long read address `$7F:E000 + ((tileY & $FC) << 4) + (tileX >> 2)` and the zero-total-weight exit `$86:9D56`, with no RNG/child dispatch. The focused strict-warning test passes. Tile-list and weight bytes are zeroed synthetic fixtures, so this does not verify authored map/encounter data.


## 2027-01-01 — Trace weighted encounter boundary behavior

Added `tools/world_map_region_weighted_choice_test.c` with 18 synthetic weight/choice cases across sparse rows, zero prefixes, cumulative boundaries and five `$FF` weights (16-bit total 1275). It confirms the actual loop decrements cumulative sum before comparing: zero cumulative prefix wraps to `$FFFF` and selects the first row under the unsigned compare. Both `$10`/other tile-class kind writes are checked; encounter handoff is deliberately unwound before battle. Whether authored rows use zero prefixes remains unknown.


## 2027-01-01 — Exercise world weighted choice through actual scaled RNG helper

Expanded `tools/world_map_region_weighted_choice_test.c` so `$86:9D37` dispatches the actual `$86:9E3B` scaled-word helper, which in turn calls actual `$86:A52F` 16×16 multiplication. The fixture models the SNES 8×8 multiplier registers and supplies controlled raw RNG bytes; all 18 requested selector values are reproduced by the real helper composition. Strict-warning focused compile/run passes. This strengthens the synthetic arithmetic path only; the RNG algorithm is controlled and authored weights remain unavailable.


## 2027-01-01 — Exhaust world weighted-choice RNG word inputs

Extended `tools/world_map_region_weighted_choice_test.c` to sweep every 16-bit raw RNG word for a five-entry synthetic weight row totaling 1275. Each case executes actual `$86:9E3B`, actual `$86:A52F`, the modeled SNES multiplier registers, and the weighted group-selection path; the scaled choice and selected group are checked. All 65,536 raw words pass in addition to the 18 selected boundary/sparse cases. This establishes the input-to-selector mapping for this synthetic total only, not the authored table or RNG-state sequence.

## 2027-01-01 — Recheck host INI and console-reset boundaries

Reran the actual-source Lufia INI reader harness (70 checks), Lufia INI writer harness (5 checks), generic host config round-trip test, and `ResetConsole` harness (8 checks). All passed. This reconfirms parser/default and writer behavior plus the synthetic reset caller's SRAM-preservation and failure branches; it still does not decode corrupted runner snapshots, inject filesystem write failures, or compare live host files.


## 2027-01-01 — Sweep multiple weighted encounter totals

Expanded the exhaustive raw-word sweep in `tools/world_map_region_weighted_choice_test.c` from only total weight 1275 to six totals: 1, 255, 510, 765, 1020, and 1275. All 65,536 raw words at each total pass through actual `$86:9E3B`, `$86:A52F`, synthetic multiplier-register behavior, and group selection: 393,216 raw-word cases plus the 18 sparse/boundary cases. This broadens only synthetic arithmetic coverage; no authored weight table is present.


## 2027-01-01 — Cover spell-action MP and status boundaries

Expanded the actual `$85:B452` Battle VM `$2C` spell-action fixtures with exact-MP-equals-cost and sufficient-MP-plus-blocking-status cases. The harness now checks four usable/rejected combinations, including successful 120-frame wait setup and no wait on rejection. The focused strict-warning run passes; the Battle VM aggregate is now 777 scenarios. All spell records and actor stats are synthetic, so original spell values and runtime use remain open.


## 2027-01-01 — Exercise every spell-record pointer ID

Added `tools/spell_record_loader_test.c` for actual `$81:F414` (`Lufia2LoadSpellRecord`). Across all 256 spell-ID byte values, synthetic relative pointer entries resolve into bank `$95`; each fixture verifies the 8-byte prefix, zero terminator, 11-byte suffix, untouched trailing guard, DBR/stack restoration, and caller widths. The memory bus models low-WRAM mirrors for the loader's DBR `$95` absolute scratch accesses. Synthetic table/record bytes only; no authored spell catalogue is claimed.


## 2027-01-01 — Sweep all masked item-record IDs

Added `tools/item_record_id_sweep_test.c` for actual `$81:F1C5` (`Lufia2LoadItemRecord`). It covers all 512 masked item IDs `$000..$1FF` with distinct synthetic pointer entries and name rows. Each case checks record-pointer resolution, nine copied direct bytes, zero-mask optional fields, 12-byte name/space trimming and terminator, plus CPU/DBR/stack/width restoration. Strict-warning focused test passes; authored table data remains unavailable.


## 2027-01-01 — Join Capsule ability unlock to battle VM

Added `tools/capsule_unlock_battle_vm_integration_test.c`. It composes actual party-side ability-mask construction, selected-flags resolution, Capsule-record lookup, and `Lufia2CapsuleUnlockAbility` with the actual battle VM `$3F` branch using one WRAM-mirrored bus. Two synthetic cases show a valid record setting learned word `$0008` for ID 2/form 2/ability 3 and causing the corresponding battle branch, while an absent record leaves the word clear and falls through. This validates the source storage/bit-slice join, not authored records or the active Capsule pointer in retail battles.
## 2027-01-01 — Wire host config fixture into the aggregate runner

The full synthetic C runner tried to compile `generic_config_semantics_test.c` as a decomp harness, but that test depends on the pinned host launcher's `config.h` and generated parser object. Added it to the existing dedicated-runner list so `run_generic_config_roundtrip.py` supplies the correct include paths and linked parser. The dedicated runner passes both the dependency round-trip test and the local 23-check semantics fixture; the configured `Lufia2Recomp` target also builds successfully. A subsequent aggregate rerun was interrupted during a long-running harness and therefore is not recorded as a full pass. No game behavior changed and no ROM runtime was used.
### Native SPC snapshot callback integration

Replaced the snapshot callback fixture's canned SPC bytes with the actual `lufia2_spc_native.c` save/load implementation. The callback runner confirms the native `L2SD` v1 header is 32 bytes in this build and round-trips a one-entry synthetic access queue with a due time stored relative to `Apu.cycles` and rebased during load. The top-level callback case also reaches the actual MSU, PPU-port, and movie-mark code. APU/SPC hardware execution symbols are stubbed because this test isolates serialization; authored/live queue contents remain untested. The focused runner passes.

### APU frame-clock snapshot integration

Replaced the snapshot fixture's canned APU-clock bytes with `lufia2_apu_clock_state.c`. The 36-check runner now verifies the actual 48-byte state record, staged load followed by application of the four 64-bit frame-clock fields and extended-timing flag, and rejection of invalid version, nonzero reserved field, and out-of-range extended flag. SPC loader checks reject step counts above 6 and queue counts above 8192 before reading payload. Invalid clock state joins the runtime's execution-valid check. Actual callback coverage now includes MSU, native SPC, APU clock, PPU ports and movie mark; runner residue and achievements remain fixtures. The focused run, full 215-program strict-warning aggregate, and configured `Lufia2Recomp` build pass.

### Actual runner execution-residue callback

Replaced the synthetic runner residue callback with pinned runner `common_rtl.c` implementations of `RtlSaveExecutionState`, `RtlLoadExecutionState`, and `RtlApplyExecutionState`. The focused callback harness now confirms the raw RBRS v6 record and current ABI size, rejects mismatched size, magic, and version, restores synthetic CPU A/X values, and keeps the live `CpuState.ram` pointer instead of restoring the serialized null pointer. The real residue capture/apply path uses fixtures for APU port scheduling, refresh timing, interpreter bridge bytes, HDMA pending state, PPU rollback residue, and CX4 serialization; these are isolated module boundaries. A further case removes the optional APU clock record from the synthetic extension and confirms the PPU record remains aligned and loads successfully, legacy fallback disables extended timing, and existing clock values are retained. The updated focused runner passes 54 checks, the full 215-program strict-warning aggregate passes, and the configured `Lufia2Recomp` target builds.
## Field vehicle-transition caller fixture

Extended `field_vehicle_transition_test.c` to eight cases for actual `$8E:BBAF` behavior. Synthetic `$83:FB71` child replies check both required terrain attributes `$06`; the `$83:FB12` child now invokes actual `Lufia2ActorMovementStep` using the four direction-table words present in the checked-in USA listing at `$83:FB1A` (not independently checksum-verified against retail). Coverage includes first/second-cell rejection, saved-map mismatch, saved-coordinate mismatch, all four directional steps, and accepted `$49` actor-update queueing, including carry and return state. The focused strict-warning executable, full 216-program aggregate, and configured `Lufia2Recomp` build pass.

### Shared push occupied-target path

Added `tools/field_push_occupied_target_test.c` around actual `$80:DCDA` and `$83:C079`. Thirty-two synthetic flat-map fixtures use the real map-cell/height and direction-step helpers plus an SNES multiplier model; each secondary actor slot in turn occupies destination `(4,6)` for a pending object at `(4,5)`. Every run returns at `$80:DD05` without claiming/updating the pushed actor. The focused strict-warning run passes all 32 cases; the aggregate passes 209 direct harnesses, 7 dedicated runners, and one resource-codec smoke program (217 total). Inputs are synthetic; no retail map/runtime parity is established.

### Pending-object coordinate search

Added `tools/field_pending_object_search_test.c` for the actual 48-slot coordinate finder. The strict C11 harness checks each slot as the sole match, first-match behavior when slots 3 and 47 share coordinates, and a full miss returning X=48 with carry set; all 50 cases check return and CPU/stack state. Inputs are synthetic and do not establish authored map occupancy.

### Pending-object state composition

Added `tools/field_pending_object_state_test.c` around actual `Lufia2FieldPendingObjectState` and its actual 48-slot finder. Forty-eight synthetic joins select distinct pending record bytes and state bytes; one missing-coordinate case verifies the carry-set return. All 49 cases check the mapped value or miss state plus CPU/stack return. Authored record contents remain unknown.

### Field actor claim allocator

Added `tools/field_claim_actor_slot_test.c` for actual `Lufia2FieldClaimActor`. Forty synthetic cases place one eligible candidate at each actor index and verify the selected slot, reservation sentinel transition, claimed ID, actor state/flags, tile-coordinate copy, return PC and CPU/stack state. The test explicitly writes actor fields through bank `$7E`; initial bank-zero fixture writes exposed and corrected an address-space setup mistake before the focused run passed. The refreshed strict-warning aggregate passes 212 direct harnesses, 7 dedicated runners and one resource-codec smoke program (220 total), and the configured port build succeeds.

### Accepted object-push continuation

Added `tools/field_push_allowed_claim_test.c` for the actual `$80:DCDA` accepted path. Four fixtures execute down/left/up/right table branches, claim actor slot 0, place it on the object's source tile, update the destination attribute bit `$08`, and complete at `$80:DD85` with the caller stack/DB restored. The fixture uses map-attribute `$80` as the early-allow route and synthetic coordinates/tables. The refreshed strict-warning aggregate passes 213 direct harnesses, 7 dedicated runners, and one resource-codec smoke program (221 total); the configured port build succeeds.

### Pending initializer clear semantics

Added `tools/field_pending_initializer_clear_test.c` for actual `Lufia2FieldInitializePendingObjects` with an empty synthetic record list and two returned child stubs. Its 241 checks cover all 192 pending-tile bytes, all 48 X/Y/flag bytes, untouched pending-record IDs, the final child targets/inputs and CPU return state. The test confirmed that `ClearPendingObjectTiles` leaves A16 enabled; `ClearPendingObjectCoordinates` then clears all 48 bytes in four-byte groups. This corrects the initial fixture assumption that only even indices changed. The refreshed strict-warning aggregate passes 214 direct harnesses, 7 dedicated runners and one resource-codec smoke program (222 total), and the configured port build succeeds.

### Pending initializer populated list

Added `tools/field_pending_initializer_records_test.c` for the actual pending-object initializer with a nonzero list offset, two nonadjacent slot IDs (2, 47), and `$FF` terminator. The real parent executes two controlled `$83:FB51` child returns that supply fixture map keys; the harness checks X/Y/flag/key writes, untouched unlisted IDs, final event/timer child order, and CPU return state (51 checks). This establishes the source parser/child contract only, not authored map contents. The refreshed strict-warning aggregate passes 215 direct harnesses, 7 dedicated runners and one resource-codec smoke program (223 total); the configured port build succeeds.

### Pending initializer with real map-cell probe

Replaced the `$83:FB51` key stubs in `field_pending_initializer_records_test.c` with the actual `Lufia2FieldProbeObjectState` path. The synthetic fixture sets three layer cells, section width, layer base, metatile-attribute table base, and attribute bytes; a test-local SNES multiply-register model supplies the `Y * width` product used by the actual cell-index helper. Two high-gate cell attributes `$21/$2E` return those keys; low-gate `$0A` leaves the metatile-table index in X and the parent’s 8-bit `TXA` stores low byte `$22`. The three keys flow into pending slots 2/47/23. All 52 focused checks pass, including list terminator, untouched slots, event/timer child order and CPU return state. This is source composition over synthetic map data, not an authored-map or hardware-runtime check. The refreshed strict-warning aggregate passes 215 direct harnesses, 7 dedicated runners and one resource-codec smoke program (223 total); the configured `Lufia2Recomp` target builds successfully.

### Pending list slot bound

Added a synthetic slot-ID-48 record to the same actual initializer path. The source has no slot-range rejection before indexed writes: X[48] aliases pending Y[0], Y[48] aliases Pending-Object-Record[0], its probe key is written at Pending-Object-Record+48, and flags[48] aliases `WRAM_FIELD_OBJECT_SPRITE_ALLOCATION[0]`. The 56-check focused run passes. The full strict-warning aggregate also passes 215 direct harnesses, 7 dedicated runners, and one resource-codec smoke program (223 total); the configured `Lufia2Recomp` target builds. This establishes source behavior for malformed/synthetic input only; whether any authored map list contains slot 48 or higher remains unknown.

### Pending-list offset copy provenance

Traced `$7E:F028` into the header block-move path. `Lufia2FieldLoadMapHeader` selects the ordinary or Cave header pointer, places it in X, sets Y=`$F000`, loads the first header word into A, then calls `$83:057D`; actual `Lufia2RamBlockMove` copies `A+1` bytes from X to Y. Therefore `$F028` is populated from source-header offset `$28` whenever the copied block reaches that offset (`A >= $28`). The pending initializer is the sole direct symbolic consumer found, while no separate symbolic writer exists. This narrows the loader-to-consumer provenance but does not prove per-map header length/content or rule out intervening generic writes/child mutations; the source-backed report was updated accordingly. No ROM-backed assertion was added.

Checked the pinned USA program listing for the surrounding call sequence: one site calls `$83:B5D3` then `$83:B53B` consecutively (header load then map install), while other header-load sites have no immediate install or place additional calls between them. No literal direct store to `$7E:F028` is present in that listing search. Recorded this as call-order evidence only; generic block copies, bank mirrors and child side effects remain possible overwrite sources. No runtime-parity claim or code test was added.

### Pending slot-ID full-byte sweep

Added `tools/field_pending_slot_id_sweep_test.c` to run the actual pending initializer once for every non-sentinel byte ID `$00..$FE` with controlled probe/event/timer child returns. All 255 cases pass; the expected X/Y/flag/key writes land at each WRAM array base plus the byte ID, and CPU return state is restored. The sweep confirms no acceptance/range gate in this source path for those byte values, not authored list contents. Strict-warning aggregate now passes 216 direct harnesses, 7 dedicated runners and one resource-codec smoke program (224 total); `Lufia2Recomp` builds. Updated README, project state and the map-record report.

### Map header copy to pending-list offset integration

Extended `tools/field_map_header_copy_pending_offset_test.c` into an end-to-end synthetic chain. It runs actual `Lufia2FieldLoadMapHeader`, `$83:057D`/`Lufia2RamBlockMove`, `Lufia2FieldInitializeMapEvents`, `Lufia2FieldInitializePendingObjects` and `$83:FB51` map-cell probe. A `$60`-byte header copied from bank `$90` places pending-list offset `$0050` at source `$28`; the list at `$F050` contains slot 2, `(4,5)` and `$FF`. A synthetic layer/metatile cell returns key `$21`; pending slot 2 receives X/Y=`4/5`, flag `$80`, key `$21`. Header/pending child order, both terminators, offset persistence and CPU stack/bank restoration are checked. The focused strict-warning harness passes. The full strict-warning aggregate passes 309 direct + 13 dedicated + 1 resource smoke = 323 C programs, and the Linux-GL build succeeds. The integrated bytes are synthetic, not authored map data or ROM parity.

### Header copy length boundary

Added `tools/field_map_header_copy_length_boundary_test.c`, running actual `Lufia2FieldLoadMapHeader` and the actual RAM block move for first header words `$27`, `$28` and `$29`. With destination sentinels, `$27` leaves F028 unchanged, `$28` copies source offset `$28`, and `$29` copies the additional high byte at `$29`; a seeded F030 record terminator stays available for the scan. All three focused cases pass and CPU return state is restored. This validates the `A+1` byte boundary only, not authored header lengths or whether short headers occur. The refreshed strict-warning aggregate passes 218 direct harnesses, 7 dedicated runners and one resource-codec smoke program (226 total); the configured port target builds.

### Ancient Cave room rectangle fill

Added `tools/ancient_cave_room_rectangle_test.c` for actual `Lufia2CaveFillRoomRectangle`. It enumerates 748 in-domain rectangles from column 1–8, row 4–14, width/height 1–4 under the generator's strict `<9` / `<15` fit tests. All 192,236 cell checks pass: empty interior cells receive the fill marker, one seeded occupied cell is preserved, and all exterior grid cells stay zero; helper PC/PB/stack are checked. This does not validate the random room-candidate stream or complete generated floors. Full strict-warning aggregate passes 219 direct harnesses, 7 dedicated runners and one resource-codec smoke program (227 total), and the configured port target builds.

## Ancient Cave occupied-cell counter

Added `tools/ancient_cave_occupied_cell_count_test.c` around the actual `$83:9B27` room-grid scan. All 257 occupancy counts from 0 through 256 pass with varied nonzero marker bytes. The stored count is 8-bit, so 256 occupied cells wrap to `$00`; reachability of that grid state is unknown. The focused strict-warning harness passes. The full strict-warning aggregate passes 220 direct harnesses, 7 dedicated runners, and one resource-codec smoke program (228 total); the configured `Lufia2Recomp` target builds. These remain synthetic/code-level checks, not a retail ROM parity run.

## Ancient Cave room-link queue append

Added `tools/ancient_cave_room_link_queue_test.c` for the actual `$83:9D39` append helper. Fourteen assertions over cursor offsets `$0000`, `$0001`, `$00FE/$00FF`, `$0100`, and `$01FE/$01FF` check the queued A byte, 16-bit cursor advance, preserved Y, and caller PB/stack. This confirms the append primitive under synthetic bus state; maximum queue length, terminator policy, and generated room-pair reachability remain open. The full strict-warning aggregate passes 221 direct harnesses, 7 dedicated runners, and one resource-codec smoke program (229 total); the configured `Lufia2Recomp` target builds. This remains synthetic source-level evidence, not retail ROM parity.

## Ancient Cave room-cell link traversal

Added `tools/ancient_cave_room_cell_link_test.c` for actual `$83:9B62`. Three source-execution fixtures cover an up-neighbor room-ID mismatch, a down-neighbor mismatch, and a same-ID horizontal neighbor. They confirm vertical edge indices are appended for the two mismatches, reachable cells receive bit 7, and same-ID horizontal adjacency is followed without an appended link. Queue capacity/exhaustion, horizontal mismatches, larger generated graphs and retail reachability remain unverified. The strict-warning aggregate passes 222 direct harnesses, 7 dedicated runners, and one resource-codec smoke program (230 total); the configured `Lufia2Recomp` target builds. These checks use synthetic conditions and do not establish retail ROM parity.

## Ancient Cave clear grid marks

Added `tools/ancient_cave_clear_grid_marks_test.c` around actual `$83:9B18`. It places all 256 byte values into the 256 grid cells and verifies the helper applies `AND #$3F` everywhere: the six-bit room ID remains and visited/corridor bits 6/7 are cleared. All 256 cell checks pass with caller PB/stack preserved. This confirms the helper's mask, not its caller timing or authored room distribution. The full strict-warning aggregate passes 223 direct harnesses, 7 dedicated runners, and one resource-codec smoke program (231 total); the configured `Lufia2Recomp` target builds. These checks use synthetic conditions and do not establish retail ROM parity.

## Ancient Cave room-component merge

Added `tools/ancient_cave_room_component_merge_test.c` for actual `$83:9BDD`. One fixture flood-fills two adjacent cells with room ID 3, confirms both IDs survive, the visited counter is 2, and a separately pre-marked grid cell loses bit 7 during cleanup. A second fixture requests absent ID 4 and checks the `$83:9BED` early return leaves seeded cells unchanged. Singleton rooms, disconnected components, generated maps and shape/corridor output remain open. The full strict-warning aggregate passes 224 direct harnesses, 7 dedicated runners, and one resource-codec smoke program (232 total); the configured `Lufia2Recomp` target builds. These checks use synthetic conditions and do not establish retail ROM parity.

## Ancient Cave cell origin mapping

Added `tools/ancient_cave_cell_origin_test.c` around actual `$83:9B48`. All 88 valid room-grid cells in columns 1–8 and rows 4–14 pass the source-derived packed-coordinate expectation `(6*column, 6*(row-1))`, with return PC/PB/stack checked. The helper arithmetic is confirmed under synthetic registers; renderer alignment and original floor data remain unknown. The full strict-warning aggregate passes 225 direct harnesses, 7 dedicated runners, and one resource-codec smoke program (233 total); the configured `Lufia2Recomp` target builds. These checks use synthetic conditions and do not establish retail ROM parity.

## Ancient Cave stair offset arithmetic

Added `tools/ancient_cave_stair_offset_test.c` around actual `$83:9B3C`. All 65,536 packed coordinate words pass: the high byte increases by 2 and low byte by 3, with independent 8-bit wrap. Return PC/PB/stack also pass. This establishes helper arithmetic, not the displayed stair placement. The full strict-warning aggregate passes 226 direct harnesses, 7 dedicated runners, and one resource-codec smoke program (234 total); the configured `Lufia2Recomp` target builds. These checks use synthetic conditions and do not establish retail ROM parity.

## Ancient Cave packed cell index

Added `tools/ancient_cave_cell_index_test.c` around actual `$83:9CCB`. All 65,536 row/column byte pairs pass the source formula `((row & $0F) << 4) | column`, including high-column-nibble overlap, with A byte and zero-extended X16 checked. This confirms packing arithmetic; valid caller ranges and correspondence with rendered cell-origin coordinates remain unknown. The full strict-warning aggregate passes 227 direct harnesses, 7 dedicated runners, and one resource-codec smoke program (235 total); the configured `Lufia2Recomp` target builds. These checks use synthetic conditions and do not establish retail ROM parity.

## Ancient Cave block/tile offsets

Added `tools/ancient_cave_tile_offset_test.c` around the actual `$83:9CD6`, `$83:9CF3`, and `$83:9D68` helpers. All 65,536 row/column byte pairs pass through each entry point (196,608 calls), confirming `((row << 5) * 3) + 2*column` for block X and `((row << 6) * 3) + 2*column` for tile Y, modulo 16 bits. Poisoned companion bytes confirm byte masking/load behavior. This checks arithmetic, not authored geometry or rendered alignment. The full strict-warning aggregate passes 229 direct harnesses, 7 dedicated runners, and one resource-codec smoke program (237 total); the configured `Lufia2Recomp` target builds. These checks use synthetic conditions and do not establish retail ROM parity.

## Ancient Cave unvisited-cell search

Added `tools/ancient_cave_find_cell_test.c` around actual `$83:9D23`. It passes all 241 singleton target indexes `$00..$F0`, descending ordinal selection, high-bit marked-cell exclusion, the `$F1..$FF` range exclusion, and ordinal miss behavior (245 cases total). Random ordinal generation and complete generated-floor connectivity remain open. The full strict-warning aggregate passes 229 direct harnesses, 7 dedicated runners, and one resource-codec smoke program (237 total); the configured `Lufia2Recomp` target builds. These checks use synthetic conditions and do not establish retail ROM parity.

## Ancient Cave random cell picker

Added `tools/ancient_cave_pick_cell_test.c` for actual `$83:9D11` composed with the real random-byte and cell-finder paths, and a synthetic Mode 7 multiplier. Four fixtures verify the first/third ranks among three cells, a high-bit-marked cell followed by residual-rank retry (which selects the first eligible cell on scan two), and empty eligible-set carry-clear. Every case consumes exactly one RNG byte. The retries do not establish arbitrary occupancy behavior or generated-floor distributions. The full strict-warning aggregate passes 230 direct harnesses, 7 dedicated runners, and one resource-codec smoke program (238 total); the configured `Lufia2Recomp` target builds. These checks use synthetic conditions and do not establish retail ROM parity.

## Ancient Cave object-placement probe

Added `tools/ancient_cave_object_probe_test.c` for actual `$83:99D3`. It passes all 65,536 candidate byte-coordinate pairs against two controlled placed-object records and four wrap-edge start fixtures (65,540 checks). The start-neighborhood byte comparisons are covered at their inclusive/exclusive edges. In the size-bit branch, the source loads the size byte, increments it when bit 0 is set, then compares that value with the candidate column without reloading the placed object's column; a fixture demonstrates the consequence. The program listing has the same source-level instruction sequence. This is an unresolved interpretation: absent the exact retail ROM and authored tables, it cannot be classified as intended game behavior, a decompilation defect, or a mislabeled field. The complete strict-warning aggregate passes 231 direct harnesses, 7 dedicated runners, and one resource-codec smoke program (239 total); the configured `Lufia2Recomp` target builds and `git diff --check` passes.

## Ancient Cave object insertion

Added `tools/ancient_cave_object_add_test.c` for actual `$83:9A1C`. All twenty valid insertion indexes pass against controlled tables, checking candidate coordinate writes, count increment, one RNG byte per insertion, the indexed selector/size table chain, CPU X/stack restoration, and return PC. At count 20 the routine is a no-op and consumes no RNG. An exhaustive sweep of all 65,536 floor-byte/RNG-byte pairs verifies the byte-wrapped selector formula and observed selected byte. Results establish the source path with synthetic rows only; authored table meaning and floor data remain unknown.

## Ancient Cave nearby-chest probe

Added `tools/ancient_cave_near_chest_test.c` for actual `$83:9A6B` composed with the actual chest-list scan. Seven cases confirm probe order and final coordinates: center, column−1, column+2, row−1, row+2, plus-one exclusion, and empty-list miss. The saved loop/index and stack return are checked. This establishes the source path with synthetic chest rows only; generated floor positions remain unknown.

## Ancient Cave chest placement

Added `tools/ancient_cave_chest_placement_test.c` composing actual `$83:9ABC` with the RNG, cell-position, object-collision, stair, and nearby-chest paths. Six composed cases cover accepted high/low random-offset endpoints, object and stair collisions, nearby chest rejection, and count-8 early rejection without RNG draws. An additional exhaustive sweep covers all 65,536 pairs of RNG input bytes and checks the computed candidate coordinate from the actual handler. Synthetic packed cell `$54` maps offsets 2..8 and 4..9 to observed corners `(26,28)` and `(32,33)`. Authored floor rows and real placement distribution remain unknown.

## Ancient Cave room placement

Added `tools/ancient_cave_room_placement_test.c`, which includes and executes the actual private `CavePlaceRooms` routine and its real room-fill helper. Two deterministic synthetic RNG traces compare the full 256-byte room grid and check cursor/tallest/count/RNG state: all zero reaches room counter 8 after seven fills (14 cells); all `$FF` fills two 4×4 rectangles (32 cells), then exits at cursor row 19 after 30 draws. The 514 checks pin rectangle ordering, the 1×1 width adjustment, the accepted-count-before-fill boundary, and row-stop behavior. Authored room rows and retail seed/RNG state remain unavailable.

## Ancient Cave upper tile replacement

Added `tools/ancient_cave_upper_tile_test.c` for the actual `Lufia2CaveSetUpperTile` helper. It exhausts all 65,536 input A words, permutes all 65,536 Y offsets, and verifies `(oldTile & $FC00) | (A & $03FF)` plus X/Y/stack preservation. Synthetic words confirm the index/attribute split and bank-crossing memory behavior; authored tile IDs/rendered graphics remain unknown.

## Ancient Cave block drawing

Added `tools/ancient_cave_draw_block_test.c` for actual `Lufia2CaveDrawBlock`. A controlled 2×2 block descriptor verifies the indexed pointer/width/height reads, lower and upper tile source areas, destination base/row strides, nonzero writes, zero-word skips, and X/Y/stack return state. Ten checks pass. The fixture establishes the two-layer transfer behavior but not the meanings or visual output of original block IDs.

## 2027-01-01 — Confirm Capsule FeedItem X-width call invariant

Reconciled the Capsule feeding report with the source call boundaries. Native listing metadata marks the two direct `$82:C683` callers and `$82:C672` branch path M1X0. The menu dispatcher and Capsule menu source both reject 8-bit X on entry; their child wrappers reject 8-bit X on return, and the Capsule path reaches `$82:C683` through `CapsuleSelectionChild`/`MenuScreenChild`. Updated the report to say the fixture’s 16-bit-X setting is source-supported for the recovered paths. The exact threshold words, authored termination maximum, ROM reachability, and retail runtime behavior remain unknown. Documentation-only change; no tests rerun.

## 2027-01-01 — Exercise Capsule growth-factor wrap boundary

Expanded the Capsule experience threshold fixture factor set to `$00,$01,$7F,$FE,$FF`; the last value makes the source 8-bit `factor + 1` wrap to zero before multiplication. The actual threshold builder, experience-range routine, and level-up/save branches pass 600 strict-warning assertions (80 threshold, 50 range, four branch fixtures). Updated the README, coverage ledger, and Capsule report. Fixture data remains synthetic and does not establish retail growth factors or authored thresholds.

## 2027-01-01 — Trace Capsule post-battle award sequence

Documented the exact source path in `ResultAwardCapsuleExperience`: negative `$0A7F` and downed-record skips; 24-bit Capsule experience addition through `$0A88` + record offsets `$5F..$61` with shared 9,999,999 clamp; repeated `$82:CD83` level-up/stat display loop; one `$82:CD1F` learn attempt after all levels; and final remaining-experience subtraction/display. Flagged that there is not yet a full `Lufia2BattleResults` integration harness. Static source audit only; authored reward/growth values and runtime behavior remain unknown.

## 2027-01-01 — Integrate Capsule reward loop through battle results

Added `battle_capsule_reward_loop_test.c` and ran actual `Lufia2BattleResults` with controlled external children. Four synthetic scenarios cover active reward addition, clamp at 9,999,999, inactive `$0A7F=$FF`, and downed Capsule status. For the active route, the controlled `$82:CD83` child yields carry clear twice then set; assertions confirm two level-up message presentations, exactly one `$82:CD1F` learn call after the loop, one remaining-experience line, reward addition/clamp, and caller-state restoration. Focused strict-warning harness passes, and `run_synthetic_c_harnesses.py` passes 239 direct + 7 dedicated + resource smoke (247 total). The controlled level-up child does not validate threshold/stat internals; ROM reward/growth data and runtime remain unknown.

## 2027-01-01 — Correct field party slot interpretation

Reconciled the field party capacity report with `text_party_commands.c`, `party_scene.c`, and `field_party_scene_slots_test.c`. Removed the conflicting sentence that called scene slot 4 a fixed terminator: source add scans all five ID bytes, can fill slot 4, and on a full list resets the cursor to overwrite slot 0; the actual field actor rebuild scans all five entries and initializes each high-bit-clear ID. Existing source tests separately cover four-to-five scene-slot add/full-list overwrite and five-ID/sparse actor rebuild. Confirmed fact: the source supports five field party actor entries while menu/battle arrays remain four. Unknown: authored scene population and normal reachability of the capacity-mismatch edge. Documentation-only correction; no tests rerun.

## 2027-01-01 — Correct map-flag reset call attribution

Cross-checked `$83:B5AD` against `functions.toml`, `field_bootstrap.c`, and `field_session_setup.c`: it is `Lufia2FieldSelectSceneRecordBase`, not `Lufia2FieldResetMapEventState`. The actual reset at `$83:B581` is called by `Lufia2FieldInstallMap` at `$83:B572`; map installer restores A8 before the JSR but does not itself establish D. `EnterWorldMap` writes `$D100..$D103` separately with TDC, after the B5AD selector call. Corrected the flag-lifetime report and current project state. The actual D values at both paths remain open; documentation-only correction, no tests rerun.

## 2027-01-01 — Narrow map-reset Direct-Page uncertainty

Traced the mapped C call path from `Lufia2FieldInstallMap` through `$80:EAE7`, resource decompression, and map section handlers to `$83:B581`. The installer and these mapped C implementations contain no TCD/direct-page assignment; the `$80:EAE7` bridge accepts any D page. Therefore the modeled C path preserves the installer-entry D into reset, rather than leaving D preservation through that modeled child unknown. Installer-entry D, native fallback behavior, and `EnterWorldMap`'s D at its four low-flag stores remain unresolved. Updated the lifetime report and project state; documentation-only, no tests rerun.

Followed the direct installer callers at `$83:AD5A`, `$83:B406`, and `$83:8551` to the field-session bridge roots. The mapped roots `$83:ACB7`, `$83:AD23`, and `$83:ACEF` require D=0, which narrows the likely normal-session invariant; it does not prove D preservation across every child call or all installer routes. Reflected this in the lifetime report and project state; documentation-only, no tests rerun.

Synced the older `map-change-field-event-reset-scope.md` report with the newer D-path evidence so it no longer says the mapped C resource child has unproven D preservation. Retained the remaining uncertainty around installation entry D, child preservation on every route, and native fallback. Documentation-only; no tests rerun.

Followed the low-flag store path through `EnterWorldMap` to `$86:919E` (`Lufia2WorldMapRunSession`). Its bridge requires D=0 at entry; neither its mapped C body nor the session setup body assigns D. The nested world-map child exits remain unverified for native fallback, so D after return and at the four TDC stores is still open. Updated the flag-lifetime report and project state; documentation-only, no tests rerun.

Enumerated literal child targets in `Lufia2WorldMapRunSession`, `PrepareWorldMapFrames`, and `RunWorldMapFrames`. All 18 unique targets occur in `recomp/decomp_bindings.toml`, confirming direct mapped-handler coverage for that route. This does not establish successful dispatch under every runtime state or nested fallback behavior. Recorded the target-count evidence and limits in the flag-lifetime report and project state; documentation-only, no tests rerun.

Inspected the exceptional `$86:974F` binding. It routes through `Lufia2RunNativeFrameWait`; the dedicated fast path requires `D=0` and its modeled PHA/counter/CMP/branch/PLA steps do not change D. The generic interpreter fallback is still untraced. Added this specific distinction to the flag-lifetime report and project state; documentation-only, no tests rerun.

Inspected bridge guards for all 18 direct world-session/frame targets. None requires nonzero D: explicit D predicates require zero, while generic width wrappers do not constrain D. Therefore D=0 itself is not a cause for those direct child calls to fall back; other entry, timing, or runtime conditions can still do so. Updated the report and state; documentation-only, no tests rerun.

Traced the `$86:974F` fallback distinction further. `Lufia2WorldWaitForNextFrame` saves A, polls the Direct-Page frame counter, and restores A; the mapped body does not modify D. The frame-wait bridge's fixed-span path also requires D=0 and preserves it. Kept the exact retail fallback bytes as an explicit unknown because the ROM is absent, while removing the overbroad claim that this wait path's D preservation is wholly untraced.

Traced the alternate-scene branch at `$86:92DF`: its mapped entry requires D=0 and its C body does not assign D. Its 51 literal child-call sites use 26 unique targets, all present in the binding table; none of those wrappers requires nonzero D. Documented the supported direct path and kept transitive child/fallback behavior open.

Ran a repository-wide Direct-Page write inventory across the reconstructed C library and bridge adapters. There is no TCD/OpTcd/TransferAToDirect implementation; `system/boot.c` is the only library assignment to `Lufia2CpuState.direct_page`, setting D=0 at boot. Adapter code only copies D between state representations. Recorded the invariant that fully mapped C paths preserve D; remaining uncertainty is native/interpreter fallback reachability.

Added `tools/world_map_child_binding_audit.py` to reproduce direct child-target coverage. Ran it successfully: world session/frame path reports 19 literal sites/18 unique bound targets; alternate scene reports 51 literal sites/26 unique bound targets; no target binding is missing. Updated the flag-lifetime report and project state with the command and results.

Extended the same audit script with a source-wide direct-page assignment/TCD-token inventory. Rerun reports one `Lufia2CpuState.direct_page` assignment (`system/boot.c:79`, boot sets zero) and zero TCD/OpTcd/TransferAToDirect tokens in the reconstructed library. The report now reproduces the invariant from this script.

Extended the audit to join all direct target addresses against `metadata/functions.toml` and require `status = "verified"`. Rerun reports 18/18 verified source functions for the world session/frame path and 26/26 for alternate scene, in addition to all binding rows. This classifies the direct target set as mapped-source complete; runtime fallback preconditions remain a separate question.

Extended `tools/world_map_child_binding_audit.py` to check M/X entry contracts for every direct world-session/frame and alternate-scene child. All 44 unique targets declare M1X0 entry; 43 declare M1X0 exit and `$86:9E4F` (`Lufia2WorldMapApplyRegionRecord`) declares a dynamic exit. The mapped caller checks `WorldSceneEntry` after the child returns, requiring M1X0 before it continues. The audit passes, now fails on unexpected entry-width metadata, and this does not prove runtime bridge dispatch or fallback behavior. Updated the Direct-Page report and project carry-forward with this distinction.

Traced `$86:9E4F`'s dynamic M/X exit to its nested `SceneChild` calls. The shared wrapper tests `WorldSceneEntry` after a child and returns a handoff boundary at the next call-site instruction when M/X is not M1X0. Extended `world_map_region_apply_test.c` with an injected child return having X8 set at site `$86:9E65`; the mapped parent yields at `$86:9E68` and preserves the bad width for native continuation. Strict C11 compile and targeted execution pass: 5/5 checks (four pose classes and the bad-width handoff). Documented this as synthetic guard evidence, not retail runtime proof.

Closed the mapped-source portion of the world-map low-flag D trace. `EnterWorldMap` calls `$86:919E` under the D=0 guard, then calls `$83:B062` (`Lufia2FieldRestore`, verified M1X0 entry/exit), restores saved P/registers, and executes the low-flag TDC stores. The mapped route has no direct-page write; the repository-wide inventory confirms no mapped child can assign D. Therefore the source-modeled successful path reaches those stores with D=0. Kept retail native/interpreter fallback behavior explicitly open. Updated the persistence report and project state.

Traced all three reconstructed `$83:B53B` map-installer call sites: `$83:AD5A` is in `Lufia2FieldResumeSessionSetup` under the `$83:AD23` D=0 bridge, `$83:B406` is in `Lufia2FieldBeginSessionSetup` under `$83:ACB7`'s D=0 bridge, and `$83:8551` is in `Lufia2FieldRunMapTransition` under `$83:84E1`'s D=0 bridge. `Lufia2FieldInstallMap`'s direct child at `$83:B572` enters the reset with A8/X16. The mapped caller and installer/resource path have no D assignment, so all three source-modeled reset writes use zero. Native fallback behavior at the guarded roots remains unverified. Updated the reset report and project carry-forward.

Added `event_sound_operand_service_test.c` for the map-logic sound-handler service path. It executes `Lufia2FieldSendEventSound` and the real `$80:E8B9` byte reader, verifying that the operand arrives at `$84:8775`, Y increments once, and a `$FFFF` cursor rolls to `$8000` while script bank/DBR advance. Strict C11 compile and execution pass 2/2 synthetic cases. The sound-service child is stubbed after operand observation; no effect identity or authored bytes are inferred. Updated the immediate-sound report and coverage ledger.

Expanded `scene_event_control_integration_test.c` with a third case through the actual `Lufia2EventControlOpcode` (`$80:D6B4`). A synthetic script byte at `$85:9000` becomes the event request key, advances Y exactly once, resolves a matching scene record to `$87:8060`, and restores the caller PB/DBR/stack. Strict C11 compile and execution pass 3/3 total cases (two existing keyed-record paths plus the opcode wrapper). This confirms the local handler contract, not that raw command byte `$BB` points to this target in the absent ROM. Updated the field dialogue report and coverage ledger.

The full strict-warning aggregate now passes with the expanded scene-control harness: 240 direct harnesses, 7 dedicated runners, and 1 resource-codec smoke program (248 programs total). The `$BB` scenario passes as part of the full run. Updated the latest aggregate counts in the coverage ledger and README.

Added `event_chest_missing_object_service_test.c` for the local `$8F chest` candidate's missing-object route. With a synthetic one-byte operand and `$FF` condition-list sentinel, it executes the real event-byte reader and conditional-object service, then checks the `$85:8415` child sees X=`$8743` and DBR=`$91`; the handler stores the requested ID and restores Y/DBR/stack at `$80:CC35`. Strict C11 targeted compile/execution passes. Updated the conditional-object report, command crosswalk and coverage ledger. The external `$86:8743` notation and exact `$E5A4` table word are still not verified.

The full strict-warning aggregate passed after adding the chest missing-object service harness: 241 direct harnesses, 7 dedicated runners, and 1 resource-codec smoke program (249 programs total). The new chest service test and the scene-control integration test both pass. Updated the latest aggregate counts in the coverage ledger and README.

Added `event_chest_matched_object_service_test.c` to exercise the `$8F` candidate hit route. The actual conditional-object service, condition selector, and condition resolver run against a synthetic three-byte-list entry. Two flag states select the actual record `+2/+4` versus `+6/+8` coordinate pairs; the harness checks target order, selected ID, flags, cursor and caller state. Header and region-update children are stubs. Strict C11 targeted compile/execution passes 2/2. Updated the conditional-object report and coverage ledger.

The full strict-warning aggregate passed with the matched-object chest harness: 242 direct C harnesses, 7 dedicated runners, and 1 resource-codec smoke program (250 programs total).

Extended `event_chest_matched_object_service_test.c` to cover ordinary and extended condition selectors with flag-set and flag-clear outcomes. The source resolver adds 32 to the event-flag byte index for the extended selector; all four synthetic cases pass, confirming both coordinate-pair choices across both flag banks. Updated the report, coverage ledger, and README (including correction of its stale aggregate total).

Replaced the final `$80:D0BA` child stub in `event_chest_matched_object_service_test.c` with the actual `Lufia2FieldUpdateEventObjectRegion` routine. The six existing condition-selector fixtures now carry bounded synthetic region sizes and section/tile/attribute data; each reaches `$80:D111` and records actual attribute writes while preserving the selected pair and service-boundary CPU state. The `$83:87A3/$83:8874` header children remain controlled returns, so this closes the updater integration only, not authored-header parity.

Focused strict C11 execution passes all 6 conditional-object cases, and the full synthetic aggregate passes 244 direct harnesses + 7 dedicated runners + 1 resource-codec smoke (252 C programs total).

Extended the same fixture to call the real `$83:87A3` action-header and `$83:8874` region-header loaders, including their `$80:BFAA` header searches. Synthetic header-list pointers and rows load object ID `$0D`, region ID `$15`, and position `$02/$03`; the subsequent actual region updater still runs and writes attributes in all six ordinary/extended condition cases. Authored header rows and rendered pixel parity remain outside the fixture.

The strict focused build/run passes all six service cases; `run_synthetic_c_harnesses.py` also passes 244 direct C harnesses, 7 dedicated runners, and 1 resource-codec smoke program (252 total).

Reconciled the host INI/reset report summary with its later test sections. The “unknown” and “remaining verification” sections now distinguish existing synthetic INI writer, snapshot decoder, production serializer, and stubbed ResetConsole fault cases from still-missing live desktop/user-file coverage and full reset-plus-production-serializer integration. No new runtime behavior is claimed.

Validated the full `Lufia2Recomp` target with `cmake --build build/audit-linux-runtime-gl --target Lufia2Recomp --parallel 2`. The configured Release/Ninja tree completed successfully; its `src/main.c` object and executable timestamps are newer than the existing working-tree source modification, so this target includes that source revision. This is compile/link evidence only; the executable was not launched and no ROM-backed runtime test was performed.

Ran the complete Python analysis-tool suite after the port build: 47 tests passed. Updated the stale Python/C aggregate summary in COVERAGE.md and recorded the current Python count in the README.

Expanded the matched conditional-object service harness to cover a nonzero list offset and two preceding three-byte candidates before the hit. Two added cases confirm scan stride/offset, low-five-bit object-key comparison, preservation of the extended marker for condition resolution, and the expected region coordinate pair. Focused strict C11 execution passes 6/6.

Expanded `event_chest_missing_object_service_test.c` from the immediate `$FF` case to two cases. The second starts at a nonzero list offset, scans two nonmatching three-byte records, then reaches the sentinel; the bus trace verifies each candidate read is exactly three bytes apart. Both retain the `$85:8415` child state and caller restoration. Focused strict C11 execution passes 2/2.

Added `field_event_object_region_update_test.c` and executed the actual `$80:D0BA` update with an empty synthetic region. It reaches `$80:D111` through the real save, tile-copy, and layer-render functions with stack, bank, Y, and width state restored. The test confirms pending X/Y are adjacent bytes read as one saved word (`$3542` for fixture bytes `$42/$35`), not independent words. Focused strict C11 test passes; authored tile/attribute behavior remains outside this zero-width/zero-flag case.

Added `field_event_object_region_update_test.c` and executed the actual `$80:D0BA` update with an empty synthetic region. It reaches `$80:D111` through the real save, tile-copy, and layer-render functions with stack, bank, Y, and width state restored. The test confirms pending X/Y are adjacent bytes read as one saved word (`$3542` for fixture bytes `$42/$35`), not independent words. Focused strict C11 test passes; authored tile/attribute behavior remains outside this zero-width/zero-flag case.

Added `field_mark_region_objects_test.c` for actual `Lufia2FieldMarkRegionObjects`. Its bounds fixture checks inclusive left/top and exclusive right/bottom, active/inactive status, slots 0 and 47, and the `$81` marked/change byte. A second fixture checks the normal unsigned comparison outcome when 8-bit right-bound arithmetic wraps from `$FE + 4` to `$02`. This is direct helper coverage; integration through the update routine's `$02` branch and retail region data remain open.

Expanded `field_event_object_region_update_test.c` to a second 1×1 object-flag `$02` case. The fixture models SNES 8×8 multiply registers, seeds a tile word/catalog class, runs the actual `$80:D0BA` path including object-attribute refresh, and verifies the written attribute `$7E:4062=$57` plus final CPU/stack restoration. The zero-overlap pending-record fixture skips remove/restore, which remains a separate open branch.

Extended the object-region update fixture to verify the real save/restore pair. After the empty and 1×1 `$02` update cases, it overwrites pending position, source, size, and flags, calls `Lufia2FieldRestoreObjectRegion`, then checks the saved fields return to WRAM and DP with caller stack/bank preserved. Focused strict C11 test remains 2/2.

Revalidated the existing configured full host build with `cmake --build build/audit-linux-runtime-gl --parallel 3`; it completed and produced an x86-64 `Lufia2Recomp`. `ldd` reported no missing libraries. Python discovery passed all 47 `test_*.py` tests. The latest synthetic C aggregate remains 244 direct harnesses + 7 dedicated runners + 1 resource-codec smoke; these checks do not exercise a ROM or establish gameplay parity.

Documented the exact `$02` overlap state sequence from the real caller and helpers: active in-region records get mark bit `$01`, the returned sign flag selects remove/region-restore, and the later restore pass clears `$01` before pending-object placement. This narrows the remaining test gap to actual matching-slot header/tile/attribute/placement dataflow; no retail values or behavior were inferred.

Closed that source-path test gap with a third `field_event_object_region_update_test.c` case: one active pending slot overlaps the 1×1 `$02` region, and synthetic header-list/tile data drive the actual remove, set-tile, clear/refresh-attribute, restore-region, and pending-place routines through `$80:D111`. The slot returns to flag `$80`, confirming `$01` is cleared; the overlap has more attribute writes than the same region without a pending slot. Focused strict C11 run passes all three cases, and the full aggregate passes 244 direct harnesses, 7 dedicated runners, and 1 resource-codec smoke program. Authored map data and visible render parity remain untested.

Ran the pinned `recomp-ui` `launcher_settings_test.c` from a separate temporary build. Its normal CMake target compiled the fixture but failed to link two host-provided camera callbacks; the test objects were manually linked with temporary no-op callback definitions and configured SDL3. The scripted-backend integration passed (`launcher settings persistence: PASS`), covering settings persistence over Quit/Play/Relaunch and reopen. This is not a production camera/UI run or a registered root CTest. Updated the host-settings report with the build limitation and evidence boundary.


Closed the host reset production-integration gap. Added `tools/console_reset_production_test.c`, which compiles actual `ResetConsole` and calls it with the actual snapshot runner loader plus production CPU/APU/DMA/PPU/cart serializers. Seven checks cover successful baseline restoration (CPU/APU/DMA/PPU/cart/RAM), post-load callback and SRAM preservation, plus a truncated PPU-header failure showing earlier chunks may apply while later PPU/cart/RAM state and the callback stay untouched; SRAM is still restored. Added the Python runner to the aggregate harness list. Focused runner passes 7 checks; full strict-warning aggregate passes 244 direct + 8 dedicated + 1 codec smoke (253 C programs). Inputs are synthetic; no original ROM or live desktop reset was exercised.


Cross-checked the battle-effect opcode table inventory against the generated native CFG inventory. All nine unmatched LLE-only entry addresses (`$81:9663`, `$81:96C5`, `$81:976A`, `$81:97D7`, `$81:9998`, `$81:A129`, `$81:A1C8`, `$81:A1C9`, `$81:A263`) are exactly the nine unjoined effect targets whose assembled listing starts with BRK. The tenth unjoined effect target `$81:A1CA` starts with a self-branch and is not in that address set. `battle_effect_opcode_table_inventory.py` reproduces the 256-entry / 136-target table inventory; its three Python regression tests pass. Added the crosswalk to both reports and current state. This reconciles listing/manifest evidence only; authored stream usage, exact ROM bytes, and reachability remain unknown.


Revalidated the current project after adding the effect-table/native-manifest crosswalk regression. Full Python unittest discovery passes 48 tests. The complete strict-warning synthetic C aggregate passes 244 direct harnesses, 8 dedicated runners, and 1 resource-codec smoke program (253 C programs). These checks validate the current source/build fixtures and do not establish retail ROM or gameplay parity. Updated current aggregate counts in README and COVERAGE.


Added `tools/event_variable_exhaustive_test.c` around actual `$80:E9BC`. Synthetic memory loops over selectors `$FB..$FF`, all eight event slots, and all 256 loaded-byte values (10,240 cases); the fixture models SNES multiply ports and checks `$C0..$DF`→`$00..$1F`, all other byte preservation, `$FF` overlap at `$7F:D17C+slot`, and return PC/DBR/Y/stack/width. Focused strict C11 compile/run passes. The helper domain is now exhaustive in isolation; `$85` VM integration still has four composed slot-selector cases and authored event data remain unavailable. Full aggregate is pending this addition.


The full strict-warning aggregate now passes 245 direct harnesses + 8 dedicated runners + 1 resource-codec smoke program (254 total) after adding the event-variable exhaustive harness. Updated the latest counts in README, COVERAGE and PROJECT_STATE. The 48-test Python suite was unchanged by this C-only addition; the authored event data and runtime path remain unverified.


Traced `$85` output bytes beyond the event handler. `$7E:05BD/$05BE` are copied by session setup into active tile X/Y, consumed by transition setup as actor tile coordinates, staged by vehicle transition from DP probe coordinates, and captured/restored by field save-state code. `$05BF` is consumed as actor facing plus `$066A` state, while session-start and vehicle paths also produce facing there; text scene transition and `$85` store script bytes to that slot. A whole-source direct C census finds `$7F:D0BF` writers but no C reader; corrected the current report's prior “stair reset” interpretation to an unknown shared state byte. This establishes source-level storage/consumer roles, not authored `$85` use, valid values, or native/data-driven D0BF behavior.


Corrected the `$7F:D0BF` reader inventory after direct USA-listing search found `$83:B66E` reads. The numeric-address implementation is `Lufia2FieldStairRects`, which searches stair/slope rectangle lists; bits 0–6 track the rectangle ID and bit 7 alternates at endpoint transitions. `$85/$AB` `$FF` writes reset this latch. Added `tools/field_stair_rect_state_test.c` around the actual C routine; eight synthetic cases pass for initial reset, both endpoint phase changes, mismatch reinitialization, interior/outside paths, and the stair-record gate. It verifies the pending destination/facing writes and field bit `$20`. This corrects the previous “no C reader” statement; exact authored data, invoking event scripts, and runtime reachability remain unverified.


The full strict-warning C aggregate passes with the new stair-state fixture: 246 direct harnesses + 8 dedicated runners + 1 resource-codec smoke (255 programs total). Updated the current coverage and README totals. This supersedes the prior current-state sentence that no mapped C reader of `$7F:D0BF` existed; `$83:B66E` is that reader.


Joined the `$83:B66E` reader to its field call context. `Lufia2FieldPrepareRegionProbe` routes through `$83:8265`; the USA listing loads leader actor tile X/Y from `$06BA/$06E2` into DP `$8F/$91`, then calls stair/slope `$83:B66E` followed by area rectangles `$83:B747`. The reconstructed region-control continuation has the same target order. This establishes the mapped actor/region probe integration; exact authored `$85` event timing and ROM runtime remain open.


Traced the normal-frame order around the stair latch: the last field update service reaches `$83:81C6`/`RunFieldTriggers`; it ticks events, may start a pending event through `$80:E722`, ticks again, then probes regions (`$83:B66E` then `$83:B747`). A new event slot is initialized to timer `$81`; the second `$80:CBAE` tick decrements it to `$80`, masks the low seven bits and executes it on that tick. Thus `$85` can reset `$7F:D0BF` before same-frame stair processing if it occurs in the executed event prefix. This remains conditional on the authored opcode sequence and yields, which cannot be checked without event data/runtime.

Added `tools/event_same_tick_stair_reset_test.c` to compose actual `$80:E722` event start and `$80:CBAE` timer dispatch. The synthetic event starts with timer `$81`; its first timer pass executes `$AB` then `$00`, writes `$FF` to `$7F:D0BF`, and disarms the slot. Five checks pass. The complete strict-warning aggregate passes 247 direct harnesses + 8 dedicated runners + 1 resource-codec smoke (256 programs total). This confirms the source-level start-to-reset path, not authored ROM usage or the full enclosing `$83:81C6` call in one harness.

Followed the NMI callback state back to its writers. `Lufia2InitializeRuntimeDefaults` writes both `JSL $000000; RTS` templates, and `Lufia2InstallSceneNmi` clears the bank gate before storing target word and bank. Six source/bridge mappings are confirmed: Intro `$80:92A4`, Menu `$82:939C`, Field `$83:9FA9`, Battle `$85:8DC5`, Select `$86:81A9`, and World Map `$86:CEF6`; their concrete writers are now listed in `research/native-coverage-inventory.md`. The secondary gate `$6F` is read by the NMI dispatcher, cleared at boot, and assigned the current DP low byte by field reload; no nonzero secondary-stub installer was found in active C source. Added four NMI callback gate cases, bringing that harness to 17 checks. Revalidated all 248 direct + 8 dedicated + 1 codec-smoke C programs (257 total). This is a bounded source census; native/data-driven writers and retail reachability remain unknown.

Cross-checked `$6F` against the complete checked-in USA listing with a direct-operand search. Six textual references appear: three `STZ` reset/default writes, the NMI `LDA` gate, one field-reload `TDC; STA $6F`, and one `ADC ($6F)` indirect read. There are no further direct stores to `$6F` in that listing. Recorded this as listing evidence while keeping the field reload's D-dependent runtime value and any native/data-driven write path unresolved. No test or C harness changed in this follow-up.

Mapped the optional host native callback path separately from the guest NMI sequence. Its resolver requires live in-NMI/non-IRQ CPU state, matching RAM, PB `$80`, exact JSL/RTS stub bytes, and a six-target allowlist; the direct child bridge also checks scheduler state, quiet frame range, stack range, compiled/untracked target status, trace state, and remaining step budget. Failed optimization gates return to regular instruction execution. This is port implementation behavior, not a claim about retail reachability or added game logic.

Cross-checked callback installers against `recomp/program/usa.asm`: literal target-install sequences appear for `$80:92A4`, `$82:939C`, `$83:9FA9`, `$85:8DC5`, and `$86:81A9`. The source writer for `$86:CEF6` is `Lufia2WorldMapResetSceneState`, but its listing block at `$86:D2D6` does not show a matching `LDX #$CEF6`; the tail is `LDA #$8586 / ROR A`. Corrected the coverage report and project state to mark this as a source/listing mismatch with cause unresolved. The listing is not exact-ROM checksum verified. No source code or tests changed.

Extended the NMI installer cross-check to the Japan listing: it has no `$86` segment, so it cannot independently resolve the `$86:CEF6` discrepancy. Added this boundary to the report and current project state. This remains a documentation-only evidence correction; no runtime or exact-ROM result was added.

Added `tools/event_party_refresh_clear_mode_test.c` for the actual `$80:D5BC/$80:D5EB` handlers. Two synthetic source-path cases check child order, temporary actor-state bit, state/slot restoration, stack/width return, and `$72` values `$A7` versus `$A6` at both actor-update and sprite-refresh seams. The full strict-warning aggregate passes 249 direct C harnesses + 8 dedicated runners + 1 resource-codec smoke program (258 total). Updated README, COVERAGE, and PROJECT_STATE counts. Child bodies are stubs; authored opcode IDs, data, OAM output, and original-ROM behavior remain unverified.

Cross-linked the refresh byte `$72` into the NMI upload service. `$83:A21A` writes `$80` only when bit 0 is clear after OAM rebuilding; `Lufia2NmiCheckUploadRequest` tests `$72 & $C0`, and the upload path runs OAM DMA then clears bit 7 while preserving lower bits. This narrows clear-mode's effect to an OAM-upload request when intervening actor-slot work leaves bit 0 clear. It does not name bit 0's intent or establish all child mutations/call contexts. Recorded the source-level link in the refresh report and project state; no additional test was needed after the passing 258-program aggregate.

Added `tools/field_sprite_oam_request_nmi_test.c`, which composes actual `$83:A21A`, `$80:8706`, and the NMI OAM/palette/pad service. The zero-bit path produces `$72=$80`, follows the upload branch, programs DMA channel 6 from `$7E:0100` for `$0220` bytes, and clears request bit 7. The bit-0-set path leaves `$72=$01`, skips OAM DMA setup, and preserves the byte. Focused strict-warning compile/run passes both composed paths; the refreshed complete aggregate passes 250 direct + 8 dedicated + 1 resource-codec smoke program (259 total). Updated the refresh report, PROJECT_STATE, COVERAGE, and README. All actor states are synthetic hidden slots; authored OAM contents, script IDs, and retail timing remain unverified.

Extended the map-logic `$8E copy_block` candidate audit through `$83:8B6A` (`Lufia2FieldCopyObjectTiles`). Added `tools/field_copy_object_tile_rectangle_test.c`; the actual copier runs a synthetic one-row/two-column case, preserves destination priority bits `$3000`, copies source tile/attribute bits, leaves an adjacent sentinel untouched, and restores DB/stack. Focused strict-warning compile/run and the complete aggregate pass; aggregate now records 251 direct + 8 dedicated + 1 codec-smoke program (260 total). Updated the crosswalk, PROJECT_STATE, COVERAGE, and README. This does not exercise multi-row copy or the event command's operand reader; authored maps and ROM parity remain open.

Follow-up on `$83:8B6A`: attempted to extend the synthetic tile-copy fixture to 2×2. The direct run passed control return but failed cell assertions; write tracing showed the second row pass writing the first destination row again. The fixture was restored to the last passing 1×2 test. Recorded the result as unresolved because the synthetic direct-page/multiply/width model has not been validated well enough to distinguish harness error from source-path issue. No aggregate counts or pass claims changed.

Resolved the multi-row `$83:8B6A` fixture failure: the test initialized `WRAM_FIELD_SECTION_WIDTH` at `$7F:05B9`, but `ObjectCopyRectangleOffsets` reads the 24-bit address `$00:05B9`, mirrored to `$7E`. With the corrected bank-$00 address, the 2×2 synthetic rectangle passes, including the second-row stride and priority/sentinel checks. The focused strict-warning compile/run passes. The full strict-warning aggregate passes: 251 direct + 8 dedicated + 1 resource-codec smoke program (260 total). No retail ROM or runtime validation was performed.

Mapped the local `$8E copy_block` candidate’s operand reads with call/return sites: destination fields through `$CE35`, source position through `$CE38`, width value through `$CE47`, height value through `$CE51`, then update child through `$CE58`. Documented that EventValue may resolve encoded variables and that script-bank rollover is handled by EventNextByte. This is source-path evidence only; raw `$E5A4` table words and authored event scripts remain unavailable. No test was needed for this source-reading documentation update.

Added `tools/event_copy_block_operand_sequence_test.c` around the actual `EVENT_OP_UPDATE_OBJECT_SIZE` handler. A five-byte synthetic stream stages flags, destination/source event points, and 2×2 dimensions; the test verifies cursor advancement and the expected update-helper stack handoff before any map update. Focused strict-warning compile/run passes. Updated the map crosswalk and README/COVERAGE inventory; full strict-warning aggregate passes with 252 direct + 8 dedicated + 1 resource-codec smoke program (261 total). No authored ROM script or retail table word was tested.

Extended the `copy_block` operand harness with a second case using EventValue global selectors `$A0/$A1`, backed by synthetic table values `$03/$04`; the original literal `$02/$02` case remains. Both focused strict-warning runs pass and verify the same five-byte cursor advance, point staging and pre-update stack handoff. The complete strict-warning aggregate passes: 252 direct + 8 dedicated + 1 resource-codec smoke program (261 total).

Extended the `copy_block` operand handler fixture with a LoROM script-window rollover case starting at `$90:FFFD`. The handler reads width/height from `$91:8000/$8001`, updates the running script bank to `$91`, and returns with Y=`$8002`; focused strict-warning compile/run passes for all three literal/global/cross-bank cases. The complete strict-warning aggregate passes: 252 direct + 8 dedicated + 1 resource-codec smoke program (261 total). This is synthetic cursor evidence, not an authored script trace.

Added slot-local EventValue cases `$FC/$FD` to the `copy_block` handler harness, backed by synthetic slot-variable bytes `$05/$06`. The test bus now models the actual 8×8 multiplier registers used to calculate the variable pointer. Focused strict-warning compile/run passes literal, global-variable, local-variable and cross-bank cases. The complete strict-warning aggregate passes: 254 direct + 8 dedicated + 1 resource-codec smoke program (263 total). Authored scripts remain unknown.

Extended the `copy_block` handler harness with a fifth, deeper-stack fixture. The actual `EVENT_OP_UPDATE_OBJECT_SIZE` path now reaches the update routine, copies a synthetic 2×2 tile rectangle on one selected layer, completes layer-pair render, and returns `EVENT_OPCODE_NEXT`. All four destination cells are checked for source bits and preserved priority. Focused strict-warning compile/run passes; complete strict-warning aggregate passes: 253 direct + 8 dedicated + 1 resource-codec smoke program (262 total). This is synthetic execution, not a retail map/script comparison.

Added `tools/field_copy_object_zero_extent_test.c` with actual copier runs for width 0/height 1, width 1/height 0, and both zero. Each single-zero case executes 65,536 tile-word writes and returns; both zero reaches the explicit 262,144-word budget and hands off at `$83:8C29`. Focused strict-warning compile/run passes. Updated README/COVERAGE and the map-logic report. The complete strict-warning aggregate passes: 253 direct + 8 dedicated + 1 resource-codec smoke program (262 total). Synthetic bounds do not establish authored map usage.

Extended `field_copy_object_tile_rectangle_test.c` to execute the actual 2×2 copier in all three mode branches with synthetic `$83:8C82` masks: full non-priority copy, tile-number-only `$03FF`, and attribute-only `$0C00`. All four cells in each branch match source/mask composition and preserve all complementary destination bits. Focused strict-warning compile/run passes. The exact retail layer-mask bytes remain unverified; complete strict-warning aggregate passes: 253 direct + 8 dedicated + 1 resource-codec smoke program (262 total).

Cross-checked the field tile-copy mask table against checked-in `usa.asm`: the explicit data bytes are `$11,$00,$22,$00,$44,$00,$88,$00` immediately after the `$83:8B6A` routine. Updated the rectangle harness to use indexed masks `$11/$22/$44/$88` and test full, tile-number and attribute modes for all four layers (12 combinations). Focused strict-warning run passes. The assembled listing image agrees at the corresponding offset, but neither listing nor image is checksum-verified against retail ROM; the complete strict-warning aggregate passes: 253 direct + 8 dedicated + 1 resource-codec smoke program (262 total).

Added `tools/field_tile_copier_callsites.py`, which uses the pinned 65816 listing assembler to locate explicit `JSL $83:8B6A` instructions. It reports 11 direct listing callsites: six in bank `$80`, five in bank `$83`. Added a two-case regression test and linked the tool/report from README. Focused test passes. This remains static checked-in-listing evidence, not retail-ROM verification or runtime reachability.

Cross-referenced each of the 11 direct tile-copier callsites with its reconstructed source wrapper using the simulated return addresses: three scene-render calls, three event/object-region calls, and five field animation/object calls. Added the address-to-wrapper table to the map-logic crosswalk. This is a source/listing join; no runtime reachability or ROM identity claim is made.

Traced flags through the three text-render callsites. `ReadObjectRectangle` writes `$33`; `COPY_SCENE_TILES_AND_UPLOAD` then replaces the flags with the following script byte before invoking `$83:8B6A`. Against listing masks `$11/$22/$44/$88`, default `$33` means full non-priority copies on layers 0 and 1 and skips layers 2 and 3. Extended `field_copy_object_tile_rectangle_test.c` to execute the real copier with four distinct synthetic layer bases and verify this selection. Full strict-warning C aggregate rerun is in progress. This does not establish authored upload bytes or runtime coverage.

Followed the object-flags byte through event callers. `Lufia2FieldReadObjectRegionDestination` stores the next event-stream byte directly to `$7F:D048` before reading its other operands (no `EventValue` on that byte). `Lufia2FieldLoadObjectRecord` separately loads byte `$7E:0001,X` into the flags field. Animation-region snapshot save/restore copies the current flags to/from the snapshot byte `$7F:D06D`. The shared update/copy callsites can therefore receive either staged event flags or loaded object-record flags depending on opcode route; authored event/data values remain unverified.

Extended `event_copy_block_operand_sequence_test.c` so the actual `UPDATE_OBJECT_SIZE` event handler receives stream flag values `$01`, `$10`, and `$11` while using listing masks `$11/$22/$44/$88`. It now checks three end-to-end synthetic copies: tile-number-only `$03FF`, attribute-only `$0C00`, and full non-priority `$CFFF`. The complete strict-warning aggregate passes: 253 direct + 8 dedicated + 1 resource-codec smoke program (262 total). These prove stream-byte propagation and local mode selection only; authored script values remain unknown.

Corrected the prior “16-bit endpoint subtraction” wording in the event-object-area report. The actual context gate requires M=8, and Width/Height are adjacent one-byte fields. A first full-run attempt caught a harness API typo (`cpu.a` versus `cpu.accumulator`); after fixing it, the focused strict C11 harness passes ordinary, equal, and wrapped endpoint cases. The complete aggregate is now rerunning with the new harness included.

The corrected event-area arithmetic harness passes in the complete strict-warning aggregate: 254 direct C harnesses + 8 dedicated runners + 1 resource-codec smoke program (263 total). Updated the report to state that Width/Height are byte fields, subtraction wraps modulo 256, and inclusive/exclusive authored bounds remain unknown.

Expanded `field_event_area_arithmetic_test.c` to exercise every non-`$FB` event-point selector `$E0-$FF` and the special `$FB` current-slot path. The `$FB` fixture uses coordinate `$FF`, showing start+1 wraps but the 8-bit extent remains `$01`. Source tracing also identifies `$60-$DF` event-list lookup and `<$60` position lookup branches; the latter only writes start X/Y in the area resolver, leaving endpoint direct-page inputs for the caller-context analysis. List and below-$60 paths remain untested.

The expanded all-selector/event-slot harness passes focused strict C11 compilation. The complete strict-warning aggregate passes: 254 direct + 8 dedicated + 1 resource-codec smoke program (263 total).

Added synthetic event-list and actor-position selector coverage to the event-area harness. All 128 `$60-$DF` keys resolve through a seeded five-byte-stride header list; all 64 `$20-$5F` actor selectors resolve actor IDs `$00-$3F`, with caller-supplied end bytes preserved through the area resolver. Focused strict-warning run passes. `$00-$1F` actor-ID wrap and event-list miss behavior remain untested. The complete strict-warning aggregate passes: 254 direct + 8 dedicated + 1 resource-codec smoke program (263 total).

Completed the remaining area-selector boundary probes: `$00-$1E` wrap through byte subtraction to actor IDs `$E0-$FE`, and a `$DF` list miss reaches the `$FF` sentinel without handoff, retaining the existing DP box bytes used by extent arithmetic. Selector `$1F` maps to `$FF` and collides with the list sentinel, so it is documented separately rather than counted as a normal actor entry. The complete strict-warning aggregate passes: 254 direct + 8 dedicated + 1 resource-codec smoke program (263 total).

Tested the `$1F` actor-selector edge: 8-bit subtraction produces key `$FF`; the reconstructed list loop compares the key before checking its sentinel, so a synthetic terminal `$FF` entry is returned as a match and the next two bytes become coordinates. The focused strict-warning harness passes. This is a source-order behavior only; authored table layout and use of selector `$1F` remain unknown. The complete strict-warning aggregate passes: 254 direct + 8 dedicated + 1 resource-codec smoke program (263 total).
## 2027-01-01 — Execute the native sprite fallback interpreter seam

Built a dedicated runner that links the real host app objects (without `main`), initializes the SNES runner from the generated USA listing image, and calls the real `$83:ABE9` bridge on an X16 synthetic state. The guest bytes execute XBA, REP #$20, four ASLs, ADC #$2000, and RTL. The focused run passes: A=`$2120`, M0X0, carry clear and the RTL frame restored to S=`$1FF3`. The PC assertion was removed because the bridge’s returned PC is represented by its dispatch/frame state rather than the SNES core's separate `pc` member in this direct harness. This proves one synthetic interpreter path, not original-ROM bytes or the complete graphics/render path. Registered the runner in the aggregate suite; full aggregate passes 258 direct + 13 dedicated + 1 smoke (272 programs).

## 2027-01-01 — Exhaust the battle formation selection mask

Included `battle_commands.c` directly in a strict C11 harness to call its actual static `BattlePickSwapMembers` helper for all 256 input bytes. The harness models the helper’s four-clear-bit budget, records expected first/second selected positions, and checks handoff `$81:C8BC`, A/Y/X/C, pick bytes, and residual mask. All masks pass. The exhaustive cases show high bits can extend the scan beyond four positions if supplied; cross-reading `$81:D4E0` shows the normal `$23` target mode publishes from four party records plus an unavailable Capsule record, limiting the source-produced mask to the low four bits. This is source-level behavior only; authored child outputs and exact retail bytes remain unknown. The full aggregate passes 259 direct + 13 dedicated + 1 smoke (273 programs).

## 2027-01-01 — Verify party target-mask publication

Included `battle_targets.c` in a strict C11 harness and executed the actual `TargetPublishSelectionMask` for all 16 selections of four party slots. The selected bits are preserved in slot order; the fifth record’s unavailable flag suppresses its selected byte even when that byte is `$FF`. This directly validates the normal child output range used by the formation-swap scan and supports the prior static join to `$81:C8BC`. Focused test passes; full aggregate passes 260 direct + 13 dedicated + 1 smoke (274 programs).

## 2027-01-01 — Test party-order record swaps

Included `battle_commands.c` directly and called the actual static `BattleSwapPartyEntries` for each of the six unordered pairs in four party slots. The fixture checks the ID table, 16-bit battler pointers, both two-byte halves of each four-byte status/icon row, untouched party rows and Capsule row, caller stack/data bank, and the helper’s M16 return width. All six pairs pass. This is synthetic source execution, not visual battle parity or an exact-ROM check. The full aggregate passes 261 direct + 13 dedicated + 1 smoke (275 programs).

## 2027-01-01 — Test formation block and state swaps

Included `battle_commands.c` directly and executed `BattleSwapFormationBlocks` for all six unordered party-slot pairs. The bus models `$4202/$4203` writes and `$4216/$4217` product reads; each pair performs six multiplier starts while swapping the 7-byte formation block, 6-byte block, and 13-byte state row. All untouched rows remain unchanged, and the final X/Y offsets, stack, and DB match the source path. Focused test passes. This isolates block/state movement; formation redraw and original visual parity remain outside this fixture. The full aggregate passes 262 direct + 13 dedicated + 1 smoke (276 programs).

## 2027-01-01 — Exercise formation redraw staging and call order

Added one focused fixture for `FormationStageMembers` and `FormationDrawMembers`, then a full synthetic fixture for `BattleRedrawFormation`. It seeds a nontrivial party-ID order and distinct member values, then the actual orchestrator executes 18 child calls. The callback validates each target, site, JSR/JSL frame, and the 0–3 member draw input order; the fixture also checks the staged WRAM values, final sprite-rebuild request, and stack restoration. Both strict-warning focused harnesses pass. The child implementations and rendered pixels remain outside this check; full aggregate passes 264 direct + 13 dedicated + 1 smoke (278 programs).

## 2027-01-01 — Test the formation cursor layout selector

Included `battle_commands.c` directly and ran `FormationLoadCursorLayout` for all four values produced by the button-field shift and two-bit mask. Each fixture supplies a synthetic cursor-offset word and three layout bytes, then checks the 16-bit X/DP cursor offset, Y selector, DP 0/8/9 staging, byte subtraction by eight, and stack preservation. All four strict-warning cases pass. This validates selector arithmetic and table consumption, not the authored layout table values or rendered cursor graphics. The full aggregate passes 265 direct + 13 dedicated + 1 smoke (279 programs).

## 2027-01-01 — Bound formation cursor/layout data availability

Traced the cursor helper’s table operands through `FormationLoadCursorLayout`, `BattleDrawCommands`, and `battle_command.c`. `$B576,Y` uses current DBR; `$97:B55E + X` supplies the three layout bytes, and post-selection command rows begin at `$97:B567`. The USA listing has references but no `org $97`; the generated image at LoROM `$0BB55E` and the next 48 bytes is zero-filled. Recorded this as missing authored data, not original zeros, and documented that synthetic cursor tests prove arithmetic/staging only. No gameplay code changed.

## 2027-01-01 — Trace the listed-actor step script reload

Followed event opcodes `$97-$9A` through `EventOpStepActor` and `$83:D416`. The handler stores selector `$20` in `$7E:070A`, stages the one-cell candidate coordinates, resets actor state/timer, then reloads the selected actor's primary script. `$83:D416` transfers D to A, reads the selector in M8, shifts it left in M8, reads a word through X16, adds `$A1D4`, and stores a bank-$91 pointer. Corrected the earlier table count: the 40-byte `$070A` count is the number of actor slots, not the number of selector words. The effective index is `(D & $FF00) | ((selector << 1) & $00FF)`; with D=`$0000`, selectors `$80..$FF` alias `$00..$7F`, giving 128 effective rows at `$91:A1D4..$91:A2D3` (256 bytes). The generated USA image has zero-fill across this span because the checked-in listing has no `org $91`; it is not original data. A CFG pass over all 2,307 metadata roots found six direct calls to `$83:D416`, all with caller-inherited `dp=ENTRY`; the native D value remains unresolved. Separately, party-scene's selector-input bytes at `$84:82D0..$84:82D2` are explicitly `$03,$0A,$0A`, while the next two bytes before `$84:82D5` are fill. This input table is distinct from the missing pointer table.

Added `actor_primary_script_loader_test.c` and executed the actual `$83:D416` routine for all 256 selector bytes with D=`$0000`. It checks 8-bit shift/bit-7 alias, pointer-row read, 16-bit base addition, bank-$91 store, untouched guard bytes, and caller CPU state. Four extra fixtures vary incoming A's high byte at D=0; four more use nonzero D high bytes to verify the effective X table index. Strict C11 warning build and focused run pass: 264 synthetic cases. The function metadata does not record D, and all six static callsites retain caller-inherited DP in the listing CFG, so the real caller D precondition remains open; authored table entries and script behavior remain unavailable. The refreshed strict aggregate passes 266 direct + 13 dedicated + 1 smoke (280 programs), and the host build succeeds. This is source-level validation only.

## 2027-01-01 — Exercise the Ancient Cave treasure object cap

Extended `ancient_cave_treasure_room_gate_test.c` to six actual-source routes. The new synthetic route inserts all 13 treasure-room objects, consumes 57 RNG draws across the 55-byte table cycle, verifies the cursor wraps to index 2, and observes seven placed chests for the selected coordinate stream. The separate capacity-capped fixture still places all eight chests. The focused strict-warning run passes, then the full aggregate passes 270 direct harnesses + 13 dedicated runners + 1 resource-codec smoke program (284 C programs). These are source-level synthetic results; authored table contents and retail floor distribution remain unknown.

Added `battle_target_action_reject_gate_test.c` for the early reject branches in `$85:D0CD`. The extracted target-action routine is called with synthetic work records and a bounded `$85:C168` actor-resolution stub. All three checks pass: the `$10` action flag plus target status `$80` stores result 3; `$20` plus status `$40` stores result 2; and both matching status bits take the first rejection. Each verifies action flag bit 0, return PC `$85:D115`, one resolver call, and caller CPU/stack restoration. Strict C11 warnings-as-errors focused compile/run passed. Original table values and runtime reachability remain unknown. The full aggregate passed: 298 direct + 13 dedicated + 1 resource smoke = 312 C programs; `cmake --build build/audit-linux-runtime-gl --parallel 3` passed.

Expanded `battle_status_roll_step_test.c` to compose eight actual status-roll step calls for both additions and removals, while retaining the four threshold-boundary cases. Synthetic fixtures verify Y progression, all continuation/final PCs, reversed comparison-bit order in the mask, actor status merge, changed-status byte, and a neighboring-byte canary. All six focused cases passed under strict C11 warnings-as-errors, and the complete aggregate passed with 298 direct harnesses + 13 dedicated runners + one resource-codec smoke program (312 C programs). The random child and original status tables remain unverified.

Extended `battle_status_roll_step_test.c` with a full byte-domain threshold sweep: all 65,536 sample/chance pairs for the add path and all 65,536 for removal (131,072 total). The reconstructed step sets compare carry exactly for sample >= chance, including equality, on both offset families. The focused harness passes seven grouped checks, including the two previously added eight-step merges. Full aggregate passes: 298 direct + 13 dedicated + 1 resource smoke = 312 C programs. Synthetic samples only; no authored chance table or random-child loop was used.

Composed `Lufia2RandomScale` with the actual status-roll step in 51,712 synthetic combinations: all 256 source bytes × chance 0–100 × add/remove sides. The bus models `$4202/$4203/$4217`; each case checks scaled sample `(raw * 100) >> 8`, random index increment, action-record chance comparison, status mask, Y step, and CPU/stack/bank return. Together with 131,072 exhaustive sample/chance comparisons and both eight-step merges, the focused test has eight grouped checks. Full aggregate passes: 298 direct + 13 dedicated + 1 resource smoke = 312 C programs. This composes the two actual source helpers, not the parent target routine's child-call adapter or authored status data.

Integrated `Lufia2RandomScale` output with `Lufia2BattleStatusRollStep` for 51,712 combinations: all raw RNG bytes, chances 0–100, and both status sides. The synthetic SNES multiplier model verifies output 0–99, index advance, compare mask, branch boundary, and register/stack/bank return. Full aggregate passed with 298 direct harnesses, 13 dedicated runners, and one resource smoke (312 total). This is a helper-to-helper source test, not the full parent action child-call flow; authored chance bytes and original-ROM execution remain open.

Added `battle_action_attribute_cursor_test.c` for actual `$85:D3ED`. Seven fixtures verify the action cursor values `$30..$54` step by six, actor index increments by two, and the last field reaches `$5A`/`$85:D3FD` while prior fields return to `$85:D33D`. This explicitly confirms the zero-field loop advances through `AdvanceActionAttribute`. Focused strict C11 and configured PC-port build pass; full aggregate passes 299 direct harnesses + 13 dedicated runners + one resource-codec smoke program (313 total). Source-level cursor check only; authored action data and end-to-end scaling remain open.

Added `battle_action_status_setup_test.c` for actual status-roll setup step entries `$85:D400` and `$85:D432`. The two cases check remove/add initialization, direct-page mask seed 1, Y=`$7A/$78`, A=`100`, expected child boundary `$85:D409/$85:D43B`, stack/bank/width state, and no unrelated state changes. Strict C11 focused test and configured `audit-linux-runtime-gl` build pass. Full synthetic aggregate passes 300 direct + 13 dedicated + 1 resource smoke = 314 C programs. Authored chance records and full parent child-call execution remain open.

Added `battle_status_scan_empty_targets_test.c` for actual `Lufia2BattleExpireStatuses` and `Lufia2BattleRecoverStatuses`. With the actor resolver stubbed to report no record, both scans traverse five ally masks `$10,$08,$04,$02,$01`, then six enemy masks `$A0,$90,$88,$84,$82,$81`; each makes the expected 22 ordered child calls and restores caller stack/bank/width state. Focused strict C11, configured `audit-linux-runtime-gl` build, and the full aggregate pass (301 direct + 13 dedicated + one resource smoke = 315 C programs). Active status/timer/recovery-message paths and ROM-backed data remain open.

Added `battle_timed_status_expiry_step_test.c` for actual `Lufia2BattleTickStatusMessage`. Synthetic timer 2→1 preserves actor timed bit `$80` and returns after three resolver calls; timer 1→0 clears `$80` and invokes name, expiry phrase, and message child boundaries in order (six calls total). Both cases check exact return PC, timer and status bytes, frame sizes/sites, stack, bank, and widths. Focused strict C11 and configured runtime/GL build pass. Full aggregate passes 302 direct + 13 dedicated + one resource-codec smoke program (316 total). Lookup/presentation children and authored effect records are synthetic; no ROM/runtime claim.

Added `battle_status_recovery_miss_test.c` for the actual recovery scan with one active ally status `$20`. The fixture resolves that actor, supplies synthetic bound-7 result 5, confirms bit `$20` remains set, and verifies the returned accumulator suppresses subsequent `$10/$08` rolls before the scan continues through empty slots. It checks ordered child calls (24 total), one cure-slot lookup, one random call, return PC, stack and bank state. Focused strict C11, configured PC-port build, and the full 317-program aggregate pass. Random output and message/UI services are stubbed; cure success and authored records remain open.
## 2027-01-02 — Join Capsule feeding to actual form advance

Updated the ordinary `FeedItem` caller fixture so the `$20` meter-limit route calls actual `$82:C78E` instead of simulating that child return. The nested form advance executes 85 source child calls, including its 64-frame loop, and composes actual `$82:C492`, `$82:C482`, and `$82:C53A`. The test checks the selected form and saved form state increment, mapped-form value, food-meter clear, and caller continuation. Focused strict-warning C11 compile/run and the full aggregate pass (307 direct + 13 dedicated + 1 resource smoke = 321 C programs). Synthetic thresholds and mapping do not validate authored data or retail runtime.
## 2027-01-02 — Integrate special Capsule food routes

Extended the FeedItem child bridge to call actual `$82:CC58` for both evolution and reversion cases. Synthetic table matches drive actual state changes (`1→9`, `$0D→5`), selected-form changes (`2→5`, `2→3`), and actual packed inventory decrement through `$82:FAD0`. The strict-warning focused harness and full aggregate pass (307 direct + 13 dedicated + 1 resource smoke = 321 C programs). The table bytes and effects are fixtures, not retail data.
## 2027-01-02 — Test event-word bank rollover

Added `event_reader_word_test.c` for actual `$80:E8AD` word assembly composed with the actual `$80:E8B9` byte reader. It checks ordinary cursor advance, a word split across `$80:FFFF`/`$81:8000` with script-bank and DBR update, little-endian A result, and the X8 entry handoff. Strict-warning focused compile/run and the full aggregate pass (308 direct + 13 dedicated + 1 resource smoke = 322 C programs). Test bytes are synthetic; no original script payload is present.
## 2027-01-02 — Test event pointer-window state

Added `event_pointer_cursor_test.c` for actual event pointer set, rewind, and publish routines. It covers both pointer-window branches, base-bank `$FF` wrap, one-byte backward crossing at `$8000`, no-crossing at `$8001`, the M8-preserved high byte in A, and the saved pointer/bank pair. The strict-warning focused harness and full aggregate pass (309 direct + 13 dedicated + 1 resource smoke = 323 C programs). Inputs are synthetic.
## 2027-01-02 — Join enemy script route to actual battle VM

Extended `battle_enemy_script_route_test.c` to execute actual `$85:B452` from actual `$81:B1C9` through the relative-script adapter. One fixture supplies synthetic `$28,$00` bytes and table words; the real VM writes action code `$0001`/argument `$0000`, consumes END and returns at the expected cursor. Strict-warning focused compile/run and full aggregate pass (309 direct + 13 dedicated + 1 resource smoke = 323 C programs). This proves plumbing for one synthetic script, not enemy action policy or authored data.
## 2027-01-02 — Route shop permission through item records

Replaced the controlled `$81:F194` return in the allowed shop-sale composition with the actual `Lufia2ItemRecordByte` implementation, driven by a synthetic bank-$96 relative pointer and payload. Updated the protected-sale refusal harness to execute the same loader and assert it reads first byte `$20`. Focused strict-warning runs pass for both the allowed complete sale and protected refusal. The full aggregate passes 319 direct + 13 dedicated + 1 resource smoke (333 C programs); the Linux-GL target builds successfully. No authored ROM item-table bytes or gameplay execution were used.

## 2027-01-02 — Load item data in the sale-price test

Replaced the controlled record-loader child in `shop_sale_price_prepare_test.c` with actual `Lufia2LoadItemRecord`, backed by synthetic bank-$96 pointer/record data and bank-$9E name data. Added low-WRAM mirroring to the fixture bus because the source temporarily reads the item ID through a bank-$96 WRAM mirror. Actual sale preparation and price adjustment still produce 501 from synthetic 1001. Focused strict-warning run passes; the full aggregate passes 319 direct + 13 dedicated + 1 resource smoke (333 C programs), and the Linux-GL build succeeds. No authored ROM values or runtime were used.

## 2027-01-02 — Compose real sale preparation with sale commit

Expanded `shop_sale_flow_test.c` so `$82:DEA4` calls actual `$82:D970` preparation, `$82:DA13` equipped-count logic, `$81:F1C5` record loading, and `$82:9918` adjustment before actual packed-count increment, inventory subtraction, and gold credit. One synthetic bank-$96 record supplies permission byte 0 and price 1001; adjusted price is 501 and the controlled UI confirmation sells two units, leaving the slot empty, incrementing its count by two, and changing gold from 200 to 701. Strict-warning focused test passes. Full aggregate passes 319 direct + 13 dedicated + 1 resource smoke (333 C programs); Linux-GL build succeeds.

## 2027-01-02 — Verify stock-list rebuild after a sale

Changed the `$82:E433` child in `shop_sale_flow_test.c` to execute actual `Lufia2MenuBuildOwnedItemList`. The same synthetic two-unit sale now checks count 2 in the per-item nibble, an empty inventory slot, gold 200→701, and a one-entry owned-item list `$0405` plus zero terminator. Focused strict-warning test passes. Full aggregate passes 319 direct + 13 dedicated + 1 resource smoke (333 C programs); Linux-GL build succeeds.

## 2027-01-02 — Test sale and mode-3 repurchase together

Extended `shop_sale_flow_test.c` through an actual `$82:E02C` buy from the stock created by the sale. Actual receive finds/stores one item in the cleared inventory, actual payment debits 501, and actual `$82:DE75` mode-3 finish decrements the packed stock count. Final list rebuild emits `$0205` with count 1; the round trip is gold 200→701→200. UI input, synthetic item record and table sentinel remain controlled fixtures. Focused warnings-as-errors passes; aggregate passes 319 direct + 13 dedicated + 1 resource smoke (333 C programs); Linux-GL build succeeds.

## 2027-01-02 — Test mode-3 purchase quantity preparation

Added `shop_purchase_preparation_stock_test.c` for actual `$82:D7BE`, `$82:E709`, and `$82:FC7D`. It checks empty-stock quantity/message routing, one-unit stock, and minimum selection across stock/listed/equipped limits (limits 4 and 1). The `$82:DA13` count provider and presentation calls are controlled. Focused strict-warning test passes; full aggregate passes 320 direct + 13 dedicated + 1 resource smoke (334 C programs), and Linux-GL build succeeds.

## 2027-01-02 — Revalidate the archive checks

Reran the strict-warning synthetic C aggregate: 320 direct harnesses, 13 dedicated runners, and 1 resource-codec smoke program passed (334 programs total). Python unittest discovery passed all 51 tests. The cached `build/audit-linux-runtime-gl` build also completed successfully. A first build attempt used the obsolete path `build/audit-linux-runtime` and failed because that directory does not exist; rerunning the documented `-runtime-gl` build succeeded. These checks use source and synthetic fixtures, not a verified original ROM or gameplay session.

## 2027-01-02 — Test field actor probe selection

Added `field_actor_probe_test.c` and executed actual `$83:BAC2` with eight synthetic actor layouts. The cases check slot 8–39 scan coverage, state bit `$04` skip, equal X/Y matching, the `actor X + 1` edge only at per-slot `$7F:E216 >= 2`, width and row misses, and CPU/carry/scratch return state. Focused strict-warning compile/run passes. Full aggregate passes 321 direct + 13 dedicated + 1 resource smoke (335 C programs); Python discovery passes 51 tests and Linux-GL build succeeds. This does not cover `$83:BA06` directional table/attribute setup, `$83:BB08` Scene interaction, authored rows, or runtime dialog behavior.

## 2027-01-02 — Test field actor-interaction rejection gates

Added `field_actor_interaction_reject_test.c` to execute actual `$83:BB08` through its actor-record and Scene-lookup children. Two synthetic cases prove rejection on Scene lookup `$FFFF` and actor-state bit `$80`; both check `$09AB/$09AC` actor-ID staging, unchanged actor state, carry-set return and balanced PB/DBR/stack. Focused strict-warning compile/run passes. Full aggregate passes 322 direct + 13 dedicated + 1 resource smoke (336 C programs). Successful interaction and retail Scene/dialog data remain unverified.

## 2027-01-02 — Test interaction typing-sound selection

Added `field_interaction_typing_sound_test.c` for actual `$80:C1DF`. It checks `$FF` actor-ID skip, carry-set lookup preserving the previous sound code, and all 256 `$7E:1291` bytes with carry clear, confirming the source calculation `(value >> 5) + $45` and output range `$45`–`$4C`. Focused strict-warning compile/run passes all 258 cases. The full aggregate passes 323 direct + 13 dedicated + 1 resource smoke (337 C programs). Authored actor IDs, Scene lookup results and downstream text behavior remain unverified.
## 2027-01-02 — Compose successful NPC interaction selection

Added `field_actor_interaction_success_test.c` to execute actual `$83:BB08` and nested actual `$80:C1DF`. One synthetic eligible actor passes the Scene gate, receives interaction-state bit 0, faces the leader, and selects typing-sound code `$4A` from `$1291=$A0`; ordered service handoffs, actor-ID state, carry, and PB/DBR/stack return are checked. Strict-warning focused run and full aggregate pass (324 direct + 13 dedicated + 1 resource smoke = 338 C programs). Scene/actor-record/group-facing/actor-ID lookup children remain controlled; actual `$83:BB76` preparation is included. This does not establish authored NPC data, event launch, or visible dialogue.

## 2027-01-02 — Resolve the `$1260` field meaning

Compared `$80:C1DF` writes with text-engine reads. `$1260` is named `TEXT_TYPING_SOUND`; `TextTypingSoundDue` checks zero, toggles the phase for nonzero values, then `Lufia2QueueDeferredSound` writes the selected value to the sound command when map mute bit `$02` is clear. Renamed the synthetic selector harness to `field_interaction_typing_sound_test.c` and corrected local descriptions that called `$1260` an interaction variant. The upstream function symbol remains unchanged. This is source-level usage evidence; actual actor mappings and audible samples are not present in the workspace.
## 2027-01-02 — Trace actor key through the Scene pointer lookup

Replaced the controlled Scene-result child in `field_actor_interaction_success_test.c` with actual `$80:BFE7` / `Lufia2SceneScriptSelectRecord` and its actual Scene finder. A synthetic X=6 list keyed by actor ID `$23` resolves offset `$0100` relative to Scene base `$8000`, writes script pointer `$87:8100` to `$09B7/$09B9`, and returns into the successful `$83:BB08` path; the test also checks `$83:BB76` text-control initialization and `$80:C1DF` typing-sound selection. Strict-warning focused test passes; full aggregate passes 324 direct + 13 dedicated + 1 resource smoke (338 C programs). Scene bytes and target script contents are synthetic.

## 2027-01-02 — Correct event VM budget report scope

Recompiled and ran `event_vm_budget_boundary_test.c` with C11 strict warnings; all 14 checks pass. Corrected the report's stale aggregate count to the latest documented 325 direct + 13 dedicated + 1 resource smoke (339 programs) and made explicit that weighted-handler overshoot is source-derived but not covered by the current harness. This avoids presenting a source observation as a runtime-tested boundary. No ROM-backed or authored-script behavior is claimed.

## 2027-01-02 — Exercise weighted event budget overrun

Extended `event_vm_budget_boundary_test.c` with actual event opcode `$7B` (`$80:D5AF`) after 4,033 NOPs. Four synthetic inactive layer bytes let the real scroll update return; its 63-unit precharge plus one completion unit takes `run.total` to 4,097. The next NOP is fetched but its handler is skipped at `$80:CC3F`. The expanded strict-warning harness passes 17 checks. The complete aggregate passes 325 direct + 13 dedicated + 1 resource smoke (339 C programs). This is synthetic source execution, not retail map/script evidence.

## 2027-01-02 — Test text command bank rollover

Extended `text_palette_word_test.c` with a composed three-byte `$80:B7C2` palette-set command whose selector is at `$80:FFFE`, low word byte at `$80:FFFF`, and high byte at `$81:8000`. The real text operand reader increments and publishes the script bank; the command writes the expected CGRAM word and returns with Y=`$8001`, DBR/script bank `$81`, and preserved caller state. The focused strict-warning harness passes 879,617 checks. Full aggregate passes 325 direct + 13 dedicated + 1 resource smoke (339 C programs). The fixture is synthetic and does not establish an authored command or palette.

## 2027-01-02 — Test text choice navigation

Added `text_choice_navigation_test.c` with actual `TextOpChoice` and a synthetic WRAM/input bus. Six paths check up/down movement, wraparound from index 0 to last and last to 0, up precedence on simultaneous inputs, old/new cursor tilemap writes, A confirmation through a synthetic relative target, and B cancellation with unchanged script pointer/bank. Focused strict-warning test passes 28 checks; full aggregate passes 326 direct + 13 dedicated + 1 resource smoke (340 C programs). Choice targets, strings and authored data remain unverified.


## 2027-01-02 — Close Capsule action-runner boundary

Extended `tools/battle_capsule_action_pipeline_test.c` so its `$81:B057` child calls actual `Lufia2BattleRunActorAction` instead of stopping at a stub. A synthetic nonzero `$0A5B` disabled flag takes the source-confirmed early return `$81:B089`; the four existing Capsule lookup fixtures still pass. Full strict-warning aggregate passes 326 direct + 13 dedicated + 1 resource smoke (340 C programs). The fixture does not test the enabled presentation path or authored Capsule table/effect data. README and Capsule battle report now state that boundary precisely.

## 2027-01-02 — Recheck aggregate and port build

Re-ran the complete strict-warning C harness collection after the Capsule action-runner change: 326 direct harnesses, 13 dedicated runners, and one resource smoke program passed (340 total). Python unittest discovery passed all 51 tests. The configured `build/audit-linux-clean-gl` Linux-GL port build also succeeded. These are source/synthetic checks and a build result; they do not establish exact ROM parity or authored runtime behavior.
## 2027-01-02 — Compose field tick with text choice dispatch

Extended `field_tick_text_engine_bridge_test.c` with a second synthetic path through `Lufia2FieldEventTickWithServices`, the actual `$80:CA14` text handler lookup, and actual `TextOpChoice`. Pressed A selects choice 1, resolves synthetic relative offset `$0030` against `$9100`, and stores `$87:9130`; a deliberately unsupported next opcode returns at `$80:9D3B`. The existing WAIT_FOR_BUTTON fixture remains intact. Focused strict C11 compile/run passes, and the complete aggregate passes 326 direct + 13 dedicated + 1 resource smoke (340 C programs). The sentinel stops before any authored dialogue target, so this is a source-path composition check only.
## 2027-01-02 — Join NPC interaction to choice target

Extended `field_actor_interaction_success_test.c` from its WAIT opcode continuation to an actual source path through `$83:BB08`, the keyed Scene-record selector, `$80:9CB8` field tick, `$80:CA14` opcode dispatch and `$80:9F37` choice handler. Synthetic actor key `$23` selects `$87:8100`; A confirms entry 1, and table offset `$0030` against script base `$8100` stores target `$87:8130`. The synthetic `$FF` sentinel stops at `$80:9D3B`. Focused strict C11 compile/run passes. Authored Scene records, choice target data, and post-choice behavior remain unknown.
## 2027-01-02 — Exercise a real dialog follow-up after choice

Replaced the actor-to-choice fixture's stop sentinel with actual text opcode `$01` at the selected target. The end-to-end synthetic NPC path now runs actor `$23` through keyed Scene selection, actual field tick, actual CHOICE A-confirm to `$87:8130`, then actual `WAIT_FOR_BUTTON`, which exits at `$80:9DB2` with pointer `$87:8131`, text state `$82`, DBR `$7E`, and balanced stack. Focused strict C11 run passes, and the complete aggregate passes 326 direct + 13 dedicated + 1 resource smoke (340 C programs). This tests source sequencing with synthetic Scene and script bytes, not authored dialog contents or rendered UI.
## 2027-01-02 — Join NPC choice to quest flag mutation

Extended the same NPC-to-text harness so the selected synthetic target now contains actual `$1A` (`SET_FLAG`) operand `$0B`, followed by actual `$01` (`WAIT_FOR_BUTTON`). The complete chain runs `$83:BB08` actor selection → field tick → CHOICE A-confirm → flag helper → wait/return. With a synthetic one-hot mask table, flag 11 sets bit 3 in event-flag byte `$077F`; final cursor is `$87:8133`, text state `$82`, and the caller stack/DBR restore. Focused strict C11 run passes. Mask values and script bytes are synthetic and do not identify an authored quest flag.
## 2027-01-02 — Test quest-flag conditional dialogue branch

Extended the NPC chain after `$1A SET_FLAG`: actual text opcode `$15 GOTO_IF_FLAG` tests the same synthetic flag 11 and reads relative target `$0050`. The set flag takes the true branch to `$87:8150`, where actual `$01 WAIT_FOR_BUTTON` exits; the `$FF` byte at the false-branch fallthrough `$87:8136` remains unvisited. Focused strict C11 run and full aggregate pass (326 direct + 13 dedicated + 1 resource smoke, 340 programs). The fixture confirms final cursor `$87:8151`, event flag byte `$077F=$08`, text state `$82`, and balanced caller state. Tables, mask bytes, and scripts are synthetic; no retail quest assignment is inferred.

## 2027-01-02 — Add fail-closed ROM reference check

Added `--verify-reference` to `tools/rom_map_event_index.py`. It normalizes an optional 512-byte copier header, reports size/SHA-256/reference match only, skips map-table extraction, and returns exit status 1 on mismatch. The current code-listing artifact is rejected with its recorded SHA-256 `977d95...50b92`. Added synthetic tests for mismatch and normalized-header match; all 53 Python tests pass. README and the ROM availability report document the command and limits. No original ROM is present or validated.

## 2027-01-02 — Fail closed during table extraction

Hardened the ROM map/event CLI: a nonmatching image now returns exit 1 with identity JSON and no map rows by default. `--allow-unmatched-reference` is the explicit diagnostic-only override; the hash-only `--verify-reference` and override are mutually exclusive. Added two subprocess tests proving both behaviors and corrected the earlier build-artifact reproduction command to include the override. Full Python discovery passes 55 tests. No retail ROM is present.

## Current continuation — 2027-01-02

Added `tools/text_flag_branch_exhaustive_test.c`. It invokes the actual `TextOpGotoIfFlag` handler over all 256 flag-byte values, each set and clear (512 cases), checking index/mask selection, relative branch behavior, bank preservation, CPU width state, and stack balance. The test notes the handler boundary: script pointer publication is performed by the enclosing VM loop and is not asserted here. Focused test passes; complete strict-warning C aggregate passes 327 direct + 13 dedicated + 1 resource smoke (341 total). Updated current README and coverage counts. Exact retail-ROM authored flags and runtime quest paths remain unverified.

## 2027-01-02 — Disambiguate battle record-name bridge

Followed the `$85:9510` bridge used by spell and item battle handlers. Its pinned binding resolves to `Lufia2BattleCopyRecordName`: it copies/trims the name in `$0B77` (`WRAM_RECORD_BUFFER`) into `WRAM_TEXT_WAIT_ACTOR` and preserves A/X. It is not a producer for the 136-byte target-action record and does not assign DP `$B5..$B7`. Added this distinction beside the still-open source-pointer ownership boundary in the target-action report. This is a source/binding fact; actual authored record bytes and retail reachability remain unavailable.

## 2027-01-02 — Separate battle direct-page pointer roles

A focused census of DP `$B5` references found three distinct roles: inherited source-action pointer in `$85:CE6F`, saved-action pointer set by the separate menu-effect eligibility helper (paired with `$B8` pointing at live work), and turn-record destination pointer in the `$85:CDBB` record-copy helper. `$85:CDE5` uses `$B8` as an action-record destination. The target-action report now states that the unresolved question is the specific source/action-record handoff into `Lufia2BattlePrepareTargetedAction`, rather than falsely implying that `$B5` is never assigned anywhere. No exact ROM values or authored action joins were inferred.

## 2027-01-02 — Census callers of alternate action preparation

Searched the pinned decomp source for direct calls to `$85:CE21`. The four caller groups are menu item, menu spell, battle alternate attack, and the general actor-action presentation path. Menu callers load record/script/message context; battle callers save the current work area through `$85:CD8C`. None of the immediate caller bodies writes DP `$B5..$B7` before the call, and `$85:CE21` itself does not initialize those bytes before delegating to `$85:CE6F`. Documented this inherited-state boundary in the target-action report; earlier callers/native omitted context and authored pointer contents are still unknown.

## 2027-01-02 — Map action result rows and adjustment pass

Mapped the result half of `$85:CE21`: it clears 11 × 30-byte rows at `$7F:F60C`, target execution stores rows through `$85:D94F`, and when result flag bit `$02` is set `$85:CF68` scans rows and accumulates their eleven words. The row builder writes count at +0, result word +2, copied action-work words +4..+24, and result bytes +26/+28; `$85:CFAB` accepts rows with marker `$80` and adds those words to action-work offsets +20..+80 at six-byte strides. The report keeps raw offsets separate from semantic guesses and explicitly notes that this result table does not identify the preexisting `$B5..$B7` input pointer. No authored row values or runtime traces are claimed.

## 2027-01-02 — Test battle action result row serialization

Added `tools/battle_action_result_row_test.c`, which calls actual `$85:D94F` with synthetic action work and a modeled SNES WRAM port. The focused strict C11 `-Wall -Wextra -Wpedantic -Werror` compile/run passes: two 16-bit header fields (+0 target count, +2 action result), 11 copied words at +4..+24, trailing bytes +26/+28, exactly 30 port writes, an untouched following-byte canary, and preserved caller stack/PB/DB. This test corrects the row description to word fields at +0 and +2. It does not validate authored data or retail runtime behavior. Full aggregate passes: 329 direct + 13 dedicated + 1 resource smoke (343 C programs).

Full strict-warning C aggregate rerun after adding the result-row harness passes: 328 direct + 13 dedicated + 1 resource-codec smoke program (342 total). The existing configured Linux-GL build is unchanged; this work only adds a synthetic harness and documentation. No retail-ROM comparison was possible.

## 2027-01-02 — Compose action result row with adjustment consumer

Extended `battle_action_result_row_test.c` after the serialization checks to call actual `$85:CF68` and dispatch each of its 11 `$85:CFAB` child calls to `Lufia2BattleAccumulateActionAdjustment`. The generated synthetic row carries marker `$0080`; all 11 copied words are accumulated into their six-byte-spaced action-work destinations and then negated by the source routine. Focused warnings-as-errors run passes. Full aggregate passes: 329 direct + 13 dedicated + 1 resource smoke (343 C programs). This composes source logic with a synthetic active row, not authored runtime records.

Full strict-warning C aggregate rerun after composing the consumer passes: 328 direct + 13 dedicated + 1 resource-codec smoke program (342 total). The actual row producer and adjustment consumer are now covered together in one synthetic fixture. No retail-ROM comparison or authored-data validation is claimed.

## 2027-01-02 — Exhaust action-row marker byte

Extended the composed result-row harness with all 256 possible first-byte marker values passed directly through actual `$85:CFAB`. For `$80`, each of the eleven row words is added to its corresponding six-byte-spaced action-work word; for all other values, all eleven baseline words remain unchanged. The focused strict-warning run passes. Full aggregate passes: 329 direct + 13 dedicated + 1 resource smoke (343 C programs). This exhausts the handler's marker-byte domain with synthetic records; it does not identify authored row values.

Full strict-warning C aggregate rerun after the 256-marker sweep passes: 328 direct + 13 dedicated + 1 resource-codec smoke program (342 total). The sweep adds no separate executable, so aggregate counts are unchanged.
## 2027-01-02 — Reconcile host INI patch state

Checked the INI flush-error patch against the pinned `Lufia2SNESRecomp` submodule at `8c0c315d036ce38f48c18c1c766c78c7082e180b`. Its `src/main.c` working-tree diff exactly matches the tracked parent patch: both `EnsureDefaultConfig` and `EnsureDefaultPlatformConfig` combine the `fwrite` and `fclose` results. A dry-run apply fails because this change is already present, not because the patch is out of date. Preserved the submodule as-is and changed the host persistence report to describe the actual state and avoid telling a future continuation to apply it twice. Existing harness evidence covers the buffered flush error. No source was modified in the pinned submodule during this continuation.
## 2027-01-02 — Disambiguate map logic and dialog VMs

Rechecked the field opcode inventory and its separate source-routing audit. It reports 162 target constants with full source routing (57 primary, 71 actor/object, 17 condition, 12 compare-table, 9 cell-table; four constants are shared), 174 unique byte IDs annotated in local comments, and 17 handler targets with no local byte-ID comment. The external command catalog cited in the map-logic reports fills the 17 command-name holes for the 191-byte `$00..$BE` domain, but cannot pair the local handler targets without the missing `$80:E5A4` ROM pointer words. Corrected the broad field-VM report to identify this as map logic and explicitly separate the narrative text/dialog VM. The two focused Python unittest modules passed all 8 tests; both inventory commands reproduce the counts. No code or ROM data changed.
## 2027-01-02 — Trace narrative speaker handler family

Inspected the separate text VM's `$80:CA14` dispatch and its nine speaker-related handler targets. `$80:A06E` reads a speaker selector byte; `$80:B8F9` refreshes speaker-derived state; seven native handler addresses select actor slots 0, 1, 2, 3, 5, 4, and 6. The shared update finds the actor and computes typing sound from byte `$7E:1291` using five logical shifts and addition `$45`. Added a source-evidence section to the dialogue report while keeping opcode IDs, data meaning, and authored NPC dialogue unclaimed. The exact table and scene data are still absent. No implementation or test changes.
## 2027-01-02 — Compose choice into flag-gated dialog continuation

Extended `field_tick_text_engine_bridge_test.c` so the actual selected choice target continues through actual narrative text opcodes. Entry 1 resolves to `$87:9130`; `$1A` sets synthetic event flag `$0B`, `$15` tests it and branches by relative offset `$0010` against base `$9100`, and `$01` waits at `$87:9110`. The fixture supplies the synthetic bit-mask byte `$08` for flag `$0B`; final text pointer is `$87:9111`, flag byte `$077F` contains that bit, and `TextEngineExit` returns at `$80:9DB2` with field caller state restored. Focused strict-warning compile/run passes. Full C aggregate passes 328 direct + 13 dedicated + 1 resource smoke (342 total). This is a source-path composition with synthetic scripts/table rows, not original NPC/quest content evidence.
## 2027-01-02 — Join event request, Scene record, and dialog choice

Extended `field_tick_text_engine_bridge_test.c` so the choice scenario starts by calling actual `Lufia2FieldBeginEventControl`, not by pre-seeding text state and pointer. A synthetic request key `$42` resolves through synthetic Scene records rooted at `$87:8000` to text script `$87:8060`. The field tick runs actual `$0B CHOICE`; confirming entry 1 selects target `$87:8090`, where actual `$1A SET_FLAG` sets flag `$0B` and actual `$15 GOTO_IF_FLAG` branches through synthetic mask `$08` to `$87:8010`; actual `$01 WAIT_FOR_BUTTON` exits at `$80:9DB2` with final text pointer `$87:8011`. The focused strict-warning compile/run passes. The complete aggregate rerun passes 328 direct + 13 dedicated + 1 resource smoke (342 programs). This joins event lookup, keyed Scene records, choice, flag mutation/branch, and text continuation on one synthetic memory bus; no authored ROM bytes are represented.
## 2027-01-02 — Exercise all event-flag IDs through save/restore

Extended `field_save_state_transfer_test.c` to test every flag ID `$00..$FF` through actual field-state capture and restore. Each case seeds one bit in the 32-byte event-flag area `$7E:077E..079D`, captures the 0x22C-byte field block into `$7E:3812..3A3D`, clears the live flag bytes, restores, and checks all 256 bits so exactly the selected one survives. Focused strict-warning compile/run passes 67,940 assertions. The full aggregate passes 328 direct + 13 dedicated + 1 resource smoke (342 C programs). Updated save and actor-lifetime reports plus README. This validates only the source copy path with synthetic flags; the event-flag mask table, authored quest meanings, SRAM transform/checksum and real game save/load remain outside this fixture.
## 2027-01-02 — Round-trip captured field state through SRAM transforms

Added `field_flag_sram_roundtrip_test.c`, composing actual field-state capture, production `Lufia2WriteGameFile`/`Lufia2SaveFileChecksum`, and actual `Lufia2ReadGameFile` on a synthetic 2 KiB SRAM slot. A deterministic test child supplies random values and seed-reset behavior. The test confirms the complete payload `$04..$07FF` and captured field block `$7E:3812..$3A3D` (including synthetic flag `$FF`) return byte-identically after encryption/decryption. Focused warnings-as-errors compile/run passes. Full aggregate also passes 329 direct + 13 dedicated + 1 resource smoke (343 C programs). This does not call the outer `$80:90C9` save orchestrator or packed-state parent in the same harness; those are separately inspected/tested. Updated save persistence report and README. No ROM, authored SRAM, host file I/O, or real random stream.

## Current continuation — Compose outer save pipeline and field flags

Extended the same SRAM roundtrip fixture to invoke actual `Lufia2SaveGameFile` (`$80:90C9`) and actual `Lufia2SavePackState` (`$85:C954`) between field capture and the writer. Its nested party/capsule record providers and RNG/seed callbacks remain synthetic; the outer order, field capture, pack parent, encrypt/checksum, and decrypt are actual source routines. Focused strict C11 warnings-as-errors passes, with every saved payload byte and the captured field block surviving readback. Full aggregate passes: 329 direct + 13 dedicated + 1 resource smoke (343 C programs). This closes a composition gap in the modeled save pipeline but does not establish authored party/capsule contents or frontend disk persistence.

## Current continuation — Restore field state after SRAM load

Extended the composed save roundtrip through actual `Lufia2RestoreSavedFieldState` after SRAM decryption. The harness poisons the live 0x22C-byte destination, restores it from the loaded save buffer, and checks the full saved range byte-for-byte, including all 256 event-flag bits. The focused strict-warning test passes. This confirms source dataflow from outer save through SRAM read back into live field state with synthetic records/RNG; authored quest semantics and retail SRAM remain unverified. Full aggregate passes: 329 direct + 13 dedicated + 1 resource smoke (343 C programs).

## Current continuation — Use actual party, Capsule, and record checksum packers

Replaced the synthetic party-record stride, Capsule-record stride, and packed-record checksum in the end-to-end save fixture with actual `Lufia2SavePackPartyRecord`, `Lufia2SavePackStatBits`, `Lufia2SavePackCapsuleRecord`, and `Lufia2SaveRecordChecksum`. The `$85:CC69` party prefix-preparation child remains stubbed; file RNG/seed callbacks also remain synthetic. Focused warnings-as-errors passes, including SRAM readback and field restore. Full aggregate passes: 329 direct + 13 dedicated + 1 resource smoke (343 C programs). This narrows the save pipeline's synthetic boundary to named helper services instead of whole record packers.

## Current continuation — Execute party stat derivation in save roundtrip

Replaced the remaining `$85:CC69` child stub with actual `Lufia2SaveDerivePartyStatBonuses`, which now invokes actual `Lufia2PartyBaseStats` at `$81:F87F`. The fixture uses synthetic/zeroed stat tables and record contents; the algorithmic call/return, width, bank, and dataflow execute from project source. Focused warnings-as-errors passes. Only SRAM random values and seed reset remain controlled test services in this composed path. Full aggregate passes: 329 direct + 13 dedicated + 1 resource smoke (343 C programs).

## Current continuation — Use the original save RNG routines

Replaced the synthetic random-value and seed-reset services with actual `Lufia2RandomScale` and `Lufia2SeedRandom` calls in the save/load roundtrip. The test bus models the SNES multiply registers; an initially zeroed random table supplies deterministic cold-start state, and the saved seed reproduces the writer stream during load. The focused strict-warning run passes with actual outer save, pack, checksum, RNG, decrypt, and field restore routines. Full aggregate passes: 329 direct + 13 dedicated + 1 resource smoke (343 C programs). This validates deterministic source flow under the synthetic hardware model, not an authored game seed or real SNES timing.

## Current continuation — Probe the 36-byte checksummed tail

Seeded relative payload bytes `$411..$434` with a distinct marker before the actual outer save. The source packer leaves all 36 untouched; actual record checksum includes them, and actual SRAM write/read plus full payload comparison preserves them. Focused warnings-as-errors passes. This confirms the tested save path carries preexisting tail data through, while origin and semantics remain unresolved. Full aggregate passes: 329 direct + 13 dedicated + 1 resource smoke (343 C programs).

## Current continuation — Verify tail bytes across a second save

Extended the tail marker scenario through load, actual field restore, then a second actual outer save to the same SRAM slot. All 36 bytes stay unchanged in the working payload after the second pack; focused strict-warning test passes. This shows the tested write/read/save sequence carries prior tail bytes across saves, with synthetic records and MMIO model. It still cannot establish normal-game initialization or semantic ownership. Full aggregate passes: 329 direct + 13 dedicated + 1 resource smoke (343 C programs).

## Current continuation — Bound the map-reset bridge D-register fork

Cross-checked `$83:B53B` and `$83:B581` host bridge guards against the reconstructed installer and USA listing. The outer map-install bridge allows D through; its reset child bridge uses the C reset only at D=0 and otherwise falls back to native `$83:B581`, whose `TDC` writes D's low byte. The two branches agree on the TDC store value; neither bridge forces D to zero. This narrows the runtime contract without claiming caller D for every native path. Documentation-only source/bridge trace; no ROM/runtime test.

## Current continuation — Execute map installation with two D values

Added `field_map_install_d_register_test.c` to call actual `Lufia2FieldInstallMap` and actual map-event reset with D=`$0000` and `$12A5`. Controlled resource/remaining install children preserve CPU state. Two cases verify all map-reset regions receive D's low byte and preserve D and stack. This tests the translated C path; the host bridge's nonzero-D fallback is documented from bridge guard/listing source, not executed by this harness. Focused warnings-as-errors passes; full aggregate passes: 330 direct + 13 dedicated + 1 resource smoke (344 C programs).

## Current continuation — Include actual resource-loader path in map reset test

Composed actual `Lufia2FieldLoadMapResources` into the map-install D-register test. Synthetic decode/section children provide a minimal zero-section resource and layer dimensions; actual loader and installer carry D through to the actual reset. The two D cases still pass focused strict C11 warnings-as-errors. Full aggregate passes: 330 direct + 13 dedicated + 1 resource smoke (344 C programs). This closes the C call-chain gap while authored resource data and native bridge fallback execution remain outside the fixture.


## 2027-01-02 — Verify event-list target bank rollover

Added a case to `tools/field_event_start_list_test.c` for a matched key at base `$F000` with relative target `$2000`. The actual finder and pointer setter translate the wrapped 16-bit sum to `$91:$9000`, then explicitly clear carry and the event-start path allocates a slot. This distinguishes a successful bank-crossing target from a `$FF` sentinel miss. Focused strict C11 warnings-as-errors passes 21 checks; the complete aggregate passes 330 direct + 13 dedicated + 1 resource smoke = 344 C programs. Fixtures are synthetic; exact ROM event-list rows and authored reachability remain unverified.


## 2027-01-02 — Sweep event-list Y selector semantics

Extended the event-start fixture with 768 actual-source runs: all 256 low bytes at Y highbytes `$00/$01/$FF`, against a synthetic list containing keys 0–127. Each run selects `Y_low >> 1`, publishes the expected relative script pointer, and restores caller PB/stack. This establishes that the local lookup ignores Y's low-bit parity and high byte. The `$F000+$2000` bank-rollover case remains included. Focused warnings-as-errors passes; full aggregate passes 330 direct + 13 dedicated + 1 resource smoke = 344 C programs, and the cached Linux-GL host build succeeds. Exact ROM list bytes and authored selector use remain unknown.


## 2027-01-02 — Exercise X-selected event-list pointer routes

Added distinct synthetic event-list offset entries for X `$0000`, `$000A`, and `$8000`. The last case wraps `$9000 + $8000` and verifies the event-base pointer is read through the next bank's `$8000` window before the list/script pointers are resolved. Focused strict-warning event test passes alongside the 768 Y selector cases. Full aggregate passes 330 direct + 13 dedicated + 1 resource smoke (344 C programs), and the cached Linux-GL host build succeeds; retail pointer tables are unavailable.


## 2027-01-02 — Add a hash-gated event-list data extractor

Added `tools/rom_event_list_index.py` to follow one verified map's event-base table entry, X-indexed list pointer, Y/2 key, keyed records and relative targets. Pointer resolution models `$80:E8F4` window/bank behavior and event-byte rollover across `$FFFF`; the CLI rejects ROM hash mismatch unless an explicit diagnostic override is supplied. Six synthetic tests cover ordinary extraction, map-table pointer rollover, a target word crossing `$FFFF`, absent event base, missing sentinel limit, and both fail-closed and explicit-override CLI paths. Full Python unittest discovery passes 61 tests. No ROM file or exported `gamedata/` is present, so authored event rows remain unextracted.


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

Re-ran `tools/run_synthetic_c_harnesses.py`: 333 direct harnesses, 14 dedicated runners, and one resource-codec smoke program passed (348 total). Python unittest discovery passed all 63 tests, and `cmake --build build/audit-linux-runtime-gl --parallel 3` succeeded. A recursive `/workspace` search found no `.sfc` or `.smc`, so these remain source/synthetic/build checks without retail-ROM data or runtime parity. During a read-only submodule status check, found a local uncommitted `src/main.c` change in the pinned upstream checkout: both INI default creators now require successful `fclose` as well as `fwrite`. Preserved it verbatim in `research/preserved-local-main-config-close-check.patch`; `git apply --reverse --check` succeeds against the current nested file. No upstream source or submodule pointer was changed in this continuation.

## Current continuation — 2027-01-02

Traced the `$91 put_hidden` candidate through `EVENT_OP_COPY_OBJECT_REGION` to `Lufia2FieldCopyEventObjectRegion`. The helper calls the tile copier, conditionally refreshes attributes when the object flags intersect `$22`, and returns without an explicit `Lufia2FieldRenderLayerPair` call. Added a synthetic 2×2 source-execution case to `field_copy_object_tile_rectangle_test.c` for flags `$11`; it verifies layer-0 non-priority tile copy, destination priority preservation, adjacent-cell canary, and PB/DB/stack return at `$80:D135`. Focused strict C11 warnings-as-errors check passes. Full aggregate passes again: 333 direct + 14 dedicated + 1 resource smoke (348 programs). This is local source-path evidence only; it does not prove that the copied map state is invisible, identify authored `$91` records, or verify the absent ROM table word.

## Current continuation — 2027-01-02

Extended the existing `decomp_coverage_inventory.py` rather than adding a second manifest summarizer. With the current runtime-GL manifest and generated C files, the audit finds 31 `lle_only` CFG variants at 30 addresses; 21 addresses have verified/selected semantic bindings and all 21 binding calls occur in generated `bank*_v2.c`. The remaining nine addresses have no function metadata and are the one-instruction BRK entries already isolated in the battle-effect inventory. The report now keeps these address-level bridge facts separate from CFG disposition and retail reachability. Four focused inventory tests pass; full Python discovery passes 63 tests. The generated bridge-text check proves emitted call presence only, not runtime execution or exact-ROM reachability.

## Current continuation — 2027-01-02

Mapped the 15 direct USA-listing `JSL $81:F4D5` callsites for `Lufia2PartyDerivedStats`. One bank-$82 window has `SED` at `$82:ED17` and the later call at `$82:EE13`; `$82:F846`, called immediately before the latter, saves/restores processor status. Branches and other called services prevent a positive decimal-state proof, so the party stat report now classifies this as a caller-state hypothesis. Address mapping uses the pinned listing's `org` directives and `scripts/program_listing.py`; it is not a retail-ROM or runtime census.

## Current continuation — 2027-01-02

Corrected the caller-context analysis after checking function metadata and source guards: `$82:ED17` lies in the `$82:ECF3` save-selection region; `$82:EE13` is within `Lufia2MenuApplyAlternateSelection` (`$82:EDDF`). `SelectionSupported` explicitly rejects `cpu->decimal != 0` by handing off before the `$81:F4D5` child. The source-model call is thus gated to Decimal clear. The earlier nearby SED is not evidence of Decimal at this call; removed that hypothesis from the report. LLE fallback status and other call contexts remain unknown.

## Current continuation — 2027-01-02

Extended `research/party-equipment-modifier-rebuild.md` with a source-backed lifecycle table for party-record fields `$66..$72`, `$74..$84`, `$86..$92`, and the `$78/$7A` derived-output overrides. It distinguishes stored-member restore, bare-member restore, new-record initialization, capsule modifier clearing, and equipment rebuild. This narrows the structural data flow but intentionally leaves authored meanings/values and indirect aliases open. Existing source-execution harnesses for the new-record selector and equipment modifier arithmetic already exercise synthetic fixtures; no new tests or source edits were added in this pass. The nested pinned upstream checkout remains untouched.

## Current continuation — 2027-01-02

Audited the computed destination path in `Lufia2PartyNewRecord`: its zero-terminated bank-$96 selector/payload loop has no local upper bound, and selectors `$15..$2B` address even offsets `$66..$92` in the destination record. This overlaps equipment slots and modifier fields by arithmetic, but occurrence in authored party records remains unknown. Extended the existing `bank96_character_record_selector_test.c` with endpoint selectors 21 and 43; the focused harness passes 26 checks. The full source harness aggregate also passes 333 direct + 14 dedicated + 1 resource smoke (348 C programs). Updated the character-loader and party-modifier reports. No exact ROM data or runtime is available, so this is not evidence that the alias is used by retail records. The nested pinned upstream checkout remains untouched.

## Current continuation — 2027-01-02

Completed the source-call-edge census for `$82:F846` and `$82:994E` in the equipment/stat report. `$82:F846` has the listed fixed child-call edges across equipment rebuild, active-party refresh, menu party actions, and menu price follow-up. `$82:994E` appears in five statically fixed dispatch entries across default initialization/reset, save restore, and the two shop transaction paths. No other computed target expression was found in the scoped pinned C-source search; bridge entries are address-specific. This does not resolve native fallback, unmodeled assembly, authored data, or exact-ROM runtime reachability. Verified the listed occurrences with `rg` and `git diff --check`; this documentation-only continuation ran no tests. Nested upstream working state remains untouched.

## Current continuation — 2027-01-02

Refreshed the host persistence checks: local INI reader 70, writer 7, generic config round-trip plus 37 semantics, production console reset integration 9, production snapshot serializer 59, Lufia snapshot extension 57, and host SRAM write-failure runner all passed. Expected diagnostics came from intentional negative fixtures. These remain source-level/synthetic checks and do not test live user config/SRAM or retail ROM behavior. The nested `src/main.c` working-tree `fclose` change was not modified; the run of default-creator tests reflects that local file and its preserved patch remains archived.

## Current continuation — 2027-01-02

Updated the persistence coverage row to distinguish the eight-check `console_reset_test.c` caller fixture from the nine-check production integration fixture, which exercises the production snapshot loader/serializer through `ResetConsole`. This corrects the matrix's evidence boundary; no code or test source changed. `git diff --check` passes.

## Current continuation — 2027-01-02

Re-ran the Arek/Daos evidence scanner against the current pinned source checkout: 22 opaque files / 3,506,133 bytes scanned, zero raw ASCII term hits. Both `test_scan_arek_binary_assets.py` regression cases pass. This reproduces only the bounded source-asset lexical result; story/event references remain unresolved without the exact ROM data.
