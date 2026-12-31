# Battle script action, call, wait, and repeat operands

## Scope and evidence

This report maps script-byte consumption for selected action, child-call, message, popup, and wait handlers. Counts are bytes after the opcode. Evidence is the pinned `battle_script.c` and the checked-in USA listing, as identified by [SOURCE_BASIS.md](../SOURCE_BASIS.md). It documents source-level behavior only; authored script occurrences and ROM/runtime parity remain open.

## Operand layouts

| Opcode ID(s) | Handler | Bytes after opcode | Source-derived layout and behavior |
| --- | --- | ---: | --- |
| `$01` | `DISPATCH_ACTION` | 0 | Invokes child `$81:A832`; action data is read from battle state, not immediate script bytes. |
| `$1E` | `STATUS_MESSAGE` | 1 | One byte stored as the status-message selector before loading the message. |
| `$28–$2A,$2E,$41` | fixed action setup | 0 | Set action codes `$01,$04,$06,$0D,$0C` respectively; no script operand is read. |
| `$2B` | `ACTION_3` | 2 | One literal little-endian word copied to the action argument. |
| `$2C` | `SPELL_ACTION` | 1 | One spell-record ID byte. The handler checks cost/eligibility and sets battle action state; successful display setup writes a 120-frame wait counter. |
| `$2D` | `SUMMON_ENEMY` | 1 | One summon argument byte, then child `$85:E0E4`. The child call does not consume further battle-script bytes. |
| `$3D` | `PLAY_EFFECT` | 1 | One effect byte, then child `$81:895E`. |
| `$3E` | `ACTION_11` | 1 | One byte copied to the action argument. |
| `$42` | `CALL` | 2 | Little-endian table index. The handler doubles the index, reads a word from `$96:FADD + 2*index`, adds `$FADD`, saves the caller cursor/base/bank, and enters the selected bank-$96 sub-script. |
| `$43` | `RETURN` | 0 | Restores caller cursor, cursor bank, script base, and script bank saved by `CALL`. |
| `$47` | `DISPLAY_MESSAGE` | 2 | One `BattleScriptValue` word (literal or variable) becomes the wait-counter value, then child `$85:95FE` runs. |
| `$49` | `WAIT_COUNTER` | 0 | Polls existing wait-counter state. Nonzero hands off to `$85:BE1A`; it consumes no operand byte. |
| `$4A` | `REPEAT_FRAMES` | 1 | One repeat-count byte. Each iteration calls `$85:8A2F`, then `$85:EC81`, and decrements the 8-bit count. |
| `$4B` | `SHOW_POPUPS` | 0 | Calls the popup child with fixed mode `$04`. |
| `$4C` | `SHOW_POPUPS_MODE` | 1 | One explicit mode byte, then the popup child. |
| `$51–$52` | result flags | 0 | Sets fixed result-flag bits; no immediate script data is read. `$51` additionally gates on the normal-result bit in `$F45A`. |
| `$53–$54` | queued action `$09/$19` | 1 | One action-argument byte; action code is fixed by the opcode. |
| `$5A` | `FADE_VALUE` | 1 | One byte copied to the palette-fade state. |

The child addresses in this table describe calls made by the recovered C helper. A child suspension is an execution boundary, not extra operand consumption by the parent opcode.

## Synthetic `$3D` effect-call case

The actual VM test supplies effect byte `$2A`, then a child callback accepts target `$81:895E` with a three-byte pushed frame and simulates its RTL return. The VM consumes exactly one operand byte and reaches the following `$00` end opcode (final cursor `$8003`); caller stack, PBR/DBR, and M/X widths are restored. This verifies the parent-to-child call contract with synthetic ID `$2A`, not the effect's rendered behavior, asset lookup, or retail effect IDs. No child callback and child-unwind outcomes remain as recorded in [the handoff report](battle-script-internal-handoff-boundaries.md).

Additional actual-VM boundary fixtures verify all three exits: with no child callback, `$3D` hands off to `$85:B470` before reading the effect byte (cursor `$8001`); when the child callback unwinds, the parent returns `CHILD_UNWOUND` at `$85:BD57` after consuming the byte (cursor `$8002`); when the child returns with accumulator width M16, the parent hands off at `$85:BD5B` with cursor `$8002`. These controlled callbacks prove wrapper boundary behavior only, not the native effect routine's work.

The `$1E` row has a further width boundary: its byte is stored at battle action-work offset `$0A`, while the status-message loader reads the two-byte word at that offset before pointer lookup. See the [status-message opcode report](battle-status-message-opcode-loader.md); the high-byte producer and authored table values remain open.

