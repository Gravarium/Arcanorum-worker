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

In the pinned implementation, `$81:FC0B` saves the incoming DBR and sets DBR to `$96` before `LoadAAbsolute8(..., $09F2, 0)`. Under the modeled 65816 absolute-address rule, that instruction reads `$96:09F2`, not `$7E:09F2`. The synthetic parser fixture seeds `$96:09F2` so it follows the actual modeled instruction sequence. This is not reconciled here with the encounter caller's apparent `$09F2` WRAM staging; confirm against the raw USA listing and a retail ROM before treating `$09F2` as a WRAM ID at this call boundary. The source-level parser test therefore validates its implemented bus accesses, while the intended runtime relationship remains an open question.

## Synthetic pointer arithmetic check

`tools/bank96_character_pointer_test.c` calls the actual `$81:FCE2` implementation for every byte ID `$00..$FF` using synthetic relative-pointer words. It checks the doubled table index, 16-bit base addition (including a synthetic wrapping case), return PC, Y/DBR/stack preservation, and returned width state: 1,792 assertions pass. This validates the recovered helper against controlled memory only; it does not establish any authored pointer-table values, valid character-ID set, or bank-$96 script reachability. The aggregate command is `python3 projects/lufia2/tools/run_synthetic_c_harnesses.py`.

`tools/bank96_character_record_selector_test.c` calls the actual `$81:FC0B` constructor against synthetic record bytes and checks the selector loop, fixed name copy, ID destination, return address, DBR and stack. Selector 5 consumes a `$BEEF` payload without copying it; selectors 6, 7 and 8 write `$1122`, `$3456` and `$789A` to destination words `$48`, `$4A` and `$4C`. Its table/index and payload bytes are fixture values, and the DBR `$96` address observation above is deliberately left unresolved against caller/ROM behavior.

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

Therefore selector 6 writes destination word `$48`, selector 7 writes destination word `$4A`, selector 8 writes `$4C`, and so on. The source loop has no local record-length bound; the terminator byte and available payload must come from the bank-$96 record data.

Enemy initialization uses this same constructor. The enemy script dispatch reads destination word `$4A` as a relative script offset, so a selector-7 entry is the source-level producer for that field when present. The selector byte, payload values, presence per enemy, and bytes of the referenced script are data-dependent and not recoverable from this source trace alone.

## Confirmed and unresolved

**Confirmed from pinned source:** bank-$96 pointer-table lookup; destination record pointer contract; ID copy to `$50`; fixed read/write offsets above; zero-terminated selector/payload loop; selector-to-destination arithmetic; and use of selector 7 to populate the word at `$4A` for the enemy script path.

**Unresolved:** pointer table values; character IDs and records; name encoding; meanings of most fixed fields and selectors; selector-list lengths; actual selector-7 payloads; script bytes and conditions; and exact-ROM/runtime correspondence. No ROM file or game run was available for this trace.

## Synthetic selector/parser check

`tools/bank96_character_record_selector_test.c` calls the actual `$81:FC0B` constructor with synthetic bank-$96 bytes. It places a skipped selector 5 followed by selectors 6, 7 and 8, then terminates the list. The harness checks the three resulting destination words, that selector 5 does not write, the stored ID, copied name bytes, return address, DBR and stack. This specifically validates the source-level selector loop with controlled fixtures; it does not establish that any such sequence or payload occurs in an authored record. The selector list begins at `$21`: the byte-to-word copy runs from destination `$7E` through `$84`, ending with X at `$1D`, and the four explicit X increments advance to `$21`.
