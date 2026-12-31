# Poker hand evaluation source map

## Scope and evidence

This is a static trace of recovered poker hand preparation, evaluation, classification, and seat ordering. Evidence is the pinned source in `lib/lufia2-decomp/src/menu/poker_results.c`, poker control flow in `menu/poker.c`, the matching USA listing region around bank-$84 offsets `$BB2F-$BC77` and `$C3B4-$C55A`, plus WRAM aliases in `src/system/wram.h`.

The report records machine-level fields and branches. It does not claim exact card/table bytes or original runtime parity.

## Confirmed source facts

- Each hand uses five 16-bit card words in a ten-byte work area. The evaluator masks low byte values when grouping/ordering ranks and masks high byte values when testing the suit/flush condition.
- `Lufia2PokerPrepareHandRanks` copies five words into a work area, prepares a per-seat visible-card count, then sorts the words by low-byte rank. A branch can zero the final work word and decrement the visible count when a non-current seat is being displayed. The source does not label this display state as a final showdown rule.
- Repeated-rank measurement scans the sorted work words. It counts matches against the current low-byte rank, accumulates a rank-group count, records group size/row data, and stores the group's rank value. These are stored in separate per-seat arrays (`POKER_RANKS`, `POKER_ROWS`, and `POKER_VALUES`).
- If the repeated-rank field is nonzero, the evaluator follows that branch rather than attempting straight/flush measurement. Otherwise it measures sequential low-byte ranks and matching high-byte suit values. A completed straight writes class code 4; a completed flush ORs bit 3 into the class field. The straight helper includes a special wrap check for the rank value it compares against 13 and can rewrite the work value to 14. These are observed byte values, not card-face names.
- `Lufia2PokerClassifyHand` converts the stored group/class fields into a compact numeric sort weight and a secondary row field. The source uses separate weights for repeated-rank cases, straight, and flush combinations; without the game-facing labels for every internal class, the report leaves the numeric codes intact.
- `Lufia2PokerRankHands` evaluates four seat entries with a selection-style ordering: each outer pass fixes one position and scans all later entries, swapping a better rank weight or secondary stored value directly into that position. It swaps the associated seat-order word with the ranking fields. Equal rank/value pairs are not swapped when directly compared, but a later better candidate can cross an equal pair; the overall ordering is therefore not stable.
- The round controller branches to the tie presentation when its result accumulator is zero; otherwise it runs pot-award and replay handling. The evaluator report does not infer a player-facing tie message beyond that control-flow branch.

## Hand-order source harness

`tools/poker_rank_hand_order_test.c` executes the actual `Lufia2PokerRankHands` sort path with synthetic WRAM, while stubbing only its per-seat prepare/classify child calls and checking their order. Three fixtures verify descending rank/value ordering and child-call sequence (36 checks total). The first fixture starts ranks `[10,10,20,0]` with equal secondary values and ends with the two equal-rank seats reversed after rank 20 is swapped into slot 0, demonstrating that the complete pass is not stable. This confirms source behavior only; authored hand data, card distribution, and retail runtime ordering remain unverified.

## Opponent action and stake path

A bounded follow-up in `poker_decisions.c` connects the evaluator output to the betting state:

- Poker initialization stages three opponent profile indices `0,1,2` and corresponding profile values `50,40,30`. The source uses these bytes in decision arithmetic; their player-facing meaning is not established by the code names.
- `Lufia2PokerChooseOpponentAction` first orders hands and locates the opponent in that order. Its budget estimator combines the profile value, round counter, rank fields, and a call to `$80:8299` (the shared random service), then compares the result with current round stake. It writes one of three direct-page action bytes: `0`, `1`, or `2`. This is a source-level decision path, not a fully named strategy model.
- `Lufia2PokerTakeOpponentTurn` interprets those bytes: `0` clears the opponent's active seat and increments round status; `1` accepts the current stake; `2` enters a raise path. The raise loop updates the displayed and stored stake and returns through the acceptance path. The chooser clamps its proposed stake to `99` when its 8-bit candidate reaches/exceeds that limit.
- `Lufia2PokerMatchOpponentStake` is a separate response path after a stake change. It rechecks rank/budget, then either adds the current stake to the opponent's accepted amount or clears the opponent seat and increments round status. Its budget decision can also consume the shared random service.

