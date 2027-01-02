# Battle MP, attribute, and resource application

## Magic-point delta scaling

`ScaleMagicPointChange` in `lib/lufia2-decomp/src/battle/battle_target_action.c` shares `$80:834C` (unsigned 16×8 to 24-bit product) and `ReduceByDefense` with the HP path, but its arithmetic differs:

1. Load the signed 16-bit MP delta `d`. If negative, use the 16-bit one's complement `~d` as the multiplicand; this path does **not** increment it. Thus the magnitude operand is `abs(d)-1` for negative values, including zero for `d=-1`.
2. The original MP variance bound is randomized before this routine using `$80:8299`, so `v=floor(r*Vmp/256)`. Multiply the 16-bit multiplicand `m` by byte `v` into a 24-bit product.
3. The code does not perform the HP path's four-bit product shift or high-byte guard. `ReduceByDefense` adds the product's high word (`floor(m*v/256)`) to `m` modulo 16 bits, then subtracts `floor(selectedDefense/2)`. A borrow routes through TDA; the admitted direct page is zero, so underflow becomes zero.
4. For a negative input delta, the resulting value is negated as a 16-bit two's-complement word. For a nonnegative input, the code stores the 16-bit sum directly; the defense and negate branches are skipped.

So the source sequence is approximately `m + floor(m*v/256)`, with 16-bit wrap; negative inputs then apply half-defense with underflow-to-zero and negate. The word “approximately” here only flags the source's explicit modulo-16-bit operation; this is not a floating-point estimate. No HP `DAMAGE_SCALE`, HP half-step, or HP `DAMAGE_FACTOR` multiplication appears in this MP scaling function.

## Attribute delta preparation

`ScaleAttributeChanges` walks seven 16-bit action fields at relative Y offsets `$30,$36,$3C,$42,$48,$4E,$54`. For each nonzero field, it tests low-byte bit 7. A set bit selects the decrease path and converts that byte to its 8-bit two's-complement magnitude; otherwise the byte is used as the increase percentage operand. `AdvanceActionAttribute` advances Y by six on every iteration, including zero fields, and the loop compares Y with `$5A`; the seven positions therefore terminate at `$5A`. `tools/battle_action_attribute_cursor_test.c` executes the actual `$85:D3ED` step for all seven positions and confirms Y/X advances, the final `$85:D3FD` boundary, and the six preceding `$85:D33D` boundaries. Strict C11 warnings-as-errors and aggregate tests pass. This checks the cursor step, not authored action values or full scaling arithmetic.

Both paths multiply a 16-bit stat-derived multiplicand by that byte using `$80:834C`, then divide the 24-bit product by 100 through the original `$85:DC6F` hardware-divider routine. The decrease path derives its multiplicand from the corresponding actor base-stat and stat-change words, with a negative stat-change branch using D as the zero source. The increase path starts from the base-stat word. The remaining adjustment uses 16-bit subtraction checks, then `LSR` followed by `ADC #0`; that pair rounds the nonnegative quotient upward when halved. The decrease path negates the resulting adjustment.

The exact field meanings are intentionally left unnamed: this pass confirms seven positions and bit/arithmetical behavior, not labels such as strength, agility, or magic power. The caller also has distinct scripted and non-scripted application destinations.

## Resource application and order

- Scaling of HP, MP, and attribute fields runs before the status-roll phases.
- The target's HP delta is applied first. `APPLIED_HP_CHANGE` records the scaled requested delta before HP-bound clamping. Healing caps at max HP; damage floors at zero. Reaching zero sets the down/dead status and enters the defeat path.
- A target that reaches zero HP exits through defeat handling before normal MP and attribute application.
- For a surviving target, `ApplyMagicPointChange` stores the scaled request in `APPLIED_MP_CHANGE`, then applies it with an upper bound at max MP and a lower bound at zero. If a bound changes the applied amount, the routine rewrites `MAGIC_POINT_CHANGE` to the actual clamped delta. `ApplyAttributeChanges` follows MP application.
- Attribute application has a script-context branch: the non-scripted path first accumulates action fields into the actor's `$74`-based temporary values, while the scripted path stages zeroes in the action fields and applies the scaled result through the actor stat-change words. These are storage destinations; their semantic labels and all script producers still require table/data joins.

## Evidence limits

The arithmetic and ordering above are direct source readings. The pinned upstream verification record covers the full parent action routine with its child contracts, but this pass did not rerun those original-ROM comparisons. Exact authored MP/attribute fields, table values, RNG sequence fixtures, and player-facing meanings remain open.
