# Party level thresholds and stat growth

## Source scope

This report maps party-level threshold calculation in `src/party/experience.c`, the level-up check in `src/party/level_up.c`, and level/stat application in `src/party/stat_growth.c`. The source snapshot is pinned in [SOURCE_BASIS.md](../SOURCE_BASIS.md). This is a static source audit; no ROM table bytes or level-up runtime trace were available in this workspace.

## Experience threshold calculation

- The member index is read from $09FA; the level field is read from record offset $0E. The computed experience threshold is written to the 24-bit work field $0A2A-$0A2C.
- The routine uses a per-member growth row beginning from table base $97:B633, with row size $70. The initial step is read from a table rooted at $97:B99E. Growth factors advance every eight levels.
- The running step and sum are stored as four-byte fixed-point values. The code comment defines the recurrence as `step += step * factor / 256`; the multiply is assembled from SNES multiply-register byte products and 32-bit carry additions.
- For each level step, the routine adds the current step to a 32-bit sum. The stored threshold is formed from the sum above its low fractional byte, then subtracts 10. The exact upstream table values are not copied or enumerated here.
- At or above encoded level value $62, the routine stores experience cap $98967F (decimal 9,999,999) in the 24-bit threshold output.

This records the executable arithmetic and table shape without inventing a simplified formula that would discard byte order, fixed-point carry, or rounding.

## Level-up check and application

- `Lufia2PartyLevelUpCheck` at $81:F979 resolves the party member record, reads its level byte at offset $0E, computes the next threshold, and compares the stored threshold bytes at record offsets $62-$64 with the computed 24-bit value.
- It then compares the member's current 24-bit experience at record offsets $5F-$61 with that threshold. If current experience is at least the threshold and the encoded level is not $63, it increments the level byte, computes the next threshold, and writes the new threshold cache at offsets $62-$64. It returns result byte 1 for that level-up path, 0 when no level is applied, or 2 when the stored threshold check does not match.
- `Lufia2PartyApplyLevel` at $81:F7CA invokes the check. It applies the level/stat path only when the check returns 1; it then runs stat growth and the derived-stat routine at $81:F4ED. This function communicates whether a level was applied through carry.

The exact user-visible meaning of all encoded return values and cache-repair behavior needs caller tracing beyond the mapped battle result path.

## Per-level stat growth

- The growth routine resolves seven 16-bit stat fields beginning at member-record offset $51.
- The Y-indexed roll loop starts at 6 and continues through index 0 inclusive, invoking the random-scale child seven times with A=5 (each result is in 0..4). It stores each result at `$0A38+Y`, then explicitly zeroes slot 5. The effective random gains therefore remain at slots 0..4 and 6; the roll initially written at slot 5 is discarded. This follows the 16-bit Y decrement/negative exit and is also exercised by the synthetic caller test.
- Seven 16-bit cap/target values are read from WRAM $0A1C onward and seven gain bytes from $0A38 onward. The limiter reduces a gain when the resulting value would exceed its cap/target and forces zero gain when the corresponding cap/target is zero.
- The apply pass writes each stat to the cap/target plus its limited gain. This is visible in the source arithmetic; the exact semantic names and table values for all seven positions are not established in this report.
- If the limiter reaches its special BRK condition for an overshoot of five or more, the reconstructed runner returns an analyzer boundary at $81:F87E. That boundary is instrumentation behavior and is not described as an in-game event.

## Open points

- Full contents and provenance of the member growth rows, initial steps, and per-level stat cap/target table.
- Whether all encoded level/status values and threshold cache cases have been traced from every caller.
- Complete capsule level and growth behavior is separate and remains in the capsule reports.
- No table values were extracted from a mounted original ROM and no runtime level-up fixture was executed.

## Synthetic level-threshold boundary checks

Added `tools/party_experience_cap_test.c` against `Lufia2PartyExperienceForLevel`. With a synthetic 24-bit bus, it exercises every encoded level from `$62` through `$FF`; each produces the fixed 24-bit experience cap `$98967F` and returns with the tested X, DBR and stack values restored. This covers the cap branch across its entire encoded input range and does not establish that levels `$64..$FF` are reachable in normal play.

A separate level-1 fixture supplies an artificial big-endian start step `$1400` and verifies the routine's byte exchange and fixed-point conversion produce threshold 10 after the source subtraction. This validates the operation path with synthetic data, not an original member curve. The strict C11 warnings-as-errors build passed **795 checks** total. No ROM table or gameplay runtime was used.

## Synthetic stat-growth limit checks

`tools/party_stat_growth_limits_test.c` uses synthetic caps and deterministic child-return rolls to execute the exported growth routine. It checks all seven final stat words, the seven-call random child count, zero-cap gain removal, gain limiting, CPU restoration on normal return, and the threshold distinction: four above cap with a zero roll is accepted and settles at cap+4, while five above returns the reconstructed boundary at `$81:F87E`. The boundary retains the intermediate DBR `$97` and stack `$1FED`. The four-point fixture shows the gain byte stores the actual applied delta after limiting; when already at cap+4 it ends at zero. The harness passes 24 checks under strict C11 warnings-as-errors compilation. Base-stat and random children are controlled fixtures; no original table, random stream, or gameplay execution is represented. The BRK result is an analyzer boundary in the reconstruction, not a claim about an in-game popup or normal return.

## Synthetic level-up check state transitions

`tools/party_level_up_check_test.c` calls `Lufia2PartyLevelUpCheck` through the real reconstructed threshold routine. A synthetic bank-$85 table entry selects one synthetic member record; a WRAM mirror in the test bus models the low-bank aliases used by the routine. Four cases check: a stale cached threshold returns code 2 without changing the level or cache; experience one below the `$98967F` cap returns code 0; exact cap at level `$62` increments to `$63`, refreshes the cached threshold, and returns code 1; and exact cap at `$63` returns code 0 without incrementing. Each case checks the computed cap and stack/data-bank restoration. All 24 checks passed under strict C11 warnings-as-errors compilation. These fixtures verify the max-level branch and comparison order only; they do not supply original table data or prove user-facing level-up behavior.

## Battle-result caller and visible gain-byte consumer

A pinned-source caller search finds the explicit `$81:F7CA` level-application call in `src/battle/battle_results.c` at return site `$81:DB3B`. For each party member being awarded battle experience, the caller adds the reward, then repeatedly calls the one-level application routine. Carry clear exits the loop; carry set means a level was applied, after which the caller requests sound byte `$44`, displays the level-up line, and invokes `ResultShowStatGains` before trying the same member again. Thus one battle reward can traverse more than one level-up iteration in this source path.

`ResultShowStatGains` scans seven bytes at `$0A38..$0A3E` in order. It skips a zero byte; for a nonzero byte it selects one of seven text addresses and waits for acknowledgement before continuing. This directly consumes the values left by `Lufia2PartyStatGrowth` / `GrowthApplyGains`, including the explicitly zeroed slot 5. The text-address order is source-visible, but their labels and exact text data are not inferred here. The same helper has a separate capsule mode that skips index 1 and uses different return sites.

The whole-source search found no other direct C caller of `Lufia2PartyApplyLevel`; that is a search result, not proof against indirect dispatch or listing-only callers. Static evidence only: no battle ROM data, live reward/level-up sequence, or displayed text was exercised.
