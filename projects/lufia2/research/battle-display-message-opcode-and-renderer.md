# Battle `$47 DISPLAY_MESSAGE` and renderer path

## Scope and evidence

This traces the table-identified `$47` handler `$85:BE06` through `Lufia2BattleDisplayMessage` at `$85:95FE`. The `BATTLE_OP_DISPLAY_MESSAGE` enum line lacks an inline opcode-byte comment; `$47` is established by the checked-in table/listing join. The source maps the handler and render routine, but no original ROM table values, battle script instance, or runtime frame were available.

## Handler operand and wait state

`BattleOpDisplayMessage` calls `BattleScriptValue`, which consumes a 16-bit word from the script cursor into X. Its high bit selects variable indirection; with that bit clear the word is a literal. The handler writes X to the 16-bit `WRAM_BATTLE_WAIT_COUNTER` (`$1264`) and calls `$85:95FE`. The consumed word is the wait-counter value; this handler does not read a message ID operand.

## Renderer control flow

`Lufia2BattleDisplayMessage` saves DB/status/A/X/Y, marks `$1268` as 1, and invokes `$81:E73B`. The pinned semantic source implements that child as `Lufia2BattleRenderMessage`:

- It initializes the SNES VRAM write address at `$3800` and writes the initial tile data through `$2118/$2119` (`WMDATA`).
- It calls `$85:9A7D` to trim/count the NUL-terminated text at `$1269`; the resulting byte count is returned through direct-page `$22`.
- It walks the encoded bytes at `$1269`. Bytes below `$10` take a control/payload path; other bytes go through glyph child `$81:EA35`. The control format is constrained by the header comment: `$01..$0F` have one payload byte. Exact visible glyphs and rendered pixels are not established by this source trace.

After `$81:E73B` returns, `$85:95FE` checks direct-page `$22`:

- If `$22` is zero, it runs `MessageClear` and returns to `$85:969B`.
- Otherwise it sets render work words `$1250=$0303` and `$1252=$0000`, then calls `$81:E792`. The semantic implementation identifies it as `Lufia2BattleLoadMessageGraphics`: it sets the decompression destination to `$7E:3000` and resource ID `$023F`, then calls the shared resource decompressor `$80:8E9D`.
- It reads the wait counter. If its sign bit is set, the routine replaces the counter with `$0078` (120); otherwise it preserves the value written by the opcode.
- It calls `$85:ECDB` twice. After each call, it writes a three-word descriptor at returned `Y+$1A91`, `Y+$1A93`, and `Y+$1A8F`: first `($3800,$5800,$0800)`, then `($3000,$5F80,$0100)`. It then calls the frame-input child and cleanup `$85:AADC` before restoring saved renderer registers.

`MessageClear` sets the wait counter to 1, checks `$1266`, and if that byte is nonzero clears the X16 indexed range `$7E:3100` down through `$7E:3000` inclusive (257 stores) before the enclosing display routine restores registers. This count follows the source's `LDX #$0100; STZ $3000,X; DEX; BPL` sequence. These are source control/data effects, not a claim about what the player sees.

## Message-data boundary

The opcode's 16-bit operand controls waiting and does not identify the text. The renderer source establishes that its text input is the NUL-terminated buffer at `$1269`, while its graphics input is fixed resource `$023F`. Multiple source-mapped producers populate `$1269` for status, indexed result/special, status-table, and action-name paths; their exact table values and authored strings are unavailable. See the [buffer producer report](battle-message-buffer-producers.md). `Lufia2BattleExpandActionMessage` at `$85:C4F1` separately expands a battle action message ID through its resource table and dictionaries; this report does not establish that `$47` invokes that action-message pipeline. Do not equate opcode operand values with message IDs or infer message contents.

## Reproduction

Inspect `src/battle/battle_script.c` around `BattleScriptValue`/`BattleOpDisplayMessage`, `src/battle/battle_message_display.c`, and `src/battle/battle_message_render.c`; compare handler ID `$47` in [the table/listing join](battle-opcode-table-listing-and-handler-join.md). All source revision pins are in [SOURCE_BASIS.md](../SOURCE_BASIS.md). This is source-level analysis only; no gameplay code was changed.
