# Battle effect VM dispatch and yield

## Evidence scope

This report maps the recovered dispatcher and slot lifecycle for battle effect streams. It supplements [battle sprite/OAM construction](battle-sprite-oam-construction.md), not a catalog of original visual assets or effect scripts. Sources inspected at the pins in [SOURCE_BASIS.md](../SOURCE_BASIS.md): `battle_effect_engine.c`, `battle_effect_ops.c`, `battle_effect_slots.c`, `battle_effect_actor_commands.c`, `battle_effect_script_commands.c`, `battle_effect_graphics.c`, `battle_frame.c`, `battle_nmi.c`, and `system/wram.h`. No ROM-backed effect table, emulator trace, build, or visual test was used.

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

`tools/battle_effect_yield_test.c` calls the actual `$81:9169` yield handler. Two synthetic routes verify that the long-pointer cursor at DP `$C3/$C4` is copied into the slot resume word at `+$03`, reload delay at `+$02` is copied into frame timer at `+$01`, A is composed from the cursor high byte and delay, and the opcode JSR frame is dropped before returning to `$81:8C59`. The ordinary route first calls actual `$81:917F` with a synthetic delay byte 5 at stream `$95:8123`; it advances the cursor to `$8124`, stores delay 5, then yields from the cursor-after-operand. A zero-delay route directly yields at cursor `$FFFF` and confirms timer zero is retained. DBR and stack return are checked. The selected script slot and stream pointer are fixtures; no authored effect stream or visual frame is inferred.

The separate uncounted `REPEAT_START`/`REPEAT_JUMP` pair uses slot offset `+5` for its target. `REPEAT_START` reads a 16-bit target from the stream, stores the cursor after that operand at `+$05`, and replaces the live cursor with the target; `REPEAT_JUMP` restores that saved cursor. The word `JUMP` handler similarly replaces the live cursor from one stream word. The actual-handler `tools/battle_effect_flow_test.c` checks both uncounted repeat operations as well as the word jump and counted-loop path below: it verifies target `$9000`, saved cursor `$8125`, and restoration of that cursor.

Repeat state is kept in slot offsets `+7` (count) and `+8` (target pointer). The repeat handler decrements the byte count; while the result is nonzero it restores the stream pointer from `+8`, otherwise it continues after the command. No script data was available to validate count conventions or nested-loop use. `tools/battle_effect_repeat_test.c` executes the actual handler for count 1 (decrement to zero and continue), count 2 (decrement to one and jump to `$9000`), and count 0 (8-bit underflow to `$FF` and jump). `battle_effect_flow_test.c` also composes counted `LOOP_START` with the level-1 repeat handler, confirming the start byte, saved cursor and first return to the loop body. It checks the source cursor, zero flag, X slot index, DBR and return PC. These are synthetic counter states; authored loop counts and nesting are unknown.

## Root stream lifetime and active-effect count

The entry routine `$81:895E` obtains its effect selector from the pushed 8-bit argument. `EffectInitialize` zero-extends that byte, doubles it, and reads one word from `$95:8000 + 2*selector`; it stores that stream pointer at root script slot `$7E:4F92` and sets the active stream bank in DP `$C5` to `$95`. The root slot at `$7E:4F8F` starts with active, timer, and reload-delay bytes set to 1, and the global active-script count at `$7E:1BEC` starts at 1. The initializer clears the active byte in each of the other 29 script slots and all 64 actor slots. It also initializes the root slot's position to `(128,100)` and velocity to zero. The selected pointer and all pointed-to command bytes remain unavailable.

`Lufia2BattleEffectSpawnScript` scans 30 script slots in ascending order and selects the first whose active byte is zero. It copies the parent words at offsets `+$13/$15/$17/$19`, installs the staged child pointer and X/Y position, clears X/Y velocity, writes `$0101` at slot offsets `+$00` and `+$01` (active, timer, and reload delay all become 1), then increments `$7E:1BEC`. If all 30 are active, it hands off at `$81:8FC2`; the routine does not increment the count on that path. `tools/battle_effect_script_spawn_test.c` executes first-free allocation into synthetic slot 2, the full-pool handoff, and the final free script slot when all 64 actor slots and 29 other script slots are occupied; the latter verifies `$1BEC` advances from 93 to 94 (`$5E`). Its chosen pointers, positions, and parameter words are fixtures, not authored values.

The source-wide symbol census finds eight increment statements in the pinned C source: two in `battle_effect_slots.c` (`SpawnEffectActor`, `SpawnScript`), two in `battle_effect_enemy_scripts.c` (enemy scripts and selected target scripts), and one each in `battle_effect_popup_actor.c`, `battle_effect_vector_actor.c`, `battle_effect_current_target.c`, and `battle_effect_saved_actor.c`. The script-producing paths acquire a free script slot; actor-producing paths acquire a free actor slot. The common `$81:915B` END target uses the current slot's Y offset to clear its active byte and decrement the same counter. Therefore `$7E:1BEC` counts active script and actor effect slots together; it is not script-only. `tools/battle_effect_actor_lifetime_test.c` verifies a stationary actor-spawn path increments the count and shared END clears/decrements it; it also seeds all 30 script and 64 actor slots active, then confirms a further actor spawn hands off at `$81:8FA8` with the count unchanged at `$5E`. These are synthetic source-execution fixtures, not proof of an authored state with all 94 slots active.

