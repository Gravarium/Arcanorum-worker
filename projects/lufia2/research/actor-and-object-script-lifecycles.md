# Actor and object script lifecycles

## Evidence scope

This report follows Cellenseres/Lufia2Decomp at 91041650eadc44c80801a24eca026ecf43689590, nested under Cellenseres/Lufia2SNESRecomp at 8c0c315d036ce38f48c18c1c766c78c7082e180b. It uses src/actor/actor_slots.c, actor_primary.c, actor_secondary.c, object_vm.c and actor_internal.h. This is a source-level account of selected dispatch and update paths. It does not claim that every handler, script payload, or runtime path is decoded.

## Shared actor-slot traversal

Verified in actor_slots.c: Lufia2UpdateActorSlots at $83:BB93 starts the actor update traversal and advances the actor slot until the slot counter reaches ACTOR_SLOT_COUNT, which is 40. For eligible slots, the dispatcher may call a primary service and then calls the secondary service at $83:D508. A separate service target is selected from state and field-control gates; some slots skip the primary service. This establishes that primary and secondary actor scripts can participate in one field update, but they are distinct dispatchers.

The traversal records an execution boundary if a child service unwinds. It also checks the decimal flag at the loop boundary because the following ADC path expects binary arithmetic. This is a source-level CPU-state constraint, not a gameplay rule.

## Primary actor script VM

Verified in actor_primary.c: the primary dispatcher is $83:C7F8 and its handler table is $83:D467. It clears mask $14 from the current actor flags, obtains the actor-specific script pointer from WRAM, installs the pointer bank as the data bank, loads the 16-bit cursor into direct-page $2A, fetches an opcode byte, doubles the opcode index, and jumps through the handler table.

The source defines the script-offset table at $91:A1D4 and a blocked-event script at $91:8F2B. The native handler path has a per-update limit of $10000 handler dispatches and a yield location at $83:C8D2. These constants describe modeled control flow; they do not prove all primary opcode semantics or map-specific script contents.

## Secondary actor script VM

Verified in actor_secondary.c: the secondary dispatcher begins at $83:D508. It loads the current actor's secondary script pointer from WRAM into direct-page $2A, fetches a byte, uses its high nibble to index the first dispatch table, and for groups D, E, and F reads the low nibble and dispatches through a second table. Other high-nibble groups resolve through the first table directly.

StopSecondaryScript at $83:DA8A clears bit 7 in the actor state byte and clears that actor's walk counter. This is a concrete script-stop state transition. The start path also exists in actor_action.c: action $54 installs a secondary script pointer from the bank-$91 pointer table and sets actor-state bit $80. This supports an active/inactive lifecycle for this secondary script channel; it does not identify every action byte or all stop conditions.

## Object script VM

Verified in object_vm.c: the object script handler table begins at $83:F2C8, with grouped secondary dispatch tables for opcode families 1x, 2x, 8x, Ex and Fx. Lufia2ObjectRunScript loads the script pointer and enters the dispatch loop; Lufia2ObjectContinueScript resumes with the existing cursor. Each handler reports one of dispatch, saved-cursor, deferred, despawned or boundary flow. The loop returns on those non-dispatch outcomes and has a $10000 dispatch safety bound.

Lufia2ObjectSlotsUpdate at $83:E03E iterates object slots 0 through 31. It considers a slot active when object-state bit $80 is set. For active objects it handles blink/draw flags, window-related state, delay counters and script execution. When the per-object delay at $7F:DFAE reaches zero, the update computes actor record offsets and runs that object's script. A separate animation path advances a step counter and changes the frame at a count of $20. The precise semantic meaning of every flag and delay is not established by this trace.

## Separation from field event and dialogue VMs

These actor/object script channels are separate from the field-event VM at $80:E5A4 and the text/dialogue VM at $80:9CB8. Their state, cursors and dispatch tables differ. A quest event can coordinate actors or text, but these source paths alone do not reveal which map script invokes which object or actor script.

## Evidence labels and remaining work

- Verified: the traversal count and service calls; primary and secondary dispatch shapes; object slot count and active-bit gate; object run/continue flow outcomes; secondary stop-state writes.
- Hypothesis: the primary and secondary script channels jointly implement visible NPC behavior. Their code paths are actor-oriented, but an exhaustive mapping from script records to NPC roles is not present here.
- Unknown: all opcode meanings, the complete table payloads, actor/object script data for individual maps, persistence of every cursor across yields, exact delay/animation semantics, and runtime reachability of each handler.

Next useful trace: follow a representative map object from map-header event pointers through object-slot initialization, then identify the script pointer and its dispatched handler bytes from the pinned data/source checkout. Until those payloads are available, do not infer quest-specific behavior from handler names.
## Map records, pending objects and spawned object actors

