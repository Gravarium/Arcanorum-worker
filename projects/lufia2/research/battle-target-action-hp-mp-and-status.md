# Battle target action: HP, MP, attributes, and status

## Early target-status reject gates

`Lufia2BattleApplyTargetAction` resolves the target actor first, then checks two opt-in action flags before entering the script, random, HP/MP, or status-resolution paths. If action flag bit `$10` is set and target status bit `$80` is present, it stores action result `3`, sets action flag bit 0, and returns at `$85:D115`. Otherwise, if action flag bit `$20` is set and target status bit `$40` is present, it stores result `2`, sets the same rejection bit, and returns there. When both conditions match, the `$10/$80` check is first and therefore wins. These are control-flow and value facts from the pinned C reconstruction.

Added `tools/battle_target_action_reject_gate_test.c`. Three synthetic cases call the actual target-application routine with a child stub limited to target resolution. They check both individual gates and their priority, result byte, action flag mutation, return PC, one child call, and CPU/stack restoration. Strict C11 warnings-as-errors compile/run passed. No authored action records, exact US ROM bytes, or retail runtime route were tested.

## Source scope

This report follows the target-application routine `Lufia2BattleApplyTargetAction` at $85:D0CD in the pinned `lib/lufia2-decomp/src/battle/battle_target_action.c`, plus its named arithmetic helpers in that file. Source revisions are in [SOURCE_BASIS.md](../SOURCE_BASIS.md). This is source-level evidence only; no ROM-backed trace or runtime battle test was available.

## Work-area fields named in the source

The routine reads and writes a staged target-action work area. Its local constants identify:
- source actor at work offset +0 and target actor at +2;
- action kind at +6, action flags at +12;
- hit chance at +16 and damage scale at +18;
- signed HP change at +20 and its variance at +22;
- signed MP change at +26 and its variance at +28;
- two status-chance fields at +110 and +114;
- a target-defense work field at +126;
- an interruption flag at +130.

The field names are the decompilation's semantic labels. Their use in this routine is directly visible; no complete producer/table catalog is implied.

## Producer: target count and per-target action copy

`tools/battle_targeted_action_mask_sweep_test.c` runs the actual `$85:CE6F` routine for all 64 six-bit target masks with multi-target scaling disabled. It verifies popcount in both count fields, low-to-high target order, three child sites per selected target (bias, apply, effect-script), the 136-byte copy for nonzero masks, and the final selected marker in the dispatch action-work area. The zero-mask path returns with no child calls and leaves the working record untouched. The fixture uses synthetic source/work pointers and bounded child stubs; it proves the mask-loop path in the C model, not authored record contents or target-effect behavior.

`Lufia2BattlePrepareTargetedAction` at $85:CE6F in `battle_followup.c` connects the staged action to $85:D0CD:

- It counts the set bits of the initial target mask over six target positions and stores the result in both the target-count and dispatch-target-count fields.
- It reads the source action through the 24-bit pointer in direct-page offsets $B5..$B7 and uses the working-action pointer at $B8..$BA. The per-target copy transfers 136 bytes, offsets 135 down through 0.
- If source action word at offset 12 has bit $0100 set and more than one target is selected, it scales source-action fields before per-target copying. For offsets 20 through 86 at six-byte steps, negative fields are multiplied by a target-count-indexed factor from $85:9E9B; nonnegative fields are divided by target count. Fields at offsets 92 through 134, stepping by two, are divided by target count. This is the exact loop structure; the archive does not assign names to those fields.
- For each selected target bit, it copies the action record, stores the current target marker at working-action offset +2, calls `Lufia2BattleCalculateActionBias` ($85:D025), writes target count to the dispatch field, and calls `Lufia2BattleApplyTargetAction` ($85:D0CD).
- `CalculateActionBias` writes the derived byte at working-action offset +4 (named DAMAGE_FACTOR by the target-action routine). Its calculation consults action flags, actor records and the target marker; the full meaning of the bias source remains open.

This provides the source-level producer/consumer link for the work area. It does not establish a human-readable meaning for every copied byte, and repeated-target scaling has not been compared against an original-ROM run.

## Action request and record-slot boundary

The source exposes two distinct record layers that should not be conflated:

