# Field movement and collision boundaries

Source inspected at root revision 8c0c315d036ce38f48c18c1c766c78c7082e180b, notably actor/actor_movement.c, actor/actor_secondary.c, field/field_indexed_probes.c, field/field_probe_direction.c, and actor/field WRAM metadata.

## Coordinate and actor state

- Actor records keep tile X/Y and separate fine-position X/Y. Fine coordinates are converted to tile coordinates by shifting right four bits; the carry from the final shift participates in the original rounding operation. A signed 8-bit per-step operand is sign-extended and added to a 16-bit fine coordinate.
- Directional actor-step dispatch reads a bank-$83 table and changes one probe coordinate by one tile in each of four cases. Unknown table targets are handed back to the interpreter.
- Actor map occupancy is published at the actor's current tile. The code sets an occupancy flag in the field-map attribute plane; a separate blocking-attribute plane is also marked for solid actors. Solidity begins at actor state 2, with sprite IDs $71 through $73 exempted from cell blocking.

## Field collision checks

- The four directional collision routines probe map-cell attributes, apply direction-specific masks, and in some cases probe an additional cell or the second attribute plane when the collision span is at least two.
- The masks are explicit in source: down checks $9B then optionally plane 1; left checks $20 and a prior-X cell with $8B; up checks $10, optional plane 1, and a prior-Y cell with $8B; right may advance X one extra cell for a span of at least two, then checks $AB. These values are bit masks, not complete semantic names for the underlying map flags.
- Separate lower-height probes sample diagonal/down cells, compare metatile height values, and allow the original height codes 8 or 9 through specific branches. Collision and elevation checks therefore compose from cell attributes, object occupancy, probe span, and height data.
- The generic direction-blocked helper selects a target from the original ROM direction table and reads one of two masks ($10 or $20) from the probed cell. It returns blocked state through carry. The player's action path also has explicit collision probes before claiming an actor or initiating a push.

## Map cell lookup

Tile/map attribute access is derived from probe coordinates and the active field layer's base/offset. The low ten bits of a map cell word are the metatile number; its upper bits also carry height information. The code uses the SNES multiplier for row/width offset paths, so preserve the original wrap/width behavior and bus-visible multiply-register use.

## Facts vs open questions

The coordinate math, mask checks, actor-state threshold, sprite exemptions, and call boundaries are directly visible in pinned source. A few important limits remain:

- Full meanings of all attribute bits, each probe span, and all height codes have not been consolidated into one verified semantic table.
- Actor occupancy and passability flags have different producers/consumers; do not assume the occupied bit is one of the directional collision masks.
- This report does not yet cover all event-driven relocation, vehicle/world-map movement, object push/pull, scripted movement, or map-transition callers.
- No live collision case was rerun against the exact ROM in this workspace.

Next, trace representative normal steps, diagonal/height transitions, solid/non-solid actors, object push, and world-map/vehicle moves with original caller state and full WRAM comparison.
