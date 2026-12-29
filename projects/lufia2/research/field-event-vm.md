# Field event VM structure and opcode families

This report describes the field-event script VM reconstructed in the pinned decompilation. It is separate from the dialogue/text command engine in `src/text/text_engine.c`.

## VM execution path

Verified from `Cellenseres/Lufia2Decomp` revision `91041650eadc44c80801a24eca026ecf43689590`, principally `src/field/field_event_script.c` and `event_script_internal.h`:

1. The script reader fetches one byte at a time through the 24-bit running pointer. `$80:E8B9` advances the byte cursor; the documented LoROM window rule advances the bank when Y wraps below `$8000`. The two-byte reader is little-endian.
2. The fetched opcode byte is doubled and used as a 16-bit offset into the handler table at `$80:E5A4`.
3. The selected handler is dispatched to control-flow, variable/condition, actor/object, camera/render or transition logic. Several handler families share one routine; handler addresses are table values, not the opcode's own address.
4. Goto reads a 16-bit operand and adds it to the stored 24-bit script base. Calls/returns use the event call-frame area and per-slot depth.
5. The runner advances, ends, yields, or hands control back to the original 65816 path depending on the handler result. The per-tick opcode limit is `4096`; selected expensive operations add `63` or `255` to the accounting total.

## Runtime state

The internal header labels these event structures:

| State | Address/shape | Evidence and limits |
|---|---|---|
| Active event slots | 8 slots; timer byte uses bit 7 as armed and low 7 bits as frames remaining | Header comment and timer code. An armed `$80` decrements to `$7F` and disarms. |
| Per-slot cursor | 3-byte pointer per slot at `$7F:D134` | Bank and pointer are saved/restored when slot execution changes. |
| Per-slot flags | `$7F:D14C`; opcodes `$19`, `$1E`, and `$2B` test selected bits | Full semantic names are not assigned to every bit. |
| Script variables | `$7F:D074`; value operands `$A0–$BF` address 32 entries | Direct mapping is represented by the event variable reader. |
| Event points | 64 X/Y point entries selected by operands `$E0–$FF` | Point arithmetic and conversion handlers exist; each point's gameplay meaning depends on scripts/data. |
| Script flags | `$7F:D100`; flag n is bit `n & 7` of byte `n >> 3` | The script flag test/set/clear handlers use this bit layout. |
| Call-frame storage (conflicted) | Header says 13 frames × 10 bytes at `$7F:D466`, frame size `$0A`, end offset `$80`; depth bytes begin at `$7F:D4E6` | A new event slot sets its depth byte to 0 in `EventStartBody`; map initialization clears 128 bytes of frame-tag storage. Source comment and upper boundary still conflict; see below. |
| Condition result | `$7F:D19A`; bit 7 means true | Written/read by condition and branch handlers. |

There are also 4 arrays of 8 slot variables and a saved variable block used by operands `$FB–$FE`. Operand `$FF` retains an alias behavior described in source comments; do not normalize it into an ordinary fifth slot variable.

## Call-frame layout conflict

The pinned source exposes three statements that cannot all describe a non-overlapping layout:

- `event_script_internal.h` defines the frame base as `$7F:D466`, size `$0A`, end offset `$80`, and says “13 x 10 bytes”.
- `EventNextFrame` advances X by 10 while X remains below `$80`. This yields candidate starts `$00,$0A,...,$78`. The call path uses frame +0 for a tag, +1..+3 for the saved script pointer/bank, +4..+7 for four saved variables, and +8/+9 for condition bytes.
- The thirteenth candidate begins at `$7F:D4DE`; its condition bytes are `$7F:D4E6` and `$7F:D4E7`. The same header places per-slot call-depth bytes at `$7F:D4E6`, so those condition saves overlap depth slots 0 and 1.
- The memory-map catalog instead describes `field_event_call_records` at `$7F:D466` as 32 four-byte records, cleared by map initialization through `$7F:D4E5`. This is a 128-byte clear extent and does not clear the depth bytes. At event-slot start, `EventStartBody` writes the current direct-page value to that slot's depth byte; its supported execution state has D=0, so this initializes that depth byte to 0.

