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

The public party header also identifies `$81:F4ED` as the routine for member `$C1` stats plus equipment, and `$81:F481` as the copied-member totals path. `$81:F576` is exposed as a checkpoint before copy-back. This connects the derived-total routine to a larger party-stat/equipment pipeline, but the complete equipment source-to-modifier mapping and all callers need their own trace.

## Evidence labels and open work

**Verified in pinned source:** seven base-stat work channels; member-indexed growth and initial-value table addressing; growth accumulation and four-bit scaling; seven derived totals; the field offsets and arithmetic order above; one explicit 199 cap; two conditional override words; arithmetic helpers receive decimal-mode state.

**Unknown from this evidence:** stat names; actual growth and initial-value table contents; exact visible-stat mapping; all equipment modifier producers; table-driven bounds and exceptional inputs; runtime equivalence against the USA ROM.

## Source pointers

- `lib/lufia2-decomp/include/lufia2/party.h`: entry-point comments for `$81:F4D5`, `$81:F481`, `$81:F4ED`, and `$81:F87F`.
- `lib/lufia2-decomp/src/party/stats.c`: `kStatTotals`, `SumStat`, `UpdateDerivedTotals`, `AccumulateLevelGrowth`, `ScaleLevelGrowth`, `AddInitialBaseStats`, and `Lufia2PartyBaseStats`.
