# World-map resources, field transitions, and room asset inventory

This report separates original SNES resource/transition logic visible in the pinned decompilation from host-side widescreen room metadata. These layers do not provide a complete original map catalog.

## Original world-map resource path

### Resource binding and upload

- The world-map resource ID selects an 18-byte row by multiplying the ID by 18 with the SNES multiplier. `world_resource_pointers.c` reads source pointer/bank and tile/block word pointers from the corresponding resource tables beginning at `$86:CE3B` and adjacent tables.
- `world_map_load.c` uses that selected row to load tile resources to bank `$7F` offset `$0000` and block resources to `$7F:$4000`, then calls the map-plane setup path. World-map resource ID 0 also loads an extra resource `$0193` at `$7F:$E000`.
- `world_stream.c` converts camera/world coordinates into cell and block pointers, resolves one of four subcells within a block, and writes staged rows or columns. Each stream operation processes 64 cells; the NMI upload code later transfers staged data to VRAM. This documents the format/stream path, not the contents of the actual ROM world map.

### `$09EA` selector and shared-state uses

The source names at this address are context-dependent. `WRAM_WORLD_MAP_RESOURCE_ID` in the resource-binding code and `WORLD_ENCOUNTER_DISABLED` in the encounter code both denote `$09EA`; the alternate-scene routine uses the literal address. Treating every occurrence as a stable, single-purpose variable would overstate the evidence.

| Source site / routine | Write or read | Confirmed source effect |
|---|---|---|
| `$86:919E`, `Lufia2WorldMapRunSession` (`world_scene.c`) | clear, then conditionally increment | Clears `$09EA`; reads target state `$09E0`, decrements A, and increments `$09EA` only when the original state is `1`. It then calls `$86:CDF5`. |
| `$86:921B`, `Lufia2WorldMapRunFixedStartSession` | clear | Writes zero before `$86:CDF5`. |
| `$86:92DF`, `Lufia2WorldMapRunAlternateScene` | clear | Writes zero before `$86:CDF5`. |
| `$86:AEB1`, scene sequence (`world_scene_sequence.c`) | write value `2` | Writes 2 before `$86:CDF5` at `$86:AEC8`. |
| vehicle enter / leave (`world_scene.c`) | write `1` / clear | Entering sets 1; leaving clears it. Both proceed through the resource-transition helper, which rebinds pointers. |
| world map load (`world_map_load.c`) | read | A nonzero value returns after the shared tile/block loads, before the ID-0 extra resource `$0193` load. |
| flagged-block copy (`world_flagged_blocks.c`) | read | Nonzero returns early; the flagged-block copy path is reached only for zero. |
| perspective color-band builder (`world_perspective.c`) | read, then decrement in A | `LDA $09EA; DEC A`; original value 1 selects `WORLD_COLOR_SCANLINE_END` for Y. |
| color/math resource setup (`world_math_resources.c`) | read | Zero takes an additional DMA/resource path. This is another ID-0-dependent branch. |
| encounter chance gate (`world_scene.c`, `CheckWorldEncounterChance`) | read | `$09EA` is ORed with world-map mode; any nonzero value suppresses the ordinary encounter chance check. |
| `$86:CDF5`, `world_resource_pointers.c` | read | Multiplies the byte by 18 and stores the 16-bit row offset at `$09EB` for subsequent pointer binding. |

The session setup at `$86:919E` provides a concrete overlap: the same conditional value `1` used by resource binding also makes the encounter gate nonzero. Other callers bind IDs 0 or 2. A case-insensitive search of the full pinned `lib/lufia2-decomp/src` tree finds no additional `$09EA` references outside these world modules and the WRAM address definition. The matching occurrences in `recomp/program/usa.asm` are within the corresponding bank `$86` routines; this listing is a checked-in reference listing, not a byte-for-byte check against a ROM mounted in this workspace. The search does not establish author-facing names for IDs, retail reachability, original programmer intent, or indirect writes/runtime traces.

### Region position and entry resolution

