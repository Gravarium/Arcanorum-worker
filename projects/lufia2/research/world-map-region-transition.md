# World-map region transition

Source inspected at the pinned root revision `8c0c315d036ce38f48c18c1c766c78c7082e180b`, primarily `lib/lufia2-decomp/src/world/world_scene.c` and `src/system/wram.h`.

## Region-list search

The child `$86:9EDD` is implemented as `Lufia2WorldMapRegionSearch` in `src/world/world_map.c`. It resolves the active world-resource pointer using the 16-bit offset at `$09EB`, loads the region-list offset from resource-header `+6`, and scans 9-byte entries in the selected data bank. In each record, byte `+0` is the candidate ID; a set high bit terminates the list with carry set. Bytes `+1/+2` are minimum X/Y and `+3/+4` are maximum X/Y. The remaining bytes are not interpreted by this search routine.

Each axis uses an unsigned half-open interval: `min <= point < max`. The minimum comparison accepts equality; the maximum comparison rejects equality. The scan increments X by 9 after each nonmatching record. On a hit, carry is clear and X points at the matching record. On the high-bit terminator, carry is set and X points at the terminator. The implementation includes a 65,536-entry handoff guard; its source comment says an unterminated ROM list would otherwise spin. These facts identify the lookup contract, not the contents or count of any authored region list.

## Record application path

`Lufia2WorldMapApplyRegionRecord` (`$86:9E4F`) first checks `$7E:09E1` (contextual target-pending byte). When it is nonzero and `$7E:09E0` equals 2, the function returns at `$86:9E70` before child calls or state writes.

Otherwise `$86:9E65` calls `$86:9EDD` after staging current map-tile coordinates at DP `$58/$5A`. This uses the region-list search contract above. If it returns carry set, the routine stores zero to current-region byte `$09ED` and returns at `$86:9E70`.

When a region is found, the routine clears world-map move phase `$11E3`, resolves the active object, reads its pose byte, and indexes the bank-$86 region-class table at `$86:9ED9 + pose`; the selected class byte is held at DP `$00`. It reads region fields through the bank value at DP `$10`. Relative byte fields used here are: region ID `+0`, parameters `+5`, destination word `+6`, and field-map ID `+8`.

The active-object resolver `$86:E709` is `Lufia2WorldMapIndexObjectRecord`. It writes the active object ID from A to SNES multiplier register `$4202`, writes stride `$1D` to `$4203`, reads the 16-bit product at `$4216`, adds the object-table base `$1469`, and returns the resulting record address in X. This helper performs no visible object-ID range check; the byte ID's largest product with `$1D` fits in 16 bits before the base addition. The actual object table bytes and valid ID domain are still dependent on authored/runtime data.

The current region ID at `$09ED` has two source-defined cases. If its negative flag is set, the current record's ID is written there and the function returns without staging a field destination. If it is nonnegative and equals the record ID, the function also returns without transition. If it differs, the region destination is applied:

- Record map ID is copied to field map byte `$05AC`.
- Parameter byte `+5` is copied as-is when it is below `$F0`; otherwise the low nibble is ORed with the selected pose-class byte at DP `$00`.
- Destination word `+6` is copied to field destination X at `$05B0`; the computed parameter is copied to `$05B2`.
- The low-byte world-map tile X/Y values at `$11F2/$11F4` are copied to the two-byte last-region-tile pair at `$09E6/$09E7`.
- Child calls `$86:D37D`, `$86:D397`, and `$86:D32D` run in that order. The wrapper then restores the saved region stack from `$09E8`, DBR, and status before returning at `$86:9ED8`.

These are control-flow and field-transfer facts. The class table bytes, authored region records, destination meanings, and caller/runtime conditions are not validated against a retail ROM here. The names “current region” and “class” follow source identifiers; the parameter prefix behavior does not identify player-facing labels.

## Caller and downstream field handoff

The mapped caller is `RunWorldMapFrames` (`$86:925C`), which reaches `$86:9E4F` only when both world-position low nibbles equal `$08`. In that same centered-tile block it then calls `$86:9C71` and `$86:9ADB`; the region routine is therefore part of per-frame world-map processing, not itself a direct call to `PrepareSessionMap`.

The region routine's three final children are `$86:D37D`, `$86:D397`, and `$86:D32D`. The source wrappers resolve them to fade start, fade wait, and world display/scene reset. After those return, `$86:9E4F` restores saved stack, DBR, and status and returns to the caller. The surrounding frame loop then continues its world-map child sequence. No call edge from this routine to `$83:ACB7` (`Lufia2FieldBeginSessionSetup`) or `$83:B18E` (`PrepareSessionMap`) appears in the mapped body/caller chain.

