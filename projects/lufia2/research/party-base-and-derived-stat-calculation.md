# Party base and derived stat calculations

## Source scope

This report maps `Lufia2PartyBaseStats` and `Lufia2PartyDerivedStats` in `lib/lufia2-decomp/src/party/stats.c`, plus the member-record tail that consumes them. Revisions are listed in [SOURCE_BASIS.md](../SOURCE_BASIS.md). This is source-level behavior; table bytes were not extracted from a mounted original ROM.

## Base stats at a requested level

- The routine selects a member's growth row using member index times $0E and a growth table rooted at bank-$97 offset $B62C. The initial stat bytes use a separate table rooted at $B93C.
- Seven 16-bit working accumulators are cleared. Starting from level 1, the routine adds seven consecutive per-level growth bytes into them, with 8-bit row-window advances every eight levels. It uses decimal-aware byte addition when the CPU decimal flag is set.
- Each accumulated value is shifted right by four bits. The routine then adds seven initial base-stat bytes selected from the member's base-value table row. The initial table is stepped by two bytes per stat, so the raw seven bytes are not represented as a dense seven-byte row in this implementation.
- Accumulators are 16-bit; byte additions propagate carry into the high byte. The code explicitly preserves decimal-mode behavior in the additions. The actual row values are table data and remain unknown without extracting the original bytes.

`tools/party_base_stats_table_math_test.c` executes this source with synthetic table bytes and models the SNES multiply result registers. For member index 2 it checks the growth-table offset `$B70C` (`$B62C + 2*$70`) and initial-table stride offset `$B958` (`$B93C + 2*$0E`). At requested level 9, the loop applies seven bytes from the first row, advances the row by eight at the level-8 boundary, and applies one byte from the next row. Seven output values, the `>>4` scale and the initial-byte stride are checked. These fixture values validate operation order and arithmetic only; they are not extracted game data.

## Base-growth accumulator to record mapping

`MemberFinish` stores the seven calculated 16-bit base-growth accumulators in this order at record offsets `$51,$53,$55,$57,$59,$5B,$5D`. `kStatTotals` consumes those base offsets in the same order and writes the derived outputs below. This joins each growth accumulator to its destination without assigning unsupported names to the remaining values.

| Base accumulator | Stored base offset | Derived output offset | Confirmed label |
| --- | --- | --- | --- |
| 0 | `$51` | `$25` | Maximum HP |
| 1 | `$53` | `$27` | Maximum MP |
| 2 | `$55` | `$2D` | Unknown |
| 3 | `$57` | `$2F` | Unknown |
| 4 | `$59` | `$31` | Unknown |
| 5 | `$5B` | `$33` | Agility; capped at 199 |
| 6 | `$5D` | `$35` | Unknown |

The later derived fields `$29` and `$2B` are composed from other totals and addends/overrides; they are not direct members of this seven-value growth row.

## Derived totals

The derived routine reads base/modifier words from the selected member record and writes the outputs below:

| Output offset | Source word offsets | Rule in source |
| --- | --- | --- |
| $25 (maximum HP) | $51 + $74 | 16-bit addition |
| $27 (maximum MP) | $53 + $76 | 16-bit addition |
| $35 | $5D + $84 + $92 | 16-bit additions |
| $33 | $5B + $82 + $90 | 16-bit additions, clamp any sum >=200 to 199 |
| $31 | $59 + $80 + $8E | 16-bit additions |
| $2F | $57 + $7E + $8C | 16-bit additions |
| $2D | $55 + $7C + $8A | 16-bit additions |

The first addition's carry feeds the second addition where there are two modifiers. The code's arithmetic helper receives the current decimal-mode state, so these word sums preserve that path's decimal behavior.

It then computes:
- output $29 = last computed sum (the $2D inputs) + word at $86, unless nonzero override word at $78 replaces the result;
- output $2B = floor(($2F + $2D) / 2) + word at $88, unless nonzero override word at $7A replaces the result.

