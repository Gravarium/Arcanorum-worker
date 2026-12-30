# Battle `$47 DISPLAY_MESSAGE` and renderer path

## Scope and evidence

This traces the table-identified `$47` handler `$85:BE06` through `Lufia2BattleDisplayMessage` at `$85:95FE`. The `BATTLE_OP_DISPLAY_MESSAGE` enum line lacks an inline opcode-byte comment; `$47` is established by the checked-in table/listing join. The source maps the handler and render routine, but no original ROM table values, battle script instance, or runtime frame were available.

## Handler operand and wait state

`BattleOpDisplayMessage` calls `BattleScriptValue`, which consumes a 16-bit word from the script cursor into X. Its high bit selects variable indirection; with that bit clear the word is a literal. The handler writes X to the 16-bit `WRAM_BATTLE_WAIT_COUNTER` (`$1264`) and calls `$85:95FE`. The consumed word is the wait-counter value; this handler does not read a message ID operand.

## Renderer control flow

`Lufia2BattleDisplayMessage` saves DB/status/A/X/Y, marks `$1268` as 1, and invokes native child `$81:E73B`. After that child returns, it checks direct-page `$22`:

- If `$22` is zero, it runs `MessageClear` and returns to `$85:969B`.
- Otherwise it sets render work words `$1250=$0303` and `$1252=$0000`, then calls native child `$81:E792`.
- It reads the wait counter. If its sign bit is set, the routine replaces the counter with `$0078` (120); otherwise it preserves the value written by the opcode.
- It calls `$85:ECDB` twice. After each call, it writes a three-word descriptor at returned `Y+$1A91`, `Y+$1A93`, and `Y+$1A8F`: first `($3800,$5800,$0800)`, then `($3000,$5F80,$0100)`. It then calls the frame-input child and cleanup `$85:AADC` before restoring saved renderer registers.

`MessageClear` sets the wait counter to 1, checks `$1266`, and if that byte is nonzero clears the X16 indexed range `$7E:3100` down through `$7E:3000` inclusive (257 stores) before the enclosing display routine restores registers. This count follows the source's `LDX #$0100; STZ $3000,X; DEX; BPL` sequence. These are source control/data effects, not a claim about what the player sees.

## Message-data boundary

The opcode's 16-bit operand controls waiting and does not identify the text. The renderer's first two native child boundaries (`$81:E73B`, `$81:E792`) are not expanded into original message-table or text-record values by this trace. The source separately exposes `Lufia2BattleExpandActionMessage` and a battle message-resource parser, but this path inspection does not establish a data-backed caller chain from this opcode to a particular message resource. Do not equate opcode operand values with message IDs or infer message contents.

## Reproduction

Inspect `src/battle/battle_script.c` around `BattleScriptValue`/`BattleOpDisplayMessage`, `src/battle/battle_message_display.c`, and `src/battle/battle_message_parser.c`; compare handler ID `$47` in [the table/listing join](battle-opcode-table-listing-and-handler-join.md). All source revision pins are in [SOURCE_BASIS.md](../SOURCE_BASIS.md). This is source-level analysis only; no gameplay code was changed.
