# Field actor map-record and save lifetime

## Scope and evidence

This report follows the four WRAM arrays used as saved/map actor descriptors through scene reset, text commands, scene actor rebuild, and field-save capture. It is a source-level lifecycle trace from the pinned `Lufia2SNESRecomp` submodule. It does not establish exact authored descriptor contents or whether a particular story script replays a relocation after load.

Relevant source files:

- `lib/lufia2-decomp/src/field/field_scene_reset.c`
- `lib/lufia2-decomp/src/field/field_session_setup.c`
- `lib/lufia2-decomp/src/text/text_party_commands.c`
- `lib/lufia2-decomp/src/actor/actor_scene_rebuild.c`
- `lib/lufia2-decomp/src/system/field_save_state.c`
- `lib/lufia2-decomp/src/system/wram.h`

## Descriptor staging

`Lufia2FieldResetScene` calls `SceneReadSavedActors`. The loader sets the data bank to `$87`, takes its source X from `$87:8003`, and walks 64 four-byte entries beginning at `$87:8000+X`. For every entry it copies the ID byte to `$7E:081E+index`; when that ID is not `$FF`, it also copies the next three source bytes into these parallel arrays:

| Field used by the source | WRAM start | Entry 63 |
| --- | ---: | ---: |
| actor ID | `$7E:081E` | `$7E:085D` |
| map ID | `$7E:085E` | `$7E:089D` |
| record ID | `$7E:089E` | `$7E:08DD` |
| presentation/state byte | `$7E:08DE` | `$7E:091D` |

This is a bank-$87-to-WRAM load. The loader does not write these arrays back to bank `$87`.

## Runtime mutation and consumers

- Text command `RevealActor` finds an active actor, clears runtime state bit `$04`, marks map occupancy, and for operands `$10..$4F` clears bit `$80` in descriptor ID array entry `operand-$10` at `$7E:081E+index`.
- Text command `SetObjectLocation` computes the same `operand-$10` index. If that entry's saved map ID matches the current map, it finds the active actor and clears its map occupancy. It then writes the command's new map ID to `$7E:085E+index` and record ID to `$7E:089E+index`.
- `actor_scene_rebuild.c` handles runtime actor IDs `$10..$4F` by deriving `index=actorID-$10`. It checks `$7E:085E+index` against the current map and, on a match, reads `$7E:089E+index` as the scene-record ID used for presentation setup.

These are WRAM mutations and consumers. Their existence does not establish that all script paths persist the edits across a later call to `Lufia2FieldResetScene`.

## Text-command routing and byte-ID limit

`Lufia2TextExecutePartyCommand` dispatches the handler target `$A63A` to `RevealActor` and `$B2B1` to `SetObjectLocation`. `TextScriptOpcode` first indexes the native text handler table at `$80:CA14` with `opcode*2`, then tries the command-family executors, including the party-command executor. Therefore `$A63A` and `$B2B1` are handler target addresses in this C model, not the script opcode bytes themselves. This trace did not establish the table entries that select those targets, so it assigns no byte IDs and makes no claim that either command is reachable in a particular authored text script.

Neither command body directly updates `WRAM_EVENT_FLAGS`. The text VM has separate set/clear-flag handlers (`$1A`/`$1B`, targets `$A392`/`$A3AC` in `text_engine.c`), and the field-save capture copies a `$022C`-byte block beginning at `WRAM_EVENT_FLAGS`. This shows that event-flag state and actor descriptor mutation have separate code/storage paths; it does not establish that a real script pairs a particular flag with either actor command.

## Save capture boundary

`Lufia2CaptureFieldSaveState` transfers five named blocks. The actor-related block copies `$7E:05D2..$7E:0735` (size `$0164`) to the save buffer at `SAVE_FIELD_BUFFER+$023E`. Other blocks copy event flags, object-state bits, scene bytes, and four script-flag bytes. The descriptor arrays at `$7E:081E..$7E:091D` lie outside each listed live block; this capture routine does not directly serialize them.

That proves a boundary in this specific field-state capture routine, not that no other game-save path can encode related state. A later scene reset reloads descriptor entries from bank `$87`; whether a story flag, script, or another save field reconstructs a relocation after restore depends on authored data and call ordering not available in the source snapshot.

## Confirmed and unresolved

**Confirmed from source:** bank-$87 descriptors are staged into WRAM; RevealActor and SetObjectLocation mutate the WRAM descriptor arrays; scene actor rebuild consumes the map and record arrays; field-save capture copies a distinct `$05D2..$0735` actor block and does not include `$081E..$091D`.

**Unresolved:** the actual 64-entry source data per map; exact command operands in authored scripts; whether map/session reset reloads occur before or after relevant story commands; which saved event flags replay or reconstruct descriptor mutations; and runtime behavior after saving/reloading a scene affected by either command.

No ROM runtime or save-file fixture was used for this trace.
