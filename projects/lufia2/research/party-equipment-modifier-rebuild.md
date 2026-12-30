# Party equipment modifier rebuild

## Scope and evidence

This report follows the equipment modifier fields that feed the party stat recalculation described in [party base and derived stat calculations](party-base-and-derived-stat-calculation.md). Evidence is the pinned source checkout recorded in [SOURCE_BASIS.md](../SOURCE_BASIS.md), principally:

- `lib/lufia2-decomp/src/party/party_equipment.c`
- `lib/lufia2-decomp/src/party/party_refresh.c`
- `lib/lufia2-decomp/src/party/party_equipment_comparison.c`
- `lib/lufia2-decomp/src/item/item_records.c`
- `lib/lufia2-decomp/src/menu/menu_party_actions.c`

This is source evidence. No ROM bytes or runtime session were available for independent validation in this workspace.

## Confirmed source facts

- Each party record has six 16-bit equipment slots beginning at record offset `$66`. The seven 16-bit equipment modifier accumulators begin at `$86`. The party record stride is `$BE`; the all-record rebuild iterates seven records starting at `$0BAD`.
- Rebuild begins by calling `$82:F6A4`, then visits all six equipment slots in ascending slot order. Slot selection computes `member + $66 + 2*slot`. An empty slot is skipped. A nonempty item ID is masked with `$01FF`, stored as the active item, and loaded through the item-record routine at `$81:F1C5`.
- The item loader resolves the selected item through the bank-$96 pointer table at `$96:CF69`, copies record fields into the shared field buffer, and decodes masked words. The equipment rebuild then adds seven consecutive 16-bit words from `WRAM_RECORD_BUFFER + $1E` to the party modifier accumulator words at `member + $86`.
- The additions use 16-bit accumulator operations with decimal mode off. Carry is explicitly cleared before each ADC; therefore each word is accumulated independently as binary 16-bit addition, with the CPU's carry-out not propagated into the next modifier word. Overflow/wrap behavior is the native 16-bit result.
- Once modifier rebuild completes, the all-party path calls `$81:F4D5` for that record before advancing by the `$BE` record stride. The active-party refresh path similarly rebuilds equipment modifiers and then calls `$81:F4D5` for each active member selected through `WRAM_MENU_PARTY_CHARACTER_OFFSET`.
- Equipment comparison uses a separate seven-word region at member offset `$37`. It copies current modifiers there, adds the candidate item's seven words, and can subtract those words again. This is a preview calculation path; it does not itself write the normal accumulator region at `$86`.
- The menu-side equipment weight helper at `$82:BB6E` modifies three record-buffer words using a sum and two right shifts before equipment presentation/selection paths. This report does not infer a semantic label for those source fields.
- Explicit mutation callers and recalculation timing are now mapped in [equipment and inventory transfer paths](equipment-inventory-transfer-paths.md): equip/replace, unequip, discard, automatic selection, shop close, and save restore.

## Modifier ordinal to derived-output mapping

The seven item-record words and the seven party accumulators align by ordinal. `Lufia2PartyAccumulateEquipmentModifiers` adds item-buffer words at offsets `$1E,$20,$22,$24,$26,$28,$2A` to party-record words `$86,$88,$8A,$8C,$8E,$90,$92`. Joining these destinations to `kStatTotals` in `party/stats.c` gives:

| Item word ordinal | Item record offset | Party accumulator offset | Derived output consumer |
| --- | --- | --- | --- |
| 0 | `$1E` | `$86` | `$29` addend (then optional override at `$78`) |
| 1 | `$20` | `$88` | `$2B` addend after averaging `$2F/$2D` (then optional override at `$7A`) |
| 2 | `$22` | `$8A` | `$2D` |
| 3 | `$24` | `$8C` | `$2F` |
| 4 | `$26` | `$8E` | `$31` |
| 5 | `$28` | `$90` | `$33` (Agility, capped at 199) |
| 6 | `$2A` | `$92` | `$35` |

This closes the structural ordinal-to-output mapping. It does not identify any item's actual values or assign user-facing meanings to `$29,$2B,$2D,$2F,$31,$35`.

## Data flow

```text
party equipment slot ($66 + 2*slot)
  -> item ID & $01FF
  -> item record pointer table (bank $96, table $96:CF69)
  -> decoded item record in WRAM record buffer
  -> seven 16-bit words at WRAM_RECORD_BUFFER + $1E
  -> add into member modifier words at member + $86
  -> derived-stat routine $81:F4D5
```

The modifier names are intentionally left as ordinal words 0–6. The code proves their count, storage, and arithmetic, but this pass did not establish all seven meanings from a complete record schema plus independent data/runtime confirmation.

## Inferences and limits

- The six slots and seven-word modifier array strongly indicate equipment contributes a fixed vector to each member's stat calculation. The mapping from modifier ordinal to user-facing stat remains unconfirmed here.
- The all-record loop count is seven, while active refresh uses the current active-party count. The source establishes these separate iteration domains; it does not by itself establish which inactive records are reachable in every game state.
- The comparison region is used to calculate candidate equipment values, but every UI path that consumes it was not exhaustively audited. No claim is made about final display rounding or whether all comparison views share this code.
- The reports do not establish concrete item values because the corresponding ROM data is not present for a fresh extraction.

## Open work

1. Trace the seven item-record word ordinals through all readers and the derived-stat routine, then confirm names against the pinned record schema and original data.
2. Audit indirect/computed equipment-slot writes and any remaining callers of `$82:F846` / `$82:994E`; direct menu mutation and known all-party refresh edges are mapped in the transfer-path report.
3. Add deterministic fixtures for empty slots, each of six slots, 16-bit wrap boundaries, and comparison add/subtract once a lawful record fixture is available.
4. Re-run the matching checks against the exact ROM and record its hash when the ROM is available in the workspace.