These routines connect hand ordering to fold/call/raise state changes. They do not prove exact probabilities or AI personality descriptions: random outcomes depend on the shared global RNG and prior calls, while the source table records and complete runtime sequence are unavailable.

## Numeric hand-classification harness

`tools/poker_hand_classification_test.c` executes the actual `Lufia2PokerClassifyHand` routine against synthetic WRAM. Its 22 checks preserve the raw internal ranking outputs and display-row field; they do not assign player-facing names to the codes.

| Input state | Output rank word | Output row | Source path checked |
|---|---:|---:|---|
| Active, input rank 1; input row 2 / 3 / 4 | `$0101` / `$0103` / `$0107` | 4 | Three row-dependent rank-weight branches, plus complete marker because visible count is 5 |
| Active, input rank 2 / 3 / 4 / 8 | `$0102` / `$0106` / `$0104` / `$0105` | 4 / 4 / 3 / 3 | Four direct internal rank-code weights |
| Active, input rank 5; low rank value `$0E` / `$0D` | `$0109` / `$0108` | 5 / 4 | Value-14 adjustment and neighboring unadjusted path |
| Active, input rank 0 | `$0000` | 4 | Zero-rank bypass |
| Inactive seat with input rank 2 | `$0000` | 4 | Seat-inactive bypass |

All active fixtures set visible-card count to 5, which makes the source set bit `$0100` in the stored rank word. These cases verify selected numeric branches only. They do not cover every partial-visibility condition, complete hand measurement, sorting ties, actual card encoding, round outcome or authored table values.

### Shared RNG bounds and conditional call sites

The six literal native random-service call sites in `poker_decisions.c` are not unconditional and do not all use the same bound:

| Native call site | Input bound in A | Source condition / use |
| --- | --- | --- |
| `$84:BDF9` | Low byte produced by taking the selected rank field's low byte, exchanging accumulator bytes, then doing three 16-bit right rotates | Reached only when the matched opponent's rank-order index is nonzero and the selected rank field's high byte is nonzero; the scaled result participates in the early budget comparison. This transformed value is left as arithmetic, not assigned a gameplay probability label. |
| `$84:BE32` | Current opponent profile value at `OPPONENT_VALUES` | `EstimateOpponentBudget`, in the raised-state branch of `Lufia2PokerChooseOpponentAction`. |
| `$84:BE60` | 100 | Nested under the raised-state budget check when that comparison is negative; its result is added into the comparison value. |
| `$84:BE83` | Current opponent profile value at `OPPONENT_VALUES` | Fallback choice branch, skipped when current round stake equals 99. |
| `$84:BF88` | 100 | Inside the not-yet-matching stake branch, only when the selected opponent rank's low byte is zero. |
| `$84:BFAB` | Current opponent profile value at `OPPONENT_VALUES` | `EstimateOpponentBudget` fallback when the prior stake-match check has not already succeeded. |

The profile initializer stages values 50, 40, and 30 for the three opponent slots; which value reaches a call depends on the selected slot/profile state. Each target `$80:8299` consumes one main-table byte even when the scaled result is zero. A call to `EstimateOpponentBudget` has one such draw; the choose-action route can also combine a rank-derived draw and a later profile or bound-100 draw depending on branches. The match-stake route can perform the bound-100 check and then the profile-bound estimate. These are source-level path bounds, not replayed probabilities or full-session draw totals. The resulting opponent decision remains coupled to all earlier uses of the shared generator.

## Evidence boundaries

- Internal class/row codes are machine values. Assigning labels such as pair, full house, or straight flush to every code needs a complete data/score-table cross-check and/or verified game references.
- The card byte encoding is inferred only from the source masks and comparisons; raw card records and deck permutation data are not included here.
- The visible-card branch is mapped as a work/visibility change. Its precise interaction with every betting phase and showdown caller needs a separate caller trace.
- No exact ROM, deterministic deck fixture, or poker runtime trace was available. No complete odds or opponent-decision model is claimed.
- The numeric harness uses hand-built WRAM values and confirms source branch behavior only. It does not establish which internal rank/row combinations occur in authored games.

## Reproduction pointers

Inspect `PokerPrepareHandRanks`, `PokerCountCardMatches`, `PokerMeasureHand`, `PokerClassifyHand`, `PokerRankHands`, and `PokerResolveShowdown` in `src/menu/poker_results.c`; compare to the USA listing at the corresponding bank-$84 routines. See also `src/menu/poker.c` for the controller branch between tie and pot award.
