# Audio SPC command and data paths

This note records the bounded host/APU analysis carried from prior project work. It describes source architecture, not a complete Lufia II soundtrack or sound-data extraction.

## Confirmed architecture described by the source notes

- The 65816-side sound command/request/upload layer is separate from the SPC driver execution model.
- The host and SPC communicate through the SPC I/O ports. Host-side upload code transfers driver/data to ARAM; command requests and driver handling are a separate step.
- Sample transfer uses a header plus block data. The memory map and track/data split are documented in the decomp project's `SPC_DRIVER.md`.
- The host-side DSP boundary is distinct from the SPC driver and sample data. Renderer-side PCM output is not itself proof of original sample or track completeness.

## Source-traced startup and pair-upload handshake

The pinned host source provides a more concrete boundary than the high-level architecture above:

- Boot sound setup stages source cursor `$C000` and bank `$90`, calls the boot-block transfer, then polls CPU/APU port `$2140 == $AB` and `$2141 == $CD`. It writes marker bytes `$67` and `$89` to `$2142/$2143` and proceeds through reset/driver setup. These are source constants and expected handshake states, not proof that the original ROM image was present in this workspace.
- The boot block helper reads a small header from the banked source and exchanges data through `$2140-$2142`; block send loops poll for acknowledgements and terminate when the header marks the end. Poll loops are bounded in the reconstructed C by a 65,536 iteration limit and hand off on timeout.
- The general payload sender first places `$FF` on reply port `$2142` and waits for it, then clears its local sequence byte. It reads source bytes in pairs, sends low/high to `$2140/$2141`, publishes sequence low 7 bits on `$2142`, reads the next pair, and waits for `sequence | $80` on `$2142`. Sequence advances by two as payload pairs progress. At completion it writes `$FF` to mode port `$2143` and waits for the driver child.
- The source reader can cross a bank edge: when the 16-bit cursor wraps, it advances the source bank and restarts the cursor at `$8000`. The two-byte progress helper subtracts two from the remaining count and reports whether at least one later pair remains. This is why a trace must preserve the caller's bank/cursor/length state and 16-bit index width.

The code records the protocol and bounds in the host reconstruction; no live SPC or exact-ROM transfer was performed in this workspace.

## SPC ROM boot-step source harness

`tools/spc_boot_step_test.c`, run by `tools/run_spc_boot_step_test.py`, includes the actual `Lufia2SpcBootStep` source and advances it against a synthetic APU-port bus. Twelve checks cover stopped/unreadable holds, stack initialization, the zero-page clear boundary, `AA/BB` readiness, `CC` start request, command-address receipt/acknowledgement, the no-block jump, the first two indexed bytes, and a full synthetic receiver run. The source loop decrements X from `$EF` and branches out once it reaches zero, so it clears `$01..$EF`; `$00` and `$F0..$FF` retain their seeded values. For the full receiver run, the synthetic host sends 24,576 bytes through 96 pages from ARAM `$2000..$7FFF`, then sends the `$80` end sentinel; the test checks every byte, index acknowledgement, page advance, and the transition back to command read. This exercises the actual SPC receiver source, but not the actual 65816-side boot uploader, original SPC bytes, or timing/PCM.

## Host/SPC boot-upload integration

`tools/sound_boot_upload_integration.c`, run by `tools/run_sound_boot_upload_integration.py`, couples the actual `Lufia2UploadBootSoundBlocks` host routine from the pinned decomp library to the actual `Lufia2SpcBootStep` receiver over a synthetic `$2140..$2143` bus. A synthetic bank-$90 stream supplies a four-byte block header (byte count `$3000`, destination `$5030`), 12,288 deterministic payload bytes, then a zero-count command header targeting `$5030`. The run verifies the returned host flow/PC, restored stack, every uploaded ARAM byte, the 96 page crossings, and the SPC's eventual jump to `$5030` after the terminal command. Port polling advances one modeled SPC instruction per host port read, so this is a protocol/data-path integration check rather than a timing model. The original bank-$90 sound image and live audio are not present; this does not validate authored boot bytes or PCM.

## Validation caveat

