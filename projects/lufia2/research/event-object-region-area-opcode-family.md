# Field event object-region and object-area opcode family

## Scope and evidence

This report follows the pinned source dispatch for `UPDATE_OBJECT_REGION`, `UPDATE_OBJECT_REGION_ALT`, `COPY_OBJECT_REGION`, `UPDATE_OBJECT_REGION_VALUE`, `UPDATE_OBJECT_REGION_AT`, `UPDATE_OBJECT_AREA`, `COPY_OBJECT_AREA`, `UPDATE_OBJECT_SIZE`, `DRAW_OBJECT_AREA`, and `COPY_OBJECT_RECORD`. The enum constants are reconstructed handler targets; they are not byte values confirmed against the original ROM. Evidence is source-only; no ROM script bytes or event playback were available.

## Operand and routing contracts

All listed opcodes are charged 255 units by the source event work scheduler before their handler body. The object-region variants then share `Lufia2EventObjectRegionOpcode`; object-area variants share `Lufia2EventObjectAreaOpcode`; `COPY_OBJECT_RECORD` uses `Lufia2EventCopyObjectRegion`.

| Handler | Confirmed source operand/read path | Next source action |
| --- | --- | --- |
| `UPDATE_OBJECT_REGION` | Reads an event position, then one byte and a variable operand. | Prepares the selected object-region header and calls the update routine. |
| `UPDATE_OBJECT_REGION_ALT` | Same calls as update-region, but seeds direct-page `$AE` with `$FF` instead of `$00` before reading the position. | Same prepare/update calls; the exact authored significance of `$AE` is unresolved. |
| `COPY_OBJECT_REGION` | Reads an event position, then one byte and a variable operand. | Prepares the region header and calls the copy routine. |
| `UPDATE_OBJECT_REGION_VALUE` | Reads an event position, then one byte and an `EventValue` operand. | Prepares the region header and calls the update routine. |
| `UPDATE_OBJECT_REGION_AT` | Reads two byte-plus-variable position pairs directly into pending object X/Y, then one byte and a variable operand. | Prepares the region header and calls the update routine. |
| `UPDATE_OBJECT_AREA` | Reads a destination record (flags byte, value, position, value), then an event area. | Calls the update routine. |
| `COPY_OBJECT_AREA` | Same destination and area readers as update-area. | Calls the region-copy routine. |
| `UPDATE_OBJECT_SIZE` | Reads a position into object Source-X/Y, then byte-plus-value width and height operands. | Calls the update routine. |
| `DRAW_OBJECT_AREA` | Reads byte-plus-value, then an event area. | Copies Source-X/Y into pending X/Y and calls the layer-pair renderer. It does not call the update-region routine in this handler. |
| `COPY_OBJECT_RECORD` | Reads a position into pending X/Y, then byte-plus-variable into the region record ID. | Loads the selected object header, normalizes origin, copies object tiles, optionally refreshes attributes, then renders the layer pair. |

The event-area selector has four source branches in `$80:E92A`: `$FB` reads the active event slot position and constructs each end coordinate as 8-bit start+1; `$E0-$FF` (except `$FB`) indexes four event-point arrays by selector minus `$E0`; `$60-$DF` performs a keyed event-list lookup with a five-byte stride and, on a found record, loads coordinate pairs from record offsets +1 and +3; selectors below `$60` call `Lufia2EventPosition`, whose visible return is only the start X/Y pair. `$20-$5F` maps to actor IDs `$00-$3F`; `$00-$1E` wraps through byte subtraction to actor IDs `$E0-$FE`. `$1F` maps to `$FF`, which collides with the list-search sentinel. In the reconstructed search loop, equality is checked before the sentinel test; a synthetic `$FF` record therefore matches and the two following bytes are read as actor coordinates. This verifies instruction order only, not that a retail actor list contains or uses such a record. In that last branch `$80:E92A` does not itself write DP `$A1/$A2` before `$80:CE7E` uses them as end X/Y, so their incoming values are part of the source-level contract and remain a question for caller-context analysis. The list-lookup miss also leaves the coordinate pair without a found-record load. The object-area helper stores the first pair as Source-X/Y and computes Width/Height with 8-bit `end - start` arithmetic (carry is set before SBC), so equal endpoints produce zero and descending endpoints wrap modulo 256. The operation does not add one; whether authored coordinates represent inclusive or exclusive bounds is unknown. `tools/field_event_area_arithmetic_test.c` executes all 31 event-point selectors plus `$FB`, all 64 `$20-$5F` actor selectors, all 31 `$00-$1E` wrapped actor selectors, and all 128 `$60-$DF` event-list keys with synthetic records. It also tests a `$DF` event-list miss: no handoff occurs and the prior DP `$9F-$A2` box is used unchanged. A synthetic `$1F` selector matches a `$FF` record before the sentinel check and reads its following bytes as the position; authored use of this collision is unknown. The `$FB` case includes an `$FF` coordinate where `start+1` wraps to zero but extent is `$01`. Ordinary, wrapped, and equal endpoints pass, with byte-sized width/height and adjacent field preservation checked.

## Shared update and copy behavior

`Lufia2FieldPrepareObjectRegion` stores A into `$7F:D048` (`WRAM_FIELD_REGION_RECORD_ID`), loads the object header, and calls the origin normalizer. The update path saves the current object-region state first. If the loaded object flags enable the region-processing bit (tested as bit `$02`), it marks region objects; when the mark result has its sign bit set, it removes region objects and restores the previous object region. It then copies object tiles. A separate `$22` mask test gates object-attribute refresh. For the region-processing path, the same changed-result sign test can trigger object/region restoration before the final layer-pair render.

The copy helper normalizes the origin, copies object tiles, and applies the same `$22`-masked attribute-refresh gate. The standalone region-copy and record-copy handlers then render the layer pair. These are source branches and masks; exact object flag names, table contents and map-specific visual results remain unresolved.

## Evidence limits

- Handler constants and their target addresses come from reconstructed source metadata; original `$80:E5A4` table words and authored script reachability are not checked.
- The concrete data behind region/header records, event position and area operands, and per-map object lists is unavailable in this workspace.
- The area helper runs with the caller context M=8, stores byte-sized endpoint differences, and wraps subtraction modulo 256. Authored endpoint conventions remain unknown; see the executable boundary cases above.
- No changes to gameplay code, ROM-backed test, or runtime event test were made.

## Reproduction

Inspect `src/field/field_event_objects.c`, `src/field/field_event_object_region.c`, `src/field/field_event_script.c`, and `src/field/event_script_internal.h` at the revisions listed in [SOURCE_BASIS.md](../SOURCE_BASIS.md). Existing source traces for map object records, region state and event-position encoding are linked from the archive README.
