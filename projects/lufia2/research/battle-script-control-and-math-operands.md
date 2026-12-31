# Battle script control and math operands

## Scope and evidence

This is a source-derived operand-width map for the listed control, arithmetic, and record-setup handlers. IDs come from the opcode/table join in [battle-opcode-table-listing-and-handler-join.md](battle-opcode-table-listing-and-handler-join.md); read order and consumption are from the pinned `battle_script.c` and checked-in USA listing. Counts are bytes after the opcode. This does not claim that authored battle scripts use every form, and it has not been compared against an exact mounted ROM.

## Fixed layouts

| Opcode ID(s) | Handler | Bytes after opcode | Source-derived layout and flow |
| --- | --- | ---: | --- |
| `$03` | `JUMP` | 2 | Little-endian offset added to script base `$0A42`; cursor low word becomes the result. |
| `$04` | `JUMP_IF_F42E` | 2 | One branch/skip word is always consumed. If `$7F:F42E` is nonzero it is used as the relative jump offset; otherwise the word is consumed as fall-through data. |
| `$05` | `RANDOM_JUMP` | 3 | One byte threshold, then one word either used as a relative jump offset or consumed on the non-taken path. |
| `$06–$0B` | equality and signed comparisons | 5 | One variable selector byte, one encoded 16-bit value (literal or variable), then one word used as the branch offset or consumed on fall-through. |
| `$0C` | `SET` | 3 | One destination variable selector, then one encoded 16-bit value. |
| `$0D–$0E` | `ADD`, `SUBTRACT` | 3 | One in-place variable selector, then one encoded 16-bit right operand. The 16-bit arithmetic result is written back through the same selector. |
| `$0F` | `MULTIPLY` | 3 | One in-place variable selector, then one encoded 16-bit operand. The source routine forms a 16×16 product through the SNES 8×8 multiply registers and writes the low 16 bits back. |
| `$10` | `DIVIDE` | 3 | One in-place variable selector, then one encoded word. The selected 16-bit numerator is treated as signed; the divisor is the operand's low byte and is treated as unsigned. Quotient truncates toward zero and is written back as a 16-bit word. |
| `$11` | `RANDOM_SCALE` | 1 | One in-place variable selector. The value is multiplied by a synthesized 16-bit random fraction and the high product word is written back. The tested result is in `[0, value-1]` for nonzero values. |
| `$12` | `LONG_DIVIDE` | 2 | Two variable selectors. Source reads the first variable as divisor and the second as dividend, clears `$63`, calls the 32/16 shift-subtract helper, then stores `$64 & $00FF` back through the first selector. The helper runs 16 shift/subtract iterations. Tested source fixtures match unsigned quotient capped at `$FF`; divisor zero also yields `$FF`. Authored operand bounds and intent remain unknown. |
| `$13` | `AVERAGE_TARGET_STAT` | 2 | One result-variable selector and one stat-offset table index. The handler gathers matching target-side records and writes their unsigned 16-bit mean to the selected variable. |
| `$14` | `WRITE_TARGET_STAT` | 2 | One value-variable selector and one stat-offset table index. The selected value is written to each matching target-side record. |
| `$15` | `AVERAGE_LOCAL_STAT` | 2 | One result-variable selector and one stat-offset table index. The handler averages records from the selected local side; the side branch depends on `$0A:52`. |
| `$16–$18` | `AND`, `OR`, `XOR` | 3 | One in-place variable selector, then one encoded 16-bit operand; result is written back through that selector. |
| `$19–$1B` | `ABS`, `NEGATE`, `SIGN` | 1 | One in-place variable selector. The helper reads and writes the same variable. |
| `$1F` | `SET_F45C` | 2 | One literal little-endian word copied to `$7F:F45C`. |
| `$20` | `SET_F45E` | 2 | Two byte operands, copied in order to `$7F:F45E` and `$7F:F460`. |
| `$21` | `MOVE_SETUP` | 5 | One word, one encoded value word, then one byte. These seed movement/action fields; this note does not infer player-facing meanings for the operands. |
| `$23` | `STEP_SETUP` | 2 | One word consumed and used to initialize movement state. |
| `$24` | `RECORD_WORD_BYTE` | 4 | One selector byte, one encoded value word, and one byte. The selector indexes the word-offset table; the final byte is stored at the following record byte. |
| `$25` | `RECORD_BYTE_CLEAR` | 2 | Two bytes. The first selects a byte-offset entry; the second supplies the value used by the paired record writes. |
| `$26–$27` | `RECORD_BYTE_26`, `RECORD_BYTE_27` | 2 | One offset selector byte and one value byte. `$26` adds 2 to its selected byte offset before storing; `$27` uses the listed byte offset directly. |

For conditional comparison handlers, the final two bytes are always consumed: the taken branch interprets them as a relative target from `$0A42`, and the untaken branch discards the word and continues. Thus instruction width does not vary with the comparison result. `BattleScriptValue` always consumes a word whether it resolves as a literal or reads a variable.

