# Battle status tick, expiry, and recovery cycle

## Scope and evidence

This report follows the pinned source path from `Lufia2BattleExecuteTurns` at `$81:890A` into `Lufia2BattleStatusTick` at `$81:C600`, timed-status expiry at `$85:9099`, and recovery scanning at `$85:8F67`. Evidence is from the exact source revision in [SOURCE_BASIS.md](../SOURCE_BASIS.md). This is a source trace; no original ROM/runtime run was performed for this report.

## End-of-queue order

The turn executor walks three-byte queue records through the direct-page pointer at `$D5`. When the first byte of the next record is zero, it leaves the per-actor loop and calls these routines in this exact order:

1. `$81:C600` — `Lufia2BattleStatusTick`
2. `$85:9099` — `Lufia2BattleExpireStatuses`
3. `$85:8F67` — `Lufia2BattleRecoverStatuses`

The source establishes this after-queue sequence. It does not establish that each host frame or every battle state reaches the same boundary.

## HP tick scan

The tick wrapper scans two marker groups. It begins with side marker 0 and mask `$10`, iterating the five low one-hot slots 4 down to 0; then it sets side marker `$80` and mask `$20`, iterating six enemy slots 5 down to 0. The selector receives `side | one-hot-slot`. A missing actor record is skipped. A present record receives the tick path only if its status byte at record offset `$0F` has bit `$01` set. The source does not assign that bit a plain-language status name here.

For a marked actor, the routine reads current HP at record offset `$11`, uses the SNES divider with 20, obtains quotient and remainder, and forms the ceiling of HP/20 as the random-fraction input. The call site has 16-bit accumulator width (`REP #$20`). The child at `$85:DCEA` saves that 16-bit input to direct-page word `$54/$55` before switching to 8-bit random draws; it later restores processor status, returns a computed 16-bit A value, and leaves the saved input in `$54/$55`. Thus this tick path does not inherit the word from the previous action. The subsequent `ASL A`, `ADC` from `$54/$55`, `LSR A`, conditional `INC A`, and `STA` operate at 16-bit width. This fixed-width sequence combines the random-fraction result with the just-saved HP-derived input, then overwrites `$54/$55` with the nonzero tick amount used for HP subtraction and presentation. The next marked actor invokes `$85:DCEA` again and replaces the scratch word with that actor's own input.

The computed scratch value is subtracted from current HP. A positive nonzero result is stored. If the subtraction reaches or passes zero, HP is set to zero, downed status bit `$04` is set, and the 16-bit record field at offset `$BA` is incremented with a wrap guard. For an enemy-side target, an additional child provides reward data that is added to the battle experience and gold totals. For a non-enemy target, the IP field at offset `$BC` is cleared. The path then stages a compact action/presentation record under `$7F:0000`; after scanning, nonzero queued tick records enter the popup/effect presentation calls.

## DP `$54/$55` input and overwrite boundary

The direct caller chain is visible in the pinned source: `BattleRunFrame` calls `$81:890A` at `$81:88C1`; `Lufia2BattleExecuteTurns` calls `$81:C600` only after the current three-byte turn-queue record begins with zero. Those wrappers do not seed `$54/$55`, but the first marked actor's `$85:DCEA` child explicitly does: it stores its 16-bit input limit there before generating the random fraction. After the tick combine/store, `$54/$55` contains the computed tick amount until a later child or action reuses it. Each later marked actor again overwrites it with its own limit before the combine. The previous-turn scratch provenance is therefore irrelevant to this specific tick calculation.

`DP_SCRATCH_A` remains a generic alias used by unrelated battle-script, IP, display, and message helpers. The relevant producer here is specifically the `$85:DCEA` random-fraction routine, whose input is set by the current actor's HP-derived ceiling. This closes the earlier first-tick caller-state question for the inspected source path; it does not establish original-ROM table bytes or runtime outcomes.

The random-fraction child makes three scaled draws with bounds `$80`, `$80`, and `$04`. The first two results are 7-bit values; one bit from the third result is inserted into each byte after a one-bit left shift, yielding a 16-bit fraction `R`. The multiply routine computes the high word of `L * R`, where `L` is the saved limit, so the returned value is `F = floor(L * R / 65536)` and lies in `0..L-1`. For any 16-bit HP, the HP-derived limit is at most 3277. Therefore `ASL A` and the following `ADC L` cannot overflow on this path, and the next `LSR A` yields `F + floor(L/2)`. The zero guard makes the applied tick amount `max(1, F + floor(L/2))`.

