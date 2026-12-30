# Field event leader occupancy toggles

## Scope and evidence

This report follows event handler IDs `$B6/$B7` from their pinned-source handler constants into actor-state and map-occupancy helpers. The source revision and submodule pins are recorded in [SOURCE_BASIS.md](../SOURCE_BASIS.md). Inspected `field/field_event_actors.c`, `actor/actor_movement.c`, `actor/party_scene.c`, and `system/wram.h`. No original ROM bytes or gameplay runtime were used.

## Handler entry and actor selection

The event handler constants are `EVENT_OP_B6 = $DBDD` and `EVENT_OP_B7 = $DBF5`; these are native handler addresses, not the contents of the ROM opcode dispatch table. `EventOpLeaderOccupancy` distinguishes the two by handler address:

- `$B6` sets bit `$02` at `$7E:0622`, the actor-state byte for actor slot 0, then calls `$83:FA12` to clear map occupancy.
- `$B7` clears bit `$02` at `$7E:0622`, then calls `$83:FA3F` to mark map occupancy.

Before either occupancy call, the handler saves the currently running event slot, temporarily stores actor slot 0 in direct page `$A7`, and runs actor-record offset resolution. It restores the event slot afterward. Thus the event's current actor slot is preserved while these operations target slot 0. The source does not establish a player-facing name or narrative purpose for state bit `$02`.

## Occupancy cell write contract

Both helpers derive the cell index from the selected actor's tile X/Y bytes. The clear helper at `$83:FA12` calls `$83:F9B6` through the map-cell-index child route, clears bit `$01` at `$7E:4000 + cell`, and then checks the selected actor's long state field at `$7F:E216 + slot`. If that field is at least 2, it also clears bit `$01` at `$7E:4001 + cell`.

The mark helper at `$83:FA3F` uses the same tile-coordinate-to-cell route and always sets bit `$01` at `$7E:4000 + cell`. It sets the second attribute byte at `$7E:4001 + cell` only when the long actor state is at least 2 and the actor's sprite byte at `$7E:05D2 + slot` is outside the inclusive range `$71..$73`. Otherwise it leaves the second attribute byte unchanged. The source comment calls this second condition “blocks its cell”; this report preserves that source label without assigning a game-facing actor class.

This produces an exact source ordering: event state-bit update, actor-slot-zero selection, tile-cell resolution, then first-attribute bit change and conditional second-attribute bit change. Clearing does not reset other bits in either attribute byte. Marking does not clear a stale second-attribute bit when the actor fails the blocking predicate; it simply skips that second write.

## Confirmed facts and open paths

Confirmed in the pinned source: handler IDs/addresses, the state-byte bit operation, temporary actor-slot selection and restoration, the selected tile-coordinate lookup, and the per-byte bit-0 update rules above. The helper is shared with other actor spawn/move/visibility paths, so the occupancy functions are not exclusive to these event opcodes.

Still unknown: which encoded `$B6/$B7` opcodes occur in authored scripts, which maps call them, actual slot-0 coordinates and attribute bytes, the full semantic meaning of `$7E:0622` bit `$02`, and visible behavior on a specific map. The numeric handler addresses do not recover the missing `$80:E5A4` ROM table words or script operands. No new synthetic fixture or ROM/runtime validation was run for this source trace.