Verified from field_map_install.c and field_pending_initialization.c: the map-install path calls resource loading at $80:EAE7 and then pending-object initialization at $80:EA5B. The latter scans three-byte rows beginning at $7E:F000 until the first byte is $FF. It reads row bytes 1 and 2 as X and Y coordinates, records them in pending-object coordinate storage, sets a pending flag to $80, probes the map cell via $83:FB51 and stores the resulting map-record reference. It then starts event-list entry 2 through $80:E722 and updates event timers through $80:CBAE.

This is a map-cell/pending-object initialization path. It does not by itself prove that each row spawns an object actor or carries a dialogue/script pointer. The map-cell probe at $83:FB51 returns map-record state; the pending record and the 32 object actor slots are separate structures in the inspected code.

Verified from actor_slots.c: Lufia2ActorSpawn at $83:DF87 scans object actor state slots 0 through 31 and selects the first slot whose state bit $80 is clear. Its initializer writes state $84, sets the per-slot delay byte to 1, initializes selected drawing/position-related scratch fields, and loads the secondary script pointer for the supplied spawn ID. If all 32 slot state bytes have bit $80 set, the scan exits without initializing a free slot.

The secondary script pointer loader multiplies the spawn ID by two, reads a word from bank $91 at $8EC7 plus that index, adds $8EC7 to the word, and stores the resulting script address with bank $91 in the object-script pointer array. This proves an indexed pointer-table format and base addition; it does not expose the table values or identify a spawn ID's in-game role.

Two callers demonstrate separate ways the spawn routine is reached. The text field command path calls Lufia2ActorSpawn directly. The area spawn path chooses coordinates through the shared random-coordinate routine, calls Lufia2ActorSpawn with the requested spawn ID, then writes the chosen fine X/Y positions to the selected slot. These are concrete spawn entrypoints, but not a complete list of all callers or all ID producers.

Evidence: pinned source files field/field_map_install.c, field/field_pending_initialization.c, field/field_probe_records.c, field/field_area_spawn.c, text/text_field_commands.c, actor/actor_slots.c and actor/actor_internal.h at the revisions in SOURCE_CHECKOUT.md.

## Spawn entrypoints and child-spawn opcode families

Call-site search in the pinned decomp source found these families entering the same 32-slot spawn allocator:

| Source path | Evidence in the source | Established behavior |
|---|---|---|
| Field event VM, field_event_actors.c | Event handlers $24/$25 enter EventOpSpawn; it reads or resolves coordinates, reads a further byte/value, calls $83:DF87, then calls PlaceSpawnedActor. | Event script can request an actor spawn and place the resulting actor at the computed tile/fine position. Exact event-data role per map remains unknown. |
| Area spawner, field_area_spawn.c | RandomCoordinateCall runs for each axis; requested spawn ID is passed to $83:DF87; resulting fine X/Y are written to the selected slot. | Area-based actor placement uses the shared RNG path and explicit bounds. |
| Actor secondary VM, actor_secondary.c | Handler groups include $Cx, $FD, $D4 and $EB spawn handlers. $FD/$D4 use the parent actor's fine position and facing for a child; $Cx calls the allocator using an operand byte as its spawn ID. | Actor script bytecode can create child actors. The handlers then restore the parent slot; some paths copy claimed-object references or request animation state. |
| Object VM, object_vm.c | Opcode $6x calls ObjectSpawnChild with a spawn ID and signed X/Y offsets. $85 spawns then takes animation; $8A sets signed display offsets; $EE spawns and registers a child through $7F:D0A6. | Object bytecode can create children with offset, animation or registration follow-up. |
| Text field commands, text_field_commands.c | SpawnObject and SpawnRadialObject call $83:DF87. | Text command paths can also request actor slots; one shown callback is used by radial spawning. |

The shared allocator answers the slot-exhaustion question at the code level: it scans exactly 32 object actor slots and only initializes the first state byte without bit $80. The source does not establish a fallback queue or expansion beyond those 32 slots. This is separate from the 40-slot actor traversal and four active battle/menu party slots described in other reports.

Call-site search is limited to this pinned C source checkout; it does not prove that every native/LLE call site is represented in C or that all script payloads are available. Opcode-to-map and spawn-ID-to-character mappings still require the missing data-bearing payloads.

## Source-visible object opcode inventory

The object VM reads the byte at its Y cursor, computes an outer handler-table offset from the high nibble, and reads a handler pointer from $83:F2C8. The bit $04 is also copied to carry before handler dispatch. Families $1x, $2x, $8x, $Ex and $Fx have secondary low-nibble tables in ObjectExecute. This describes dispatch mechanics only; without the table payload bytes and script streams, it does not establish which opcode values are reachable on any map.

