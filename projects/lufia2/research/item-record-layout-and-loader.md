# Item record layout and loader

## Scope and evidence

This report documents the source-level item record reader and the field offsets whose consumers are visible in the pinned source basis recorded in [SOURCE_BASIS.md](../SOURCE_BASIS.md). Primary source:

- `lib/lufia2-decomp/src/item/item_records.c`
- `lib/lufia2-decomp/src/item/item_equipment_kind.c`
- `lib/lufia2-decomp/src/menu/menu_party_actions.c`
- `lib/lufia2-decomp/src/menu/menu_pending_item.c`
- `lib/lufia2-decomp/src/item/menu_application.c`
- `lib/lufia2-decomp/src/menu/menu_shop_preparation.c`

No ROM-backed extraction was available for this pass; all facts below describe the pinned decoder and consumers.

## Confirmed decoder structure

- Item IDs are masked to nine bits (`$01FF`). The 16-bit item record pointer is looked up through bank-$96 table `$96:CF69`, then offset by `$CF69` to form the record address in bank $96.
- The item name is selected by ID from bank-$9E name data at 12 bytes per item. The loader copies all 12 bytes, appends/keeps a zero terminator, and clears trailing spaces.
- Before a load, the loader clears 54 bytes from `$0B77` through `$0BAC`, covering the name and shared record buffer.
- The first nine bytes of the item record are copied directly to the decoded field area at `$0B84`. The next four bytes are masks. Each mask controls eight 16-bit logical slots. For each bit set, one 16-bit word is consumed from the packed bank-$96 record and written to the corresponding decoded slot. The output slot offset advances by two for every mask bit whether set or clear.
- The four masks therefore describe up to 32 optional 16-bit values. The decoder expands these values into fixed offsets rather than leaving them packed. There are no semantic labels in this decode routine.

## Field uses established by consumers

Offsets below are relative to `WRAM_RECORD_BUFFER` (base `$0B77`). They describe how code uses bytes, not a fully recovered schema.

| Offset | Confirmed use in source | Boundary |
| --- | --- | --- |
| `+$0D` | Item flags: bit `$20` blocks inventory discard and shop sale, and the Capsule-feed routine uses the same 8-bit mask as an early feed rejection gate; pending-item use tests bit `$40` or `$01` depending on context; shop paths test bit `$02`; `$82:F893` tests bit `$08` for an equipped item's record. | These are raw consumer gates, not a complete bit schema; see the [flag consumer report](item-record-flag-consumers.md). Complete meanings and interactions remain open. |
| `+$0E` | `$82:C683` reads a 16-bit word beginning at `+$0D` and tests `$8000`, which is bit 7 of this adjacent byte, only after `$82:C647` returns carry set. | A set bit skips the Capsule-feed packed-count increment; a clear bit performs it. The item still continues through food-tier selection either way. The bit's semantic label is unknown, and the checked native source has no other explicit consumer of this byte. |
| `+$0F` | Pending-item code tests zero/nonzero before following an item effect path. | The effect-code meaning and all consumers remain open. |
| `+$0x12` | Shop preparation reads a 16-bit value and passes it to the price calculation helper. | The unit/formula and whether every item uses this field the same way are unconfirmed. |
| `+$0x14` | Low byte of item record word 7; equipment-kind routine shifts its mask until the first set bit and returns that bit index. | Concrete equipment-class names require table data. |
| `+$0x15` | High byte of item record word 7; ANDed with a member mask for equipment eligibility and shop preview. | Character-bit meanings require table data. |
| `+$0x16` | A 16-bit value is loaded into Y and used with bank $96 in menu item application. | Treat as a script/data reference used by the caller; the global record schema is not fully proven. |
| `+$0x1E` through `+$0x2B` | Seven consecutive 16-bit values feed party equipment modifier accumulation and equipment comparison. | Their semantic stat labels and actual item values remain open. |
| `+$0x1C` | Battle item and equipment script setup loads this value as a relative offset from the item record pointer in bank $96; the battle-item path selects a fallback script when it is zero. | The menu item-use path uses a separate field at `+$0x16`; opcode meanings remain open. |

The item name and decoded fields share a scratch region in WRAM but use separate base offsets: the name starts at $0B77, and decoded fields start at $0B84. Do not treat the scratch buffer as a permanent per-item object.

## Safe conclusions versus unknowns

**Confirmed:** item ID mask, name stride, record pointer lookup, buffer clear range, nine direct bytes, four mask bytes, up to 32 optional words, and the listed field consumers.

**Unknown:** exact commercial table bytes, every field's meaning, all flag bit semantics, whether optional-word omissions have defined defaults in every consumer, and original-runtime parity.

**Inference only:** the class mask and member mask are structurally part of equipment eligibility because the consumers use them together. This does not assign names to class or character bits.

## Next bounded work

1. Trace remaining consumers of record offsets and consolidate uses without assigning guessed field names.
2. Recover exact item record values only from an available lawful ROM/fixture and record its hash and extraction procedure.
3. Add decoder fixtures for masks with all bits clear, a single set bit in each mask byte, and sparse/mixed slots; verify native 16-bit word order and buffer offsets.
