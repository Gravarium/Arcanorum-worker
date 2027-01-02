# Field event apply-area-transition handler

## Scope and evidence

This report follows `EVENT_OP_APPLY_AREA_TRANSITION` (`$80:E50B`) from its single script operand through `$80:BFAA` header lookup and `$83:B76E` area-transition preparation. `$80:E50B` is the handler address in the source enum, not a confirmed script byte ID. The enum has no byte-ID annotation for this handler, and the original dispatch table and map-header payload are unavailable.

Relevant source:

- `upstream/Lufia2SNESRecomp/lib/lufia2-decomp/src/field/field_event_actors.c`
- `upstream/Lufia2SNESRecomp/lib/lufia2-decomp/src/field/field_object_lookup.c`
- `upstream/Lufia2SNESRecomp/lib/lufia2-decomp/src/field/field_area_transition.c`
- `upstream/Lufia2SNESRecomp/lib/lufia2-decomp/src/field/field_menu.c`
- `upstream/Lufia2SNESRecomp/lib/lufia2-decomp/src/system/wram.h`

## Operand and record lookup

The handler reads one byte with the bank-aware event-byte reader `$80:E8B9`; the byte is used as the key for a scan in the staged map-header window `$7E:F000`. Before the lookup it places stride 9 in the accumulator's high byte and starts X at 6. `$80:BFAA` first reads a 16-bit list offset from `$7E:F006` and loads that value into X. It then scans record keys at `$7E:F000 + X`, advancing X by 9 until a key matches or the `$FF` terminator is found. The routine returns X at the matching record, sets carry for the terminator, and has a 65,536-iteration analysis bound. This is one area-transition record list sharing the `$F000` workspace; it should not be conflated with other lists staged there with different offsets and strides.

The found record is consumed by `$83:B76E` at these offsets from the matching X:

| Record offset | Destination/state written |
| --- | --- |
| `+5` | `WRAM_FIELD_DESTINATION_PARAMETERS` |
| `+6` | `WRAM_FIELD_DESTINATION_X` |
| `+7` | `WRAM_FIELD_DESTINATION_Y` |
| `+8` | Optional destination map override; `$FF` means keep the current map ID |

The current map ID is also copied to `WRAM_FIELD_TRANSITION_SOURCE_MAP` and initially to `WRAM_FIELD_DESTINATION_MAP`. It sets `WRAM_FIELD_FLAGS` bit `$80` and initially writes reload flags `$06`. A non-`$FF` map override replaces the destination map and changes reload flags to `$02`. With no override and destination map `$F0`, it also clears reload-flag bit `$04`. If parameter high nibble is `$F`, the low nibble is retained and the high nibble is replaced by the low byte of `WRAM_UNK_7E066A` shifted left four bits; no semantic label is assigned to that WRAM byte.

## Low-nibble branches and continuation boundaries

After destination preparation, `$83:B76E` dispatches on the low nibble of destination parameters:

- **0:** if `WRAM_FIELD_FLAGS` bit `$08` is set and destination map is nonzero, it calls `$84:8766` with A=`$18`; otherwise it returns without that child call. `$84:8766` is the deferred-sound queue routine. The event adapter does not inline that target and can hand off there.
- **1:** sets the actor slot to 0; runs `$83:AB4F` to rebuild actor record offsets; derives a command from `WRAM_ACTOR_FACING` and table `$83:C1A5`, adds `$79`, and invokes `$83:D350`; then invokes `$83:E033` with A=`$32` to set object draw flags.
- **7:** invokes `$83:B82F`, which has a source implementation as `Lufia2FieldRefreshMenuSelection` in `field_menu.c`. The current `EventAreaChild` adapter does not dispatch this target itself and reports a child handoff there; that boundary must not be described as a completed synchronous transition.
- **Other values:** no additional child call is taken by the inspected `$83:B76E` branch; it returns after writing the destination/reload state above.

