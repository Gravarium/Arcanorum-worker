# Item record layout and loader

## Scope and evidence

This report documents the source-level item record reader and the field offsets whose consumers are visible in the pinned source basis recorded in [SOURCE_BASIS.md](../SOURCE_BASIS.md). Primary source:

- `lib/lufia2-decomp/src/item/item_records.c`
- `lib/lufia2-decomp/src/item/item_equipment_kind.c`
- `lib/lufia2-decomp/src/menu/menu_party_actions.c`
- `lib/lufia2-decomp/src/menu/menu_pending_item.c`
- `lib/lufia2-decomp/src/item/menu_application.c`
- `lib/lufia2-decomp/src/menu/menu_shop_preparation.c`
- `lib/lufia2-decomp/src/battle/battle_command_lists.c`
- `lib/lufia2-decomp/src/battle/battle_action_handlers.c`
- `lib/lufia2-decomp/src/battle/battle_special_actions.c`
- `lib/lufia2-decomp/src/menu/menu_description.c`

No ROM-backed extraction was available for this pass; all facts below describe the pinned decoder and consumers.

[`tools/item_record_loader_test.c`](../tools/item_record_loader_test.c) exercises `$81:F1C5` using synthetic pointer/name/record data and an explicit low-WRAM bank mirror. Its 84 checks cover the name, direct bytes, mask-to-slot expansion, sparse positions, little-endian word order, and repeated-load behavior when optional upper slots are inactive. It does not validate authored ROM values. `tools/item_record_id_sweep_test.c` additionally executes the actual loader for every masked item ID `$000..$1FF`, with distinct synthetic pointer entries, per-ID 12-byte names, and record payloads. All 512 cases verify the 9 direct bytes, zero-mask optional region, trimmed name/terminator, decoded record pointer, and CPU/DBR/stack/width restoration. It validates the ID-index and name-stride mechanics only; item names, pointer values, and records remain synthetic.

## Confirmed decoder structure

- Item IDs are masked to nine bits (`$01FF`). The 16-bit item record pointer is looked up through bank-$96 table `$96:CF69`, then offset by `$CF69` to form the record address in bank $96.
- The item name is selected by ID from bank-$9E name data at 12 bytes per item. The loader copies all 12 bytes, appends/keeps a zero terminator, and clears trailing spaces.
- Before a load, the loader clears 54 bytes from `$0B77` through `$0BAC`, covering the name and shared record buffer.
- The first nine bytes of the item record are copied directly to the decoded field area at `$0B84`. The next four bytes are masks. Each mask controls eight 16-bit logical slots. For each bit set, one 16-bit word is consumed from the packed bank-$96 record and written to the corresponding decoded slot. The output slot offset advances by two for every mask bit whether set or clear.
- The four masks therefore describe up to 32 optional 16-bit values. The decoder expands these values into fixed offsets rather than leaving them packed. There are no semantic labels in this decode routine.
- The loader's preceding scratch clear spans `$0B77..$0BAC`. Optional output slots start at `$0B8D` and advance by two bytes; this clear covers slots 0–15 through `$0BAC`, but not slots 16–31 starting at `$0BAD`. A clear mask bit skips the output store, so after a prior load those upper 16 slots retain their previous bytes. The masks determine whether those slots are active; this pass does not establish whether every consumer checks the relevant bit before reading.

## Field uses established by consumers

Offsets below are relative to `WRAM_RECORD_BUFFER` (base `$0B77`). They describe how code uses bytes, not a fully recovered schema.

