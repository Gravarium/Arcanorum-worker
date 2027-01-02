# Map-logic WRAM state cross-check

## Address matches and local naming

The external map-logic docs and pinned local source align on several state regions. Addresses are stronger evidence than the current C names, some of which still call this subsystem “event script”.

| Address/range | External map-logic docs | Local source | Finding |
|---|---|---|---|
| `$7F:D100–D113` | 160 `logicFlags` (flags `$00..$9F`) | `EVENT_SCRIPT_FLAGS` base `$7F:D100` | Same 20-byte flag storage. External docs explicitly distinguish this from narrative script flags at `$7E:077E`; local name is too broad. Local per-map reset TDC-writes `$D104–$D113`; the world-map entry path TDC-writes `$D100–$D103`. These are zero clears only when caller D is zero (details in [flag lifetime](map-logic-flag-lifetime.md)). |
| `$7F:D114–D133` | 32 `logicVariables` (`$A0..$BF`) | `WRAM_FIELD_EVENT_VALUE_VARIABLES` at `$D114`, declared count 31, plus address alias `$D133` | Base and 32-byte address range match. `$BF` indexes `$D133`; that byte is also written by event/object probe paths, so the 31 count and separate `WRAM_UNK_7FD133` label do not mean the address is unused. |
| `$7F:D134–D14B` | Eight `threadPlace` resume triplets | `EVENT_SLOT_POINTERS`, 3 bytes × 8 | Exact span and size match. |
| `$7F:D14C–D153` | Eight `threadAnswer` bytes | `EVENT_SLOT_BITS` | Exact eight-slot span; local handlers read answer/new-answer bits. |
| `$7F:D15C–D17B` | `threadTested` plus per-thread arguments | `EVENT_SLOT_VARIABLES`, 4 variables × 8 slots, stride 8 | Exact 32-byte span. Local `$A0..$A3` per-thread state is directly supported; external docs describe the argument/thread fields in this area. |
| `$7F:D17C–D183` and `$D184–D18B` | `threadX`, `threadY` | `WRAM_FIELD_EVENT_SLOT_X/Y`, 8 bytes each | Exact eight-slot position arrays. |
| `$7F:D18C–D193` | Eight-byte `threadState` | `EVENT_SLOT_TIMERS`, 8 bytes | Bit 7 armed plus low-seven wait counter in local code, matching external active/wait description. |
| `$7F:D194/$D196` | `logicBase` / `logicBank` | `WRAM_FIELD_EVENT_BASE` / `_BASE_BANK` | Exact program base/bank pair. |
| `$7F:D1A3`, `$D1E3`, `$D223`, `$D263` | `areaLeft`, `areaTop`, `areaRight`, `areaBottom`, 64-byte-separated | Local event point X/Y and copy X/Y arrays, each 64 bytes | Exact four-array layout. The external docs state 27 RAM areas use this storage; local source exposes 64 point slots, so used-domain vs storage capacity remain distinct. |
| `$7F:D466` onward | `logicCalls`, 10-byte call records | `EVENT_CALL_FRAMES`, 10-byte records | The same frame format is locally traced for `$A9 call`/`$AA return`; see boundary below. |

## The `$D133` variable-table boundary is an alias

`Lufia2EventValueBody` indexes the global value-variable base `$7F:D114` for operands `$A0..$BF`. Operand `$BF` therefore reads byte 31 at `$7F:D133`, even though `WRAM_FIELD_EVENT_VALUE_VARIABLES_COUNT` is 31 and `wram.h` gives `$D133` a separate unknown-name macro. The map-event reset clears 32 bytes from `$D114` (`X=31` down through zero), so its clear span includes `$D133`.

That address has other source-visible writers with distinct input contracts:

| Source path | Value written at `$7F:D133` | Following operation visible in source |
|---|---|---|
| `$80:E9ED` event value lookup, operand `$BF` | Value-variable byte 31 | Returns it as the resolved operand value. |
| Event opcode `$A7` (`EventOpCellValue`) | Cell value returned by the event-position probe | Advances the event script after storing the result. |
| `ObjectEventProbeJump` | Explicit mode argument 0 or 1 | Proceeds through object movement and event-probe logic. |
| `ObjectStartModeEvent` | Byte at the current object-record Y | Starts the object-header event selected by key `$0D`. |
| `ObjectWakeOrApplyRecord` | Literal zero | Starts the event-at-probe and collision-probe paths. |
| `ObjectMovementStartEvent` | Zero, or one when control-flags bit `$08` is clear | Starts the collision event probe. |
| `EventPlaceActorAt` | Current actor-slot index | Publishes the actor's tile coordinates and claimed object record. |

