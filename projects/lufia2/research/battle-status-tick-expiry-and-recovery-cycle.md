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

For a marked actor, the routine reads current HP at record offset `$11`, uses the SNES divider with 20, obtains quotient and remainder, and forms the ceiling of HP/20 as the random-scale limit. The call site has 16-bit accumulator width (`REP #$20`); the shared random scaler saves and restores processor status, so the caller resumes at that width. The subsequent `ASL A`, `ADC` from direct page `$54`, `LSR A`, conditional `INC A`, and `STA` therefore operate on a 16-bit value. The scratch is the word at `$54/$55`, not a byte. Its exact carry/wrap behavior depends on the incoming word, so this pass does not replace the instruction sequence with a simplified formula. The word is not initialized in `Lufia2BattleStatusTick` itself; its incoming value and full multi-target provenance are therefore not collapsed into a standalone damage formula in this report.

The computed scratch value is subtracted from current HP. A positive nonzero result is stored. If the subtraction reaches or passes zero, HP is set to zero, downed status bit `$04` is set, and the 16-bit record field at offset `$BA` is incremented with a wrap guard. For an enemy-side target, an additional child provides reward data that is added to the battle experience and gold totals. For a non-enemy target, the IP field at offset `$BC` is cleared. The path then stages a compact action/presentation record under `$7F:0000`; after scanning, nonzero queued tick records enter the popup/effect presentation calls.

## Incoming DP `$54` scratch boundary

The direct caller chain is visible in the pinned source: `BattleRunFrame` calls `$81:890A` at call site `$81:88C1`; `Lufia2BattleExecuteTurns` calls `$81:C600` only after the current three-byte turn-queue record begins with zero. Neither wrapper writes the direct-page word `$54/$55` before entering the status tick. The tick body itself reads it as part of the damage update and writes it back, but does not seed it first.

The name `DP_SCRATCH_A` is a generic alias used by several battle-script, IP, display, and message helpers elsewhere. The source does not establish one value at the end of every possible turn-action path. Therefore the exact first-tick scratch value remains a caller-state question; this report does not assign a default or claim a single deterministic initial tick amount. A whole predecessor closure would be needed to prove that value across all queued actions.


## Timed-status expiry

The expiry scan uses the same five non-enemy and six enemy slot masks and skips absent or downed actor records. It tests actor status bit `$80`; when set, it selects that actor's 30-byte status effect record, decrements the byte at record offset `$06`, and returns without clearing status while the timer remains nonzero. When the timer reaches zero, it clears actor status bit `$80` and queues the status name/message with phrase index 6.

This path only establishes the timer field and flag operation. It does not identify which authored effect uses the timer, the original timer values, or whether every action that sets bit `$80` initializes that record.

## Recovery scan

The recovery scan uses the same actor masks and excludes missing and downed records. It has three listed status masks: `$20`, `$10`, and `$08`. For each mask that passes its current accumulator test, the helper calls `$80:8299` with limit 7 and compares the scaled result with 4. On equality, it clears that status bit from the actor record and emits the corresponding status name and phrase indices 1, 3, or 5. Each qualifying branch has its own random call.

A register-flow detail limits the simple interpretation: after the first recovery roll, later `BIT` instructions operate on the accumulator returned by the random/message child sequence unless an intervening path reloads the actor status. The source comment explicitly preserves those child-returned A values. Thus this report records the literal sequence and does not summarize the three masks as three independent rolls over a freshly reloaded status byte.

## Open points

- Plain-language names and authored data for tick bit `$01`, timed bit `$80`, and recovery masks `$20/$10/$08` are not established by this source path.
- The initial and cross-target lifecycle of scratch word `$54/$55` is not fully joined to the HP tick formula here.
- The source shows the 20-point HP scale and random limit, but original random table values, distribution, tick damage examples, effect records, and battle outcomes remain unverified.
- Presentation calls follow queued tick records; this report does not run that asynchronous popup/effect chain or prove its visual result.
