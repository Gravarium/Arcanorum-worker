# Equipment and inventory transfer paths

## Scope and evidence

This report follows equipment slot mutations and inventory transfers in the pinned source basis from [SOURCE_BASIS.md](../SOURCE_BASIS.md). Primary evidence:

- `lib/lufia2-decomp/src/item/inventory_equipment_transfer.c`
- `lib/lufia2-decomp/src/menu/menu_party_actions.c`
- `lib/lufia2-decomp/src/party/party_equipment.c`

No ROM-backed execution was available in this workspace.

## Confirmed source facts

- Equipment storage is addressed through a selected party record pointer plus a slot address in Y. The transfer module has six equipment slots and masks item IDs to nine bits (`$01FF`). Inventory has 96 packed 16-bit entries (192 bytes). In the inventory helpers, bits 0–8 hold the item identifier and bits 9–15 hold the quantity; quantity reads shift the upper byte right once, and the helper caps stack quantity at 99.
- `$82:F8DC` removes one item from an equipment slot and returns it to inventory. With carry set on entry, the item ID comes from `WRAM_ITEM_RECORD_ID`; otherwise it selects an equipment slot and reads its ID. It searches for an existing inventory stack first, otherwise asks for an empty inventory slot, then updates the packed inventory item entry by adding the one-item quantity marker `$0200` and ORing the 9-bit ID. Finally it clears the equipment slot. Capacity/search failure returns carry set before the slot is cleared.
- The direct `$81:F0A2` add helper now has a synthetic boundary harness with 12 checks. It confirms an empty slot receives the pending 16-bit packed word verbatim (including a 9-bit ID and a seven-bit quantity), while a full 96-entry inventory returns at `$81:F0CC` and preserves the pending word. For a matching stack, the helper adds the staged remainder to the existing seven-bit count, caps the stored stack at 99, and rewrites the pending item to the excess quantity; the WRAM remainder scratch is doubled during that repacking. Cases 98+3 and 95+4 confirm the exact byte/word results, including the staged high item-ID bit left in `$0A06` after an exact fit. Its caller `$81:F085` copies the packed item request from `$0A06` into `$09F2`, extracts the high-byte quantity into `$09F4`, calls the item-record loader `$81:F1C5`, and then calls `$81:F0A2`; the battle-results routine `$81:D9E1` invokes `$81:F085` when `WRAM_BATTLE_ITEM_REWARD` (`$160B`) is nonzero. Thus the synthetic boundary inputs follow the caller's documented staging convention, although authored reward values and original-ROM runtime behavior remain unverified. Run with `python3 projects/lufia2/tools/run_synthetic_c_harnesses.py`.
- `$82:F925` equips the item selected by inventory index X. It stores that inventory index, reads the low nine-bit item ID, and examines the target slot. If occupied, it routes through replacement/swap helpers: `$82:FAF4`, `$82:FAA0`, `$82:FB94`, or `$82:F9B6`, depending on existing stack and free-slot conditions. It then writes the selected item ID to the equipment slot and calls `$82:FAD0` with A=1 and the saved inventory index to decrement/remove the selected inventory entry. Failure paths return carry set before final slot assignment.
- `$82:F97D` replaces a selected equipment slot with the item held in `WRAM_MENU_SELECTED_SPELL` (the address name is inherited from shared WRAM and does not prove that the value is a spell). If a previous item exists, it attempts to place that item into the inventory using the same stack/empty-slot machinery before writing the selected replacement into the slot.
- `$82:F9B6` swaps an inventory item and equipment item: the inventory item ID is masked to nine bits, the equipped ID is written back to the inventory entry with the `$0200` quantity marker, and the selected inventory item is written into the equipment slot.
- The unequip-selected menu path calls the slot-transfer helper, then recalculates the member via `$81:F4D5`. Unequip-all iterates six slots, calls the transfer helper for each, and recalculates after the loop. The ordinary equipment-choice apply path validates the selection, calls either the equip or replacement helper, and refreshes the member stats on success.
- The discard-selected-slot menu path checks a discard-lock flag from the item record, clears the equipment slot, then calls `$82:FC97` and recalculates the member. The helper at `$82:FC97` increments the selected item ID's 4-bit counter in the saved `$7F:F080` region. This is separate from the 96-entry inventory stack list. The counter is also read as mode-3 shop stock and used to build the shop-owned-item list; the reason equipment removal replenishes that stock remains unknown.
- The unequip-all helper `$82:FD15` iterates all six slot offsets, reads each word, clears it, and calls `$82:FC97` with the read value in X without a zero-ID branch. `$82:F721` treats item ID zero as the empty-slot case. Since `$82:FC97` also accepts zero, clearing an already-empty slot modifies the low nibble reserved to ID zero; the shop reader `$82:FC7D` hard-returns zero for ID zero, so `$82:E433` never exposes that nibble in the generated shop list. This documents the literal source behavior and does not determine whether the mutation is intentional.
- The “equip strongest” menu path scores available inventory candidates per slot, applies selected candidates through `$82:F925`, then recalculates member stats. The scoring handlers are separate and their complete criteria are not reconstructed here.

