# Party base and derived stat arithmetic

## Evidence scope

This report follows the pinned reconstruction checkout `Cellenseres/Lufia2SNESRecomp` at `8c0c315d036ce38f48c18c1c766c78c7082e180b`, specifically its nested `Cellenseres/Lufia2Decomp` source at `91041650eadc44c80801a24eca026ecf43689590`.

The relevant reconstructed entry points are `Lufia2PartyBaseStats` for native routine `$81:F87F` and `Lufia2PartyDerivedStats` for `$81:F4D5`. These are source-backed arithmetic traces. They do not prove the ROM table bytes or all runtime callers.

## Base-stat calculation

The source computes seven word-sized work channels. It first derives a member table offset from the selected member index using a multiplication by `$0E`. For levels above 1, it accumulates one byte per channel for each level step, starting at level 1 and stopping when the requested level is reached.

The growth-row pointer starts at `$97:B62C + member_offset`. The row advances by eight bytes after each eight-level boundary. For each level step, the routine reads seven consecutive growth bytes and adds them to seven 16-bit work values. Byte addition and carry into the high byte are explicit; the routine passes the processor decimal flag to the emulated 8-/16-bit arithmetic helpers.

After the accumulated growth is scaled by a right shift of four, seven initial bytes are read from `$97:B93C + member_offset` at two-byte intervals and added to the seven work words. Thus the source exposes seven base-stat channels, a 4-bit fixed-point scale for accumulated growth, and a member-indexed initial-value table layout.

The loops and offsets are source facts. The seven channels’ canonical gameplay names, numeric ROM table contents, overflow behavior for every possible table payload, and correspondence to user-visible UI labels are not established by this trace alone.

## Derived totals

For the selected record at direct-page offset `$C1`, the source adds word fields and writes seven results in sequence:

| Base field | Modifier field(s) | Result field | Source behavior |
|---:|---:|---:|---|
| `$51` | `$74` | `$25` | 16-bit add |
| `$53` | `$76` | `$27` | 16-bit add |
| `$5D` | `$84`, `$92` | `$35` | two additions; first carry feeds the second |
| `$5B` | `$82`, `$90` | `$33` | two additions; values at or above 200 are written as 199 |
| `$59` | `$80`, `$8E` | `$31` | two additions; first carry feeds the second |
| `$57` | `$7E`, `$8C` | `$2F` | two additions; first carry feeds the second |
| `$55` | `$7C`, `$8A` | `$2D` | two additions; first carry feeds the second |

The source then computes result field `$29` as `$2D + $86`, replacing it with field `$78` when that override word is nonzero. It computes `$2B` from the average of result fields `$2F` and `$2D` (16-bit sum, then logical right shift by one), plus `$88`; a nonzero `$7A` replaces that result. The function uses 16-bit arithmetic helpers configured from the current decimal flag.

The code's `StatTotal` records are explicitly described as a base word plus one or two modifiers. The 199 cap is applied only to the channel written to `$33`; the other six channels are not capped here. The names and gameplay interpretation of these fields are intentionally left unresolved.

## Equipment and copy path

The pinned decomp header names `$82:F846` as equipment-modifier rebuild and `$82:F86D` as all-party equipment/stat rebuild in its declarations (the implementations are in `party_equipment.c`). The source path is:

1. Each member record has six equipment slots beginning at record offset `$66`; each slot occupies a word. The equipment rebuild selects each of the six slots in order.
2. A nonzero slot item ID is masked with `$01FF`, loaded through the item-record path at `$81:F1C5`, and its seven word modifiers are read from the item record buffer starting at offset `$1E`.
3. Those seven item modifiers are added, as 16-bit words, to the member record's seven modifier words at offsets `$86,$88,$8A,$8C,$8E,$90,$92`. Empty equipment slots do not add item modifiers. The accumulation routine itself does not apply a stat cap.
4. The all-record rebuild starts at record address `$0BAD`, visits seven records at stride `$BE`, rebuilds each record's equipment modifiers, then calls the derived-stat routine `$81:F4D5`. This is a seven-record rebuild loop; it is not evidence that seven characters are simultaneously in the active menu or battle party.
5. The active-equipment refresh path instead iterates the menu's active member count, rebuilds that member's modifiers, and calls the same derived-stat routine.

The seven equipment words line up by record offset with the data read by `kStatTotals`: `$8A,$8C,$8E,$90,$92` are second modifiers for five direct sums, while `$86` and `$88` are used in the derived `$29` and `$2B` formulas. This is a structural offset relationship from the pinned source; the canonical names and display meaning of each stat remain unknown. The additional first modifiers at `$7C-$84`, override fields `$78/$7A`, and other total fields are not explained by this equipment path alone.

The header also identifies `$81:F4ED` as a member-stat-plus-equipment routine, `$81:F481` as the copied-member totals path, and `$81:F576` as a checkpoint before copy-back. The implementation path above establishes the rebuild and recomputation order but does not trace every UI, battle, save, or item caller.

## Item-record source of equipment modifiers

The item loader at `$81:F1C5` takes the packed item ID from `$0A06`, masks it to nine bits, and resolves a per-item pointer through the bank-`$96` pointer table beginning at `$96:CF69`. It copies nine initial bytes to the item record buffer, then reads four mask bytes. Each mask controls eight possible 16-bit fields. Set bits cause a word to be read from the compact source stream and written to its indexed field slot; unset slots stay zero because the destination buffer is cleared first.

The equipment rebuild reads seven words from `WRAM_RECORD_BUFFER + $1E`. This confirms that equipment modifiers are consumed from a fixed seven-word region of the loaded item-record buffer, even though the source item stream stores optional words compactly. The exact mapping from each item’s ROM bytes to those seven words depends on its mask bytes and record payload; those values are absent from this source-only trace. The code does not establish whether every equipment item sets all seven fields.

## Evidence labels and open work

**Verified in pinned source:** seven base-stat work channels; member-indexed growth and initial-value table addressing; growth accumulation and four-bit scaling; seven derived totals; the field offsets and arithmetic order above; one explicit 199 cap; two conditional override words; arithmetic helpers receive decimal-mode state.

**Unknown from this evidence:** stat names; actual growth and initial-value table contents; exact visible-stat mapping; all equipment modifier producers; table-driven bounds and exceptional inputs; runtime equivalence against the USA ROM.

## Source pointers

- `lib/lufia2-decomp/include/lufia2/party.h`: entry-point comments for `$81:F4D5`, `$81:F481`, `$81:F4ED`, and `$81:F87F`.
- `lib/lufia2-decomp/src/party/stats.c`: `kStatTotals`, `SumStat`, `UpdateDerivedTotals`, `AccumulateLevelGrowth`, `ScaleLevelGrowth`, `AddInitialBaseStats`, and `Lufia2PartyBaseStats`.