The event handler saves the direct-page actor-slot value before lookup/transition and restores it afterward through `$80:EA50`, which also refreshes actor record offsets. The mode-specific child paths, map header bytes, and exact outer transition continuation remain data/runtime-dependent.

## Confirmed and unresolved

**Confirmed from pinned source:** one byte operand; a 16-bit list offset selected through header field `$7E:F006`; key lookup from the selected `$7E:F000 + offset` with stride 9; the record fields at `+5..+8`; source/destination map and reload-flag writes; the high-nibble substitution rule; and the low-nibble 0/1/7 branches and their child targets.

**Unresolved:** script opcode byte ID; key-to-record matches; actual record fields and destinations; the meaning of the dynamic parameter and mode values; child continuation behavior on the original runtime; and whether a particular area-transition path executes for any authored map. No ROM-backed event record or gameplay run was available.

## Synthetic mode test

`tools/map_area_transition_mode_test.c` executes the actual local `$83:B76E`
transition-preparation body with synthetic map/header records and a child
callback. Six targeted cases confirm ordinary parameter/map propagation, the
`$F` high-nibble substitution, map-override reload flags, the gated mode-0
deferred-sound call, the mode-7 menu-selection child, and the map-$F0
reload-flag special case. Two additional mode-0 cases cover both false sides
of its gate: flag `$08` set with destination map zero, and flag `$08` clear
with destination map zero. A further 16-case matrix covers every low nibble of
the destination parameter: mode 1 calls the actor-offset, facing-command, and
draw-flag children in order; mode 7 calls the menu-selection child; modes 2–6
and 8–15 make no child call; mode 0's child remains gated by field flag `$08`
and a nonzero destination map. The matrix also checks staged destination and
reload state. Finally, the harness exhausts all 256 values of the dynamic byte
against all 16 low-nibble modes (4,096 combinations). For a parameter whose
high nibble is `$F`, the resulting byte equals `((dynamic & $0F) << 4) | mode`,
confirming the four 8-bit shifts discard the dynamic byte's high nibble while
preserving the mode nibble. It then covers all 256 current map IDs with no
override: `$F0` clears reload bit `$04` from initial `$06`, while every other
map ID retains `$06`. Each
non-sentinel override `$00-$FE` is also tested and becomes the destination map
with reload flags `$02`; `$FF` remains the no-override sentinel covered by the
targeted routes. Two explicit cases also prepare Cave destination `$F0` from
current source maps `$42` and `$00`; both preserve the source map in
`WRAM_FIELD_TRANSITION_SOURCE_MAP`, which gives the downstream `LoadSessionMap`
guard a nonzero and zero case respectively. The harness now passes 4,633 checks
total. These fixtures
test local
mode arithmetic and dispatch; they do not execute the `$80:BFAA` record search,
establish authored exit keys/records, or verify scene/transition continuations
against ROM data.

`tools/event_area_transition_integration_test.c` additionally composes the
actual `$80:E50B` event handler, `$80:E8B9` operand reader, `$80:BFAA` header
record finder, `$83:B76E` transition helper, and actor-slot save/restore. Three
synthetic routes pass. For matching key `$03`, the finder resolves `$F020` via
the `$7E:F006` list offset; the record supplies parameters `$02`, destination
`$34/$56`, and no map override. For missing key `$04`, the finder stops at an
`$FF` record key. The `$80:E50B` handler does not branch on the finder's carry
before calling `$83:B76E`; it consumes the terminator record's `+5..+8` bytes.
With those synthetic bytes zero, the prepared destination map/coordinates and
parameters are zero and reload flags become `$02` through the non-`$FF` map
override path. A third route leaves the key missing but gives the terminator
the nonzero payload `$02,$34,$56,$FF`; the transition consumes those bytes and
prepares the corresponding destination using current map `$04`. All three
routes check all five child targets, cursor advance and stack/DBR restoration.
This shows local control flow only; authored terminator payload and missing-key
reachability are unknown.