- The battle script request fields `$7F:F454` and `$7F:F456` hold an action code and argument. They route through the action selector/handler path; the request fields themselves do not directly carry the 136-byte HP/MP/status work record. See [battle script action requests](battle-script-action-requests.md).
- `Lufia2BattleActionRecordPointer` at `$85:CDFA` stores its input marker at `$7E:09FB`. It sets a base index of 6 when marker bit 7 is set, shifts the marker right until the first set low bit exits through carry, adds the resulting one-hot bit position to that base, doubles the slot index, and reads a 16-bit pointer from `$85:9EEC` into X. For one-hot low-six-bit markers, this is a source-confirmed index formula; the table's pointer values are not identified by the code path.
- `Lufia2BattlePublishPartyAction` uses that returned X as an offset into `$7F:0000` and writes the staged actor, target mask, action type, and parameter at offsets 0, 2, 6, and 8. This publishes a compact action record; it does not populate all 12 bytes in that helper.
- `Lufia2BattleLoadActionRecord` clears the action-work area through `$85:CCCE`, resolves a record-slot pointer through `$85:CDFA`, then copies 12 bytes from `$7F:0000+X` through the direct-page pointer at `$B8`. Separately, `Lufia2BattlePrepareTargetedAction` takes a 24-bit source pointer from `$B5`, a work pointer from `$B8`, copies 136 bytes, and then performs its target-count adjustments.

Added `tools/battle_action_record_pointer_test.c`. Twelve synthetic markers check the one-hot slot formula and table lookup across indices 0–11 using a fixture pointer table. It validates selector arithmetic only, not the original `$85:9EEC` values or the join from a staged 12-byte command record to the 136-byte source-action pointer at DP `$B5`. Consequently, the status chance words in that 136-byte record are still not assigned to a specific original action/table entry here.


## Status chance producer boundary

The eight status chance words are read from the 136-byte source-action record through DP `$B8` after it has been copied into the per-target working record. The compact script request at `$7F:F454/$7F:F456` does not itself contain those chance values. The code/source connection that fills the 24-bit source pointer at DP `$B5` with a particular authored 136-byte record is not established by this pass.

A nearby bridge initially worth distinguishing is `$85:9510`. The pinned binding maps it to `Lufia2BattleCopyRecordName`, not to an action-record constructor. That helper reads `$0B77` (`WRAM_RECORD_BUFFER`) from X=12 down to 0, trims blank/space tail bytes, and writes the result to `WRAM_TEXT_WAIT_ACTOR`; it preserves the caller's A and X. The spell/item action handlers call it after loading the selected spell/item record to prepare a message name. Neither the helper nor these call sites assign DP `$B5..$B7`. This rules out the message-name bridge as the missing producer, while leaving any other computed/out-of-module pointer setup unresolved.

## `$B5` source-pointer ownership and caller boundary

A focused caller/assignment census narrows the gap without filling it. In the recovered battle C, `Lufia2BattlePrepareAlternateAction` at `$85:CE21` is the direct caller of `$85:CE6F`. It sets the effect-script-enabled byte from incoming A, clears the 330-byte action-result record span, initializes the action-work byte, then calls the target-preparation routine. That body does not assign DP `$B5..$B7`. The target-preparation routine therefore consumes an inherited pointer; its 136-byte reads do not show where that pointer was authored.

Keep the two record copies distinct: `$85:CDFA` selects a slot through `$85:9EEC`, and `$85:CDE5` copies 12 bytes from `$7F:0000+X` through the separate DP pointer `$B8..$BA`. The turn-copy entry `$85:CDBB` uses `$B5..$B7` as its destination pointer for 12 bytes. These helpers establish slot-selection and copy contracts, but neither proves that a particular 12-byte record is the 136-byte source consumed at `$85:CE6F`. A targeted search for direct `$B5`-named/literal DP writes in recovered battle C found no assignment; computed setup, caller state outside the searched source, and missing authored data remain possible.

The USA listing confirms the same local call ordering around `$85:CE21/$85:CE6F`; because this checkout lacks the ROM data and the recovered code does not expose a `$B5` assignment at this boundary, the pointer's actual value, target record family, and action-to-record join remain unknown. This is a bounded negative source census, not proof that no runtime or indirect producer exists.

