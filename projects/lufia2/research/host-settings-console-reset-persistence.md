# Host settings, console reset, and persistence boundaries

Source inspected at root revision `8c0c315d036ce38f48c18c1c766c78c7082e180b`, especially `docs/SETTINGS.md`, `src/main.c`, `src/lufia2_runtime.c`, and `src/lufia2_game_info.c`.

## Confirmed host configuration flow

- At startup, `ResolveRomWithLauncher` anchors the working directory to the executable directory, calls `RtlMigrateLegacySram("lufia2")`, creates `config.ini` only if absent, sets the widescreen default, parses the file, then loads video and game feature settings. It also creates `platform.ini` only if absent and reads `[Video] VSync`.
- The source reads game/host settings including language, sound-menu fix, Frue version/enabled, achievement key/sound, Foomy feature, widescreen room visibility, and VSync. The documented `config.ini` keys also include output method, Mode 7 display/filter, refresh rate, and shader path.
- `PersistInt` and `PersistText` write individual key/value settings through `launcher_ini_kv_write`. Window resizing writes `config.ini`; fullscreen and selected graphics/feature toggles persist there too.
- The settings documentation describes launcher configuration plus `config.ini` and build options. It does not document a reset-to-defaults UI action.

## Console reset is separate from INI reset

The host's reset command calls `ResetConsole`. Before that, `KeepPowerOnState` snapshots the emulated runtime after the first guest frame, because the reset entry needs an initialized HLE sound player. Reset copies current SRAM to temporary host memory, loads that power-on snapshot, and restores the SRAM bytes afterward. Thus this path resets emulated console state while retaining SRAM; it does not rewrite `config.ini` or `platform.ini`.

The game runtime's `Lufia2ResetRuntime` clears runtime bookkeeping such as startup/resume PC, frame/interrupt counters, and raster-history validity. It is installed as both the game-info initialize and hardware-reset callback. This is separate from host INI parsing and from save-file policy.

When the core state generation changes, `ObserveStateGeneration` invalidates derived host presentation/UI state and may reset rewind history. That is a host cache/derived-state response, not an INI reset.

## Facts, inference, and unknowns

**Confirmed from inspected source:** the above call order, the default-file creation behavior, the settings reads/persist writes, and the SRAM-preserving console reset path.

**Inference:** missing config files receive defaults, while an existing file is parsed and retained. The inspected call sites do not show a whole-file reset operation.

**Unknown / not established:** all fallback values and malformed-file behavior inside the underlying INI parser; the complete SRAM migration/backup policy; game save slot serialization and compatibility; whether another launcher screen exposes a separate reset-settings action; and exact initial ROM SRAM contents for the supplied user's ROM.

Do not equate the host's F-key/console reset with clearing game saves or restoring launcher settings. A true INI reset would require an explicit settings reset implementation or manual file removal, neither of which should be invented as original game behavior.

## Next verification

Inspect `host_boot_desktop.c` and launcher settings UI for a settings-reset control; map the exact SRAM migration/save/load paths; then test those paths using an authorized ROM/save fixture and record hashes before/after each operation.
