# Field event-list caller selectors

## Scope

`Lufia2FieldStartEvent` (`$80:E722`) receives an event-list pointer selector in X and a keyed-list selector in Y. The list lookup uses `(Y low byte) >> 1`; the first matching key supplies a relative script target. This note gathers caller paths where the pinned source explicitly stages X/Y, so the selector values can be reused when authored event lists are eventually extracted. It is not a census of every native call edge.

## Explicitly staged callers

| Caller path | X | Y | Derived list key | Evidence |
| --- | ---: | ---: | ---: | --- |
| Map-header startup event | `$0000` | `$001E` | `$0F` | `field_map_load.c`, `Lufia2FieldLoadMapHeader` stages X=0/Y=`$1E` before `$80:E722`. Existing composed harness checks this selector against a synthetic list. |
| Position event | `$0000` | `$0006` | `$03` | `field_event_triggers.c`, `Lufia2FieldStartPositionEvent`. |
| Object-graphics startup event | `$0000` | `$001C` | `$0E` | `field_object_graphics.c`, `Lufia2FieldStartObjectEvent`. |
| Object-VM header event, leader path | `$0000` | `$0012` | `$09` | `object_vm.c`, `ObjectStartHeaderEvent` called by `ObjectStartLeaderEvent`. |
| Object-VM header event, position path | `$0000` | `$000A` | `$05` | `object_vm.c`, `ObjectStartHeaderEvent` called by `ObjectStartPositionEvent`. |
| Object-VM header event, mode path | `$0000` | `$001A` | `$0D` | `object_vm.c`, `ObjectStartHeaderEvent` called by `ObjectStartModeEvent`. |
| Event opcode `$63` start-and-end | `$0000` | `$0000` | `$00` | `field_event_script.c`, `EventOpStartEventAndEnd`. |
| Battle return to field | `$0000` | `$000C` | `$06` | `field_battle_transition.c`, result-zero return path. |
| Pending-object initialization | `$0000` | `$0004` | `$02` | `field_pending_initialization.c`, pending-record setup before event start. |

The three `ObjectStartHeaderEvent` values are offsets passed by distinct VM paths. Their numeric keys are established; their map/script meanings are not.

## Direct native-listing call-token census

A scan of the pinned `recomp/program/usa.asm` finds 23 textual `JSL $80E722` instructions. The following 21 sites have an explicit constant X/Y pair staged in the nearby listing lines:

| Listing line | Guest address | X | Y | Derived key |
| ---: | ---: | ---: | ---: | ---: |
| 9,856 | `$80:DDEA` | `$0000` | `$0000` | `$00` |
| 10,817 | `$80:E7E6` | `$0000` | `$0006` | `$03` |
| 11,169 | `$80:EADC` | `$0000` | `$0004` | `$02` |
| 42,048 | `$83:8233` | `$0000` | `$0000` | `$00` |
| 42,270 | `$83:8456` | `$0000` | `$000C` | `$06` |
| 42,357 | `$83:852C` | `$0000` | `$0020` | `$10` |
| 42,396 | `$83:85A5` | `$0000` | `$0000` | `$00` |
| 47,599 | `$83:B4F2` | `$0000` | `$0000` | `$00` |
| 47,757 | `$83:B663` | `$0000` | `$001E` | `$0F` |
| 48,570 | `$83:BE21` | `$0000` | `$0002` | `$01` |
| 49,036 | `$83:C2A8` | `$0000` | `$0016` | `$0B` |
| 49,130 | `$83:C384` | `$0000` | `$000E` | `$07` |
| 52,372 | `$83:E268` | `$0000` | `$0012` | `$09` |
| 53,293 | `$83:EAAD` | `$0000` | `$000A` | `$05` |
| 53,442 | `$83:EC1C` | `$0000` | `$0018` | `$0C` |
| 53,610 | `$83:EDB9` | `$0000` | `$001A` | `$0D` |
| 53,771 | `$83:EF3C` | `$0000` | `$0010` | `$08` |
| 53,911 | `$83:F094` | `$0000` | `$0008` | `$04` |
| 54,550 | `$83:F7F2` | `$0000` | `$001C` | `$0E` |
| 89,472 | `$8E:B026` | `$0000` | `$0022` | `$11` |
| 89,746 | `$8E:B2A7` | `$0000` | `$0014` | `$0A` |

The remaining two direct tokens are computed routes:

- Line 10,835 (`$80:E80D`) computes Y from the matched point-record byte and copies the saved caller Y into X. It is the dynamic point-trigger route described above.
- Line 10,854 (`$80:E83E`) computes Y from the matched point-record byte and stages X=`$0002`.