The actual VM harness now covers `$04` with both `$F42E=0` and `$F42E=1`. In each case its word operand is consumed; the zero case continues to the next opcode, while the nonzero case branches relative to `$0A42`. These use synthetic script bytes and do not establish authored condition values or targets.

Actual-VM cases also cover both polarities of `$06` (`JUMP_IF_EQUAL`) and `$07` (`JUMP_IF_NOT_EQUAL`) with variable 0 against literal 5/6. Equal inputs take `$06` and fall through `$07`; unequal inputs fall through `$06` and take `$07`. All cases consume the selector, encoded value word, and branch word, then verify the taken target or next opcode cursor. These are source-execution cases with synthetic operands.

Signed cases now exercise `$08–$0B` as well. Fixtures cover positive greater/less, equal exclusions/inclusions, and comparisons across `$7FFF/$8000` plus negative values `$FFFF/$FFFE`. Since encoded value bit 15 marks a variable, negative right operands are supplied through global variable 0 and the left operand through global variable 1; this keeps the comparison words' encoding valid while exercising signed N/V behavior. All cases verify taken/fallthrough cursor and CPU state. This remains source execution on synthetic data, not authored battle scripts.

`$05` (`RANDOM_JUMP`) now has actual-VM fixtures at thresholds 0, 128, and 255. It reads one threshold byte, calls the shared random-scale helper with bound 255, and branches when the scaled byte is strictly below the threshold; otherwise it consumes the relative word and falls through. With one seeded random-table byte, the fixtures check scaled value 0 and 254, the threshold extremes, random-index increment, and taken/fallthrough cursors. The test validates deterministic seeded input to the live RNG implementation; it does not validate game seeding or authored threshold values.

Actual-VM variable math cases cover `$0C–$0E`: `$0C` stores a literal or tagged variable word into the selected global variable; `$0D` adds an encoded operand in 16-bit A; `$0E` subtracts it in 16-bit A. Fixtures verify literal and variable reads plus wrap behavior (`$FFFF+1=$0000`, `$0000-1=$FFFF`). Script cursor and caller state are checked. This does not claim signed arithmetic for `$0D/$0E`; both handlers operate on 16-bit words.

Actual-VM `$0F/$10` fixtures now execute the multiply and signed-divide handlers. `$0F` checks `5×3=15`, low-word wrap for `$FFFF×2=$FFFE`, and a high-byte operand case `$1234×$0010=$2340`; the source's four 8×8 partial products are modeled by the synthetic SNES multiply MMIO. `$10` checks `20/3=6`, `-20/3=-6`, the signed minimum `$8000/1=$8000`, and positive `20/0=$FEFF`. The pinned `snesrecomp` `runner/src/snes/snes.c` implementation confirms that writing zero to `$4206` produces quotient `$FFFF` and remainder equal to the dividend; the game's helper performs a two-stage 24/8 divide, which yields `$FEFF` in this fixture. Its source converts only the numerator to magnitude and negates the quotient afterward when needed, so nonzero division truncates toward zero. In both opcodes the encoded operand is a word, but the divisor becomes its low byte. The zero-divisor case is emulator-source and synthetic VM confirmation, not physical-console or ROM validation. All cases verify result storage, cursor advancement, and CPU-state restoration.

Actual-VM `$11` fixtures seed the three following random-table bytes and run the real random scaler and fraction builder. Source evidence shows three bounded draws (`$80,$80,$04`), each advancing the shared random index once; the first two draws and low two bits of the third form a 16-bit fraction, then the 16×16 product's high word is stored. Fixtures confirm `1000` with rolls `255,201,3` yields `785`, `$FFFF` with the same rolls yields `$C8FD`, and `1200` with all-zero rolls yields zero. The random index advances by exactly three and the operand stream consumes one selector byte before the end opcode. Game seeding, authored operand values, and ROM script reachability remain unknown.

Actual-VM `$12` fixtures execute the two-selector route with `$64/$66` scratch initialized to zero. Divisor 3 with dividend 20 writes 6; divisor 3 with dividend 255 writes 85. With dividend `$FFFF`, the handler writes `$00FF`, which differs from the low byte of ordinary unsigned `$FFFF/3` (`$55`). The source helper is annotated as 32/16 shift-subtract division, and the opcode only explicitly initializes `$63` and `$65`, while `$64/$66` are shared scratch. The large-input discrepancy is therefore recorded as an observed source result with unresolved scratch/operand semantics, not generalized into division behavior. All cases verify script cursor and CPU-state restoration. Authored `$12` data and retail reachability remain unknown.

