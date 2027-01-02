# Field actor map-record and save lifetime

## Scope and evidence

This report follows the four WRAM arrays used as saved/map actor descriptors through scene reset, text commands, scene actor rebuild, and field-save capture. It is a source-level lifecycle trace from the pinned `Lufia2SNESRecomp` submodule. It does not establish exact authored descriptor contents or whether a particular story script replays a relocation after load.

Relevant source files:

- `lib/lufia2-decomp/src/field/field_scene_reset.c`
- `lib/lufia2-decomp/src/field/field_session_setup.c`
- `lib/lufia2-decomp/src/menu/save_menu_dispatch.c`
- `lib/lufia2-decomp/src/system/save.c`
- `lib/lufia2-decomp/src/text/text_party_commands.c`
- `lib/lufia2-decomp/src/text/text_engine.c`
- `lib/lufia2-decomp/src/actor/actor_scene_rebuild.c`
- `lib/lufia2-decomp/src/system/field_save_state.c`
- `lib/lufia2-decomp/src/system/wram.h`

## Descriptor staging

`Lufia2FieldResetScene` calls `SceneReadSavedActors`. The loader sets the data bank to `$87`, takes its source X from `$87:8003`, and walks 64 four-byte entries beginning at `$87:8000+X`. For every entry it copies the ID byte to `$7E:081E+index`; when that ID is not `$FF`, it also copies the next three source bytes into these parallel arrays:

| Field used by the source | WRAM start | Entry 63 |
| --- | ---: | ---: |
| actor ID | `$7E:081E` | `$7E:085D` |
| map ID | `$7E:085E` | `$7E:089D` |
| record ID | `$7E:089E` | `$7E:08DD` |
| presentation/state byte | `$7E:08DE` | `$7E:091D` |

This is a bank-$87-to-WRAM load. The loader does not write these arrays back to bank `$87`.

## Runtime mutation and consumers

- Text command `RevealActor` finds an active actor, clears runtime state bit `$04`, marks map occupancy, and for operands `$10..$4F` clears bit `$80` in descriptor ID array entry `operand-$10` at `$7E:081E+index`.
- Text command `SetObjectLocation` computes the same `operand-$10` index. If that entry's saved map ID matches the current map, it finds the active actor and clears its map occupancy. It then writes the command's new map ID to `$7E:085E+index` and record ID to `$7E:089E+index`.
- `actor_scene_rebuild.c` handles runtime actor IDs `$10..$4F` by deriving `index=actorID-$10`. It checks `$7E:085E+index` against the current map and, on a match, reads `$7E:089E+index` as the scene-record ID used for presentation setup.

These are WRAM mutations and consumers. Their existence does not establish that all script paths persist the edits across a later call to `Lufia2FieldResetScene`.

## Text-command routing and byte-ID limit

`Lufia2TextExecutePartyCommand` dispatches the handler target `$A63A` to `RevealActor` and `$B2B1` to `SetObjectLocation`. `TextScriptOpcode` first indexes the native text handler table at `$80:CA14` with `opcode*2`, then tries the command-family executors, including the party-command executor. Therefore `$A63A` and `$B2B1` are handler target addresses in this C model, not the script opcode bytes themselves. This trace did not establish the table entries that select those targets, so it assigns no byte IDs and makes no claim that either command is reachable in a particular authored text script.

Neither command body directly updates `WRAM_EVENT_FLAGS`. The text VM has separate set/clear-flag handlers (`$1A`/`$1B`, targets `$A392`/`$A3AC` in `text_engine.c`). The save routine copies a `$022C`-byte block beginning at `WRAM_EVENT_FLAGS`; that broad span includes both event-flag state and the actor descriptor arrays. This does not establish that a real script pairs a particular flag with either actor command.

## Save capture and restore boundary

`Lufia2CaptureFieldSaveState` transfers five spans. One span starts at `WRAM_EVENT_FLAGS=$077E` and has size `$022C`, so it covers `$7E:077E..$7E:09A9`. All four 64-byte descriptor arrays (`$081E..$085D`, `$085E..$089D`, `$089E..$08DD`, and `$08DE..$091D`) lie inside that copied range. Thus descriptor mutations by `RevealActor` and `SetObjectLocation` are included in this save-buffer copy. The separate actor runtime block copies `$7E:05D2..$7E:0735` (size `$0164`) to `SAVE_FIELD_BUFFER+$023E`; the two spans are distinct and nonoverlapping.

`Lufia2RestoreSavedFieldState` transfers the same `$077E..$09A9` span back to live WRAM. `Lufia2LoadGameFile` calls this restore at `$8E:B993` after reading/decoding the selected save and before `$85:C60E` restores packed party/capsule records. Therefore the descriptor arrays are restored from the save buffer at that point in the load path.