The `$47` row's 16-bit `BattleScriptValue` is written to the wait counter, then `$85:95FE` enters the message renderer. It is not an immediate message ID; see the [display-message renderer report](battle-display-message-opcode-and-renderer.md) for the native child boundaries and render/clear branches.

## Control and repeat edge behavior

- `CALL` consumes its two-byte table index before saving the caller cursor. `RETURN` restores that post-operand cursor and the caller's saved jump base and banks.
- `WAIT_COUNTER` has no timeout operand. The native case exits to the original polling continuation while the counter is nonzero; that is recorded as a handoff, not modeled as an ordinary VM wait.
- `REPEAT_FRAMES` is a `do/while` loop: it executes the child pair once before decrement/check. A zero byte underflows to `$FF` after the first pass, yielding 256 iterations before the counter reaches zero. This follows the pinned source; whether authored scripts use zero as a repeat count is unknown.
- `SHOW_POPUPS`' fixed mode and `SHOW_POPUPS_MODE`'s explicit byte are separate table entries with different instruction lengths.

## Synthetic `WAIT_COUNTER` paths

The VM harness runs `$49` with the zero-initialized wait counter at `$7E:1264`; the VM consumes the opcode, falls through, and reaches the following `$00` end instruction. A second fixture sets `$7E:1264` to `1` and verifies `LUFIA2_EXECUTION_BOUNDARY`, result/resume PC `$85:BE1A`, the script cursor still at `$96:8001`, and the counter unchanged. The nonzero path is a handoff to the native polling continuation; the harness does not execute that continuation or decrement the counter.

## Native polling loop and tick source

The handler/listing join places `$49` at `$85:BE1A`. The adjacent USA listing instructions are `LDX $1264; BNE $BE1A; JMP $B45E`: X is 16-bit in this VM path, so the loop polls the same word counter until it reaches zero, then resumes dispatch at `$B45E`. The source counterpart for the message-effect tick is `$85:AB28`, `Lufia2BattleTickMessageEffect`: it leaves a zero counter alone; otherwise it decrements the 16-bit word. A decrement from 1 to 0 writes `$FFFF` to the three message-position words `$1258/$125A/$125C`, clears bit `$04` in direct-page `$DB`, clears `$1268` and `$1B27`, and returns at `$85:AB52`. A decrement that remains nonzero returns at `$85:AB5A` after setting `$1B28` to 1.

The new [message wait tick harness](../tools/battle_message_wait_tick_test.c) calls that source helper directly for initial counts 0, 2, and 1, checking the counter, three position words, request bits, message lead/state bytes, return PCs, and CPU width/stack state. It does not execute the `$85:BE1A` assembly loop. The NMI source checks direct-page `$DB` before its timer-slot runner, but the available callsite search does not show a direct C call to `$85:AB28`; the exact scheduled NMI/callback-table row linking the tick to this request bit remains unconfirmed because its authored table payload is unavailable. So the counter mutation is source-tested while the full frame-to-poll path remains partly unknown.

## Synthetic `REPEAT_FRAMES` boundary cases

The same harness runs `$4A` with repeat byte `1` and byte `0`. A child callback accepts the source's two child destinations (`$85:8A2F` and `$85:EC81`) and simulates each pushed RTL frame. Count `1` makes one pair (2 callbacks); count `0` underflows after the mandatory first pair and loops until it reaches zero (256 pairs, 512 callbacks). Both cases resume the script after the one-byte operand and finish at the following end opcode. This verifies the recovered loop's byte-width/decrement boundary with synthetic child returns; real effect behavior and authored counts remain untested.

## Synthetic popup-mode cases

The VM harness runs `$4B` with no operand and checks that the popup routine receives fixed mode `$04`; it runs `$4C` with one operand byte `$02` and checks that exact mode reaches the popup routine. The first stream ends at `$96:8002`, the second at `$96:8003`, confirming the distinct instruction lengths. The 11 popup slots are zero-filled, so this checks dispatch, mode, cursor, and return-state behavior without exercising slot selection, record building, or visible popup output.

Two additional VM fixtures populate the first slot's type byte. With type `$03`, `$4C` mode `$01` passes the predicate and increments the output count at `$7E:4F0A` to 1; `$4B`'s fixed mode `$04` rejects the same type and leaves the count at 0. Both preserve the expected parent cursor and CPU state. This confirms one accepted and one rejected populated-slot route, not every row/mode combination or visible popup pixels.

## Synthetic `$3F` capsule-ability index boundaries

