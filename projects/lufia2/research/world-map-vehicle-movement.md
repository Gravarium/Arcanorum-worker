# World-map movement and vehicle-state path

Source inspected at the pinned root revision `8c0c315d036ce38f48c18c1c766c78c7082e180b`, notably `world/world_map_player.c`, `world/world_frame_callers.c`, `world/world_scene.c`, and the world-map WRAM declarations. This is separate from the field-map terrain probe documented in [field movement](field-movement-and-collision.md).

## Directional step and tile class

The four one-tile directional entries are `$86:98C6/$98CD/$98D4/$98DB`. They adjust the 16-bit target X or Y by one and stage heading values `$0000/$4000/$8000/$C000` for north/west/south/east, then call the shared move check.

`$86:9A71` reads the class for the target world-map tile. In M=16 it loads a word through the block pointer, shifts the word left three times and adds an intra-block offset made from the target coordinate low bits: X odd contributes 2; Y odd contributes 4. The resulting 16-bit index addresses either the primary or secondary tile list, selected by its sign bit. The byte found there is a tile ID; the code derives a class-record offset of `tile_id * 5 + 1`, reads that byte through the tile-class table pointer, and masks it with `$F0`. Thus the compared value is a class nibble in the high half of a table byte, not the metatile ID itself. This establishes index arithmetic and pointer use only; the actual block, tile-list and class-table contents are not described by these code paths.

The move check first calls `$86:9AB8` (stopped-arrival check). If that child reports no arrival, the class check uses these branches:

- When the byte at `$7E:09E1` is zero, class values below `$30` call the normal accept helper. Values `$30` or above fall through to a special `$7E:057C`/high-button-bit-`$80` gate; if that does not accept, a helper runs and the move is rejected.
- When `$7E:09E1` is nonzero and class is not `$40`, any nonzero byte at `$7E:09E0` accepts. With `$7E:09E0` zero, class `$30` accepts directly; any other non-`$40` class runs a helper and restores the player object before acceptance.
- When `$7E:09E1` is nonzero and class equals `$40`, acceptance requires nonzero `$7E:057C` and high-button bit `$80`; otherwise the normal helper runs and the move is rejected.

The normal accept helper updates the active world object’s `OBJECT_MOVING` byte to 1 and clears carry. Rejection sets carry. These are control-flow facts only; no source evidence here names classes `$30` or `$40` as land, water, or a particular vehicle restriction.

## Synthetic source-execution check

`tools/world_map_move_gate_test.c` calls the actual `$86:98DB` east-step and shared move-check implementation with a synthetic bus. It now passes 5,376 cases: the full 256-byte class input across active/inactive state, zero/nonzero vehicle kind, special-state zero/nonzero, and button bit `$80` clear/set; it additionally sweeps every byte value of vehicle kind, special-state, and the button byte in the relevant branches. The fake `$86:9AB8` child returns carry set so the code skips `$86:9A71`; class bytes are seeded directly in DP `$54`. The harness checks the stepped X word, returned carry/PC, object-moving byte, child call count, and stack restoration. The active zero-kind path's `$86:A1EC` child remains a boundary stub, so its internal restoration is not verified. These are synthetic branch inputs, not extracted world-map class-table bytes or terrain labels.

`tools/world_map_tile_class_lookup_test.c` calls the actual `$86:9A71` reader with synthetic pointer tables. Its 2,048 cases cross all 256 tile IDs with both list-sign branches and all four coordinate-parity offsets. For each combination, the synthetic class byte is drawn from the complete byte domain; checks cover block/list indexing, tile-ID-to-class-record `5*n+1`, `$F0` masking, returned PC, DBR restoration, and stack. This exhausts the byte-level lookup path but does not establish authored block words, tile IDs, class bytes, or map semantics.

## Vehicle activation and restoration

`$86:A1C5` (activate) reads the active object pointer, writes `$FFFF` to that object's Y field, sets the active-object selector to 1, clears the vehicle scene phase, sets `$7E:09E1` to `$FF`, indexes song data at `$86:A410` with the byte at `$7E:09E0`, and passes the selected song to `$86:D35D`.

`$86:A1EC` restores the player object selector and copies X, Y, and pose from the return-object record at `WORLD_MAP_OBJECT_TABLE + $1D`; it rebuilds animation through its child calls, clears `$7E:09E1` and world move phase, and selects song 0. In world-scene input handling, `EnterVehicleBody` and `LeaveVehicleBody` initiate animated transitions and update target-state/resource fields; they are separate from the per-step class gate.

