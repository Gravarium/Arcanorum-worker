# Battle script opcode `$57` (`SCALE_ACTION`)

## Source-derived contract

`$57` dispatches to `$85:BEF5`. It always reads a 16-bit word through `BattleScriptWord` and stores it at `$09FC` (`WRAM_BATTLE_ACTION_BIAS`). It then checks bit 7 of `$7F:F44E`, the battler-A marker. If that bit is set, the handler skips the scaling work and consumes one trailing script byte before returning. The trailing byte is also consumed on the nonnegative marker paths, so the complete operand span is three bytes after the opcode: a word followed by a byte.

With bit 7 clear, the handler resolves the actor slot, masks the actor record's field at `+$6E` to nine bits, and compares it with the stored bias. A mismatch consumes the trailing byte and returns. On a match, the trailing byte becomes the multiplier input in `$09FA`. The helper computes the unsigned 16×8 product, shifts the 24-bit product left twice, and returns the middle word. In mathematical terms this is `floor(magnitude * multiplier / 64)`, with saturation to `$7FFF` if the shifted value overflows or the result's sign bit is set. For the signed field at `$7F:F462`, the handler temporarily takes the 16-bit magnitude and restores the sign after scaling. Fields at `$7F:F47E` and `$7F:F490` are scaled as unsigned values and then capped at 100. The report does not assign authored meanings to the bias or trailing byte.

## Synthetic validation and remaining gap

The actual VM harness exercises the bit-7-set skip, matching, and mismatch paths. Matching fixtures verify signed `-6401 × 32 / 64 = -3200` with truncation, saturation of `-32768 × 255 / 64` to `-32767`, and capping of `$F47E/$F490` at 100. The mismatch fixture verifies the record fields are left unchanged. All cases check bias storage, three operand bytes, following `$00`, and caller-state restoration. These tests use synthetic slot tables and SNES multiply-register behavior; authored data and runtime reachability of `$57` remain unknown.
