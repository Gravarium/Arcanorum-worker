# Menu item and spell application flow

## Evidence scope

This report follows `Cellenseres/Lufia2Decomp` at `91041650eadc44c80801a24eca026ecf43689590`. It traces the reconstructed C orchestration at `$81:EF93-$81:F3E3`; it does not decode ROM item/spell scripts or claim that all native handlers are reconstructed.

## Menu item application

The item-use path saves CPU registers and the data bank, selects the item record ID, copies `WRAM_MENU_EFFECT_TARGET_MASK` into the action-target work byte, and calls the item/action setup path at `$85:CCCE`. It loads the item record through `$81:F1C5`, stores the record pointer for the battle-message name, reads the item script pointer from item-record buffer offset `$16`, sets the message-name bank to `$96`, and clears the menu effect-kind byte. It then invokes child paths at `$81:FAC9`, `$85:CD8C`, `$85:CE21`, and `$85:CD10` in that order. The wrapper restores the original item-record ID and saved CPU state before returning.

This gives the visible orchestration order and record fields. The child routine semantics, item-script opcodes, concrete script payloads and item-specific outcomes remain open.

## Item target check

The target-check path copies the menu target mask both to the action-target work byte and to the battle action target-request field. It resolves action/item setup and loads the item record, name pointer, bank `$96`, and script pointer at record-buffer offset `$16`. It clears the effect-kind byte and calls `$81:FAC9`, `$85:CD8C`, and `$85:D711`.

The C wrapper clears a one-byte result, increments it if the final child returns carry set, and then converts nonzero result to carry clear. Therefore, **in this wrapper only**, carry clear means the target check returned a nonzero result; carry set means zero. What that means for individual item classes depends on the called handlers and data, which are not covered here.

## Spell application and MP

Spell application saves the spell-record ID, writes the selected spell-list ID into the action work area, copies the menu target mask, resolves action context, and loads the spell record. It copies spell cost from record-buffer offset `$0D` into menu MP-cost state, saves the spell-name pointer, reads a spell-script pointer from offset `$12`, sets the message-name bank to `$95`, and clears effect-kind state. It then calls `$81:FAC9` and `$85:CD8C`, writes `$01DC` to battle action result flags, and calls `$85:CE21` followed by `$85:CD10`. It restores the saved spell-record ID and CPU state.

Spell target checking has a separate affordability gate. It resolves the spell record and cost, selects the action actor through `$81:FAF5`, reads the actor record's MP word at offset `$13`, and compares it against the one-byte spell cost. If MP is sufficient, it loads target/script state and invokes the item-like script/effect validation chain, ending in `$85:D711`. A carry-set return from that final child increments the local accepted-result byte; the wrapper returns carry clear when this byte is nonzero.

The MP-consumption routine separately resolves the actor, loads the saved MP cost, subtracts the low-byte cost from the actor MP word at offset `$13`, and stores the result. The orchestration therefore exposes a check-then-consume separation. All call sites and behavior when consumption is called without a successful affordability check need additional tracing.

## Cross-checks against shared battle handlers

Two handler references can be tied to other pinned source paths:

- `$85:CCCE` is the action-record load path in `battle_action_work.c`: it runs the action prelude and then loads the 12-byte action record addressed by direct-page pointer `$B8`. The item/spell menu wrappers call this before loading their item or spell record.
- `$85:D711` is `Lufia2BattleCheckAnyMenuEffectTarget` in `menu_target_eligibility.c`. It initializes the target-result record area, scans six target-mask positions, and calls the per-target check at `$85:D7CE` for selected targets. It returns carry set at the first target rejection and carry clear when the selected-target scan completes. This gives the item/spell wrappers' final child return a source-backed target-eligibility role.

Other addresses remain only partly characterized. `$85:CD8C` is also called by the shared battle-action dispatcher before target-request normalization and action-type dispatch. The pinned C source has copy-work spans at `$85:CD8F` and `$85:CD9E`, adjacent to that call site, but this alone does not establish the `$85:CD8C` entry semantics. The pinned memory map says `$85:CE21` tests bit `$02` in action-result flags at `$7F:F4E2` and writes `$00C3` before conditional action processing; it also associates the entry with the transient byte `$7E:09F4` and a `$14A`-byte result-record clear at `$7F:F60C`, whose storage overlaps the documented encounter marker at `$7F:F65B`. These phase-dependent aliases do not establish a complete handler contract. For `$85:CD10`, the memory map records four three-byte kind/value records associated with `$82:95BF` and `$95FA`; the member-zero value word aliases `$7E:0A38`, the battle-preview marker. The notes do not identify the full menu effect semantics.

## Evidence labels and open work

**Verified in pinned source:** call order and bank changes above; item script pointer at buffer offset `$16`; spell cost/script offsets `$0D/$12`; item and spell message-name pointers; target-mask/request writes; spell affordability comparison against actor MP word at offset `$13`; target-check carry conversion; separate MP subtraction routine.

**Unknown or incomplete:** full native semantics at the child targets (especially `$85:CCCE`, `$85:CD8C`, `$85:CE21`, `$85:CD10`, and `$85:D711`); item/spell script bytes and table records; target-class rules; all menu caller order and failure messages; behavior for zero cost, insufficient MP in the direct consume path, or malformed records; exact runtime outcomes against the USA ROM.

## Source pointers

- `src/item/menu_application.c`: menu item/spell apply, target-check, and MP-consume wrappers.
- `src/item/menu_application_internal.h`: child-call preconditions and width/bank validation.
- `src/item/menu_action_actor.c`: action actor lookup from a target mask.
- `src/item/item_records.c`: item/spell record loading and pointer resolution.
