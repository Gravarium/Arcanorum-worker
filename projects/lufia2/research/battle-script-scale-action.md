# Battle script opcode `$57` (`SCALE_ACTION`)

## Source-derived contract

`$57` dispatches to `$85:BEF5`. It always reads a 16-bit word through `BattleScriptWord` and stores it at `$09FC` (`WRAM_BATTLE_ACTION_BIAS`). It then checks bit 7 of `$7F:F44E`, the battler-A marker. If that bit is set, the handler skips the scaling work and consumes one trailing script byte before returning. The trailing byte is also consumed on the nonnegative marker paths, so the complete operand span is three bytes after the opcode: a word followed by a byte.

With bit 7 clear, the handler resolves the actor slot, masks the actor record's field at `+$6E` to nine bits, and compares it with the stored bias. A mismatch consumes the trailing byte and returns. A match uses the trailing byte as the party-stat member index, scales selected signed/limited fields in the actor script record, and then returns. This report does not assign authored meanings to the bias or trailing byte, and does not claim that the scale formula or matching path is fully validated.

## Synthetic validation and remaining gap

The actual VM harness exercises the bit-7-set path with word `$0123` and trailing byte `$77`. It verifies bias storage, all three operand bytes, the following `$00`, caller-state restoration, and that the skip path exits normally. The actor-slot lookup, equality/mismatch branches, signed scaling, and field caps still need dedicated fixtures. The authored data and runtime reachability of `$57` are unknown.