The pinned `SPC_DRIVER.md` describes an `tests/spc_driver` comparison suite from the game repository, but a whole-checkout file search found no such harness here, and this checkout registers no SPC-specific CTest. A separate synthetic harness exercises the public sound header/payload progress helpers over a fake 24-bit bus. Its 65,548 checks include all 65,536 16-bit remaining counts; for each it verifies decrement-by-two wrap, the `remaining >= 3` pair-continuation gate, and 8-bit sequence increment-by-two wrap. The remaining checks cover header cursor/count progression and source-bank rollover. It does not test the SPC driver handshake, uploaded code/data, or PCM. The exact ROM/audio payload remains unavailable in this workspace.

`tools/sound_command_threshold_test.c` exhausts all 256 input byte values through `Lufia2SendSoundCommand`. Values `$00..$8E` (143 cases) write the input to `$2140`, send driver mode `$04` to `$2142/$2143`, and invoke the `$80:9A0A` wait child once. Values `$8F..$FF` (113 cases) preserve seeded port values and skip the wait child. Every case checks accumulator and stack preservation. The child itself is stubbed at the mapped boundary; this checks host-side request gating and writes, not SPC acknowledgement timing or audible output.

`tools/sound_reply_handshake_test.c` calls the actual `Lufia2WaitSoundDriverReply` with a controlled port bus. Five cases cover `$CD` on `$2142` followed by `$EF` on `$2143` and then both ports clearing, plus a timeout in each of those four polling stages. Each individual poll stops after 65,536 reads and returns a distinct handoff PC (`$809A0F`, `$809A17`, `$809A26`, or `$809A2C`). A timeout leaves the saved status byte on the stack, while the successful path restores it. This confirms bounded host-side port polling; it does not emulate SPC timing or firmware behavior.

## Source caller and sound-byte provenance census

The checked decomp source has four caller families feeding the shared `$80:953B`/`Lufia2SendSoundCommand` path:

| Caller path | Sound-byte source established by source | Evidence boundary |
| --- | --- | --- |
| Text-system immediate-sound command `$84:B8BD` | Calls `Lufia2TextNextByte` at `$84:B8BF` before invoking `$84:8775` (`Lufia2SendImmediateSound`). | This identifies a one-byte text-command operand. Its authored values and audible mapping need the text/ROM data. |
| Field-event legacy sound route | `SendLegacyEventSound` enters `Lufia2SendImmediateSound`; the event sound child routes `$80:953B` through the shared sender. | Source establishes the wrapper chain, not authored event IDs or a specific reachable event. |
| World-map sound wrapper `$86:D378` | Eleven fixed caller sites in `world_scene.c`, `world_scene_timed_windows.c`, `world_scene_group_windows.c`, `world_scene_motion.c`, and `world_scene_window_frames.c` stage eight distinct values: `$2B,$2C,$53,$6B,$73,$74,$81,$8E`. Specifically: `$86:9B3A=$81`, `$86:9B73=$74`, `$86:B26E=$74`, `$86:B2E3=$73`, `$86:B34C=$2C`, `$86:B0C4=$8E`, `$86:B102=$2B`, `$86:B965=$6B`, `$86:B9DE=$53`, `$86:BAF6=$8E`, and `$86:B7F3=$8E`. | These are source constants passed in A to the wrapper. Caller labels and scene context do not identify their audible meaning; authored ROM effect/story references remain unavailable. |
| Battle-effect command `$81:9E13` | `Lufia2BattleEffectSendSoundCommand` reads the byte at the 24-bit effect-stream pointer DP `$C3`, invokes `$80:953B`, then increments that pointer by one after a returned child. | This establishes an effect-stream operand and cursor update; effect-stream bytes and authored command reachability are unavailable. |

These routes show there is no single static sound-ID list in the C caller layer: world-map scene code contributes the eight fixed values above, while text/event operands and battle-effect stream bytes add data-driven values. `Lufia2SendSoundCommand` gates values at the source threshold and writes accepted values to `$2140`, then requests mode `$04`; it does not itself identify the sound or track represented by the byte. The finite set of authored sound IDs, their callsites in ROM data, and their audible results remain unknown without the exact data payload and runtime comparison. This is a source call-graph census, not a complete ROM-backed ID inventory.