Names below are source labels from the pinned handler inventory. A label that repeats only a hexadecimal opcode is intentionally left semantically unresolved.

| Family / opcode | Source-visible behavior label |
|---|---|
| $0x | Despawn slot |
| $12, $13, $14 | NOP; center on screen; spin/zoom |
| $1A, $1D | Sprite frame; mark blocked-event object |
| $2C, $2F, $25, $3x, $8F, $FD | Set frame variants; $2F copies actor 0 position |
| $2E | Set draw flags |
| $4x, $5x, $6x, $7x, $80 | Wait; source label only; spawn child; loop start; loop end |
| $82, $83, $E2, $EB, $F6, $F7 | Copy/reverse/calculate offsets; packed-nibble and byte offset forms |
| $22, $23, $84, $8D, $EA, $F8, $F9 | Slot/field control or state-bit writes |
| $26, $85, $8A, $Ax, $EE, $F1 | Animation setup/take and child-spawn variants |
| $F2 | Random display-offset jitter |
| Event/object labels | Start leader/position/mode event; clear followers; apply, wake or react to map/object records; interact with a record; react to movement; probe and jump; queue sound; copy frame graphics; refresh map height; update height/draw state; clear occupancy; interpolate or approach position; set custom graphics |
| Raw opcode labels | $19, $20, $28, $29, $2B, $8E, $89, $Cx, $Dx, $E3, $EC, $ED, $FB, $FC |

The inventory is deliberately a partial semantic index, not a byte-complete disassembly of all second-level tables. Some source labels group several byte values (for example 3x); some dispatch to low-nibble sub-tables; and several entries retain raw opcode names. Exact operands, branch conditions, frame timing, map-specific reachability and no-op versus reserved distinctions remain to be traced from the native listing and script data.

## Map-bound actor claim, update and release

Verified from field_object_transition.c and field_object_transitions.c: applying a map object record at $83:F4B4 finds its section header, checks the header's byte at offset +6, and spawns an actor from that ID unless the byte is $FF. The newly selected actor slot receives the probe action in $7F:DA2C and the probed fine X/Y position in the object-slot arrays. The same transition reads header byte +9 as an optional pending-update record ID; if present, it finds/initializes the pending record, updates the placed map object and clears pending occupancy.

Claiming a placed object at $83:F620 stores two distinct links: a claimed object-record reference for the actor, and a pending-object index for the actor. The claimed object pointer is derived from the pending-object record pointer minus $10. The transition then transfers/updates tile occupancy, applies the object record and clears the pending X/Y coordinates to $FF. This is direct evidence that a map object and a runtime actor can be associated through explicit per-actor references; it does not identify the visible object's meaning or the map-specific bytes.

Wake/release behavior is also explicit. ObjectWakeMatchingPosition at $83:EF6E scans all 32 object slots and requires state bit $04 clear, object flags bit $80 set, and exact 16-bit fine X/Y equality with the probed position. On a match, it sets state bit $40 and writes 1 into the low byte of the per-slot delay word at $7F:DFAE while preserving its high byte. ObjectRemoveSlot at $83:F205 changes the slot state byte to $04, conditionally releases allocated sprite resources, and clears animation/frame/sprite-slot values to $FF. Since the spawn allocator treats state bit $80 clear as available, this removed state is eligible for reuse.

These are observed memory transitions from the pinned source. Terms such as claim, wake, remove and placed-object describe source function names and call flow; the complete game-level lifecycle and every caller still need map/script payloads and runtime confirmation.

## Map object conditions and saved controls

Verified from field_map_install.c: after the map resource and pending-object initialization calls, map install also calls $83:86EA and $83:8728. These correspond to condition-driven object setup and saved-object-control application in field_object_initialization.c.

The condition routine reads a pointer from WRAM_FIELD_OBJECT_CONDITION_LIST_OFFSET, switches its data bank to $91, and scans three-byte rows in the source table at $91:B8B5 until the row's first byte is $FF. Each candidate passes through condition selection/resolution helpers at $8E:C338 and $8E:C34F. When the result passes, the row's first byte masked by $1F is stored as the selected object-record ID, then the path calls $83:87A3 and $83:873F. The condition payload and the called helper semantics are not enumerated here.

The saved-control routine scans 64 control indices. For each it calls $83:8AC9; when that check returns nonzero, it calls $83:8848 followed by $83:873F. This proves a fixed 64-entry control iteration and a gated apply path, but it does not identify control meanings, persistent record contents or which map objects change for each state.

Map/object state is therefore driven by several distinct layers in source: map-header records and pending coordinates; condition-list entries; saved-control slots; and runtime actor/object slots. These layers are connected by helper calls, but their ROM payloads are required to map individual quests and NPCs.
