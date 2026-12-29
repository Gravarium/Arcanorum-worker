# Capsule progression and party capacity

This report summarizes source-reconstructed capsule-monster progression and party storage limits. Evidence comes from `Cellenseres/Lufia2Decomp` revision `91041650eadc44c80801a24eca026ecf43689590`; exact repository pins are recorded in [SOURCE_CHECKOUT.md](../SOURCE_CHECKOUT.md). The data-bearing ROM tables are not present in the code-only program listing, so this report records algorithms and storage shapes without inventing their numerical contents.

## Party-size evidence

The source distinguishes field scene membership, menu members, battle party slots, and the capsule battler:

- `WRAM_SCENE_PARTY_IDS_COUNT = 5` reserves five field scene party ID bytes at `$7E:0926–$7E:092A`. Scene reset fills all five with `$FF`, then sets the first ID to zero. The field text party add/remove handler uses capacity 5 and writes `$FF` to slot 4 after a removal. This is a five-byte scene list; the exact practical cap on visible followers versus the player needs its actor iteration path.
- `party_records.c` defines `MENU_PARTY_CAPACITY = 4`. Its add/remove routines operate over four active menu member IDs and update the active member count.
- The generated WRAM header defines four battle party IDs (`WRAM_BATTLE_PARTY_IDS_COUNT = 4`) and four battle party records.
- Battle targeting declares five party-side target records. The record builder fills the four party records and separately marks the capsule target record unavailable in this selection structure. This is distinct from the battle capsule record.
- Battle setup initializes `WRAM_BATTLE_CAPSULE_RECORD` to an invalid pointer, with a conditional path that assigns the capsule record. The capsule-turn routine checks that pointer and the capsule status before queuing a turn as `BATTLE_ACTOR_CAPSULE`. Therefore the source represents the capsule as a separate, conditionally active battle actor, not as one of the four party ID entries. Which battle modes activate it and the exact condition represented by the surrounding `$0A7F` state remain unresolved.
- The save packer enumerates seven character records at a fixed source stride. Capsule save arrays separately expose seven entries for saved stats, levels, and experience. Each capsule's saved experience uses three bytes; each saved stat block is five bytes.

These dimensions are independently sourced and should not be collapsed into a single “party size” figure: five scene ID cells, four menu/battle party members, a separately stored capsule battle actor, and seven persistent character/capsule save entries.

### Observed capsule battle gate

The battle setup code initializes `WRAM_BATTLE_CAPSULE_RECORD` to `$10DF`, then tests byte `$0A7F`. If that byte is `$FF`, its 8-bit increment wraps to zero and the setup replaces the capsule record pointer with zero. The turn queue only queues the capsule if this pointer is nonzero and the capsule record has no “cannot act” status bits. The battle-result path also skips capsule experience when `$0A7F` has its high bit set. Taken together, the source supports this narrow operational rule: `$0A7F = $FF` disables the capsule battle record/XP path; nonnegative values leave the record pointer enabled and do not trigger the XP early exit.

The byte is still catalogued as unknown in the generated WRAM header. Other observed uses: default-record initialization writes `$FF`; capsule menu/session paths compare or write `7`, and the bulk capsule reset/load code loops over seven saved IDs when the byte is `7`; main-menu code toggles this scene-mode value between `7` and `$FF`. A direct symbol/address search in the pinned C source finds stores of those two values, but no explicit store of values `0–6`; indirect/native paths are not ruled out. This prevents safely renaming it as a universal “capsule present” flag. It does establish the battle behavior of `$FF`, rather than merely inferring behavior from storage sizes.

## Capsule record selection

The record resolver in `capsule_records.c` uses selected capsule ID and form to calculate a form-record index, then reads a 16-bit offset from a table at `$97:DCB8` and adds base `$DCB8` to obtain the active capsule-record address.

For valid IDs and forms, the address arithmetic uses the pattern `capsule_id * 5 + form - 1`. The source also masks the resolver ID to three bits, while the separate form-index helper does not. The allowed ID/form domain must therefore be taken from callers and ROM data rather than assumed from the arithmetic alone.

The saved state uses the ID as an array index:
- level offset: ID;
- experience offset: ID × 3;
- stat offset: ID × 5.

The separate save packer includes the capsule record and a 63-byte capsule tail. The current report establishes array widths and offsets, not every semantic byte in the form records.

## Experience and level growth

The reconstructed capsule experience path has these source-visible properties:

