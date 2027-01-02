# Map-logic command and local handler crosswalk

## Scope

The public `verdite-project/lufia-2-disasm` catalog names all command IDs at `$80:E5A4`. The pinned local decomp models that table in `field_event_script.c`, but does not carry the raw pointer words in this checkout. This report joins external command semantics to local handler behavior. A “strong symbolic/operand join” means command ID/name, external routine label, local target name, and operand shape agree; it is **not** a claim that the absent table word was read locally. Exact pointer-word correspondence remains unverified.

## Direct semantic matches

| Command | External documented behavior | Local handler and source evidence | Confidence / boundary |
|---|---|---|---|
| `$0B sound` | Read one sound ID and play an effect | `EVENT_OP_IMMEDIATE_SOUND` (`$80:D2BB`) reads one byte and enters the immediate sound sender in `field_event_actors.c` | Direct semantic match; table word not locally verified |
| `$1A exit` | Read one exit number and leave through that map exit | `EVENT_OP_APPLY_AREA_TRANSITION` (`$80:E50B`) reads one byte, finds the map-header record, and calls the area-transition path; six tests execute `$83:B76E` mode/override arithmetic and child gates | Direct semantic match; the test uses synthetic records and does not verify `$80:BFAA` against authored data or the raw table word |
| `$8F chest` | Read a chest/object number; if it is not on this map, call `$85:8415` with `$86:8743` | `EVENT_OP_CONDITIONAL_OBJECT_REGION` (`$80:D5F2`) reads one ID, searches the map's object-condition list, and on miss calls `$85:8415` with X=`$8743` staged as the message index. `event_chest_missing_object_service_test.c` confirms DBR `$91` at that local child boundary. | Strongest fingerprint match. The local bank is `$91`; the external `$86:8743` notation's bank interpretation remains unresolved. Table word not locally verified |
| `$BB story` | Read one script number and start that story script | `EVENT_OP_BEGIN_SCENE_CONTROL` (`$80:D6B4`) reads one byte and starts field event control through the scene/script route | Direct semantic match; table word not locally verified |
| `$BE camera_party` | External command docs describe signed X/Y offsets and centering at the party plus those offsets | `EVENT_OP_CENTER_LAYERS` (`$80:DB9D`) reads two bytes, adds each in 8-bit mode to actor tile X/Y, wraps modulo 256, zero-extends the results into `$56/$58`, then calls layer-scroll setup and sprite refresh | Name and operand-count match; **signed interpretation conflicts with local arithmetic at the 16-bit boundary**. The local result for actor X=0, operand `$FF` is `$00FF`, not `$FFFF`; see the [center-layer handler test/report](event-center-layers-operands.md). Raw table word and runtime parity remain unverified |
| `$8C persons_step` | Advance persons one frame while the party stands still | `EVENT_OP_REFRESH_PARTY` (`$80:D5BC`) updates actor slots and actor sprites | Strong semantic match; exact scheduler/frame equivalence not runtime-tested |
| `$B9 free_picture` | Resend sprite table and advance persons one frame | `EVENT_OP_REFRESH_PARTY_CLEAR_MODE` (`$80:D5EB`) sets bit 0 of DP `$72` before the same party refresh path | Strong semantic match; the sprite-table interpretation comes from external docs; table word not locally verified |

## Strong symbolic/operand joins

The 10 IDs previously grouped only by handler family now have individual semantic matches. The public disassembly's `db/modules/logic/labels.txt` assigns the exact same command names to these local addresses; the command catalog independently gives compatible operand forms, and the checked-in source enum points each name at that address. This is a strong symbolic and operand cross-check, but the raw word at the corresponding `$E5A4 + 2*ID` offset is still absent locally, so these are not byte-verified table joins.