`tools/party_derived_stats_test.c` calls the actual derived routine with synthetic record words. It verifies wrapped 16-bit addition, carry propagation into the second modifier for `$35`, the `$33` result cap at 199, dependent totals `$29/$2B`, and both nonzero override paths. A separate decimal-mode case verifies BCD `$0099+$0001=$0100`; both binary and decimal cases check preservation of caller A/X/Y/P, DBR and stack. This is source arithmetic evidence only; values are not original equipment data, and the test does not name the unresolved displayed stats.

The equipment accumulator mapping is joined in [the equipment modifier report](party-equipment-modifier-rebuild.md#modifier-ordinal-to-derived-output-mapping): words `$86/$88` feed the constructed `$29/$2B` totals, while `$8A..$92` feed `$2D..$35`; the `$90` word contributes to `$33` Agility. The named consumers in `party_records.c` identify `$25` as maximum HP and `$27` as maximum MP; the same routine copies them into current HP `$11` and current MP `$13` on its restore paths. `menu_field_dispatch.c` also compares current HP against `$25` for its character-summary state. These cross-consumers confirm maximum HP and maximum MP. `menu_target_eligibility.c` explicitly names `$33` `TARGET_AGILITY` and applies a 199 threshold, matching the cap in `stats.c`. The other derived outputs and their input/modifier words remain identified by offsets; this source pass does not assign names to `$2D`, `$2F`, `$31`, `$35`, `$29`, or `$2B`.

## Menu display consumer

`menu_screen.c`'s `$82:E4D5` party-stat renderer starts each member's display pointer at the selected record plus `$29`. Its small-number loop reads seven 16-bit values at two-byte intervals through `$35`, so the UI consumes exactly `$29,$2B,$2D,$2F,$31,$33,$35` in that order. Before rendering, the code loads a per-party-slot word from `$82:E51A` and calls `$82:E4F9`; the role and contents of those setup paths are not identified here. This confirms that all seven outputs are intentionally grouped in a member-stat display, but does not reveal the label text or which remaining output means Attack, Defense, Intelligence, etc. The referenced source listing does not expose the pointed-to UI data, so no additional stat names can be assigned from this consumer alone.

## Member initialization and current HP/MP

The shared member-unpack tail copies stat words and experience data, computes base stats and the experience threshold, calls the derived-stat routine, then sets current HP at record offset $11 to the value stored at $25 and current MP at $13 to the value at $27. This full-HP/MP initialization is visible in the member initialization/unpack path; it is not claimed as a side effect of every level-up.

The two source entrypoints share that tail but supply different record layouts:

| Entry | Source-mapped setup before shared tail | Confirmed consequence |
| --- | --- | --- |
| `$81:ED8E` `Lufia2PartyUnpackMember` | Copies source header words at offsets `$00,$02,$04` into member-record offsets `$00,$02,$04`; restores level/prefix/name/trailer; restores seven equipment words at record offsets `$66..$72`; copies the source word reached after that variable-length identity/equipment region to `$BC`. | Saved equipment and its record words are copied before the shared stat calculation. |
| `$81:EE94` `Lufia2PartyUnpackMemberBare` | Restores level/prefix/name/trailer directly from source offset `$00`; explicitly writes zero to seven equipment words `$66..$72`; copies nine following words into `$74..$84`; copies the source byte at the resulting cursor to the low byte at `$BC`. | This path starts with no equipment words and supplies nine bonus words instead. |

Both store the member-record pointer in direct-page `$B2/$B4`. The shared tail reads the record's stored level, computes base stats and the 24-bit experience threshold, copies seven base words to `$51..$5D`, increments the member index, calls derived totals, then fills current HP/MP from their resulting maxima. This is a source control/data-flow trace, not an end-to-end unpack test: no authored serialized record, original ROM table bytes, or original save file was available to verify the variable-length name/trailer cursor and the two layouts against retail data.

`tools/party_unpack_bare_integration_test.c` executes the actual bare unpack entrypoint with a synthetic 24-bit bus that models bank `$97` low-WRAM mirrors and SNES multiply result registers. Its 40 checks compose the encoded level/prefix/name/trailer, seven cleared equipment words, nine copied bonus words, trailing byte, initial base rows, level-1 experience threshold, derived max HP/MP, current HP/MP, and return state. The trace exposes a record-field lifetime overlap: unpack writes the second trailer word at `$61-$62`, then `MemberFinish` replaces `$62-$64` with the 24-bit experience threshold. The test checks the remaining trailer low byte plus threshold low byte at `$61-$62`; it does not assign a user-facing meaning to this overlap.

`tools/party_unpack_stored_integration_test.c` executes the actual stored-form entrypoint with synthetic header, identity, seven equipment words, table rows and pre-seeded bonus words `$74/$76`. It then runs the actual six-slot equipment-modifier rebuild with a controlled item-record child and the actual derived-stat routine. Fifty-nine checks compose header/name/equipment restore, 9-bit item-ID masking, empty-slot skips, seven accumulated modifier words, all seven derived outputs, and current HP/MP. This makes the relationship explicit: unpack itself copies equipped IDs but does not build the equipment modifier vector; the save-restore caller later runs `$82:994E` after `$85:CBDC`, where each record's modifiers are cleared, six equipment slots are loaded, seven item words are accumulated, and `$81:F4D5` derives totals. The bare form instead copies nine bonus words at `$74..$84`. Together the two harnesses cover both unpack entrypoints and the stored equipment-to-derived path with fixtures. The item loader is a controlled child in the integration fixture, so authored item-record payloads, retail save records and ROM/runtime parity remain untested.

The Capsule path also calls this shared derived-stat routine using its work-record area. Its six populated base offsets and the unexplained `$53` gap are traced in [Capsule stat growth](capsule-monster-data-growth-and-feeding.md#capsule-stat-block-and-shared-party-derived-routine); this cross-system reuse does not establish a Capsule MP value or user-facing meaning for the other totals.

## Open points

- Exact base-growth and initial-stat table bytes, per-character row definitions, and the semantic stat labels.
- Complete equipment and temporary modifier producers for record offsets $74, $7C-$92, plus override behavior at $78/$7A.
- The status-screen text/label payload and the semantic names for the remaining displayed stat offsets are unavailable in the present source listing.
- Decimal-mode caller contexts and whether the source ever reaches these routines with decimal mode enabled in normal gameplay.
- Independent original-ROM and save-record fixtures were not run here.
- End-to-end stored and bare member unpack paths are not yet executed together with real authored member tables and serialized records; the arithmetic helpers have separate synthetic harnesses.

## Direct derived-stat callsite and Decimal-mode candidate

The checked-in USA listing has 15 direct `JSL $81:F4D5` references, mapped from the listing's `org` directives and instruction encoder. Their guest addresses are `$80:A58F`; `$81:EE7A`, `$81:EF79`, `$81:FCDA`; `$82:995E`, `$82:B2EA`, `$82:B9D6`, `$82:BB17`, `$82:BBB7`, `$82:BC2E`, `$82:BC85`, `$82:D317`, `$82:E89F`, `$82:EE13`; and `$85:D68A`. This is a textual callsite census in the pinned listing, not a complete runtime call graph or exact-ROM byte check.

One address window merits follow-up: the same bank-$82 listing segment contains `SED` at `$82:ED17` and a later direct call to `Lufia2PartyDerivedStats` at `$82:EE13`. The straight listing text between these addresses contains no `CLD` or `PLP`, and `$82:F846` (called immediately before the stat call) is shown as `PHP ... PLP`, preserving its entry status. This makes a decimal-mode caller state plausible for at least one nearby menu/update path and is consistent with the C routine explicitly passing `cpu->decimal` into its word-add helpers. It does **not** prove that control flows from that `SED` to `$82:EE13`: branches can leave the sequence, and other intervening service calls may change/restore status. Therefore caller Decimal-mode reachability remains a hypothesis, not a confirmed call-context fact. Resolving it requires a control-flow/status-state trace across those calls or a verified original execution trace.
