# Item use and consumption flow

## Scope and evidence

This report follows field-menu item selection through eligibility, target validation, application, and inventory consumption in the pinned source basis recorded in [SOURCE_BASIS.md](../SOURCE_BASIS.md). Primary files:

- `lib/lufia2-decomp/src/menu/menu_list_actions.c`
- `lib/lufia2-decomp/src/item/menu_application.c`
- `lib/lufia2-decomp/src/item/inventory_menu_consume.c`
- `lib/lufia2-decomp/src/item/inventory_consume.c`
- `lib/lufia2-decomp/src/item/item_commands.c`

This is source evidence. No ROM-backed execution was available.

## Confirmed menu sequence

For a selected item, `Lufia2MenuUseSelectedItem` at `$82:ABB1`:

1. Loads the selected item record through `$82:FBEE` and rejects an empty selection.
2. Selects the use-context flag from item-record byte `WRAM_RECORD_BUFFER + $0D`: bit `$01` for context value 2, otherwise bit `$40`. A clear requested bit rejects the use.
3. Reads the effect field at `WRAM_RECORD_BUFFER + $0F`. If it is zero, the routine calls the direct-use helper at `$82:AE6F`; helper carry set rejects, otherwise the UI finishes the use path.
4. For a nonzero effect field, it prepares the menu list and repeatedly selects a target. Each selected target is checked through `$81:EFDF` (`Lufia2CheckMenuItemTargets`). A failed target check routes through the menu's retry/cancel handling. A valid target leads to `$81:EF93` (`Lufia2ApplyMenuItem`) followed immediately by `$81:F034` (`Lufia2InventoryConsumeMenuItem`).
5. After application and consumption, the menu updates/clears target state, redraws, and reloads the item before offering another target. The outer loop can therefore apply a multi-target item to more than one selected target while re-reading the remaining inventory quantity.

This establishes the source ordering: application occurs before the one-unit inventory consume call for each accepted target.

## Application and target checking

- Both target checking and application copy the selected item ID into working state, initialize the action target mask from `WRAM_MENU_EFFECT_TARGET_MASK`, and load the item record.
- Both load a 16-bit item record value at `WRAM_RECORD_BUFFER + $16` into Y and set the script data bank to `$96`. They initialize `WRAM_MENU_EFFECT_KIND` to zero before entering the shared script/action chain.
- Application calls `$81:FAC9`, `$85:CD8C`, `$85:CE21`, and `$85:CD10` in that order.
- Target checking calls `$81:FAC9`, `$85:CD8C`, and `$85:D711`; it converts the final carry into a byte result and returns carry set when that result is zero.
- The script argument, action target, item record pointer, and returned effect state are shared through WRAM. This report does not assign names to all script commands or treat the child address sequence as a complete item VM specification.

## Relative script addressing

- The common runner at `$81:FAC9` treats `WRAM_BATTLE_MESSAGE_NAME_POINTER` as a 16-bit base pointer and `WRAM_BATTLE_MESSAGE_NAME_BANK` as its separate bank byte. If Y is zero, it returns without dispatching a script. Otherwise it adds Y to the base pointer with 16-bit ADC, keeps the bank byte, stores the resulting far pointer in direct-page script state, and calls the script engine entry `$85:B452`.
- Field-menu item application loads the base from `WRAM_ITEM_RECORD_POINTER`, sets the bank to `$96`, and loads Y from the item record field at `WRAM_RECORD_BUFFER + $16`. Thus this field supplies a relative script offset for the menu-item path.
- Field-menu spell application uses the spell record pointer and bank `$95`; its relative offset is loaded from `WRAM_RECORD_BUFFER + $12`.
- Battle item-script setup uses the item's record pointer and bank `$96`, with the relative script offset from `WRAM_RECORD_BUFFER + $1C`. A zero value selects fallback script `$85:EF24` instead. Equipment battle scripts use the same record field `+$1C` and run each equipped item's script through the same relative runner.
- These paths establish script pointer construction and zero-offset behavior. They do not reconstruct the opcode set or infer effect meanings from the records. The shared VM routing and current native/LLE boundary are summarized in [the battle script report](battle-script-vm-and-item-script-routing.md).

## Consumption mechanics

- `Lufia2InventoryConsumeMenuItem` masks the item ID to nine bits, ORs in `$0200`, and calls `$81:F15B` (`Lufia2InventoryConsumeRequestedItem`). The marker encodes a request for one item using the inventory's quantity field.
- The consume routine finds the first matching nonempty inventory entry by scanning the 96 packed 16-bit inventory slots from the end toward the beginning. It extracts the requested quantity from the upper seven bits.
- The slot-removal routine subtracts that quantity. If a remainder remains, it writes the updated quantity with the same item ID; otherwise it clears the entry.
- Since the menu consumer sets the one-unit marker, this path consumes one matching item per accepted target iteration. The exact behavior for duplicate stacks follows the reverse scan: the last matching entry encountered by that scan is selected.

## Synthetic packed-inventory checks

`tools/item_inventory_consume_test.c` uses a synthetic 24-bit bus and invokes the menu consumer through synthetic child dispatch to `$81:F15B` and `$81:F114`. Twenty checks cover reverse selection among duplicate stacks, one-unit partial decrement and exact depletion, preservation of other matching stacks, no-match inventory preservation, explicit bulk partial subtraction, bulk exact-clear, bulk over-removal, and caller stack restoration. The direct `$81:F114` helper clears the selected slot when the requested quantity is greater than the available quantity and leaves the original available quantity in A's low byte; the test keeps the M=8 high accumulator byte out of that claim. It was compiled with C11 warnings-as-errors against the pinned decomp static libraries and passed locally. Packed values use fixture item IDs/quantities; this is not original inventory data, not a full menu/target/application run, and not ROM/runtime parity evidence.

## Limits and open questions

- Zero-effect direct-use behavior routes to `$82:AE6F`; the complete helper semantics and whether all such effects consume an item are not described here.
- The item record's `+$0D` flag meanings are context-dependent; this report records the specific gates without assigning broad names.
- The script/data field at `+$16`, all target script commands, action effects, and retry/cancel message meaning need full opcode/caller coverage.
- This path is source-mapped only. A deterministic fixture should verify target failure, success, repeated targets, multiple stacks, and depletion-to-empty against the exact ROM when available.


## Synthetic target-check execution

`tools/item_menu_target_check_test.c` calls the actual `Lufia2CheckMenuItemTargets` routine with controlled child returns. Two cases run all five children in source order (`$85:CCCE`, `$81:F1C5`, `$81:FAC9`, `$85:CD8C`, `$85:D711`) and drive the final child carry clear/set. They check target mask staging at `$7E:0A5D` and `$7F:F450`, item ID and item-record pointer preservation, `$96` item-script bank, the `+$16` script offset in Y, final result byte at DP `$54`, returned carry semantics, and X/Y/stack/PB/DB restoration.

Child internals and item record contents are synthetic. This executes the parent validation sequence but does not establish accepted targets for any retail item or prove the effect script's gameplay result.