## Joined sample-resource upload contract

The host upload source and the rebuilt SPC receiver establish an end-to-end command/data contract, without requiring sample payload bytes:

1. `Lufia2UploadSoundResourceSlot` (`system/sound_queue.c`) sends command `$14`, then calls the resource-header sender at `$80:98A5`, then the payload sender at `$80:9945`. The generic `$14` receiver queues acknowledgement, header receive, acknowledgement, block receive, and final acknowledgement in that order (`spc/spc_driver.c`, `RunCommand`).
2. The header sender reads its resource cursor from the bank-$98 upload table and transfers eight bytes. Each byte goes through CPU/APU port `$2140`; the host places the byte sequence on `$2142` and checks the driver's sequence-plus-`$80` reply. It then sends `$FF` on `$2142` as the header end marker and waits for the driver handshake.
3. The SPC header receiver consumes command-port values 8 down to 1 and reads each byte from argument port 0. Bytes 0–3 form little-endian sample length and loop offset. Bytes 4–7 are written to the instrument record at `$08D2 + instrument_offset`. It installs the directory start at the current sample allocation, advances allocation by the decoded length, stores `start + loop`, advances the instrument offset by four, and sets the transfer cursor to the new sample start. These are source-model effects; exact authored header bytes and bounds are unavailable.
4. The host payload sender sends low/high data bytes on `$2140/$2141`, advances its sequence byte by two, publishes the sequence on `$2142`, and waits for the high-bit acknowledgement. The SPC receiver writes both bytes through the transfer cursor, advances its 8-bit index (and cursor high byte on wrap), and ends when `$2143` is `$FF`. The command `$14` path then acknowledges completion.

This ties header interpretation, instrument/directory setup, payload transport, and completion together across host and SPC source. It does not validate the available bank-$98 resource table or any sound bytes against an exact ROM, and no live SPC transfer or audio output was exercised.

`tools/spc_startup_handshake_test.c` runs the SPC driver's queued startup path rather than skipping it. It supplies a synthetic uploaded-image reset-table terminator and exactly 15 synthetic tempo-timer reads, then checks the driver publishes `$AB/$CD`, waits for host `$67/$89`, enables the effect timer, sends `$CD/$EF`, and reaches idle after the host clears the acknowledgement. It then seeds stale command/transfer fields and calls `Lufia2SpcDriverStart` again on the same driver and ARAM; the new start clears those driver fields and rebuilds the startup queue. A seven-tick timer fixture forces `STEP_RESET_DSP` to stall with eight ticks remaining; supplying the remaining eight lets the same reset operation resume and publish `$AB/$CD` (nine checks total). This validates source-level reinitialization, timer-wait continuation, and port order with synthetic state. It does not execute the 65816 boot-block uploader or compare against an original SPC binary/timing trace.

`tools/sound_sample_upload_end_to_end_test.c` now drives the actual `Lufia2UploadSoundResourceSlot` host routine and the actual `Lufia2SpcDriverRun` through one shared synthetic port bus. It resolves a synthetic bank-$98 table entry, sends the eight-byte sample header and four payload bytes, and verifies all three host wait calls, SPC idle completion, instrument slot 2, directory start/loop, allocation end, payload bytes, and restored host stack. This confirms the modeled host/receiver protocol agrees for that fixture. The test clears the SPC startup queue after initialization, uses synthetic table/header/sample values and callbacks only for host child dispatch, and does not compare with the original SPC binary, exact-ROM resources, or DSP/PCM output.

`tools/spc_sample_upload_receiver_test.c` executes the actual public `Lufia2SpcDriverRun` receiver for command `$14` with synthetic CPU ports and ARAM. It sends an eight-byte header (length 4, loop 1, four instrument bytes), two payload pairs, and the final `$2143=$FF` marker, then verifies the instrument at slot 2, directory entry 2, allocation end `$3004`, payload bytes at `$3000`, and completion acknowledgement (11 checks). The fixture calls `Lufia2SpcDriverStart` for initialization and clears its queued startup sequence to isolate command `$14`; it models the host wire protocol manually rather than executing the host sender, and does not test SPC startup, timing, ROM data, DSP audio, or cross-implementation parity.