The names used by `world_map_player.c` are context-specific aliases: `WORLD_VEHICLE_KIND = $7E:09E0` and `WORLD_VEHICLE_ACTIVE = $7E:09E1`. `world_scene.c` names the same addresses `WORLD_TARGET_STATE` and `WORLD_TARGET_PENDING`. The world encounter selector also reads `$09E1` as its special-selection condition and `$09E0` as a rejection lock. Treat these addresses as shared WRAM whose meaning depends on the current world-scene phase, not as permanently dedicated vehicle or encounter fields. The encounter/vehicle cross-reference is detailed in [world-map encounter selection](world-map-encounter-selection.md#shared-vehicle-state-aliases). The byte at `$7E:057C` and song-table payload values remain unnamed/unread in this report.

`tools/world_map_vehicle_activation_test.c` executes the actual `$86:A1C5` activation body for all 256 byte values of the vehicle-kind selector. Each case seeds a distinct synthetic byte at `$86:A410 + kind`; the fake `$86:E709` child supplies an object offset, and the harness checks its Y field becomes `$FFFF`, active-object selector becomes 1, vehicle phase clears, active flag becomes `$FF`, and the selected song byte is passed to `$86:D35D`. This exhausts the selector byte and source indexing path, not the authored song table or valid vehicle-kind set. The routine switches X/Y width with `SEP #$10` while Y is `$FFFF`; the high Y byte clears, so final Y is `$00FF`. This checks source register/memory effects on synthetic inputs, not authored song-table values or actual vehicle reachability.

`tools/world_map_vehicle_restore_test.c` executes the actual `$86:A1EC` restore path for all 65,536 possible 16-bit X values; the paired Y values form a bijection over all 16-bit words, while player-ID, pose and animation inputs sweep every byte value. It checks selector low-byte restoration while preserving the high byte, X/Y/pose copies from the return-object record, the four child calls and their order, clearing `$09E1` and `$11E3`, final A=0, return PC `$86:A217`, DBR, stack, and index/accumulator widths. The callback simulates the child routines; this does not establish their complete internal behavior or authored object/animation records.

## Vehicle scene phases

The public scene wrappers `Lufia2WorldMapRunVehicleScene03` and `...07` share `$86:A0B9/$86:A0C6` behavior. Both first write `$0200` to `$1204`, publish the selected scene animation, and step the 16-bit depth at `$11FC` toward `$0100`: values below target increase by `$10`, values above target decrease by `$20`, clamping at the target. Mode 7 additionally clears `$09E0` and sets scene control to 1; mode 3 sets scene control to 3. Thus animation selector and scene-control byte do not always match.

At target depth, the routine sets the active object's pose bit 0, calls animation setup, seeds the motion-record loader with X=`$DC6D`, Y=0, and enters a child-driven phase. It then sets scene phase `$17` at `$1243`; while the frame child does not set carry, the code decrements that phase and writes `$70 + word[$DC3B + 2*phase]` to `$16D3`, then runs the palette-frame path. On completion it copies 56 words from `$A6:B220..$A6:B2FE` into `$A6:0340..$A6:041E`, calls `$86:A0A2`, clears map-mode `$11DE`, restores the selected scene animation onto the active object, copies scene-control into the object's control field, and writes `$FFFF` to `$16CF`. It waits until the object's animation differs from 7; only scene-control 3 then calls player-object restore `$86:A1EC`. These are source-order and arithmetic facts; contents of `$DC3B/$A6:B220`, child semantics, scene reachability, and retail runtime timing are not established here.

## Input-to-transition dispatch

`Lufia2WorldMapReadPlayerInput` (`$86:9766`) first checks both world-position low nibbles against 8. If either is not 8, it only finishes the current player-motion update. At tile center, it copies tile coordinates to DP `$58/$5A`. If map mode `$11DE` is nonzero and resource ID is zero, it takes the view-input branch; otherwise it runs normal input dispatch, prepares motion, then dispatches the direction from the low nibble of DP `$47`.

`tools/world_map_scene_input_gate_test.c` executes the preceding `$86:96BC` scene-input gate for all 65,536 pairs of position bytes. It verifies the routine continues only when both low nibbles equal 8; at that point a zero-input fixture reaches the expected mode-0 child, while every off-center pair returns before child dispatch. This checks the alignment gate and return context with synthetic memory, not movement cadence or rendered-frame behavior.

In normal input dispatch, a negative `$09E0` state returns early. State 1 (the `$09E0 - 1 == 0` path) checks DP `$46` bits `$20/$80`; if neither is set it returns. Otherwise it reads the target-tile class and returns when it equals `$30`, or invokes leave-vehicle body `$86:A275` for every other class. For nonzero states other than 1, the action-button path runs. With state 0 and `$09E1` pending clear, it also takes that action-button path. With pending set, bit `$10` in `$46` can enter the target mode when `$09DF` is nonzero; bit `$20` can select an alternate scene when `$09DF >= 2`; otherwise it falls through to the action-button path.

The action-button dispatch first returns when bit `$80` in the current input byte is set. When pending is clear and that bit is not set, it calls moving-arrival check `$86:9AB1`; carry clear returns without transition, while carry set calls vehicle activation `$86:A1C5` followed by `$86:9F55`. When pending is set, target mode 0 returns, mode 1 calls enter-vehicle body `$86:A21B`, and modes above 1 first call `$86:A2E7`; the pair-phase byte `$11E2` then gates an alternate-scene call or the same enter-vehicle body. These are byte-level conditions and call targets only. Input-bit names, meanings of modes 1/2/other, authored target values, and reachable combinations remain unconfirmed.

This census joins the transition consumers to the movement/arrival and activation/restore routines, but it does not prove which controller buttons produce DP `$46/$47`, nor does it test any assembled retail frame or event sequence.

## Evidence limits

This maps source-level class lookup, movement gates, object fields, and activation/restore calls. Synthetic harnesses cover the lookup, east-step gate, activation, and restore bodies. It does not identify original table values, vehicle names, map-specific terrain, special button meaning, or event/script semantics; nor does it validate any route against the original ROM. Exact ROM-backed table and runtime evidence remain open.
