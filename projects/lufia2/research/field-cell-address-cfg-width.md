# Field cell-address CFG width boundary

## Finding

The listing-derived native manifest marks `80F734:M0X0` (`Lufia2FieldLocateCell`) LLE-only only because of `brk_at_80F789` / `structural_poison`. The byte at `$80:F789` is not an opcode in the valid 16-bit accumulator path: it is the high byte of `AND #$003E` beginning at `$80:F787`. It decodes as `BRK` only if the preceding helper call is incorrectly treated as returning with M=8.

## Source and listing evidence

- `metadata/functions.toml` records `$80:F734` `Lufia2FieldLocateCell` as verified M0X0→M0X0 and `$80:F81C` `Lufia2FieldDivisionDelay` as verified M1X0→M0X0. Both addresses have consumer bridge bindings.
- The checked-in USA listing at `$80:F758` executes `SEP #$20`; it calls `$80:F81C` at `$80:F760`, and again at `$80:F778` on the other coordinate branch. The listing-derived routine then reaches `$80:F787` `AND #$003E` in the M=16 continuation. At `$80:F789`, the encoded byte is `00`, which is also the high immediate byte of that 16-bit instruction.
- The C implementation of `Lufia2FieldDivisionDelay` accepts M1X0, loads the direct-page dividend, executes `REP #$20`, and returns at `$80:F820`; this source routine therefore establishes the M0X0 return named in its metadata.

## Temporary analyzer probe

A diagnostic copy of the generated CFG received `exit_mx_variant 80F81C M1X0 M0X0`. With the listing-derived `usa.bin`, the same effective CFG inputs, and the same 34 roots, `$80:F734` changed from LLE-only to AOT-eligible with no reasons. The analyzer added the M0X0 variant of `$80:F81C`; totals changed from 1,552 variants (1,521 AOT / 31 LLE) to 1,553 (1,523 AOT / 30 LLE). This demonstrates that the BRK classification is caused by the missing callee exit-width fact in this generated analysis.

No persistent CFG or gameplay change was made. The result is based on the assembled listing image, not a hash-matching retail US ROM, so it does not verify the original ROM bytes or runtime reachability independently.
