# Battle turn order: priority randomization and queue

**Evidence base:** pinned `Cellenseres/Lufia2Decomp` revision `91041650eadc44c80801a24eca026ecf43689590`, used by `Cellenseres/Lufia2SNESRecomp` revision `8c0c315d036ce38f48c18c1c766c78c7082e180b`. Static source trace only; no battle runtime comparison.

## Who is queued

- Enemy queueing scans six enemy record slots. A non-null record is queued only when its status does not intersect `BATTLE_STATUS_NO_TURN_MASK`.
- The capsule record gets its own check and may be queued under the same status-mask condition.
- Party queueing scans the active battle party count and queues only records carrying the “turn selected” bit.
- Each entry is three bytes: actor ID plus a 16-bit priority. The queue storage reserves 12 entries at WRAM `$7F:1B8C`. This is the data structure capacity, not proof that all paths can simultaneously contribute 12 actors.

## Priority calculation

Enemy and capsule turns take the battler's base priority plus its priority bonus (16-bit addition), then pass through `$85:DD19` with spread factor 13.

The routine multiplies the 16-bit priority by 13 using the 16×8-to-24-bit helper. It derives a nonzero random range from the product's upper word: load upper word, increment it, compare against 2 and incorporate the carry. The resulting range is 1 when that word is zero; otherwise it is the word plus 2.

It then draws two random fractions in that range and adds them. The original priority is reduced by the range and the random sum is added. The routine checks subtraction/addition carry and selects the low or high endpoint on underflow/overflow. The source path therefore applies a bounded triangular-style perturbation, but the exact distribution inherits the random-fraction helper's finite-width behavior.

The random-fraction helper at `$85:DCEA`:
1. draws scaled bytes with limits 128, 128 and 4;
2. combines them into a 16-bit fraction;
3. multiplies the fraction by the requested range;
4. returns the high 16 bits of the product.

This sequence consumes three shared RNG calls per fraction, or six draws for each randomized battler priority. The helper is shared with other battle systems; these calls advance the same RNG state.

Party turns do not use this randomization path in the traced queue producer. Their staged priority is base priority plus priority bonus, then inserted directly.

## Queue insertion order

`BattleInsertTurnBody` walks existing entries while their priority is greater than or equal to the incoming priority. It inserts before the first lower priority, shifts later three-byte entries down, and writes actor ID plus 16-bit priority. This yields descending priority order; equal-priority existing entries stay ahead of the newly inserted one.

## Exactness and open questions

**Verified:** candidate slots and status filtering; enemy/capsule randomization versus party direct priority; 16-bit base+bonus; spread byte 13; 24-bit multiply; range derivation sequence; two random-fraction calls; six scaled RNG calls per randomized battler; queue record size/capacity; descending insertion and equal-priority stability.

**Unknown:** exact legal priority inputs/ranges, whether every battle action path reaches these queue routines, how boundary values and 16-bit wrap interact with the saturation branches in all CPU states, concrete ordering under a known seed, and whether queued priorities are modified later. Confirming numeric order needs ROM-backed/runtime fixtures.

## Source locations

- `src/battle/battle_turn_order.c`: enemy/capsule/party enqueue paths.
- `src/battle/battle_turn_priority.c`: spread and two-random-draw priority adjustment.
- `src/battle/battle_turn_queue.c`: insertion sort and tie behavior.
- `src/battle/battle_action_prepare.c`: actor priority helper paths.
- `src/battle/battle_target_action.c`: 16×8-bit action multiply helper call sites.
- `src/system/random.c`: shared scaled RNG; `src/battle/battle_script.c`: three-draw random-fraction construction.
- `src/system/wram.h`: queue base and 12-entry capacity.
