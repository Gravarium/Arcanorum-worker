# Spell learning, field use, and data contract

This report maps the source-backed spell paths that are currently visible in the pinned decompilation. It is not a full spell catalog: the ROM tables and all battle effect scripts are not available as raw data in this workspace.

## Confirmed source facts

### Record lookup

- The spell ID is held in WRAM work byte `$0A0B`. `SpellRecordAddress` reads its low byte, multiplies it by two, looks up a 16-bit relative offset through the table at `$95:FA5B), then adds `$FA5B` to form the address in bank `$95`.
- `Lufia2LoadSpellRecord` follows that pointer and copies 20 bytes into the menu name buffer beginning at `$0B77`: eight bytes, a TDC-derived terminator byte, then eleven more bytes. This is the source routine's copy shape; text encoding and exact record semantics are not inferred here. `tools/spell_record_loader_test.c` now runs the actual loader for all 256 spell-ID bytes against synthetic pointer-table entries and records. It checks pointer resolution, all 19 copied payload bytes, the zero terminator, the untouched byte after the 20-byte output, and restored DBR/stack/width state. The bus models the SNES low-WRAM mirrors used while DBR is `$95`; the fixture does not supply authored table or record bytes.
- Separate helpers read bytes at record offsets `$08`, `$0A`, and `$0C`. The loader/consumer paths also read record-buffer fields at offsets `+9`, `+0C`, `+0D`, and `+12`; their meanings depend on the caller. The decompilation does not justify assigning one global semantic name to every such byte.

### Learned spell lists and menu grouping

- A member's spell list is addressed at member-record offset `+$96`; the code scans 36 byte slots and treats `$FF` as an empty slot.
- The Ancient Cave spell-chest path calls the same 36-byte member-list region at `+$96` through `$83:C652`: a drawn candidate found in any non-`$FF` menu-party record takes the common-item fallback; an absent candidate is stored as a spell-marked chest entry. See the [Ancient Cave generator report](ancient-cave-generator-and-state.md) for the call and chest-payload details. This cross-reference does not identify raw spell names or table values.
- The learn path first loads the selected spell record, tests the member's entry in the ROM member-mask table at `$8E:D8BB` against the record applicability byte at `WRAM_RECORD_BUFFER + 11`, and only then scans for an existing copy or the first `$FF` slot. It stores a spell ID in the first empty slot; if the spell is ineligible, already present, or no slot is free, the routine returns the failure carry state.
- Menu preparation scans all 36 slots. For each non-`$FF` spell it reads record byte `$08`, tests bit `$40`, and places the ID into one of two temporary groups. This confirms a two-group partition by that bit, not the human-facing names of those groups.
- Spell-list selection and spell-record selection are separate work bytes (`$0A03` and `$0A0B`). The source keeps both during use; treating them as interchangeable would lose a real distinction.

The menu sort at `$82:B3AD` makes that grouping an in-place stable partition of the 36-byte array addressed through DP `$2A`: it scans slots from index 0 upward, skips `$FF`, saves each ID, temporarily writes `$FF` into that slot, reads the spell's byte `$08` through `$81:F404`, and appends the ID to one of two scratch arrays according to bit `$40`. After the scan it copies the first group and then the second group back into the array addressed by DP `$2A`. The relative order within each group follows the original scan order; this helper does not compare names, costs, or spell IDs, and does not deduplicate entries. It therefore changes the pointed-to list order rather than only producing a separate display list.

`tools/spell_menu_stable_partition_test.c` first calls `Lufia2MenuPrepareSpellMember` with member slot 1 and routes its `$82:9971` child into the actual `Lufia2PartySelectActiveEquipmentMember`. It verifies DP `$2A` becomes the selected member record base plus `$96` and that the member's MP byte is published. It then invokes the actual sorter with a synthetic 36-slot array and synthetic spell-record flags. Forty-four assertions check the stable ordering within both groups, preserved empty tail slots, child counts, return PCs, and caller CPU context. The fixture verifies source mechanics only; it does not identify which real spells carry bit `$40` or establish displayed group names.

## Selected-member pointer path

The list-input handler routes its internal states 9 and 5 to `$82:B60A`; that handler proceeds only for spell-list mode 2 and a party count greater than one. It advances/wraps `WRAM_MENU_SPELL_MEMBER`, skips member entries whose character-record byte `+$0F` has bit `$04` set, and publishes the selected member index to `WRAM_MENU_LIST_INDEX`. It then reads a byte from `$8E:D8BB` indexed by that list index into `WRAM_MENU_SPELL_LIST_ID` and calls `$82:B5ED` (`Lufia2MenuPrepareSpellMember`).

`$82:B5ED` copies `WRAM_MENU_SPELL_MEMBER` to DP `$22` and calls `$82:9971` (`Lufia2PartySelectActiveEquipmentMember`). `$82:9971` doubles DP `$22`, reads the corresponding 16-bit entry from `WRAM_MENU_PARTY_CHARACTER_OFFSET`, and stores that member-record offset into DP `$2A`. `$82:B5ED` reads MP from member offset `+$13`, then adds `$96` to DP `$2A`. On this path, DP `$2A` therefore addresses the selected member's 36-byte learned-spell array, and a later `$82:B3AD` invocation partitions that member record in place.

### First entry into the spell list

The normal source caller for the first spell-list entry is `$82:B370` (`Lufia2MenuChooseSpellMember`). It loops until the selected party record passes the `+$0F` / bit `$04` eligibility check, writes the selected list index to `WRAM_MENU_SPELL_MEMBER`, and loads the matching byte from `$8E:D8BB` into `$0A03`. It then calls `$82:B5ED` before calling `$82:9984` and entering `$82:A658` (`Lufia2MenuRunListInput`). `$82:A658` has one direct caller in the recovered C source: this `$82:B3A9` call. Therefore this normal entry route establishes DP `$2A` through `$82:B5ED` before the list input loop begins. The list's sort action reaches `$82:B3AD` through `$82:A6EB` after this setup. Member switching later reuses `$82:B5ED`, so the initial and switched-member routes share the same pointer construction.

There is a separate indirect exception. The pinned upstream `patches/RECOMP_FEATURES.md` documents that the supported US CONFIG menu's left adjustment table resolves the MUSIC row to `$82:B3AD`: the table pointer at `$82:BF51` overlaps the following instruction and yields bytes `$AD $B3`. This is a misdispatch into the spell sorter, not a normal spell-list action. The provided recomp feature corrects the resolved target to `$82:BFAD`; disabling that feature retains the original bad dispatch. No source evidence here establishes what DP `$2A` points to on the malformed CONFIG route, so the sorter cannot be assumed safe on that route. This also means the `$82:B3AD` caller set is not limited to the ordinary list-input call, even though the recovered C has only one direct caller. The indirect dispatch and correction are documented in the pinned upstream feature notes; exact runtime outcomes remain unverified in this workspace.

The options-screen trace narrows the pointer question. `$82:BF13` (`Lufia2MenuRunOptionsScreen`) obtains the selected row from `WRAM_MENU_LIST_INDEX` and calls the inline-table dispatcher at `$82:BF4F`/`$82:BF5B`; the shared dispatcher reads and stages its table pointer/target in DP `$5D/$5F/$60`. Neither this options loop nor `Lufia2MenuDispatchInlineTable` writes DP `$2A` locally before returning the selected handler. Thus a malformed dispatch to `$82:B3AD` receives the inherited DP `$2A` value. The complete callers/child setup before entering the options screen have not been proven to preserve or initialize it, so its concrete value and any exact write damage remain unknown. The upstream feature note names `$82:BF3F` as the CONFIG dispatch routine; this is distinct from `$81:BF3F`, which the bindings map to the battle item-command handler.

### Distinct event-grant and shop-storage paths

- The text-party command handler at `$80:A489` reads two bytes from its event-text stream: it saves the first operand, stores the second in `WRAM_MENU_SPELL_RECORD_ID`, then calls the party service at `$82:FD3D`. The latter loads the selected spell record, checks the chosen member's applicability mask against record byte `+11`, and scans the 36-byte list at member-record `+$96`. It inserts at the first `$FF`; an ineligible spell, duplicate, or full list reaches the carry-set failure return. The event command advances after the service returns; how individual maps use this command depends on ROM event data.
- The shop has a separate storage helper at `$82:E1DE`. It advances the staged member-record pointer by `+$96`, scans at most 36 bytes, and on the first `$FF` writes `WRAM_MENU_SELECTED_SPELL` then invokes child `$86:8CF5` with A=3. This helper itself does not scan for duplicates or repeat the member-applicability test. The surrounding shop flow branches through other handlers before calling it, but their complete business meanings and exact gating conditions are not established by this bounded trace.
- These two write paths share the member-record list layout but have different local checks. Do not use the shop helper alone as evidence that shop purchases can duplicate spells or bypass eligibility; those questions require tracing every caller and its data.

### Shop per-member spell state preparation

The shop's member-state preparation at `$82:E691` is a distinct check before the store helper:

- It resolves the currently selected spell, then loops member indices from zero up to the menu-party member count. For each member it calls `$82:E6BE` with spell-list offset `$96` and a scan count of 36.
- The per-member helper loads the spell record and tests the selected member's mask against record byte `+11`. If the bit test is zero, it passes state byte `2` to child `$86:8CF5`.
- For an applicable member, it obtains that member's record base, adds `$96`, and compares each of 36 list bytes after masking each stored byte with `$7F` against the selected spell ID. A match passes state byte `3`; exhausting all 36 slots passes state byte `0`.
- These are the exact branch values passed to the sprite/member-state child. Their complete UI meaning is not assigned here. Together with the purchase loop below, these states gate the normal shop commit route: the commit loop reads the selected member's sprite-animation byte and continues back to member selection for states 2 and 3. Other states reach the price-check branch. Under the preparation routine's outputs, state 0 is the applicable-and-not-present case.

### Spell-shop purchase commit path

In `Lufia2MenuShopLearnSpell` (`$82:E167`), the chosen member slot is copied to direct-page work state. When the sprite-state branch reaches the transaction path, the code calls `$82:9855` to check the selected price against the 24-bit gold value without writing it. The check is the final carry from a three-byte subtraction. Only with carry set does it call `$82:983D` to subtract and store the price, then `$82:9971` to resolve the selected member record, and `$82:E1DE` to store the selected spell at the first `$FF` slot from record offset `+$96`. It then calls `$82:DE75` for the post-transaction path.

This confirms a sufficient-gold gate before the spell-list write in this source route and the order “check → charge → resolve member record → write spell.” It does not show a local applicability or duplicate check in the commit helper. The per-member spell-state preparation feeds child `$86:8CF5`, which stores the supplied value directly in that member's `MENU_SPRITE_ANIMATION` slot. The shop commit loop reads that same slot for the selected member and explicitly skips states 2 (inapplicable) and 3 (already present), returning to member selection before any price check, charge, or list write. This confirms those two disabled states cannot commit through this route. Other entry routes, stale-state behavior, and ROM/runtime confirmation remain open.

### Field-menu use

- Before use, the menu loads the spell record and reads cost from `WRAM_RECORD_BUFFER + $0D`. The member's available MP is read from the selected member record at offset `+$13`; insufficient MP rejects the attempt.
- The record byte at `WRAM_RECORD_BUFFER + 9` is checked for bit `$40`. A clear bit rejects the field-menu use path.
- Record byte `WRAM_RECORD_BUFFER + $0C` chooses between two flows: zero goes through the no-target branch; nonzero enters target selection.
- For a targeted use, the routine records the selected target mask, validates the requested target, resolves the spell's script operand from record offset `+$12`, and routes through the shared action/script execution helpers. MP subtraction is a separate later routine: it reloads the member pointer and subtracts the stored byte cost.
- Failed affordability, invalid use flags, cancelled target selection, or target validation failure return before the successful apply/consume path. Exact effects are delegated to the shared script/action engine and depend on spell table/script data.
- The ordinary selected-target caller `$82:B4DF` invokes `$81:F34D` (`Lufia2CheckMenuSpellTargets`) first. Carry set clears the tentative target and returns to selection; success then plays the apply sound, invokes `$81:F3BC` (`Lufia2ConsumeMenuSpellMp`), and invokes `$81:F2E7` (`Lufia2ApplyMenuSpell`). The consume helper asks `$81:FAF5` to resolve the selected member into X, masks the stored MP cost to its low byte, reads the member's 16-bit MP at record offset `+$13`, subtracts in 16-bit arithmetic, and stores the result. It contains no local affordability clamp; a synthetic `$0000-$01` fixture writes `$FFFF`. This underflow case is a direct helper contract, not evidence that the checked normal caller can reach it after a failed affordability check. The new three-check `tools/spell_menu_mp_consumption_test.c` validates ordinary subtraction, modular underflow, CPU/stack restoration, selected-member child routing, and invalid index-width handoff using synthetic data.
- `Lufia2CheckMenuSpellTargets` performs the affordability comparison before target staging: it subtracts the low-byte record cost from the selected member's 16-bit MP word and branches on carry. A synthetic MP value below cost returns with carry set after the record/member helper calls, without calling the later target-validation children or changing the prior target request. Exact equality enters the target path; the harness stubs those children as successful and checks the target mask reaches the request/action fields. Four checks in `tools/spell_menu_target_affordability_test.c` cover these boundary paths and CPU/stack restoration. The ROM target rules and target-handler results remain data-dependent.

### Battle command entry

The battle-script spell-action handler reads a spell ID operand, obtains the cost through spell record byte `$0C`, compares it against a value returned by the battle-stat helper, and checks bit `$02` of another battle-stat result. The source then creates different action-code/condition values for usable and rejected casts. On the usable path it loads the spell record and copies spell-name data for battle presentation. The called stat selector meanings and all resulting spell effects are not established by this bounded trace.

## Evidence classification

- **Confirmed:** lookup arithmetic, listed source offsets, 36-slot list scan, `$FF` sentinel, applicability-mask test, byte-`$08` bit-`$40` grouping, menu cost/flag/target/script dispatch order, and separate MP subtraction are visible in the pinned source.
- **Inference:** table entries and record offsets carry the intended gameplay meanings implied by local names and call context. These need concrete ROM records and complete callers to validate.
- **Unknown:** spell names/values from the original table, every field's meaning, every spell's event/effect script, full battle targeting and costs, and original runtime parity.

## Sources

- `lib/lufia2-decomp/src/item/item_records.c`
- `lib/lufia2-decomp/src/item/menu_application.c`
- `lib/lufia2-decomp/src/menu/menu_list_actions.c`
- `lib/lufia2-decomp/src/menu/menu_list_controls.c`
- `lib/lufia2-decomp/src/menu/menu_list_sort.c`
- `lib/lufia2-decomp/src/menu/menu_screen.c`
- `lib/lufia2-decomp/src/party/party_refresh.c`
- `lib/lufia2-decomp/src/menu/menu_shop_spell.c`
- `lib/lufia2-decomp/src/party/capsule_abilities.c` (shared learn-selected-spell routine)
- `lib/lufia2-decomp/src/battle/battle_script.c`
- `lib/lufia2-decomp/src/system/wram.h`
- `lib/lufia2-decomp/include/lufia2/item.h`

Pinned repository revisions and ROM availability are recorded in [SOURCE_BASIS.md](../SOURCE_BASIS.md).