## Open work

- The host-to-SPC sample header and payload path is now joined above; remaining source gaps are authored resource bytes, full sound request inventory from ROM-backed data, and runtime/PCM comparison.
- Inventory all original sound request IDs and data-driven callers from ROM-backed text, events, and battle-effect streams.
- Record driver/track/sample address ranges and transfer sizes with exact evidence.
- Validate authored command ordering, hardware timing, and sample paging; the synthetic source-level reset/reinitialization path is now checked above.
- Compare PCM only from an exact ROM and documented deterministic input/replay.

Do not infer missing sound data from labels or claim audio parity from a successful emulator build.


## Song request, header validation, and sample preparation

The pinned host source traces the music path beyond the generic port protocol:

- Text command `$B887` reads a song byte and compares it with `WRAM_UNK_7E099D`. On a difference, it stores the new byte, calls `$80:969F` (`Lufia2PrepareSongResource`), then restores field background layers. The cache field's game-facing meaning and authored song IDs are not supplied by this path.
- `Lufia2PrepareSongResource` calls `$80:941A` (`Lufia2LoadSong`). If the loader returns with carry clear, it sends driver mode 7. The separate `$80:93FE` play wrapper calls the same loader and, on carry clear, sends mode 2 to start playback.
- The loader rejects an input A value at or above 100. It sets a source pointer at `$7E:2020`, decompresses a resource into the music header staging region, and checks the 16-bit word at header offset `+2` for `$3253`; mismatch returns with carry set. Header byte `+1A` selects two source branches that write upload-mode state and issue driver requests. This records the byte and branch only; its authored semantics and values remain unresolved.
- `tools/music_song_id_gate_test.c` executes `Lufia2LoadSong` at IDs 99, 100 and `$FF`. The two setup children at `$809528/$8095D2` run before the range check for all three. ID 99 reaches the checkpoint at `$80942E`; the fixture deliberately unwinds there, before decompression. IDs 100 and `$FF` return at `$80944D` with carry set and do not reach the checkpoint or later header/sample/APU work. This tests the source gate boundary, not the validity of song 99 or any actual song table entry.
- Sample preparation scans at most 32 bytes in the music sample list. A clear high bit enters the fixed-resource pass, beginning resource IDs at `$20`; a high-bit entry or the 32-entry limit ends that pass. The later pass clears a 32-byte `$FF` cache, scans until `$FF`, masks each listed ID with `$7F`, searches the source lookup at `$9A34`, and conditionally sends a value from `$9A59` when it is absent from the cache. Exact lookup contents and the meaning of the high-bit/list classes are not asserted here.
- The song transfer then stages a source pointer at `$7E:2020` and destination `$4400`, sends the resource header through `$80:9911`, issues driver mode `$12`, and stores the APU port reply. `Lufia2PlaySong` later issues mode 2 only after successful loader return.

This is control-flow and source-data-contract evidence only. No ROM-backed song/sample list, SPC execution, handshake timing, or PCM output was validated.

## SPC pattern instrument command