- `world_map_region.c` scans 3-byte region-position records by region ID and publishes the selected two-byte position to the player-position work fields.
- A separate entry-position routine resolves a resource pointer and scans 9-byte entry records by ID. It uses record coordinates to set target pixel coordinates, sets the target region and pose/state fields, and checks event flag `$95` before applying a minimum region value `$D6` in that branch.
- The concrete map/region/entry table bytes are not present in the inspected source listing; record shape and call flow do not reveal the names or all destinations of locations.

### Field map resource transition

- `field_map_install.c` computes a primary resource ID as `map_id + $3F` and loads the first section to `$7F:0000`. Separately, it doubles the map ID and uses that value as an offset into map-specific section flags; in that path the doubling uses 8-bit `ASL`/`TAX`, so it wraps modulo 256 for map IDs `$80`–`$FF`. Where the selected flag mask indicates another section, it loads a second resource at base offset `+$162` to the recorded second-section destination. These are source operations, not claims about whether high map IDs are valid or reachable.
- `field_area_transition.c` takes destination coordinates and parameters from an indexed transition record: offsets `+5`, `+6`, and `+7` feed parameters/X/Y, while `+8` optionally overrides the destination map. The routine sets transition/reload flags and chooses additional handling from the low parameter nibble. This maps the record consumer and transition dispatch, not every record value or every downstream transition branch.

## Host-side `lufia2.l2rooms` metadata

The checkout contains `assets/widescreen/lufia2.l2rooms`, an L2RD version 6 file consumed by `src/lufia2_room_data.c` and `src/lufia2_map_widescreen.c`. It controls host-side room void/background fill and sparse block painting used by the widescreen renderer; it is not the full SNES map/tileset/event archive.

A reproducible inventory with `tools/l2rooms_inventory.py` found:

- 98 map metadata records, all kind 0, with IDs 1–74 plus 24 non-consecutive IDs from 85 through 236.
- Runtime map dimensions in the asset range from 20 to 96 cells wide and 28 to 66 high.
- All 98 entries use an 8-cell paint band. 17 maps have sparse paint records (2,706 records total); 81 map payloads use codec 0 and 17 use codec 2.
- Fill/edge settings from the 98 validated MAP6 headers: BG1 has source-cell mode on 97 maps and transparent mode on 1; BG2 has source-cell mode on 96 and transparent mode on 2; no map uses explicit-block fill. Per layer, 65 maps use `EXTEND_FILL` and 33 use `EXTEND_MAP`; none uses `EXTEND_VISIBLE`. Decoding each 2-bit repeat field as encoded value plus one gives direction counts (left/right/up/down): 1 step on 87/86/85/87 maps, 2 steps on 9/10/2/1, and 3 steps on 2/2/11/10. No direction field selects 4 steps. These are asset-header counts, not original-ROM map behavior.
- Asset SHA-256: `e670e56c7403da2d89221a925150cd097090ce9dbd204b3dc0d724ba4652cac3`.
- The file's internal CRC32 validates. Its header embeds intended ROM SHA-256 `7c34ecb16c10f551120ed7b86cfbc947042f479b52ee74bb3c40e92fdd192b3a`. This is metadata inside the asset, not a hash computed from a ROM present in this workspace; the ROM itself was not checked.
- The parser uses a 64-byte header and 48-byte directory entries. Each selected payload is MAP6, with per-layer fill definitions, extension/repeat settings, and sparse paint data. The archive validator now parses every raw or gap-coded paint record and validates coordinate bands, strict ordering, block/sentinel values, full stream consumption, and zlib framing for codec 2. All 2,706 records across the 98 maps pass these checks. The renderer also checks patch blocks against the loaded runtime map's block count. The reproducible per-record listing is in [`l2rooms-v6-map-records.csv`](l2rooms-v6-map-records.csv); it records ID, dimensions, kind, band, codec, paint count, payload size, both fill modes and their source coordinates/block values, and extension/repeat bytes. Those are metadata properties, not original-ROM map geometry or map names.

The second asset `assets/widescreen/lufia2.l2mp` is a sparse margin-art pack. Its loader selects an intro asset or battle-scene asset ID and composites that art around captured frames; it is not map geometry or map content.

## Runtime map ID to L2RD key

