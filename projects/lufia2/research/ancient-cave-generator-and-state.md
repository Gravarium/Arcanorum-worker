# Ancient Cave generation, reset, and item carry

Source inspected at root revision `8c0c315d036ce38f48c18c1c766c78c7082e180b`, especially `lib/lufia2-decomp/src/cave/`, `cave/wram.h`, and the cave function metadata.

## Map-generation structure

- The generator clears a 256-byte room grid and 256-byte shape grid in bank `$7F`. The room grid is a 16×16 array; interior candidate rows use cell indices `$10` through below `$F0`, leaving a border.
- Room/corridor linking uses cell IDs and flag bits in the grid, a worklist in bank `$7F`, and explicit merge/fill passes. Room geometry is then converted into block/tile data, with decoration and tile-set selection from keyed tables.
- Generated map header sections are written at `$7F:F200` (entrance/stairs), `$7F:F400` (15-byte linked-room records), `$7F:F600` (8-byte room-point records), and `$7F:F800` (4-byte chest records). Header sections use `$FF` termination.
- Object placement checks the start/stairs and already placed objects. Chest placement has a separate proximity check. The generator has dedicated paths for story/scroll chests, room chests, equipment, consumables, and spells.

## Item selection and floor rules

The item catalog is read from bank `$96`. A candidate item must be field-usable, not excluded by either flag field, and within the floor price limit. For floors below the unlimited-price threshold `$3C`, the code computes a limit of 1,000 per floor step; at/above that threshold it sets the two-byte price limit to `$FFFF`. Items are split into two lists based on the item-use flag.

The source also defines a 16-bit chest payload and marks the different categories in its high bits. A story chest can be gated by a once-only seen flag; a scroll-chest path has its own floor threshold and probability check. Exact contents still come from ROM tables and game state.

## Random draws

The cave-specific random helpers call the game's random-byte routine, write the resulting bytes through the SNES Mode 7 multiplier registers, and read the multiplier result to scale a draw. The cave has three distinct helpers: scaled random-below, doubled random index, and a mean of two scaled draws. That average uses 8-bit addition/shift, so wrap and carry semantics matter. The cave is deterministic only with the full initial random state and the exact sequence of calls, including RNG consumed by child routines.

## Entry, exit, and defeat

Entry code snapshots selected ranges of game state, carries qualifying blue items from inventory/equipment, and prepares the cave party/inventory. Floor transitions call the generator and map/header setup. Exit scans/carries qualifying blue items, restores the backed-up game ranges through the SNES WRAM ports, then continues the original exit path.

Defeat switches to the cave inventory/reset mode, resets party state and optionally restores the initial item list, reloads capsule/party state, increments the cave defeat counter, and sets original field/reload flags. These are separate from host console reset and host savestates.

## Confirmed facts vs open work

The structures, constants, call paths, and source algorithms above are present in the pinned decompilation. The item/form/chest tables are ROM data references; they were not exhaustively extracted here. No exact ROM or live runtime fixture is available in this workspace, so the floor generator was not replayed or compared to an original emulator in this continuation.

Still open: exact generated floor map records for known seeds; complete table values and item pools; floor numbering and end/exit boundaries across every caller; RNG-state boundary interactions and random calls inside children; room-placement distribution; exact preservation/restoration span list; and a deterministic generation test matrix covering edge floors and capped loops.

## Next bounded validation

Use an exact ROM hash and preserved input SRAM/WRAM fixture, capture the RNG state before floor generation, then compare generated room/shape grids, link list, object/chest list, header sections, inventory, and final CPU/RNG state against the original instruction path. Keep generated maps and table bytes separate from host-side room/widescreen assets.


## Battle defeat map handoff

The field battle transition routes result 1 on map IDs `$F0` and `$F1` to `$84:8B9C` (`Lufia2AncientCaveDefeat`). The session loader treats destination `$F0` as the Ancient Cave generated-floor route and invokes `$83:9E31` when returning from another map; the generator assigns map ID `$F1` at floor `$63` (99). This statically identifies both special battle-loss map IDs as Ancient Cave session IDs. The defeat handler marks inventory mode `$FF`, calls the Cave party reset, increments the defeat counter with 16-bit wrap clamp, and stages field/reload flags. See [battle outcome report](battle-encounters-turn-order-and-outcome.md); original runtime/display behavior was not tested.
