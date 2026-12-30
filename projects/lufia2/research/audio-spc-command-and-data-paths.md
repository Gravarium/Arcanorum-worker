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

## Validation caveat

The pinned `SPC_DRIVER.md` describes an `tests/spc_driver` comparison suite from the game repository, but a whole-checkout file search found no such harness here, and this checkout registers no SPC-specific CTest. A separate synthetic harness now exercises the public sound header/payload progress helpers over a fake 24-bit bus; 12 checks pass for cursor/count progression, bank wrap, pair thresholds, and sequence-byte wrap. It does not test the SPC driver handshake, uploaded code/data, or PCM. The exact ROM/audio payload remains unavailable in this workspace.

## Open work

- Reconfirm source locations for each command, upload, sample-header, and ARAM path at the pinned revisions.
- Inventory all original sound request IDs and their callers from ROM-backed data.
- Record driver/track/sample address ranges and transfer sizes with exact evidence.
- Validate command ordering, timing, port handshakes, sample paging, and reset/reinitialization.
- Compare PCM only from an exact ROM and documented deterministic input/replay.

Do not infer missing sound data from labels or claim audio parity from a successful emulator build.


## Song request, header validation, and sample preparation

The pinned host source traces the music path beyond the generic port protocol:

- Text command `$B887` reads a song byte and compares it with `WRAM_UNK_7E099D`. On a difference, it stores the new byte, calls `$80:969F` (`Lufia2PrepareSongResource`), then restores field background layers. The cache field's game-facing meaning and authored song IDs are not supplied by this path.
- `Lufia2PrepareSongResource` calls `$80:941A` (`Lufia2LoadSong`). If the loader returns with carry clear, it sends driver mode 7. The separate `$80:93FE` play wrapper calls the same loader and, on carry clear, sends mode 2 to start playback.
- The loader rejects an input A value at or above 100. It sets a source pointer at `$7E:2020`, decompresses a resource into the music header staging region, and checks the 16-bit word at header offset `+2` for `$3253`; mismatch returns with carry set. Header byte `+1A` selects two source branches that write upload-mode state and issue driver requests. This records the byte and branch only; its authored semantics and values remain unresolved.
- Sample preparation scans at most 32 bytes in the music sample list. A clear high bit enters the fixed-resource pass, beginning resource IDs at `$20`; a high-bit entry or the 32-entry limit ends that pass. The later pass clears a 32-byte `$FF` cache, scans until `$FF`, masks each listed ID with `$7F`, searches the source lookup at `$9A34`, and conditionally sends a value from `$9A59` when it is absent from the cache. Exact lookup contents and the meaning of the high-bit/list classes are not asserted here.
- The song transfer then stages a source pointer at `$7E:2020` and destination `$4400`, sends the resource header through `$80:9911`, issues driver mode `$12`, and stores the APU port reply. `Lufia2PlaySong` later issues mode 2 only after successful loader return.

This is control-flow and source-data-contract evidence only. No ROM-backed song/sample list, SPC execution, handshake timing, or PCM output was validated.

## Sample cache clear and reverse lookup

`src/system/music.c` keeps a 32-byte cache at WRAM `$7E:2000`. In the normal 8-bit-A/16-bit-X path, `MusicClearSampleCache` starts at slot 31 and `Lufia2MusicClearSampleSlots` writes `$FF` down through slot 0; the decrement wraps to `$FFFF`, which ends the loop. The DP sample count is separately cleared to zero.

When the sample-list pass finds a resource value in the lookup table, `Lufia2MusicFindSample` scans cache slots from 31 down to 0. A match therefore selects the highest-numbered matching slot, which is the latest occurrence if insertion has proceeded from low to high slots. A miss returns slot `$FFFF` and retains the final slot-0 value in its result. The caller interprets the helper's `found` result as the zero flag and its miss as negative, then inserts the uncached value at the count index. This report does not establish exact source lookup values or prove any particular sample reaches the `$FF` edge case.

`tools/music_sample_cache_test.c` uses synthetic cache data to test all 32 clear writes and surrounding-byte preservation, duplicate preference, slot-zero lookup, miss wrap, and comparison with `$FF`. Strict C11 warnings-as-errors build and execution passed 39 checks. The test verifies helper behavior only; it is not ROM/audio validation.
