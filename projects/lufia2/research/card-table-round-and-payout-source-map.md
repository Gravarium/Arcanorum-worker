# Card-table rounds and payout source map

## Scope and evidence

This is a bounded static map of the card-table round and payout implementation in the pinned `Lufia2Decomp` checkout. It complements [Poker hand evaluation](poker-hand-evaluation-source-map.md), which covers the separate hand evaluator and opponent decision flow.

Inspected source files:

- `src/menu/card_table_initialization.c`
- `src/menu/card_table_mode.c`
- `src/menu/card_table_round.c`
- `src/menu/card_table_symbols.c`
- `src/menu/card_table_sessions.c`
- `src/menu/card_table_line_selection.c`
- `src/menu/card_table_attributes.c`
- `src/menu/card_table_frame.c`
- `src/menu/card_table_outcome.c`
- `src/menu/card_table_regular_outcome.c`
- `src/menu/card_table_alternate_outcome.c`
- `include/menu/card_table_outcome.h`
- `include/lufia2/card_table.h`

The source implements 65816-style operations over explicit CPU state and WRAM aliases. Names in the C reconstruction are descriptive bindings; this report does not treat them as original symbol names or prove the complete original ROM behavior. Source basis and pins are recorded in [SOURCE_BASIS.md](../SOURCE_BASIS.md). No commercial ROM or runtime trace was available for this pass.

## Confirmed source facts

### Shared RNG bounds and call gating

The inspected `$80:8299` card-table call sites consume the same main RNG as field, battle and other menus. Their source-level A inputs differ:

| Source call path | A bound at call | Gate / effect |
| --- | --- | --- |
| Table-speed initialization, three `calls[reel]` entries | 21 at each of three loop iterations | Runs while initializing all three reel speeds; each result is increased by 5 and stored. |
| Random-mode selection | 5 | Only when `TABLE_OPTION` is nonzero; result is compared to mode thresholds. |
| Jackpot-mode roll | Byte read from `$84:F2F0 + 2*pendingMode` | The mode-indexed ROM odds byte is the bound; the raw table values are not in this report. A nonzero result exits the check before the separate selection-chance roll. |
| Jackpot/bonus selection-chance helper | `4 - OUTCOME_SELECTION`, using 16-bit SBC with carry set | Called after the corresponding mode roll returns zero. The exact result range depends on the selection state. |
| Bonus-mode roll | Byte read from `$84:F2FC + 2*pendingMode` | Mode-indexed ROM odds byte; values remain data-dependent. A zero result continues to the separate selection-chance helper. |
| Round transition | 6 | The returned value is increased by 4 and stored as a countdown. |
| Round symbol scan | 12 | Entered only when symbol-limit state is not 7; a nonzero result enables the later scan. |
| Special-round draw | 4 | Produces the special symbol value through a separate helper. |
| Regular-outcome setup | 6 | A is loaded with 12, then rotated right once with carry cleared before the random call; the result is increased by 4 for countdown. |
| Alternate-column slowdown | 5 per loop pass | Repeated until the produced amount/control path leaves the loop; exact repeat count is state-dependent. |
| Symbol attempt selection | Current `SYMBOL_ATTEMPTS` byte | Passed directly; the selected symbol candidate is adjusted by this result. The attempt byte's complete producer/range is not joined here. |
| Session command path | 10 | Called only after `TABLE_SELECTION` is nonzero; the doubled result feeds a later cursor/index calculation. |
| `Lufia2CardTableReadCommand` | A left by the immediate preceding helper | Five direct callers are now joined below. No caller explicitly loads one common bound at the call instruction. |

These are source operands and gates, not probabilities: the multiply-high scaler consumes one byte for each executed call. ROM odds bytes, complete selector states, and full-session draw totals still need data and caller traces.

#### Incoming A to `Lufia2CardTableReadCommand`

A source-wide search finds five direct callers: `$84:E221`, `$84:E1AC`, `$84:F660`, `$84:F6D2`, and `$84:DE71`.

- `$84:E221`, `$84:F660`, and `$84:F6D2` call `$84:F0D4` immediately before `$84:DC55`. `$84:F0D4` decrements its accent timer; if it reaches zero, the helper rebuilds accent attributes and returns with A=30 after resetting that timer. If the timer remains nonzero, it returns without replacing A. Thus the bound at `$84:DC55` is 30 on the timer-expired branch and otherwise is the inherited A value.
- `$84:E1AC` calls `$84:F0D4`, then `$84:F09C`, then `$84:DC55`. `$84:F09C` similarly returns with A=30 when its line timer expires and otherwise leaves A unchanged. The final bound is therefore 30 if that last helper takes its expiry path; otherwise it is the A passed through the preceding helper/caller state.
- `$84:DE71` calls `$84:E9B1` (`Lufia2CardTableWaitFrame`) before `$84:DC55`. After its child services, the frame helper loads A=`$10` and ANDs it with direct-page repeat flags at `$4A`. If bit `$10` is already set, it returns with A=`$10` (16). If clear, it decrements the repeat-delay word; on underflow it reloads A=`$10` and sets that flag, otherwise it retains A=0. Thus the RNG bound at `$84:DC55` is 0 or 16, based on the repeat flag/timer state. The bound-0 branch still consumes a draw from the shared generator.