- Experience is accumulated and capped at `9,999,999` (three bytes).
- At work level 98 or above, the builder writes the cap value to the level-experience accumulator.
- Below that threshold, it initializes a four-byte experience step to 20, accumulates the step through the requested level, and applies a growth factor from ROM table `$8E:E4CB`.
- The multiplication path writes the factor and each step byte to the SNES WRMPY registers, then recombines the 16-bit hardware products with explicit carry propagation into the next four-byte step.
- After the step build, the three-byte level-experience total is adjusted by the source's ten-point offset.

This describes the arithmetic structure and width. Exact growth factors and level thresholds beyond the visible cap require the ROM table and caller data; no full XP curve is claimed here.

## Stat growth and forms

`capsule_stat_growth.c` reconstructs six stat-growth channels. For each channel it:
1. selects a row from the ROM growth-rate table at `$A6:F420` using the stat row and level counter;
2. applies right shifts according to the selected form and the loop counter;
3. accumulates the resulting byte values;
4. divides the accumulated sum by 16 with four logical right shifts.

The resulting growth amount is added to the form record's base stat bytes and written into capsule work stats. These are byte-sized steps and their carry/order are part of the reconstructed behavior. The table bytes, resulting per-form stat curves, exact named-stat mapping, and overflow effects over all valid input ranges remain unverified.

## Feeding, form change, and abilities

- Item ID `$35` is specially classified by `Lufia2CapsuleClassifyFood`.
- Per-capsule reversion food IDs, special evolution food IDs, and reversion forms are read from ROM tables beginning at `$8E:E49A`, `$8E:E4A8`, and `$8E:E4B6`.
- General food values are selected through a form/kind index into the ROM table at `$8E:E48A`; source also supports a special food message/value branch.
- Form 5 and bit `$08` participate in the special-food transition logic. The exact conditions depend on the missing table entries and selected capsule record.
- Ability availability is generated from ROM masks at `$8E:D8C3` and the selected form. Ability bytes are read through the capsule record pointer in bank `$97`, then transformed into the usable spell/ability state by the caller.
- The source also contains dedicated form tile/mask, palette, feeding particle, panel, and animation modules. Their presence proves subsystem implementation exists; it does not prove complete visual/runtime equivalence.

## Verified vs unresolved

### Verified from source

- Five field scene party ID cells, four active menu member slots, four battle party ID slots, and four battle party records are explicit in the pinned source.
- The capsule has a separate battle-record pointer and a separate conditional turn-queue path; it is not represented by the four battle party ID entries.
- Seven persistent character records and seven capsule saved-state entries are present in the save structures.
- Capsule save arrays use one level byte, three experience bytes, and five saved stat bytes per ID.
- Experience, form-specific stat growth, food classification, form transitions and ability selection all depend on explicit ROM tables.

### Still unresolved

- Exact capsule species/form identities and every valid ID/form combination.
- The complete experience curve, per-form growth rates, food value table, evolution/reversion matrix and ability masks.
- The exact byte names and bit meanings for each packed form record and all capsule battle effects.
- All producers/call contexts of the shared `$0A7F` mode byte and whether every nonnegative value is intended to enable the same capsule battle path.
- The exact practical relation between five field scene ID cells and visible follower count.
- Exact save/load behavior against the original ROM and the visual timing of form transitions.

No capsule graphics, item descriptions, dialogue, or game assets are reproduced. Static source arithmetic does not supply missing table data or prove all runtime paths.

## Source references

All paths below are relative to the pinned `lib/lufia2-decomp` submodule:

- `src/system/wram.h` — scene, menu, battle party, capsule record, and target array sizes/addresses.
- `src/field/field_scene_reset.c` — initialization of the five scene party ID cells.
- `src/actor/party_scene.c` — rebuild loops all five scene indices and initializes a scene actor for each non-`$FF` ID; this proves five possible records, not the identity/composition of the fifth actor.
- `src/text/text_party_commands.c` — field party add/remove scans over the five-cell list.
- `src/party/party_records.c` — four-member menu party add/remove behavior.
- `src/battle/battle_targets.c` — four party record filling and separate capsule target-unavailable marker.
- `src/battle/battle_setup_internal.c` — conditional setup of the separate capsule record pointer.
- `src/battle/battle_turn_order.c` — separate capsule turn eligibility and queue insertion.
- `src/battle/battle_results.c` — capsule experience early exit when `$0A7F` has its high bit set.
- `src/system/default_records.c`, `src/field/field_session_setup.c`, `src/menu/menu_inventory_capsule_callers.c`, and `src/menu/menu_main_dispatch.c` — observed `$0A7F` initialization, `7` writes, and menu-mode reads.
- `src/party/capsule_records.c`, `capsule_experience.c`, `capsule_stat_growth.c`, `capsule_feeding.c`, and `capsule_abilities.c` — capsule record and progression paths summarized above.
