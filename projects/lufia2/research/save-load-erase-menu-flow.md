# Save, load, and erase menu flow

## Scope and evidence

This is a bounded source-level map of save-slot UI and action routing. It complements [game saves, SRAM, and host savestates](game-save-sram-and-state-separation.md), which covers record encryption, checksum, validation, and persistence layers.

Inspected source:

- `src/menu/menu_save_erase.c`
- `src/menu/save_menu_parent.c`
- `src/menu/save_menu_build.c`
- `src/menu/save_menu_dispatch.c`
- `src/title/title_selection.c`
- `src/menu/menu_confirmation.c`

The exact root/submodule revisions are recorded in [SOURCE_BASIS.md](../SOURCE_BASIS.md). This is a source map, not an emulator or ROM-backed confirmation.

## Confirmed source facts

### Menu open and slot display

`Lufia2SaveOpenMenu` requests window style `$2B`, builds four slot rows, refreshes the window, prepares cursor state, draws the erase prompt, restores cursor position from saved WRAM, and initializes the save-menu action state. `Lufia2SaveRunAlternateMenu` repeatedly processes slot/character-related actions and dispatches into `Lufia2SaveRunSelection` until the helper returns carry.

The four slot preview records start at `$A5F3` and advance by `$12` (18 bytes) per slot. The slot builder calls the SRAM slot probe first. The probe's carry branch sets the preview pointer to address zero in bank `$7E`; the other branch loads the save record to the save-file buffer and extracts preview data. The contents at that address are not asserted to be zero by this routine.

The 18-byte preview is assembled from:

- five bytes sourced from save-buffer offset `+$03C7`;
- up to four party preview entries sourced from the party IDs at `+$03CD), then mapped through the party-record table at `$82:F2C0) to a record byte whose source routine shifts right once;
- bytes at offsets 15 and 16 sourced from `+$03F8` and `+$03F7`;
- offset 17 from `+$03F4` masked with `$03`.

The exact user-visible meaning of all preview fields is not assigned here; the field layout is the source fact.

### Save selection and write path

`Lufia2SaveRunSelection` initializes the slot display and cursor, then polls the shared menu input loop. Input return code 3 exits the selection. Code 1 refreshes the slot display. Code 2 selects the current slot, runs the SRAM slot probe, and enters a confirmation/branch sequence.

The selected-file write helper calls the source save preparation routine at `$82:EFC5`, records the current menu slot index in the low two bits of the SRAM header byte while preserving its upper six bits (`header & $FC | slotIndex`), sends the save sound request, updates display flags, and returns through the menu presentation path. The earlier preparation routine is a child boundary in this source map; this report does not claim that every save write completes successfully in all host failure cases.

The separate slot-action path checks whether the selected slot is present. One branch enters the name-entry action chain; the other draws/selects the slot and runs the confirmation path before updating SRAM header state and invoking the source SRAM service. The source return/carry values distinguish branches, but their text labels are not available in this report.

### Erase path

`Lufia2SaveRunEraseSelection` builds a two-choice confirmation display, initializes list selection to zero, and polls the menu input loop. Input code 3 leaves the prompt; code 2 advances the confirmation selection. When the current list index is nonzero, the routine leaves the erase path. When it is zero, the routine increments the confirmation selection; after the second qualifying selection it zeroes the entire `$700000..$701FFF` range (8 KiB), calls the SRAM service at `$80:9037`, clears two input-mask words to `$8080`, waits, then returns to the menu.

This establishes that the source's confirmed erase branch clears the full 8 KiB SRAM window, not only one 2 KiB slot. It does not establish the visible prompt wording, which confirmation row corresponds to a displayed label, or behavior if the host SRAM service fails.

### Save/load title state and caller context

`Lufia2FieldRunSaveMenu` prepares field state, writes title state 5, dispatches through the title state handler at `$82:E746`, clears field reload flags, and restores the field context. The save-selection path also branches to the source name-entry chain in one slot-action branch. The title-selection helper file contains separate routines for save selection bits and title selection mode; those routines are not equivalent to host INI settings or host savestates.

## Hypotheses and unknowns

- Internal menu input codes are not player-facing labels.
- Text pointers, exact YES/NO row labels, slot-empty wording, and confirmation prompt text are not recovered in this report.
- Full call graph and file-specific behavior behind all child boundaries (`$82:EFC5`, SRAM service routines, load callbacks, and name-entry effects) require separate traces.
- Save/load behavior against a real SRAM fixture, interrupted writes, and host I/O failure injection were not tested.
- This report does not validate title selection, continue/new-game reset behavior, or every load-slot path against original ROM data.

## Reproduction

Read the source files listed above at the exact submodule revision documented in [SOURCE_BASIS.md](../SOURCE_BASIS.md). No ROM bytes are copied into this archive.
