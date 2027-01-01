# Field event immediate sound command path

## Scope and evidence

This report follows the named event-handler target `EVENT_OP_IMMEDIATE_SOUND` (`$80:D2BB`) through the field-event VM and the host-side sound-command boundary. `$80:D2BB` is a handler address from the source enum, **not** an established script opcode byte. The handler enum has no byte-ID annotation for this constant, and the original `$80:E5A4` dispatch table payload is unavailable here.

Relevant pinned source:

- `upstream/Lufia2SNESRecomp/lib/lufia2-decomp/src/field/field_event_actors.c`
- `upstream/Lufia2SNESRecomp/lib/lufia2-decomp/src/field/field_event_script.c`
- `upstream/Lufia2SNESRecomp/lib/lufia2-decomp/src/system/sound_commands.c`
- `upstream/Lufia2SNESRecomp/lib/lufia2-decomp/src/system/sound_reply.c`
- `upstream/Lufia2SNESRecomp/lib/lufia2-decomp/src/system/wram.h`

## Event VM operand and service route

The main `EventScriptOpcode` dispatcher routes this handler through `Lufia2EventActorOpcode` to `EventOpImmediateSound`. In normal VM execution the handler calls `Lufia2EventNextByte` at `$80:E8B9`, which reads the next bank-aware script byte into A and advances the event cursor. It then invokes the sound helper through an event child call at `$84:8775`.

The public field service `Lufia2FieldSendEventSound` enters the same handler through `RunEventActorService`. Its reader path obtains the operand through the `$80:E8B9` child call, so the script cursor contract is shared. The service wrapper returns to the VM's `$80:CC35` boundary when the handler reports `EVENT_OPCODE_NEXT`; a child unwind or other handoff remains separate from an ordinary completed opcode.

## Immediate-sound gate and command port

`Lufia2SendImmediateSound` requires 8-bit accumulator mode and decimal mode clear. It exchanges accumulator bytes, reads `WRAM_FIELD_MAP_FLAGS`, and tests bit `$02`. When that bit is set, the routine does not call the sound request child. When clear, it restores the command byte to A, calls `$84:8782`, then enters `$80:953B` (`Lufia2SendSoundCommand`); after the child returns it stores `$FF` in `WRAM_SOUND_COMMAND` (`$7E:17AC`). The separately reconstructed `$84:8782` helper's effect is not named by this path, so no additional meaning is assigned to it here.

`Lufia2SendSoundCommand` compares A against `$8F`. Values below `$8F` are written to CPU/APU command port `$2140`, and driver command mode 4 is written to ports `$2142` and `$2143`. It then waits through child `$80:9A0A`. The wait routine checks reply bytes `$CD` at `$2142` and `$EF` at `$2143`, clears the reply ports, then returns. Values `$8F..$FF` bypass the command write and wait path. This is an upper-bound check on the supplied byte; it does not identify authored sound IDs or establish their audible meaning.

## Confirmed and unresolved

**Confirmed from pinned source:** handler-to-helper routing; one next-byte operand; the shared cursor-read mechanism; the `$7E:17AC` clear after the immediate request; the `WRAM_FIELD_MAP_FLAGS` bit `$02` gate; command threshold `$8F`; write to `$2140`; mode-4 writes to `$2142/$2143`; and the `$CD/$EF` reply sequence with port clearing.

`tools/immediate_sound_gate_test.c` calls `Lufia2SendImmediateSound` with map flags `$00`, `$02`, and `$FD`. With bit `$02` clear, the harness runs the real `Lufia2SendSoundCommand`, observes `$63` at `$2140`, mode `$04` at `$2142/$2143`, and `$7E:17AC` set to `$FF`; with bit `$02` set, both sound writes and the command clear are skipped. The `$80:9A0A` wait child is stubbed at its mapped boundary. All cases check child order and the outer helper's return PC, DBR and stack. The separate `sound_command_threshold_test.c` covers `$8F` acceptance boundary and high-byte suppression.

`tools/event_sound_operand_service_test.c` runs the actual `Lufia2FieldSendEventSound` service with a synthetic event-byte reader. It checks that the byte read at the current Y cursor reaches child `$84:8775`, that Y advances once, and that `$FFFF` rolls to `$8000` while the stored script bank and DBR advance by one. Both strict C11 cases pass. The harness stubs the sound-service child after observing the operand; it does not assert a sound effect or authored script behavior.

**Unresolved:** raw `$E5A4` pointer word targeting `$80:D2BB`; operand value meanings and authored values; the effect of `$84:8782`; the mapping from accepted command bytes to effects; whether high values occur; original SPC execution/timing; and exact-ROM/runtime behavior. No ROM-backed event script, SPC transfer, or audio output was used.
