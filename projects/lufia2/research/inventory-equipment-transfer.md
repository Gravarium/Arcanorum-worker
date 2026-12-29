# Inventory and equipment transfer state

## Evidence scope

This report follows `Cellenseres/Lufia2Decomp` at `91041650eadc44c80801a24eca026ecf43689590`, pinned under the main reconstruction checkout listed in `SOURCE_CHECKOUT.md`. It describes C reconstruction paths and their explicit state writes, not ROM-backed item values or a complete menu interaction trace.

## Storage facts

- A character record contains six equipment words beginning at offset `$66`; slot selection computes `$66 + 2 * slot_index`.
- Equipped slot values are read with mask `$01FF` when used as item IDs.
- The inventory is addressed as 96 packed two-byte entries (192 bytes). Item identity occupies the low nine bits (`$01FF`); equipment-transfer paths use bit `$0200` as an inventory-side marker.
- Packed item quantities are stored separately as two 4-bit counts per byte. The count helper clamps a requested adjustment to 15 and chooses the low or high nibble from the item-entry index. The semantic name for the underlying WRAM symbol remains unresolved in the source.
- Equipment compatibility reads a byte at `WRAM_RECORD_BUFFER + $14`. `Lufia2ItemFindEquipmentKind` shifts that byte right until it finds a set bit and returns the zero-based position of the first set bit. The code therefore selects the least-significant set bit if there are multiple bits. It has no zero-mask exit in this function; the source path assumes a usable nonzero mask or hands control off through surrounding code.

These offsets and bit operations are source facts. The item-ID names, concrete compatibility masks, slot labels, and valid range of mask bits are not established without the table payloads.

## Equip and unequip paths

`Lufia2InventoryEquipItem` reads the selected packed inventory entry, takes its low nine bits as the incoming item ID, and targets the equipment slot selected in direct-page state. If the slot already contains an item, the path invokes possession/count and inventory-capacity helpers before continuing; helper carry results can return early. After its occupied-slot branch succeeds, it writes the incoming item ID to the equipment word and invokes the item-count adjustment helper for the selected inventory entry.

`Lufia2InventoryUnequipItem` can select an item from the current equipment slot or use the item ID in the item-record work state depending on its carry input. It checks for zero, consults item possession/count and free-slot helpers, updates the packed inventory entry, and clears the equipment word on its successful path. The exact branch meaning of every helper return and the caller's carry convention should be verified against all call sites before assigning UI-level semantics.

`Lufia2InventorySwapEquipmentSlot` makes the exchange explicit: it masks the selected inventory entry to the low nine-bit item ID, marks the inventory word with `$0200`, writes the old equipment-slot word into that inventory word, and writes the selected item ID into the equipment slot. The source routine itself does not validate item-kind compatibility; that check is in the separate equipment-kind path or its callers.

The party equipment rebuild then reads each nonzero equipment item, loads its masked item record through `$81:F1C5`, accumulates seven item modifiers, and recomputes derived stats. The connection to this pipeline is documented in `party-base-and-derived-stat-arithmetic.md`.

## Confirmed facts vs open behavior

**Verified in pinned source:** six equipment words at record offset `$66); 96 packed inventory entries; nine-bit item-ID mask; bit `$0200` use in equipment transfer; two four-bit packed counts per byte with a 15 adjustment cap; compatibility-mask least-set-bit scan; explicit slot swap writes; selected equip/unequip helper paths and early exits.

**Unknown or incomplete:** concrete item table records and masks; semantic names for all WRAM buffers; exact compatibility bit-to-slot mapping; all callers and carry preconditions; edge cases when an occupied item has no free inventory slot or a matching stack; all menu text/animation responses; runtime results against the original ROM.

## Source pointers

- `src/item/inventory_equipment_transfer.c`: equip, unequip, replace, swap and flagged-equipment paths (`$82:F8AF-$82:F9C8`).
- `src/item/item_equipment_kind.c`: compatibility-mask scan (`$82:F6F2-$82:F702`).
- `src/item/packed_item_counts.c`: packed count selection/increment/decrement and nibble cap.
- `src/item/inventory.c`: item possession and 96-entry inventory scans.
- `src/party/party_equipment.c`: six-slot read and seven-modifier rebuild.