The native `SpcProcessTrackEvents` parser handles `$F7` as a three-byte command: wait byte, instrument ID, then continue at the next pattern byte. The current `spc_pattern_command_test.c` fixture provides synthetic four-byte instrument records and records DSP writes. For an unmuted track, `$F7` stores the ID, loads tuning bytes, and writes source/ADSR registers; with `SPC_TRACK_MUTED_BY_EFFECT`, the parser still stores the new ID and advances, but skips the instrument load and leaves tuning/DSP registers unchanged. The same harness exercises `$FF` subcommands 0–30. Subcommand 0 stores echo delay without an immediate DSP write; 1 stores feedback and writes DSP `$0D`; 2 selects an eight-byte synthetic FIR preset and writes DSP `$0F,$1F,…,$7F`; 3/4 add/remove the current music voice and write `(music & owned) | effects` to DSP `$4D`. Subcommands 8–11 update ADSR1/ADSR2 with masked fields and nibble-swapped decay/sustain-level values; 12 stores the marker bit plus a five-bit envelope value in track state. Subcommands 13–15 scale whole/right/left echo volumes by master volume; 16 changes only the five-bit noise-clock field; 17/18 and 19/20 maintain noise and pitch-modulation voice masks with music-ownership filtering and effect-mask preservation. Commands 21–24 write tremolo/vibrato depth and speed bytes; 25–27 set/clear track-channel inversion bits; 28–30 set/clear echo inversion bits; no-ops 5–7 consume their operands without changing the checked state. For subcommand values `$1F`, `$20`, and `$FF`, the parser skips `RunExtendedCommand` but still consumes the three-byte command and subsequent wait; tests confirm the covered echo/flag/DSP state remains unchanged. Disabled native command bytes `$F5` and `$F8–$FA` are separately modeled by the source default as one-byte advances; tests check that parsing then reaches the next wait without mutating the sampled extended-command state. The focused harness passes 1,087 checks across `$F7`, these extended commands, cursor movement, and wait state. Its 256-case pan addition feeds each `$F2` operand through the native parser, then calls `SpcWriteVolumes` and checks both stereo DSP channel bytes and the following wait cursor. A second 256-case route feeds every `$F1` volume byte through the parser, `SpcUpdateTrackVolume`, music fade, and centered DSP output, checking the stored raw volume, mixed volume, cursor/wait, and final channel bytes. These are composed parser-to-output source tests with synthetic operands and fixed settings; authored stream usage is unverified. Instrument/preset records and pattern bytes are synthetic; authored stream reachability and audible output remain unverified.

## Sample cache clear and reverse lookup

`src/system/music.c` keeps a 32-byte cache at WRAM `$7E:2000`. In the normal 8-bit-A/16-bit-X path, `MusicClearSampleCache` starts at slot 31 and `Lufia2MusicClearSampleSlots` writes `$FF` down through slot 0; the decrement wraps to `$FFFF`, which ends the loop. The DP sample count is separately cleared to zero.

When the sample-list pass finds a resource value in the lookup table, `Lufia2MusicFindSample` scans cache slots from 31 down to 0. A match therefore selects the highest-numbered matching slot, which is the latest occurrence if insertion has proceeded from low to high slots. A miss returns slot `$FFFF` and retains the final slot-0 value in its result. The caller interprets the helper's `found` result as the zero flag and its miss as negative, then inserts the uncached value at the count index. This report does not establish exact source lookup values or prove any particular sample reaches the `$FF` edge case.

`tools/music_sample_cache_test.c` now uses synthetic cache data to test each clear start slot 0–31, every slot's expected clear/preserve result, and surrounding-byte preservation. It also tests `Lufia2MusicFindSample` for every search start slot 0–31 and every byte value 0–255 against a reference descending scan, while retaining duplicate preference, slot-zero lookup, miss wrap, and `$FF` equality cases. Strict C11 warnings-as-errors build and execution passed 9,351 checks. This exhausts helper byte/start domains but does not validate authored sample lists, SPC behavior, or audio output.

## Sound command producer and entry-point inventory

The shared `$80:953B` command helper has several distinct source-level inputs. A whole-source search of the pinned decompilation finds these paths:

| Entry path | Input to `$80:953B` | Additional behavior | Evidence boundary |
| --- | --- | --- | --- |
| Field event immediate-sound handler `$80:D2BB` | One byte read from the event stream by `$80:E8B9` | `Lufia2SendImmediateSound` suppresses dispatch when map-flags bit `$02` is set; after a dispatched request it clears `$7E:17AC` | The enum value is a handler address, not a decoded script opcode ID. Details are in the [field sound report](event-immediate-sound-command-path.md). |
| Text system command `$80:B8BD` | One byte read from the text stream at `$80:B8BF` | Routes through `$84:8775`; it calls the immediate-sound gate, so the same map-flags behavior applies | The command handler address and operand source are known; text contents and audible ID meanings are not. |
| Battle effect wrapper `$81:9E13` | Byte loaded through the 24-bit pointer in direct-page `$C3..$C5` | Preserves Y across the child call, then increments the DP pointer by one in 16-bit mode | No direct C caller of this public wrapper was found in the pinned source search; actual script/runtime reachability is open. |
| World-map wrapper `$86:D378` | Existing A value at wrapper entry | Calls `$80:953B` and checks the world-scene state on return; it does not fetch or rewrite a byte itself | Eleven source call sites are listed below. Parent-scene selection and retail occurrence remain unverified. |

