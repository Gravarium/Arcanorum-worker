# Battle script movement and scaling opcodes

## Scope and evidence

This report traces source-visible effects and operand lengths for movement/action-state opcodes `$21`–`$27`, `$37`, `$3C`, and `$57`. Evidence is the pinned `battle_script.c` and the listing in the source basis. It records storage effects and arithmetic sequence without assigning unverified presentation meanings. No ROM-backed script sample or runtime comparison was available.

## Operand and effect map

| Opcode ID | Handler | Bytes after opcode | Source-derived behavior |
| --- | --- | ---: | --- |
| `$21` | `MOVE_SETUP` | 5 | Reads a 16-bit record value to `$F45C`, sets `$F45A=$20` and action code `$05`, resolves a 16-bit script value and stores its modular two's-complement at `$F462`, sets `$F464=$20`, then consumes one final byte. |
| `$22` | `MOVE_BY_STATS` | 5 | Reads a word, an encoded 16-bit value, then one byte. Writes the word to `$F45C`, sets `$F45A=$01DC` and action code `$0A`, adds the encoded value to stat indices `$08` and `$11`, stores the two's-complement of the sum in `$F462`, and sets `$F464=$20`. The final byte is consumed after these stores and has no subsequent C-side state write in this handler. |
| `$23` | `STEP_SETUP` | 2 | Reads a 16-bit word to X, stores its modular two's-complement at `$F462`, sets `$F464=$20` and `$F45A=$20`, then loads A with `$0005` without writing the action-code field in this handler. |
| `$24` | `RECORD_WORD_BYTE` | 4 | Reads a byte selector, indexes the word-offset table at `$85:9F04`, resolves a 16-bit script value into the selected record word, then reads one byte and stores it at the following record offset. |
| `$25` | `RECORD_BYTE_CLEAR` | 2 | Reads a selector and a byte. It indexes the word-offset table, adds 4, writes the operand byte there as a word, then subtracts 2 and writes the CPU direct-page register value to the preceding word. |
| `$26` | `RECORD_BYTE_26` | 2 | Reads a selector and byte, looks up a byte offset at `$85:9F0F`, adds 2 to the low-byte offset, and writes the operand byte at that record position. |
| `$27` | `RECORD_BYTE_27` | 2 | Uses the same byte-offset lookup as `$26`, but writes at the low-byte offset without adding 2. |
| `$37` | `JUMP_BACK` | 0 | Sets action code `$01`, action argument `$0000`, and `$F464=$40`. If `$F462` is zero, it sums stats `$04` and `$0D` plus the 16-bit value at `$F4CA`, stores the two's-complement result in `$F462`, then returns. |
| `$3C` | `EXTEND_JUMP` | 0 | Reads stat `$08`. If `$F462` is nonzero, adds that stat to the magnitude represented by `$F462`, preserving its sign, and writes the updated value back. No script operand is read. |
| `$57` | `SCALE_ACTION` | 3 | Reads a 16-bit action-bias word and one byte. The byte is always consumed: on the matching-actor path it becomes `WRAM_PARTY_STAT_MEMBER_INDEX`; otherwise the handler's fallback path consumes it. |

`MOVE_BY_STATS`' first word and encoded value are distinct operands. The encoded value may resolve through the shared literal/variable format; the last byte's consumer is not represented as a named field in the current C routine.

## `$21` actual-VM boundary case

The synthetic interpreter harness exercises `$21` with word `$FFFF`, literal `$7FFF`, and trailing byte `$FF`. It confirms `$F45C=$FFFF`, `$F462=$8001` (16-bit modular negation), fixed `$F45A/$F464=$20`, action code `$05`, and a cursor advance of all five operand bytes. The existing ordinary-value fixture separately checks word `$0102`, literal `$0033`, and cursor advancement. These fixtures verify the source C path with synthetic memory; they do not establish authored operands or retail animation meaning.

## `$23` actual-VM case

The synthetic `$23` fixture supplies `$1234` and confirms `$F462=$EDCC`, `$F45A=$20`, `$F464=$20`, and a two-byte cursor advance. The pre-seeded action code `$A5A5` and `$F45C` remain unchanged. The source loads A with `$0005` after writing the setup fields but does not store it to the action-code address on this path; the test makes that distinction observable. This is source execution with synthetic state, not evidence about authored use or presentation behavior.

## `$24` actual-VM case

The harness seeds selector 0's word-offset entry to synthetic record offset `$40`; the script then supplies value `$1234` and byte `$A5`. The actual VM writes `$1234` at `$7F:F48E..F48F` and `$A5` at `$7F:F490`, consumes all four operand bytes, and preserves action code/argument and unrelated tested fields. The offset is deliberately synthetic and does not claim a retail table value or authored selector. This case validates the selector-to-offset-to-word/byte write sequence only.

## `$25` actual-VM case

The harness uses the same synthetic selector-to-offset row `$00 → $40` and supplies byte `$A5`. It confirms two operand bytes are consumed, the zero direct-page register value is stored at `$7F:F490`, and the operand byte is zero-extended to `$00A5` at `$7F:F492`; `$F48E` remains unchanged. This establishes behavior only for the synthetic zero-DP fixture. The field table value and behavior with another D register value are not established.

## `$26/$27` actual-VM cases

Both cases seed selector 0 in the separate byte-offset table at `$85:9F0F` with synthetic offset `$40`, and supply `$5A`. Each consumes two operand bytes. `$27` writes `$5A` at `$7F:F48E`; `$26` adds 2 and writes `$5A` at `$7F:F490`. The neighboring byte remains zero in each fixture. The table offset is synthetic, and authored selectors/retail offset values are not established.

## `$3C` actual-VM boundary cases

The harness seeds stat `$08` to synthetic value 7. With `$F462=0`, the opcode leaves it zero; with `$0010`, it writes `$0017`; with `$FFF0`, it writes `$FFE9`, adding to the magnitude and restoring the negative sign; with `$8000`, it writes `$7FF9` under 16-bit modular arithmetic. `$3C` consumes no script operand, and all four cases keep the cursor at the first byte after the opcode. These confirm the source arithmetic for this synthetic stat value, not authored values or presentation behavior.

## `$57` scaling path

The handler stores the first word in `WRAM_BATTLE_ACTION_BIAS`. It proceeds into the scaling body only when the first battler marker is not negative (bit 7 clear), and only when the resolved actor record's masked `$6E` value equals that bias. On the matching path, the third script byte is stored as the member-index multiplier.

The selected record's field at offset `$14` is treated as signed by this helper: the caller takes its magnitude when negative, scales it, then restores its sign. Fields at offsets `$30` and `$42` are scaled when nonzero and then capped at 100. `BattleScaleActionValue` multiplies a 16-bit field by the 8-bit member-index multiplier, shifts the 24-bit product twice, returns the middle word, and saturates at `$7FFF` when the shifted result overflows or has the sign bit set. This description follows register and scratch operations; field labels and game-facing units remain unproven.

The selector/record data needed to identify which actors and fields occur in authored scripts is still unavailable. This source path alone does not establish how often scaling runs or which values the original game supplies.

## Evidence boundary

- The operand lengths above are stable across the `$57` native C branch paths because both the matching and fallback paths consume the final byte.
- `$22`'s fifth byte is fetched but is not written by the current handler body; no meaning is inferred from the fetch alone.
- Addresses such as `$F45C`, `$F462`, `$F464`, `$F4CA`, and the selected-record offsets are internal storage references, not player-facing names.
- Exact ROM table values, concrete encounter script sequences, and visual movement/animation parity remain open.
