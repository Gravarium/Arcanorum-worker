# Board-game session and payout source map

## Scope and evidence

This report maps bounded board-game paths from the pinned `Lufia2Decomp` checkout. It is source analysis, not a claim of full game-rule recovery or ROM parity. See [SOURCE_BASIS.md](../SOURCE_BASIS.md) for root and submodule revisions. No commercial ROM or runtime trace was available for this pass.

Inspected:

- `src/menu/board_game.c`
- `src/menu/board_game_session.c`
- `src/menu/board_game_selection.c`
- `src/menu/board_game_results.c`

The implementation models 65816 operations with explicit accumulator/index width state and WRAM aliases. Source helper names and internal codes are treated as reconstruction labels.

## Confirmed source facts

### Initialization and round reset

Board entry helpers require program bank `$84`, 16-bit index registers, direct page zero, and decimal mode off. Child calls also check that the call returned with the expected CPU mode; invalid states hand off rather than continuing the modeled path.

`Lufia2BoardGameInitialize` stores 49 in the 16-bit direct-page counter at `$22`, then runs a `do` loop which decrements the counter at the end and exits when the 16-bit result is negative. The body therefore runs for counter values 49 through 0 inclusive: 50 iterations. Each iteration calls the random-scale service five times, with bounds 96, 5, 1, 16, and 7 respectively, for 250 main-RNG draws total if all child calls return normally. The bound-1 call still consumes one draw even though its scaled output is always zero. The loop fills particle-related buffers; their complete layout semantics are not assigned here. It then fills OAM/temporary buffers, initializes cell and draw-order word arrays, clears the cell-group array, and reads grouped records through a banked pointer starting at `$84:DA39`. The source writes an initial card-game stake value of 1 and clears the special-menu scene state.

`Lufia2BoardGameResetRound` clears 12 line-total words, clears completed-line state, sets remaining draws to 13, and sets a flag on 25 cell words. It clears a 4-by-3 tilemap region in the staging buffer. If the first or second position is negative, it seeds them from the current board position (offsets +2 and +6 respectively). It then requests text/presentation through a child service.

`Lufia2BoardGameLoadTilemaps` decodes resource IDs `$02A0` and `$029F` into `$7E:4000`; it copies 1024 words to `$7E:2000` while setting bit `$2000`, then copies a second 1024 words to `$7E:2800` while clearing that bit.

### Shuffling and draw state

`Lufia2BoardGameShuffleCells` stores 24 in the 16-bit DP `$22` counter and enters `ShuffleBoardWords`, whose `do` body decrements the counter and exits on the negative flag. It therefore performs 25 swaps, for 50 random draws at bound 25. Each pair of results is doubled to index a word array, then two cell words are exchanged.

`Lufia2BoardGameShuffleDrawOrder` first calls the cell shuffle, then stores 80 in the same 16-bit counter and performs 81 swaps on the draw-order word array using range 25 for both indices. It makes 162 random draws for those swaps, then two additional draws with bounds 30 and 60 and stores the doubled results in the two special-draw state words. Including its nested cell shuffle, this function consumes 214 draws on normal completion (50 + 162 + 2). Its line-total clear starts at `$7E:71B2`, stores zero at 13 word offsets through `$7E:71CA`, and therefore also clears the adjacent `WRAM_BOARD_GAME_COMPLETED_LINES` word; this is the observed address span, without an assumption about why the code includes that final store. The reset-round clear is a separate 12-word path: its inner helper terminates on Y=0, then the caller explicitly clears `WRAM_BOARD_GAME_COMPLETED_LINES`.

These call arguments and operations are confirmed; they do not establish the RNG algorithm’s distribution or the game-facing meaning of each special-draw value.

`tools/board_game_shuffle_draw_order_test.c` runs the actual `Lufia2BoardGameShuffleDrawOrder`, and dispatches its initial `$84:D860` child to the actual `Lufia2BoardGameShuffleCells` routine. A deterministic synthetic random child checks 25 cell-swap pairs, then 81 draw-order pairs, then the bound-30 and bound-60 special draws: 214 random-service calls total, with every call site and bound checked. The fixture verifies both shuffled arrays, special-draw outputs, clearing the 12 line-total words plus adjacent completed-line word, and caller CPU/stack state. This confirms one reproducible source sequence; it does not establish RNG distribution, authored starting arrays, whole-session call order, or retail behavior.

