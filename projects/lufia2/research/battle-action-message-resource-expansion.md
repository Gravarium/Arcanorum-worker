# Battle action-message resource expansion

## Scope and evidence

This report follows the source-defined action-message path around `$85:9906` and the table/dictionary parser at `$85:C4F1`. Evidence is the pinned `Lufia2Decomp` source plus its checked-in `DECOMP_STATUS.md`; this workspace has no mounted commercial ROM, and this report does not verify authored text bytes or gameplay output. The `$47 DISPLAY_MESSAGE` handler is a separate wait-counter path; no call from that opcode to this parser is established here.

## Caller and ID selection

`Lufia2BattleShowActionMessage` at `$85:9906` chooses whether and how to populate `WRAM_BATTLE_ACTION_MESSAGE_ID` (`$0A11`). Its `ActionMessageName` helper branches on the current action-record kind. The source includes item/record-name, spell-name, and IP-name cases, with values drawn from the effect-graphics buffer or record tables; the complete upstream function index and individual helper boundaries are in the pinned source. When a name is available, `$85:9906` calls `$85:C4F1`, then child `$81:E7A5`, and proceeds through tile-row clear, window draw, and frame wait. `$81:E7A5` remains an opaque child in this trace.

## Resource table and dictionary expansion

At `$85:C4F1`, the parser reads the 16-bit action-message ID at `$0A11`. It applies the source's threshold/remap (`ID >= $0300` subtracts `$00D0` with carry set), doubles the resulting index, and reads an entry from the long-address table rooted at `$97:8000`. It expands the encoded stream into `$7F:F000` and restores the inherited register/status frame on return.

The source names two dictionary bases: short dictionary `$9E:DDCC` and long dictionary `$8E:EA00`. The byte parser distinguishes these cases:

- `$00` terminates the stream.
- `$0A` is copied as a literal line break.
- `$01..$09` and `$10..$1F` use different dictionary lookup paths.
- Bytes `$20..$7F` are retained as literal bytes.
- Bytes `$80..$FF` select the short-dictionary path.

The dictionary and resource bytes themselves are unavailable in this workspace, so this is a format/control-flow description, not a reconstruction of message contents. Dictionary entries are copied until NUL by the source helper; pointer and malformed-resource edge cases are not promoted to original game behavior.

## Formatting helper and limits

`Lufia2BattleFormatResourceMessage` at `$85:C5B5` reads an expanded stream through DB:Y and emits bytes to long buffer `$7F:F000` through X. It tracks `$09F2` (the battle message window-column byte): `$0A` line breaks pad the current line to 18 columns, and NUL pads the final line to 36 columns before terminating the output. Bytes below `$10` other than newline are copied with one following payload byte but advance the visible column count once; bytes at or above `$10` are copied directly and count once. A control+payload therefore adds one more output byte than its visible-column count. The implementation includes synthetic limits for parser/format loops, but those guards are reconstruction safety boundaries and do not establish original behavior for unterminated ROM data.

Because padding writes at `$7F:F000+X` while input reads at DB:Y, an in-place multiline input can overwrite unread bytes as X catches up with Y. The synthetic formatter cases use a separate input buffer at `$7F:E000` and output at `$7F:F000`; the original caller's actual pointer placement is not established by this report.

The checked-in upstream `DECOMP_STATUS.md` reports 15,520 original-ROM/ABI cases for the C4F1 parser, including 970 bounded original IDs and all six command classes, plus broader action-message composition checks. These are upstream-recorded verification metrics, not tests rerun in this workspace and not evidence that the original ROM is currently mounted here.

## `$81:E7A5` child boundary

The action-message caller at `$85:9906` calls `$81:E7A5`. A search of the pinned source, function metadata, bridge bindings, and USA listing finds no function entry for `$81:E7A5`; the adjacent `$81:E7A6` entry is documented as `Lufia2BattleClearRect`. That reconstructed routine clears a tile rectangle in WRAM using the width at `$09F2`, height at `$09F3`, and row pointer in X, then returns at `$81:E7D1`.

It is plausible that `$81:E7A5` is a one-byte prelude/alternate entry into the rectangle-clear body, but the available source does not prove that relationship. The exact instruction at `$81:E7A5` and the call's starting register/stack contract cannot be checked without the matching ROM bytes. Keep the child classified as unresolved; do not silently relabel its target `$81:E7A6`.

## Local synthetic checks

`tools/battle_action_message_parser_test.c` links the pinned decomp library to a synthetic 24-bit bus. Its seven parser cases cover literal/newline/NUL bytes; high-byte short-dictionary command `$81`; low-command short-dictionary forms `$05` (zero product) and `$06` (nonzero product); long-dictionary forms `$10` (zero product) and `$11` (nonzero product); and action ID `$0300` remapped to table index `$0230` before the doubled table lookup. The bus models `$4202/$4203` writes and `$4216/$4217` reads as an immediate 8×8 product; hardware timing is not modeled.

Three formatter cases cover a final-line pad to 36 columns, a newline pad to 18 then a final pad to 36, and a one-column control+payload followed by a literal byte. All ten combined checks pass. The formatter checks also verify exact output bytes (including the 37-byte control fixture), NUL boundary, no sentinel overwrite, final column count, and restoration of the saved CPU/register/stack frame. All ROM/dictionary data is synthetic; this does not establish an authored caller, text content, render appearance, or timing parity.

Reproduce after building the pinned decomp library (set `DECOMP_BUILD` to that build's `linux` directory):

```sh
cc -std=c11 -Wall -Wextra -Wpedantic \
  -I projects/lufia2/upstream/Lufia2SNESRecomp/lib/lufia2-decomp/include \
  projects/lufia2/tools/battle_action_message_parser_test.c \
  "$DECOMP_BUILD/_deps/lufia2-decomp/liblufia2_decomp.a" \
  "$DECOMP_BUILD/_deps/lufia2-decomp/liblufia2_resource_format.a" \
  -o /tmp/lufia2-battle-action-message-parser-test
/tmp/lufia2-battle-action-message-parser-test
```

## Open joins

- Exact table values, dictionary contents, and resulting authored battle strings.
- The exact instruction and semantics at `$81:E7A5`, including whether it enters the adjacent `$81:E7A6` rectangle-clear routine.
- Whether any authored script path invokes the resource parser from a `$47` display opcode; the current trace shows no such join.
- Runtime text, tile and timing parity against the USA ROM.

## Reproduction

Inspect `src/battle/battle_action_message.c` (`Lufia2BattleShowActionMessage` and `ActionMessageName`) and `src/battle/battle_message_parser.c` (`Lufia2BattleExpandActionMessage`, `MessageExpandCommand`, and `Lufia2BattleFormatResourceMessage`). The exact source pins are recorded in [SOURCE_BASIS.md](../SOURCE_BASIS.md). This is documentation-only; no gameplay code or test source was changed.