## Menu mutation callers and recalculation timing

The following caller edges are explicit in `menu/menu_party_actions.c`, `menu/menu_shop_control.c`, `party/party_equipment.c`, and `party/party_refresh.c` in the pinned source basis:

- The ordinary equipment picker applies a valid inventory row with `$82:F925` (`Lufia2InventoryEquipItem`) or, for the replacement branch, `$82:F8DC` (`Lufia2InventoryUnequipItem`) after checking selected-item and slot state. On success it calls `$82:F846` to rebuild that member's seven equipment modifiers, then `$81:F4D5` to derive member stats. The shown caller reaches refresh only after transfer success; transfer failure returns to the picker without this refresh.
- The selected-slot unequip command `$82:BB91` calls `$82:F8DC`, then `$82:F846` and `$81:F4D5`. Its carry path exits before those refresh calls. The six-slot unequip command `$82:BBE8` calls `$82:F8DC` once per slot, then rebuilds and derives stats once after the loop. The C reconstruction does not branch on carry between each loop call; helper failure behavior and caller continuation are preserved as source behavior.
- The discard-selected-slot path `$82:BC46` checks a discard lock, clears the selected equipment word, calls `$82:FC97`, then calls `$82:F846` and `$81:F4D5`. The check blocks mutation before clearing when the item's record flag is set.
- Automatic strongest-item selection applies each chosen item using `$82:F925`, then performs one `$82:F846` plus `$81:F4D5` after its slot loop, instead of recalculating after each applied candidate.
- The alternate selection apply path `$82:EDDF` calls `$82:F8C6`, then `$82:F846` and `$81:F4D5` for the selected party record. The current source establishes the refresh ordering; it does not assign a semantic name to `$82:F8C6` in this caller.
- Default-record initialization `$81:ED28` and party-default reset `$81:ED85` each call `$82:994E` after unpacking the seven party records. Save-state restore `$85:C703` also calls the all-record service after record restoration. These edges establish equipment-stat reconstruction at new/default party setup and load/reset boundaries.
- The shop close path `$82:DB77` calls `$82:994E` (`Lufia2PartyRebuildAllEquipmentStats`). This service loops over seven party records, rebuilding equipment modifiers and deriving stats for each. The same service is called by `$82:E138` in the equipment-shop transaction path.
- The active refresh service `$82:E893` selects each current party member through `WRAM_MENU_PARTY_CHARACTER_OFFSET`; for each active member it calls `$82:F846` and `$81:F4D5`. This is a separate iteration domain from the seven-record all-party service.

A scoped source search found the explicit `$82:F846` and `$82:994E` call targets listed across `party/party_equipment.c`, `party/party_refresh.c`, menu callers, `system/default_records.c`, and `system/save_state_restore.c`. This inventories literal source call edges; it cannot exclude computed or table-driven indirect calls.

These edges establish refresh timing after the mapped user-facing mutations and whole-party refreshes at the named shop/restore boundaries. They do not prove that no other code mutates equipment through indirect or computed writes. There are no runtime traces here to confirm visible menu behavior.

## Equipment record cross-system references

A source-wide search for the record slot base `$66` found these additional consumers and mutation paths outside the transfer module:

- The Ancient Cave entry routine `$84:878A` calls `CarryEquippedBlueItems` before saving its selected state ranges. That helper loops over four active party IDs and six two-byte equipment entries per resolved party record. For each item ID found in the Cave's blue-item table at `$94:EEA0`, it appends the packed item to the Cave carry list and stores `$0200 | (item_id & $01FF)` back into that record position. This is an entry-time special-item transformation and should not be conflated with ordinary equip or unequip transactions. Its full lifecycle is documented in [Ancient Cave generation and state](ancient-cave-generator-and-state.md).
- Party save packing and unpacking copy party-record bytes from offset `$66` up to (but not including) `$86` in two-byte steps. This serialized span includes the six equipment words at `$66..$71` as well as intervening record words; the source loop does not label every word in the whole span as equipment.
- Battle party attack setup reads the first equipment word at party-record offset `$66`, masks its low nine-bit item ID, and uses the loaded item record to decide whether targeting is needed. It also copies the word into the battle action parameter. This is a read/use path; it does not mutate the equipment slot.
- The other direct in-place clearing writers found with the slot-base scan are `$82:BC46` for discard-selected-slot and `$82:FD15` for clearing all six slots; both are already described above. Their item return path increments the separate packed four-bit counter rather than the ordinary inventory stack.

