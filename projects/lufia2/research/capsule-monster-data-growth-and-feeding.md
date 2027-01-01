# Capsule monster data, growth, feeding, and save path

Source inspected at root revision `8c0c315d036ce38f48c18c1c766c78c7082e180b`, including `src/party/capsule*.c`, `src/system/save_capsule_record.c`, `src/system/wram.h`, function metadata, and the capsule section of the decomp status.

## Confirmed structures and paths

- The source tracks seven capsule-monster IDs. Per-monster saved data is in WRAM: five stat bytes per monster at `$7F:F180`, one level byte each at `$7F:F1A3`, and three experience bytes each at `$7F:F1AA`. The selection helper calculates `3*n` and `5*n` offsets for experience and stat blocks.
- A selected monster/form resolves to a bank-`$97` record using the original pointer table at `$97:DCB8`. The formula combines monster ID and form; do not normalize or clamp IDs beyond the original operations.
- Loading the selected saved record clears a 10-byte working block, copies the saved level, 24-bit experience, and five stored stat bytes, then uses a separate record to calculate displayed/derived stat values.
- The decomp source separates menu selection, form state, food meter, feeding actions, food descriptions, special-food handling, form graphics/effects, ability flags, experience, stat growth, battle action/turn order, and save packing. These are separate responsibilities rather than one monolithic capsule routine.

## Experience and stats

- Capsule experience is stored in 24 bits. The source caps the total at `9,999,999`. The level-threshold routine starts with a 32-bit step of 20, accumulates thresholds, and grows the step using a byte factor table at `$8E:E4CB` and the SNES multiply register model. The level threshold path has a capped-level branch at 98; the menu/level-up code also defines a maximum level of 99. Preserve the exact separate branches before simplifying this into a single cap rule.
- Stat growth is table-driven from `$A6:F420`. It accumulates per-level/form rates for six displayed stats and divides the accumulated value by 16 before combining it with the record's base stat bytes. The base/growth field offsets are explicit in `capsule_stat_growth.c`.
- Ability availability is generated from ROM masks at `$8E:D8C3` by form; a learned-bit field is kept per capsule. Learning uses the original RNG child and surrounding caller conditions. Do not convert the named constant `LEARN_ODDS = 8` into an asserted user-facing probability without validating the exact RNG comparison and caller context.

### Capsule stat block and shared party-derived routine

`Lufia2CapsuleRebuildStatBlock` (`$82:D270`) sets the member-record pointer to the capsule work record beginning at `$7E:10DF`, then calls `$82:F6A4` and `$82:F6D4` before `$82:D283`. Those two children clear seven secondary modifier words at record offsets `$86..$92` and nine primary modifier words at `$74..$84`, respectively. `$82:D283` builds six capsule values from the resolved bank-$97 record and growth table `$A6:F420`, storing the base-plus-growth results at work-record offsets `$51,$55,$57,$59,$5B,$5D`; the first value also seeds `WRAM_CAPSULE_CURRENT_HP`. It then calls the shared `$81:F4D5` party-derived-stat routine with X still pointing at the capsule work record.

From the shared stat formula, those six populated base offsets feed derived outputs `$25,$2D,$2F,$31,$33,$35`, with the corresponding cleared modifier fields. This is a source-level code reuse and layout join. The capsule builder does not populate record offset `$53` in this six-value loop, so `$27` (the party maximum-MP output) is not explained by this path; do not infer its value or a Capsule MP mechanic. The source also computes `$29/$2B` from other totals and modifier words as part of the shared routine, but the Capsule UI meaning of those outputs is not established here. Exact growth/base bytes remain unavailable without the original ROM.

### Growth-rate grouping and integer order

`Lufia2CapsuleAccumulateStatGrowth` (`$82:D31C`) starts with the requested stat row multiplied by 8 and iterates growth counters from 1 through `level - 1`. For each counter, the table index is `stat * 8 + floor(counter / 16)`. It loads one byte from `$A6:F420 + index`, then compares the group number (not the raw counter) with the selected form: groups below the form keep the full byte; a matching group is shifted right once; a later group is shifted right twice, one bit at a time. Each scaled byte is added to a 16-bit sum. The stored growth contribution is the final 16-bit sum shifted right four bits.