| Offset | Confirmed use in source | Boundary |
| --- | --- | --- |
| `+$0D` | Item flags: bit `$20` blocks inventory discard and shop sale, and the Capsule-feed routine uses the same 8-bit mask as an early feed rejection gate; pending-item use tests bit `$40` or `$01` depending on context; shop paths test bit `$02`; `$82:F893` tests bit `$08` for an equipped item's record. | These are raw consumer gates, not a complete bit schema; see the [flag consumer report](item-record-flag-consumers.md). Complete meanings and interactions remain open. |
| `+$0E` | `$82:C683` reads a 16-bit word beginning at `+$0D` and tests `$8000`, which is bit 7 of this adjacent byte, only after `$82:C647` returns carry set. | A set bit skips the Capsule-feed packed-count increment; a clear bit performs it. The item still continues through food-tier selection either way. The bit's semantic label is unknown, and the checked native source has no other explicit consumer of this byte. |
| `+$0F` | Pending-item code tests zero/nonzero before following an item effect path; `$81:BF3F`'s battle item-list builder also forwards this byte to `$2118` (`SNES_WMDATA`) near the end of each nonempty entry. | The effect-code meaning remains open; list emission is a raw-byte consumer, not a decoded label. |
| `+$10` | The menu string VM names this byte `ITEM_ICON` and copies it into the low byte of an item-name tile; `$81:BF3F`'s battle item-list builder also forwards it to `$2118` before writing the 12-byte name. | The source establishes an icon/tile use. The original item-to-icon values and actual artwork remain unavailable. |
| `+$0x12` | Shop preparation reads a 16-bit value and passes it to the price calculation helper. | The unit/formula and whether every item uses this field the same way are unconfirmed. |
| `+$0x14` | Low byte of item record word 7; equipment-kind routine shifts its mask until the first set bit and returns that bit index. | Concrete equipment-class names require table data. |
| `+$0x15` | High byte of item record word 7; ANDed with a member mask for equipment eligibility and shop preview. | Character-bit meanings require table data. |
| `+$0x16` | A 16-bit value is loaded into Y and used with bank $96 in menu item application; the battle item handler also reads it as a fallback word when `+$18` is zero. | Treat as caller-specific script/data references; the global record schema and exact pointer target are not fully proven. |
| `+$0x18` | The battle item handler reads this 16-bit word and passes it to the message-building routine; if zero, it reads `+$16` instead. | This establishes a primary/fallback selection in this battle path, not the contents or rendered wording. |
| `+$0x1A` | The normal battle attack handler reads this 16-bit word as its attack-message pointer after loading the staged item; the same read occurs after loading a target-record item for the follow-on message. | A zero pointer selects the handler's actor-dependent fallback message; concrete text and pointer values are unavailable. |
| `+$0x1E` through `+$0x2B` | Seven consecutive 16-bit values feed party equipment modifier accumulation and equipment comparison. | Their semantic stat labels and actual item values remain open. |
| `+$0x1C` | Battle item and equipment script setup loads this value as a relative offset from the item record pointer in bank $96; the battle-item path selects a fallback script when it is zero. | The menu item-use path uses a separate field at `+$0x16`; opcode meanings remain open. |
| `+$0x30` | Battle item action reads this byte after loading an item and routes its adjusted value into the battle effect state; an alternate attack route reads and shifts the same byte before effect playback. | The byte's table values and concrete effect/animation mapping are unavailable. |
| `+$0x34` | The menu description loader reads this 16-bit word from an item record as its secondary-description ID. A nonzero value is used to select a six-byte secondary record through bank-$84 table `$84:8F10`. | The table entries and resulting authored description text are unavailable. This slot is within the loader's clear span. |

A source-wide `WRAM_RECORD_BUFFER` reference census found no named fixed-offset item consumer beyond `+$34`; the dynamic battle-IP name read is limited to six words (`+$00..+$0A`), and the equipment modifier loop is bounded at `+$1E..+$2B`. No checked named decomp C path addresses optional slots 16–31 (`+$36..+$54`). This does not exclude computed pointer flows without an explicit buffer reference, unfinished code, native listing-only paths, or unknown runtime reachability.

The item name and decoded fields share a scratch region in WRAM but use separate base offsets: the name starts at $0B77, and decoded fields start at $0B84. Do not treat the scratch buffer as a permanent per-item object.

### Ancient Cave direct-table consumers

`CaveCollectItems` in `lib/lufia2-decomp/src/cave/ancient_cave.c` reads the bank-$96 item pointer table at `$CF69` directly instead of calling `$81:F1C5`. Its source field offsets map to the common decoded layout because the decoder copies the first nine record bytes to `WRAM_RECORD_BUFFER + $0D`:

| Raw item-record offset | Common decoded offset | Ancient Cave use |
| --- | --- | --- |
| `+$00` | `WRAM_RECORD_BUFFER + $0D` | Requires bit `$02` (`ITEM_FLAG_FIELD_USABLE`) and rejects bit `$20` (`ITEM_FLAG_EXCLUDED`). |
| `+$01` | `WRAM_RECORD_BUFFER + $0E` | Rejects bit `$20` (`ITEM_FLAG_EXCLUDED`). |
| `+$05..+$06` | `WRAM_RECORD_BUFFER + $12..+$13` | Unsigned 16-bit price; candidates with `price >= floor_limit` are skipped. |
| `+$07..+$08` | `WRAM_RECORD_BUFFER + $14..+$15` | Bit `$0001` of the 16-bit word routes the item to list B; clear routes it to list A. This is one consumer-specific use of the same word whose other consumers derive equipment masks. |

