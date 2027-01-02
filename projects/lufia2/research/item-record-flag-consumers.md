# Item record flag consumers

## Scope and evidence

This report follows direct reads of the first item-record flag byte in the pinned decompilation. The byte is copied to `WRAM_RECORD_BUFFER + $0D` (`$0B84`) by the item-record loader. Findings below state the raw masks and caller branch effects; they do not assign game-facing names to bits without enough evidence. No ROM-backed table values or game runtime were available.

## Confirmed direct gates

| Record bit | Source path | Observed branch effect | Limit |
| --- | --- | --- | --- |
| `$20` | `$82:FC1F` selected inventory discard; `$82:DEA4` shop sell path | A set bit prevents the selected packed inventory item from being discarded or sold. On the allowed discard path, the caller updates the per-item packed counter and clears the full 16-bit inventory slot. | The code establishes this two-path restriction, not the item's authored reason for it. |
| `$40` / `$01` | `$82:AB9A` item-use selection and `$82:B1FE` pending-item use | The selected bit depends on the item-use context byte: context 2 tests `$01`; other contexts test `$40`. A set bit passes the item-use gate; a clear bit follows the rejection/fallback path. | The context labels and user-facing difference between the two gates are not established here. |
| `$02` | `$82:DA13` shop preparation; `$82:E02C` purchase-quantity selection; `$82:E522` member-equipment preview | A set bit enables the respective shop code branch. `$82:DA13` computes the item's equipment kind/member mask and counts party equipment slots equal to the selected item ID. `$82:E522` prepares the item kind/member mask before per-member equipment preview work. `$82:E02C` takes an additional quantity-one shop branch. | The traced paths strongly associate the bit with equipment-oriented shop handling, but they do not prove a complete authored item taxonomy or every effect of the bit. |
| `$08` | `$82:F893` equipment-slot test | The routine loads an equipped item's record and returns carry set when this bit is present. | The helper's caller interprets carry in context; this report does not name every resulting UI behavior. |

The offsets are caller-contextual: `$0B84` is the first decoded item-record byte, while the same WRAM offset `WRAM_RECORD_BUFFER + $0D` is also used as spell MP cost in spell routines. An address match alone does not mean those spell reads are item flags. In particular, `menu_application.c` and `menu_special_effects.c` use the shared buffer offset for spell records.

## Adjacent item-record byte `$0E`

The Capsule-feed routine `$82:C683` also reads a 16-bit word from `WRAM_RECORD_BUFFER + $0D` and tests `$8000`, thereby testing bit `$80` in adjacent byte `+$0E`. This read occurs only after `$82:C647` classifies the item on its carry-set route: a set bit skips the increment of the saved packed-item counter, while a clear bit adds one; both routes continue into food-tier selection. A targeted search of the pinned decomp source found no other explicit consumer of `WRAM_RECORD_BUFFER + $0E`. The source establishes this one branch effect, not a global flag name or item category. See the [Capsule feeding report](capsule-monster-data-growth-and-feeding.md) for the classifier and call order.

## Source path details

- The discard routine `$82:FC1F` checks `$0B84 & $20` before calling `$82:FAF4` and `$82:FC97`, then clears the selected packed inventory word with 16-bit `STZ`. The shop sell routine `$82:DEA4` loads the selected item's record and routes out before the transaction when `$0B84 & $20` is nonzero. The 19-check harness at [`tools/item_inventory_discard_test.c`](../tools/item_inventory_discard_test.c) executes allowed and protected discard cases. The separate 8-check [`shop sell lock harness`](../tools/item_shop_sell_lock_test.c) executes the protected and empty-slot sell refusal paths; no allowed sale is simulated.
- The inventory menu-use path `$82:AB9A` and pending-item path `$82:B1FE` select between masks `$01` and `$40` from `$7E:153E` (`WRAM_BATTLE_PARTY_IDS + 1`). In the selected-item path, a clear tested bit calls `RejectUse`; in the pending-item path, the set-bit branch enters `FinishPendingItemUse`. The same byte is also named as list filter, menu row-attribute kind, and shop item-row mode by other source files. Those are phase-specific aliases; no uninterrupted producer-to-item-use lifetime is proven, so the byte should not be given one global semantic name.
- Shop paths `$82:DA13`, `$82:E02C`, and `$82:E522` each read the item record flag byte and test `$02`. In `$82:DA13`, the set branch calls `$82:F6F2` and `$82:F703`, then walks the active menu party and compares the selected item ID with each member's selected equipment slot; the match count is combined with the shop's inventory quantity state. In `$82:E522`, the set branch calls the same item-kind/member-mask helpers before iterating party members for the equipment preview. `$82:E02C` applies a separate branch when the bit is set and the selected quantity is one. The downstream actions differ, so keep the shared bit label behavioral rather than treating it as a full schema definition.
- `$82:F893` reads an equipment slot ID, loads its item record, tests `$08`, and returns carry according to the test. This is a raw predicate helper, not a global label for every consumer of `$08`.

## Shared use-context byte

The use-context operand resolves to `$7E:153E` because `WRAM_BATTLE_PARTY_IDS` is `$153D`. Source aliases at the same address include `LIST_FILTER` in `menu_list_motion.c`, `MENU_ROW_ATTRIBUTE_KIND` in `menu_screen.c`, and `SHOP_ITEM_ROW_MODE` in the two shop row/presentation files. The list helper writes filter values 0/1/2 according to list type; the row-attribute helper writes 0/1/2 for selected list modes; shop item-row drawing writes 1. These are confirmed writers in their own paths. They do not prove which value reaches either item-use gate on every route, because the shared byte's full lifetime and intervening writers are not closed.

## What remains unknown

- The complete meaning and authored values of the flag bits require the exact ROM-backed item records and broader caller/data joins. The `$7E:153E` scratch byte's exact producer/lifetime on each item-use route also remains open.
- Other bit positions may have consumers outside the reviewed direct paths; this report does not claim an exhaustive global read/write analysis of every platform or fallback path.
- No item record from the uploaded commercial ROM was mounted or executed here, so all evidence is from the pinned decomp source and synthetic harness only.
