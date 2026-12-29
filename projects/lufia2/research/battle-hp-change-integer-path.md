# Battle HP-change integer path

## Scope

This report follows `Lufia2BattleApplyTargetAction` at `$85:D0CD` into `ScaleHitPointChange` in the pinned source. It documents the value transformation for one target-action HP delta, not the upstream creation of every action record or a complete player-facing attack formula. `HIT_POINT_CHANGE`, variance, scale, factor, and selected defense are live action-work values; script/table provenance and ROM data remain separate.

## Inputs and width contract

| Field | Action-work location | Use in this path |
|---|---:|---|
| HP delta | base + 20 (`$14`) | signed 16-bit value; sign is tested with M16 N |
| damage scale | base + 18 (`$12`) | word is saved, but its low byte is the multiplier |
| HP variance bound/result | base + 22 (`$16`) | low byte bound is randomized first; low byte result is reused |
| damage factor | base + 4 (`$04`) | low byte multiplier on the damage-only reduction stage |
| selected defense | base + 126 (`$7E`) | word used by the damage-only defense subtraction |

The parent entry contract has M8/X16, binary arithmetic, and D=0. The routine temporarily switches M/X widths. The shared `$80:834C` child computes the full unsigned 16×8 product into a 24-bit scratch value. Its child frame is preserved by the reconstructed action owner.

## Operation order

Before HP scaling, `$85:D1D0` calls `$80:8299` with the original variance byte `V`. The random-scale helper returns `v = floor(r*V/256)`, where `r` is the next game RNG byte; then `$85:D1DC` independently scales the MP variance, and `$85:D1E6` draws the hit roll. Thus HP variance consumes the first of these three random-scale calls.

Let `d` be the signed 16-bit HP delta, `s` the low byte of damage scale, `v` the randomized HP variance result, `f` the low byte damage factor, and `def` the selected 16-bit defense value. The source operation sequence is:

1. Compute `b = floor(abs(d)*s/16)` using a 24-bit product followed by four logical right shifts. If the shifted result has a nonzero high byte, the original path hands off at `$85:D243` (damage) or `$85:D2AB` (non-damage); it does not clamp the value.
2. Compute the variance product `b*v` as another 24-bit product and shift it right by four. A nonzero high byte again hands off at the corresponding original boundary.
3. The next 16-bit add uses the product's high word after that shift. This contribution is `j = floor(b*v/4096)`. Form `c = (b+j) mod 65536`.
4. For a nonnegative `d`, store `c` as the new 16-bit HP change. No defense subtraction or damage-factor reduction runs on this branch.
5. For a negative `d`, subtract `floor(def/2)` from `c`. If that 16-bit subtraction borrows, `TDA` sets the accumulator to D; the admitted D=0 context makes the result zero. Otherwise keep the subtraction result. Then compute `q = floor(max(c-floor(def/2), 0)/2)`.
6. Multiply `q*f` as a 24-bit product. The routine subtracts `floor(q*f/256)` from `q`, takes the 16-bit two's-complement negative, and stores that signed HP change.

These formulas describe the integer operations, including the low-byte variance and factor inputs. They do not assign player-facing meaning to the factor byte.

## Boundary implications

- `V=0` or `V=1` produces `v=0` for every random byte, so this variance term contributes `j=0`.
- `f=0` leaves the post-defense half amount unchanged before negation. `f=255` leaves `ceil(q/256)` as the damage magnitude, due to integer truncation in `floor(q*f/256)`.
- `b+j` is a 16-bit add with no explicit carry handling in the source; preserve its wrap before later damage arithmetic.
- Damage defense underflow is explicitly routed to zero under the entry's D=0 contract.
- The random values and the action/script-written inputs are not reproduced here. No exact ROM or live battle state was available for seed-by-seed comparison.

## Evidence and limits

Direct source locations are `lib/lufia2-decomp/src/battle/battle_target_action.c` (`ScaleHitPointChange`, `ReduceByDefense`, `$85:D0CD`) and `lib/lufia2-decomp/src/system/multiply_16_by_8.c` (`$80:834C`). The pinned verification record documents the parent action routine as a complete 730-instruction owner with shared direct/production-adapter checkpoints; this report is a source-level arithmetic reading of that owner, not a fresh original-ROM run.
