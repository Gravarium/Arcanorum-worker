# Field map transition and load sequence

## Evidence scope

This report follows the pinned Cellenseres/Lufia2Decomp checkout at 91041650eadc44c80801a24eca026ecf43689590. It traces selected transition, resource-load, map-header and event-init routines. It does not contain map IDs' ROM table entries or map/event payload data.

## Transition record to destination state

The area transition preparation routine reads transition fields through the active indexed pointer:

- $F005 → destination parameters
- $F006/$F007 → destination X/Y
- $F008 → optional destination map ID

It stores the current map ID as the transition source, defaults destination map to the current map, sets the field transition flag bit $80, and initializes reload flags to 6. If the $F008 byte is not $FF, it replaces the destination map and changes reload flags to 2. When the destination map remains the special value $F0, bit $04 is cleared from reload flags. If parameter high nibble is $F, the code combines a separate state byte's low nibble into the parameter high nibble.

The low parameter nibble has explicit branches for values 0, 1, and 7. Value 0 has a conditional call based on field flag $08 and a nonzero destination map. Value 1 resets a direct-page actor-slot selector, runs actor record-offset and facing/action paths, and hands off into another field routine. Value 7 calls an additional transition continuation. Other low-nibble values do not take these three branches in this routine; their overall behavior is not established here.

This proves destination-state assembly and the branches in $83:B76E; it does not identify the semantic meaning of each parameter byte or reload-flag bit.

## Map resource load

The map resource loader at $80:EAE7 resets the layer-section headers, stores the map ID, and computes a resource-table key from map_id * 2 + $3F. It calls resource lookup/copy helpers to load the first section into bank $7F, then consults the per-map section table at $CFF90E. When the table indicates an additional section, it reads the section flags from $CFF9FE/$CFF9FF, computes another resource key using a $162 offset, and loads that section at the recorded second-section destination.

After layer resources, the loader reads a second per-map table at $CFF72E, adds $130 to that resource ID, and calls three further loading/install helpers. The exact payload schemas and semantic identities of those helper resources are not resolved from this routine alone.

## Header, object records and initial event state

Map-header loading selects a header pointer from one of two sources: a cave header pointer/bank when map-flags bit $01 is set, otherwise a map-indexed pointer and bank from tables near $CFFCBC/$CFFCBCE. The loader steps through ten-byte header records until the first record byte is $FF. It copies record bytes 7 and 8 into the map-record state arrays used by object probing. A 65,536-record source guard yields a handoff rather than continuing indefinitely if no sentinel appears.

After publishing those records, it calls an optional cave resource path, initializes map events, builds or installs attributes, and runs an additional map-dependent helper. The exact purposes of every helper and record field remain open.

Map-event initialization clears the event-call records, selects a per-map parameter through $91:B8B5, and reads the map's script offset and bank through tables at $8F:8000 and $8F:8002. The $FFFF offset is treated as “none”; other offsets are rebased by $8000, and the script bank is rebased by $8F. The script bytes themselves are unavailable in this source-only record.

## Evidence labels and open work

**Verified in pinned source:** transition record offsets and destination writes; explicit low-nibble branches 0/1/7; optional map-ID sentinel $FF; reload-flag updates; resource-key arithmetic; optional second-section table path; cave vs ordinary header-pointer selection; ten-byte header record stepping and $FF terminator; copied header bytes 7/8; event-call reset and per-map script offset/bank lookup.

**Unknown or incomplete:** concrete map/resource table payloads; names and full meaning of transition parameters and reload flags; complete semantics of helper routines; map-header schema beyond bytes 7/8 and sentinel; all map-specific object/event records; whether every map follows the same section shape; runtime equivalence and exact entry/exit results.

## Source pointers

- src/field/field_area_transition.c: destination preparation and transition branch logic ($83:B76E).
- src/field/field_map_install.c: resource key, layer-section loads and map resource helpers.
- src/field/field_map_load.c: header source selection, 10-byte record iteration, object attribute publication, and map event initialization at $80:E844.
- src/field/field_session_setup.c: broader field session/resume sequencing; this report does not reconstruct every branch in that large routine.