The `$B5` name is not globally unique across battle helpers. `Lufia2BattleCheckAnyMenuEffectTarget` explicitly loads the saved action-work address into DP `$B5..$B7` and the live `$7F:F452` work address into `$B8..$BA`; this is a separate menu-effect eligibility path that reads and may scale the saved action. `Lufia2BattleLoadTurnRecord` also uses `$B5` as a 12-byte turn-record destination pointer, while `Lufia2BattleLoadActionRecord` uses `$B8` for an action-record destination. These roles explain other `$B5` references in the source but do not establish the inherited `$B5` value consumed by `$85:CE6F`. The pointer gap is specifically the source/action-record handoff into `Lufia2BattlePrepareTargetedAction`, not an absence of all `$B5` assignments in battle code.

## Result-row producer and adjustment consumer

The result side of the `$85:CE21` flow is source-mapped separately from its unresolved input pointer. The routine clears 11 rows × 30 bytes at `$7F:F60C`, then calls `$85:CE6F`. The targeted-action path calls `$85:D94F` after each target application. That helper builds a 30-byte row: word `+0` receives the target-count value; word `+2` receives the action-result value; eleven words at `+4..+24` copy work-record words from offsets `+20,+26,...,+80`; bytes `+26` and `+28` receive two additional result bytes. It selects a row destination through `$85:D9C9` and writes the row to bank `$7F` through the SNES WRAM port. The path is gated by a nonzero target mask.

When result flag bit `$02` is set, `$85:CE21` then calls `$85:CF68`. That helper clears the adjustment span in the action work area, visits all 11 fixed 30-byte rows, and calls `$85:CFAB` for each. `$85:CFAB` checks row byte `+0` for `$80`; matching rows add the eleven words at `+4..+24` into action-work offsets `+20,+26,...,+80`. `$85:CF68` then negates the work words across offsets `+12..+122`. These are exact data-flow and arithmetic facts; the semantic names and authored contents of each row field are not established here.

This explains a concrete result-record lifecycle, but it does not fill the `$B5..$B7` source pointer that `$85:CE6F` consumes before producing these rows. `$7F:F60C` is a result table, not evidence that the incoming 136-byte source-action pointer targets that table.

`tools/battle_action_result_row_test.c` calls the actual `$85:D94F` routine with synthetic source work, target mask, result bytes, and a child that selects row `$7F:F60C`. Its SNES WRAM-port model verifies exactly 30 writes, the two 16-bit header fields, all 11 copied words, the two trailing bytes, the next-byte canary, and caller stack/PB/DB restoration. The same fixture then runs actual `$85:CF68` with actual `$85:CFAB` child calls; a synthetic row whose first word is `$0080` is recognized, all 11 words are added into action work, and the final pass negates those fields. The handler is also swept over all 256 possible marker bytes: only `$80` adds the eleven words; every other byte leaves them unchanged. The focused strict-warning run passes. This tests the source-defined row layout, not authored values or a retail target sequence.

## Direct caller census for `$85:CE21`

A repository-wide source search finds four decompiled caller groups for `Lufia2BattlePrepareAlternateAction` (`$85:CE21`): `Lufia2ApplyMenuItem`, `Lufia2ApplyMenuSpell`, `Lufia2BattleAlternateAttackAction`, and `Lufia2BattleRunActorAction`. The menu paths load an item/spell record and script/message fields; the two battle paths call `$85:CD8C` to save the current action work immediately before `$85:CE21`. In these immediate C caller bodies, no explicit write to DP `$B5..$B7` precedes the call. `$85:CE21` itself stores the incoming A value as the effect-script-enabled flag and invokes `$85:CE6F`; it does not initialize `$B5..$B7` either. Therefore the source establishes that these routes consume inherited direct-page state at this boundary. It does not show whether an earlier caller, an omitted native sequence, or a record-table convention supplies the 24-bit pointer, nor which authored record it addresses.

Two concrete mutations are visible in `Lufia2BattleApplyTargetAction`: when the staged HP-change word is negative, it compares the high-side bit of source and target markers and writes either 20 (different sides) or 100 (same side) to both work offsets +110 and +114 before target scripts run. Those two offsets fall within the remove-chance sequence, but this routine does not name which status bits they represent. Other chance words are carried from the source action record unless another producer changes them; a complete producer/write census for every record variant remains open.

