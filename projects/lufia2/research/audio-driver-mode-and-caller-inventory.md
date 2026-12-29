# Audio driver mode and caller inventory

## Scope and evidence

This inventory follows the pinned host-side 65816 reconstruction at root commit `8c0c315d036ce38f48c18c1c766c78c7082e180b`, especially `lib/lufia2-decomp/src/system/sound_commands.c`, `sound_driver.c`, `sound_queue.c`, `sound_tables.c`, `sound_transfer.c`, and `sound_upload.c`. It records the byte placed on the two mode ports, adjacent data-port operations, and whether the caller waits through `$80:9A0A`.

The values below are **host-side request bytes and wrapper behavior**. They do not identify the SPC driver's internal opcode meanings. Names such as `Read18` or `Write0A` describe the host wrapper's observed port action only. Exact original ROM bytes, SPC state transitions, and sound output were not run or compared in this pass.

## Port writer

`Lufia2WriteSoundDriverMode` saves status, forces an 8-bit accumulator, writes A to `$2142` and `$2143`, then restores status. Callers commonly place a payload on `$2140` first; the parameter pair `$2140/$2141` is used by the `$1A/$1B` wrappers. Most request wrappers call `$80:9A0A` after writing the mode. `$1A` is the documented exception in this set: its wrapper sends the mode without that wait. This is a source-call contract, not proof of driver acknowledgment semantics.

## Mode/caller matrix

| Mode byte | Host-side call path / observed neighboring work | Wait after mode write? |
| --- | --- | --- |
| `$02` | `Lufia2PlaySong`, after successful song-resource load | yes |
| `$03` | `Lufia2SoundDriverRequest03`, in queued-sound processing | yes |
| `$04` | Generic checked sound command; also queued command path | yes |
| `$05` | Bare request wrapper; no `$2140` write in the wrapper | yes |
| `$07` | `Lufia2PrepareSongResource`, after successful load | yes |
| `$08` | `Lufia2SoundDriverRead08`; waits, then reads `$2140` | yes |
| `$09` | Writes A to `$2140`, then requests mode | yes |
| `$0A` | Writes A to `$2140`, then requests mode | yes |
| `$0C` | Writes A to `$2140`, then requests mode | yes |
| `$0D` | Writes A to `$2140`, then requests mode | yes |
| `$0F` | Request followed by byte read from `$2140` | yes |
| `$10` | Writes bitwise complement of A to `$2140`, then requests mode | yes |
| `$11` | Resource-loading substep; callers stage a resource value on `$2140` | yes |
| `$12` | Song/header and queued-resource paths; follows staged data/pointer work | yes |
| `$13` | Resource-loading substep; caller transfers a reply byte through `$2140` | yes |
| `$14` | Queued sound/resource path | yes |
| `$15` | Bare request wrapper; no `$2140` write in the wrapper | yes |
| `$16` | Queued sound/resource path | yes |
| `$17` | Queued upload chunk path; source cursor/length set before transfer | yes, before payload loop |
| `$18` | Request followed by absolute read from `$2140` | yes |
| `$19` | Sound-resource lookup/load begins after resource ID is placed on `$2140` | yes |
| `$1A` | Places A on `$2140` and X low byte on `$2141` unless inhibit flag is set | no |
| `$1B` | Places A on `$2140` and X low byte on `$2141` | yes |
| `$1D` | Queued sound/resource path | yes |
| `$1E` | Request followed by byte read from `$2140` | yes |
| `$1F` | Parameter command: A is written to `$2140` | yes |
| `$20` | Parameter command: A is written to `$2140` | yes |
| `$21` | Parameter command: A is written to `$2140` | yes |

The matrix lists modes found in these pinned host-side call paths. It is not a closed enumeration of every possible SPC request byte: raw data, table-driven values, or other source files may add routes, and only source-defined call sites were inspected here.

## SPC-side command join

