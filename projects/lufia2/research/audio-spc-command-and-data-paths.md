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
