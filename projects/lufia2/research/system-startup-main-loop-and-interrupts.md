# Startup, main loop, and interrupt boundary

Source inspected at root revision `8c0c315d036ce38f48c18c1c766c78c7082e180b`, especially `src/main.c`, `src/lufia2_runtime.c`, and `src/lufia2_game_info.c`.

## Desktop startup order

1. The host resolves a positional or launcher-selected ROM path, anchors the working directory to the executable, migrates legacy SRAM, creates missing INI defaults, and loads host/game configuration.
2. It loads the game image, selects the Japanese program path where applicable, applies language data or the selected Frue patch, extracts optional ROM UI panel assets, initializes map/Mode 7 host overlays, and resolves an MSU pack.
3. It initializes SDL and keybindings, installs host/recomp hooks and optional port patches, then creates the SNES core with `SnesInit`.
4. It ensures the SRAM directory and reads battery SRAM before the first guest frame; video/audio/achievement/rewind/savestate facilities are initialized.
5. The main loop processes host events and state-generation changes, handles menus/rewind/pause, reads input, then calls `RtlRunFrame(input)`. It advances MSU, runs PPU draw/capture, host overlays, achievements, rewind and presentation.

This describes host order in this source revision; option-gated patches and platform-specific boot paths can alter the details.

## Guest frame and interrupt ownership

`Lufia2RunOneFrame` uses a master-clock frame deadline. On the first call it initializes the 65816 state from the reset vector, preserves already-accounted host/core master and CPU cycle totals, starts the audio clock, initializes enabled native patches/hooks, and runs from the reset PC to an interpreter/native boundary.

On later calls, enabled NMI is run first with an interrupt frame at the saved resume PC; then execution resumes to a boundary. A native reset handoff resets the resume PC and schedules the warm-reset continuation. IRQ processing is connected to the PPU timeline build. Errors set the runtime failure state and report the entry/resume/frame context.

The build has several compile-time execution routes (hybrid LLE/AOT, optional native continuations, exact timing, native-wait/actor/DMA optimizations). A single source function name does not mean every build uses the same scheduler or binding set.

## Reset and snapshot relation

The host game-info registration uses `Lufia2ResetRuntime` as initialize and hardware-reset callback, has no separate session-reset callback, and sets minimum host snapshot version 9. Snapshot save/load hooks carry extra execution, MSU, SPC, and APU clock state. Console reset is described in the separate persistence report; game SRAM is retained across that host reset.

## Limits

This pass maps source ownership and ordering. It did not run a ROM boot or capture a fresh runtime trace. The exact boot-time cycle behavior, all interrupt timing variants, and interaction between every optional optimization and build configuration remain unverified here. The source checkout also does not include the user's ROM, so language/patch selection and initialization against that ROM cannot be reproduced from this workspace.

## Boot-time state-6 title dispatch

The boot handler compares the controller word at direct page `$46` with `$3000`. If equal, it writes `$06` to direct page `$30` and calls `$82:E746`; otherwise it skips this title-state dispatch and hands off to `$80:8281`. The user-facing meaning of the `$3000` controller combination is not assigned here.

The checked-in USA listing resolves title-dispatch state 6 at `$82:E757` to `$82:E87B` (`Lufia2MenuOpenClearedSaveSelection`). That routine prepares the save-selection screen, resets the menu selection reference, and calls `$82:E8B2`. The save-mode dispatcher `$82:E8CB` has `$28 EE` at `$82:E8DA`, so mode 6 resolves to `$82:EE28` (`Lufia2SaveRunEraseSelection`) if the mode remains 6 after the opaque `$82:F660` child called by `$82:E8B2`.

This is a conditional boot-time save-selection/erase-menu route, not evidence that the game starts a new adventure. No erase is inferred without the confirmation path, and the `$3000` input meaning and child side effects remain unverified. The address bytes were reproduced from `recomp/program/usa.asm` using `scripts/program_listing.py`; this is listing-derived, not a comparison with the user's separate ROM.

## Field-session start and selection/resume fork