The synthetic [clear-equipment harness](../tools/party_clear_equipment_test.c) executes `$82:FD15` and the real packed-count helper against all seven party-record pointers and all six equipment slots per record. Its 305 assertions check every record's slot clears and the complete 256-byte packed-counter span; fixtures include duplicate IDs, the `$0200` quantity marker, and empty slots that increment ID zero. This verifies the source's seven-record pointer indexing and all-slot write pattern on synthetic records; it does not assign a player-facing meaning to the ID-zero nibble or prove which inactive records are reachable in play.

This is a constant/implementation-name census over the pinned C source, not a proof against computed pointers, LLE writes, assembly-side aliases, or data-driven indirect callers.

## Item class and member eligibility

- The item loader helper at `$81:F1AB` reads item-record word 7 and places it at `WRAM_RECORD_BUFFER + $14`. Its two bytes are used by equipment selection: the low byte at `+$14` is read by `$82:F6F2`; the high byte at `+$15` is the item/member compatibility mask.
- `$82:F6F2` shifts the low-byte mask right until the first set bit reaches carry and returns the zero-based bit index. This is the item-class selector supplied to equipment group list preparation. The code requires a nonzero mask to terminate; if the byte is zero, LSR never sets carry and this loop has no exit.
- `$82:BE04` indexes the equipment group pointer table at `$8E:E538` with the selected class. It obtains a member mask through `$82:9302`, reads each candidate's word 7, and marks the row available only when the item mask at `WRAM_RECORD_BUFFER + $15` AND the selected member mask is nonzero. Otherwise it marks the row unavailable.
- The row availability byte is `$20` for available and `$24` for unavailable. The strongest-item scan also requires `$20`, so incompatible candidate rows are excluded before score comparison.
- A related shop path computes a per-member preview flag by ANDing the item mask at `WRAM_RECORD_BUFFER + $15` with the member result from `$82:9302`. This is consistent with the equipment-list compatibility check, though the UI interpretation of the resulting flag is not expanded here.

The source proves the mask operations and gating. It does not identify every character bit or equipment class from real item record bytes, because those tables were not available for a fresh extraction.

## Automatic strongest-item selection

The `$82:BA65` menu path maintains a best-row value per slot offset and then applies each selected candidate through `$82:F925`.

Confirmed source sequence:

1. Slot offsets are iterated in steps of two from 0 while offset < 8, so this path evaluates four slot offsets (0, 2, 4, 6). It first runs the slot-availability helper `$82:F893`; if carry is clear, it constructs/scans that slot's candidate list.
2. Candidate rows terminate at item ID `$FFFF`. Only rows whose attribute byte equals `$20` are evaluated. The candidate's packed inventory item is loaded into the item record buffer.
3. The routine calls `$82:BB6E` to derive two comparison words from record-buffer words at offsets `+$1E`, `+$20`, `+$22`, and `+$24`: score word 0 gets `+$22` added to `+$1E`; score word 1 gets `+$24 >> 2` and `+$22 >> 2` added to `+$20`.
4. The current equipped item's two comparison words are loaded as the initial best. A slot-indexed pointer table at `$82:BB66` selects one of two handler addresses, `$82:BB3B` or `$82:BB4B`. The reconstructed handler branches select comparison-array offsets `+$00` or `+$02`, respectively; the actual slot-to-handler table bytes are not present for independent confirmation.
5. At the selected 16-bit word offset, the candidate score is compared against the current best. If current best is greater than or equal to candidate, the candidate is rejected; therefore equal scores keep the earlier row. A strictly larger candidate replaces the stored best score and candidate row. This arithmetic and tie rule are source-reconstructed; no authored item values or gameplay result are confirmed.
6. After candidate scanning, each nonempty best row is applied through `$82:F925`; the member's stats are recalculated once after the slot loop.

The score-preparation child `$82:BB6E` is now covered by `party_equipment_modifier_test.c`: 65,536 synthetic input tuples check score word 0 as 16-bit `word[$1E] + word[$22]` and score word 1 as 16-bit `word[$20] + floor(word[$24]/4) + floor(word[$22]/4)`, with the exact order and wrapping. This confirms the two score calculations but still does not label them as user-facing stats or validate the table at `$82:BB66`.

