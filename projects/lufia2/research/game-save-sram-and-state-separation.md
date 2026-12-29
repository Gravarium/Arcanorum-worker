# Game save files, SRAM, and host savestates

Source inspected at root revision `8c0c315d036ce38f48c18c1c766c78c7082e180b`, including `lib/lufia2-decomp/src/system/save.c`, `save_file_check.c`, `src/main.c`, `src/lufia2_game_info.c`, and the decomp status/metadata.

## Original game save format path

- The reconstructed game uses an 8 KiB SRAM backing store. The save-file address helper maps one of four game file indices to a 2 KiB slot; the decomp status describes the complete slot size and the routines that read/write it.
- `$80:9099` loads a game file and preserves the original success/error carry behavior. It dispatches the SRAM reader at `$80:914B`, decrypts a complete 2 KiB slot into WRAM `$7E:3800`, then follows the original menu/party load children.
- `$80:90C9` saves through packing children at `$8E:BA0D` and `$85:C954`, then the writer at `$80:9184`.
- The slot reader/writer use the original random stream and a seed byte in the SRAM record. The checksum helper at `$80:90FC` sums 16-bit words from record offset 4 up to offset `$800), starting with `$6502`; the checksum is written at offset 2. The record's first byte is finalized with the low nibble of the global SRAM flag byte. Preserve widths, carry/decimal mode, call frames, and the original random calls when changing any of this code.
- Save validation at `$80:9037` checks all four files, clears invalid files, and returns/records the original four-bit validity result. The save-menu clear path at `$80:911C` clears the selected record and writes its `$F0` marker. The decomp metadata labels `$7E:3800` as a phase-reused 2 KiB buffer; it is not dedicated exclusively to save data.

## Host SRAM persistence

The game info sets the SRAM file path to `saves/save.srm` for the non-Japanese path and the configured Japanese save directory for Japanese language. After `SnesInit`, the desktop entry ensures the save directory and calls `RtlReadSram`. On normal shutdown it calls `RtlWriteSram`. Startup also invokes legacy SRAM migration. The exact low-level migration/atomic-write behavior lives in the RTL/platform implementation and was not fully inspected in this pass.

Console reset is different: `ResetConsole` saves the current SRAM bytes aside, loads the captured power-on snapshot, then restores SRAM. Thus the host reset returns emulated hardware/runtime state while retaining game save data and host INI settings.

## Host savestates are a third layer

The savestate menu writes RTL snapshots, not the game's 2 KiB save records. Slot files are indexed by both selected game save file and host state slot. Additional `.thumb` and `.meta` files carry the displayed thumbnail and map metadata. A `.bound` marker and a one-time scan remove legacy unbound state files so state slots stay associated with the selected game save. Loading a host snapshot calls `RtlLoadSnapshot`; it is not the game's encrypted SRAM load routine.

The snapshot includes extra game execution, MSU, SPC, and APU clock state through the game-info hooks. The game-info minimum snapshot version is 9. This compatibility number applies to host snapshots, not original SRAM records.

## Evidence and limits

The pinned decomp status contains historical verification notes for original-ROM comparisons of save, validation, checksum, and encrypted read/write routines. Those notes report synthetic SRAM in their harnesses and explicitly say that real save files were not read or written. They are bounded routine evidence, not a current full save-system runtime test. No ROM or SRAM fixture is present in this workspace, so this continuation did not compute a real record checksum or exercise the file paths.

Open items: exact low-level SRAM file migration/write failure behavior; every save-menu/power-loss path; the complete per-byte plaintext record schema and version/compatibility rules; real-ROM and cross-language save compatibility; and runtime behavior for corrupted records under actual caller states.
