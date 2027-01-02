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
- The menu-side equipment-weight helper at `$82:BB6E` reads words `+$1E`, `+$20`, `+$22`, and `+$24`; it rewrites only `+$1E` and `+$20` with a weighted pair used by equipment presentation/automatic selection. This report does not infer a semantic label for those source fields.
- Explicit mutation and lifecycle callers are now mapped in [equipment and inventory transfer paths](equipment-inventory-transfer-paths.md): equip/replace, unequip, discard, automatic selection, alternate selection, shop close/transaction, default-record initialization/reset, save restore, and active-party refresh.

## Direct readers of the seven item words

The focused source search for these record-buffer offsets found four direct reader families in the pinned C source:

| Reader | Direct use of item-record words |
| --- | --- |
| `party/party_equipment.c`, `$82:F846` path | Adds all seven words at `+$1E..+$2A` by 16-bit ordinal into party accumulators `+$86..+$92`. |
| `party/party_equipment_comparison.c`, `$82:F76B/$82:F7B4/$82:F7FD` | Reads all seven words to create, add to, or subtract from the separate comparison vector at member `+$37..+$43`. |
| `menu/menu_party_actions.c`, `$82:BE71` and its equipment picker callers | Copies all seven item words into the candidate/current comparison vector. The strongest-item scan also calls the weight helper before comparing candidates. |
| `menu/menu_party_actions.c`, `$82:BB6E` | Reads `+$1E,+$20,+$22,+$24`; produces `score0 = record[$1E] + record[$22]` and `score1 = record[$20] + (record[$24] >> 2) + (record[$22] >> 2)`. These are 16-bit binary accumulator operations with carry cleared before each ADC. |

No additional direct source reads of these literal record-buffer word offsets were found by the scoped search across `lib/lufia2-decomp/src`. This does not rule out indirect/table-driven consumers, and does not provide the original record values. The `$BB6E` transformed pair is used for automatic strongest-item comparison; its user-facing meaning remains unknown.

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

## Modifier field lifecycle

The field lifecycle is now source-mapped separately from the semantic names. Offsets below are relative to one `$BE`-byte party record.

| Field range | Source-confirmed writers / lifecycle | What remains unknown |
| --- | --- | --- |
| `$74..$84` (9 words) | `Lufia2PartyNewRecord` first clears a fresh `$BE`-byte destination, then copies template words into part of this range. `Lufia2PartyUnpackMemberBare` restores all nine words from its source record. `Lufia2PartyClearPrimaryModifiers` can zero all nine words for the record selected by direct page `$2A`; capsule stat-block setup calls that clear before building its work record. | Whether every template/source word is a persistent character bonus or a temporary modifier, and the authored values. |
| `$86..$92` (7 words) | `Lufia2PartyClearSecondaryModifiers` zeros all seven words. Equipment rebuild then sums the seven item-record words into them. Capsule stat-block setup invokes this clear on the capsule work record. | Whether other computed writes or indirect callers exist beyond the scoped source census; exact original item values. |
| `$66..$72` (7 words) | Stored-member unpack restores seven equipment words. Bare-member unpack clears them. The equipment rebuild reads six two-byte slots at `$66..$70`; the seventh word at `$72` is copied by the stored unpack but is not one of those six iterated equipment slots. | The full purpose of `$72` and whether other paths use it as an equipment slot or auxiliary field. |
| `$78/$7A` as stat outputs | Derived-stat code treats these two words as nonzero overrides for outputs `$29/$2B`, while also using the modifier ranges as inputs. | Which game-facing values these outputs represent without joining a complete record schema and original data. |

These are field-level source facts, not proof of when each path runs in a real playthrough. The new-record harness exercises a synthetic bank-$96 template, and the bare-unpack integration harness exercises synthetic stored bytes; neither supplies original table contents. The report therefore does not call the primary range “base stats” or assign names to individual modifier words.

One computed writer requires particular care: `$81:FC0B` parses selector/payload pairs from bank-$96 records and can address `$66..$92` with selectors `$15..$2B`. The arithmetic and overlap are source-confirmed; occurrence in actual party template data is unknown. The selector report and synthetic constructor harness now record/check both alias endpoints. Equipment-slot mutations also use a computed Y address, `$66 + 2*slot`, through the selected record pointer in direct page `$2A`; the six-slot UI paths are the callers that constrain the normal slot index to 0..5. Other absolute references to values such as `$66` in battle code are not counted as party-field writers without a matching party-record base pointer.

