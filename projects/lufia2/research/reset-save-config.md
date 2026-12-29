# Reset, save files, and host configuration

## Scope distinction

There are two different kinds of persistence in the current checkout:

1. **Game SRAM save files** are handled by reconstructed SNES bank-$80 routines in `lib/lufia2-decomp/src/system/`.
2. **Desktop port settings** such as graphics, audio, language and key bindings are read by the host launcher from `config.ini` and `keybinds.ini`. This is PC-port behavior, not an SNES game-side INI system.

Deleting or regenerating the host INI and clearing an in-game SRAM save are separate operations. This report does not modify either.

## Reset and boot path

### Verified static behavior

- `Lufia2ResetSystem` corresponds to the reset owner at `$80:8000`. It disables IRQs, clears decimal mode, forces blanking, disables NMI/DMA/HDMA, resets stack to `$1FFF`, sets DP to zero, clears a few boot work bytes, then transfers to the boot controller. This routine does **not** clear SRAM.
- `Lufia2RunBootSequence` begins at `$80:8035`. It initializes video/runtime defaults, calls save-file validation at `$80:9037`, then checks the sound-driver signature.
- On the matching sound-signature branch, startup WRAM is cleared and runtime defaults are initialized again before startup image, sound, and RNG initialization.
- On the nonmatching-signature branch, it reinitializes runtime defaults and runs alternate sound requests/reset before entering the field system.
- The boot code probes SRAM by saving the byte at `$70:0000`, writing zero there, comparing `$70:2000`, and restoring the saved byte when the mirror responds as expected. This is a memory-presence/mirroring check, not a save-slot erase.

### Limits

The C reconstruction uses bounded handoffs around waits and child routines. The listed control flow is source evidence, not proof of every asynchronous hardware timing case. The exact user-visible result of every invalid-SRAM condition has not been runtime-tested in this workspace.

## SRAM file layout and validation

### Verified static behavior

- The validator starts with selected file index 3 and decrements through index 0: four records are checked.
- The file-size bound used by read/write/checksum operations is `$0800` bytes. The buffer constant is 2048 bytes.
- The record address helper shifts the file index left by 11 bits to produce the per-file offset. The slot offsets are therefore `0x0000`, `0x0800`, `0x1000`, and `0x1800` relative to the SRAM base used by the routine.
- The checksum routine starts at record byte offset 4 and adds 16-bit words through the `$0800` bound, seeded with `$6502`. The stored 16-bit checksum is compared during validation.
- Validation checks the header high bits with mask `$F0`; invalid header/checksum paths enter the clear-file routine.
- Clearing a selected file zeroes the 2048-byte working buffer and writes `$F0` to the selected record header. The clear routine is distinct from reset boot.
- Save/load transforms data through the working buffer and the game's byte stream/key calls. The full format contract and all checksum/encryption edge cases still need ROM-backed confirmation.

The SRAM mirror probe uses addresses separated by `$2000`; this is consistent with the four 2 KiB slot offsets, but hardware behavior and unsupported configurations should remain separately tested.

### Not yet proved

- The precise semantic meaning of every header bit and how each header value is rendered in the save UI.
- Complete serialization order and the full mapping for every party/capsule/item/map field.
- Whether a specific invalid-file pattern clears only its own slot in every runtime path.
- Full compatibility across regional/patched ROMs or any SRAM replacement/mirroring edge cases.

## Desktop INI behavior

### Verified from the port source

- `src/main.c` anchors the working directory to the executable, calls `EnsureDefaultConfig("config.ini")`, then parses the file and loads visual settings.
- `EnsureDefaultConfig` only writes the built-in defaults when that path does not already exist. Existing files are not replaced by this function.
- Graphics entries include output method, visual preset, Mode 7 scale/filter, presentation rate and other renderer options. The launcher also reads audio/language/features and input settings.
- `docs/SETTINGS.md` is the user-facing settings reference. `config.ini` is separate from the SNES SRAM records.

Thus, removing the desktop `config.ini` makes the launcher create a new default configuration at the next start. That does not constitute a game save reset. Existing settings should be backed up first if a user intends to reset the launcher configuration.

## Evidence paths

- Reset/boot: `lib/lufia2-decomp/src/system/boot.c`, routines `Lufia2ResetSystem`, `Lufia2RunBootSequence`, `Lufia2ClearStartupWorkRam`.
- Save/load: `lib/lufia2-decomp/src/system/save.c`, routines `Lufia2LoadGameFile`, `Lufia2SaveGameFile`, `Lufia2ResolveSaveFileAddress`, `Lufia2SaveFileChecksum`, `Lufia2ReadGameFile`, `Lufia2WriteGameFile`, `Lufia2ClearGameFile`, and `Lufia2ValidateSaveFiles`.
- Record validation: `lib/lufia2-decomp/src/system/save_file_check.c`.
- Host configuration: `src/main.c` (`EnsureDefaultConfig`, `LoadVisualConfig`, configuration startup) and `docs/SETTINGS.md`.

No SRAM was cleared or changed, no INI file was edited, and no ROM-backed save/reset test was run.