The quotient/remainder sequence forms `L = ceil(HP/20)` by retaining the carry from `remainder - 1` across `TDC` and adding the quotient. That interpretation relies on `D=0`: boot initializes the direct-page register to zero, and this source search found no game-path TCD/direct-page write after initialization. This is a source-level invariant, not a fresh ROM/runtime observation.


## Timed-status expiry

The expiry scan uses the same five non-enemy and six enemy slot masks and skips absent or downed actor records. It tests actor status bit `$80`; when set, it selects that actor's 30-byte status effect record, decrements the byte at record offset `$06`, and returns without clearing status while the timer remains nonzero. When the timer reaches zero, it clears actor status bit `$80` and queues the status name/message with phrase index 6.

This path only establishes the timer field and flag operation. It does not identify which authored effect uses the timer, the original timer values, or whether every action that sets bit `$80` initializes that record.

## Active recovery miss path

Added `tools/battle_status_recovery_miss_test.c` for one live ally carrying status bit `$20`. The actual recovery scan selects that actor, performs the status-record and actor-slot lookups, calls the bound-7 random child once, and receives synthetic result 5. Since the source cures only on equality with 4, bit `$20` remains set; the returned accumulator value 5 also fails the later `$10/$08` `BIT` tests, so those two rolls are skipped. The scan then visits the remaining empty slots and returns normally. The test verifies 24 child calls total, the one cure-slot lookup and one random call, unchanged actor status, return PC, and caller state.

The random child result is stubbed, and no cure-success path or recovery message presentation is run. This confirms the reconstruction's branch/register flow only; it does not establish a real RNG outcome, authored status frequencies, or game behavior.

## Timed-status tick/expiry step execution

Added `tools/battle_timed_status_expiry_step_test.c` for the actual `Lufia2BattleTickStatusMessage` routine with a synthetic selected actor and effect record. The test covers timer `2→1`, which preserves actor bit `$80` and returns without presentation calls, and timer `1→0`, which clears bit `$80` and calls the status-name, expiry-phrase, and message boundaries in order. Both cases verify the timer byte, actor status, exact call sites/frames, final return PC, and caller stack/bank/width state.

The effect-record selector and actor-record lookups are bounded child stubs; the name/phrase/message services are also stubbed. The fixture therefore verifies local expiry control flow and state writes, not authored effect records, message contents, rendered presentation, or original-ROM runtime.

## Recovery scan

The recovery scan uses the same actor masks and excludes missing and downed records. It has three listed status masks: `$20`, `$10`, and `$08`. For each mask that passes its current accumulator test, the helper calls `$80:8299` with limit 7 and compares the scaled result with 4. On equality, it clears that status bit from the actor record and emits the corresponding status name and phrase indices 1, 3, or 5. Each qualifying branch has its own random call. Under the byte mapping `floor(7*r/256)`, exactly 36 of the 256 possible raw byte inputs yield result 4; this is a quantization count, not proof of the game RNG stream's long-run distribution. The exhaustive synthetic helper test asserts this count.

A register-flow detail limits the simple interpretation: after the first recovery roll, later `BIT` instructions operate on the accumulator returned by the random/message child sequence unless an intervening path reloads the actor status. The source comment explicitly preserves those child-returned A values. Thus this report records the literal sequence and does not summarize the three masks as three independent rolls over a freshly reloaded status byte.

The `$20`-present, roll-not-equal-to-4 case has a concrete consequence: `$80:8299` leaves its bound-7 result 0–6 in A, and the `continue` proceeds to the `$10` test. Both `A & $10` and `A & $08` are zero for every value 0–6, so the `$10` and `$08` recovery branches then skip without their own rolls. If `$20` was absent initially, A remains the selected actor's status byte from `BattlePrepareStatusTarget`, so the next mask tests do read that byte. If the `$20` roll succeeds, the message/name children run before the next mask test; their final A value remains the deciding state, and its exact returned value is not established here.

## Direct target-tick source execution

`tools/battle_status_tick_apply_test.c` calls the exported `Lufia2BattleApplyTargetStatusTick` path with synthetic actor memory. Four cases cover an actor without the tick marker (selection occurs but the random child is skipped), a nonlethal marked ally at 100 HP, a marked ally at 1 HP reaching zero, and a marked enemy at 1 HP reaching zero and entering the reward-addition branch. The test emulates the SNES divider ports with integer division and supplies a fixed zero result from the random-fraction child while preserving the input limit at DP `$54/$55`, matching that child's documented source contract. It now executes the actual `$85:D9C9` `Lufia2BattleEffectRecord` helper against synthetic effect-pointer entries and models the `$2180-$2183` WRAM-port writes used to clear the selected result row.