The immediate callers and helper paths are source-confirmed; `$84:DC55` has timer/attribute-derived bounds of 30 or inherited A on four paths, and 0 or 16 on the frame-wait path. The line-selection loop then tests the returned random byte against command values and branches to cancel/continue/selection paths. This does not establish that the random result itself is a user input. Exact inherited A on non-expiry attribute paths still needs a wider register/dataflow trace or runtime capture.

### Shared outcome state and entry contracts

The outcome wrappers check the word-width entry condition and hand off when it is not satisfied. Helpers that call child routines also require a child-call callback. The shared aliases cover selected line count, line match types and symbol counts, line counters, symbol rows, payout amount, stake, balance words, round and variant state, and presentation state.

`Lufia2CardTableMarkPairedLines` derives a line-table index from the selection value by rotate-left then decrement. It scans two-byte match-type entries. For entries whose match type is 2, a nonzero match-symbol count increments the associated line counter. The alternate variant uses its own selection-to-index path and the same paired-line marking loop.

`tools/card_table_mark_paired_lines_test.c` executes both actual routines. The normal variant uses selection values 1, 2 and 3 to scan 1, 3 and 5 two-byte records (`2 * selection - 1`); the alternate variant reads direct scan lengths 1, 3 and 5. Both increment a line counter only when the match type is 2 and the paired symbol-count word is nonzero. The normal path also checks `$FFFF` wrapping to zero. Separate X8 fixtures for both entries verify handoff before any memory read. These eight checks use synthetic data; they do not identify authored selection values or visible line rules.

`Lufia2CardTableMarkExtraLines` starts X at 20 and Y at 3, then calls the shared rectangle painter three times while advancing X by four and decrementing Y. At the child boundary, X is 24/28/32 and Y is 3/2/1; each rectangle takes a width and origin word from the layout table, uses three rows, and stages attributes `$0C00`. `tools/card_table_extra_lines_test.c` checks these ordered operands and child frames with synthetic layout words. The source path is confirmed; authored geometry and retail rendering are not.


`Lufia2CardTableRestoreTilemap` copies 0x400 16-bit entries from the saved tilemap to the visible tilemap, preserving processor status and X/Y.

### Stake subtraction

`Lufia2CardTableTryPayStake` subtracts the stake from the low balance word and propagates a borrow through the high balance word. If the high word underflows, it clears that high word, returns A=0, and does not proceed to the payment text/service path. On the success path it subtracts the low word into the balance, configures the outcome text mode, and calls the text service; it returns A=1. The source path is therefore a multiword balance check with an explicit low-word mutation only after the borrow check succeeds. Exact account semantics, initial balance, and display strings are not inferred here.

`tools/card_table_stake_payment_test.c` calls the actual `Lufia2CardTableTryPayStake` with a synthetic returned text child. Four strict-warning cases exercise ordinary subtraction, a low-word borrow repaid from a nonzero high word, exact balance, and the underflow branch with zero high word. The insufficient-balance case confirms the low word is left intact, high word is cleared, result is zero, and no text child/mode change occurs. Successful cases confirm low/high output, result one, text-mode setup, child `$80:8878` at `$84:F787`, frame size, and CPU/stack return state. This is operation-level synthetic evidence only; it does not identify authored balances or stakes or prove the game-facing economy.


### Regular match evaluation

`Lufia2CardTableEvaluateMatches` dispatches to the regular evaluator. The evaluator first counts leading sevens for the selected rows. A found 7 sets the amount accumulator to 2; depending on the selected row position, it increments one or two line counters and may add two more to the accumulator.

It then scans selected match records in two-byte steps:

- Match type 1 with symbol count 7 adds 2 to the amount and increments that line's counter.
- Other nonzero match types branch on the symbol count. Count 1 starts the jackpot-round setup; count 2 starts the bonus-round setup; other counts add 8.
- A match can advance or clear the ordinary match-mode countdown.