| Command ID/name | Candidate local target | Local source behavior | Evidence / boundary |
|---|---|---|---|
| `$06 put` | `$80:D03D` `LogicCmd_Put` / `EVENT_OP_UPDATE_OBJECT_REGION` | Reads a place, piece operand and variable selector; prepares and updates an object region | Exact name match across external labels/catalog and local enum; pointer word not locally verified |
| `$0E put_above` | `$80:CDD2` `LogicCmd_PutAbove` / `EVENT_OP_UPDATE_OBJECT_REGION_ALT` | Shares region update path with alternate placement mode `$FF` | Exact name match; local source establishes alternate mode, not the original table word |
| `$1F put_xy` | `$80:D087` `LogicCmd_PutXy` / `EVENT_OP_UPDATE_OBJECT_REGION_AT` | Reads explicit X and Y values, then a piece/value operand before region update | Exact name and explicit-coordinate operand match; pointer word not locally verified |
| `$7A put_plain` | `$80:CDD9` `LogicCmd_PutPlain` / `EVENT_OP_COPY_OBJECT_RECORD` | Copies a pending object record into the region-update path | Exact name match; exact tile/occupancy semantics still depend on source helpers and records |
| `$91 put_hidden` | `$80:D051` `LogicCmd_PutHidden` / `EVENT_OP_COPY_OBJECT_REGION` | Reads the region selector/position and calls `Lufia2FieldCopyEventObjectRegion`. That helper copies the selected tile rectangle, optionally refreshes object attributes when the flag byte intersects `$22`, and returns without calling `Lufia2FieldRenderLayerPair`. | Exact name match; source path has no explicit layer-pair render at this boundary. This does not prove that the copied map state is invisible on screen or that later rendering is suppressed. See the copy-path fixture below. |
| `$A8 put_var` | `$80:D065` `LogicCmd_PutVar` / `EVENT_OP_UPDATE_OBJECT_REGION_VALUE` | Reads the piece operand as a value selector rather than a variable selector | Exact name and operand distinction match; pointer word not locally verified |
| `$8D copy_area` | `$80:CE1B` `LogicCmd_CopyArea` / `EVENT_OP_UPDATE_OBJECT_AREA` | Reads destination and area, then updates the object region | Exact name/operand match; authored area payload unavailable |
| `$8E copy_block` | `$80:CE33` `LogicCmd_CopyBlock` / `EVENT_OP_UPDATE_OBJECT_SIZE` | Reads destination, source position, width and height before update | Exact name/operand match; authored source/dimensions unavailable |
| `$90 redraw_area` | `$80:D01D` `LogicCmd_RedrawArea` / `EVENT_OP_DRAW_OBJECT_AREA` | Reads area/value data, resolves an object region and redraws both layers | Exact name/operand match; rendered tiles and display parity unverified |
| `$92 copy_area_hidden` | `$80:CE27` `LogicCmd_CopyAreaHidden` / `EVENT_OP_COPY_OBJECT_AREA` | Reads destination and area, then copies the region | Exact name/operand match; hidden rendering outcome still requires authored data/runtime |

## Reproduction and remaining proof

### `put_hidden` copy-path boundary

The `$91` candidate enters `EVENT_OP_COPY_OBJECT_REGION` at `$80:D051`. The local opcode family reads its position/region operands, prepares the selected record, and calls `Lufia2FieldCopyEventObjectRegion`. That helper normalizes the source origin, invokes the shared tile copier, and conditionally invokes `Lufia2FieldRefreshObjectAttributes` only when `(WRAM_FIELD_OBJECT_FLAGS & $22) != 0`. It then returns at `$80:D135`; unlike `Lufia2FieldUpdateEventObjectRegion`, this helper does not call `Lufia2FieldRenderLayerPair` on this path. This is a confirmed local call-order difference. It is not enough to conclude that the written tile data stays invisible: another caller, update, or PPU transfer can expose the changed backing state later.

`tools/field_copy_object_tile_rectangle_test.c` now calls the actual `Lufia2FieldCopyEventObjectRegion` helper with synthetic 2×2 source/destination data and flags `$11`. It confirms layer 0 receives the all-non-priority tile bits, preserves each destination priority field, leaves an adjacent cell unchanged, and returns with PB/DB/stack restored at `$80:D135`. Since `$11 & $22 == 0`, this fixture does not execute the attribute-refresh branch. The existing rectangle fixtures separately exercise `Lufia2FieldCopyObjectTiles` modes. All bytes and map state are synthetic; the original `$E5A4` pointer word, authored `$91` use, and visible frame remain unverified.

### `copy_block` tile-copy continuation

The source continuation is more specific than the command name alone: `UPDATE_OBJECT_SIZE` stores its position operand as source X/Y, resolves width and height through the event-value reader, then calls the common region updater. That updater saves region state and calls `$83:8B6A` (`Lufia2FieldCopyObjectTiles`). The tile copier computes source and destination tile offsets as `2 * (section_width * Y + X)` using the SNES 8×8 multiply registers, then walks width two-byte cells per row and height rows on each selected map layer. The layer mask selects whether to copy tile-number bits, attribute bits, or all non-priority bits; the all-non-priority path preserves destination bits `$3000`.

