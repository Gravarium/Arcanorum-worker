# Main-menu selection and dispatch source map

## Scope and evidence

This is a bounded source map of the main menu's setup, selection loop, shortcut branches, and handler-table dispatch. Inspected:

- `src/menu/menu_main_screen.c`
- `src/menu/menu_main_dispatch.c`
- `src/title/title.c`
- `src/menu/menu_confirmation.c`

Source revision pins are in [SOURCE_BASIS.md](../SOURCE_BASIS.md). This report does not verify original-ROM rendering or input traces, and it does not assign player-facing command names to internal numeric list indices.

## Confirmed source flow

### Screen setup

`Lufia2MenuRunMainScreen` starts in program bank `$82`. It sets accumulator 8-bit and index 16-bit mode, calls the setup helper at `$86:8DBB`, sets the menu input request byte to `$FF`, then calls ten fixed loading targets for menu parts. It sets palette-request state to `$80`, clears the menu selection reference, and calls cursor setup, selection-state setup, main display setup, and the main input routine. A later branch checks bit 0 of the play-time frame byte before the final setup call.

The sequence is a static call order; visual names and exact resources behind all ten loader targets require a separate asset/data map.

### Main input loop

`Lufia2MenuRunMainInput` writes `$FF` to the selection-mode state, initializes Y to zero, calls selection-state and display-refresh helpers, and loops over the shared menu input routine at `$82:8B08`.

The returned input code is tested as follows:

- Code 2 enters the selected-item path.
- Code 3 invokes a close/return sequence: reset selection key to zero, draw/update a cursor-related object, call a field helper, then return.
- Code 9 toggles the auxiliary state only when the scene-mode byte equals 7, requests a sound, and refreshes the auxiliary display.
- Code 4 enters the shortcut path.

Other codes continue polling. This report preserves these numeric cases without assigning controller or visible menu labels.

### Selected-item path

The selected-item helper reads the menu list index. Index 4 has an additional scene-mode gate and can branch to a separate helper when scene mode is not 7. Otherwise it requests a sound, copies the selected index into the two list-selection identity bytes, and chooses either the alternate-selection routine or a table-dispatched selected handler. The special alternate route is considered when index 7 is selected and the held-input state contains the source bit condition.

After the handler returns, the path restores selection state. This is separate from the generic cursor's row/column movement and selection-key caching described in the [grid cursor report](menu-grid-input-cursor-and-scroll.md).

### Shortcut path

The shortcut handler first requires the shortcut state and a held-input bit. It then dispatches by the current list index:

- Index 0 loads five 16-bit entries from the ROM table at `$82:A54D`, sets item quantity to 1, and invokes the item registration helper for each entry.
- Index 2 iterates a spell list at `$82:A604` for member IDs `0,4,1,3,6`.
- Index 6 fills `$7F:F080..$7F:F168` (0xE9 bytes) with `$FF`.
- Index 4 changes scene/selection state using two held-input masks and the scene-mode byte.
- Index 1 sets purchase price to 10000 (low word) and zeroes the high word before invoking `$82:9808` (`Lufia2MenuCreditSelectionGold`). That helper adds the 24-bit staged purchase-price field to gold and caps at 9,999,999. `tools/gold_arithmetic_test.c` now composes actual `$82:A432` input handling, both shortcut gates, index-1 price write, and the actual credit helper with controlled input/service callbacks. It checks the credit plus shortcut-disabled and button-up bypasses; see the [gold counter report](gold-counter-and-staged-arithmetic.md).

These are raw source branches and table addresses. This report does not infer the visible shortcut name, menu layout, or what the cleared buffer represents.

### Inline handler table

The common inline-table dispatcher reads the table pointer from the caller stack, computes index*2+1 in Y, reads a 16-bit handler address through a banked pointer, stores the target, and returns it as an emulation handoff. The list-selection caller supplies the current numeric selection as the index. This means the C/VM caller itself does not contain a complete fixed switch for every menu action; actual handler mapping depends on the inline table data available to that call.

The inline-table helper is shared by title/menu systems, capsule UI, shops, descriptions, and party actions. A pointer address alone does not establish the table's contents.

## Confirmation path evidence

The selection confirmation helper polls the shared input loop until source return codes indicate confirm, cancel, or another branch. It can repeat selection based on a state byte, redraws the cursor/presentation through child calls, and distinguishes an empty selection-list path from a nonempty one before returning. The alternate-selection confirmation helper has its own cursor/list and selection-price path. This report does not merge those into the main-menu handler mapping because their caller contexts and input state differ.

## Hypotheses and unknowns

- Internal list indices are not proven to be visible menu labels.
- Inline table addresses and entries have not been comprehensively extracted, decoded, or cross-checked against the ROM.
- The complete handler graph for each main-menu index and its menu-specific state writes remains open.
- Asset identities behind the ten loading calls and the actual rendered menu text are not established here.
- No ROM-backed test, emulator input replay, screenshot comparison, or save-state test was run.

## Reproduction

Read the listed files in the recursive checkout described by [SOURCE_BASIS.md](../SOURCE_BASIS.md). No ROM extraction is required for this bounded flow.