- At 100 HP, the limit is `ceil(100/20)=5`. With fixed fraction result 0, the source combine yields tick amount 2, and the actual target path stores 98 HP.
- At 1 HP, the limit is 1 and the minimum tick is 1. The source path stores HP=0, status `$04`, increments the 16-bit tick/death counter at record offset `$BA`, and clears allied IP byte `$BC`.
- The enemy lethal case stubs the reward child with synthetic gains (5 experience, 7 gold). It starts experience at `$00FFFE` and confirms the 24-bit result `$010003`, including carry into the high byte; gold `$000100` becomes `$000107`.
- The actual effect-record helper maps ally slot 0 to synthetic `$7F:F60C` and enemy slot 0 to `$7F:F6A2`. The tick path clears the selected 30-byte row through the emulated WRAM port, then writes type `$80`, mode `$04`, and the two's-complement tick amount at row offsets `+0`, `+2`, and `+4`; it increments the queued-record count at DP `$02`.

All four checks pass under strict C11 warnings-as-errors. The actor-record selector, random-fraction, and enemy-reward children are stubbed at their boundaries; the effect-record resolver itself is actual source. The SNES divider/WRAM ports are modeled rather than hardware-timed, and the popup/effect presentation is not exercised. This is source execution with synthetic data, not a retail-ROM result.

## Empty-target scan execution

Added `tools/battle_status_scan_empty_targets_test.c`, which runs the actual expiry and recovery scan routines with a resolver stub returning no actor record. Both routines visit the five ally selectors `$10,$08,$04,$02,$01` and six enemy selectors `$A0,$90,$88,$84,$82,$81`. Each of eleven targets makes the expected effect-record and actor-resolver calls (22 ordered children per scan); absent actors skip timer/recovery work, and the complete scan returns with balanced stack, bank, and CPU width state. Both strict-warning cases pass.

This test exercises scan iteration and skip behavior only. It does not cover active actor status, timed-record expiry, recovery success/failure, message children, authored timers/status records, or original-ROM runtime outcomes.

## Active recovery success and status presentation

Added `tools/battle_status_recovery_success_test.c` for the actual recovery scan with one synthetic live ally carrying bit `$20`. Its child callback supplies bound-7 result 4; source then clears `$20`, requests the status name and phrase 1, and invokes the actual `Lufia2BattleShowStatusUpdates` orchestration. The harness verifies message-state save, display, clear, and restore; status-marker synchronization and status-sprite queue calls; 47 paired sprite/frame-input calls (the 45-frame countdown plus its leading and trailing frames); one random roll; exact scan return; and restored caller stack, banks, and width flags. The full strict-warning synthetic harness suite passes at 304 direct + 13 dedicated + 1 resource smoke = 318 C programs.

The actor/effect records, RNG result, and UI service implementations are synthetic callbacks. This proves local reconstructed source control flow and call sequence; it does not confirm authored data, actual RNG distribution, rendered UI, or original-ROM runtime.

Added `tools/battle_status_recovery_multistatus_test.c` to exercise all three recovery masks in one actual-source scan. The actor begins with `$20|$10|$08`; three synthetic bound-7 results equal 4. After the first and second cure, the restore-message callback returns `$18` and `$08`, so the next source `BIT` check sees the corresponding remaining bit; the third returns zero. The test verifies intermediate actor status `$18→$08→$00`, all three cure/name/phrase/message chains, 141 paired sprite/input calls, and final caller state. This confirms the accumulator-coupled multi-cure path can reach all three branches under those specified callback values. It does not show that the game's real message service returns these A values or that an authored actor carries this combination.

## Open points

- Plain-language names and authored data for tick bit `$01`, timed bit `$80`, and recovery masks `$20/$10/$08` are not established by this source path.
- Exact ROM values, random-table outputs, random-fraction distribution, worked tick-damage values, effect records, and battle outcomes remain unverified.
- The source shows the 20-point HP scale and random limit, but original random table values, distribution, tick damage examples, effect records, and battle outcomes remain unverified.
- Presentation calls follow queued tick records; this report does not run that asynchronous popup/effect chain or prove its visual result.