Line 42,048 is the call at `$83:8233`. The sequential listing text at `$83:822C` reads `CPY #$00A2; BRK #$A0; db 00 00`, which initially hid the setup. The reconstructed continuation has an entry at `$83:822D`; starting at that byte, the locally encoded sequence is `LDX #$0000; LDY #$0000`, followed by the call at `$83:8233`. `Lufia2FieldContinueTriggerChecks` stages that pair after the pending-event child, and `field_pending_event_continue_test.c` captures X=0/Y=0 at the event-start child. This is an overlapping entry in the local listing; sequential text around `$83:822C` alone is not a reliable instruction boundary for that path. It still lacks fresh exact-ROM byte validation.

Reproduce the full count and guest-address mapping with `python3 projects/lufia2/tools/field_event_callsite_inventory.py`. The command walks the pinned listing using its `org` directives and the upstream instruction encoder; its regression test fixes all 23 `(listing line, guest address)` pairs, including line 42,048 at `$83:8233`. A line-only count is also available with `rg -n 'JSL \$80E722' projects/lufia2/upstream/Lufia2SNESRecomp/recomp/program/usa.asm`. The full pinned-listing scan finds 21 constant X/Y pairs (including the cross-entry at line 42,048) and two computed point-trigger pairs. The census covers textual direct-call tokens only; it does not resolve indirect calls, runtime reachability, map identity, or authored event-list bytes.

## Dynamic point-trigger path

`Lufia2FieldStartEventAtProbe` first searches three-byte point records. On a hit, it reads the matched record's leading selector byte, transfers the saved caller Y to X with `TYX`, doubles that selector, and transfers the result to Y before calling `$80:E722`. Therefore this route has a dynamic X inherited from the wrapper's entry Y and a dynamic list key derived from the matched point-record byte. The source performs the doubling in 8-bit A, so the resulting key is `(selector * 2 modulo 256) >> 1`, equivalent to `selector & $7F` for selectable bytes. `$FF` is the point-list terminator and cannot be a matching selector. The value is not established as an NPC ID. The exhaustive synthetic integration test verifies selectors `$00-$FE` across three X routes, but supplies no authored map records.

## Existing harness coverage

The repository already executes several of these staging paths with synthetic list/record bytes:

- `field_map_header_copy_pending_offset_test.c` composes map-header loading and event startup with X=0/Y=`$1E`.
- `field_point_event_trigger_start_test.c` covers the point-record-derived event start and the position-event Y=`$06` route.
- `field_pending_initializer_records_test.c` records X=0/Y=`$04` at the pending-object startup call.
- `field_point_event_selector_sweep_test.c` composes point-record lookup with event-list selection for all 255 selectable selector bytes across X=0, `$000A`, and `$8000`; it checks 765 successful source runs including pointer-table bank rollover. The `$FF` terminator miss is covered separately by `field_point_event_trigger_start_test.c`.
- `field_battle_return_test.c` records X=0/Y=`$0C` on the battle-return path.
- `field_object_event_start_test.c` executes the object-graphics caller with actor tile `(9,14)`, verifies X=0/Y=`$1C` selects synthetic key `$0E`, resolves the relative script target, and carries the probe coordinates into the event slot.
- `object_vm_header_event_start_test.c` executes the real object-script dispatcher for synthetic bytecode `E0/E1/E2`, routes to the leader, position and mode event handlers, and verifies keys 9/5/13 start their expected synthetic event target.
- `event_active_slot_start_end_test.c` executes opcode `$63` through a synthetic key-0 list.

The object-graphics Y=`$1C` path and all three object-VM header paths now have dedicated source harness coverage. These harnesses still use synthetic actor, script and event-list records. The fixtures above validate source execution and selector transfer, not authored map/list associations.

## Evidence boundary

These are source-defined caller inputs and key arithmetic, not retail event-list contents. Several other `$80:E722` call edges preserve or derive register state through surrounding services; they are outside this bounded table. The exact US ROM and exported `gamedata/` are absent from this workspace, so no row here is joined to a concrete map, NPC, text, or script body. The hash-gated extractor can inventory a selected map/X list once the verified ROM is available.

## Source references

- `lib/lufia2-decomp/src/field/field_event_script.c` (`Lufia2FieldStartEvent`, `EventOpStartEventAndEnd`)
- `lib/lufia2-decomp/src/field/field_event_triggers.c` (`Lufia2FieldStartEventAtProbe`, `Lufia2FieldStartPositionEvent`)
- `lib/lufia2-decomp/src/field/field_map_load.c` (`Lufia2FieldLoadMapHeader`)
- `lib/lufia2-decomp/src/field/field_object_graphics.c` (`Lufia2FieldStartObjectEvent`)
- `lib/lufia2-decomp/src/field/field_battle_transition.c` (battle return)
- `lib/lufia2-decomp/src/field/field_pending_initialization.c` (pending-object initialization)
- `lib/lufia2-decomp/src/actor/object_vm.c` (`ObjectStartHeaderEvent` and its three callers)
- `research/field-event-list-and-condition-records.md`
- `research/field-trigger-to-event-slot-path.md`