Actual-VM `$13` shares the stat-group averaging helper used by `$4E`, but selects the target-side mask in `$7F:F450` rather than the actor-side mask in `$7F:F44E`. With target mask `$03`, synthetic records `$7E:1020/$7E:1120` holding values 10 and 11 at the stat offset selected by table index 7 produce 10, confirming integer truncation in this fixture and result write-back to global variable 0. The empty-target fixture uses mask `$00`: the VM consumes the selector and hands off at `$85:C23E` with its cursor at `$8003`; it does not write the destination global. Actual-VM fixtures for `$14` and `$15` are documented below.

Actual-VM `$14` uses source value `$1234`, target mask `$03`, and offset-table index 7. It writes `$1234` to the selected stat word in slots 0 and 1, leaves the same offset in unselected slot 2 at 12, and preserves adjacent words `$A5A5/$5A5A`. Script cursor and CPU state return normally. This confirms the write helper's target-mask filter and selected offset on synthetic records; authored table entries and retail target groups remain unknown.

Actual-VM `$15` now exercises both `$0A:52` branches. With `$0A:52=0`, mask `$01` is read from `$7F:F44E` and the selected local stat is 10; with `$0A:52=1`, mask `$02` is read from `$7F:F450` and the selected stat is 11. Both use the same synthetic `$20` stat offset and two record bases, then write the one-member mean to global variable 0. This verifies the source branch and target-mask choice for these fixtures; broader party/enemy local contexts and authored masks remain untested.

Actual-VM `$16–$18` cases verify 16-bit in-place `AND`, `OR`, and `XOR`: `$F0F0 & $0FF0 = $00F0`, `$F0F0 | $0FF0 = $FFF0`, and `$AAAA ^ $0F0F = $A5A5`. The XOR right operand is read through the tagged-variable encoding. All cases write back through the same selected variable and verify cursor/CPU restoration. These checks cover representative values only; exhaustive truth-table testing and authored script reachability are not claimed.

Actual-VM `$19–$1B` cases verify nine unary inputs. `$19` ABS preserves positive `$1234`, maps `$FFFE→$0002`, and leaves `$8000` unchanged because its 16-bit negation wraps. `$1A` NEGATE maps `1→$FFFF` and `$FFFF→1`, with `$8000` wrapping to itself. `$1B` SIGN maps zero to zero, positive `$7FFF` to 1, and negative `$8000` to `$FFFF`. Each opcode reads and writes one selected global variable, consumes the one-byte selector, and returns with expected CPU state. These fixtures establish the tested 16-bit edge behavior, not all local-variable contexts or authored operands.

Actual-VM `$1F/$20` fixtures check action-record setup writes. `$1F` consumes little-endian `$1234` and stores it at `$7F:F45C–$F45D`, preserving `$F45E/$F460`. `$20` stores bytes `$34/$C5` at `$7F:F45E/$F460`, preserving `$F45C`. Both preserve `$F45B/$F461`, consume their two operand bytes, and return with the expected cursor and CPU state. Values are synthetic; downstream action consumers and authored script reachability are not established here.

## Bit width and arithmetic notes

- Variable values and the value operand are 16-bit. The variable selector itself is one byte; bit 7 distinguishes local from global storage as documented in the [cursor report](battle-script-cursor-and-value-encoding.md).
- The compare helpers use 16-bit comparison flags. `$08–$0B` implement signed relations using N/V (and Z for less-or-equal); `$06/$07` use equality and inequality.
- `ADD` and `SUBTRACT` operate in 16-bit accumulator width. This report records source operation width and layout, not a full overflow/parity audit for each arithmetic opcode.
- `MULTIPLY` computes a 16×16 product into a wider scratch result, then stores only the low 16-bit word. `DIVIDE` uses a 24/8 hardware-divider helper with a zero high byte; the explicit sign handling applies to the 16-bit numerator, while the divisor is the operand low byte.
- `RANDOM_SCALE` builds a 16-bit fraction from two 7-bit scaled draws and two bits from a third draw. It multiplies the selected 16-bit variable by that fraction and stores the product's high word; the synthetic fixtures confirm three RNG index advances per opcode.
- `$12` (`LONG_DIVIDE`) invokes the 32/16 shift-subtract helper. The handler places the first variable in divisor scratch `$5E`, the second in `$65/$66`, clears `$63/$64`, and stores only `$64 & $00FF` through the first variable selector. Seven actual-VM fixtures cover `20/3→6`, `255/3→85`, `65535/3→255`, `762/3→254`, `765/3→255`, `771/3→255`, and `10/0→255`. This agrees with capped unsigned quotient for the nonzero tested inputs; zero-divisor output is recorded as source behavior, not as a defined mathematical result. Intermediate overlapping scratch bytes are helper state, not extra handler outputs. Retail operand ranges and semantic intent remain unknown.
- No script data was available to confirm whether every listed operand pattern occurs in a concrete encounter.

## Remaining work

The map is deliberately partial. Selector/group-stat, battler/action-record, capsule, popup, timer, call/return, and child-driven handlers need their own operand traces. Conditional or helper-dependent reads must be counted per execution path, and all layouts still need ROM-backed script samples for content validation.
