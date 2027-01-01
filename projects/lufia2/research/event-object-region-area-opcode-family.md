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

The shared event-position reader has multiple encoded forms: it can use the current event slot's own position for selector `$FB`, resolve an actor position for one operand range, or use an event-point position for another range. The event-area reader supplies four byte coordinates; the object-area helper stores the first pair as Source-X/Y and computes Width/Height with 8-bit `end - start` arithmetic (carry is set before SBC), so equal endpoints produce zero and descending endpoints wrap modulo 256. The operation does not add one; whether authored coordinates represent inclusive or exclusive bounds is unknown. `tools/field_event_area_arithmetic_test.c` executes the helper for ordinary endpoints, X wrap (`$FA` to `$05` gives width `$0B`), and equal endpoints, and checks the one-byte width/height fields and adjacent field preservation. `EventValue` and `EventVariable` are distinct readers; the former has its own `$A0-$BF` variable indirection rules.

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