The title/startup load caller order is also visible. `RunSessionSelection` calls `$83:ADCA` (`Lufia2FieldResetScene`) before it opens title/save selection. After the load-menu child returns, `Lufia2SaveRunSelection` sets bit `$80` in `$7E:0B51`; the caller checks that bit and enters `Lufia2FieldResumeSessionSetup`. That routine initializes map events, selects the per-map scene base, loads the map header, and performs actor/map setup, but does not call `$83:ADCA` again. On this traced title-load path, the `$8E:B993` restore occurs after the descriptor reload and the resumed setup does not reload descriptors from bank `$87` before returning to `$83:8000`. Thus the restored descriptor bytes are available to that resumed session setup.

The in-field save-menu load path also avoids the descriptor reload in the traced continuation. `Lufia2FieldRunSaveMenu` clears field reload flags after the title-state dispatch, calls `$83:85DC` (`Lufia2FieldReloadMap`), then fades in at `$83:AFCD`. The reload routine calls `$83:B062` (field display restore), `$83:B5D3` (map-header load), `$8E:BA81` (presentation reset), `$83:AB61` (sprite-allocation reset), `$80:EF8E` (scene-graphics load), then `$83:A76D` (scene-actor rebuild). It does not call `$83:ADCA` or another `Lufia2FieldResetScene` entry. The scene-actor rebuild consumes the descriptor arrays after the save restore. This closes the direct in-field save-menu load chain at source level; it does not prove which actor commands appear in authored scripts or validate runtime save data.

The saved nine-byte range at `$7E:09DF..$09E7` is a raw shared WRAM window, not nine fields with one established semantic record type. Pinned source uses give these examples:

| Address | Observed source aliases / use | Evidence boundary |
|---|---|---|
| `$09DF` | World target mode; text byte-store handler `$7C`; scene reset writes `$02` | These are source contexts, not proven simultaneous meanings. |
| `$09E0` | World target state / motion mode; text handler `$7E`; scene reset writes `$FF` | Context-specific aliases. |
| `$09E1` | World target pending / motion state; text handler `$7F`; scene reset clears it | Context-specific aliases. |
| `$09E2` | World target pose; text handler `$80`; scene reset clears it | Context-specific aliases. |
| `$09E3` | World target tile X / motion arrival X; scene reset writes `$20` | Context-specific aliases. |
| `$09E4` | World target tile Y / motion arrival Y; scene reset writes `$CC` | Context-specific aliases. |
| `$09E5` | No semantic use established in this bounded pass | Unknown. |
| `$09E6..$09E7` | World-map region cell X/Y | World-map source names. |

The save and restore routines copy all nine bytes verbatim. This confirms persistence of the current raw window on those paths, but does not show which subsystem owns each byte at every save point or whether all aliases are live together.

### Transfer-order check and overlap

The focused `tools/field_save_state_transfer_test.c` calls the actual capture and restore routines with synthetic WRAM. It verifies all five block transfers byte-for-byte, the scalar fields, and the preserved CPU return state. It now also loops over every event-flag ID `$00..$FF`: each case stores exactly one synthetic flag bit in the live `$7E:077E..079D` flag array, calls the real field-state capture, clears the live 32 bytes, calls the real restore, and checks all 256 bits. The latest strict-warning run passes **67,940 checks**. This verifies every storage bit survives those two routines; it does not validate the ROM mask table at `$80:BE45`, quest-flag assignments, SRAM encryption/checksum, or a full save-menu/runtime load.

The source order gives these destination spans in the save buffer:

| Source span | Save-buffer destination | Length |
|---|---:|---:|
| `$7E:077E..09A9` | `$7E:3812..3A3D` | `$022C` |
| `$7E:05D2..0735` | `$7E:3A3E..3BA1` | `$0164` |
| `$7F:D095..D09D` | `$7E:3BA2..3BAA` | 9 bytes |
| `$7E:09DF..09E7` | `$7E:3BAA..3BB2` | 9 bytes |
| `$7F:D100..D103` | `$7E:3BB3..3BB6` | 4 bytes |

The two middle 9-byte destinations share `$7E:3BAA`. Because the `$7E:09DF` scene copy follows the `$7F:D095` object-state copy, its first byte overwrites the last byte written by the preceding block; restore reads that final shared byte into both corresponding live destinations. This is a confirmed source and synthetic-test behavior. Whether the alias is intentional, incidental, or meaningful to authored state is unknown, so it is not classified as a defect. The test uses synthetic bytes and does not establish retail values or runtime parity.

The object-bit handler decodes literal script operands `$C0..$FA` as selectors `0..$3A` (0..58), then uses `selector >> 3` as the byte index and `selector & 7` to choose a mask. These literal selectors reach only bytes `$7F:D095..D09C`; they do not address copied byte `$7F:D09D`. Operands `$FB..$FF` instead resolve an indexed byte: `$FB..$FE` select the four declared eight-slot variable planes at `$7F:D15C..D17B`, while `$FF` computes plane index 4 at `$7F:D17C`, which is also the first byte of the declared event-slot X array. The source has no selector bounds check after loading or normalizing the byte. A synthetic source-execution harness covers all five operand bytes and seven values per operand (35 checks); it confirms `$C0..$DF` becomes `0..$1F` and other values pass through. For example, `$FF` with a synthetic `$40` slot-X byte returns selector `$40`, which the object-bit handler would map to byte index 8. This establishes a possible source path into the ninth copied byte, but not an authored use or a claim that the alias is intentional. Event data and live slot values are unavailable, so the retail reachability and semantic effect remain unknown.

