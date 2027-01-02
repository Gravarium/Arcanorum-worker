# Bank-$96 character record loader contract

## Scope and evidence

This report follows `$81:FC0B` (`Lufia2PartyNewRecord`) and the pointer lookup it shares with battle character helpers. It records source-byte and destination-record offsets derived from the instruction-order model in the pinned decompilation. It does not recover bank-$96 payload bytes, table row contents, or original-ROM runtime behavior.

Relevant source:

- `upstream/Lufia2SNESRecomp/lib/lufia2-decomp/src/party/level_up.c`
- `upstream/Lufia2SNESRecomp/lib/lufia2-decomp/src/battle/battle_character.c`
- `upstream/Lufia2SNESRecomp/lib/lufia2-decomp/src/battle/battle_setup_internal.c`

## Pointer resolution and destination

`Lufia2PartyNewRecord` uses character ID `$09F2` to index the bank-$96 word table at `$96:85C0` with `2 * ID`, then adds `$85C0` to the stored word to form the source record pointer in bank `$96`. The destination is the record pointer already installed in direct page `$B2` (a long-indirect pointer in bank `$7E`). The routine writes the ID byte from `$09F2` to destination offset `$50`.

`Lufia2CharacterSpritePointer` at `$81:FCE2` implements the same lookup with explicit register-width behavior: it masks A to `$00FF` in 16-bit mode, doubles it, reads a 16-bit word from bank `$96:$85C0+2*ID`, then clears carry and adds `$85C0` in 16-bit A before returning the resolved offset in X. For the full byte input domain, the table-byte address offset is `0..$01FE` (256 two-byte index positions); no local maximum-ID, table-length, or pointer-range check is present. The helper restores Y and DBR and returns with M=8/X=16. The backing layout places `$96:85C0` in `tables.dat` run 1220, but its actual relative words are unavailable. This source contract does not prove that all 256 IDs are valid character records.

The same table shape is used by `Lufia2CharacterSpritePointer` and the battle sprite helpers. The encounter loader loops enemy keys in `$1345..$134A`, skips `$FF`, sets `$09F2`, installs the slot's destination record pointer in `$B2`, then calls `$81:FC0B`. Thus this record parser serves newly created party records and battle enemy records; the exact per-ID source records remain absent.

### Data-bank context of the `$09F2` read

The USA listing and pinned implementation set DBR to `$96` before the absolute `LDA $09F2`. That bus address is `$96:09F2`, which aliases low WRAM `$7E:09F2` because banks `$80-$BF` mirror `$7E:0000-$7E:1FFF`; the encounter caller stages the ID at `$09F2`. The selector harness models this alias explicitly and seeds canonical `$7E:09F2`. This resolves the apparent caller/DBR mismatch from source plus the pinned SNES memory map. It still does not verify a retail-ROM run or the actual authored record bytes.

## Synthetic pointer arithmetic check

`tools/bank96_character_pointer_test.c` calls the actual `$81:FCE2` implementation for every byte ID `$00..$FF` using synthetic relative-pointer words. It checks the doubled table index, 16-bit base addition (including a synthetic wrapping case), return PC, Y/DBR/stack preservation, and returned width state: 1,792 assertions pass. This validates the recovered helper against controlled memory only; it does not establish any authored pointer-table values, valid character-ID set, or bank-$96 script reachability. The aggregate command is `python3 projects/lufia2/tools/run_synthetic_c_harnesses.py`.

`tools/bank96_character_record_selector_test.c` calls the actual `$81:FC0B` constructor against synthetic record bytes and checks the selector loop, fixed name copy, ID destination, return address, DBR and stack. Selector 5 consumes a `$BEEF` payload without copying it; selectors 6, 7 and 8 write `$1122`, `$3456` and `$789A` at `$48/$4A/$4C`. High selectors 133/134/255 check `$0146/$49/$013B`, including the carry-through-width-change edge. Its bus fixture aliases bank `$96` low WRAM at `$09F2` to canonical `$7E:09F2`; table/index and payload bytes are fixture values.

## Fixed source reads observed in `$81:FC0B`

The source pointer in X advances as bytes or words are consumed. The fixed reads below are the offsets relative to the resolved bank-$96 record pointer; the destination offsets are relative to the record at `[$B2]`.

