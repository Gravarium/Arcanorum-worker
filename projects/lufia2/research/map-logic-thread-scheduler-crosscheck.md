# Map-logic thread scheduler cross-check

## Address and state-layout join

The external map-logic documentation and pinned local source agree on the core thread-state addresses:

| Address | External map-logic name | Local source name | Local behavior |
|---|---|---|---|
| `$7F:D134` | `threadPlace` (3 bytes per thread) | `EVENT_SLOT_POINTERS` | Resume address low/high plus bank; `EventResumeSlot` loads all three before dispatch |
| `$7F:D14C` | `threadAnswer` | `EVENT_SLOT_BITS` | Per-slot answer/new-answer state, read by local condition handlers |
| `$7F:D15C` | `threadTested` and following per-thread arguments | `EVENT_SLOT_VARIABLES` family | Local slot-scoped state is indexed by eight-byte stride |
| `$7F:D18C` | `threadState` | `EVENT_SLOT_TIMERS` | Eight bytes; bit 7 marks an armed thread and bits 0–6 hold the wait countdown |
| `$7F:D194/$7F:D196` | `logicBase/logicBank` | event base/bank fields | Local startup and map-event paths install a banked map-program base |

The matching addresses and three-byte resume pointers support the identification of the locally named “event slots” as the external map-logic threads. This is stronger than filename/name similarity: the same eight-slot layout, resume triplets, and state-byte semantics are present.

## Scheduling behavior visible in local source

- The `$80:CBAE` timer body scans eight slots. If a slot has its high bit set, it decrements the low-seven-bit countdown; reaching zero resumes that slot.
- Resume loads the slot's 16-bit PC and bank from `$7F:D134 + 3*slot`, restores the actor-slot context, and runs the command loop.
- `$11 wait` reads a byte, stores the current script cursor/bank, sets the high bit, and yields. A nonzero wait resumes after its countdown. A zero wait stores `$80`, which ages to `$7F`, disarms, and never resumes, matching the external “wait 0 never goes on” description.
- Actor waits `$5F/$68/$6B` are different: they poll movement once per scheduler pass. `$5F` maps its selector through `$7F:D72C`, `$68` uses its direct actor operand, and `$6B` checks actor slot 0. Busy `$5F/$68` rewind the command byte plus their one operand; busy `$6B` rewinds only the command byte. Each then sleeps for one frame, so the saved cursor points to the opcode and the whole handler is re-entered next pass. When the actor is idle, the handler returns `next` and execution proceeds.
- The command loop continues through ordinary `next` handlers in the same invocation; it returns on end/yield or hands off at the local 4,096-opcode per-tick cap.
- Slot countdown updates and resumed commands can touch shared state before later slots are checked, so per-frame ordering matters. The exact authored command interleavings remain unverified.

The external docs say `Logic_Run` is called once per frame, has eight threads, and each thread runs until `wait` or `end`. These statements align with the local source-level loop and slot layout. They are external corroboration, not a frame-capture comparison from the original game.

## Local call-site timing qualification

The external “once per frame” description should be read as the normal scheduler cadence, not as a universal one-call-per-host-frame invariant. The local source contains explicit lifecycle callers outside the steady-state field update, and one trigger continuation can invoke the scheduler twice within a single field-trigger update:

| Caller site | Context and order in local source | Evidence boundary |
|---|---|---|
| `$83:81CB` | Entry of `Lufia2FieldTriggerUpdate`: `$80:CBAE` timer pass, then contact selection and pending-event selection | Source-mapped normal trigger-check route |
| `$83:822A` continuation → `$83:8237` | When a pending event is selected: start pending-event child `$83:C0EF`, reset X/Y to zero, call `$80:E722` to start its event, then call `$80:CBAE` again | `field_pending_event_continue_test.c` checks target order, coordinates, and parent state using controlled child stubs; it does not run the new event script |
| `$83:B667` | Map-header path calls `$80:E722` with X=0/Y=$1E, then `$80:CBAE` | `field_map_load.c`; child behavior is bounded at the call site |
| `$8E:B02A` | Field-menu reload starts an event at `$80:E722` with X=0/Y=$22, then calls `$80:CBAE` | `field_menu.c`; exact rendered-frame timing is not measured |
| `$83:B4F6`, `$83:8530`, `$83:85A9`, `$8E:B2AB` | Session/transition routes call `$80:E722` followed by `$80:CBAE` | `field_session_setup.c`; these are startup/transition chains, not evidence of ordinary per-frame cadence |

This means command timing can depend on which caller entered the interpreter and whether a pending event was started. The start routine `$80:E722` sets a newly allocated slot's timer to `$81`. A subsequent `$80:CBAE` call tests the high bit, decrements `$81` to `$80`, masks off the high bit, sees countdown zero, and resumes that slot in the same pass. Therefore, on the pending-event path that reaches `$83:8237`, the newly started script can execute immediately before this field-trigger update returns. This is a source-derived consequence of the two routines; `field_pending_event_continue_test.c` stubs both children and does not itself execute the script. Exact VBlank alignment or visible-frame cadence remains unverified.

## Source-level harness evidence

Two existing strict-warning synthetic harnesses were recompiled and run against the pinned decomp library:

- `event_timer_step_test.c`: **2,060 checks passed**, covering the timer-step boundary, due/decrement/disarm behavior, slot scanning, and continuation handoffs.
- `event_timer_tick_dispatch_test.c`: **18 checks passed**, covering all eight due slots, a same-tick cross-slot start, and wait/resume dispatch.

The new `event_wait_actor_reexecute_test.c` runs three additional actual-source VM/scheduler routes: wait on a listed actor (`$5F`), direct actor (`$68`), and leader (`$6B`). Each starts busy, yields with timer `$81` and a saved pointer to `$80:8000`, then gets another full scheduler pass while still busy. That repeated pass leaves the cursor at the wait opcode and timer at `$81`; after the actor-state byte changes to idle, the next pass resumes the wait and executes the following end command. All three pass with synthetic dispatch-table words and actor-state bytes. This verifies local cursor rewind/resume on consecutive scheduler passes, not the retail `$E5A4` words or authored person-list data.

`event_same_tick_stair_reset_test.c` composes actual `$80:E722` event-start and `$80:CBAE` timer-dispatch routines with synthetic event-list/script data. It observes the new slot armed at `$81`, then verifies that its first timer pass executes `$AB` (the stair-state reset) and `$00` (end), writing `$FF` to `$7F:D0BF` and disarming the slot. Five checks pass. This directly verifies the start→first-tick reset edge against the C implementation; it does not execute the enclosing `$83:81C6` service in the harness or establish that an authored retail script follows that prefix. The separate `$83:B66E` probe fixture remains the direct consumer test.

These fixtures verify local C behavior under synthetic memory. They do not establish retail map contents, exact frame cadence of a real run, audio/visual output, or parity against a mounted ROM.

## Remaining gaps

The work establishes an address/state crosswalk and local scheduling semantics. Still open are exact raw `$80:E5A4` handler words, real per-map thread programs, complete authored flag/variable/area values, exact command sequences on puzzle maps, and runtime timing parity. See [the command crosswalk](map-logic-command-handler-crosswalk.md) and [external reference limits](external-map-logic-reference.md).