## Rebuild call-edge census

A scoped literal-target search across `lib/lufia2-decomp/src` found the following source call families. These edges complement the mutation timing already documented in [equipment and inventory transfer paths](equipment-inventory-transfer-paths.md).

| Target | Source call sites / dispatch form | Role |
| --- | --- | --- |
| `$82:F846` | `party/party_equipment.c` at `$82:9959`; `party/party_refresh.c` at `$82:E89A`; `menu/menu_party_actions.c` at `$82:B9D1`, `$82:B910` (two branches), `$82:BB12`, `$82:BB1E`, `$82:BBB2`, `$82:BBCD`, `$82:BC29`, `$82:BC80`; and `menu/menu_price_followup.c` at `$82:EE0E`. | Rebuilds the selected member's seven equipment accumulators. The caller supplies the member pointer in direct page `$2A`; follow-up derived-stat calls and error/early-return ordering vary by caller. |
| `$82:994E` | `system/default_records.c` fixed target arrays at `$81:ED2C` and `$81:ED89`; `system/save_state_restore.c` fixed prepare-target array at `$85:C6FF`; `menu/menu_shop_control.c` at `$82:DB87`; `menu/menu_shop_equipment.c` at `$82:E138`. | Rebuilds all seven party records and derives their stats at default/reset, restore, and shop transaction boundaries. The three arrays contain compile-time fixed target addresses; they are table-driven calls, not runtime-derived target bytes in this source. |

The scoped source search did not find another computed target expression for either address. This is a C-source call-edge census, not proof against native fallback execution, unmodeled assembly, or ROM-driven runtime paths. The pinned bridge has dedicated address entries for both functions; those entries dispatch to the same named C implementations when the bridge path is selected.

The modifier names are intentionally left as ordinal words 0–6. The code proves their count, storage, and arithmetic, but this pass did not establish all seven meanings from a complete record schema plus independent data/runtime confirmation.

## Inferences and limits

- The six slots and seven-word modifier array strongly indicate equipment contributes a fixed vector to each member's stat calculation. The mapping from modifier ordinal to user-facing stat remains unconfirmed here.
- The all-record loop count is seven, while active refresh uses the current active-party count. The source establishes these separate iteration domains; it does not by itself establish which inactive records are reachable in every game state.
- The comparison region and direct reader families are source-mapped, but indirect/table-driven consumers may remain. No claim is made about final display rounding or whether every comparison view shares this code.
- The reports do not establish concrete item values because the corresponding ROM data is not present for a fresh extraction.

## Synthetic arithmetic fixture

[`tools/party_equipment_modifier_test.c`](../tools/party_equipment_modifier_test.c) calls `Lufia2PartyAccumulateEquipmentModifiers`, `Lufia2PartyRebuildEquipmentModifiers`, and `Lufia2MenuWeightEquipmentStats` with synthetic party/item records and a fixture child dispatcher. It retains the checks for seven independent 16-bit sums, wraparound without carry leaking into the next modifier, width-boundary handoff, six-slot rebuild, and preview prepare/add/subtract. It now also runs 65,536 input tuples through the two auto-equip score calculations, checking the exact 16-bit wrap of `word[$1E] + word[$22]` and `word[$20] + floor(word[$24]/4) + floor(word[$22]/4)`. The strict C11 harness passes 196,672 checks. This validates the source arithmetic, not the user-facing meaning of either score, the `$82:BB66` slot-handler table bytes, original item values, or ROM/runtime behavior.

## Open work

1. Confirm semantic names for the seven item-record word ordinals against a complete record schema and original data; the direct readers and derived-output join are source-mapped above.
2. Compare the source call-edge census above and the `$66..$92` selector alias with exact ROM/data/runtime evidence. The source paths are mapped; authored selector values, native fallback behavior, and runtime reachability remain unresolved.
3. Extend from the preview helpers into equip/replace/unequip transaction paths when a suitable item fixture is available; synthetic six-slot rebuild and preview prepare/add/subtract arithmetic now have coverage.
4. Re-run the matching checks against the exact ROM and record its hash when the ROM is available in the workspace.
