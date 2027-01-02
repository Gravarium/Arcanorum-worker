# Gold counter and staged arithmetic

## Source paths

`system/gold.c` exposes four source routines with different input contracts:

- `$80:BF12` / `Lufia2GoldAdd`: adds the 16-bit accumulator value to the 24-bit player total at `$7E:0A8A` and caps the result at `$98967F` (9,999,999).
- `$80:BF43` / `Lufia2GoldSpend`: subtracts the 16-bit accumulator value. A borrow from the low word uses the high byte; if the full balance is insufficient, the routine restores the original balance.
- `$81:F577` / `Lufia2GoldAddStagedAmount`: adds the 24-bit amount at `$7E:09F2`; 24-bit overflow saturates the player total at `$FFFFFF`.
- `$81:F59B` / `Lufia2GoldSubtractStagedAmount`: subtracts the 24-bit staged amount and saturates an underflow at zero.

The first pair is an A-register 16-bit interface; the staged pair reads a separate 24-bit WRAM amount. Their cap behavior is therefore not interchangeable. This source report does not assign a UI/shop meaning to the staged interface; the only current linked caller context is recorded separately in the main-menu-selection report.

## Synthetic source harness

`tools/gold_arithmetic_test.c` calls the four actual system routines plus the actual menu credit helper and main-input parent in sixteen cases:

- normal add carries from the low word, reaches the exact 9,999,999 cap, and clamps above it;
- normal spend borrows from the high byte, spends an exact balance, and preserves an insufficient balance;
- staged add handles an ordinary 24-bit amount and saturates overflow at `$FFFFFF`;
- staged subtraction handles an ordinary amount and saturates underflow at zero;
- `$82:9808` selection-credit helper adds a synthetic 10,000 credit, handles low-word carry, and applies the same 9,999,999 cap;
- actual `$82:A432` main-input parent takes the shortcut input, checks shortcut-enabled and held-button gates, writes price 10,000, runs the actual credit helper, and continues to the controlled exit input. Disabled-shortcut and no-button cases return without credit or price mutation.

The normal add/spend cases also check the caller's carry flag, stack, banks and return address. This is a source-composed test of the input/shortcut/credit code path, with controlled input and display/service children; it does not render or identify a visible menu label. All values are synthetic; no save or ROM gold values are claimed.

## Shop purchase insufficient-funds gate

`tools/shop_insufficient_gold_test.c` composes actual `$82:E02C` (`Lufia2MenuShopBuyItem`) with actual `$82:9855` (`Lufia2MenuCheckSelectionGold`) using a controlled child-dispatch boundary. With synthetic 500 gold against a 501 price, the purchase routine exits at `$82:E0A8` with carry set and Y=`$8006`, leaving gold unchanged. A second case with price 100 and item quantity `$60` takes the full-96-slot rejection, returning Y=`$8007` before item receive or payment; gold remains unchanged. Both cases restore the caller stack. This establishes the insufficient-funds and capacity rejection paths with no debit for these fixtures. It does not test the UI text, item table, exchange paths, or runtime behavior.

## Shop payment check and debit composition

`tools/shop_gold_payment_test.c` runs actual `$82:9855` (`Lufia2MenuCheckSelectionGold`) and, only when its carry indicates sufficient funds, actual `$82:983D` (`Lufia2MenuSpendSelectionGold`). Four synthetic cases verify a 500−499 payment, exact-balance payment, a low-word borrow from the 24-bit high byte, and a 500-versus-501 rejection that leaves gold untouched. This verifies the check-before-debit contract in the helper pair. It does not show that every caller reaches payment exactly once, nor does it test purchase inventory insertion or retail prices.

## Successful shop purchase source composition

`tools/shop_purchase_flow_test.c` runs actual `$82:E02C` (`Lufia2MenuShopBuyItem`), `$82:9855` affordability check, `$82:E140` item-receive wrapper, `$82:FAA0` inventory quantity increment, and `$82:983D` payment helper in one synthetic ordinary-purchase case. Two cases cover an existing two-unit item slot growing by quantity 3 and an empty slot receiving a new three-unit stack; gold falls from 500 to 380 in both, with caller stack and child order checked. The selected destination slot for the existing-stack path is supplied by a controlled presentation/service child; the empty-slot case executes actual `$82:FB94` and `$82:F9E8`. The nested `$82:FB1F` item count/classifier executes against a synthetic bank-$97 sentinel table; the existing-slot X from the prior service and other presentation/menu services remain controlled. Item-record data, authored prices, and a ROM runtime are not validated.