The shared command routine accepts only A values below `$8F`; accepted values go to `$2140`, followed by mode 4 on `$2142/$2143` and the reply wait. This joins several producer contracts to the same hardware boundary without assigning a semantic name to any byte or implying the wrappers are all used in authored game data. The search covered C source and public headers at the pinned revisions. It cannot rule out indirect dispatch, assembly-only callers, or runtime table references. No ROM-backed script or SPC run was available.

### World-map wrapper call sites

A source-wide search for the target address `0x86d378u` finds 11 child-call sites in the pinned decompilation. Each has an immediately preceding `OpLoadA` or named sound constant; because each value is below `$8F`, the shared helper's source gate takes the port-send path:

| Caller site | A value at wrapper entry | Source file |
| --- | ---: | --- |
| `$86:B26E` | `$74` | `world_scene_timed_windows.c` |
| `$86:B2E3` | `$73` | `world_scene_timed_windows.c` |
| `$86:B34C` | `$2C` | `world_scene_timed_windows.c` |
| `$86:B965` | `$6B` | `world_scene_motion.c` |
| `$86:B9DE` | `$53` | `world_scene_motion.c` |
| `$86:BAF6` | `$8E` | `world_scene_motion.c` |
| `$86:B7F3` | `$8E` | `world_scene_window_frames.c` |
| `$86:9B3A` | `$81` | `world_scene.c` |
| `$86:9B73` | `$74` | `world_scene.c` |
| `$86:B0C4` | `$8E` (`GROUP_SCENE_WINDOW_SOUND`) | `world_scene_group_windows.c` |
| `$86:B102` | `$2B` (`GROUP_SCENE_WINDOW_FINAL_SOUND`) | `world_scene_group_windows.c` |

Reproduce the table from the archive root with `python3 projects/lufia2/tools/world_sound_wrapper_callsites.py`; its fixture check is `python3 -m unittest discover -s projects/lufia2/tools -p 'test_world_sound_wrapper_callsites.py' -v`. The scanner joins direct child calls to the nearest preceding `OpLoadA` in these world-source functions and resolves same-file named constants. A negative value in `a_value` marks an input it could not resolve and must not be interpreted as a sound ID.

These are source-level call contracts, not proof that each containing scene occurs in authored ROM data or that the byte is a named sound. The battle-effect wrapper `$81:9E13` remains different: no direct `0x819e13u` child target appears in `lib/lufia2-decomp/src`; the bridge registers the public entry, while native/guest reachability is still an open runtime question.

## CONFIG sound-setting dispatch

The normal CONFIG sound-option route is distinct from the bad left-table misdispatch to the spell sorter:

- In `$82:BF13` (`Lufia2MenuRunOptionsScreen`), the selected option row is dispatched through the inline table. Correct target `$82:BFAD` makes `ChangeOption` read `WRAM_UNK_7E0B54`, XOR it with `1`, and store the toggled byte.
- After that store, `$82:BFAD` calls `$80:9623` (`Lufia2SoundDriverWrite0D`) with the toggled value still in A. The helper writes A to `$2140`, writes driver mode `$0D` to `$2142` and mirrored `$2143`, then waits through child `$80:9A0A` before returning.
- The options routine refreshes its screen after the child returns. The low bit's exact user-facing label is not assigned here; the table supplies only a text pointer and the report avoids inferring the option's audible meaning.

This source route shows the intended sound-setting update and driver request. The erroneous MUSIC-left table target `$82:B3AD` bypasses this `ChangeOption` path when the correction is off. No original-ROM option interaction, SPC handshake, or audible result was tested in this workspace.

## Sample-list bounds and cache-count invariant

