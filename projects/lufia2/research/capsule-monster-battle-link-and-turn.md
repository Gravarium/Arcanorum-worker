# Capsule monster battle link and turn eligibility

Status: bounded source-level path. This report covers battle pointer setup, turn eligibility and reward routing; it does not claim a full capsule ability/action reconstruction.

## Evidence basis

Pinned source files inspected from `Cellenseres/Lufia2SNESRecomp`:

- `lib/lufia2-decomp/src/system/default_records.c`
- `lib/lufia2-decomp/src/field/field_session_setup.c`
- `lib/lufia2-decomp/src/party/capsule.c`
- `lib/lufia2-decomp/src/battle/battle_setup_internal.c`
- `lib/lufia2-decomp/src/battle/battle_turn_order.c`
- `lib/lufia2-decomp/src/battle/battle_action_prepare.c`
- `lib/lufia2-decomp/src/battle/battle_results.c`
- `lib/lufia2-decomp/src/battle/battle_internal.h`
- `lib/lufia2-decomp/src/system/wram.h`

No ROM table values or runtime battle were inspected in this pass.

## Confirmed path

### Capsule presence marker and record block

- Cold/default record initialization points the capsule-character record field `$0A88` to stats/work block `$10DF` and sets `$0A7F=$FF`.
- Field session setup can set `$0A7F=7` when its source condition is true. Capsule stat/form routines gate their work on `$0A7F == 7`; other values return without building the active capsule stats.
- Battle finalization first sets the battle capsule record pointer `$0A6C=$10DF`. It then tests `$0A7F+1`; when `$0A7F=$FF`, it resets the battle pointer to zero. This pointer is separate from the four party record pointers.
- `$0A88` and `$0A6C` are separate pointer fields with different consumers. Source names the former capsule-character record field and the latter battle capsule record pointer; do not merge their state semantics even when both hold `$10DF`.

### Turn scheduling

The capsule turn queue loads the record pointer from `$0A6C`. It schedules an actor only if that pointer is nonzero and the capsule record passes the same battle-status no-turn mask check used by battlers. The queued actor marker is `BATTLE_ACTOR_CAPSULE=$10`; turn priority is randomized and inserted through the shared turn queue. The capsule is therefore a separate possible combat actor, not a fifth party pointer.

### Battle actions and rewards

The battle action-preparation code reads a separate capsule stats pointer from `$0A88`. Battle results skip capsule experience when `$0A7F` has its high bit set (the default `$FF` state) or when the capsule battler is downed. Otherwise the result path adds the capsule's share of the experience reward and runs the capsule level/stat gain path.

These are source-level routing and gating facts. They do not prove which specific capsule species, form, ability, or action is present in any encounter.

## Classification

- **Confirmed:** default `$0A7F=$FF`; capsule code gates stats/forms on value 7; battle pointer `$0A6C` is set to `$10DF` and cleared for the `$FF` marker; turn insertion requires a nonzero capsule pointer and a status gate; action prep and reward code read the separate `$0A88` pointer; experience is skipped for the absent/high-bit marker or a downed capsule.
- **Inference:** value 7 is the active capsule-party selector used by these routines. The label is supported by shared field/session/menu code but the original table semantics and story-specific change points are not enumerated here.
- **Unknown:** exact conditions for every write to `$0A7F`; which capsule record is populated in each battle and how `$0A88` is synchronized with `$0A6C`; capsule-specific command/action mapping; target behavior, form effects and exact numeric reward splits; ROM/runtime confirmation.

## Next bounded closure

Trace the producers of `$0A88` and `$0A7F` across capsule menu selection and battle entry, then connect one capsule action request through its action handler. Do not infer the original monster/form from the temporary work pointer alone.