## Exchange-unit purchase composition

`tools/shop_exchange_purchase_test.c` runs actual `$82:E0A9` exchange-unit purchase logic with actual `$82:9855` gold check, `$82:E0E2` unit-value lookup, `$82:983D` gold debit, and `$82:9867` exchange-balance credit. A synthetic table value 7 and quantity 3 produce exchange price 21; with a synthetic 120-gold selection price, gold moves 500→380 and exchange balance 100→121. The SNES multiply service is modeled from its WRAM operands, the lookup table bytes are synthetic, and the final follow-up is controlled. This is source-level behavior, not proof of retail table values or a runtime shop session.

## Allowed shop sale composition

`tools/shop_sale_flow_test.c` runs actual `$82:DEA4` sale logic together with actual `$82:FC97` packed-count increment, `$82:FAD0` slot-quantity subtraction, and `$82:9808` gold credit. The synthetic accepted-item route selects a two-unit packed slot, increments that item's saved nibble by 2, removes the slot quantity to zero, and credits a synthetic 50-gold sale value (200→250). The item-record flags, confirmation input, prepared sale price, shop-list rebuild, and presentation services are controlled. It validates source ordering and helper composition, not the retail sale-price formula or authored item permissions. Separately, source inspection of `$82:D970` (`Lufia2MenuShopPrepareItemSale`) shows it derives the selected item ID and quantity limit from the packed inventory slot, calls `$82:DA13` equipped-count preparation, then uses the two-byte `WRAM_MENU_DISPLAY_PRICE` result as `WRAM_MENU_PURCHASE_PRICE` and clears the latter's high byte before presenting the sale. The item-record price source is loaded from record offset `$12` inside the preparation flow before `$82:9918` (`Lufia2AdjustPurchasePrice`). Its 65,540-case synthetic harness exhausts all 16-bit X inputs: when adjustment mode is zero, it returns `ceil(X/2)`; when mode is nonzero, it halves with round-up only if the first party ID is 1 and the discount-item word is `$0167`; otherwise it preserves X. The original source listing also confirms Y and processor-width state are restored. Whether authored retail sale items satisfy the discount gate still depends on ROM records and gameplay state.

## Sale price preparation composition

`tools/shop_sale_price_prepare_test.c` runs actual `$82:D970` (`Lufia2MenuShopPrepareItemSale`) → `$82:DA13` (`Lufia2MenuShopCountEquippedItems`) → `$82:9918` price adjustment. A synthetic packed slot for item 5 with quantity 3 selects that ID and exposes quantity limit 3; a synthetic item-record price of 1001 in adjustment mode 0 becomes 501 by ceil-half rounding. The actual prep routine copies 501 to display and purchase price, clears the high byte, and initializes sale quantity to 1. Item record loading, owned-count service, UI children, and original data remain controlled/synthetic.

## Shared purchase-price adjustment

`tools/shop_price_adjust_test.c` directly exercises `$82:9918` (`Lufia2AdjustPurchasePrice`) for every 16-bit X input in mode 0, plus conditional discount/non-discount cases. It verifies round-up on odd prices, the mode gate, first-party ID 1, discount item `$0167`, and X/Y/stack/width return state. This confirms helper arithmetic and gating on synthetic WRAM; it does not establish which authored items or shop rows reach the discount condition.

## Exchange-balance arithmetic and cap

`tools/shop_exchange_balance_test.c` exercises actual `$82:9867` credit, `$82:98B5` check, and `$82:989D` spend helpers in eight synthetic cases. The balance uses 24-bit addition/subtraction; credit saturates at `$98967F` when the post-add value compares above the cap, exact and low-word-borrow debits work, and insufficient checks preserve the source balance. A full 24-bit addition overflow wraps before the cap comparison (`$FFFFFF + 1 → 0`), because the third-byte carry is not retained. This is a source arithmetic edge; authored exchange prices and whether gameplay can reach that input remain unknown.

## Limits

These tests establish the arithmetic of the four helper paths under documented CPU contexts. They do not establish which authored game events call the staged helpers, what users see in the menus, or whether any original data reaches the boundary cases.