`Lufia2StartFieldSystem` (`$80:8281`) switches the program bank to `$83` and hands off to `$83:ACB7` (`Lufia2FieldBeginSessionSetup`). That routine marks `$7E:0520 = $FF`, calls `$83:ADCA` (`Lufia2FieldResetScene`), then tests bit 7 of direct-page `$47`.

- If DP `$47` bit 7 is clear, the routine writes map ID and destination map `$02`, destination parameters `$00`, `$7E:05B8 = 1`, destination X `$06`, reload flags `$01`, and `$7E:099D = $FF`, then enters `PrepareSessionMap`.
- If DP `$47` bit 7 is set, it runs `RunSessionSelection`: this resets scene state, prepares display/NMI state, sets DP `$30/$31` to zero, and calls `$82:E746` (`Lufia2TitleStateDispatch`). The state-zero USA-listing table entry at `$82:E74B` is `$82:E75D` (`Lufia2TitleOpenSaveSelection`). That caller initializes save-selection state and invokes `$82:E8B2`; if its mode remains zero after `$82:F660`, `$82:E8CB` dispatches to `$82:E941` (`Lufia2SaveOpenMenu`).

After the title/save selection returns, `RunSessionSelection` tests bit 7 of `$7E:0B51`. If set, it calls `Lufia2FieldResumeSessionSetup` (`$83:AD23`) to restore the saved field context. If clear, it enters `SelectSessionDestination`; that routine tests bit 2 of `$7E:0B51`, then writes destination map `$03` when clear or `$68` when set (both with parameter `$02` and destination X `$03`) before entering `PrepareSessionMap`. On the set branch it also writes `$07` to reused state byte `$7E:0A7F` and calls `$82:C352` (`Lufia2CapsuleSetAll`) before preparing the map; the clear branch makes neither assignment in this body.

Before testing DP `$47`, `$83:ADCA` calls `$81:EC35`, which calls `$81:EC56` to initialize default party/inventory/capsule records. For an empty selected save slot, the title-selection helper sets `$7E:09C2 = 6`; the mode-zero menu path then tail-jumps into name entry and returns to the title selection caller. The name-entry path stores `WRAM_MENU_LIST_INDEX` in `$7E:0B51`, while the valid-slot path in `$82:EA3B` sets bit 7 in `$7E:0B51` after loading. The save UI builds four slot rows and passes the same list index as the slot selector, giving the empty-slot result the slot-ID domain `$00..$03`. Bit 7 is clear for all four values, so all enter `SelectSessionDestination`. Its mask `$02` is clear only for slot indices `$00/$01`, selecting map `$03`; indices `$02/$03` set that bit, selecting map `$68` and setting `$0A7F=7` for the capsule-set-up child call. Both routes use parameter `$02` and destination-X selector `$03`. The source-mapped destination split is confirmed, while the reason for the slot-index split and map names remain unknown. The semantic meaning of DP `$47` bit 7 and `$0B51` bit 2 outside this path remains unknown.

`PrepareSessionMap` handles the selected destination through map display preparation, map loading, position installation, optional actor installation, and `StartSessionMap`, which hands back to `$83:8000`. For the empty-slot name-entry route, map `$03` loads, position and matching-map actor installation run, and the normal setup handoff reaches `$83:8000` (`Lufia2FieldRunLoop`). This source map identifies the first field-loop entry but not map `$03`'s authored content, initial tile coordinates, first script payload, later record mutations, or a ROM-backed runtime trace.

## Destination installation and field-loop handoff

`PrepareSessionMap` runs `PrepareMapDisplay` first. With reload flag bit 4 clear, it compares the map ID against `$02`: values below 2 enter `EnterWorldMap`; values 2 or above enter `LoadSessionMap`. After a normal load result, it installs the resolved session position. If the position helper returns Z set, it installs matching-map session actors, then calls `StartSessionMap`. `InstallSessionActors` examines descriptor indices 0–62 and writes matching-map entries through a separate 40-slot actor table; see the capacity report for the missing per-map bound proof.

