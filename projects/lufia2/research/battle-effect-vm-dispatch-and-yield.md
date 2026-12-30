# Battle effect VM dispatch and yield

## Evidence scope

This report maps the recovered dispatcher and slot lifecycle for battle effect streams. It supplements [battle sprite/OAM construction](battle-sprite-oam-construction.md), not a catalog of original visual assets or effect scripts. Sources inspected at the pins in [SOURCE_BASIS.md](../SOURCE_BASIS.md): `battle_effect_engine.c`, `battle_effect_ops.c`, `battle_effect_slots.c`, `battle_effect_actor_commands.c`, `battle_effect_script_commands.c`, and `system/wram.h`. No ROM-backed effect table, emulator trace, build, or visual test was used.

## Two slot families and one stream cursor

- The general script family has 30 slots, stride `$2C`, starting at `$7E:4F8F`.
- The actor family has 64 slots, stride `$2D`, starting at `$7E:54B7`.
- Both handlers run through the banked stream pointer in direct page `$C3..$C5`. At slot entry, the saved word pointer at slot offset `+3` becomes the active cursor.
- Dispatch reads one opcode byte, advances the cursor, doubles the byte to index a 16-bit handler pointer table at `$81:8C5C`, then calls the selected target. Script and actor dispatch have separate entry/return sites but share the table-driven form.
- The recovered C interpreter handles known target addresses directly. Any unrecognized target is sent through the child executor. This is an execution boundary, not evidence that the opcode is invalid.

The checked-in USA listing shows indirect calls through `$8C5C` but does not contain usable table values at that location. Therefore the source identifies handler targets and operand readers, but this pass does not assign exact effect-stream opcode bytes or prove that a command is present in authored streams.

## Command families exposed by the dispatcher

Known native targets in `EffectKnownCommand` cover:

- stream control: end, yield, delay, jump, conditional field branch, skip argument, repeat-start/repeat-jump/repeat, and four loop-start plus three loop-next variants;
- creation/routing: spawn script at a position, spawn actor at a position, spawn scripts for selected targets, and select a portrait stream;
- PPU/background work: video-register operation, BG3 map, background request/release/copy, window band, and two graphics helpers.

Actor command handlers add stationary and moving actor presets: default, half-turn, stream angle, diagonal, rightward, upward, and stream vertical speed. These are native target addresses, not established byte IDs. The source stream's concrete values and which presets occur in the game remain unavailable here.

## Yield and timer contract

The yield handler stores the already-advanced stream pointer back at slot offset `+3`, copies the reload delay at `+2` into the frame timer at `+1`, drops the current command call frame, and returns to the effect frame loop. On subsequent passes, the slot timer is decremented; the command stream resumes when the timer reaches zero. The top-level effect loop visits script slots before actor slots, then executes upload/render changes. This establishes slot scheduling order and cursor persistence, but not a fixed visual duration without actual per-slot delay values and outer battle-loop timing.

Repeat state is kept in slot offsets `+7` (count) and `+8` (target pointer). The repeat handler decrements the byte count; while the result is nonzero it restores the stream pointer from `+8`, otherwise it continues after the command. No script data was available to validate count conventions or nested-loop use.

## Spawn routing and open data

Actor command wrappers read a two-byte source word, prepare preset components, then call the actor-slot allocator. The allocator searches for the first inactive actor slot and returns a handoff if none is free. Script-spawn commands similarly allocate from the 30-slot script pool. Actor spawn and self-motion fields, signed axis initialization, and 0–63 self-index mapping are recorded in the sprite/OAM report.

Still open: table contents and byte IDs; full operand-width catalog for all targets; exact effect stream and graphic payload values; detailed data semantics of the four copied parameter words; child-routed handler targets; and runtime order relative to battle input, NMI, and visible frames.