`tools/field_copy_object_tile_rectangle_test.c` runs the actual tile copier for a synthetic 2×2 rectangle on one selected layer. It confirms all four destination words receive source bits except priority bits, the two-byte cell and row strides are used, an adjacent sentinel stays unchanged, and DB/stack return correctly. It does not exercise the `copy_block` event operand reader/handler itself. The 2×2 follow-up now passes after correcting the fixture: `WRAM_FIELD_SECTION_WIDTH` is read through a 24-bit `$00:05B9` operand, so the value belongs in the `$7E` WRAM mirror, not `$7F:05B9`. The earlier zero value caused a `$FFFE` row advance in the fixture. The test verifies four copied cells over two rows, the two-byte cell stride, destination priority preservation, an adjacent sentinel, and DB/stack return. This remains source-execution evidence only; authored dimensions and original map output remain open. The checked-in USA listing explicitly emits `db 11 00 22 00 44 00 88 00` immediately after the `$83:8B6A` copy routine, at the `$83:8C82` data target used by the reconstructed code. The four indexed mask bytes are therefore `$11/$22/$44/$88` in that listing. The harness uses those values and exercises all three modes for all four layers: exact mask for full non-priority copy, low-nibble flag for tile-number bits only (`$03FF`), and high-nibble flag for attribute bits only (`$0C00`). Mode selection and complementary destination-bit preservation pass in all 12 combinations. The generated code-only USA image has the same bytes at the corresponding file offset, but the listing/image is not checksum-verified against the retail ROM, so this is listing evidence rather than original-ROM confirmation.

### Direct tile-copier callsite census

`tools/field_tile_copier_callsites.py` assembles the checked-in USA listing instruction-by-instruction and inventories direct `JSL $83:8B6A` references. The 11 callsites cross-reference to these source-level wrappers by their simulated return addresses:

| Listing callsite | Reconstructed wrapper | Role |
|---|---|---|
| `$80:B630` | `CopySceneTiles` | Copy scene rectangle |
| `$80:B703` | `CopySceneTilesAndUpload` | Copy then upload scene tile data |
| `$80:B732` | `CopySceneTilesAndRedraw` | Copy then redraw scene tiles |
| `$80:CDFC` | `Lufia2EventCopyObjectRegion` | Load/normalize object record, copy its tiles |
| `$80:D0E0` | `Lufia2FieldUpdateEventObjectRegion` | Apply object-region update |
| `$80:D11D` | `Lufia2FieldCopyEventObjectRegion` | Normalize and copy an event object region |
| `$83:8759` | `Lufia2FieldApplyInitialObjectRegion` | Apply initial object-region frame |
| `$83:877B` | `Lufia2FieldApplyAlternateObjectRegion` | Apply alternate object-region frame |
| `$83:897F` | `Lufia2FieldRedrawAnimatedRegion` | Redraw animated object region |
| `$83:8B23` | `Lufia2FieldUpdatePlacedObject` | Copy placed-object tiles during update |
| `$83:F7A2` | `Lufia2FieldRebuildActorObject` | Rebuild the field actor object |

The first three sit in bank `$80` text-render code; the next three are event/object-region paths; the last five are field animation, placed-object, and actor-object paths. A regression test asserts the callsite address set. The wrapper join is source/listing evidence, not proof of runtime reachability or retail-ROM byte identity; indirect transfers are outside this census.

The mode input is the object-flags byte. For each layer, the routine first checks `flags & layer_mask`; no intersection skips that layer. An exact mask match copies every non-priority bit (`$CFFF`), while a partial match containing the mask's low-nibble bit copies tile number bits (`$03FF`) and one containing the high-nibble bit copies attribute bits (`$0C00`). The text scene rectangle reader sets flags to `$33`: against listing masks `$11/$22/$44/$88`, that selects layers 0 and 1 for full non-priority copies and skips layers 2 and 3. The upload variant reads a following byte and replaces the flags before the same copier call, so its selected layers and copy modes depend on the script operand. The rectangle harness now exercises the `$33` default against four distinct synthetic layer bases and verifies both selected layers copy while the other two remain untouched. This confirms the local wrapper-to-copier dataflow, not authored script values or runtime scene coverage.

Flag provenance differs by caller family. `Lufia2FieldReadObjectRegionDestination` consumes one event-stream byte and stores it directly into `WRAM_FIELD_OBJECT_FLAGS` before reading the remaining destination operands; that byte is not passed through `EventValue`. The record-loading path instead reads byte `$7E:0001,X` from the selected object record into the same WRAM field. Animation-region save/restore copies the current flag byte to and from the animation snapshot at `$7F:D06D` (the source uses the named `OBJECT_REGION_SNAPSHOT` base). Consequently `$80:D0E0` and `$80:D11D` are shared copier calls reached by different event handlers: region-ID handlers first prepare a record, while area/size handlers stage the stream flags. The local C routes establish these origins, but without authored event bytes and records it is not known which combinations occur in game maps. The connected `event_copy_block_operand_sequence_test.c` now supplies stream flag bytes `$01`, `$10`, and `$11` to the actual `$80:CE33` handler, uses the listing layer masks, and verifies respectively tile-number (`$03FF`), attribute (`$0C00`), and full non-priority (`$CFFF`) results in the actual tile copier. These are synthetic operands, not recovered authored script values.

### `copy_block` source operand sequence