The call path scans frame tags from offset 0 in ten-byte steps for the first zero tag. If it reaches offset `$80`, it overwrites frame 0. Starting an event slot initializes that slot's own depth byte. The session-setup write is also observed, but its value depends on caller D; this path does not depend on map initialization clearing the depth array. Return computes a tag from the current per-slot depth, decrements that depth byte, and searches for the matching tag; if no tag matches, the scan ends with X at `$80`, beyond the nominal frame region. These source-level behaviors are established, but the effective number of safe, independent frames is not.

Possible explanations include an incorrect frame-size/end comment, a wrong depth address, intentional aliasing, or an analysis artifact. The current evidence does not settle which. Keep the conflict explicit until the native listing and all read/write/clear paths are reconciled. Do not infer a maximum call depth from “13 x 10” alone.

## Confirmed opcode families

The handler enum in `src/field/event_script_internal.h` and the dispatch in `field_event_script.c` associate these representative opcode bytes with reconstructed behavior:

| Family | Representative opcodes | Confirmed operation |
|---|---|---|
| End/flow | `$00` and multiple end aliases; `$0A`; `$01/$0C`; `$11`; `$A9/$AA`; `$26/$27` | End/yield, relative goto, flag-conditioned goto, wait, call/return, fork/fork-if |
| Script flags | `$08/$09`; `$01/$0C` | Set/clear a script flag; branch on set/clear |
| Variables | `$2F`; `$30–$34`; `$35–$40` | Set from value, add/subtract/increment/decrement/set, and comparison/conditional goto families |
| Points and coordinates | `$41–$54`, `$55`, `$69`, `$82–$84`, `$9D/$9E` | Point arithmetic, set point, set point value, point from object, coordinate offsets, point-X/variable transfers |
| Actor movement/lifecycle | `$24/$25/$78/$B3`; `$60/$61`; `$8B`; `$97–$9A`; `$AF–$B2/$BC` | Spawn/place, hide/show, release, cardinal steps, actor movement |
| Actor waits/actions | `$5F/$68/$6B`; `$23/$6A/$AE` | Wait for listed actor/actor/leader; leader action and claimed action families |
| Object/map state | `$02/$03/$04/$05/$70`; `$21/$22/$2A`; `$5A–$5D` | Object bit changes/tests, object-list conditions, object tile tests/placement and directional pushes |
| Position/map conditions | `$12/$13/$6D`; `$15–$18/$6E/$6F`; `$72–$77`; `$9C/$9F/$A7` | Leader position and cell/object comparisons; some unnamed condition handlers still need semantic naming |
| Camera/render/transition | `$10/$1B/$1C/$1D`; `$58/$59/$7B/$B4/$B5`; special object/region handlers | Redraw, PPU write, shake, clear, scroll, camera-layer control and area transitions |

This is a representative map of named entries, not a claim that every possible byte value has an understood meaning. The enum intentionally keeps neutral labels for several handlers (`$19`, `$1E`, `$2B`, `$86`, `$A2`, `$B6`, `$B7`, `$B8`, and others). These should remain neutral until operand behavior and callers establish their meaning.

## Conditions and quest logic

The field event VM has separate handlers for:
- flag and variable comparisons;
- leader coordinates/position and map-cell/object state;
- event point arithmetic;
- actor and object presence/placement;
- stored condition results and conditional branches.

That structure is enough to identify where quest logic can be expressed. It does **not** by itself reveal a quest's narrative purpose or prove the trigger conditions of a particular puzzle. Those require the field/event data and a trace from the map's event list into the script cursor.

## Dialogue VM boundary

The text/dialogue VM is separate. `src/text/text_engine.c` has its own opcode-table path and delegates script command categories to text, system, scene, field, actor, object, menu, camera and render handlers. Do not mix its opcode table with the field-event handler table at `$80:E5A4`. Its complete command inventory needs its own report.

## Open work

- Reconstruct the complete 256-entry handler table from authorized data and compare every entry to the enum/dispatch path.
- Trace event-list discovery, slot scheduling, timer decrement and map-load reset in actual caller order.
- Resolve the call-frame/depth overlap by auditing the native listing and every frame/depth read, write and clear path.
- Document operand byte counts, pointer changes and flags for every opcode, including all neutral names.
- Link map event points and scripts to concrete quest triggers only when data-bearing evidence is available.
- Verify loop, call-depth, timeout, and bank-wrap behavior using source-level test fixtures or exact-ROM traces.

No ROM text/script dump or narrative dialogue is reproduced here. This report is static-source based and does not claim whole-game event coverage.