For the source caller's six stat rows, forms 1–4, and the level range 1–99, the largest used index is 46 (`stat 5`, counter 98, group 6). The row stride of eight means 48 bytes are structurally addressed by the six-row layout, while element 7 of each row is not reached for levels capped at 99. The routine itself does not clamp its stat or form inputs; these caller/value limits must not be generalized to arbitrary direct entry state. Exact table byte values and their authored curve remain unavailable.

`tools/capsule_stat_growth_test.c` compares the actual routine against this byte/word reference model for all 6 stat rows × 4 forms × 99 levels (2,376 synthetic combinations; 9,504 assertions including return/width/stack checks). It covers the zero-growth level-1 case and the 15/16, 31/32, and upper-level group transitions through level 99 with deterministic synthetic rates. This validates the extracted arithmetic and source call contract, not original growth values or gameplay progression.

### Experience threshold recurrence and width boundaries

`Lufia2CapsuleBuildLevelExperience` (`$82:D1B0`) initializes the step to `$00001400` and accumulates the high 24 bits of that step once per threshold iteration. After each accumulation it calls `$82:D166`, which multiplies the 32-bit step by the selected byte factor plus one using the SNES Mode 7 multiplier, shifts the product right eight bits, and adds that growth back into the 32-bit step. The accumulated experience is then reduced by 10. For work levels 98 and above the routine bypasses the recurrence and stores `9,999,999` directly. This source branch is distinct from the separate maximum level 99 used by menu/level-up logic.

`tools/capsule_experience_threshold_test.c` drives the actual routines through a synthetic 24-bit bus and multiplier-register model. It compares 16 selected levels, including transition boundaries and the 98+ cap, under two synthetic factor bytes. It also executes `Lufia2CapsuleExperienceRange` for 20 level/factor combinations and checks the level-start field `$113E`, the current threshold `$1141`, restored level, and stack. For levels above 1, the range routine temporarily computes the previous level's threshold, copies it to `$113E`, restores the work level, and computes the current threshold; at level 1 it leaves the start threshold zero. Together these cases pass 228 assertions. The reference intentionally applies 24-bit wrapping to each experience addition before the cap comparison, matching the source's byte-wise arithmetic: under a synthetic extreme factor, level 19 reaches `9,999,989`, while the next addition wraps to `3,325,879` rather than saturating. This is demonstrated source-width behavior under fixture inputs, not evidence that the original factor table reaches that case. The factor bytes at `$8E:E4CB` are unavailable here, so original level thresholds and any reachable wrap remain unknown.

### Level-up comparison and shared WRAM field

The three bytes `$113E..$1140` have context-dependent contents. `CapsuleLoad` loads the saved 24-bit Capsule experience there, and `CapsuleSave` writes those bytes back to the selected Capsule's save record. The menu-oriented `Lufia2CapsuleExperienceRange` reuses the same bytes as the threshold at the start of the current level: it temporarily decrements the level, computes that threshold, writes it at `$113E`, restores the level, and computes the following threshold at `$1141`. `Lufia2CapsuleLoadStats` calls load before threshold generation, so `$113E` holds loaded saved experience in that path while `$1141` holds the computed threshold.

