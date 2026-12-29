# Audio SPC command and data paths

This note records the bounded host/APU analysis carried from prior project work. It describes source architecture, not a complete Lufia II soundtrack or sound-data extraction.

## Confirmed architecture described by the source notes

- The 65816-side sound command/request/upload layer is separate from the SPC driver execution model.
- The host and SPC communicate through the SPC I/O ports. Host-side upload code transfers driver/data to ARAM; command requests and driver handling are a separate step.
- Sample transfer uses a header plus block data. The memory map and track/data split are documented in the decomp project's `SPC_DRIVER.md`.
- The host-side DSP boundary is distinct from the SPC driver and sample data. Renderer-side PCM output is not itself proof of original sample or track completeness.

## Validation caveat

The upstream SPC driver document describes extensive tests, but earlier inspection found the referenced test harness `lib/lufia2-decomp/tests/test_resource_cli.py` missing from this checkout. Historical build notes therefore distinguish successful compilation from unavailable test execution. No exact ROM/audio payload or PCM comparison was available in the current workspace.

## Open work

- Reconfirm source locations for each command, upload, sample-header, and ARAM path at the pinned revisions.
- Inventory all original sound request IDs and their callers from ROM-backed data.
- Record driver/track/sample address ranges and transfer sizes with exact evidence.
- Validate command ordering, timing, port handshakes, sample paging, and reset/reinitialization.
- Compare PCM only from an exact ROM and documented deterministic input/replay.

Do not infer missing sound data from labels or claim audio parity from a successful emulator build.
