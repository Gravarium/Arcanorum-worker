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