### Session draw loop and grouped selection

The session routine initializes display/palette state, constructs its board arrays, and enters a draw loop. At each iteration it calls board/input/presentation helpers, exits when remaining-draw state is zero, otherwise chooses between grouped and ungrouped draw paths based on a cell-group byte after decrementing it. Both paths loop through input until the helper reports completion. The grouped path records the selected group and applies a nibble-gated helper call before finalizing the draw.

The draw-animation path stores packed draw positions, updates a projected orbit, and finalizes positions through dedicated state fields. These are control-flow and memory facts only; the precise player-facing group rules are unresolved here.

### Completed-line scan

`Lufia2BoardGameCountCompletedLines` accumulates five cell words per scan, stores a line total, and repeats across line directions. A line total at least 100 increments a counter in the first scan. Other scan loops use a nonzero accumulated sum to classify line completion/near completion and update the corresponding WRAM counters. Because the implementation has multiple scans and bit masks, the exact semantic label of every counter is intentionally not inferred from this bounded read.

### Stake selection and payout

The results module includes a stake-selection path that limits available stake, splits it into displayed digits, reserves the selected amount, and supports changing the selected stake. This report does not assign control labels or fully enumerate input edge cases.

`CalculateBoardPayout` scans 12 line totals. Each total at least 101 adds 2 to an accumulator; a total at least 108 adds 2 more. It combines that accumulator with the board bonus state. It then derives a base payout by repeatedly rotating the stake left once per completed line, which is equivalent to repeated doubling at the operation level when carry is clear; it folds in the bonus count using repeated addition and performs another rotate-left before storing the intermediate payout.

`Lufia2BoardGamePayCompletedLines` presents the result and credits payout in steps, starting from a payout-step state of 10000 and reducing that step when the remaining amount is smaller. `Lufia2BoardGameCreditPayoutStep` adds the step to the low balance word, propagates carry into the next byte, and clamps to `$00967F` when the high byte is at least `$98` and the low-word comparison requires the clamp. This records the source arithmetic and cap branch; it does not validate currency parity against the ROM.

`tools/board_game_payout_step_test.c` calls the actual `Lufia2BoardGameCreditPayoutStep` with a synthetic returned child. Six strict-warning cases verify ordinary addition, low-word carry, the `$98` high-byte gate, values below/above the `$967F` low-word cap, preservation of the high balance byte during clamping, and full 24-bit carry wrap from `$FFFFFF + 1` to zero. It also checks the child target/site/frame, PB/DB, stack, and width state. The wrap is the source's byte-sized increment behavior; this is not evidence that an authored gameplay state reaches that value. No authored stake/payout data or retail parity is established.

`tools/board_game_payout_calculation_test.c` directly invokes the actual static `CalculateBoardPayout` helper. Its eight strict-warning cases verify line-total cutoffs at 101 and 108, a twelve-line aggregate, existing-bonus progression, one/two completed-line stake scaling, output scratch state, and CPU-state preservation. These prove selected arithmetic paths for synthetic records. They do not establish authored line totals, actual stake/bonus distributions, or retail behavior.

## Hypotheses and unknowns

- Board-game naming in this C layer does not by itself establish the exact on-screen name or rules.
- Raw tile, draw-order, group, and payout data tables have not been independently enumerated or checked against a ROM.
- The complete role of both special-draw values, group-selection policy, line classification, bonus progression, and all session exit/replay conditions need separate path traces.
- The complete-session RNG sequence remains unchecked; the shuffle-only call sequence has a deterministic fixture, but RNG distribution and session-level interleaving remain unverified.
- Width transitions, overflow/carry behavior, maximum-balance edge cases, child-call side effects, and animation timing are not exhaustively tested.
- No original-ROM trace, save fixture, rendered capture, or runtime payout parity test was available.

## Reproduction

Inspect the pinned submodule paths listed above from the recursive checkout described in [SOURCE_BASIS.md](../SOURCE_BASIS.md). This report contains no ROM bytes or generated game assets.
