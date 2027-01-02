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

## Dynamic point-trigger path

`Lufia2FieldStartEventAtProbe` first searches three-byte point records. On a hit, it reads the matched record's leading selector byte, transfers the saved caller Y to X with `TYX`, doubles that selector, and transfers the result to Y before calling `$80:E722`. Therefore this route has a dynamic X inherited from the wrapper's entry Y and a dynamic list key derived from the matched point-record byte. The value is not established as an NPC ID. Existing tests verify the operation with synthetic records; they do not supply authored map records.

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