The jackpot setup sets pending mode, amount 15, variant/saved variant 12, derives a countdown through the random-scale service plus 4, sets special countdown to 3 and special value to 30, sets song state, and calls tilemap/presentation helpers. The bonus setup sets pending mode, amount 15, variant/saved variant 2, countdown/round counters to 6, initializes related display state, and selects song state. These are source state values; this report does not assign player-facing meanings beyond the helper names already present in the checkout.

`tools/card_table_bonus_round_setup_test.c` drives the actual match dispatcher into the type-2/symbol-count-2 bonus branch. Its synthetic child validates the two animation calls in order (`$84:EB36` from `$84:E59A`, then `$84:EBDB` from `$84:E5A9`) and the caller-frame widths. The test checks pending mode 1, amount 15, special/random mode 1, variant and saved variant 2, countdown/round/number 6, number slot zero, digit movement/pending, DP `$0E` staging, and song `$24`. This is a bounded source-level entry path; it does not establish authored odds, displayed label meanings, all bonus rounds, or retail behavior.


`tools/card_table_regular_match_eval_test.c` executes the actual `Lufia2CardTableEvaluateMatches` for four bounded ordinary routes: a leading seven with a type-1/seven-symbol match, a leading seven without a match record, a type-2 match with symbol count 3 (amount plus 8), and a type-1 match with a non-seven count. The fixtures verify amount and line-counter writes, the variant/countdown expiration branch, and that no child service runs on these routes. They do not establish authored match rows or prove retail parity. The separate `tools/card_table_jackpot_round_setup_test.c` now executes the type-2/count-1 jackpot entry using synthetic state. It verifies the bound-6 random child, one deterministic draw of 2 producing countdown 6, three setup services, all 420 animation waits, the jackpot state writes, and CPU/stack return. The test begins after the match record has selected this branch; it does not recover the ROM odds table or the earlier jackpot-selection roll.


The regular round payout wrapper clears counters, updates the round outcome, and evaluates matches. If amount is nonzero it increments the amount once, initializes a payout-step state to 10, and animates payout units until the remaining counter reaches the amount. The display-total path has a branch at 50 that delegates to a service. A nonzero song state is restored through a service call and refreshes the saved variant/timer state.

### Alternate line selection and payout

`Lufia2CardTableChooseAlternateLines` starts with selection 0 and initializes line/accent timers. The first selection loop can cancel on input value 2; otherwise it validates the input/selection path and highlights a choice. Additional selections continue until input value 1 or selection reaches 5. The code increments selection for accepted line choices. This documents the input and state transitions, not the user-visible control labels.

The alternate payout calculation counts 7s across the selected rows, adding 2 and incrementing line counters for each occurrence. For each selected line:

- Match type 0 contributes nothing.
- Match type 1 with seven symbols adds 2 and increments the line counter.
- Other match types branch on symbol count: 1 adds 1000 and invokes a celebration sequence; 2 adds 300 and invokes a service; larger values are transformed by a repeated decrement/rotate loop beginning from 10, then added to the accumulator.

The alternate payout wrapper clears outcome counters, calculates payout, and marks paired lines. For a nonzero amount it copies stake into the payout-step state and repeats the payout presentation path once per amount unit, decrementing the amount each iteration.

The alternate-column stop routine visits three columns. Each column has a step/position/speed state; helper calls advance the column and the routine stores the terminal symbol and clears step/position state. The code alone does not establish probability distribution, symbol weights, or the complete RNG call path.

`tools/card_table_alternate_payout_test.c` executes the actual `Lufia2CardTableCalculateAlternatePayout` on four synthetic routes. It verifies a leading seven plus a type-1/seven-symbol row, type-2 counts 3 and 4 (including repeated-double arithmetic), and the type-2/count-2 fixed `$300` branch with its child `$84:A607` at `$84:F62B` (A=`$28`, JSR frame). It also checks the line-counter word wrap and CPU state. The jackpot-specific celebration path, symbol odds, and authored records remain unverified.


## Hypotheses and unknowns

- The source names and comments suggest game-facing categories, but exact on-screen game terminology and how each match code maps to displayed symbols should be checked against text/assets or a ROM trace.
- Random selection distributions, table contents, RNG consumption, and all user-input edge cases are not established by this pass.
- Board-game session, movement, rule resolution, and win/lose paths are separate and remain unaudited.
- Source-level arithmetic has been recorded at the operation level. This report does not claim exhaustive validation of every M/X width transition, overflow flag, child-service side effect, or balance boundary.
- No ROM-backed test, emulator trace, save fixture, or payout parity test was run.

## Reproduction

From the repository root, inspect the pinned submodule sources listed above. The archive's [source basis](../SOURCE_BASIS.md) records the exact root and submodule revisions. This report is documentation-only; no generated ROM assets or original ROM bytes are copied into the archive.