Opcode `$28` (`EVENT_OP_OBJECT_BIT_BY_RESULT`) reads the current slot index from direct-page `$A7`, loads that slot byte from `$7F:D14C + slot`, and uses the byte sign flag to dispatch to the same conditional set (`$02`) or clear (`$03`) path. A synthetic extension of `tools/event_object_bit_on_off_test.c` covers both outcomes and already-satisfied states for slot 3. This establishes source dispatch, not which slot-byte values or object-bit operands authored scripts use.

The same end-to-end harness now feeds the object-bit handler raw operands `$FB..$FF`. With current event slot 3, `$FB..$FE` fetch synthetic selectors from the four eight-byte variable planes at `WRAM_FIELD_EVENT_SLOT_VARIABLES + 8*plane + slot`; `$FF` fetches from the next plane address, which coincides with slot X. Cases drive selector IDs 0, 7, 16, 58, 64, and 71 through actual opcode `$A0/$A1` paths and check the resulting target byte. This verifies the source read and bit mapping for those fixtures, but does not show authored operand/selector combinations or intended use of the shared slot-X byte.

For `$02` with a clear bit and nonnegative brightness, the handler queues an object animation and leaves the object bit unchanged in the opcode call. The queue helper selects the first available slot and records state byte `$90` plus the object selector; when that object is already active, it returns without allocating a duplicate. The two added source-execution cases verify these queue effects with synthetic slot state. They do not prove later animation completion, authored animation assets, or retail timing.

For `$03` with nonnegative brightness, `EventObjectCoversRow` searches header-list index `$02` at stride `$0F` using the object selector as the key. It reads placement column `record+1`, row `record+2`, and shape ID `record+$0D`. If the column equals `WRAM_ACTOR_TILE_X[0]` and 8-bit `(row-1)` is below `WRAM_ACTOR_TILE_Y[0]`, it searches header-list index `$04` at stride `$0A` with the shape ID; the shape's row count is `record+5`. It adds that count to `(row-1)` with 8-bit arithmetic and compares the result to tile Y. Carry set reports coverage and skips the clear animation; otherwise the handler queues it.

There is a source edge case to keep separate from the valid-record path: `Lufia2FieldListSearch` returns zero only when its 65,536-record guard fails. A missing key terminated by `$FF` returns success with carry set, but `EventObjectCoversRow` does not branch on carry after either placement or shape search; it proceeds to read fields from the returned X. That field-read behavior is confirmed in source, while the records after sentinels, whether a valid matching record is guaranteed, and authored consequences are unknown without map headers/data. No visible map behavior is inferred. Three synthetic cases in `tools/event_object_bit_on_off_test.c` now execute this route through actual opcode `$03`: a matching column and a covered actor row suppress the clear-animation queue, while an actor below the configured shape span and a column mismatch enqueue it. The fixtures confirm the row gate and queue write only; they do not prove any authored placement or shape records. `tools/field_header_record_search_test.c` executes the actual header-search helper for a synthetic match at offset `$0307` after a stride-$0F step from `$02F8`, an immediate `$FF` sentinel, and a no-key/no-sentinel workspace that reaches the 65,536-iteration guard and hands off at `$80:BFBC`. It confirms helper carry/return and guard-state contracts only; it does not supply retail header contents.

`tools/event_object_bit_slot_x_alias_test.c` runs the actual `$A0` set-bit handler, then the actual field-state capture and restore routines. In two synthetic cases, selectors `$40/$47` first set `$7F:D09D` masks `$01/$80`; capture then writes the first scene byte (`$7E:09DF`, fixtures `$5A/$C3`) over the shared save-buffer byte `$7E:3BAA`, and restore places that scene byte back into `$7F:D09D`. This verifies the composed source path and transfer order. It does not show that authored data uses `$FF`, which scene values occur, or whether the resulting alias is intentional.

## Confirmed and unresolved

**Confirmed from source:** bank-$87 descriptors are staged into WRAM; RevealActor and SetObjectLocation mutate the WRAM descriptor arrays; scene actor rebuild consumes the map and record arrays; capture and restore both transfer the broad `$077E..$09A9` span that contains all descriptor arrays; the separate `$05D2..$0735` actor runtime span is also captured/restored.

**Unresolved:** the actual 64-entry source data per map; exact command operands in authored scripts; whether authored scripts use flags to condition these mutations; and runtime behavior after saving/reloading a scene affected by either command.

No ROM runtime or save-file fixture was used for this trace.