| Source offset(s) | Destination offset(s) | Operation established by the routine |
| --- | --- | --- |
| `$00..$0C` | `$00..$0C` | Copies 13 consecutive bytes. The local source comment calls this the name field; its exact encoding is not established here. |
| `$0E` | `$0E` | Copies one byte. |
| `$11..$14` | `$25..$28` | Copies two consecutive little-endian words. |
| `$15..$18` | `$78..$7B` | Copies two consecutive little-endian words. |
| `$19..$1C` | `$7E/$80/$82/$84` | Reads four bytes; each byte is doubled and stored as a 16-bit word. |
| `$21` onward | Dynamic destination offsets | Begins the selector/payload sequence described below. |

Source bytes `$0D`, `$0F..$10`, and `$1D..$20` are not consumed by these fixed operations. The selector loop starts at `$21`. That is a source-offset observation only; it does not establish that the skipped bytes are reserved or unused by other code.

After the fixed copies, the routine also copies existing destination words from `$25` and `$27` to `$11/$51` and `$13/$53`, respectively, then calls the derived-stat routine. These are destination-record initialization steps, not additional bank-$96 reads.

## Variable selector entries

Starting at source offset `$21`, the routine reads selector bytes until it encounters zero. Each nonzero selector consumes a following 16-bit little-endian payload. Selectors below 6 skip their payload without writing it. For selector `s >= 6`, the destination offset is:

```text
$48 + 2 * (s - 6)
```

Selectors 6, 7 and 8 write destination words `$48`, `$4A` and `$4C`. There is a significant high-selector detail: `SBC #$06` and `ASL A` run with 8-bit A; `REP #$20` then widens A without clearing carry, and `ADC #$0048` consumes the carry left by `ASL`. For selector `s`, let `n=(s-6) mod 256`; the destination is `$48 + ((2*n) mod 256) + (n >> 7)`. Thus selector 133 writes `$0146`, selector 134 writes `$49`, and selector 255 writes `$013B`. This is the exact source-model arithmetic, not evidence that these high selectors appear in authored records. The source loop has no local record-length bound; the terminator byte and available payload must come from the bank-$96 record data.

This computed destination can overlap fields otherwise treated as party equipment/stat state. Selectors `$15..$2B` (decimal 21..43) map to even destination offsets `$66..$92`, inclusive. Thus selector `$15` can write the first word of the six equipment slots at `$66`, while selector `$2B` can write the final secondary modifier word at `$92`; intervening selector values cover every other word in that range. The constructor itself does not distinguish party records from enemy records or reject these selectors. This proves an address alias in the source arithmetic only. Whether any authored party template contains these selector values, and whether later initialization overwrites a particular word, remain data/order questions because the bank-$96 records are unavailable here.

Enemy initialization uses this same constructor. The enemy script dispatch reads destination word `$4A` as a relative script offset, so a selector-7 entry is the source-level producer for that field when present. The selector byte, payload values, presence per enemy, and bytes of the referenced script are data-dependent and not recoverable from this source trace alone.

## Confirmed and unresolved

**Confirmed from pinned source:** bank-$96 pointer-table lookup; destination record pointer contract; ID copy to `$50`; fixed read/write offsets above; zero-terminated selector/payload loop; selector-to-destination arithmetic; use of selector 7 to populate the word at `$4A` for the enemy script path; and the computed alias range `$66..$92` for selectors `$15..$2B`.

**Unresolved:** pointer table values; character IDs and records; name encoding; meanings of most fixed fields and selectors; selector-list lengths; actual selector-7 payloads; script bytes and conditions; and exact-ROM/runtime correspondence. No ROM file or game run was available for this trace.

## Synthetic selector/parser check

`tools/bank96_character_record_selector_test.c` calls the actual `$81:FC0B` constructor with synthetic bank-$96 bytes. It places a skipped selector 5 followed by selectors 6, 7, 8, 21, 43, 133 and 255, then terminates the list. The harness checks writes at `$48/$4A/$4C`, the computed party-record boundary words `$66/$92`, the high-selector carry/wrap cases, that selector 5 does not write, the stored ID, copied name bytes, return address, DBR and stack. This specifically validates the source-level selector loop and alias endpoints with controlled fixtures; it does not establish that these values occur in authored records. The selector list begins at `$21`: the byte-to-word copy runs from destination `$7E` through `$84`, ending with X at `$1D`, and the four explicit X increments advance to `$21`.