The matching USA listing contains ten `INC $1BEC` instructions, plus one initialization `STA $1BEC`, one frame-loop `LDA $1BEC`, and one `DEC $1BEC`. The ten assembly increments correspond to eight C statements because the shared actor-spawn helper is instantiated at both stationary and moving entrypoints, and the shared enemy-target-script loop is instantiated at two entrypoints. This is a search/count and source-to-listing join; the listing itself is not a fresh byte comparison against a mounted ROM.

Given the declared pools (30 scripts, including the root, plus 64 actors), 94 is the structural maximum number of distinct active records if every slot were occupied. That is a capacity-derived bound, not evidence that play can reach simultaneous full occupancy. It also means valid one-increment-per-active-slot accounting stays below the byte counter's 256 wrap point; corrupted or mismatched state is outside that inference.

`$81:915B` transfers DP to A; under its required DP=`$0000` context, it writes zero to the current slot's active byte, decrements `$7E:1BEC`, and removes the command-dispatch return word. The end handler has no zero-count guard: a synthetic zero count wraps to `$FF`. `tools/battle_effect_end_test.c` exercises both the ordinary `1→0` case and this underflow boundary. The underflow is source behavior under an abnormal fixture, not evidence that retail play reaches it.

At each outer iteration, the engine processes all 30 script slots, then 64 actor slots, then pending upload/render changes. It completes the frame by incrementing the frame counter and loading `$7E:1BEC`; a zero result runs the effect cleanup path and returns. The reconstructed C engine also has implementation safety caps of 65,536 commands in one slot dispatch and 4,096 outer frames, both of which hand off if reached. Treat those caps as limits in this recovered C implementation; no matching ROM trace establishes that the original has the same guards or limits.

## Graphics resource command to NMI DMA

The two known effect graphics targets share the same source path. Each consumes three 16-bit words from the effect stream: a resource key, a VRAM destination, and a DMA byte length. The key is doubled to index the local bank-$85 table at `$85:EF53`; its word result is passed as the resource ID to the common decompressor child `$80:8E9D`. That routine multiplies the ID by three and reads a three-byte compressed-stream address from the shared 680-entry table at `$A7:8000`. It reads the decoded length from that resource stream and expands to the destination specified in the call state (here `$7E:DF00`). The effect command then asks `$85:ECDB` for a free upload row and writes source `$DF00`, the stream-provided VRAM destination, and the stream-provided DMA byte length into that row.

The upload queue at `$7E:1A8F` has 16 rows of 6 bytes. `$85:ECDB` searches rows from offset 0 upward and treats a zero first word (length) as free; no free row takes the handoff path at `$85:ECEE`. During battle NMI, channel 6 walks rows in reverse order, skips zero-length rows, copies the row's length and WRAM source to DMA registers, sets source bank `$7E`, writes the destination to `VMADDL`, and starts DMA mode 1 to `$2118`. It clears the row's first word after transfer, making it reusable. This joins local effect-key lookup, shared resource-address lookup, decompression, and PPU VRAM DMA at the source level; actual table keys, compressed bytes, destination interpretation, and rendered result remain ROM/data-dependent.

The host resource extractor uses the same shared `$A7:8000` table definition: `resource_format.h` specifies 680 entries of three bytes, and `lufia2_resource.c` resolves the selected entry against the supplied ROM buffer. This is an extraction implementation, not bundled resource payload. The pinned checkout's `assets/` contains widescreen metadata, a battle UI layout, and shaders; it has no raw `$85:EF53`/`$A7:8000` table dump or battle effect stream data. The separate display-transition code also references `$85:EF53`, confirming that it is reused for display resource selection, though that caller's full transfer path is outside this trace.

The effect graphics helper sets decompression destination bank `$7E`; the queued DMA source is the decompression buffer, not the original compressed resource. Queue exhaustion is not handled by a local drop in the effect command: the child lookup hands execution back when all 16 rows are occupied. Runtime timing between queue creation and NMI consumption, and whether authored streams ever fill the queue, remain unverified.

## Conditional battle-effect sound

The conditional sound command at `$81:9F8B` finds the first inactive script slot, then checks whether its address is at or above `$7E:4FE7` (two `$2C`-byte script slots after the pool base `$7E:4F8F`). If that condition passes and `WRAM_BATTLE_EFFECT_SPECIAL_PARTY` is zero, it reads one byte from the effect stream and calls the shared `$80:953B` sound-command routine. Otherwise it skips the send. It advances the effect stream by one byte after either branch, so the sound operand is consumed even when suppressed.

`$80:953B` routes to `Lufia2SendSoundCommand`. Values below `$8F` write the value to SPC command port `$2140`, write sound-driver command mode `4` to `$2142/$2143`, and wait through the `$809A0A` driver handshake; values `$8F..$FF` bypass the port send. This joins a conditional effect command to the host/APU protocol in [the audio report](audio-spc-command-and-data-paths.md). The meaning of the slot threshold and special-party suppression, actual sound values, sound-to-sample mapping, and authored use are not established by this trace.

## Spawn routing and open data

Actor command wrappers read a two-byte source word, prepare preset components, then call the actor-slot allocator. The allocator searches for the first inactive actor slot and returns a handoff if none is free. Script-spawn commands similarly allocate from the 30-slot script pool. Actor spawn and self-motion fields, signed axis initialization, and 0–63 self-index mapping are recorded in the sprite/OAM report.

Still open: table contents and byte IDs; full operand-width catalog for all targets; exact effect stream and graphic payload values; detailed data semantics of the four copied parameter words; child-routed handler targets; and runtime order relative to battle input, NMI, and visible frames.