For actions with flag bit `$0100` and more than one selected target, `ScaleTargetFields` divides each 16-bit field from offsets +92 through +134 by target count before per-target copying. This range includes all eight alternating add/remove chance-word offsets. The synthetic multi-target fixture checks only one such word (+120: 99 becomes 49 for two targets); that fixture establishes loop behavior, not an original chance value.


## Target prechecks and scripts

1. The target actor is resolved through $85:C168.
2. If the action flags permit the corresponding checks, the routine rejects two blocked target conditions: action flag $10 with target status bit $80 gives action result 3; action flag $20 with target status bit $40 gives result 2. Rejection sets bit 0 in the action flags and returns carry set.
3. For negative HP-change input, source and target side markers are compared. The routine writes 20 to both status-chance fields when those markers differ and 100 when they match.
4. `RunTargetScripts` selects a resistance or defense path from action flag $08. It adds a target-record field at offset $35 or $2B to a second field at $43 or $39, stores the sum as target defense, then calls the appropriate equipment scripts or emits the associated message when a script pointer is present. In the non-resistance path, action kind 13 returns without that script call.

## Random samples and change scaling

- The routine samples HP variance and MP variance separately through random child $80:8299.
- It then samples another value with limit 100 and compares it with the staged hit-chance field. One branch writes 16 into damage scale. The other increments the byte at $7F:ABB7 and copies the random sample to target-defense work. This report does not name these branches “hit” or “miss” without closing their full producer/caller semantics.
- HP change is signed. The helper multiplies its absolute magnitude by damage scale, shifts the product right by four bits, then multiplies by the HP variance. For negative HP change, it applies the target-defense adjustment and damage-factor path before restoring a signed change. Positive HP change combines the scaled amount and variance.
- MP change is also treated as signed and scaled with its MP variance. The negative path uses the target-defense adjustment; the positive path adds the variance contribution.
- Attribute changes iterate over a fixed set of work-area fields. The source multiplies the relevant stat and percentage, divides by 100 through the child routine at $85:DC6F, applies rounding, and writes signed changes. The decrease path uses the actor base stat plus its current stat-change field and clamps intermediate results based on carry/sign checks.
- Status removals and additions are rolled separately. Each uses random limit 100 and compares each chance field in turn; successful rolls merge the computed mask into the actor status byte and record removed/added masks.

These are structural arithmetic facts from the emulated 65816 operations. This report does not collapse them into one simplified game formula, since doing so could hide overflow, sign, rounding, or random-call ordering.

## Applying the result

- A nonzero HP change is first recorded in the applied-HP-change field. Positive change is capped at max HP; negative change is capped at the current HP so the result cannot wrap below zero. If HP reaches zero, status bit $04 is set and the target is routed through defeat handling.
- A negative HP change from a source with enemy-side bit $80 to a target without that bit invokes the IP-gain helper. Its calculation includes an additional vector helper, a fixed-point multiplier, division by 100, and a cap before adding to the target's IP byte.
- Nonzero MP change is recorded and bounded by current/max MP before being applied.
- If the target is defeated, the routine clears HP and writes downed status. An enemy-marked target enters reward accounting and may roll an item drop. A non-enemy target follows the separate branch that clears its IP field and updates the per-record field at offset $BA.
- For a surviving target, attribute changes are written back and the routine calls $81:F4D5 to finish the status/update path.

## Limits and next steps

- The exact semantic identity of all status bits and the full meaning of the two status-chance work fields still need caller and data-table tracing.
- The random comparison branch labels and complete hit/critical/defense behavior remain unconfirmed until the producers of hit chance, damage scale, damage factor, and target-defense inputs are traced together.
- The supplied code gives reproducible fixed-width operation order, but there is no ROM trace or independent fixture here to validate it against original runtime behavior.
- Next: trace the work-area producer and the item/spell action scripts that fill these fields, then capture their tables and random-call order separately.


## HP/MP application clamp details

A focused read of `ApplyHitPointChange` and `ApplyMagicPointChange` in the same pinned source clarifies the order and what the `APPLIED_*` words mean in this routine:

- Both helpers operate with the accumulator in 16-bit mode. The actor record fields are word-sized in the source: current HP at record offset `$11`, current MP at `$13`, max HP at `$25`, and max MP at `$27`.
- A zero HP delta returns before writing `WRAM_BATTLE_APPLIED_HP_CHANGE`. For nonzero HP delta, the original signed delta is copied to `APPLIED_HP_CHANGE` before the current-HP bound is calculated.
- For a nonnegative HP delta, the routine forms current HP plus the delta and compares that 16-bit result with max HP. When the result is at or above max, it substitutes `maxHP - currentHP`; it then adds the chosen delta to current HP and stores the result. Otherwise it uses the original delta. The branch is a literal 16-bit add/compare/subtract sequence; this report does not generalize it into a wider saturating-arithmetic guarantee for malformed or out-of-domain values.
- For a negative HP delta, it adds the signed word to current HP. If the add indicates underflow, it substitutes `-currentHP`; otherwise it retains the original delta. It adds that selected change to current HP. A resulting zero sets actor status bit `$04`, records the added status bit through the helper, and hands control to defeat handling. Thus the clamp avoids subtracting below zero for ordinary in-range current HP values.
- A zero MP delta likewise returns before writing `APPLIED_MP_CHANGE`. For nonzero MP change, the original delta is first copied to `APPLIED_MP_CHANGE`. The positive path compares current MP plus delta against max MP; at/above max it replaces the working MP delta with `maxMP - currentMP`. The negative path replaces it with `-currentMP` on underflow; if current MP is already zero it stores zero as the working delta. The selected delta is then added to current MP and stored.
- The HP applied-change word is not rewritten by the shown HP clamp. The MP working delta can be rewritten at a bound, but its applied-change word was stored before that rewrite. Searches in the pinned decomp source found no other writer or consumer for these two applied-change symbols beyond their declarations and these writes; presentation meaning is therefore not assigned here.

These are source-order facts for the reconstructed C implementation of the pinned 65816 path, not a fresh ROM trace. No standalone clamp harness was added: the helpers are static and the complete parent action has random, script, status, and defeat child calls. A direct fixture would need to model those dependencies before it could validate the end-to-end application. The distinction between requested/applied-recorded deltas and the final bounded actor values remains an explicit test target for a future parent-path harness.


## Status chance mask and eight-step roll

The status path has a deterministic eight-iteration structure in the pinned `battle_target_action.c`:

- `PrepareStatusRoll` seeds direct-page byte `$54` with `1`. For status additions it starts Y at action-record offset `$78`; for removals it starts at `$7A`.
- Each iteration asks child `$80:8299` for a value using limit `100`, compares that 8-bit value against the current action-record chance byte by `SBC` with carry set, decrements Y by four, then rotates the status-mask byte left through the comparison carry.
- `$80:8299` is `Lufia2RandomScale`: with input limit 100 it scales a random table byte by 100 and returns the product's high byte, so this call's result is in `0..99`. For chance values `0..100`, `SBC` carry is set exactly when the sample is at least the chance. The add merge sets a status when the sample is below its add-chance byte; the remove merge clears it when the sample is below its remove-chance byte. This establishes threshold ordering, not exact long-run probability: the original chance bytes and distribution evidence are not present in this check.
- The add path reads offsets `$78,$74,$70,$6C,$68,$64,$60,$5C`; the remove path reads `$7A,$76,$72,$6E,$6A,$66,$62,$5E`. The alternating layout agrees with the side-specific writes at action offsets +110 and +114, which lie in the remove sequence. Their status identities are not named by this path.
- The loop condition observes the carry out of the mask rotation, not the compare carry: the initial low-bit marker rotates out after eight steps. The eight compare results have been shifted into the byte before the merge.
- For additions, the source computes the new status as `old | ~mask` and stores the bits newly added; for removals, it computes `old & mask` and stores the bits removed. Therefore a comparison carry of one contributes a one to the generated mask; the merge uses its inverse for additions and the mask directly for removals. The source does not establish semantic names for each of the eight bits or the authored chance table values.

`tools/battle_status_roll_step_test.c` covers four below/equal-threshold boundaries, eight consecutive add/remove steps, all 131,072 sample/chance byte pairs across both paths, and 51,712 compositions of actual `Lufia2RandomScale` with a status-roll step (all raw bytes × chances 0–100 × both sides). The RNG/status fixture uses the SNES multiply-register model and checks output 0–99, random index advancement, compare mask, branch boundary, and return state. All eight grouped cases pass strict C11 warnings-as-errors. The fixtures compose source helpers directly; they do not execute the full target-action child-call loop or authored chance tables, and are not an original-ROM runtime trace.


