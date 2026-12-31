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
- The generic direction-blocked helper selects a target from the original ROM direction table and reads one of two masks ($10 or $20) from the probed cell. It returns blocked state through carry. The player's action path has separate collision/facing probes before actor or cell interaction; the traced object push is dispatched by the object VM.

## Map cell lookup

Tile/map attribute access is derived from probe coordinates and the active field layer's base/offset. The low ten bits of a map cell word are the metatile number; its upper bits also carry height information. The code uses the SNES multiplier for row/width offset paths, so preserve the original wrap/width behavior and bus-visible multiply-register use.

## Facts vs open questions

The coordinate math, mask checks, actor-state threshold, sprite exemptions, and call boundaries are directly visible in pinned source. A few important limits remain:

- Full meanings of all attribute bits, each probe span, and all height codes have not been consolidated into one verified semantic table.
- Actor occupancy and passability flags have different producers/consumers; do not assume the occupied bit is one of the directional collision masks.
- This report does not yet cover all event-driven relocation, vehicle/world-map movement, object push/pull, scripted movement, or map-transition callers.
- No live collision case was rerun against the exact ROM in this workspace.

Next, trace representative normal steps, diagonal/height transitions, solid/non-solid actors, and world-map/vehicle moves with original caller state and full WRAM comparison.


## Vehicle transition probe and callers

The pinned `$8E:BBAF` vehicle-transition routine performs a two-cell terrain-attribute check. It starts the probe at the actor tile and calls `$83:FB71`, which resolves the selected field layer's cell, masks the metatile number with `$03FF`, indexes `WRAM_FIELD_METATILE_ATTRIBUTE_BASE`, and returns that metatile's attribute byte. The routine requires the returned byte to equal `$06`. It then loads requested direction from direct-page `$23`, calls `$83:FB12` to move one probe coordinate by one tile (direction table cases: down `Y+1`, left `X-1`, up `Y-1`, right `X+1`), reads the destination cell through `$83:FB71`, and again requires attribute `$06`. The semantic name for attribute value `$06` is not established by this source trace; it should not be guessed as a particular vehicle terrain.

Two source callers place this check in the player movement flow. `$83:BD67` calls it after the movement-region/item-region attempt at `$83:BD5E`; carry set finishes the movement action, while carry clear continues into the existing turn/block handling. `$83:C1FE` calls it from the standard player update only after the direction-blocked probe reports a blocked step; carry set consumes the step, and rejection continues with leader-position/facing checks. Thus it is a conditional fallback on blocked/region movement, not an unconditional vehicle tick.

After the two-cell check, `$8E:BBAF` branches on WRAM `$7F:D0FE` (the pinned source aliases this byte as hidden-party/sprite state elsewhere). A nonzero value enters an actor restoration path and queues field actor update script `$48`. Otherwise the routine compares saved map and tile coordinates at `$7E:089D/$7E:08DD/$7E:085D` to the current map and actor tile; mismatch rejects, and a match queues update script `$49`. These source-visible conditions and script codes are recorded without assigning gameplay names to the unknown saved fields or claiming what `$48/$49` mean. No ROM/runtime case was available to validate the attribute or path semantics.

## Facing-action path versus object push

`Lufia2FieldHandleLeaderAction` (`$83:BE90`, `field/field_leader_interaction.c`) is the action-button path. It derives the facing cell from leader tile/facing (`$83:FB12`) and examines the facing object record. The `$20` action-button bit is checked before the later facing-cell action branch. The path separately attempts actor interaction through `$83:BA06/$83:BB08`, and for the facing cell checks leader/facing tile heights, a map-cell attribute bit, and event/interaction helpers before returning. This is evidence for how action input reaches actor or facing-cell interaction; it does not itself call `Lufia2FieldPushPendingObject`.

