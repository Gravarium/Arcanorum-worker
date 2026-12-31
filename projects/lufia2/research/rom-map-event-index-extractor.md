# ROM map/event index extractor

## Purpose

This utility prepares the missing data-dependent crosswalk between map IDs, field-resource IDs, map headers and event-script bases. It reads a ROM only when supplied as a local file; it does not search for or fetch ROMs.

Run it from the workspace root:

```sh
python3 projects/lufia2/tools/rom_map_event_index.py /path/to/verified-us-rom.sfc --map-id 0x4d --map-id 0x4e
```

Omit `--map-id` to emit all 256 map rows. The accepted input is a 0x280000-byte image, optionally preceded by a 0x200-byte copier header. Output is JSON containing the normalized image SHA-256, the intended reference SHA-256 carried by the L2RD asset, and a boolean match field. The utility reports a mismatch instead of silently treating the ROM as the intended image; the user should verify file identity before interpreting table rows.

## Source-backed table calculations

- Event-base row: `$8F:8000 + map_id * 3`; two-byte offset plus bank delta. `$FFFF` is reported as no event base.
- Map parameter: `$91:B8B5 + map_id * 2`.
- Header pointer and bank: `$CF:FCBC + map_id * 3`.
- Primary resource: `map_id * 3 + $3F`, as derived by `Lufia2FieldLoadMapResources` after it switches the accumulator to 16-bit mode and doubles the map ID before adding `$3F`.
- Optional second section: gated by `$CF:F90E + map_id`; its flags word comes from `$CF:F9FE + ((map_id * 2) & $FF)`. The source executes `ASL`/`TAX` in 8-bit A/X mode for this lookup, so the index wraps modulo 256 for IDs `$80`–`$FF`. When the low flag nibble is set, the reported resource is `$0162 + flags`.

The table domains are independent. In particular, map `$4D` computes primary resource `$126`, and `$4E` computes `$129`; this does not prove that the full `$126..$12A` shrine-resource range is a set of map IDs or distinct map destinations. The second-section flags lookup has the narrower 8-bit index behavior described above. These formulas are source-backed; values read from a ROM image are interpretable as target-ROM data only when the output's `matches_asset_rom_sha256_reference` is true. The discovered build-generated image currently fails that check; see the [ROM candidate check](rom-image-availability-and-checksum.md).

## Evidence and limits

The calculations above are confirmed by the pinned decompilation source paths in `field_map_load.c` and `field_map_install.c`. Synthetic tests cover LoROM conversion, the table-domain calculations, the `$FFFF` sentinel, copier-header normalization and the 8-bit second-section index wrap. The complete archive Python suite passed 35 tests in the current validation run.

No `.sfc` or `.smc` file is currently mounted under `/workspace`. Therefore the tool has not produced any retail map/header/event rows, checked the expected SHA against a ROM, identified an Arek/Daos shrine event, or established runtime reachability. Once a verified ROM is locally available, store or capture the tool's JSON output with the audit notes before making any scene or trigger claim.
