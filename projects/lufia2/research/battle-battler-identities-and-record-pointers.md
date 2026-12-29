# Battle actor markers and record pointer layout

## Source scope

This report maps the battle record pointer declarations in `lib/lufia2-decomp/src/system/wram.h` and the actor-marker lookup in `lib/lufia2-decomp/src/battle/battle_script.c`. It is limited to the source snapshot pinned in [SOURCE_BASIS.md](../SOURCE_BASIS.md); no ROM or runtime trace was used.

## Confirmed WRAM record-pointer layout

The source declares these pointer slots:

| WRAM address | Declared records | Count |
| --- | --- | ---: |
| $0A64 | Party battle-record pointers | 4 |
| $0A6C | Capsule battle-record pointer | 1 |
| $0A6E | Enemy battle-record pointers | 6 |

The party pointer array ends immediately before the capsule pointer; the enemy array follows at $0A6E. The code therefore provides pointer capacity for four party records, one capsule record, and six enemy records. This does not mean all slots are populated in every battle.

## Actor marker to record selection

At $85:C168, `SelectActorRecord` stores the actor marker, tests its low six bits, and converts the first set low bit into a slot index by shifting until carry is set. When marker bit $80 is set, the routine adds base index 5 before selecting the pointer. The resulting index is doubled and used to read a pointer from a context-selected table.

For the normal battle-record context at $0A64, the observed layout and code establish the indexed slot order as:
- indices 0–3: four party pointer slots;
- index 4: capsule pointer;
- indices 5–10: six enemy pointer slots.

The source names $80 as the enemy-side marker and $10 as the capsule actor marker in `battle_internal.h`. Combining those labels with the lookup arithmetic yields the corresponding marker interpretation:
- party markers use a one-hot low-bit slot among the four party records;
- capsule marker $10 selects index 4;
- enemy markers combine $80 with a one-hot low-six-bit enemy slot, selecting indices 5–10.

The mapping above describes the selector logic and pointer layout, not character IDs or which records are live.

## Alternate script context and limits

When the battle script context byte at $0A52 is zero, the lookup selects the separate table at $0A80 instead of the normal pointer table at $0A64. That table is declared in WRAM as four menu-party character offsets. Do not apply the normal 11-slot battle record interpretation to this alternate context without tracing its callers and purpose.

The lookup's one-hot shift loop assumes an appropriate marker; the current pass does not catalog invalid markers, zero-mask behavior across all entry paths, or any special callers that rely on the alternate context. The source also does not by itself prove the runtime population order for every encounter type.

## Connected reports

- [Battle target action application](battle-target-action-hp-mp-and-status.md)
- [Encounter generation and turn order](battle-encounters-turn-order-and-outcome.md)