The list region begins at `$7E:2052` and is declared as 32 bytes. `MusicLoadSamples` keeps X in 16-bit mode and uses two bounded passes over that same region. The first pass begins at index 0 and sends each entry with bit 7 clear as a fixed resource, incrementing the resource ID from `$20`. It stops on the first high-bit entry or when X reaches 32. If X reaches 32 without seeing a high-bit entry, it returns after the fixed pass. Otherwise, the second pass starts on that high-bit entry, checks `$FF` before masking it, and increments X after each processed byte until `$FF` or index 32. Thus the source C loop does not need to read a 33rd list byte.

`tools/music_sample_list_bounds_test.c` includes the pinned source translation unit and executes `MusicLoadSamples` with a synthetic 32-entry all-high-bit list and with `$FF` at entry 0. The full-list case returns with X=32 and exactly 33 reads inside the list address window: the first-pass probe at entry 0 and the 32 second-pass entries. The instrumented bus observes no read at list index 32. The sentinel case performs two reads of entry 0 (one in each pass), returns with X=0, and reads no later list byte. Strict C11 warnings-as-errors build/run passes both cases. Lookup table entry 0 is synthetic zero, so this harness verifies list bounds/sentinel control flow only; it does not exercise a lookup match or authored data.

The second pass clears the cache to `$FF` and sets the direct-page count at `$58..$59` to zero. For each listed byte, it masks bit 7, searches the `$9A34` lookup, and only on a lookup match searches the cache. An uncached lookup value is written at `cache[count]`, count is incremented, and the sample upload helper is called; an already cached value causes no count change and no upload. Given the 32-entry input bound, unique insertions are at most 32, so the count cannot exceed the declared cache capacity on this traced path. The count occupies two bytes and is read into X as a 16-bit value. The routine runs M8/X16: it clears both count bytes separately, then increments only the low byte on a cache miss. With at most 32 entries, that low-byte increment cannot wrap and the high byte stays zero on this path.

The cache search checks all 32 entries rather than stopping at count. Since empty slots contain `$FF`, a lookup value of `$FF` would compare equal to the first empty slot and be treated as cached. The helper harness covers this comparison behavior, but the lookup table values and whether `$FF` can be a real sample-transfer value remain unavailable. This is a source-derived edge case, not evidence of an original-game defect.

Evidence: `src/system/music.c` (`MusicLoadSamples`, `MusicClearSampleCache`, `Lufia2MusicFindSample`) and `src/system/wram.h` (`WRAM_MUSIC_SAMPLE_CACHE`, `_COUNT`, `WRAM_MUSIC_SAMPLE_LIST`, `_COUNT`). The audit has not validated these rows against the exact ROM or observed a song load on SPC hardware/emulation.


## SPC note-event key-on and tie behavior

`SpcProcessTrackEvents` stores long note fields, applies transpose, updates volume, and then enters `SoundNote`. Positive gate time queues a key-on for an enabled, unmuted music track; `StartTrackNote` copies length and gate into the two countdown fields. The short-note path reuses the previous length, gate, and velocity. `SoundNote` suppresses a repeated key-on when the previous note matches the new note and the prior track gate is still nonzero; a different pitch queues a new key-on. Effect-muted tracks still update timing but skip pitch/key-on work. `spc_pattern_note_test.c` now has 12 checks, including these four cases with synthetic pitch-table/tune data. A three-tick `SpcMusicTick` route starts duration 4/gate 2, keeps key-on through the first two ticks, then emits DSP `$5C` key-off as the gate reaches zero while duration remains 2; the parser also advances to and stores the next wait. This confirms source control flow only, not authored song reachability or audible parity.


## SPC percussion note lookup

For an unmuted track with `SPC_TRACK_PERCUSSION` and nonzero gate time, `PlayPercussion` queues key-on before scanning the zero-terminated note list at `$3C10`. On a match it reads pitch-low/high, pan, and instrument from the four parallel tables beginning at `$3C1A`, `$3C23`, `$3C2C`, and `$3C35`, installs the instrument through `SpcSetInstrument`, and starts duration/gate timing. This direct DSP/tuning load does not update `tracks.instrument`. If the list reaches note 0 without a match, the queued key-on remains, but the function returns without starting timing or replacing the prior pitch/pan/instrument. These source-order effects are tested with synthetic table bytes in the 17-check note harness; real percussion table entries and authored note usage remain unverified.