`InstallSessionPosition` clears both field-layer scroll-speed bytes and routes the position through `$80:C05C` on three reload-flag paths. `$80:C05C` is `Lufia2SceneReadActorCell`: it uses the supplied selector to read a scene record through `$80:BFAA` and copies record bytes at offsets `+1/+2` into the pending position. A fourth flag path copies the destination X/Y bytes directly. The selected position is then written to `$7E:05BD/$05BE` and direct-page `$9F/$A1`; the destination X value is therefore not itself necessarily a final tile coordinate.

`StartSessionMap` copies direct-page tile X/Y to the active actor tile coordinates, resets the actor-slot cursor, derives facing from the high nibble of destination parameters, and runs map/actor, visibility, window, and NMI setup services. Its ordinary completion handoff is `$83:8000` (`Lufia2FieldRunLoop`); several explicit branches in the routine also return there after their own setup sequence. This closes the session setup to field-loop boundary, but not the scene scripts, map assets, initial visible frame, or runtime path selected by unavailable table/state values.


### Position record lookup details

The `$80:C05C` address used by `InstallSessionPosition` is verified as `Lufia2SceneReadActorCell`, not a generic destination-coordinate converter. Its source selects a record via `$80:BFAA`; on a successful lookup it copies `$7E:F001/$7E:F002`-relative record bytes into pending X/Y fields `$7E:120A/$7E:120B`. On a failed lookup it zeros those position fields and returns carry set. `InstallSessionPosition` then copies the pending fields to the active session tile coordinates `$7E:05BD/$7E:05BE` and DP `$9F/$A1`.

For the direct map-2 branch, setup writes destination X selector `$06` and reload flags `$01`; this enters the reload-bit-0 path and passes `$06` to `$80:C05C`. For the empty-slot map-3 branch, selector `$03` is passed by the same reload-bit-0 path. In each case the resulting tile coordinates depend on scene-record contents read through `$80:BFAA`; those runtime record bytes are not documented or available in this workspace. Destination X is a selector here, not a confirmed tile coordinate.

### Map-2 position selector and scene-record search

The `$80:C05C` call packs the lookup inputs as key `$06` and stride `$03` for `$80:BFAA` (`Lufia2FieldFindHeaderRecord`) and sets X to `$0E`. The search body first reads a 16-bit list offset from `$7E:F000 + X`, so this caller obtains it from `$7E:F00E`; it then sets DB to `$7E` and checks each candidate key at `$7E:F000 + listOffset`. It advances by 3 bytes until the key matches or key `$FF` terminates the list. A found key returns carry clear with X at the matching record; `$80:C05C` copies record offsets `+1/+2` to pending X/Y. If the list terminates first, `$80:C05C` zeros pending position and returns carry set.

For direct map-2 setup, destination X `$06` therefore means “search key 6 in the current scene-record list” at this source boundary. The exact starting offset, whether key 6 is present for map 2, and the two bytes of the matching record are data/runtime facts not present in the static source map. The final session tile remains unknown until those inputs are available.

### Map-header producer and record-list boundary

`Lufia2FieldLoadMapHeader` (`$83:B618`, `field/field_map_load.c`) identifies the producer for the `$7E:F000` workspace. For ordinary maps, `MapHeaderSource` indexes the map-header pointer/bank tables at `$CF:FCBC/$CF:FCBE` with `map_id * 3`; for caves it uses the staged cave header pointer/bank. It loads the selected header pointer into X, sets Y to `$F000`, and reads the first word through that pointer into A. The child at `$83:057D` is bound to `Lufia2RamBlockMove`, which copies `A + 1` bytes from X to Y using the bank operands in its RAM move stub. After the child returns, the routine sets DB to `$7E` and reads header fields from the `$F000` area. This establishes that the map header is copied into the same WRAM region searched by `$80:BFAA`; the first word's format meaning is not named by this path.

