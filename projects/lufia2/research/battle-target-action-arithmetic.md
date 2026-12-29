# Battle target action: damage, recovery, and status order

**Evidence base:** main checkout `Cellenseres/Lufia2SNESRecomp` at `8c0c315d036ce38f48c18c1c766c78c7082e180b`, including pinned `Cellenseres/Lufia2Decomp` at `91041650eadc44c80801a24eca026ecf43689590`. This is a source trace of one target-action path, not a complete battle formula audit or an original-ROM comparison.

## Action record layout

`Lufia2BattleApplyTargetAction` at `$85:D0CD` reads a per-action/per-target work record. Offsets relative to `WRAM_BATTLE_ACTION_WORK` include:

| Offset | Bytes | Field used here |
|---:|---:|---|
| +0 | 2 | source actor |
| +2 | 2 | target actor |
| +4 | 2 | damage factor |
| +6 | 2 | action kind |
| +12 | 1 | action flags |
| +16 | 2 | hit chance |
| +18 | 2 | damage scale |
| +20 | 2 | signed HP change |
| +22 | 2 | HP variance |
| +26 | 2 | signed MP change |
| +28 | 2 | MP variance |
| +110, +114 | 2 each | status chance work values |
| +126 | 2 | target defense work |
| +130 | 1 | interruption flags |

These are data fields in the current code path. Their full semantic origin and all action-record producers still require a cross-system trace.

## Where these fields come from

A first producer trace narrows the open questions:

- `Lufia2BattleCalculateActionBias` at `$85:D025` writes the two-byte slot at `+4` (called `DAMAGE_FACTOR` by the target-action consumer). It calls `$85:D080` for source/target actor-derived bias flags, combines the results, shifts the aggregate left six bits and may add `$60` before storing the low byte. The field name and code path are clear; its full gameplay interpretation is not yet established.
- Battle-script opcode `$20` reads two byte operands and writes them to `$7F:F45E` and `$7F:F460`, which correspond to target-action fields `+16` and `+18`. Their values therefore come from script operands for that action path, but the ROM-resident script payload is needed to inventory concrete values and determine the comparison convention.
- Script opcodes `$21` and `$23` set `$7F:F462` (signed HP delta, `+20`) from a negated script value and set `$7F:F464` (HP variance, `+22`) to `$20`. Opcode `$21` also writes action code 5 and a related setup field at `$F45A`; opcode `$23` writes `$F45A=$20`.
- Script opcodes `$24–$27` access battler-record words/bytes through ROM offset tables at `$85:9F04` and `$85:9F0F`. The table bytes and script operands are needed to determine whether those indexed writes populate MP/status/other fields for each action.

So the target-action record is partly calculated in native code and partly configured by the battle script VM. The script/table mapping remains incomplete without the data payload.

## Target-action order

The traced order is:

1. Validate actor/action state and reject prohibited target/status combinations.
2. Run target-side scripts or resistance processing when flags request it; an interruption result can reject the action.
3. Draw scaled random values for HP variance, MP variance, and the hit test. The random helper at `$80:8299` returns a value in `0..A-1` for the caller's 8-bit scale `A`; with `A=100`, the result is 0–99.
4. Compare the hit-test result to the action record's 16-bit `HIT_CHANCE` and take one of two source branches. The branch assigns either `DAMAGE_SCALE=16` or increments the shared hit counter and seeds target-defense work. Do not read the field as a conventional “percent to hit” without resolving its stored meaning and comparison direction from all record producers.
5. Scale HP and MP changes, then scale attribute changes.
6. Roll removal/status masks, check whether the target is already defeated, apply HP change, and if still alive apply MP and attributes.
7. Defeat handling sets status to 4 and HP to zero, then updates party/reward or enemy/IP-related paths according to actor side.

## Arithmetic facts

- HP/MP changes are signed 16-bit quantities in the action work record. The code branches on the 16-bit sign flag and negates damage magnitudes in 16-bit accumulator mode.
- The shared multiply helper at `$80:834C` is implemented as a 16-bit-by-8-bit product with a 24-bit result in direct-page bytes `$51–$53`. It uses the SNES multiply registers and combines the low/high byte products.
- HP scaling multiplies the absolute change by `DAMAGE_SCALE`, then shifts the 24-bit product right four times. It subsequently multiplies by the variance byte. Damage goes through a defense-reduction path and another multiplication by `DAMAGE_FACTOR`; recovery follows a separate accumulation path. This operation sequence is visible in `ScaleHitPointChange`. The source's exact intermediate widths and carry operations matter; reducing it to a floating-point equation would lose 65816 behavior.
- MP scaling has its own sequence: it multiplies the signed change magnitude by the MP variance, applies the defense-reduction helper for damage, restores the sign, then applies the resulting change.
- HP increases clamp to max HP; HP damage floors at zero and triggers defeat status. MP changes clamp to max MP or floor at zero. These are explicit 16-bit compare/add/subtract paths, not host-language signed arithmetic.
- Status changes are rolled after scaling but before HP/MP/attribute application in this routine. Defeat exits before the later MP and attribute application.

## Facts, limits, and next verification

**Verified:** action-record offsets above; target-record script producers for selected fields; action-bias computation path; call order; scaled RNG contract; 24-bit multiplication helper; 4-bit product shift; distinct damage/recovery code paths; explicit HP/MP bounds and defeat handling.

**Not verified:** the full meaning of the computed action-bias factor; values in the battle-record offset tables; all ROM-resident battle scripts and concrete operands; how every weapon, spell, enemy action, resistance, critical, guard, and multi-hit producer populates this record; which effects modify target-defense or damage-factor fields; and exact numeric tables/behaviors across ROM versions.

**Next work:** recover/inspect the battle-script and record-offset payload, then trace producers of +26/+28 and target-defense/status modifiers; document individual physical, magic, healing, status, and multi-hit families separately. A ROM-backed fixture or controlled runtime comparison is still required to validate concrete numeric outcomes.

## Source locations

- `src/battle/battle_target_action.c`: validation, target scripts, HP/MP scaling, status and application order.
- `src/system/random.c`: shared scaled-random helper.
- `src/system/multiply_16_by_8.c`: 24-bit product implementation.
- `src/battle/battle_action_prepare.c`, `battle_action_records.c`, and `battle_action_script.c`: action preparation/record producers and script-side effects to trace next.
