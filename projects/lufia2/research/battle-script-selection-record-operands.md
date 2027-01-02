# Battle script selection and record operands

## Scope and evidence

This report maps the selector byte for `SELECT_BATTLERS` and the indexed record writes used by opcodes `$24–$27`. Counts are bytes after the opcode. Evidence is the pinned `battle_script.c` and USA listing referenced in [SOURCE_BASIS.md](../SOURCE_BASIS.md). This describes source-level cursor consumption and table indexing; it does not validate authored script contents against the ROM.

## Battler selection

| Opcode ID | Handler | Bytes after opcode | Source-derived layout |
| --- | --- | ---: | --- |
| `$32` | `SELECT_BATTLERS` | 1 | One byte selector is doubled and indexes a word in the internal selector table beginning at `$85:BBB6`. The word chooses a selection routine/continuation; it is not itself a battler mask. No further battle-script operand bytes are read by this handler. |

Supported selector words choose direct copy, active/present-mask filtering, row construction/sort/range selection, or random eligible-member selection paths. The selector table contents and authored selector distribution are not represented as a separate ROM-backed data inventory here. Unsupported choices and bounded random-selection failures hand off as recorded in the [internal handoff report](battle-script-internal-handoff-boundaries.md).

## Battler-record writes

| Opcode ID | Handler | Bytes after opcode | Source-derived layout and writes |
| --- | --- | ---: | --- |
| `$24` | `RECORD_WORD_BYTE` | 4 | One selector byte indexes the word-offset table at `$85:9F04`; one encoded 16-bit value is written at that record offset; a final byte is written at offset `+2`. |
| `$25` | `RECORD_BYTE_CLEAR` | 2 | One selector byte indexes the word-offset table; one value byte follows. The handler clears a 16-bit word at the selected offset `+2`, then writes the supplied byte at offset `+4` (with the word store's upper byte zero in this path). |
| `$26` | `RECORD_BYTE_26` | 2 | One selector byte indexes the byte-offset table at `$85:9F0F`; the selected offset is increased by 2; the following operand byte is written at that location. |
| `$27` | `RECORD_BYTE_27` | 2 | One selector byte indexes `$85:9F0F`; the following operand byte is written at the selected offset without the `+2` adjustment. |

These handlers write into the shared `$7F:F44E` script record window. The tables store offsets, not script values. The exact field names corresponding to each table entry remain open unless separately traced from all their consumers.

## Width and cursor notes

- `$24` consumes the encoded value as a full word regardless of whether it resolves as a literal or variable; the final byte follows that word.
- `$25–$27` each consume two bytes in fixed order. They do not have a branch-dependent operand length.
- `$32` consumes its one selector before any selection-row building or random retries. The retry loop does not advance the battle-script cursor.
- The table entries and concrete selector/offset values have not been compared against an exact mounted ROM. No runtime test was performed.
