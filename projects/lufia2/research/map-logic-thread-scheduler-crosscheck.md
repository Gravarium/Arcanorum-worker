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
- The command loop continues through ordinary `next` handlers in the same invocation; it returns on end/yield or hands off at the local 4,096-opcode per-tick cap.
- Slot countdown updates and resumed commands can touch shared state before later slots are checked, so per-frame ordering matters. The exact authored command interleavings remain unverified.

The external docs say `Logic_Run` is called once per frame, has eight threads, and each thread runs until `wait` or `end`. These statements align with the local source-level loop and slot layout. They are external corroboration, not a frame-capture comparison from the original game.

## Source-level harness evidence

Two existing strict-warning synthetic harnesses were recompiled and run against the pinned decomp library:

- `event_timer_step_test.c`: **2,060 checks passed**, covering the timer-step boundary, due/decrement/disarm behavior, slot scanning, and continuation handoffs.
- `event_timer_tick_dispatch_test.c`: **18 checks passed**, covering all eight due slots, a same-tick cross-slot start, and wait/resume dispatch.

These fixtures verify local C behavior under synthetic memory. They do not establish retail map contents, exact frame cadence of a real run, audio/visual output, or parity against a mounted ROM.

## Remaining gaps

The work establishes an address/state crosswalk and local scheduling semantics. Still open are exact raw `$80:E5A4` handler words, real per-map thread programs, complete authored flag/variable/area values, exact command sequences on puzzle maps, and runtime timing parity. See [the command crosswalk](map-logic-command-handler-crosswalk.md) and [external reference limits](external-map-logic-reference.md).
