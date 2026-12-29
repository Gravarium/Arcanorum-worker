# Field contact, encounter, and event start flow

This report links the field actor-contact code to the field trigger scheduler and event start code. Evidence is from the pinned reconstruction checkout and its decomp submodule, with the exact source revisions in [SOURCE_CHECKOUT.md](../SOURCE_CHECKOUT.md). The report describes reconstructed control flow; it does not include map/event payload data or prove each game's specific quest trigger.

## Per-field trigger update order

`Lufia2FieldTriggerUpdate` in `lib/lufia2-decomp/src/field/field_triggers.c` runs this ordered path:

1. Prepare widths/state, then call `$80:CBAE` to update the eight field-event timers and resume due slots.
2. Select whether field contact processing proceeds. The selection reads `WRAM_WINDOW_MODE` and branches according to bit 0.
3. When selected, call field idle/update `$83:80CD`, prepare the player tile position, then call actor touch scan `$83:B8BF`.
4. After contact handling, evaluate a separate event-start gate using WRAM `$7F:D0A3`. It must be nonzero and the actor/control/field state checks in `SelectPendingFieldEvent` must allow it. The field trigger source calls this a pending-event value, but the canonical memory map names the same byte as the second claimed-actor ID; this semantic alias is unresolved.
5. The pending-event path marks an actor-state bit, calls `$83:C0EF`, sets X/Y to zero and calls `$80:E722` to start the first event-list entry. It then resumes event timers.
6. A separate region-probe sequence checks stair/slope, event, and area rectangles. Some branches call region-specific script/scene handlers.

The order matters: a due event slot is serviced before contact and pending-event discovery. The region probe is later in the same update. The code also has boundary/handoff paths; this is not evidence that every branch completes in one host call.

## Actor touch scan and contact publication

`Lufia2FieldProbeActorContact` in `field_actor_contact.c` scans actor slots 8 through 39. It uses `Lufia2FieldActorOverlapsPlayer` to reject actors whose state/flags/ID do not qualify and to compare actor/player tile coordinates using actor width data.

For a qualifying overlap, the scan:
- determines a side/direction from actor/player tile coordinates;
- checks the adjacent map edge;
- when that edge is not blocking, checks a field map condition for the actor;
- either returns without publishing, or enters `PublishActorContact`.

`PublishActorContact` uses player and actor facing values to index two tables at `$83:B9F6` and `$83:B9FE`, combines the selected bytes in 8-bit arithmetic, and stores the result in:
- contact class `$7F:F8A1`;
- battle source/mode `$7F:F8A3`;
- contact resource `$7F:F8A4`, calculated as actor ID minus `$50`.

It then calls `$83:83EB`, the field battle transition. The exact facing-table payload and mapping from every orientation pair to a concrete class are still unavailable; see [contact-class.md](contact-class.md).

## Shared field battle transition

`Lufia2FieldBattleTransition` at `$83:83EB` waits for field column uploads to finish, executes battle/transition services, and checks the resulting battle status.

After the battle result:
- if source `$7F:F8A3` is not `$FF`, it calls the field touch scan again at `$83:B8BF` before restarting the map event list;
- it then sets X=0 and Y=0 and calls `$80:E722` to start event-list entry 0;
- source `$FF` skips the post-battle actor touch scan.

`Lufia2FieldEncounterHandoff` is a distinct caller of the same transition. It explicitly writes `$FF` to source `$7F:F8A3` before calling `$83:83EB`. This establishes a source sentinel distinction in the code path; it does not by itself name every encounter source/type or explain all actor-specific post-battle behavior.

## Event-start handoff

At `$80:E722`, `EventStartBody` checks whether the current map has an event-script bank. It searches the map's event list using the list/event pointer state, finds a free timer slot, arms that slot with `$81`, initializes its call-depth byte from D, and saves the running script pointer/bank and slot state. The map event list and script bytes are not present in the code-only program listing, so this report cannot map a particular map coordinate or NPC to a narrative script.

The pending-event route and post-battle event-list restart both reach this event-start routine, but they enter with different surrounding state. Keep them separate when reconstructing particular quest or puzzle conditions.

## Confirmed facts vs open interpretations

### Confirmed from source structure

- Timer updates precede contact and pending-event checks in `Lufia2FieldTriggerUpdate`.
- Touch scan covers actor slots 8–39 and requires overlap plus edge/actor checks before publishing contact.
- Contact publication writes the class/source/resource fields and calls `$83:83EB`.
- The battle transition distinguishes source `$FF` from other source values and starts event-list entry 0 after the battle path.
- A separate gate tests nonzero at `$7F:D0A3` before `$80:E722` is called. The same byte is catalogued as the second claimed-actor byte and has producers writing `$01`, `$20`, caller-provided values, and `$FF` as part of clearing the claimed pair. The gate does not decode the byte into an event-list index. Known source writes include `1` from leader interaction, `$20` from object-push setup, a caller-supplied byte from `EventClaimActorBody`, and `$FF` from the claimed-actor clear routine. This mixed set of uses is why the current report keeps the byte's meaning unresolved.

### Still unknown

- Exact bytes in the contact-facing tables and all orientation outcomes.
- The semantic role of `$7F:D0A3`: it is catalogued as the second claimed-actor byte; leader interaction writes 1, object-push setup writes `$20`, actor claiming copies an argument, and clear paths write `$FF`. The trigger path only tests nonzero. Its exact producer/consumer contract is unknown.
- The map/NPC/quest data that populates event lists and rectangle records.
- Whether a given contact selector means a battle, scripted event, or another transition in every caller context.
- Full ordering of asynchronous rendering, fade, and hardware callbacks under runtime execution.

No narrative dialogue, script dumps, or extracted game assets are reproduced. Static call paths alone do not prove a specific puzzle's solution.