## Empty target-mask edge check

A separate synthetic fixture in `tools/battle_zero_target_mask_test.c` calls `Lufia2BattlePrepareTargetedAction` with an empty target mask while the source action flag word has bit `$0100` set. The extracted routine returns at `$85:CF67`, stores target count zero, and makes no child call. Since the scaling branch requires target count greater than one, this confirms this fixture does not reach hardware division or target application. Strict C11 compile/run passed. It is a control-flow edge test only; it does not establish an authored zero-target action or any original runtime behavior.


## Synthetic nonempty multi-target scaling check

Added `tools/battle_multi_target_scale_test.c`. It runs the extracted preparation function with target mask `$0003`, action flag word bit `$0100`, and synthetic target-count factor `$80`. The bus models the SNES multiply/divide registers; multiplication calls the extracted 16×8 helper, while target bias/application children are stubbed and forced to return without triggering extra status branches.

Eleven checks pass: both count fields become 2; signed input `-101` scales to `-50`; positive `101` divides to `50`; `-5` truncates by magnitude to `-2`; a field in the second range `9` divides to `4`; a synthetic status-chance word at source offset +120 (`99`) divides to `49` and is copied to the working record; the working-record copy receives the other scaled values; the multiply helper is called twice; the target children six times; and 32 divider operations occur. This confirms the extracted preparation/scaling order under the synthetic factor and stubs, not original factor-table values, target application math, authored action reachability, or ROM/runtime behavior. Strict C11 compile/run passed.

The empty-mask fixture was tightened to check both stored count fields (`$09F3` and `$0A05` offsets in the caller's data bank), in addition to the normal return and absence of child calls.


## Action-bias producer details

The producer `Lufia2BattleCalculateActionBias` at `$85:D025` first clears the bias byte. When the battle-script context is nonzero and action flag `$40` is clear, it calls `$85:D080` once with the source actor byte at work offset `+0` and once with the target-mask byte at `+2`. The two returned bytes are added at 8-bit width, then shifted left six times at 8-bit width and stored as the bias byte at `$09FC`. The child `$85:D080` is `Lufia2BattleReadActorBiasFlag`: non-enemy markers derive one bit from the bank-`$97` actor-index table; enemy markers scan active enemy records and combine the actor-index entry with the corresponding enemy-group flag. The table contents and gameplay meaning are unavailable here.

The producer then resolves the target marker through `$85:C168` and reads bit 0 of target record offset `+16`. If that bit is set and action flag `$80` is clear, it adds `$60` to the bias at 8-bit width; otherwise it keeps the bias. The result is stored as a word at action-work offset `+4`, which the target-action routine names `DAMAGE_FACTOR`.

Added `tools/battle_action_bias_test.c`: five synthetic cases pass for script-context off/on, action flags `$40/$80`, the target-record bit, the derived byte and final work-field store. The harness stubs the actor resolver with supplied 0/1 values; it does not test actor-index or enemy-group lookup data, the full target application, or original runtime values. Strict C11 compile/run passed.


### Actor-bias resolver details and synthetic checks

The `$85:D080` resolver has two source branches. For a marker with bit 7 clear, it reads the low byte of `$97:FE26 + marker`, shifts right once and masks with 1. For a bit-7 marker, it scans enemy pointer slots 5 down to 0; a candidate must have a nonzero record pointer, status bit `$04` clear, and a nonzero group-flag byte for the scanned slot. On finding one, it masks the marker with `$7F`, reads the corresponding `$97:FE26` entry, uses that result as an index into the six-byte enemy-group-flag array, and returns that byte XOR 1. The source has no local check that the table-derived index is below six; the authored index domain is unknown. If no candidate qualifies, it returns the direct-page register value; the wrapper guard requires DP=0.

Added `tools/battle_actor_bias_flag_test.c`: four synthetic cases pass for the non-enemy indexed bit, two mapped enemy-group flag outcomes, and the no-active-enemy fallback. The fixtures validate branch/arithmetic behavior only; original `$97:FE26` entries, group flags, and semantic meaning remain unknown. Strict C11 compile/run passed.