This narrows the earlier producer question but does not reveal the map-2 header bytes. `$80:BFAA` uses the caller's incoming X as an index into a header offset field; the initial-position caller supplies `$0E`, so its three-byte key/X/Y list starts at `$7E:F000 + value_at_$7E:F00E`. A separate consumer in `MapHeaderPublishObjectAttributes` reads another header offset from `$7E:F016/$7E:F017` and walks ten-byte object records in the same loaded header. These are distinct internal record views within the header buffer; their exact data relationship is not established without the map-header payload.

The field graphics loader also indexes scene metadata through `$CF:FBA6/$CF:FC98` into `$7F:D0F5/$7F:D0F7` and `$7F:EC00/$7F:ED00`, and its graphics consumer reads a separate ten-byte object-record list through `WRAM_FIELD_HEADER_OBJECT_RECORDS_OFFSET`. Those arrays are not the `$7E:F000` map-header buffer. Keep them separate when reasoning about the initial position lookup. The map-2 pointer/bank, value stored at `$F00E`, key-6 presence and X/Y bytes remain unknown in this workspace.


### Default data payload availability

The initializer's code path and copy/unpack algorithm are present, but its source block `$85:B2A1` is not present in the checked-in USA code listing: the first listed bank-$85 origin is `$85:B452`. The listing assembler fills unlisted payload areas with zero, so the assembled listing cannot provide genuine default names, party stats, inventory entries, or the exact record bytes. No `.sfc`/`.smc`/ROM archive is mounted anywhere under the current `/workspace`. The source's named address and counts are reproducible; the actual US-ROM payload remains unavailable in this environment.


### Map-3 initial scene-record lookup before the field loop

For the empty-slot destination, `SessionDestination` writes `$7E:05B8 = 2`, map ID `$03`, destination-X selector `$03`, and reload flags `$01`. `StartSessionMap` takes the reload-bit-0 path: it loads `$7E:05B8` into A, sets X to 4, and calls `$80:C12E` (`Lufia2SceneScriptFindRecord`). The finder uses A as the byte key to match in the scene-record list and X as the record-list offset selector, using the map-specific `$7E:099E/$09A0` scene-record base/bank. On its normal match path, the caller stores returned Y at `$7E:09B7`, calls `$83:BB76` (`Lufia2FieldPrepareEventControl`), then `$80:9CB8` (`Lufia2TextEngineStep`) before handing off to `$83:8000`.

This establishes a first map-3 scene-record lookup key of `$02` and the initial text-engine entry point on the normal path. It does not establish that the key is present, the returned offset, the script bytes, or which first event/dialogue operation runs; those require the absent map-3 scene-record payload. The map `$03` ID and selector `$03` remain distinct: the former chooses the map table entry, while the latter is passed to the position-record lookup described above.


The scene-record table payload is absent as well: source indexes `$87:8010` (`SCENE_RECORD_TABLE`) by `map_id * 8`, but `recomp/program/usa.asm` contains no bank-$87 `org` section. The listing assembler therefore cannot provide Map 3's record base/bank or the searched `$02` entry. This is why the first script lookup is structurally traced but not resolved to a concrete script.


### First field-loop frame boundary and action priority

`Lufia2FieldRunLoop` (`$83:8000`) forces A/X to 8-bit, pushes the program bank into DB, and starts `RunFieldFrames(wait_first = true)`. Therefore the first loop iteration calls `$83:900C` (`Lufia2FieldWaitForNextFrame`) before inspecting field flags. The frame selector then sets the sound command to `$FF` and applies this priority:

1. If `$7E:057C` is nonzero and the second controller high byte has bit `$10`, return to the wait path.
2. If actor-state bit `$80` is clear, no field request is pending, and field flag `$80` is set: reload flag `$08` selects transition; otherwise field flag `$08` selects map change. The consumed field flags are cleared.
3. Field flag `$20` selects scene change and is cleared.
4. Otherwise run the normal field-update services.

The static loop bounds one `RunFieldFrames` call to 4,096 iterations before handing off again at `$83:8004`. For the map-3 empty-slot path, this establishes the first frame wait and branch order. The actual first action depends on controller, actor, request, and field-flag values produced during the preceding scene/script setup; without Map 3 data and a runtime trace it is not assigned here.