The host renderer first rejects `g_ram[0x05ac] == 0` as the overworld. For other values it subtracts one from the byte and passes the result to `Lufia2RoomDataFindMap`. The L2RD directory comparison is exact (`Read16(entry) == map_id`); it does not add another bias. Thus runtime map ID `n` queries L2RD key `n-1` for `1 <= n <= 255`. The subtraction cannot wrap on this path because zero returned earlier.

The checked-in directory has keys 1–74 and 85–236, with no key 0. Consequently runtime map ID 1 cannot match an authored L2RD directory row; runtime ID 2 queries key 1, and runtime ID 237 queries key 236. Higher runtime IDs can still be within the byte range but have no matching metadata row. This is a confirmed host lookup/key relationship and metadata boundary, not evidence that the first room is missing or that the renderer is defective: the intended ID convention and retail map-to-runtime-ID mapping have not been independently checked against the exact USA ROM. `src/lufia2_map_names.c` separately documents its ROM name-table convention as entry `N+1` naming map `N`; do not infer L2RD human map names from that separate table without ROM-backed cross-reference.

The session-selection source sets runtime destination map IDs `$03` or `$68`. Under the host lookup above, these query L2RD keys `$02` and `$67` respectively. Both keys exist in the checked-in CSV: key 2 is 48×50 cells with 16 sparse paint records; key 103 (`$67`) is 50×50 cells with 45 sparse paint records. This confirms that the two source-routed runtime IDs have rows in the host metadata asset. It does not identify their original-game names, prove the metadata came from the corresponding retail room, or provide their complete tile/object/event contents; the asset's embedded ROM hash has not been validated against a mounted ROM.

## Fill, extend, and repeat behavior

The host renderer resolves sparse paint first. A paint sentinel can request the record's configured fill or transparency; for an unpainted cell inside the native map it keeps the game-driven cell. Outside the native map, `EXTEND_VISIBLE` reuses the visible edge run, `EXTEND_MAP` repeats/clamps a directional strip from the native map, and `EXTEND_FILL` falls through to the per-layer fill definition. Fill mode 0 leaves the initialized transparent tile data, mode 1 samples the configured in-map source cell, and mode 2 resolves a specified block. The 2-bit repeat fields are ordered left, right, up, down and decode as `(field + 1)`; `RepeatAxis` clamps the requested count to map span and cycles the selected edge strip. The current v6 asset uses no explicit-block fills or visible-extent extension, so those code branches are implemented but not exercised by these 98 records. This is renderer/asset behavior only; it is not evidence that the same rules belong to the SNES game itself.

## Upstream room-coverage note version drift

The pinned root's `ENHANCEMENTS.md` still describes an L2RD format-version-5 inventory with 76 authored maps and says map `0x0D` (Foomy Woods) is the sole missing ID in `0x01..0x4A`. The checked-in asset is instead v6 and validates as 98 records. Its directory contains key `0x0D` (CSV row: 32×40 cells, kind 0, paint band 8, codec 0, no sparse paint records). Both layer fill modes are `SOURCE_CELL` at cell `(0,0)`; thus this record has edge-fill behavior even though it has no sparse paint records. Therefore the v5 note's missing-map statement does not describe the current checked-in v6 metadata. This is a confirmed version/documentation mismatch. It is consistent with the older omission having since been filled, but the key-to-retail-location pairing is not independently verified against the exact USA ROM, so the v6 record is not named Foomy Woods here as a fresh ROM finding.

## Reproduction

From the checkout:

```sh
python3 projects/lufia2/tools/l2rooms_inventory.py assets/widescreen/lufia2.l2rooms
```

The tool checks the L2RD v6 header, directory and payload ranges, MAP6 payload headers, CRC32, record uniqueness, fill modes/source-cell/block bounds, extension/repeat settings, compressed-stream framing, paint coordinates/order/values, and exact paint-stream consumption, then prints a JSON inventory. Add `--details` to include all per-record metadata; the CSV above is derived from that option. It explicitly emits `rom_file_was_checked: false`.

## Limits and next evidence