The verified push operation is shared by two callers. The object-VM path has `ObjectChooseInteractionRecord` select `ObjectPushInteractionRecord` when object property bits and map-header byte `+5` pass their tests. That routine finds a pending-object slot, records its slot index, copies actor direction and slot into direct page, and calls `$80:DCDA` (`Lufia2FieldPushPendingObject`). The event-script dispatcher separately routes opcode IDs `$5A..$5D` to `Lufia2EventOpPushObject` (`field/field_event_objects.c`): the handler selects one of four direction constants, reads a value operand as the pending-object index, consumes one more byte into DP `$22`, then calls the same `$80:DCDA` primitive. The source comments label `$5A` down, `$5B` up, `$5C` right, and `$5D` left. In the shared helper the `$22` byte is copied to actor field `$7F:E4DE`; actor-secondary step logic later adds that field to the actor's walk-counter byte before checking step progress. This is an observed counter input, not a fully known gameplay label.

The common push handler copies the pending object's coordinates into probe cells and checks the destination through `$83:C079` (`Lufia2FieldCanPushObject` / body `$83:C07B`). It only claims/updates the actor on allowed carry. The object-VM caller does not branch on a distinct success value afterward and completes through follower offsets and the interaction finish path; the event-script caller returns to the next opcode after the shared primitive returns. The script can therefore request a directed push by object-slot operand independently of the object-VM interaction selection, although actual authored script reachability still depends on ROM table/script data.

The checked source therefore supports object-record-driven and event-script-driven push requests, both using a shared movement primitive, plus a separate player-facing action/interaction path. It does not establish that the player directly pushes an object merely by walking into it or pressing the action button. Which authored maps, records, and event scripts use the push paths, and how a rejected push is presented in a live game, remain data/runtime questions. This distinction is source-derived from the pinned decompilation; no ROM-backed or live gameplay case was run.

## Event-script step for a listed actor

The field event handlers `$97..$9A` (`field/field_event_actors.c`, `EventOpStepActor`) select a listed actor from one raw operand transformed by `+ $4F`, copy its current tile X/Y into probe cells, and adjust exactly one coordinate by one tile for down/left/up/right. They stage the candidate coordinates in that actor's claimed-object/pending-object arrays, set `$7E:070A` to `$20`, clear actor-state bit 0, zero the actor primary timer, and reload its primary script. The handler itself does not call the ordinary directional collision helper or the push-specific destination validator. That is a call-boundary finding only: the subsequently reloaded actor script may perform additional checks, and authored use is unverified without map/event data.

The event opcodes `$AF..$B2` use a separate actor-to-point path. `EventActorTarget` resolves a point operand, copies its coordinates to probe bytes, and asks `Lufia2ActorMovementStep` to adjust the probe one tile; this helper selects one axis/direction and does not itself check collision. The adjusted coordinates are saved in the selected event point. The handler then reads an actor-slot value and starts action `$78/$74/$76/$7A`. In `Lufia2ActorPrimaryActionCore`, these values use the `>=4` secondary-script install path: the action indexes a bank-$91 pointer table at `$91:8000`, the fetched word is rebased by `$8000`, and the actor's secondary-script bank is set to `$91`; actor-state bit `$80` is also set. The event handler then stores a raw byte in `$7F:E4DE` and sets actor flag bit `$10`. This confirms that follow-up is delegated to a selected secondary actor script, but table rows, script contents, and resulting per-frame pursuit/collision behavior remain unknown without the original data.

## Primary-script target step and blocked event

The actor primary-script handler `$2E` (`PrimaryStepTowardTarget`, `$83:CA29`) provides a separate source-visible target-follow path. `Lufia2ActorTargetDirection` compares the actor's tile X/Y against its per-actor target bytes at `$7F:E5A6/$7F:E5CE`; equality on both axes returns carry set, otherwise it selects a direction index from the axis comparison. The handler indexes `ROM_FACING_STEP_TABLE` with that result and calls `Lufia2ActorMovementStep`, which adjusts the probe by one cardinal tile. It then resolves the probe cell and tests map-attribute mask `$0B`.