The event-VM report traces the `$A0..$BF` lookup and `$A7` path; the source entries above account for additional object/event writers. The narrow conclusion is that `$D133` is a context-dependent alias in the local source model. It is not safe to give it one exclusive semantic label, and the external `logicVariables` documentation alone does not establish which authored scripts use `$BF` or the other probe-writing paths. The two focused tests cited in the work log verify the global-value/reset boundary; they do not execute every writer in this table.

## Call-frame overlap boundary

Local source declares 10-byte frames and uses a scan boundary at offset `$80`. Candidate frame starts are offsets `0,$0A,$14,...,$78` (13 starts). The thirteenth frame begins at `$7F:D4DE`; its final two bytes, `$7F:D4E6–D4E7`, overlap the first two per-slot call-depth bytes beginning at `$7F:D4E6`. The external docs independently warn that a thirteenth 10-byte record reaches into `callDepth` and that the call path does not enforce a free-record bound.

`WRAM_FIELD_EVENT_CALL_RECORDS_COUNT` is named `32` in `wram.h`, but this is not a count of 32 ten-byte frames. Its only source use multiplies it by a four-byte clear stride, clearing exactly `$80` bytes (`$D466–$D4E5`). The internal VM code separately uses a 10-byte frame stride and `$80`-byte scan boundary. Treating the public macro name as a capacity would therefore be incorrect.

The local implementation scans for an unused tag and, after exhausting the range, writes a zero tag at the scan cursor. The frame write order makes the alias concrete: `$A9` first increments this slot's depth byte, then writes the frame tag at `+0`, condition low/high at `+9/+8`, four locals at `+4..+7`, and return cursor/bank at `+1..+3`. On the candidate thirteenth record, condition high at `$D4E6` overwrites slot 0's depth byte, and condition low at `$D4E7` overwrites slot 1's depth byte. For a call made by slot 0, its just-incremented depth is replaced by the saved condition-high value before the callee begins; later `$AA` uses that aliased byte to form its search tag. If no tag matches, the 10-byte scan increments from offset `$78` to `$82` before stopping at the `$80` boundary; the no-match write therefore reaches `$D4E8`, outside the cleared `$D466–$D4E5` range. The synthetic harness seeds `$D4E8` with `$77` and confirms `$AA` clears it and resumes at `$8000` instead of the saved caller. This proves the local source-model path only. Which condition bytes and nesting depths retail data can reach, and whether normal gameplay reaches this boundary, remain unknown.

Reset/start lifetime is distinct from the frame overlap: `$80:E844` clears exactly `$D466–$D4E5` and leaves the depth bytes outside that range. `$80:E733` writes the current direct-page register into the selected slot's depth byte when a new event thread starts. The extended `field_map_event_initialization_test.c` seeds depth slot 0, confirms map initialization preserves it, then seeds it again and confirms thread start replaces it with D (zero in that synthetic CPU fixture). The field-session setup also writes D to `$D4E6`, but its value still depends on the caller's D state. The reset/start test proves these bounded local operations, not that every lifecycle path initializes all eight depth slots before every map event.

`field_event_conditions.c` names `$D19B` as `EVENT_CONDITION_OPERAND`. The condition paths for leader, cell, object, and flag-or-cell tests store a `Lufia2EventValue` result there. The local value resolver preserves raw literal bytes `$E0–$FA` (the slot/variable encodings `$FB–$FF` use separate resolution); `event_value_position_slot_chain_test.c` now executes every raw byte in `$E0–$FA` and confirms it passes through unchanged. Therefore source imposes no small maximum operand value such as `$0D` before it is saved in the call frame. Actual list/area interpretation and whether a retail condition path can leave a particular operand there before a deep `$A9` remain data dependent.

## Evidence and limits

Local definitions and behavior are in `src/system/wram.h`, `src/field/event_script_internal.h`, `src/field/field_event_script.c`, `src/field/field_map_load.c`, `src/field/field_session_setup.c`, `src/field/field_event_conditions.c`, and `src/field/field_event_value.c`. The external names/counts come from `docs/map-logic.md` in `verdite-project/lufia-2-disasm`.

These address joins are source-layout evidence. Since the exact USA ROM is not mounted here, the external mapping and retail data values have not been independently checked against local ROM bytes. The local `$D133` meaning, full authored variable/area usage, actual call-depth maxima, and live aliasing effects remain open.
