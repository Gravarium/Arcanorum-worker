# Field player movement and collision path

## Evidence scope

This report follows the pinned `Cellenseres/Lufia2Decomp` checkout at `91041650eadc44c80801a24eca026ecf43689590`. It traces selected player and map-cell source routines. Map attribute table bytes and original-ROM runtime outcomes are not present in the source evidence used here.

## Player update order

The reconstructed player controller at `$83:C1B4` follows this high-level order:

1. If the text-state high bit is set, the routine returns without processing field movement.
2. It first tries the player interaction path using the low A/L button mask. A successful actor/object interaction is marked handled and ends the update.
3. Otherwise it reads the player direction and checks whether field input is allowed.
4. It probes the prospective step. This begins with leader probe-position setup, checks a direction-blocked path, then either tries a vehicle transition or evaluates the next cell and its attributes.
5. If the walk branch remains enabled, it updates the probe action state, sends the requested direction to the actor primary-action routine, and invokes the actor movement-step routine. The latter changes one probe coordinate byte according to a direction table.
6. If the probe determines a turn-at-obstacle case, the controller sends the turn action and suppresses walking for that update.

The ordering is source-backed. Button semantics beyond the masks shown in the relevant helpers, exact movement animation timing, and every vehicle/region interaction remain outside this report.

## Cell addressing and map attributes

The map-cell address helper at `$83:F9AD/$83:F9B6` uses direct-page probe column/row bytes at `$8F/$91` and the selected map section width. Its source comment identifies the result as a cell offset. The metatile cell word is read from the layer-cell bank; its low ten bits select a metatile number, which is added to the metatile-attribute base to fetch an attribute byte.

The facing obstacle check at `$83:FBBD` uses a direction-table lookup and tests attribute mask `$10` or `$20` depending on the selected direction branch. It sets carry when the selected mask is nonzero. The player step probe separately reads the target attribute and tests bit `$01` to decide whether to turn rather than begin a walk.

These are code-level tests; their user-facing labels (wall, ledge, water, door, etc.) cannot be assigned without the attribute table and map data.

## Actor-sized collision probe

The indexed actor collision path at `$83:D8AB-$83:D926` samples one or more cells according to direction and a collision-span value prepared from the actor slot. It reads map-attribute bytes and applies direction-specific masks:

| Probe path | Sample offsets | Attribute masks tested |
|---|---|---|
| Down | one row forward; when span is at least 2, the second attribute plane is also tested | `$9B` |
| Left | current probe, then one cell left if the first test is clear | `$20`, then `$8B` |
| Up | current probe, optionally a second plane for span ≥ 2, then one row up if clear | `$10`, then `$8B` |
| Right | one or two cells right based on span | `$AB` |

This establishes that collision is not a single universal “tile solid” bit test: the actor-step branches use different masks and sometimes multiple sample cells or planes. The report does not assign semantic names to these bits.

A separate occupancy path marks the actor's current cell by ORing bit `$01` into the field map-attribute byte. Actors whose state is at least 2 are also marked in the blocking-attribute plane, except sprite IDs `$71-$73`. The source's internal symbol names for some state/sprite fields remain generic; the thresholds and excluded IDs themselves are explicit.

## Width and fixed-point facts

Actor fine-position synchronization converts each tile coordinate to sixteenths by shifting left four bits. Directional movement updates the probe-coordinate byte through a table of short branches; the separate actor display/interpolation paths operate on the fine-position words. This report does not infer a frame count, speed, or acceleration from these routines alone.

## Evidence labels and open work

**Verified in pinned source:** controller stage order; interaction-before-movement ordering; text-state gate; separate direction and actor-sized probe paths; cell-address inputs and ten-bit metatile extraction; exact masks and sample branches above; actor occupancy bit and the stated solid-state/sprite exclusions; tile-to-fine scale of 16.

**Unknown or incomplete:** concrete metatile-attribute bytes and map cells; names for collision classes; complete step/facing table payload; interaction, vehicle, slope/height, map-edge and object-specific exceptions; every caller of actor-size collision; exact animation timing; runtime parity against the USA ROM.

## Source pointers

- `src/actor/player_controller.c`: `Lufia2PlayerSlotStandardUpdateWithServices`, interaction, step probe, walk start and actor-service dispatch.
- `src/actor/actor_movement.c`: map-cell indexing, actor occupancy, fine-position conversion, direction movement, and metatile attribute lookup.
- `src/field/field_probe_direction.c`: facing obstacle checks at `$83:FBBD`.
- `src/field/field_indexed_probes.c`: multi-cell directional collision probes at `$83:D8AB-$83:D926`.
- `src/field/field_probe_collision.c`: probe attribute read and player control input/action helpers.
- `src/field/field_attributes.c`: selected layer attribute construction from metatiles, listed cells, objects and actors.
