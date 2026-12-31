# Map-logic command and local handler crosswalk

## Scope

The public `verdite-project/lufia-2-disasm` catalog names all command IDs at `$80:E5A4`. The pinned local decomp models that table in `field_event_script.c`, but does not carry the raw pointer words in this checkout. This report joins external command semantics to local handler behavior. “Direct semantic match” means the documented effects and local routine behavior line up; it is **not** a claim that the absent table word was read locally. “Group-level candidate” means operand/behavior family matches, while exact command-to-target pairing remains unknown.

## Direct semantic matches

| Command | External documented behavior | Local handler and source evidence | Confidence / boundary |
|---|---|---|---|
| `$0B sound` | Read one sound ID and play an effect | `EVENT_OP_IMMEDIATE_SOUND` (`$80:D2BB`) reads one byte and enters the immediate sound sender in `field_event_actors.c` | Direct semantic match; table word not locally verified |
| `$1A exit` | Read one exit number and leave through that map exit | `EVENT_OP_APPLY_AREA_TRANSITION` (`$80:E50B`) reads one byte, finds the map header record, and calls the area-transition path | Direct semantic match; table word not locally verified |
| `$8F chest` | Read a chest/object number; if it is not on this map, call `$85:8415` with `$86:8743` | `EVENT_OP_CONDITIONAL_OBJECT_REGION` (`$80:D5F2`) reads one ID, searches the map's object-condition list, and on miss calls `$85:8415` with X=`$8743` staged as the message index | Strongest fingerprint match. Local source's DB at that child boundary is `$91`, so the external `$86:8743` data-bank interpretation remains to be checked. Table word not locally verified |
| `$BB story` | Read one script number and start that story script | `EVENT_OP_BEGIN_SCENE_CONTROL` (`$80:D6B4`) reads one byte and starts field event control through the scene/script route | Direct semantic match; table word not locally verified |
| `$BE camera_party` | Read signed X/Y offsets and center the camera at the party plus those offsets | `EVENT_OP_CENTER_LAYERS` (`$80:DB9D`) reads two bytes, adds them to actor tile X/Y, then calls layer-scroll setup | Direct semantic match; signed interpretation follows external command docs; table word not locally verified |
| `$8C persons_step` | Advance persons one frame while the party stands still | `EVENT_OP_REFRESH_PARTY` (`$80:D5BC`) updates actor slots and actor sprites | Strong semantic match; exact scheduler/frame equivalence not runtime-tested |
| `$B9 free_picture` | Resend sprite table and advance persons one frame | `EVENT_OP_REFRESH_PARTY_CLEAR_MODE` (`$80:D5EB`) sets bit 0 of DP `$72` before the same party refresh path | Strong semantic match; the sprite-table interpretation comes from external docs; table word not locally verified |

## Group-level candidate joins

The following commands appear to share the local object-region/object-area handler families. Exact command-to-handler IDs are left unresolved because multiple commands can share one handler and the pointer words are absent.

| External command family | Candidate local handler targets | Basis |
|---|---|---|
| `$06 put`, `$0E put_above`, `$1F put_xy`, `$7A put_plain`, `$91 put_hidden`, `$A8 put_var` | `$80:D03D`, `$80:CDD2`, `$80:D051`, `$80:D065`, `$80:D087`, `$80:CDD9` | Local routines read placement/record operands and prepare, update, or copy map-object regions. `put_xy`'s explicit coordinates and `put_var`'s variable-valued piece fit the distinct local coordinate/value paths. The variants differ in corner, draw, or occupancy behavior, so no exact pair is asserted here. |
| `$8D copy_area`, `$8E copy_block`, `$90 redraw_area`, `$92 copy_area_hidden` | `$80:CE1B`, `$80:CE27`, `$80:CE33`, `$80:D01D` | Local area handlers decode a destination plus an area or size, update/copy object-region tiles, and redraw layer pairs. Hidden versus visible and area versus explicit-size variants appear to explain distinct paths, but byte-ID-to-target association is unverified. |

## Reproduction and remaining proof

Local source locations:

- `src/field/field_event_actors.c`: `$D2BB`, `$D5F2`, `$E50B`
- `src/field/field_event_control_script.c`: `$D6B4`
- `src/field/field_event_actor_refresh.c`: `$D5BC`, `$D5EB`, `$DB9D`
- `src/field/field_event_objects.c`: region and area handler families
- `src/field/event_script_internal.h`: handler-target enum

The earlier opcode inventory and route tools confirm 162 local enum targets are reachable from a source dispatcher family, but they do not verify the ROM's target word for a given command ID. An exact local `$E5A4` table dump or verified per-command ROM trace is still required to promote the semantic matches to pointer-word joins. Authored map programs are also required to establish which commands execute in ordinary play.