`Lufia2CapsuleLevelUp` (`$82:CD83`) compares the 24-bit value at `$113E` against `$1141` by subtracting the threshold from the saved/current experience. If the subtraction leaves carry clear (experience below threshold), it follows the save path, stores Capsule level/experience/stat bytes, and returns carry set. If carry is set (experience at least the threshold), it increments the level, recalculates experience and stats, writes six gain bytes beginning at `$0A38` (with the implementation's specified gaps), and returns carry clear. At level 99 it bypasses the comparison and takes the save path. The battle-result caller repeats `$82:CD83` while carry is clear, displaying gains each time, so one reward can apply multiple level increases before the save/return branch.

The threshold harness now checks four synthetic level-up cases: below threshold saves without incrementing; exact equality and one above both increment; level 99 saves without incrementing regardless of the comparison values. The checks also verify saved level/experience and five stat bytes on the save branch, plus return carry, level, and stack. Its complete count is 258 assertions. These fixtures verify source branch/dataflow behavior, not authored experience factors, stat tables, or retail gameplay.

### Post-battle random skill learning

The source caller is `ResultAwardCapsuleExperience` in `battle_results.c`, reached once after the Capsule experience/level-up loop completes. It skips `$82:CD1F` when `$7E:0A7F` has its negative bit set or the selected Capsule battler has `BATTLE_STATUS_DOWNED`. For an eligible Capsule it invokes `Lufia2CapsuleTryLearn` once, independent of how many level-up iterations just ran. A carry-clear result takes the skill-message path; carry set skips that message.

`Lufia2CapsuleTryLearn` first scales one generator byte by 8 and continues only for result 0. Since the scaler is `floor(8*r/256)`, exactly 32 of the 256 possible input bytes take that branch. Only then it scales a second byte by 3 to select slot 0, 1, or 2. The multiply-high buckets contain 86, 85, and 85 input byte values respectively; no rejection loop follows. Thus a failed first roll consumes one main-RNG byte, while a passing first roll consumes two.

The chosen slot is not automatically learned. `CapsuleLearn` derives the selected slot's form mask from `$8E:D8C3`, checks it against the per-Capsule learned flags at `$7E:11CA + 2*ID`, rejects a bit already set, then reads the record's post-learning skill byte at record offset `$12` and rejects zero. Only a nonzero candidate that passes the mask and learned-state checks has the corresponding mask ORed into saved flags and returns carry clear. The selected ability tables and flags are ROM-data inputs, so the exact success chance for a given Capsule/form cannot be computed here; even the first-stage 1/8 is the exact byte-bucket ratio, not a measured runtime frequency.

**Evidence class:** caller gate, RNG operands/order, slot-bucket counts, and learned-bit update are confirmed in the pinned source; authored table entries and runtime distributions are unknown. No ROM or runtime trace was used.

### Meaning boundary for the `$0A7F` caller gate

The battle setup consumer narrows this byte's role without making it a Capsule ID. `BattleFinalizeSetup` reads `$7E:0A7F`, increments it, and clears the battle Capsule pointer only when the increment wraps to zero; in this code path `$FF` is the explicit no-Capsule sentinel. `ResultAwardCapsuleExperience` later tests the same byte's sign bit and skips the Capsule reward/learning path when it is negative. The field-session setup writes value `7` when its Capsule-enable condition is set, while default-record initialization writes `$FF`; `$82:C261` also enters its Capsule-stat setup only when the value equals `7`.

Other menu code uses this same WRAM byte as a menu/scene mode or copies a menu selection value into it. The source therefore shows a context-dependent shared field: battle setup treats `$FF` as no Capsule and `7` as the Capsule-enabled case, but the general-purpose meaning is not a permanent per-Capsule identity. The actual selected Capsule ID is held separately at `$7E:11A3`. Do not rename `$0A7F` globally to “Capsule present” or “Capsule ID” without including its menu aliases and transition lifetime.

`tools/capsule_stats_context_gate_test.c` executes actual `$82:C515/$82:C261` with synthetic memory. Context 6 returns from `$82:C261` at `$82:C26A` and preserves seeded DP `$C1=$1234`; context 7 reaches Capsule stat construction, returns at `$82:C2AD`, and leaves `$C1=$10DF`. The routine also leaves DBR `$82`. The save-restore parent harness now runs these helpers in sequence and confirms the pointer/data-bank state through active stat calls and parent return under an SNES low-WRAM mirror. A level-one saved Capsule input bounds the growth loop; record/table bytes remain synthetic and zero-filled, so authored Capsule growth values and retail parity are still unknown.

**Evidence class:** writers and consumers are source-confirmed; the normal battle-state value domain beyond the explicit `$FF` and `7` paths, and its behavior through every save/menu transition, remain open.

### Successful learn result and message handoff

On carry-clear return from `$82:CD1F`, `ResultAwardCapsuleExperience` passes returned A to child `$85:95C6` before displaying the result line. That child is `Lufia2BattleLoadIndexedMessage`: it treats A as an index, requires A `< 78`, doubles it to read a word from bank `$A5` at `$DF00 + 2*A`, then copies the pointed-to zero-terminated bytes from that same bank table into the battle text buffer and sets message count to 1. The caller then sets text bank `$7E` and runs result string `$F1CD` through the battle result line/wait path.

This connects the learned skill ID to a bank-$A5 indexed message-name lookup and to a separate bank-$7E result phrase. The skill-name table bytes and `$F1CD` text payload are absent from this code-only listing, so their rendered names and phrase cannot be recovered from this pass. `CapsuleLearn` only checks the record skill byte for nonzero before returning success; it does not enforce the message loader's `<78` bound. Therefore valid original skill IDs must satisfy that bound for this caller to complete normally, but the table invariant is not proven without the ROM data.

**Evidence class:** A-to-indexed-message control flow and the `$DF00`/78-entry lookup contract are confirmed in source; exact skill IDs, names, and result text remain unknown.

## Feeding and form transitions

Food classification and display read item IDs and table-driven food values. The code has dedicated evolution-food, reversion-food, and reversion-form tables at `$8E:E49A`, `$8E:E4A8`, and `$8E:E4B6`. A special item ID `$35` has its own branch. The special-form logic checks the selected capsule, current form flag, matching table entry, then updates the selected/stored form and refreshes the menu scene. Inventory changes and menu redraws are original child calls and remain explicit.

This establishes that evolution/reversion is table-driven and item-dependent. The exact complete item/form chart still needs to be extracted and audited against ROM bytes; no chart is guessed here.

## Save encoding

`save_capsule_record.c` packs and unpacks fields inside the game's save buffer. Form fields keep low three bits in one set of bytes while their upper bits are gathered into a packed stream; word fields also share a bit stream. The order and carry flow are encoded explicitly in the pack/unpack routines. This codec is part of the original game save record, distinct from host save-state files.

## Evidence and limits

Upstream decomp status records historical routine-level original-ROM comparisons for capsule and save paths. That is scoped evidence; this continuation did not load the user's ROM or independently run those fixtures. The source establishes these structures and table addresses, but complete species/form names, all base stats, complete ability lists, all food classifications, caller-by-caller RNG conditions, and every battle interaction are not yet consolidated into a verified data catalogue.

## Next bounded work

1. Compare the bounded seven-ID table schemas and authored values against the exact US ROM; that binary is still absent from the workspace.
2. The source call-order trace from item selection through item removal, tier handling, meter application, form threshold, and save path is complete. The all-seven-ID special-food fixture and the ordinary particle-animation pipeline fixture now cover two concrete slices.
3. Continue the deterministic matrix with the ordinary `Lufia2CapsuleFeedItem` caller: current fixtures cover the `$C8` minimum gate, synthetic threshold boundaries through `$FFFF`, equal-tier acceptance, packed item-counter bit gate, meter equality at `$20`, form-advance handoff, lower-tier reduction, and actual packed-inventory decrement. Still open: record-load failure and selected-slot/item-ID mismatch routes plus the authored word-threshold list/termination invariant. Current tests use synthetic amounts/tables and do not establish reachable retail values.
4. Continue the separate battle-side Capsule audit across actor selection, active Capsule pointer setup, effect/result presentation, learned skills, and save-state handoff; authored records remain ROM-dependent.

## Feeding caller and inventory/threshold state

The item-to-Capsule path is now bounded through the shared menu and inventory children. `Lufia2CapsuleFeedItem` (`$82:C683`) first reads the selected inventory record through `$82:FBEE`, then checks `$82:CC3C` for the special-form branch. That branch enters `$82:CC58` (`Lufia2CapsuleApplySpecialFood`) before the ordinary-food path. For a successful special evolution/reversion, the routine matches the selected Capsule ID against the relevant `$8E:E49A/$E4A8/$E4B6` table conditions, changes the Capsule's form flag/state and calls `$82:FAD0` to remove one selected item. A failed special-form condition returns before that quantity removal. Exact entries and names still require ROM table bytes.

The Capsule-feed routine reads the item-record byte at `+$0D` twice at different widths: its early 8-bit `$20` gate rejects one feed branch, while the later 16-bit `$8000` test on the word starting at `+$0D` examines bit 7 of adjacent byte `+$0E`. On the ordinary-food branch, `$82:FAD0` is called with `A=1` and the selected menu slot before `$82:C647` classifies the item. That classifier returns carry clear for item ID `$35` or a match in the selected Capsule's reversion-food table, and carry set otherwise. Only the carry-set route tests record bit `$80` at `+$0E`; when clear, it increments that item's packed nibble counter by one at `$82:FC97`, while a set bit skips the increment. Both cases continue to food-tier selection. The source therefore proves that this is a counter-update gate on the ordinary-classifier branch, but not the bit's authored meaning or why this consumed item is returned to the later shop-stock counter. The separate shop-counter report documents its other consumers. Table contents are not present in the code-only listing, so this is a control-flow contract, not a food chart.

`Lufia2CapsuleDescribeFood` also resolves a form/tier amount through `$8E:E48A`. It compares the selected item ID against the entry returned from the Capsule item-address helper; on equality the byte amount is multiplied by three and message selector `11` is stored. The temporary amount is `$7E:154F`. The particle routine `$82:CBAF` consumes that buffer one unit at a time and increments the selected Capsule's byte at `WRAM_CAPSULE_FLAG_BYTES + selectedID` (`$7E:11C2 + ID`) until it equals the explicit limit `$20`. The menu-side finish path also checks for exactly `$20` and then routes through `$82:C78E` (form advance). The exact caller ordering between menu completion, particle application, and any delayed follow-up is not established by this static pass; no claim is made that the threshold transition always happens immediately when the final particle is applied.

**Confirmed:** control-flow order, table base addresses, record-buffer fields, per-Capsule WRAM destinations, byte/word widths, and the `$20` comparison are directly represented in pinned source and the matching USA code listing. **Unknown:** table values/entry meanings, the complete call order through the menu/animation loop, and original-ROM behavior for all item/form combinations. This was source/listing inspection only; no ROM runtime or new tests were used.

## Adjacent ROM table schema (values still unavailable)

Cross-reference of every feeding-related table base, the adjacent referenced bases, and the indexing instructions yields the following bounded schema without extracting bytes:

| ROM range/start | Source-side layout evidence | Bounded conclusion |
| --- | --- | --- |
| `$8E:E466` | Food tier loop reads 16-bit words and advances X by 2; next named base is form types at `$8E:E485`. | Threshold list begins here; its entry count is not proved. The 31-byte gap is not divisible by two, and the loop has no local bounds check. Do not infer the final threshold or a safe maximum from this listing. |
| `$8E:E485` | Form-type helper indexes by one-byte form-state; next named base is food values at `$8E:E48A`. | Five byte positions lie before the next named table. Valid index range/value mapping remains table-data dependent. |
| `$8E:E48A` | Amount lookup index is `(selected form - 1) * 4 + floor(food tier / 4)`; next named base is evolution-food at `$8E:E49A`. | A 16-byte region, structurally consistent with four rows of four byte amounts. This identifies shape only, not the values or valid form range. |
| `$8E:E49A` | Evolution-food lookup uses `selected ID * 2`; next table starts at `$8E:E4A8`. | Seven 16-bit per-ID positions (14 bytes), matching the seven tracked Capsule IDs. |
| `$8E:E4A8` | Reversion-food lookup also uses `selected ID * 2`; next table starts at `$8E:E4B6`. | Seven 16-bit per-ID positions (14 bytes). |
| `$8E:E4B6` | Both reversion-form reads load X from the shared `2 * selected ID` index before reading one byte; the initial-level table starts at `$8E:E4C4`. | Seven indexed bytes at offsets `0,2,4,6,8,10,12` occupy a 14-byte span. The intervening bytes are not read by these two source paths. This corrects the earlier seven-byte contiguous-offset inference. |
| `$8E:E4C4` | Initial level lookup is indexed by Capsule ID; growth factors begin at `$8E:E4CB`. | Seven byte positions (7 bytes). |

These lengths are address/index-layout deductions from named source references and adjacent bases. They are **not** a byte-level ROM extraction; padding/overlap and actual contents still need validation against the exact ROM. In particular, the threshold-list length remains unresolved because its next known base begins at an odd offset relative to its word reads.

## Form-state and initial-level consumers

A follow-up through the setup writers confirms the seven-slot use of the `$8E:E4C4` initial-level area: when a Capsule is created from menu selection, `Lufia2CapsuleOpenSelection` writes form-state `1` for the selected ID and loads that ID's initial-level byte through `ROM_CAPSULE_INITIAL_LEVELS + ID` into the saved-level array. Later, `Lufia2CapsuleSetForms` loops IDs `0..6`; for each nonzero saved form-state it uses that byte as an index into the one-byte form-type data based at `$8E:E485`, then writes the mapped type to `WRAM_CAPSULE_FORMS + ID` (`$7E:11A6+ID`). `Lufia2CapsuleRefreshSelectedForm` repeats that mapping for the selected ID.

This confirms the form-state array, mapped-form array, initial-level lookup, and selected-form value are distinct fields. The special-form path writes `WRAM_CAPSULE_SELECTED_FORM` (a menu/work value), while the per-ID mapping reads `WRAM_CAPSULE_FORM_STATES`; they must not be collapsed into one form ID without tracing the caller. The source does not validate the full form-state index before table access, so the five bytes before `$8E:E48A` are not, by themselves, proof of every reachable index or a complete form catalogue. The seven-byte initial-level shape is supported by both the selected-ID lookup and the next named table base at `$8E:E4CB`; values remain unavailable.

### Form-state writer census and raw-index boundary

The seven bytes at `$7E:11BB..$7E:11C1` have several source-confirmed writers with different effects:

| Source path | Write behavior | Evidence boundary |
| --- | --- | --- |
| `$82:E7AA` (`Lufia2CapsuleOpenSelection`) | Writes `1` at the selected Capsule ID. | New-selection path; the selected ID comes from the menu-selection scratch byte. |
| `$82:C2FD` (`Lufia2CapsuleReset`) | For each ID, maps zero to zero and any nonzero byte to `1`, then refreshes form/stat state. | This clears any higher bits for all seven entries; it is a normalization path, not a byte-for-byte reset. |
| `$82:C352` (`Lufia2CapsuleSetAll`) | Writes zero to all seven bytes before setting selected ID/form work fields and refreshing. | Does not establish which later operation makes a Capsule present. |
| `$82:CC58` (`Lufia2CapsuleApplySpecialFood`) | On a successful evolution, ORs `$08` into the selected ID's state byte; on successful reversion, ANDs the byte with `$07`. | This preserves the low three bits while setting/clearing bit `$08`; it does not write the mapped-form array directly. |

The readers `$82:C515` (`Lufia2CapsuleSetForms`) and `$82:C53A` (`Lufia2CapsuleRefreshSelectedForm`) use a nonzero state byte directly as the index into `$8E:E485`; neither masks it to three bits first. Therefore, the confirmed new-selection state `1`, after a successful evolution, becomes state `9` and the refresh reader addresses `$8E:E48E`. `$8E:E48A` is the next named table base, `ROM_CAPSULE_FOOD_VALUES`. That adjacency makes the raw index boundary concrete, but does not prove a malformed access: tables could intentionally share/overlap data, and the original bytes and complete call sequence are unavailable. The player-facing form and the intended table meaning at `$E48E` remain unknown.

A source-wide search of named `$11BB`/`WRAM_CAPSULE_FORM_STATES` references found these direct writer sites. This census does not exclude save restoration or other generic WRAM-copy paths that address the bytes without the symbol name.

**Confirmed:** writer operations, their order, and raw byte indexing are source-derived; a synthetic reader fixture below verifies the index-9 address behavior. **Unknown:** the original value at `$8E:E48E`, whether this overlap is intentional, all reachable state-byte values outside the traced paths, and visible form behavior after evolution/reversion. No ROM or runtime comparison was used.

## Synthetic feed-classification checks

The archived [capsule resume harness](../tools/capsule_resume_test.c) now adds focused checks for the `$82:C647` food classifier and `$82:C492` food-meter pointer helper. On a synthetic memory bus it checks seven selected IDs map to `$7E:11C2 + ID`, item ID `$35` takes the special-food carry branch, the configured synthetic per-ID reversion item takes the special branch, and a different synthetic item takes the ordinary-food branch. The whole harness compiles with warnings-as-errors and passes 198 checks after a fresh standalone decomp build. This does not validate any original table values or the full food-tier/particle/evolution sequence, and does not use a ROM.


## Synthetic form-state mapping check

The same harness exercises `Lufia2CapsuleRefreshSelectedForm` for seven selected IDs using synthetic form-state/table bytes. A new state-`$09` fixture confirms the routine uses that byte directly as the index, reads the synthetic byte at `$8E:E48E`, and writes the result to the selected ID's mapped-form slot while leaving the selected/menu field alone. These controlled fixtures establish the source arithmetic only; they do not establish original form-state values or table contents.

The harness also calls `Lufia2CapsuleApplyFoodUnit` with a synthetic child dispatcher. It checks that odd particle-count values apply one staged unit and even values leave the meter/amount untouched, across all seven selected IDs; that a meter at `$1F` increments to `$20`; and that a meter already at `$20` does not rise while the staged amount still decreases. The full harness passes 244 checks with strict compiler warnings. These tests cover the unit helper only, not the integrated menu, amount table, or visual animation flow.

### Special evolution/reversion source-execution fixture

`tools/capsule_special_food_transition_test.c` now calls the actual `$82:CC58` special-food routine with the actual `$82:C482` status-address helper and a controlled child dispatcher. Twenty-one fixtures cover all seven stored Capsule IDs in three cases each: an evolution-food match changes state `$01` to `$09` and selected form to `$05`; a reversion-food match changes state `$0D` to `$05` and selects the synthetic reversion form; and a mismatch leaves state/form unchanged. Matching cases reach exactly one inventory-removal child; mismatches reach none. The test checks child target/site/frame and CPU stack return. All table values and the selected item are synthetic; this validates source control flow, not the authored evolution chart or retail behavior.

This fixture exposed a source-index correction: `$82:CC58` computes `2 * selected ID` once and uses that same X value for the one-byte reversion-form lookup at `$8E:E4B6`. The source therefore addresses entries at even offsets across a 14-byte span ending before `$8E:E4C4`, rather than seven contiguous bytes. All seven even offsets now pass in the synthetic fixture. Actual bytes and the meaning of the skipped offsets remain unknown pending the exact ROM.

## Feed-item to meter and form-check sequence

The source-defined ordinary feeding continuation is now joined across `$82:C683`, `$82:CBD2`, and `$82:CB10`:

1. `Lufia2CapsuleFeedItem` loads the selected item record, tests the special-form path, and for the ordinary item route removes one selected inventory unit at `$82:FAD0` before food classification/tier handling. A matching special evolution/reversion path instead enters `$82:CC58`; its successful table/form check performs its own one-item removal, while a failed check returns without consuming the item.
2. Ordinary food is classified at `$82:C647`. The item-value threshold scan uses 16-bit comparisons and two-byte index increments. `$82:C4F4` resolves the per-ID form/tier field `WRAM_CAPSULE_FORMS` at `$7E:11A6+ID`; a newly accepted tier is stored there. The lower-tier path decrements a nonzero stored tier and derives an amount index from selected form plus the resulting tier. This tier/form field is distinct from the actual food meter at `$7E:11C2+ID`, resolved by `$82:C492`. The ROM values remain unknown.
3. Accepted food routes to `Lufia2CapsuleDescribeFood` (`$82:CBD2`). It reclassifies the current item, selects the amount/message data, draws the food message via `$82:C672`, and calls `Lufia2CapsuleAnimateFood` (`$82:CB10`). For table-selected ordinary food, the source index is `(selected form - 1) * 4 + (food-kind >> 2)`; the selected byte is staged at `$154F/$154E`. If the item matches the helper-resolved item ID, the amount is multiplied by three and message selector 11 is used. The direct special/reversion classifications use their separate amount/message branches.
4. The animator computes a particle-loop count as `min(4 * staged amount + 4, $20)`. It decrements this count once per loop; `$82:CBAF` applies a food unit on odd count values while staged amount remains nonzero. Each applied unit reduces the staged amount by one and increments the selected per-ID food meter only while that meter is below `$20`. Thus the source can drain staged amount after the meter has reached `$20` without increasing the meter further; the original visual timing is not inferred from the source arithmetic.
5. After the accepted-food animation returns, `$82:C758`/`$82:C784` refresh the menu path, `$82:C492` resolves the selected Capsule's meter byte, and the caller checks for exact equality with `$20`. Only that equality takes `$82:C78E` (advance form) followed by child `$82:D13A`; the cursor-reset child at `$82:C5A2` follows. This proves the source-level check order but does not prove frame-by-frame timing or that a user sees the form advance on the same frame as the final particle.

This closes the earlier static call-order gap between tier acceptance, food-message/particle calls, meter cap, and the form-threshold check. It does not establish table contents, all menu-state reachability, original string/effect output, or runtime equivalence. Evidence is the pinned `capsule_feed_actions.c`, `capsule_feeding.c`, and `capsule_feed_particles.c`; no new ROM/runtime fixture or test was run for this trace.

### Ordinary food animation pipeline fixture

`tools/capsule_food_animation_pipeline_test.c` composes actual `$82:CB10` (`Lufia2CapsuleAnimateFood`), `$82:CB8C` (`Lufia2CapsuleStepFoodParticles`), `$82:CBAF` (`Lufia2CapsuleApplyFoodUnit`), and `$82:C492` (meter-address resolution). Fifty-five fixtures cover staged amounts 0–10 against initial meters `$00,$08,$10,$18,$20`. They check the particle count `min(4*amount+4,$20)`, the odd-count food-unit applications, amount depletion, meter saturation, four tail particle-step calls, the four frame-wait calls inside each step, and child/CPU return state. Sprite spawn and frame-advance children are controlled stubs, and all values are synthetic. This establishes source loop counts and state changes, not original visual timing or authored food amounts.

### Ordinary `FeedItem` tier gate fixture

`tools/capsule_feed_item_tier_gate_test.c` runs the actual `$82:C683` caller through synthetic menu/item children while composing actual `$82:CC3C` menu-form validation, `$82:C482` status addressing, `$82:C647` food classification, `$82:C4F4` form/tier addressing, `$82:C492` food-meter addressing, and `$82:FAD0` packed-slot quantity subtraction. Ten cases use a synthetic 15-word nondecreasing threshold list ending in `$FFFE,$FFFF`: value 199 bypasses tier selection at the `$C8` gate; values 200 and 201 resolve tiers 1 and 2; `$FFFD/$FFFE` resolve tier 13 and `$FFFF` resolves tier 14 without 16-bit wrap. Equal tier 1 is accepted. Three additional reductions use form 2 and current tiers 5 or 4: the helper decrements before computing `(form-1)*4 + (tier>>2)`, leaves the decremented tier when the synthetic table amount is nonzero, and restores the original tier when that amount is zero. The inventory fixture stores item `$40` with quantity 2 at packed byte offset 6; the actual `$82:FAD0` child decrements that slot to quantity 1 in every case. The matrix also verifies accepted-message call count, packed-counter child gated by bit `$80` at record byte `+$0E`, and meter `$20` form-advance plus `$82:D13A` handoff. This establishes tested input boundaries against a constructed terminating list; it does not prove the original threshold list has the same contents or a terminating maximum. Item-record loading, food presentation, form-advance body, and cursor/menu redraw remain controlled children.