When mask `$0B` is clear, the handler passes the selected action to `Lufia2ActorPrimaryActionCore` and commits the script cursor. When the mask is nonzero, it calls `$83:CA68` (`Lufia2ActorBlockedEvent`) instead. That helper returns immediately if field-control bit `$40` is set; otherwise it reads an index from `WRAM_BLOCKED_EVENT_OBJECT`, uses it to select a 16-bit offset from ROM table `$91:8F2B`, adds script base `$8EC7`, and writes the result into the selected actor's object-script pointer. These are source control-flow facts only: mask `$0B` meaning, raw script-table rows, the exact scripts, and which state families execute opcode `$2E` remain unresolved without the authored ROM data.

The selector's producer is object-VM opcode `$1D` (`ObjectMarkBlockedEventObject`): it writes `DP_SLOT_WORD_OFFSET` to `$7E:1724/$7E:1725`. In the active object-VM context, the record-offset helper derives that value as `2 * DP_ACTOR_SLOT` (8-bit slot arithmetic, with the high byte zero); the object VM declares 32 runtime slots. The blocked-event handler multiplies the stored word offset by three before indexing `$91:8F2B`, so the composed table byte index is `6 * object_slot`. This identifies the selector's source representation and arithmetic, but not the table's row schema or whether every slot has a valid entry. `ObjectInterpolatePosition` also reads the same latch as an index into the 32-entry `WRAM_OBJECT_FINE_X/Y` arrays, indicating a shared global object-slot latch rather than a standalone semantic event ID.

## Primary-script opcode `$11`: approach a listed point

`PrimaryStepTowardListedPoint` (`$83:CA19`) calls `PrimaryApproachListedPoint` (`$83:D0AA`). The handler uses a `$04` list increment; opcode `$13` shares the helper but uses `$0F` and a different initial list index. The helper loads the script operand as a radius input, builds a box around the actor, and scans point-like entries from the `$7E:F000` map work area until byte `$FF`. The source predicate checks X in `[minX,maxX)` and Y in `[minY,maxY]` after decrementing the candidate Y before the upper-bound comparison. The coordinate bytes are at entry offsets `+1` and `+2` for the accessed arrays. These asymmetric comparisons are code facts; table layout/meaning and whether all candidate lists use the same schema remain open.

For each candidate inside the box, `PrimaryApproachProbe` chooses an axis order using the actor's `$7F:E5A6` byte and computes a cardinal action toward the candidate. A nonzero result is passed to `Lufia2ActorPrimaryActionCore`; on success the primary-script cursor advances by four bytes and the handler yields as “stepped.” If a candidate cannot produce a direction, the scan advances by `$04` (opcode `$11`) or `$0F` (opcode `$13`). A `$FF` terminator advances the cursor and dispatches the next primary-script opcode. The action core supplies its own actor-box and destination-cell gates before applying an action; this is a source path, not proof of collision semantics for any authored map. The actual list bytes and actor scripts are unavailable here.

## Directional collision source-execution fixture

Added `tools/field_direction_collision_test.c` for the four directional probe routines. Ten synthetic cases execute down, left, right, and up paths against controlled WRAM attribute bytes. They check the down `$9B` mask and optional second attribute plane, left `$20` then prior-cell `$8B`, right `$AB` and its span-dependent extra X step, and up `$10` followed by prior-Y `$8B`; probe coordinates, child-call count, return flow, and caller CPU/stack state are also checked. The fixture's cell-attribute child supplies synthetic map indices and does not exercise the real map-index lookup, authored map bytes, semantic meanings of flags, height transitions, or live movement. The focused test passes 10 cases; the aggregate runner passes 82 C harnesses plus resource smoke (83 programs).

## Lower-height probe source-execution fixture

Added `tools/field_height_probe_test.c` for `$83:BE3B/$BE3F/$BE43`. Six synthetic cases confirm the probe offsets (right-down `X+1,Y+2`; left-down `X-1,Y+2`; three-down `Y+3`), the early `$03` and direct-page scratch equality branches, and the final height check: tile-attribute values 8 and 9 leave carry clear while 7 sets carry. A decimal-mode context is rejected before a child call. Child results for `$83:F988` and `$83:FB71` are synthetic; this does not exercise the real metatile/height lookup, prove semantic names for values 8/9, or establish authored transition reachability.
