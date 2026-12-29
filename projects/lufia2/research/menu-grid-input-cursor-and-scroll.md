# Menu grid input, cursor, and scrolling

## Scope and evidence

This report maps the reusable menu input path in the pinned `Lufia2Decomp` checkout. It is not a full inventory of every menu screen. Inspected source:

- `src/menu/menu.c`
- `src/menu/menu_input.c`
- `src/menu/menu_selection_state.c`
- `src/menu/menu_input_waits.c`
- associated WRAM aliases in `include/system/wram.h`

Exact root and submodule revisions are recorded in [SOURCE_BASIS.md](../SOURCE_BASIS.md). This is a source-only pass without an original-ROM input trace.

## Confirmed source facts

### Pressed-button edge generation

`Lufia2MenuButtons` clears the two output bytes at WRAM menu pressed-A and pressed-B. It checks 12 masks: the first four use the high nibble of one controller latch; the remaining eight use the high and low nibbles of the other latch. A mask is emitted only when it is present in the current latch and absent in the corresponding previous-state latch. The carry return indicates no new mask was emitted. The mask bytes preserve the source bit encodings rather than assigning button labels.

### Cursor action decoding

`Lufia2MenuCursor` is entered with an item index in X and validates its CPU context and index bound. It checks the source input entries in this order:

1. Up, down, left, right using masks `$08/$04/$02/$01`.
2. Action masks `$80/$40/$20/$10` distributed across the pressed-A, pressed-B, and direct-page input bytes.
3. If no entry matches, it returns carry set.

Action entries call the menu item-index helper, may request a sound, and return a small code with carry clear. The source constants include move code 1, top-edge code `$0A`, bottom-edge code `$0B`, and action codes 2 through 9. This report keeps those codes literal; it does not label them as specific displayed commands.

### Row and column movement

Menu state uses byte arrays for item flags, limit, column, row, column count, and row count, indexed by the cursor item.

- Up decrements the row. At the top, a scroll-enabled item sets the top-edge bit and clamps the row to zero. Without scrolling it wraps to the last row, then checks the item index against the active limit.
- Down increments the row. With a nonzero item-flags byte, crossing the row count sets the bottom-edge bit and moves the cursor back one row. Without scrolling it uses the active item limit (or row count if there is no limit) to decide whether to wrap to row zero.
- Left decrements the column and wraps to the last column. If a list limit is active, it checks the corresponding item index and can clamp to column zero.
- Right increments the column and compares against either the active item limit or the column count, clearing the column to zero on the wrap path.
- Successful movement calls the item-index and item-position helpers and returns code 1. Sound helper calls are part of the source paths; sound IDs are not interpreted here.

### Per-frame input loop and edge reporting

`Lufia2MenuInputLoop` clears the current item's retained flags before reading new button edges. If no edge was emitted, it continues into the window refresh, cursor blink, sprite frame, and next polling iteration. When an edge is present, it calls the cursor routine. A movement result is checked against the selected item's edge flags; the loop can then return top-edge or bottom-edge codes, or the ordinary movement code. Other action codes return through the original stack path. The window refresh may hand off to the existing text draw routine, while cursor blink and sprite frame calls preserve their original service boundaries.

### Saved menu cursor state

`Lufia2MenuRestoreSelectionState` compares the current selection key against a cached key. On change, it clears scroll row, list top row, and list selection and clears column/row for six cursor slots. If restore is enabled, it loads the selection-key-indexed table at bank `$8E` and restores six column/row pairs plus the scroll row, list top row, and list selection fields. It then caches the current key. This shows a source-level state separation between menu identity and saved navigation state; the table contents and all key meanings are not included in this report.

## Related wait helpers

`menu_input_waits.c` exposes separate polling modes for frame-count, sprite-count, button-mask, frame-or-button, and motion-or-button waits. The wait helpers repeatedly call the same menu button sampler; high-bit masks of the pressed-A or pressed-B bytes satisfy the generic button wait. Button-mask waits compare the pressed-A byte against two configured masks and return a distinct branch for first mask, second mask, or neither. These are separate from the grid cursor's action mapping.

## Hypotheses and unknowns

- Internal masks and returned codes do not establish player-facing labels for each button or menu action.
- The six-entry saved-cursor table and keys have not been compared against ROM data or actual menu screens.
- Full key-repeat timing, controller configuration behavior, all list-layout variants, and every caller's interpretation of top/bottom edge codes remain open.
- No synthetic cursor harness, original-ROM input trace, menu screenshot parity check, or runtime interaction test was performed in this documentation pass.

## Reproduction

Inspect the files above in the recursively initialized checkout described by [SOURCE_BASIS.md](../SOURCE_BASIS.md). No ROM extraction is required for this bounded source map.
