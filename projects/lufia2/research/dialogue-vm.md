# Dialogue and text VM structure

This report covers the dialogue/text interpreter separately from the field-event VM documented in [field-event-vm.md](field-event-vm.md). It is based on `Cellenseres/Lufia2Decomp` revision `91041650eadc44c80801a24eca026ecf43689590`, principally `src/text/text_engine.c`, `text_internal.h`, and the delegated text command modules.

## Interpreter and pointer state

- The main text step is reconstructed at `$80:9CB8`. Its source runner is `TextEngineRun`; it handles print delay, enters the active script bank, processes commands or glyphs, then advances the output and exits or yields.
- The active script cursor is a 16-bit pointer at `$09B7` with bank byte `$09B9`. The script base for goto operations is stored separately at `$099E` (word) and `$09A0` (bank); `$1C` adds a fetched word offset to this base.
- The runner doubles a command byte and indexes the handler word table beginning at `$80:CA14`. The C enum identifies a subset of handler addresses and its switch/delegates recognize a subset of behaviors. This is not a verified inventory of all 256 table words.
- `TextScriptHead` is state-dependent: when `WRAM_TEXT_STATE` bit 0 is clear, it returns through the close-window/control path, after which the runner fetches a command byte and dispatches it through the table. When bit 0 is set, bytes below `$10` still go to command dispatch, `$10–$7F` take the glyph-print path, and bytes `$80–$FF` take the subscript path. This explains why command IDs above `$0F` can coexist with printable glyph bytes in the same interpreter.
- The engine has separate return/caller state: caller pointer/bank at `$1252/$1254`, queued return pointer/bank/count at `$1257/$1259/$125A`. These are distinct from the field-event call-frame storage.
- Subscript commands `$05/$06` index word offsets in the `$8E:EA00` table, add base `$EA00`, and enter bank `$8E`. The helper saves the caller pointer and bank before changing the active cursor. Exact subscript table payloads and all caller/return interactions are not documented here.

## Confirmed command families

Representative names and behaviors from the enum/dispatch include:

| Family | Representative command bytes | Source-supported behavior |
|---|---|---|
| Text/window flow | `$00/$42`, `$01`, `$03`, `$08`, `$0B`, `$05/$06`, `$0C–$0F` | End/window handling, input wait, newline, window open, choice, subscript transfer, punctuation-plus-newline |
| Conditions/flags | `$14/$15`, `$1A/$1B` | Evaluate a condition with conditional goto; set/clear flags |
| Cursor and variables | `$1C/$1D/$1E` | Goto, set variable, add variable |
| Currency | `$22/$26` | Add or subtract gold |
| Actors and party | `$2E/$33/$3C`, plus delegated handlers | Hide actor, wait for an actor or party condition; actor and party command modules handle additional commands |
| Timing/input | `$37/$38/$57/$71/$76` | Wait frames/seconds, wait for effects or a stored timer/fade condition |
| Audio and visual effects | `$4B/$50/$5A/$8A/$94–$96/$C5` | Music, typing sound control, shake start/stop, fade variants and stop fades |
| Display and scene | `$3E/$3F/$41/$60/$68/$69` and delegated handlers | Brightness, scroll view, PPU write, scene-actor placement and window mode |
| Operand/flow utilities | `$27/$2A/$4F/$5F` | Skip fixed numbers of operand bytes; do not treat these as gameplay actions |

This list is deliberately representative. Several identifiers remain neutral (for example `$B5`, `$C1`, `$AA`, and `$CC`), and the dispatcher delegates command values to actor, field, system, menu, party, color, object and camera helpers. A handler's presence in the enum does not prove that its command byte is reachable in ordinary narrative script data.

## Printing and timing behavior

- When the runner reaches a glyph-print path, it stores the script pointer, draws a glyph into a 16-byte tile, queues a 32-byte VRAM upload, advances the cursor, and updates a print countdown. These source routines include DMA setup and deferred typing-sound behavior.
- The print countdown is separate from the interpreter's command loop. A nonzero countdown below 3 is decremented and returns early from that frame's text step.
- The engine's bounded reconstruction counts commands and high-bit stream entries separately. At the 4096 threshold it hands control back at a native boundary rather than claiming that a script has completed.
- Choice handling reads the selection table/count, wraps the cursor, waits for up/down/confirm or cancel input, and keeps the text step yielded while input is pending.

These are static source statements; exact frame timing and every hardware transition have not been compared against an original-ROM run in this workspace.

## Boundary with field-event scripts

The field-event VM has its own pointer/state block and handler table at `$80:E5A4`. Text uses a separate cursor at `$09B7/$09B9`, command table at `$80:CA14`, glyph/window state and its own control flow. A quest trigger may launch text from a field event, but shared content does not make the interpreters the same VM.

## Open work

- Reconstruct and compare all 256 text handler-table entries from authorized data; map table entries beyond the currently named subset before claiming a complete byte-to-semantics inventory.
- Trace all subscript caller/return and queued-return paths, including depth/overflow behavior.
- Inventory the delegated actor, field, system, menu, party, color, object and camera commands and identify which enum values are still neutral.
- Link map/NPC event records to text script offsets without reproducing narrative dialogue.
- Verify prompt, choice, glyph, DMA, audio and fade timing using exact-ROM traces or source-level differential fixtures.

No dialogue strings, script dumps, or extracted game assets are included. The report describes interpreter structure only and does not claim complete dialogue or quest coverage.