The pinned `lib/lufia2-decomp/docs/SPC_DRIVER.md` and `src/spc/spc_driver.c` supply the other half of the protocol: the SPC reads the command from its port, dispatches values `$01..$21`, and reads/writes arguments through ports corresponding to host `$2140/$2141`. The joined meanings below are repository-documented SPC behavior plus the matching source switch cases; they are not independently replayed against a ROM in this workspace.

| Mode | SPC-side operation documented in the pinned driver | Join note |
| --- | --- | --- |
| `$01` | Upload a block to the address in the port word | No named host wrapper found in the enumerated mode call sites; boot upload uses a separate transfer path. |
| `$02` | Start the song image staged at `$4400` | Host `Lufia2PlaySong` sends this after successful load. |
| `$03` | Stop music, leaving effects active | Host request wrapper has no data-port write. |
| `$04` | Start a sound effect identified by the argument byte | Host command path writes the command/effect ID before requesting it. |
| `$05` | Stop all effects | Host request wrapper has no data-port write. |
| `$06` | Begin fade out | No named host wrapper found in the enumerated mode call sites. |
| `$07` | Start the song with fade-in | Host prepare path sends it after a successful resource load; the driver also starts song playback here. |
| `$08` | Report pattern progress and keyed-voice mask | SPC writes progress to `$2140` and the keyed-voice mask to `$2141`; this host wrapper reads `$2140`. |
| `$09` | Set master volume from argument byte | Host writes A to `$2140` first. |
| `$0A` | Set fade step using `256 / frames` | Host writes A to `$2140`; driver division edge behavior is documented separately in `SPC_DRIVER.md`. |
| `$0B` | Set music group volume | No named host wrapper found in the enumerated mode call sites. |
| `$0C` | Set effect group volume | Host writes A to `$2140` first. |
| `$0D` | Set output options, including mono mode | Host writes A to `$2140` first. |
| `$0E` | Reset DSP | No named host wrapper found in the enumerated mode call sites. |
| `$0F` | Report driver status | Host request wrapper reads `$2140`. |
| `$10` | Set enabled music-voice mask | Host `WriteComplement10` sends `~A` on `$2140`; it does not send A unchanged. |
| `$11` | Set sample-allocation end from a port word | Used in resource/table initialization and load paths; exact caller argument bytes remain data-dependent. |
| `$12` | Report sample-allocation end in two bytes | Used in queued/sample-resource handling; caller stores the returned port value. |
| `$13` | Select instrument slot | Used in table initialization and resource loading; host stages an argument on `$2140`. |
| `$14` | Receive sample header and sample data | Used by the queued sound/resource path. |
| `$15` | Toggle double tempo | Host wrapper has no data-port write. |
| `$16` | Set upload cursor from a port word | Used by queued transfer logic before a later block upload. |
| `$17` | Receive a block at the upload cursor | Host sends this before the paired-byte upload and reply sequence. |
| `$18` | Report output options | Host wrapper reads `$2140` with an absolute read. |
| `$19` | Stop one effect group selected by the argument | Host resource-load path writes its A argument before sending this mode; do not infer from the C wrapper name that `$19` loads a resource. |
| `$1A` | Set a music track's volume; no handshake | Host sends value in `$2140`, track index in `$2141`; matches the driver's no-handshake path. |
| `$1B` | Set an effect track's volume | Host sends value in `$2140`, effect-track index in `$2141`; SPC adds 8 to select the effect track. |
| `$1C` | Write two bytes at the upload cursor, then advance it | No named host wrapper found in the enumerated mode call sites. |
| `$1D` | Receive a sample header only | Used in the queued/resource path before setting the instrument slot and transferring sample content. |
| `$1E` | Report keyed voices | Host wrapper reads `$2140`. |
| `$1F` | Set echo filter preset | Host writes A to `$2140`. |
| `$20` | Set echo feedback | Host writes A to `$2140`. |
| `$21` | Set echo volume | Host writes A to `$2140`. |