The field-session code provides a concrete consumer path for these bytes on world-map setup. `PrepareSessionMap` (`$83:B18E`) calls `EnterWorldMap` when reload bit 4 is clear and `$05AC < 2`. `EnterWorldMap` calls `$86:919E` (`Lufia2WorldMapRunSession`) at `$83:B21C`. At entry, `$86:919E` runs child `$86:CDF5`, then `$86:9BCA`; when the latter returns carry clear, it reads destination X `$05B0` and Y `$05B1` separately, passes each through child `$86:91FE`, and writes the returned Y registers to world position words `$11E8/$11EA`. `Lufia2WorldMapCellCenter` at `$86:91FE` computes `(input & $FF) * 16 + 8` in 16-bit A, transfers the result to Y, then returns with M=8-bit. Thus each destination byte becomes the center coordinate of its 16-pixel world-map cell. The routine then reads `$05B2`, initializes the world player's pose byte, and increments that byte for each of the comparisons against `$40`, `$20`, and `$00` that is not equal. It proceeds to world-frame preparation.

`tools/world_map_cell_center_test.c` executes the real `$86:91FE` body for all 256 byte inputs and checks the formula, return boundary, output Y and width state; an additional case checks decimal mode hands off at the entry address. This verifies the byte-level contract and the setup caller: the region record's 16-bit destination word is stored over `$05B0/$05B1`, then the world-map session path reads those two bytes separately as X/Y inputs; the parameter byte is consumed as a pose-selection input. It does **not** show that applying a region record re-enters `PrepareSessionMap` or `$86:919E`: `$86:9E4F` returns to the active world-frame loop after fading/resetting, and its mapped caller continues world updates. Thus downstream consumption is confirmed for world-map entry, while the control-flow link from a live region change to a later entry/reload remains unresolved. Authored coordinate/parameter values and retail runtime timing are also open.

## Comparison with field-loop transition dispatch

The field-loop dispatcher provides another boundary check. `Lufia2FieldPrepareFrame` (`$83:8000`) selects a map change only when actor-state bit `$80` is clear, field requests are zero, and field-flags bit `$80` is set; it then checks reload-flags bit `$08` for the transition path, or field-flags bit `$08` for the map-change path. Otherwise bit `$20` selects scene change, and the frame continues normally. `Lufia2FieldApplyAreaTransition` sets field-flags bit `$80` as part of its own setup. In contrast, the mapped writes in `$86:9E4F` update `$05AC`, `$05B0/$05B1`, `$05B2`, last-region tile bytes and world-map state, but do not set `$05B5` field flags or `$05B3` reload flags. Its mapped fade/reset children also return to the world-frame caller. This rules out a direct trigger via the inspected region body's own stores and mapped return path; an indirect child side effect or later caller outside this chain is still possible and remains unproven.

One field-side writer for those dispatcher gates is visible in the event VM: `EVENT_OP_86` sets field-flags bit `$80` and reload-flags bit `$08`; `EVENT_OP_A2` sets field-flags bit `$20`. The event-area transition handler separately sets field-flags bit `$80` and derives reload flags from its indexed record. These establish known field-event routes that can arm the dispatcher. No mapped call from `$86:9E4F` to these event handlers, or evidence that the region record starts one, was found; authored event/script linkage remains unknown.

## Synthetic source-execution checks

`tools/world_map_region_gate_test.c` calls the actual `$86:9E4F` body for two isolated early branches. One checks pending `$01` plus state `$02` returns before invoking the region-search child and leaves the region ID and move phase untouched. The other gives the search child carry set and checks `$09ED` is cleared while move phase remains unchanged. Both verify return PC and stack/DBR context.

`tools/world_map_region_search_test.c` executes the real `$86:9EDD` search and its actual resource-pointer resolver on synthetic resource/header/record data. Three cases cover inclusive lower X/Y edges, exclusive upper X/Y edges, advancing by one 9-byte record, a sentinel no-hit, returned carry/X/DBR/stack state, and the DP data-bank byte. These are synthetic data only.

`tools/world_map_region_apply_test.c` runs a synthetic found-region record through the actual `$86:9E4F` wrapper and real `$86:9EDD` search. It also executes `$86:E709` through the real multiplier-backed object indexer using object ID 2; the synthetic hardware bus computes `$4202 × $4203` and exposes `$4216/$4217`. Its one case verifies a changed region ID reaches destination staging: map ID `$56`, destination word `$1234`, parameter `$F3` combined with synthetic pose class `$08` to `$0B`, low-byte tile pair `$0B/$15` at `$09E6/$09E7`, and move-phase clear. The wrapper's `$86:D37D`, `$86:D397`, and `$86:D32D` children dispatch to the actual start-fade, wait-fade, and reset-display APIs; reset-display also runs actual `$86:A2C6` target reading and `$86:D3A5` blank-display setup. The wait-fade path runs actual `$86:973E` disable-display and `$86:974F` frame-wait routines. The synthetic memory callback advances NMI counter `$0040` on alternate reads and clears fade control to model an NMI completing one frame; this checks the source polling path, not real NMI timing. It also checks child order and saved DBR/status/stack restoration. No authored tables, ROM bytes, or retail transition were run.
