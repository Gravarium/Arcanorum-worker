# Field event VM shared work budget and handoff

## Scope

This report traces the 4096-unit event VM work limit through the timer body, per-slot resume path, recursive fork path, and interpreter loop in the pinned source checkout listed in [SOURCE_BASIS.md](../SOURCE_BASIS.md). It documents port source behavior only; it is not an original-game per-frame timing measurement.

## Confirmed source behavior

- `EVENT_OPCODE_LIMIT` is 4096. `Lufia2FieldEventTimerBody` creates one zeroed `EventRun` and passes it through `RunEventTimerBody`. That same object is passed to every due `EventResumeSlot` and to nested `EventRunScript` calls made by `$26/$27` fork handling. `run.total` is therefore shared across the due slots and fork-nested script executions within one timer-body invocation.
- The loop increments `run.dispatches`, reads the next opcode byte (advancing Y), and computes the handler index before checking `run.total >= 4096`. The check happens before reading the handler-table word or running the semantic handler.
- When the limit is reached, the source sets `resume_pc = $80:CC3F` and returns a boundary. X already contains the doubled opcode index, and Y is already after the opcode byte. Guest execution resumes at the original indirect `JMP ($E5A4,X)` so that this opcode is dispatched once; the handler then reads its operands. The cap path does not save a `WAIT` timer or write a new slot continuation pointer.
- If a handler returns NEXT, END, or YIELD, the loop adds one unit and increments `passes[depth]`. END/YIELD return from that script invocation. A handler that hands off through another boundary does not get this completion increment.
- Before selected expensive handlers, the dispatcher adds a fixed weight: 255 for object-area/region and record operations, party refresh/centering, scene control, full layer redraw, object placement/tile queries; 63 for scroll and spawn-in-area. These values are source weights, not measured CPU cycles.
- The count is tested before a handler, while its optional weight is added inside the dispatch. As a result, one expensive handler can move `run.total` past 4096 before the following opcode check. The source does not enforce a hard 4096 ceiling on post-handler totals. The harness below exercises the exact boundary using NOPs and shared slot/fork accounting, and now also executes a weighted `$7B` scroll handler that crosses the budget.
- The outer timer body returns immediately when a slot run reaches a handoff, so it does not continue its own slot scan in that C invocation. Ordinary END/YIELD completion can return to the timer scan, which may then visit another due slot using the same `run.total`.

## Meaning and limits

The value 4096 is a weighted interpreter work budget used by this port's native path to return to the original dispatch boundary. It is not evidence that the game has a 4096-opcode gameplay limit, and it should not be converted to milliseconds or SNES cycles. The fixed 63/255 weights are policy values in the source, not costs derived from hardware timing. The exact continuation/host scheduling outcome after the native boundary depends on the surrounding runtime path and was not exercised here.

This report used the pinned source only. No ROM image, emulator trace, or authored script was used to verify distributions, threshold frequency, or player-visible timing.

## Reproduce

Inspect `lib/lufia2-decomp/src/field/event_script_internal.h` (`EVENT_OPCODE_LIMIT`, `EVENT_OPCODE_LIMIT_HANDOFF`, `EVENT_NEST_LIMIT`) and `field_event_script.c` (`EventRunScript`, `EventOpFork`, `EventScriptOpcode`, `EventResumeSlot`, and `RunEventTimerBody`). A source search for `run->total +=` shows the nine fixed-cost call sites.


## Fixed handler weights

`run->total +=` occurs at nine source call sites. Grouped by the selected handler target:

| Weight | Handler targets |
| --- | --- |
| 255 | `UPDATE_OBJECT_AREA`, `COPY_OBJECT_AREA`, `UPDATE_OBJECT_SIZE`, `DRAW_OBJECT_AREA` |
| 255 | `COPY_OBJECT_RECORD` |
| 255 | `UPDATE_OBJECT_REGION`, `UPDATE_OBJECT_REGION_ALT`, `COPY_OBJECT_REGION`, `UPDATE_OBJECT_REGION_VALUE`, `UPDATE_OBJECT_REGION_AT` |
| 255 | `REFRESH_PARTY`, `REFRESH_PARTY_CLEAR_MODE`, `CENTER_LAYERS` |
| 255 | `BEGIN_SCENE_CONTROL` |
| 255 | `REDRAW_LAYERS` |
| 255 | `PLACE_OBJECT`, `OBJECT_TILES_AT`, `OBJECT_TILES_AT_POSITION` |
| 63 | `SCROLL` |
| 63 | `SPAWN_IN_AREA` |

Each completed opcode also receives the common one-unit completion increment. The values above are extra precharges and are not the total cost of an opcode.

## Exact-limit harness

`tools/event_vm_budget_boundary_test.c` executes the actual `Lufia2FieldRunEventScript` with source handler-table entries and a synthetic script bank. The first 14 checks confirm that 4,096 NOPs execute, the loop fetches the 4,097th byte before checking accumulated total, then returns `LUFIA2_EXECUTION_BOUNDARY` at `$80:CC3F` with Y after byte 4,097 and X holding `$00AE`. The standalone script preserves DBR/stack. A second fixture runs slot 0 with 4,095 NOPs plus END, then resumes due slot 1 in the same timer scan: slot 1's first NOP is fetched but not handled because the same `EventRun.total` already reached 4,096. That handoff leaves the six-byte slot/native call frame in place (`S=$1FEA` from input `$1FF0`). A third fixture executes a parent NOP before `$27` fork, then supplies a child with 4,096 NOP bytes; the child gets the remaining 4,095 successful NOPs before handoff. The final three checks start with 4,033 NOPs, execute actual `$7B` (`$80:D5AF`) using four synthetic inactive layer bytes, then observe its 63-unit precharge plus one completion unit. `run.total` reaches 4,097; the following NOP is fetched but not handled, and the VM returns at `$80:CC3F` with cursor, X, DBR, and stack checked. This tests weighted overshoot as source execution with synthetic data, not original-ROM timing or authored scripts.

Run it through `tools/run_synthetic_c_harnesses.py`. The latest documented aggregate passes 325 direct C harnesses, 13 dedicated runners, and one resource-codec smoke program (339 C programs total); see [the project state](../PROJECT_STATE.md) for the current run record.
