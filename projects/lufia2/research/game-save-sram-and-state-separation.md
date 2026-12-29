# Game save files, SRAM, and host savestates

Source inspected at root revision `8c0c315d036ce38f48c18c1c766c78c7082e180b`, including `lib/lufia2-decomp/src/system/save.c`, `save_file_check.c`, `src/main.c`, `src/lufia2_game_info.c`, and the decomp status/metadata.

## Original game save format path

- The reconstructed game uses an 8 KiB SRAM backing store. The save-file address helper maps one of four game file indices to a 2 KiB slot; the decomp status describes the complete slot size and the routines that read/write it.
- `$80:9099` loads a game file and preserves the original success/error carry behavior. It dispatches the SRAM reader at `$80:914B`, decrypts a complete 2 KiB slot into WRAM `$7E:3800`, then follows the original menu/party load children.
- `$80:90C9` saves through packing children at `$8E:BA0D` and `$85:C954`, then the writer at `$80:9184`.
- The slot reader/writer use the original random stream and a seed byte in the SRAM record. The checksum helper at `$80:90FC` sums 16-bit words from record offset 4 up to offset `$800), starting with `$6502`; the checksum is written at offset 2. The record's first byte is finalized with the low nibble of the global SRAM flag byte. Preserve widths, carry/decimal mode, call frames, and the original random calls when changing any of this code.
- Save validation at `$80:9037` checks all four files, clears invalid files, and returns/records the original four-bit validity result. The save-menu clear path at `$80:911C` clears the selected record and writes its `$F0` marker. The decomp metadata labels `$7E:3800` as a phase-reused 2 KiB buffer; it is not dedicated exclusively to save data.

## Host SRAM persistence

The game info sets the SRAM file path to `saves/save.srm` for the non-Japanese path and the configured Japanese save directory for Japanese language. The Lufia entry calls `RtlMigrateLegacySram("lufia2")` after anchoring the working directory to the executable and before config parsing. After `SnesInit`, it ensures the save directory and calls `RtlReadSram`, which calls migration again with the game-info title before opening the generic path. In the pinned `snesrecomp` dependency, migration runs only when the save root is exactly `saves`, the legacy title is nonempty, and `saves/save.srm` does not already exist. It copies `saves/<legacy_title>.srm` in 4 KiB chunks into `saves/save.srm`; it does not delete the legacy file, and the copy loop does not check write/close errors. Existing generic SRAM wins and suppresses migration.

`RtlReadSram` reads exactly the configured SRAM size into the allocated backing buffer and logs an error if the read is short. The routine does not clear the unread tail on that error; the effect therefore depends on the buffer's prior initialization. It does not validate game-save records; the game's own save validation is a separate path.

There are two host write functions in the pinned dependency. `RtlTryWriteSram` writes to `.tmp`, checks full write, flush and OS sync, rotates the prior file to `.bak`, then renames the temp file into place with a rollback attempt. However, the Lufia desktop normal-shutdown path calls `RtlWriteSram`, not `RtlTryWriteSram`. `RtlWriteSram` renames the current file to `.bak` without checking the result, writes the new current file directly with `fopen("wb")`/one `fwrite`/close, and logs only if opening fails; it does not check short writes, flush/sync, or restore the backup on failure. The inspected dependency has no desktop call site for `RtlTryWriteSram`; its definition and declaration alone do not make it the active save path.

Console reset is different: `ResetConsole` saves the current SRAM bytes aside, loads the captured power-on snapshot, then restores SRAM. Thus the host reset returns emulated hardware/runtime state while retaining game save data and host INI settings.

## Host savestates are a third layer

The savestate menu writes RTL snapshots, not the game's 2 KiB save records. Slot files are indexed by both selected game save file and host state slot. Additional `.thumb` and `.meta` files carry the displayed thumbnail and map metadata. A `.bound` marker and a one-time scan remove legacy unbound state files so state slots stay associated with the selected game save. Loading a host snapshot calls `RtlLoadSnapshot`; it is not the game's encrypted SRAM load routine.

The snapshot includes extra game execution, MSU, SPC, and APU clock state through the game-info hooks. The game-info minimum snapshot version is 9. This compatibility number applies to host snapshots, not original SRAM records.

## Evidence and limits

The pinned decomp status contains historical verification notes for original-ROM comparisons of save, validation, checksum, and encrypted read/write routines. Those notes report synthetic SRAM in their harnesses and explicitly say that real save files were not read or written. They are bounded routine evidence, not a current full save-system runtime test. No ROM or SRAM fixture is present in this workspace, so this continuation did not compute a real record checksum or exercise the file paths.

Open items: verified behavior across real filesystem failures (especially short reads/writes, rename failures, and interrupted shutdown); every save-menu/power-loss path; the complete per-byte plaintext record schema and version/compatibility rules; real-ROM and cross-language save compatibility; and runtime behavior for corrupted records under actual caller states.