The scan visits 466 pointer entries in two-byte steps (`Y = $0000..$03A2`) and appends the selected item ID (`Y >> 1`) as a word. For floors below `$3C`, the limit is `1000 * (floor + 1)`; at floor `$3C` and above the limit is `$FFFF`. Since the comparison rejects carry-set `price >= limit`, a record exactly equal to the finite limit is excluded. This is a direct source contract, not confirmation of table contents or the actual item IDs used by a generated floor. The dedicated Ancient Cave report also records list selection and the later narrowed chest-list count behavior.

### Battle command-list raw field consumers

`Lufia2BattleItemCommands` (`$81:BF3F`) loads each eligible item through `$81:F1C5`, then emits a record through the PPU data port. In addition to its name, item ID, and quantity-derived characters, it sends record byte `+$10` to `$2118` before the name bytes and byte `+$0F` after the quantity/unit bytes. The menu string VM's `MenuItemName` at `$80:8B73` independently reads `$0B87` (record `+$10`) under the source constant `ITEM_ICON` and stores it in the low byte of the output tile. This supports the same icon/tile role in the battle list, although the original icon table and tile artwork remain unavailable. The earlier byte `+$0D` contributes a separate high-bit gate to the first stream byte.

The source names `+$10` as an item icon in the menu string path, but this pass does not decode the battle tilemap stream or inspect item table values. No further category, effect, or equipment meaning is inferred from the write order.

### Battle item action record consumers

`RunItemAction` in `battle_action_handlers.c` loads the selected item, reads decoded byte `+$30`, adjusts it, and stores the result in the battle effect work byte. It then reads the 16-bit words at `+$18` and `+$16`; a zero `+$18` selects `+$16` before the value is passed to the message builder. The attack handler reads `+$1A` for the item attack message, and uses an actor-dependent bank-$85 fallback if the word is zero. Its later target-record item load repeats the `+$1A` read. `Lufia2BattleBeginItemAction` also reads `+$30` for its item-parameter route and shifts the byte before effect playback. These reads establish use and branch order, not the names of effects or message text. The menu application's `+$16` consumer remains a distinct caller path and is not presumed to share the battle meaning.

## Safe conclusions versus unknowns

### Secondary item-description message-ID join

The item record's `+$34` word has a source-confirmed downstream route beyond secondary-record selection:

1. `$82:FEDC` loads the selected item with `$81:F1C5` and stores the decoded word at `WRAM_RECORD_BUFFER + $34` into `WRAM_MENU_DESCRIPTION_SECONDARY_ID` (`$1519`).
2. `$82:FEFE` selects the secondary-description record only when that ID is nonzero. It uses the ID minus one as a doubled index into the pointer table rooted at `$84:8F10`; the selected pointer is advanced by six bytes, matching the source's six-byte record step. It then sets `WRAM_BATTLE_ACTION_MESSAGE_ID` (`$0A11`) to `$0300 + ID` and calls `$85:C4F1`.
3. The shared parser at `$85:C4F1` subtracts `$00D0` from IDs at or above `$0300`, doubles the resulting ID, and reads the resource pointer from `$97:8000`. Thus this caller's parser lookup index is `2 * ($0230 + secondary_ID)`, with 16-bit arithmetic. For example, secondary ID 1 maps to doubled index `$0462`; this is only the index calculation, not a recovered table entry or text.
4. The parser expands the selected encoded message into `$7F:F000`. `$82:FEFE` then records description kind 2; the caller's draw path handles prompt/draw state separately.

This joins the secondary-description ID to the shared message resource format without resolving the actual pointer tables, dictionary-expanded text, or displayed result. The message parser's command classes and formatting behavior are documented in [battle action-message resource expansion](battle-action-message-resource-expansion.md). Do not infer from the `$0300` prefix that the secondary item table has a particular semantic category beyond this observed caller convention.

**Confirmed:** item ID mask, name stride, record pointer lookup, buffer clear range, nine direct bytes, four mask bytes, up to 32 optional words, that absent optional slots 16–31 retain prior buffer values across loader calls, the listed field consumers including the `+$34` secondary-description selector, battle-list stream writes for offsets `+$0D`, `+$0F`, and `+$10`, and battle item/attack handler reads of `+$16`, `+$18`, `+$1A`, and `+$30`.

**Unknown:** exact commercial table bytes, every field's meaning, all flag bit semantics, whether optional-word omissions have defined defaults in every consumer, and original-runtime parity.

**Inference only:** the class mask and member mask are structurally part of equipment eligibility because the consumers use them together. This does not assign names to class or character bits.

## Next bounded work

1. Trace remaining consumers of record offsets and consolidate uses without assigning guessed field names.
2. Recover exact item record values only from an available lawful ROM/fixture and record its hash and extraction procedure.
3. Cross-check this source-only upper-slot consumer boundary against native listing references and the exact US image when available.
