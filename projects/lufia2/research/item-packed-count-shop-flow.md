# Packed item count and shop stock flow

## Scope and evidence

This report follows the packed per-item nibble counter at `$7F:F080` through its read helper, shop-list construction, purchase limit, and transaction update. Evidence is the pinned decompilation plus the checked-in USA listing at the mapped routines. The commercial ROM was not mounted; no gameplay/runtime comparison was performed.

## Counter read and shop-list producer

- `$82:FC7D` (`Lufia2MenuCountOwnedItem`) masks X to the 9-bit item domain. Item ID zero returns A=0. Other IDs select byte `item_id >> 1` from `$7F:F080`; even IDs read the low nibble and odd IDs the high nibble, returning a count from 0 to 15.
- `$82:E433` (`Lufia2MenuBuildOwnedItemList`) scans IDs 0 through `$1FF`, calls the count helper for each, and emits every nonzero entry to `$7E:97E0` as `(count << 9) | item_id`. It writes a zero word terminator and stores the number of emitted entries at `$7E:93D0`.
- The shop-list selector at `$82:E3CC` uses `$7E:97E0` for list-kind 0 and sets `WRAM_MENU_PRICE_ADJUST_MODE` to 3. It builds a parallel list at `$7E:93E0`, checks each candidate against the ordinary inventory helper `$82:FB1F`, and sets its quantity/availability field from the matching inventory stack or zero when absent. The exact visible label for this list kind is not established by the source names alone.

## Mode-3 purchase stock

- `$82:D7BE` prepares a purchase. When `WRAM_MENU_PRICE_ADJUST_MODE == 3`, it calls `$82:FC7D` using the selected item ID and stores the returned nibble in `WRAM_MENU_SHOP_STOCK_LIMIT` (`$7E:154B`). If stock is zero, the purchase quantity path takes its empty-stock branch. Otherwise, when the stock count is lower than the general quantity limit, that count becomes the limit.
- `$82:DE75` (`Lufia2MenuShopFinishTransaction`) decrements `$7F:F080` by the selected transaction quantity only when price-adjust mode is 3. The successful buy-item path `$82:E02C` calls this finisher after purchase. The helper has no lower-bound guard, although the stock/quantity path normally gates a purchase against the read count.
- The successful inventory sell route `$82:DEA4` increments the selected item's nibble by the sale quantity through `$82:FC97`, removes that quantity from the player's packed inventory, and calls `$82:E433` to rebuild the nonzero-count item list.

`tools/shop_sale_flow_test.c` now composes that successful sale route with actual record-byte permission and load, `$82:D970` sale preparation, `$82:DA13` equipped-count scan, `$82:9918` price adjustment, and the actual `$82:E433` list builder. A synthetic item 5 record has allowed byte 0 and direct price bytes 1001. The source path rounds this to 501; after a controlled two-unit confirmation, it increments the item's nibble by 2, clears its two-unit inventory slot, credits 501 gold (200→701), and rebuilds `$7E:97E0` as `$0405, $0000`, with count 1 at `$7E:93D0`. This is a source composition over synthetic item data and controlled UI inputs, not original-ROM stock validation.

The same fixture now continues through an actual mode-3 purchase: after the sale creates stock count 2 and list entry `$0405`, actual `$82:E02C`/`$82:E140` receive one item into the newly empty inventory, actual payment debits the prepared 501 price, and actual `$82:DE75` calls the packed-count decrement. A final list rebuild reports count 1 and entry `$0205`, while gold returns 701→200. This is a composed synthetic round trip; UI decisions, the item record and sentinel table remain fixtures.

The preparation helper `$82:D7BE` is now covered separately by `tools/shop_purchase_preparation_stock_test.c`. It selects the item from the synthetic `$7E:97E0` list through actual `$82:E709`, calls the actual `$82:FC7D` packed-count reader in mode 3, writes `$7E:154B` stock limit, and clamps the general 99-minus-listed-minus-equipped quantity limit to that stock. Four fixtures confirm stock zero chooses quantity zero and message Y=`$10`; stock one gives limit 1; stock seven is clamped to 4 with 95 equipped; and stock seven is clamped to 1 with listed count 2 and equipped count 96. `$82:DA13` count acquisition and presentation children are controlled, so authored inventory/equipment/table values remain unknown.

These paths establish a concrete use: the nibble count is persisted and participates as stock quantity for the shop's mode-3 purchase route, with successful sales increasing the count and successful mode-3 purchases decreasing it. The exact displayed shop category name and the intended relationship of non-sale increment callers to this stock remain open.

## Other writers and initialization boundary

