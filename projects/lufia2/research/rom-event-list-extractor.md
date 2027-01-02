# ROM event-list extractor

## Purpose

The source-defined map event index can now be followed to its keyed event-list records without manually translating each pointer. `tools/rom_event_list_index.py` consumes one map ID and `X` value passed to `$80:E722`, then emits the pointer table entry and list entries through `$FF`. `--y` is optional: when omitted, it inventories every key for that X list and leaves `match` null; when provided, it applies the runtime Y/2 rule and marks the first match.

Example for a verified US ROM:

```sh
python3 projects/lufia2/tools/rom_event_list_index.py \
  /path/to/verified-us-rom.sfc --map-id 0x02 --x 0 --y 0x0c
```

To inventory the list without a caller Y value, omit `--y`:

```sh
python3 projects/lufia2/tools/rom_event_list_index.py \
  /path/to/verified-us-rom.sfc --map-id 0x02 --x 0
```

The tool rejects an image whose normalized SHA-256 does not match the project's embedded US-ROM reference. `--allow-unmatched-reference` is available only for explicit diagnostics; its result must not be treated as retail data.

## Source mapping

`Lufia2FieldInitializeMapEvents` at `$80:E844` loads the map's event-base offset and bank from the `$8F:8000` tables. `$80:E722` calls the event-list finder with caller X/Y. The finder:

1. Forms the lookup key as `(Y & $FF) >> 1`.
2. Adds X to the 16-bit event-base address, reads a 16-bit relative list offset, and resolves `event_base + offset`.
3. Reads entries as one-byte key plus 16-bit relative target until `$FF`.
4. Resolves each script target as `event_base + target_offset`; the first matching key is reported.

All three pointer additions use the reconstructed `$80:E8F4` rule: 16-bit addition; if the result is below `$8000`, use the `$8000` window in the next bank. Sequential reads also cross `$FFFF` to `$8000` in the next bank. The extractor applies this rule to list and target pointers and reads a word byte-by-byte so a word split across that bank boundary is handled.

## Validation and limits

Six synthetic Python tests cover full-list inventory without Y, ordinary keyed lookup, Y high-byte/low-bit behavior, X base-pointer rollover, target addition rollover, a target word crossing `$FFFF`, absent event base, missing sentinel bounds, and fail-closed/diagnostic CLI hash paths. They validate the parser against the pinned source contract; they do not supply authored ROM bytes.

The exact US ROM and exported `gamedata/` files remain absent from this workspace, so the extractor has not produced any retail map event rows yet. X is caller-specific: the tool does not infer a map's complete set of X values, NPC bindings, event reachability, or narrative text. It reports pointers and numeric keys only; event VM script bodies, conditions, and their user-facing meanings require separate data decoding and call-path joins.

## Source references

- `lib/lufia2-decomp/src/field/field_map_load.c` — `$80:E844` map event-base table loading.
- `lib/lufia2-decomp/src/field/field_event_conditions.c` — `$80:E78D` keyed list search and relative target setup.
- `lib/lufia2-decomp/src/field/field_event_script.c` — `$80:E722` event-slot allocation after a found list key.
- `lib/lufia2-decomp/src/field/field_event_reader.c` — event pointer normalization and bank-aware reads.
- `tools/rom_map_event_index.py` — LoROM address mapping and pinned ROM identity check reused by the extractor.
