# ROM image availability and checksum check

## Finding

There is no mounted `.sfc` or `.smc` file under `/workspace`. A build-generated image is present inside the pinned upstream build directory:

`upstream/Lufia2SNESRecomp/build/audit-linux/generated/program/usa.bin`

Observed file facts:

| Property | Value |
|---|---|
| File size | 2,621,440 bytes (`0x280000`) |
| `file` identification | Super NES ROM image, LoROM, FastROM; title field says `Lufia II(Estpolis II)` (USA) |
| SHA-256 | `977d95faa962a2389ba9c958078a9014b3f06a96601894e4497acac27ce50b92` |
| L2RD v6 embedded ROM reference | `7c34ecb16c10f551120ed7b86cfbc947042f479b52ee74bb3c40e92fdd192b3a` |
| Reference match | **No** |

The checked-in L2RD asset itself remains SHA-256 `e670e56c7403da2d89221a925150cd097090ce9dbd204b3dc0d724ba4652cac3`, with a valid internal CRC. Its embedded reference is an explicit ROM identity check in `rom_map_event_index.py`.

## Verification performed

Ran:

```sh
python3 projects/lufia2/tools/rom_map_event_index.py \
  projects/lufia2/upstream/Lufia2SNESRecomp/build/audit-linux/generated/program/usa.bin \
  --map-id 0x4d --map-id 0x4e --allow-unmatched-reference
```

This command explicitly bypasses the reference gate for diagnostics. It reports the hash mismatch and zero-valued map-parameter, event-offset, and header-pointer fields for these IDs. Those extracted values are **not accepted as retail findings** because the image failed the identity check. The resource IDs produced from source formulas (`$126` and `$129`) are separately source-backed and do not depend on those bytes. Without `--allow-unmatched-reference`, the current tool exits before emitting any map rows.

## Evidence boundary

The build provenance is now confirmed in `cmake/Lufia2Program.cmake` and `scripts/program_listing.py`: CMake assembles the `recomp/program/usa.asm` listing into this image; the assembler fills only listed program code and deliberately leaves graphics, text, maps, and sound zero-filled. The script's module documentation explicitly says the image cannot run the game. This explains why the binary is ROM-shaped but fails the L2RD retail-image reference. Do not use it for authored map counts, event/script extraction, graphics/audio payloads, runtime parity, or Arek/Daos trigger conclusions.

This updates the earlier shorthand “no ROM file is present”: a ROM-shaped code-listing image exists, but no original/hash-matching reference ROM is available in this workspace. The original uploaded `.sfc` from another chat is not automatically mounted here.

## Fail-closed identity command

`tools/rom_map_event_index.py --verify-reference PATH` performs only the normalized image-size and SHA-256 check. It prints a compact JSON identity record and returns status 1 when the image does not match the L2RD v6 reference; it does not extract map rows in this mode. Normal map extraction also fails closed on a mismatch and prints the identity record without map rows. `--allow-unmatched-reference` is an explicit diagnostics-only override for synthetic/candidate images; any such map values are not accepted as retail evidence.

Reproduce the rejection of the code-listing artifact:

```sh
python3 projects/lufia2/tools/rom_map_event_index.py \
  projects/lufia2/upstream/Lufia2SNESRecomp/build/audit-linux/generated/program/usa.bin \
  --verify-reference
```

This command returns status 1 for the recorded build artifact. Nine unit tests cover LoROM extraction, optional copier-header normalization, identity mismatch, normalized hash acceptance using a patched synthetic reference, and both CLI rejection/override behaviors. The test does not provide or validate a retail ROM.