The increment helper does not special-case item ID zero: its selector masks X to nine bits, halves it and updates the low nibble for ID zero. By contrast, `$82:FC7D` returns zero immediately for ID zero without reading that nibble, and `$82:E433` therefore does not emit ID zero in the shop-owned-item list. `$82:FD15`'s six-slot equipment-clear loop calls the increment helper for every slot and has no zero-ID guard; an empty equipment slot (ID zero per `$82:F721`) can thus alter the stored ID-zero nibble, which remains invisible through the shop count reader. This is a source-defined asymmetry, not a confirmed gameplay bug.

The same increment helper is also reached from the inventory discard, equipment-slot removal/clear, and a gated Capsule-feed path. In `$82:C683`, after `$82:FAD0` removes the selected inventory unit and `$82:C647` returns with carry set, the caller tests bit `$8000` in the 16-bit loaded item field. Only when that bit is clear does it load the selected item ID, set amount 1, and call `$82:FC97`; the routine then continues to the tier-selection path. This establishes the exact source gate and ordering, but not the bit's semantic label or why this branch increments a counter after inventory removal. These callers mutate the count used by the shop reader.

## Direct increment callsites

The literal `$82:FC97` callers supply the amount in A and item ID in X as follows:

| Call site | Amount and item input | Source-visible surrounding operation |
| --- | --- | --- |
| `$82:DF02` shop transaction | `A = SHOP_QUANTITY`; X is the selected inventory word masked to the 9-bit item domain | Adds the sale quantity to the nibble count, then `$82:FAD0` removes that same quantity from the normal 0–99 inventory stack; the menu rebuilds the nonzero-count shop list. This is the confirmed shop-stock flow. |
| `$82:FC32` inventory discard | A is the selected packed stack quantity returned by `$82:FAF4`; X is the selected item ID | After the no-discard flag gate, adds the stack quantity to the nibble count, then clears the selected ordinary inventory entry. This mutates the stock counter; visible intent for discard remains uncertain. |
| `$82:BC73` discard one equipment slot | `A = 1`; X is the selected equipment word | Clears the slot, adds one to the nibble counter, then rebuilds and recalculates the member. |
| `$82:FD15` clear all equipment | `A = 1`; X is the equipment word read before the slot is cleared | Repeats for all six slot offsets without checking for item ID zero; this includes empty slots and is covered by the [clear-equipment synthetic fixture](../tools/party_clear_equipment_test.c). |
| `$82:C6D0` Capsule-feed branch | `A = 1`; X is the selected item ID | Reached after ordinary inventory consumption when `$82:C647` returns carry set (item ID is neither `$35` nor the selected Capsule's table-selected reversion item), and only if the 16-bit item-record word at `+$0D` has bit `$8000` clear. A set bit skips this counter increment but continues through food-tier selection. The bit's authored meaning and the purpose of returning the item to this counter are unresolved. |

These are all direct native-C uses of the `$82:FC97` increment helper located by searching both its symbol and call target. The source establishes amounts and immediate mutation order. The Capsule-feed increment is limited to the classifier's carry-set route and further gated by item-record bit `$80` at `+$0E`; setting that bit skips only the counter update. The equipment-clear, discard, and Capsule-feed contributions to later mode-3 shop stock lack authored-data/runtime evidence explaining their intended player-facing semantics.

The `$FF` fill belongs to the main-menu input path inside `$82:A432` (`Lufia2MenuRunMainInput`), specifically its `MenuMainShortcut` helper; it is not the `$82:A4BE` selected-item inline-table dispatcher. The helper requires `$7E:057C` to be nonzero and the first held-button byte at direct-page `$46` to contain bit `$20`. Index `6` writes `$FF` for X=`$0000..$00E8`, exactly 233 bytes at `$7F:F080..$7F:F168` inclusive. The same gated shortcut path also has source-visible item-add, spell-add, gold-credit, and scene-mode actions at indices `0,1,2,4`; see the [shared `$7E:057C` report](shared-wram-057c-control-gate.md). The fill is not a dedicated initialization of all 512 item counters: the save domain is 256 bytes (`$F080..$F17F`), so the last 23 bytes are not touched by this branch. Other consumers use a 347-byte snapshot span beginning at the same address, confirming phase aliasing. These are source facts; actual retail reachability and visible labels remain unverified.

The default-record routine `$81:EC56` gives one useful boundary: `InitializeRecordBuffers` configures the WRAM data port at `$7E:09F0`, then issues `$7E8` zero writes, covering `$7E:09F0..$7E:11D7` (exclusive end `$7E:11D8`). That source-visible loop does not reach `$7F:F080`. This proves only that the default-record buffer clear itself does not initialize the packed counters; it does not rule out an earlier system-wide WRAM clear, a caller-side clear, save restoration, or a phase-specific buffer write.

The broader pinned PC startup path is separately documented in [save/SRAM state separation](game-save-sram-and-state-separation.md): `SnesInit` performs a hard reset that zeroes all `$20000` emulated WRAM bytes. Because `$7F:F080` is within that WRAM, a fresh PC cold start begins with these counters zero before later gameplay writes. The host console-reset route instead restores a captured power-on snapshot and then restores SRAM, so it is a different lifecycle from a fresh `SnesInit`. This is a PC-runtime source fact; it does not establish original-hardware power-on contents or all intervening writes on a new-game path. The default-record buffer clear at `$81:EC56` still does not reach these counters.

Save routines copy the first 256 bytes (`$7F:F080..$7F:F17F`), covering all 512 item IDs. A 347-byte menu snapshot shares the same base but its full lifetime/alias semantics are separate from the save payload. The counter helper saturates increments at 15; saturation can make the shop stock count stop increasing beyond that value.

## Direct storage access ledger

The source-level reads/writes located for this region are:

| Path | Direction and byte span | Confirmed operation |
| --- | --- | --- |
| `$82:FCED/$82:FC97/$82:FCC7` | Read-modify-write one byte at `$7F:F080 + (item_id >> 1)` | Select low/high nibble by item-ID parity; increment saturates at 15, decrement has no internal floor check. |
| `$82:FC7D`, `$82:E433` | Read selected nibble / scan IDs 0–511 | Return one count, or build the nonzero owned-item list. ID zero is specially hidden by the reader. |
| Save-pack copy (`save_state_pack.c`; partial-copy resume site `$85:C998`) | Read `$7F:F080..$7F:F17F` and copy 256 bytes to the save record buffer | Uses Y=`$FF` and copies through the inclusive endpoint; this is the persisted counter span. |
| Save-restore copy (`save_state_restore.c`; partial-copy resume site `$85:C67B`) | Copy 256 save-record bytes back to `$7F:F080..$7F:F17F` | Restores the full 512-ID nibble domain. |
| `$82:F660/$82:F682` menu-context snapshot/restore | Copy 347 bytes between `$7F:F080..$7F:F1DA` and `$7E:A498..$7E:A5F2` | Snapshot is called from `$82:E8B7` before mode dispatch and `$82:E98F` before save selection; restore is called from `$82:EBED` and conditionally `$82:F096`. This is a broader temporary buffer span, not the save-counter schema. |
| `$82:A432` main-menu input path, list index 6 | Write `$FF` to `$7F:F080..$7F:F168` (233 bytes) | Requires nonzero `$7E:057C` and held-button bit `$20` at DP `$46`; calls `$82:80953B` first. The same byte is called `DEVELOPER_INPUT_ENABLED` in field developer controls and gates multiple other input/debug paths. Does not cover the final 23 bytes of the save span; player-facing label/purpose of this branch is unknown. `$82:A4BE` is a distinct selected-item inline-table dispatcher. |
| `$81:EC56` default-record initialization | No overlap with `$7F:F080` | Its `$7E:09F0..$7E:11D7` WRAM-port clear is a separate region. |
| Pinned PC `SnesInit` cold start | Zero the emulated 128 KiB WRAM | Includes this address on fresh host startup. Console reset instead restores the captured first-frame snapshot and then restores SRAM. |

This is an inventory of explicit source references and declared spans, not proof against computed writes or indirect table-driven accesses. The region is reused across native item-count, save, and menu-buffer phases.

## Search coverage for this address

A repeatable search of the pinned `lib/lufia2-decomp/src` for `WRAM_UNK_7FF080` and `7ff080` found references in seven files, all accounted for above: the counter read/modify/write helpers, menu-screen count reader, menu-context snapshot reader, menu-record restore writer, main-menu list-index-6 fill, save-restore base selector, and the WRAM declaration. Save-pack reads the same counter region through `LUFIA2_SAVE_PACKED_ITEM_COUNTS` and the shared save-copy helper, so that path does not appear under the address symbol in `save_state_pack.c`. The checked-in USA listing has seven explicit `$7FF080,X` instructions matching these native routines. This narrows the direct named/literal access inventory; it cannot detect address construction through arbitrary arithmetic, generic memory-copy services, LLE code, or data-driven pointers.

## Synthetic validation

[`tools/item_packed_count_test.c`](../tools/item_packed_count_test.c) drives the increment/decrement helpers, the direct `$82:FC7D` reader, and `$82:E433` owned-item list builder using synthetic memory. Its 9,233 checks retain the mutation/list boundary cases and exhaustively read all 512 IDs plus all 512 aliases after the source's nine-bit ID mask. It also crosses all 256 amount bytes with all 16 prior nibble values for both low- and high-nibble increment paths, verifying amount capping at 15, count saturation at 15, and preservation of the adjacent nibble. This confirms source indexing and increment arithmetic across the encoded byte domains on fixtures; it does not validate original shop data, the full shop control loop, or game runtime.