## SPC volume fade, channel inversion and effect-track output

`SpcWriteVolumes` filters inactive/effect-muted tracks before per-voice DSP writes, applies `music_fade` to music tracks but not effect tracks, then performs pan and (in stereo mode) per-channel two’s-complement inversion. Echo channels receive the fade separately and their inversion flags are also ignored in mono mode. The synthetic output harness exercises positive/negative tremolo offsets and the positive branch’s byte semantics: after addition is narrowed to 8 bits, a high bit causes `$7F` clamp, but a high mathematical sum that wraps to a low-bit byte falls through without saturation. It checks an example of each path. The volume harness also checks takeover routing: while music track 0 is effect-muted, track 8 writes the shared DSP voice’s volume without music fade; after return, track 0 writes it with music fade restored. These arithmetic/dispatch cases do not establish the authored mix, runtime track overlap, or PCM parity.

The volume harness now also executes `SpcUpdateTrackVolume`. It narrows `(raw << 1) | 1` to a byte for both velocity and track volume, selects `music_volume` for tracks 0–7 and `effect_volume` for tracks 8–15, then performs two high-byte products: `(velocity * group) >> 8`, followed by `(volume * scaled_velocity) >> 8`. Synthetic cases cover a music track, an effect track, and byte wrap from raw `$80` to oddified value `$01`. It also exercises all 256 byte pan positions through `SpcWriteVolumes` at levels `$00`, `$01`, `$7F`, `$80`, and `$FF`, checking both DSP channel bytes (1,280 pan assertions). The harness exhausts all 65,536 raw velocity/group byte pairs at raw track volume `$FF`, then all 256 raw track-volume bytes at a fixed velocity/group pair. Focused volume checks pass 67,089; the aggregate suite passes 182 C programs. This checks source arithmetic only; settings and track values from the retail ROM remain unverified.


## SPC modulation oscillator state

`SpcEffectsTick` calls `SpcUpdateModulation` before pitch and volume output. For each track with nonzero `vibrato_amount`, `StepOscillator` performs an 8-bit `carry + speed`, saves bit 0 as the next carry, increments phase by the remaining seven bits with byte wrap, reads the sine byte at `phase & $7F`, multiplies by depth and takes the high product byte; phase bit 7 supplies sign-magnitude polarity. Vibrato steps first; tremolo steps only when `tremolo_depth != 0`. A zero vibrato amount skips both oscillator states. The nine-check pitch/output harness now includes a positive carry plus sign-phase crossing, tremolo phase wrap, depth suppression and amount suppression using synthetic sine-table bytes. Positive pitch vibrato is also checked at 16-bit overflow; the scaled pitch is already nibble-cleared before vibrato, so vibrato can produce nonzero low pitch bits. Original sine table values and musical period/amplitude are still unverified.


## SPC effect takeover pitch routing

`SpcWritePitches` first computes output pitch for active, non-muted tracks, including effect tracks 8–15. Its DSP pass addresses only voices 0–7: a music voice muted by an effect selects the corresponding effect track at `voice + 8`; otherwise an active music track selects itself, and an inactive/unmuted voice is skipped. The pitch harness verifies synthetic takeover of DSP voice 0 by effect track 8 and return to music track 0 after its effect-muted flag clears. It exhausts all 65,536 input pitches at scales `$00`, `$01`, `$7F`, `$80`, `$81`, and `$FF`, then tests all 256 scale bytes at eight pitch boundaries (395,264 scale/pitch checks). It also tests all 65,536 vibrato byte-pairs at five scaled pitch boundaries (327,680 cases), including sign selection and 16-bit addition/subtraction wrap. The oscillator test now exhausts all 256 phases × 256 speeds × both carry states at depth `$D7`, and all 256 phases × 256 depths at zero speed (196,608 oscillator cases total). The focused pitch harness passes 919,564 checks total. The effect output buffer and shared voice registers are source-tested; real effect/music overlap timing and authored pitch values remain unverified.