The source thus proves weighted comparisons and stable first-candidate tie handling for the implemented comparison step. It does not prove which human-readable stats the score words represent, all eligibility rules hidden in the slot/list helpers, or the exact values stored in the pointer table without ROM-backed bytes.

## State transition sketch

```text
equip selected inventory item
  -> resolve inventory index and 9-bit item id
  -> if slot occupied: return old item to stack/free inventory or fail
  -> write selected id to equipment slot
  -> decrement/remove selected inventory item
  -> recalculate member stats

unequip selected slot
  -> resolve item id
  -> find existing stack or free inventory slot, else fail
  -> increase packed count by one-item marker
  -> clear equipment slot
  -> recalculate member stats
```

The exact order matters: capacity checks and the old-item inventory transfer occur before the equipment slot is overwritten. The source path returns failure before final slot assignment when required inventory capacity cannot be obtained.

## Inferences and limits

- The existing-stack check at `$82:FB1F` first checks the ROM-backed possession-bit map. If that bit is already set, it returns count 1. Otherwise it scans the 96 16-bit inventory entries for the 9-bit item ID and returns the upper seven-bit quantity; no match returns A=0 with carry set. This describes the helper's observable branches; special-item meaning and every caller convention need broader mapping.
- The stack-limit helper at `$82:FAF4` reads the selected entry's upper seven quantity bits and reports carry when the value equals 99.
- The empty-slot helper at `$82:FB94` scans 96 16-bit entries in order and returns the first all-zero word; if none is zero it returns carry set.
- The decrement helper at `$82:FAD0` subtracts the requested quantity from the entry at X. A nonzero remainder is repacked with the preserved 9-bit item ID; a zero remainder clears the 16-bit entry.
- The packed `$0200` marker is one quantity unit in the upper seven bits (1 << 9). The shared inventory quantity increment helper shifts the requested count left by nine, adds it to the packed quantity field, and clamps to 99.
- There is a second, distinct per-item counter region at `WRAM $7F:F080`. The packed-count helper uses two 4-bit counts per byte for item IDs 0–511 and caps each count at 15. Save code copies this region as the packed-item-count buffer. The helper called after clearing an equipment slot increments this saved count using the item ID; it does not increment a normal 0–99 inventory stack. A later source join shows the nibble is used as stock quantity for the shop's mode-3 purchase route and to create the nonzero-count shop list; the intent of all non-sale writers remains open. See [packed count and shop flow](item-packed-count-shop-flow.md).
- The packed-counter producer census now distinguishes the ordinary inventory discard, shop sale, selected-slot discard, clear-all equipment, and Capsule-feed increment contexts, including input amount and immediate mutation ordering. Only the sale path is directly joined to mode-3 stock decrement; the other producers' visible purpose remains unresolved. See [packed count and shop flow](item-packed-count-shop-flow.md).
- The equipment slot keeps the masked 9-bit item ID in the ordinary equip path; other record flags and how special item IDs are encoded need broader item/inventory coverage.
- User-facing semantics for “strongest” remain unknown: the source comparison uses one of two 16-bit score words, but this pass does not identify those words as attack, defense, or another user-facing stat. Exact `$82:BB66` table contents and original-ROM/runtime confirmation are absent.
- Shared WRAM names can be context-specific aliases. The value in `WRAM_MENU_SELECTED_SPELL` is used as the new equipment slot value in the shown routine; its C identifier alone is not evidence that the value is a spell.

## Open work

1. Confirm the ROM-backed possession-bit interpretation and each caller's carry convention, especially the interaction with saved per-item 4-bit counters; establish the counters' gameplay role from exact data/runtime evidence.
2. Verify the `$82:BB66` slot-to-handler mapping and identify the user-facing meaning of the two comparison words from exact data/runtime evidence. The source-level comparison arithmetic and tie behavior, plus direct equip/unequip mutation callers, are mapped above.
3. Map remaining caller/selection cases. The `$82:F925` and `$82:F97D` fixtures cover empty targets, equipped-item stack merge, free-slot return, direct swap, shop replacement with and without capacity, and capacity-failure preservation. `$82:F8DC` covers empty inventory insertion, existing-stack merge, the 99-unit stack limit, and all 96 entries occupied. These fixtures establish only the pinned routines' branch/mutation behavior, not authored item semantics or retail data. Computed/indirect mutation callers and exact ROM-backed cases remain open.
4. Confirm all transitions against the exact ROM and record its hash when it is present in the workspace.