The preceding host matrix omits `$06`, `$0B`, `$0E`, and `$1C` because no named request wrapper for those command values was found in the host sound modules searched. `$01` is likewise not in that wrapper inventory, although the SPC driver documents its block-upload command and the host has separate boot/resource transfer helpers. This is a distinction between the SPC command set and observed host call sites, not evidence that a command is unreachable everywhere.

### Cross-check boundaries

- The host writer's `$2142/$2143` pair corresponds to SPC command/check ports; the command is processed when the value is nonzero and the mirrored check port agrees. A no-handshake command such as `$1A` is intentionally rerun while the command remains posted.
- The command enum in `spc_driver.c` explicitly names every value `$01..$21`. The driver switch implements these dispatch cases, and `SPC_DRIVER.md` records their ARAM entry points and labels as verified within the upstream driver's own test method.
- The upstream driver documentation describes side-by-side reference-core tests for handshake, commands, effects, and songs. This archive did not rerun that suite, and the ROM was not mounted here. “Verified” above therefore means verified by the pinned project's driver documentation/source record, not independently verified in this audit turn.
- Command `$19` is a source-name trap: the host function `Lufia2LoadSoundResource` calls SPC command `$19`, whose driver behavior is **stop one effect group**. The host function name does not override the SPC command's documented semantics; its later `$13/$11` requests perform distinct instrument/sample setup steps.

## `$14` sample upload handshake, joined across both CPUs

The host `Lufia2UploadSoundResourceSlot` path and SPC `RunCommand(COMMAND_UPLOAD_SAMPLE)` line up as one state machine. This is a source-level join of the pinned host C and pinned SPC driver C:

1. **Request and initial acknowledgment.** The host posts `$14` on `$2142/$2143`. The SPC queues `ACK → RECEIVE_SAMPLE_HEADER → ACK → RECEIVE_AT_TRANSFER_CURSOR → ACK`. `Acknowledge` writes `$CD` to `$2142` and `$EF` to `$2143`, then waits for the host to clear both ports. The host's common reply routine waits for both values and clears them.
2. **Eight-byte sample header.** `Lufia2SendSoundResourceHeader` reads eight bytes from the sound-header source. For each, the host writes the byte to `$2140`, writes a descending count `8..1` to `$2142`, then waits for `$2142 == count | $80`. The SPC accepts only the expected count and replies with that high-bit acknowledgment. Header bytes 0–3 form 16-bit sample length and loop offset (little-endian); bytes 4–7 populate one four-byte instrument record at `$08D2 + instrument_offset`.
3. **Directory and sample allocation update.** After all eight bytes, the SPC selects a sample-directory entry using `instrument_offset >> 2`, writes its start and loop addresses, advances sample allocation by the 16-bit length, increments the instrument offset by four, and records the sample start as the transfer cursor. The host then posts `$FF` on `$2142` as the sample-header terminator. The queued common acknowledgment separates this header phase from the payload phase.
4. **Two-byte payload.** The host marks payload start with `$FF` on `$2142`, then sends each pair on `$2140/$2141` with a sequence byte on `$2142`. The SPC writes each pair to ARAM at transfer-cursor plus its 8-bit sequence counter, advances the cursor's high byte when that counter wraps, and replies with sequence `| $80`. The host advances sequence by two and stops after the payload length is exhausted.
5. **End marker and completion.** The host writes `$FF` to `$2143`. `ReceiveBlock` checks this port for the end marker before accepting more pairs; the following queued acknowledgment uses the `$CD/$EF` request/clear protocol.

This join explains why the `$14` mode is more than a generic “load sample” label: it establishes an instrument/sample record, allocates a directory entry, then consumes a separately sequenced data block. The eight header bytes and their described fields come from the pinned driver reconstruction. Actual USA-ROM header values, sample payloads, and real-hardware timing were not available or measured here. No instruction in this trace claims a cycle-exact handshake.

## Queued resource path: `$12 → $1D → $16 → $17`

The host sound queue uses a different, staged path from `$14`:

1. The pending resource-ID array is four bytes at WRAM `$0590..$0593`; `$FF` is empty. `FindQueuedSoundResource` scans from slot 0 upward and selects the first non-`$FF` entry. Queue order is therefore slot order in this source routine; table contents and callers that enqueue each ID are still separate questions.
2. `Lufia2BeginQueuedSoundResource` posts a transfer marker, saves the queued ID in direct-page `$54`, issues `$12`, and reads the SPC's 16-bit sample-allocation end from `$2140/$2141`. It then issues `$1D` to define a sample header without immediately transferring its sample block.
3. The queued ID is passed to the host header-source routine `$80:98A5`, which sends the same eight-byte sample header and waits for the SPC's acknowledgment. The host then publishes the source bank, source cursor, and 16-bit source length in the sound-upload WRAM fields. The concrete pointer/length values depend on resource table data not available in this report.
4. The destination address saved from command `$12` is written back as a 16-bit port word before command `$16`, setting the SPC upload cursor. The host marks transfer state pending, then the update path sends a block with `$17`, whose SPC step writes into the current upload cursor.
5. A chunk uses at most `$100` bytes when the source length has a nonzero high byte; otherwise its 16-bit low-byte remainder is used. Pair traffic follows the `$2140/$2141/$2142` protocol described above. After a chunk completes the source cursor is updated, the high-byte length state is decremented, and a later queue update can send another chunk. The source path does not show a single whole-resource buffer transfer.
6. When the current transfer is no longer pending, the update routine scans for the next queue ID. If no queued ID is started and a deferred sound command is present, it clears transfer state and sends that command through mode `$04` after upload completion.
7. The source producer is now identified: `Lufia2PlaySoundResource` calls `Lufia2LoadSoundResource`; the latter accepts resource IDs below `$8F`, sends `$19` with the ID, reads a pointer from `$9A62 + 2*ID`, then copies bytes from that bank-$80 list into `$0590+Y` until it encounters `$FF`. Startup initializes all four queue bytes to `$FF` and the deferred command to `$FF`.

The host and SPC maintain distinct cursors: the host source cursor/bank/length live in WRAM fields, while the SPC destination cursor is its upload cursor in ARAM. `$12` obtains the SPC's sample-allocation end, `$1D` consumes header metadata, `$16` sets the destination cursor, and `$17` streams payload bytes. The queue producer's copy loop has no explicit four-entry bound even though the consumer scans four slots; without the pointer-list contents, do not infer that every referenced list is at most four IDs or claim behavior for a longer list. Concrete resource mappings, partial/failure cases, and timing against original hardware remain open.

## Related transfer facts

- The resource loader uses a table at `$80:9A62`, applies the `$8F` resource-ID limit, and treats `$FF` as a terminator. It issues modes `$19`, `$13`, and `$11` on its path. These are control-flow observations; no resource table contents were decoded in this report.
- The queued sound worker issues `$12`, `$1D`, `$16`, `$04`, and `$14` in separate branches. The branch labels do not establish the SPC-side meaning of those bytes.
- The upload chunk routine issues `$17`, waits for a nonzero reply at `$2143`, sends paired bytes with sequence state, then writes `$FF` to `$2143` as the transfer marker and waits again. This is covered in more detail by [the audio data-path report](audio-spc-command-and-data-paths.md).
- The driver signature check compares the 16-bit value `$BBAA` at `$2140`. That source-side signature check does not establish that the currently staged data is the correct USA game's sound driver.

## Known gaps

1. No exact US ROM was mounted for byte-level comparison or SPC trace capture.
2. No mapping from request byte to driver-side behavior is asserted without the SPC implementation and its matching data.
3. There is no measured acknowledgment timing, sound queue replay, track/sample inventory, or PCM equivalence result here.
4. Build and runtime verification were not run for this documentation-only pass.

Continue by tracing the SPC-side handler for each observed request byte and joining only verified callers to authored resource records. Keep host wrapper labels and driver semantics in separate columns until those joins are proven.
