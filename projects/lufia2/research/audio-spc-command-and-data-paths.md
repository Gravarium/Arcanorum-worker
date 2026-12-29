# Audio and SPC command/data paths

## Evidence scope

This report follows Cellenseres/Lufia2Decomp at 91041650eadc44c80801a24eca026ecf43689590, nested under Cellenseres/Lufia2SNESRecomp at 8c0c315d036ce38f48c18c1c766c78c7082e180b. It traces selected 65816-side sound transport/resource paths in src/system/sound_driver.c and the reconstructed SPC driver in src/spc/. It does not contain ROM song, sample or effect payloads and does not claim bit-exact audio output.

## Three separate layers

1. The game CPU-side command and upload code writes SNES sound ports, waits for replies and copies sound resources into an output buffer. Examples include Lufia2SoundDriverRequest05, Read1E, Read0F, Write0C/0D, Read18, Write09 and Request15 at bank $80:$95xx-$96xx.
2. The SPC-side C model in src/spc/ implements the program uploaded to the SPC-700. The pinned documentation identifies its 4 KB program image at $90:C000, load blocks $0300 and $09D2, and entry offset $0300. The model stores state in the original ARAM layout and processes command/timer events until a polling condition is unmet.
3. The S-DSP and host audio backends produce the rendered signal. SPC driver equivalence does not by itself prove the host DSP or final PCM output is equivalent.

## CPU port protocol and resource transfer

Verified from sound_driver.c and spc_driver.c: the CPU command wrapper writes optional data first, then sends a command through the sound-driver mode routine, then waits through $80:9A0A when that request requires a reply. The SPC model reads command port index 2 and command-check port index 3; it treats a request as posted only when the nonzero values match. Its dispatcher queues multi-step transfers and returns at explicit wait states instead of busy-spinning the host.

Observed command families include song start/stop and fade, status/progress reads, master/music/effect volume, output options, DSP reset, music voice enable, sample allocation end, instrument-slot selection, sample upload, tempo toggle, upload cursor, block upload, output-options readback, effect stop and per-track volume. The exact numeric command assignments are in the pinned source's command enum; the examples below are independently cross-checked from the wrapper call sites rather than reconstructed from asset data.

Lufia2LoadSoundResource at $80:957D sends command $19 with the resource ID, indexes the sound-resource pointer table, stops at the $FF sentinel, sends command $13 with a selected value and command $11 for transfer setup, then copies bytes from the selected resource into WRAM_SOUND_RESOURCE_OUTPUT until the sentinel. Lufia2PrepareSongResource first calls the resource preparation path at $80:941A and conditionally sends mode $07. These paths prove resource lookup/copy and command ordering, not the contents or meaning of every table entry.

On the SPC side, sample upload is a sequence of acknowledgement, sample header, acknowledgement, block data and acknowledgement. Header transfer reads sample length, loop offset and instrument-record bytes; it updates the sample directory and allocation cursor. Generic block transfer writes two bytes per handshake and advances the upload cursor with 8-bit index wrap handled in the high byte.

## SPC runtime state and track behavior

The source documentation maps ARAM regions for driver variables, sample directory, sixteen track records, global volume/echo/fade/tempo settings, instrument records, effect offsets/groups, percussion mapping and pitch/sine tables. Music uses tracks 0-7 and effects tracks 8-15; an effect track uses its corresponding DSP voice and temporarily marks the corresponding music track muted by effect.

Lufia2SpcDriverRun processes pending transfer/reset/start steps before the main loop. The main loop advances music from tempo-timer ticks and effects from effect-timer ticks, then processes a posted CPU command. Startup queues DSP reset, startup completion and an acknowledgement. The execution model therefore depends on both port writes and timer events; a frame-only call schedule is equivalent only under the conditions described by the pinned SPC_DRIVER.md.

## Data and verification limits

The pinned SPC_DRIVER.md states that its SPC tests compare a reference SPC-700 execution against the rebuild across startup, instrument headers, CPU commands, all 143 effects and the 63 songs, plus generated sequences. However, the current Lufia2SNESRecomp checkout does not contain the referenced tests/spc_driver harness, and its root CTest configuration registers zero tests. Treat the extensive test description as an upstream documentation claim, not a result reproduced in this workspace.

The local generated USA program listing is documented as code-only, with graphics, text, map and sound payloads zero-filled. No .sfc or .smc ROM was present in the workspace during this audit. Consequently this work did not inspect actual song/sample/effect table bytes, run the SPC comparison harness or verify PCM output.

## Evidence labels and open work

- Verified in pinned source: CPU-side command/request order at selected wrappers; command-port equality gate; queued SPC transfer/reset/start steps; sample header and block upload arithmetic; source-documented ARAM regions and track split.
- Documented but not reproduced here: broad SPC reference-comparison scenarios described by SPC_DRIVER.md.
- Unknown: actual ROM audio payloads and tables; exact audio behavior over every game path; S-DSP host equivalence and final PCM matching; whether the documented external SPC test harness can be recovered for this pinned checkout.

Next useful step: recover the test harness and authorized data-bearing ROM image, then compare the existing sound resource lookup and SPC model with reproducible fixtures without copying audio payloads into the archive.