For the external `$8E copy_block` candidate, the local handler enum resolves to `EVENT_OP_UPDATE_OBJECT_SIZE` at `$80:CE33`. `EventScriptOpcode` charges 255 work units and dispatches that handler to `Lufia2EventObjectAreaOpcode`. The source-level sequence is: (1) call `Lufia2FieldReadObjectRegionDestination` (return `$CE35`), which reads flags, an `EventValue`, an `EventPosition` into pending destination X/Y, then a second `EventValue`; (2) call `Lufia2EventPosition` (return `$CE38`) and store its packed X/Y bytes into object source X/Y; (3) `EventNextByte`/`EventValue` at `$CE44/$CE47`, store the resolved byte as width; (4) `EventNextByte`/`EventValue` at `$CE4E/$CE51`, store the resolved byte as height; and (5) call `Lufia2FieldUpdateEventObjectRegion` (return `$CE58`). `EventNextByte` advances the live script cursor and advances the script bank when Y crosses `$FFFF`; `EventValue` can resolve encoded variable selectors as well as direct values.

`tools/event_copy_block_operand_sequence_test.c` calls the actual `$80:CE33` object-area handler with five synthetic bytes: flags `$00`, destination point `$E0`, source point `$E1`, width `$02`, and height `$02`. It checks that destination/source coordinates and both dimensions are staged and that the script cursor advances exactly five bytes. Four runs cover literal dimensions (`$02/$02`), global-value selectors `$A0/$A1` resolving to `$03/$04`, slot-local selectors `$FC/$FD` resolving to `$05/$06`, and the global selectors with the five-byte stream starting at `$90:FFFD`. The cross-bank case verifies that the event bank advances to `$91`, Y resumes at `$8000`, and the final cursor is `$91:8002`. The cross-bank case verifies that the event bank advances to `$91`, Y resumes at `$8000`, and the final cursor is `$91:8002`. The fixture starts at stack `$1F30`: the readers accept that context, then the deeper update helper deliberately returns its `$80:D0BA` stack-boundary handoff after the opcode operands have been consumed. This proves the local read/staging sequence, but not original script behavior. A fifth fixture uses stack `$1F70`, flags `$01`, source/destination points inside a synthetic four-cell section, and a selected layer. It lets the same actual handler continue through `Lufia2FieldUpdateEventObjectRegion`, tile copy, and layer-pair render to `EVENT_OPCODE_NEXT`; all four destination tile words are checked against source data with destination priority bits preserved. This is a complete synthetic handler-to-update path, not a retail map comparison.

The tests pin down the local operand-read order and synthetic update path, not the retail command-table word or actual script bytes. The original map programs are absent here, so there is no evidence yet for authored `copy_block` dimensions, source/destination coordinates, per-map reachability, or retail effects.

`tools/field_copy_object_zero_extent_test.c` exercises the actual `$83:8B6A` copier with synthetic zero-byte dimensions. Because the native column and row counters decrement as 16-bit values after an unconditional first iteration, width `$00` with height `$01` produces 65,536 tile-word writes and returns; width `$01` with height `$00` does the same. Both zero reaches the explicit 262,144-word work cap and hands off at `$83:8C29` after 524,288 byte writes. This records reconstructed zero-input behavior only; authored `copy_block` operands have not been inspected and no claim is made that retail scripts use zero dimensions.

Local source locations:

- `src/field/field_event_actors.c`: `$D2BB`, `$D5F2`, `$E50B`
- `src/field/field_event_control_script.c`: `$D6B4`
- `src/field/field_event_actor_refresh.c`: `$D5BC`, `$D5EB`, `$DB9D`
- `src/field/field_event_objects.c`: region and area handler families
- `src/field/event_script_internal.h`: handler-target enum

External symbolic and operand references:

- `db/modules/logic/labels.txt` — routine labels at each candidate target
- `tools/formats/logic/commands.txt` — command IDs, names, operands, and flow declarations
- `db/modules/logic/code.txt` — marks `$80:E5A4–E722` as the `LogicCommandTable` jump table dispatched from `$80:CC3F`
- `tools/formats/logic/lghandlers.py` — checks command operand consumption by walking each table target from a ROM image

These files are in [`verdite-project/lufia-2-disasm`](https://github.com/verdite-project/lufia-2-disasm). The external source is reference evidence only; its table checker was not run because the matching ROM image is absent.

The earlier opcode inventory and route tools confirm 162 local enum targets are reachable from a source dispatcher family, but they do not verify the ROM's target word for a given command ID. The public handler catalog's checker follows actual `$E5A4` words from a ROM image and validates consumed operands against `commands.txt`; that check cannot be reproduced without a ROM. An exact local `$E5A4` table dump or verified per-command ROM trace is still required to promote the semantic matches to pointer-word joins. Authored map programs are also required to establish which commands execute in ordinary play.