- Source tables describe how resource pointers and transitions are resolved, but their raw SNES data values and names are absent from this workspace.
- The 98 L2RD entries establish that widescreen metadata exists for those IDs; they do not prove that these are all maps, all rooms, or complete tiles/object/event records in the game.
- Full city/dungeon maps, room/door graph, exact map ID naming, and all entry/exit event targets still need raw data extraction and runtime/table cross-checks.

## Sources

- `lib/lufia2-decomp/src/world/world_resource_pointers.c`
- `lib/lufia2-decomp/src/world/world_map_load.c`
- `lib/lufia2-decomp/src/world/world_stream.c`
- `lib/lufia2-decomp/src/world/world_map_region.c`
- `lib/lufia2-decomp/src/field/field_area_transition.c`
- `lib/lufia2-decomp/src/field/field_map_install.c`
- `src/lufia2_room_data.c`
- `src/lufia2_map_widescreen.c`
- `src/lufia2_margin_assets.c`
- [L2RD inventory tool](../tools/l2rooms_inventory.py)
- [Pinned source basis](../SOURCE_BASIS.md)


## ROM resource stream decoder boundary

The checked-in byte-buffer decoder in `lib/lufia2-decomp/src/system/resource_format.c` models the routine at `$80:8E9D`. Each stream begins with a little-endian 16-bit decoded length. Control groups are read from a flag byte, most-significant bit first, but tokens below `$80` are plain literals and do not consume a flag bit. A token at or above `$80` consumes the next flag bit: clear means the token is a literal; set means it is a back-reference. The compact reference stores a `$F000`-based negative 16-bit offset and a length of low-nibble+2. Low nibble zero selects the extended form: one more byte supplies count low-six-bits+3 and offset low two bits. Decoder distance is `0x10000 - offset`; copies proceed forward, so overlap repeats already produced output. Decode ends once declared output length is reached and reports consumed input through the optional pointer. Empty declared streams return the decoder's `OVERRUN` status because the original loop has no empty-resource termination.

The companion `lufia2-resource` CLI exposes `list`, `check`, `extract`, and standalone `decode`. It enumerates 680 3-byte table entries at `$A7:8000`, translates LoROM pointers, and allows a 512-byte copier header. Its `CheckRom` gate checks 2.5-MiB size, internal title bytes, and `$7FD9 == 1`; it does not calculate or compare a cryptographic ROM checksum. Therefore successful CLI `check` is a structural/resource-stream check for a title-compatible image, not proof it is the user's exact USA dump. The desktop runtime's ROM verifier is a separate path. No resource CLI command was run because the ROM is absent from the current workspace. A synthetic decoder smoke check (literal output, overlapping copy, bad-reference rejection, and empty-stream result) passed; its reproducible source is [`resource_codec_smoke.c`](../tools/resource_codec_smoke.c). It does not inspect ROM contents.

**Evidence class:** confirmed from checked-in implementation. Exact compressed stream/table values, per-resource contents, and byte-for-byte comparison to the supplied USA ROM remain open.

## Sources

- `lib/lufia2-decomp/src/system/resource_format.c`
- `lib/lufia2-decomp/include/lufia2/resource_format.h`
- `lib/lufia2-decomp/tools/lufia2_resource.c`


## Reproduced L2RD v6 inventory

Ran from a fresh recursive archive checkout:

```sh
python3 projects/lufia2/tools/l2rooms_inventory.py \
  projects/lufia2/upstream/Lufia2SNESRecomp/assets/widescreen/lufia2.l2rooms
```

The validator exited 0 and reported the exact asset SHA-256 `e670e56c7403da2d89221a925150cd097090ce9dbd204b3dc0d724ba4652cac3`, valid payload CRC32, version 6, 98 unique IDs, and one directory kind (`0`, all 98 records). Widths are 20–96 and heights 28–66; all 98 entries use paint band 8. Codec counts are 81 raw (`0`) and 17 codec-2; those 17 maps contain 2,706 paint records total, with 7,650 payload bytes across the map records. The embedded ROM SHA-256 reference is `7c34ecb16c10f551120ed7b86cfbc947042f479b52ee74bb3c40e92fdd192b3a`, but the tool explicitly reports `rom_file_was_checked: false`. These are host widescreen room metadata statistics, not a catalog of original ROM maps or complete map contents.
