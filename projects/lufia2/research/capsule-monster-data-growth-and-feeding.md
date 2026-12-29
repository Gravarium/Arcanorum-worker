# Capsule monster data, growth, feeding, and save path

Source inspected at root revision `8c0c315d036ce38f48c18c1c766c78c7082e180b`, including `src/party/capsule*.c`, `src/system/save_capsule_record.c`, `src/system/wram.h`, function metadata, and the capsule section of the decomp status.

## Confirmed structures and paths

- The source tracks seven capsule-monster IDs. Per-monster saved data is in WRAM: five stat bytes per monster at `$7F:F180`, one level byte each at `$7F:F1A3`, and three experience bytes each at `$7F:F1AA`. The selection helper calculates `3*n` and `5*n` offsets for experience and stat blocks.
- A selected monster/form resolves to a bank-`$97` record using the original pointer table at `$97:DCB8`. The formula combines monster ID and form; do not normalize or clamp IDs beyond the original operations.
- Loading the selected saved record clears a 10-byte working block, copies the saved level, 24-bit experience, and five stored stat bytes, then uses a separate record to calculate displayed/derived stat values.
- The decomp source separates menu selection, form state, food meter, feeding actions, food descriptions, special-food handling, form graphics/effects, ability flags, experience, stat growth, battle action/turn order, and save packing. These are separate responsibilities rather than one monolithic capsule routine.

## Experience and stats

- Capsule experience is stored in 24 bits. The source caps the total at `9,999,999`. The level-threshold routine starts with a 32-bit step of 20, accumulates thresholds, and grows the step using a byte factor table at `$8E:E4CB` and the SNES multiply register model. The level threshold path has a capped-level branch at 98; the menu/level-up code also defines a maximum level of 99. Preserve the exact separate branches before simplifying this into a single cap rule.
- Stat growth is table-driven from `$A6:F420`. It accumulates per-level/form rates for six displayed stats and divides the accumulated value by 16 before combining it with the record's base stat bytes. The base/growth field offsets are explicit in `capsule_stat_growth.c`.
- Ability availability is generated from ROM masks at `$8E:D8C3` by form; a learned-bit field is kept per capsule. Learning uses the original RNG child and surrounding caller conditions. Do not convert the named constant `LEARN_ODDS = 8` into an asserted user-facing probability without validating the exact RNG comparison and caller context.

## Feeding and form transitions

Food classification and display read item IDs and table-driven food values. The code has dedicated evolution-food, reversion-food, and reversion-form tables at `$8E:E49A`, `$8E:E4A8`, and `$8E:E4B6`. A special item ID `$35` has its own branch. The special-form logic checks the selected capsule, current form flag, matching table entry, then updates the selected/stored form and refreshes the menu scene. Inventory changes and menu redraws are original child calls and remain explicit.

This establishes that evolution/reversion is table-driven and item-dependent. The exact complete item/form chart still needs to be extracted and audited against ROM bytes; no chart is guessed here.

## Save encoding

`save_capsule_record.c` packs and unpacks fields inside the game's save buffer. Form fields keep low three bits in one set of bytes while their upper bits are gathered into a packed stream; word fields also share a bit stream. The order and carry flow are encoded explicitly in the pack/unpack routines. This codec is part of the original game save record, distinct from host save-state files.

## Evidence and limits

Upstream decomp status records historical routine-level original-ROM comparisons for capsule and save paths. That is scoped evidence; this continuation did not load the user's ROM or independently run those fixtures. The source establishes these structures and table addresses, but complete species/form names, all base stats, complete ability lists, all food classifications, caller-by-caller RNG conditions, and every battle interaction are not yet consolidated into a verified data catalogue.

## Next bounded work

1. Extract the table schemas and all seven capsule records/forms with addresses and lengths, then compare them to an exact ROM.
2. Trace the full feeding caller from inventory selection through item consumption, food meter, growth/level-up, and save packing.
3. Build a deterministic fixture matrix over form, level, experience carry, food categories, ability flags, and save bit packing.
4. Map battle action/effect behavior separately from menu and growth logic.