Opcode `$3F` reads one operand byte as a decrement count. Its source initializes an 8-bit mask to `$01`, decrements the operand until zero, and shifts the mask left once after each nonzero decrement. The resulting mask is ANDed with the selected capsule's ability mask; a nonzero result takes the relative branch, while zero consumes the two-byte branch displacement and falls through. Actual-VM fixtures exhaust all 256 operand bytes against synthetic ability mask `$05`: indices 1 and 3 take the branch, index 0 yields `$80`, indices 1–8 produce the corresponding one-hot mask, and indices 9–255 yield zero because the byte shifts out. Both taken and fallthrough cursor positions are checked. This establishes recovered byte arithmetic and branch cursor for the synthetic mask; authored operands, capsule data, and commercial-ROM behavior remain unverified.

## Source-derived slot acceptance matrix

`Lufia2BattlePopups` scans eleven `$1E`-byte records from `$7F:F60C`; each row's byte `+0` is passed to `ShowsSlot(type, mode)`. The exact predicate in the pinned source is:

| Slot byte `+0` | Accepted popup modes |
| --- | --- |
| `$80` | Any byte mode except `$01` and `$02` |
| `$04` | Any byte mode except `$01`, `$02`, and `$03` |
| `$03` | `$01` only |
| `$02` | `$02` only |
| Other values | Never |

Consequently, `$4B`'s fixed mode `$04` selects only slot types `$80` and `$04`; `$4C` can select type `$03` with mode `$01`, type `$02` with mode `$02`, or type `$80/$04` under the remaining modes allowed above. For each accepted row, the code increments `$7E:4F0A` and advances the popup-output cursor by `$0B`; it then interprets row bytes `+2/+4` and constructs a record at `$7E:4F0B`. The fixtures cover type `$03` at modes `$01/$04` only. Other table cells, authored slot records, and visible popup output remain unverified against the commercial ROM.

## Synthetic `RETURN` cursor trace

The aggregate harness now exercises opcode `$43` through the real `$85:B452` interpreter. The fixture starts the script at `$96:8000`, provides saved caller cursor `$96:8002` and saved script base `$96:8000` in the `$0A45..$0A4A` caller fields, places `$43` at `$8000`, a skipped byte at `$8001`, and `$00` at `$8002`. The return handler restores the caller cursor, cursor bank, script base, and script bank; the VM then reads the parent `$00` end instruction and returns with the cursor at `$8003`. Stack, DBR, and width restoration are checked as well.

This verifies the return handler with explicitly seeded caller-save state. That direct fixture does not exercise opcode `$42`'s table-based producer; the integrated synthetic route below covers one controlled table value. Retail `$96:FADD` contents, concrete sub-script call records, and authored return usage remain open.

## Synthetic `CALL` → `RETURN` trace

The VM harness also executes `$42` through `$43` using a controlled bank-$96 lookup row. The parent stream at `$96:8000` contains `$42`, little-endian index `1`, then `$00`. The fixture places `$8623` at `$96:FADF` (`$96:FADD + 2`), so the handler's 16-bit addition with `$FADD` wraps to target `$96:8100`, where the synthetic child stream contains `$43`. CALL saves parent base `$8000`, bank `$96`, and post-operand cursor `$8003`; RETURN restores them, the parent `$00` is consumed, and the final cursor is `$8004`. The harness checks the saved caller fields and processor/stack restoration.

This verifies the source handler composition and cursor behavior for one synthetic table value. It does not establish retail `$96:FADD` contents, whether index `1` is authored, or any real child-script target.

## Limits

This closes the listed byte layouts and one synthetic call/return route, not the semantics of every child routine or the validity of call-table entries. The `$96:FADD` table contents, concrete script values, exact-ROM verification, and other remaining opcode families are open.


## Popup queue to output-record source test

`tools/battle_popup_queue_record_test.c` calls the actual `$81:C35F` `Lufia2BattlePopups` routine with an 11-slot synthetic buffer. It verifies four cases: type `$03` with mode `$01` is selected, while the same type under mode `$04`, type `$02` under mode `$01`, and type `$80` under mode `$01` are rejected. The selected case executes the slot-value and popup-record routines, increments `$7E:4F0A`, and writes the expected synthetic target position `$10/$10` at `$7E:4F0B/$4F0C`; stack, PB, DB, and width state are restored on return.

The fixture models the bus multiply/divide registers with deterministic arithmetic and uses zero-filled table/sprite inputs. It proves the selected source path reaches a compact output record under this fixture; it does not establish authored target data, all slot/mode combinations, NMI/render scheduling, or visible popup pixels.
