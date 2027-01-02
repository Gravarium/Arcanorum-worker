# Host settings, console reset, and persistence boundaries

Source inspected at root revision `8c0c315d036ce38f48c18c1c766c78c7082e180b`, especially `src/main.c`, `cmake/Lufia2LauncherFeatures.cmake`, and the pinned `snesrecomp` dependency revision `678b0656de909ffb9b762ff32dabc9e13425c811` selected by `CMakeLists.txt`.

## Confirmed host configuration flow

- At startup, `ResolveRomWithLauncher` anchors the working directory to the executable directory, calls `RtlMigrateLegacySram("lufia2")`, creates `config.ini` only if absent, sets the widescreen default, parses the file, then loads video and game feature settings. It also creates `platform.ini` only if absent and reads `[Video] VSync`.
- The source reads game/host settings including language, sound-menu fix, Frue version/enabled, achievement key/sound, Foomy feature, widescreen room visibility, and VSync. The documented `config.ini` keys also include output method, Mode 7 display/filter, refresh rate, and shader path.
- `PersistInt` and `PersistText` write individual key/value settings through `launcher_ini_kv_write`. Window resizing writes `config.ini`; fullscreen and selected graphics/feature toggles persist there too.
- `EnsureDefaultConfig` creates `config.ini` only when it is absent. `EnsureDefaultPlatformConfig` similarly creates `platform.ini` only when absent, with `[Video] VSync = 1`. The inspected host path has no command that deletes or rewrites either entire file to factory defaults on request.
- The default `[KeyMap] Reset = Ctrl+r` binding is a console reset command, not a settings reset.

## Exact first-run INI template

`EnsureDefaultConfig` returns immediately when `config.ini` already exists. If it is absent, it writes this compiled template (comments and section formatting are omitted; grouped keys follow the source order):

| Section | Key | First-run value |
| --- | --- | --- |
| General | `SkipLauncher`, `DisplayPerfInTitle`, `DisableFrameDelay` | `0`, `0`, `0` |
| Graphics | `WindowScale`, `Fullscreen`, `IgnoreAspectRatio`, `DisplayAspect`, `OutputMethod`, `LinearFiltering`, `Shader` | `3`, `0`, `0`, `4:3`, `OpenGL`, `0`, empty |
| Graphics | `VisualPreset`, `HDMode7`, `HDMode7Filter`, `HDMode7Perspective`, `HideBottomScanline`, `MotionInterpolation` | `CleanHD`, `2x`, `Off`, `On`, `On`, `Off` |
| Graphics | `PresentRate`, `PresentRateHz`, `NewRenderer`, `NoSpriteLimits`, `Widescreen` | `Guest`, `0`, `0`, `0`, `1` |
| Sound | `EnableAudio`, `AudioFreq`, `AudioChannels`, `AudioSamples` | `1`, `32040`, `2`, `512` |
| Lufia2Features | `FixSoundMenu`, `AchievementKey` | `1`, `F10` |
| GamepadMap | `EnableGamepad1`, `EnableGamepad2`, `GamepadDeadzone` | `true`, `false`, `10000` |
| KeyMap | `Reset`, `Fullscreen`, `Pause`, `PauseDimmed`, `Turbo`, `DisplayPerf`, `ToggleRenderer`, `SaveStateMenu`, `Rewind` | `Ctrl+r`, `Alt+Return`, `Shift+p`, `p`, `Tab`, `f`, `r`, `F11`, `F12` |

Other listed key-map actions are empty by default (`Load`, `Save`, `ToggleWidescreen`, `WindowBigger`, `WindowSmaller`, `VolumeUp`, `VolumeDown`); gamepad buttons are stored separately in `keybinds.ini`. `EnsureDefaultPlatformConfig` likewise leaves an existing `platform.ini` alone and creates only `[Video] VSync = 1` when absent. Several Lufia feature keys are omitted from the template and use the explicit reader fallbacks described below: language uses the language selector's default; Frue enable and Foomy default off; achievement sound defaults on; visibility uses its local fallback. Thus removing either INI while the application is closed and then starting it recreates the absent-file template, but the source does not expose a live whole-file reset action.

## Launcher Restore Defaults availability

The pinned launcher UI does include a **Restore Defaults** button and confirmation modal. The button is shown only when `launcher_model_can_restore_defaults` is true; the model sets that flag only if `RecompLauncherCGameInfo.default_settings` is non-null.

For Lufia II, `src/main.c` zero-initializes the game-info struct and assigns game metadata, config/keybind paths, and launcher capabilities, but does not assign `default_settings`. The SNES profile applied there sets platform/capability identity and also does not assign defaults. Therefore the generic Restore Defaults button is hidden for this Lufia II launcher configuration.

The build overlay `cmake/Lufia2LauncherFeatures.cmake` adds Lufia-specific reset calls after the generic `launcher_model_restore_defaults`: sound-menu fix on, default language selection, available Frue version selection, Frue/Foomy off, achievement sound on, and achievement key cleared. Those calls are present in the generated UI source, but the missing `default_settings` pointer means the UI route that would reach them is not enabled for this game-info instance.

If a launcher host did pass default settings, the generic model replaces its in-memory settings struct, and the launcher saves changed offered settings on exit. The Lufia host then persists the feature values to the `[Lufia2Features]` keys when the launcher returns (except when GUI initialization is unavailable). That is distinct from deleting and recreating the whole INI.

## Console reset is separate from INI reset

The host's reset command calls `ResetConsole`. Before that, `KeepPowerOnState` snapshots the emulated runtime after the first guest frame, because the reset entry needs an initialized HLE sound player. Reset copies current SRAM to temporary host memory, loads that power-on snapshot, and restores the SRAM bytes afterward. Thus this path resets emulated console state while retaining SRAM; it does not rewrite `config.ini` or `platform.ini`.

The game runtime's `Lufia2ResetRuntime` clears runtime bookkeeping such as startup/resume PC, frame/interrupt counters, and raster-history validity. It is installed as both the game-info initialize and hardware-reset callback. This is separate from host INI parsing and from save-file policy.

### Exact `Lufia2ResetRuntime` write set

The callback at `src/lufia2_runtime.c` writes only these static runtime fields:

| Field | Reset value | Role established by source |
| --- | --- | --- |
| `s_started` | `false` | Makes the frame adapter take its startup path again. |
| `s_resume_pc` | `$008000` (`LUFIA2_RESET_PC`) | Restarts the emulated instruction continuation at the reset entry. |
| `s_last_boundary_was_wai` | `false` | Clears the last low-level boundary classification. |
| `s_boundaries`, `s_nmis`, `s_irqs` | `0` | Clears runtime diagnostic counters. |
| `s_line_regs_valid` | `false` | Invalidates the captured per-line PPU register history. |
| `s_raster_memory_flags` | `0` | Clears the pending raster-memory-use mask. |
| `s_loaded_execution_valid`, `s_loaded_msu_valid` | `false` | Invalidates pending extension-state load results. |
| `s_loaded_ppu_ports_present` | `false` | Invalidates pending saved PPU-port state. |

The callback does not overwrite the backing `s_line_regs`, `s_line_cgram`, or `s_loaded_ppu_ports` buffers; their validity/presence flags gate their later use. It also does not clear `s_nmi_video_observer`, SRAM, CPU/PPU/APU state, or host INI files. That exact write set belongs to the callback itself: a caller such as `RtlReset` may perform additional core reset work, while the desktop Ctrl+R `ResetConsole` path loads a snapshot and does not invoke this callback. The callback declaration and its two `Lufia2GameInfo` registrations are at `src/lufia2_runtime.h` and `src/lufia2_game_info.c` in the pinned root checkout.

Evidence class: direct source write-set inspection plus a synthetic source-execution check. `lufia_snapshot_extension_test.c` applies a valid synthetic extension snapshot, observes resume PC `$28ABCD`, then calls actual `Lufia2ResetRuntime` and confirms resume PC returns to `$008000`, raster history/flags are invalidated, and emulated CPU A plus selected PPU port values remain unchanged (57 checks in the complete extension harness). This checks public observable reset effects after the apply path; it does not fault-inject every private counter/validity flag, verify every buffer read is guarded, exercise `RtlReset` end-to-end, or compare an original ROM.

When the core state generation changes, `ObserveStateGeneration` invalidates derived host presentation/UI state and may reset rewind history. That is a host cache/derived-state response, not an INI reset.

## Facts, inference, and unknowns

**Confirmed from inspected source:** the startup and per-key persistence paths, default-file creation only on absence, generic launcher Restore Defaults visibility gating, Lufia's missing `default_settings` assignment, the Lufia-specific reset hook, and the SRAM-preserving console reset path.

**Inference:** deleting `config.ini` or `platform.ini` outside the running program would cause defaults to be created on the next startup. The running Lufia host has no in-app whole-file INI reset path in the inspected source.

**Unknown / not established:** behavior against actual user `config.ini` / `platform.ini` contents (none are present in this workspace); complete SRAM migration/backup compatibility and exact initial ROM SRAM contents; and live desktop outcomes for file or snapshot failures. Controlled tests cover the local Lufia reader/default creators, key writer, generic snapshot decoder, production serializer, and the `ResetConsole` caller with a stubbed loader, but they do not inject faults into the running desktop executable or combine every production subsystem in one reset test.

Do not equate the host's Ctrl+R console reset with clearing game saves or restoring launcher settings. The source documents the config-file recreation-on-absence path; no active INI reset command is defined for this Lufia host.

## Remaining host-config verification

The generic parser, Lufia-specific read fallbacks, key-scoped write behavior, reset callback, SRAM migration, and shutdown write path are traced below and in the linked save report. Synthetic fault cases are present: the INI writer harness injects open and buffered write/close failures; the snapshot decoder harness checks header rejection and truncated chunk handling; the production serializer test checks a truncation at the PPU header; and `console_reset_production_test.c` joins the real `ResetConsole` caller to the production serializer/loader while checking SRAM preservation. That production reset harness now also injects temporary-buffer allocation failure and a missing power-on snapshot; both return through the existing “Reset unavailable” overlay without changing SRAM. These are test-local faults, not injections into the live desktop process. Behavior against actual user `config.ini` / `platform.ini` contents and live desktop faults remains unverified. The Lufia CLI's treatment of `--config` is source-mapped above. These checks do not require a game ROM; no live settings files are present in this workspace.


## Lufia-specific INI read and fallback behavior

In the desktop startup path, config.ini is created only when the file cannot be opened; an existing malformed or partial file is left in place and then read. After the generic ParseConfigFile call, Lufia applies its local visual/feature readers. ReadIniText and ReadIniBool compare section/key names case-insensitively, trim surrounding whitespace, and strip text from the first # or ; before parsing. They return the first matching key. ReadIniBool accepts 1/true/on and 0/false/off; an unknown literal, missing key, or unreadable file returns the caller-provided fallback. ReadIniText reports a match even if snprintf truncates the value to the destination buffer, so callers do not receive a truncation signal.

### Local reader edge behavior

The following details apply only to Lufia's `ReadIniText` / `ReadIniBool` helpers in `src/main.c`; they do not establish the behavior of the generic host `ParseConfigFile` parser:

- Both readers process with `fgets` into a 512-byte array, so at most 511 input bytes are handled per call. A longer physical line is split into chunks; each later chunk is independently considered as a possible section or key line. No overlong-line rejection or drain-to-newline logic is present.
- The section buffer is 64 bytes. A section name longer than its destination is truncated by `snprintf`; comparisons use the truncated string. Both helpers strip `#` and `;` starting at the first occurrence anywhere in a chunk, including inside what would otherwise be a value, then trim with C `isspace` on unsigned bytes. CR/LF and surrounding ASCII whitespace are therefore removed at the ends.
- Key search returns immediately on the first case-insensitive matching section/key pair. An empty value is still a successful text match (`out` becomes empty); boolean parsing treats it as an unrecognized literal and returns the supplied fallback. Later duplicate keys are shadowed.
- `ReadIniText` returns `false` for a null/zero-capacity output, open failure, or no match. `ReadIniBool` returns the supplied fallback on open failure, no match, or an unrecognized value. Neither helper checks `ferror` after its read loop, so an I/O error before a match is indistinguishable from end-of-file/no-match. Text output truncation still returns `true`.

These are direct source-flow observations. An injected stream test described below checks short underlying reads and mid-line errors against the actual local helpers; the generic parser remains separate.

`tools/lufia_ini_reader_harness.c`, launched by `tools/run_lufia_ini_reader_harness.py`, includes the pinned `src/main.c` so it calls the actual static reader and default-creation functions. The harness now passes 70 checks. In addition to case-insensitive lookup, first duplicate wins, `#`/`;` comment truncation, empty text success, unknown/empty boolean fallback, text-buffer truncation while still returning true, unreadable-file behavior, a POSIX directory stream that raises `ferror`, independent parsing of the second `fgets` chunk, creation of `config.ini` and `platform.ini` only when absent, preservation of existing partial files, and open-failure returns from both default creators, it reads back every one of the 46 compiled `config.ini` key/value defaults through the actual reader. A buffered `fopencookie` write-error fixture verifies both default creators return false when the final flush fails at `fclose`; this test failed against the earlier code that ignored `fclose` and now passes after both creators check it. Injected `fopencookie` reads confirm that glibc `fgets` joins successful two-byte reads; if the cookie returns `EIO` after bytes of a matching line, `fgets` returns `NULL` and `ReadIniText` reports no match. This is an observation for the tested glibc, not a portable rule. The source still has no post-loop `ferror` distinction. The harness compiles with the configured target's defines/includes and discards unrelated app sections at link time. Generic `ParseConfigFile` remains outside this harness.

The buffered default-file flush fix is preserved in [`patches/host-ini-flush-error.patch`](../patches/host-ini-flush-error.patch), because `src/main.c` belongs to the pinned upstream submodule. At the current workspace state the patch's exact change is already present in the local submodule working tree, and the INI-reader harness exercises the production functions with the `fclose` failure cases. Accordingly, `git apply --check` reports a context failure when run now because the change is already applied; do not apply it a second time. The upstream submodule has a local modification relative to its pinned commit, so the parent archive records the portable patch separately and does not claim that the upstream submodule commit itself contains the fix.

The complete Lufia-local read table below is derived from `LoadVisualConfig` and the startup calls in `src/main.c`. “Missing/invalid” means the key is absent or fails the local reader's accepted-value test; the generic host parser may separately log or process the same key first.

| File / section / key | Startup result when missing or invalid | Accepted override |
| --- | --- | --- |
| `config.ini` / `Graphics` / `OutputMethod` | Vulkan off; effective output remains the host's seeded/default output method | `Vulkan` enables the Lufia Vulkan preference only in builds compiled with Vulkan support |
| `config.ini` / `Graphics` / `VisualPreset` | `CleanHD` | `Original` selects Original; other text leaves `CleanHD` |
| `config.ini` / `Graphics` / `HDMode7` | scale 2 (`2x`) | `Lufia2HdMode7ScaleFromText(value, 2)`; invalid text also resolves to 2 |
| `config.ini` / `Graphics` / `HDMode7Filter` | off | `On` or `1` enables |
| `config.ini` / `Graphics` / `HideBottomScanline` | on | `Off` or `0` disables |
| `config.ini` / `Graphics` / `MotionInterpolation` | off | `On` or `1` enables |
| `config.ini` / `Graphics` / `PresentRate` | high refresh off | `Display` or `On` enables |
| `config.ini` / `Graphics` / `PresentRateHz` | 0 millihertz | `atof(value)` is accepted only for `0 < hz < 1000`, then rounded as `(unsigned)(hz*1000 + 0.5)`; numeric-prefix parsing is not rejected |
| `config.ini` / `Graphics` / `HDMode7Perspective` | on | `Off` or `0` disables |
| `config.ini` / `Lufia2Features` / `FixSoundMenu` | on | local boolean spellings `1/true/on` and `0/false/off` |
| `config.ini` / `Lufia2Features` / `Language` | empty/missing is passed to `Lufia2LanguageSelect`, which chooses its own default | first matching text value, then language refresh |
| `config.ini` / `Lufia2Features` / `FrueVersion` | prefer 8.2 unless 8.1 exists and 8.2 does not | exact text `8.1` requests 8.1 when available; the availability check still gates the choice |
| `config.ini` / `Lufia2Features` / `FrueLufia` | off, and forced off when neither FRUE version is available | local boolean spellings; enabled only if 8.1 or 8.2 data is available |
| `config.ini` / `Lufia2Features` / `AchievementKey` | `NULL` is passed to the achievement-key setter | first matching text value |
| `config.ini` / `Lufia2Features` / `AchievementSound` | on | local boolean spellings |
| `config.ini` / `Lufia2Features` / `WrathOfFoomy` | off | local boolean spellings |
| `config.ini` / `Lufia2Features` / `WidescreenRoomVisibility` | `NULL` is passed to the visibility-config reader | first matching text value |
| `platform.ini` / `Video` / `VSync` | on | local boolean spellings |

This closes the Lufia-local key/default inventory, not all generic host-parser conversions. Representative generic-parser narrowing, invalid-value retention, include-order and missing-file seeded-default behavior now have a local fixture; untested per-key conversions and injected read/write/snapshot failure outcomes remain separate open work.


## Generic launcher parser boundary

The parser behavior is source-mapped in the pinned `snesrecomp` dependency at `runner/src/desktop/mmx_config.c` and `runner/src/util.c` (revision `678b0656de909ffb9b762ff32dabc9e13425c811`), plus the root project's generated overlay in `cmake/Lufia2ConfigOverlay.cmake`. This parser runs before Lufia's local `LoadVisualConfig` and feature reads.

- The generic `ParseConfigFile(filename)` API seeds host defaults and parses the filename its caller supplies; its comment says the default is `config.ini` next to the executable or whatever `--config` said, and that the old `config.user.ini` layer is gone. This is the generic runner contract, not Lufia's actual CLI behavior: Lufia's `src/main.c` calls `ParseConfigFile("config.ini")` directly and its `ResolveRomWithLauncher` recognizes `--launcher`, `--help`/`-h`, and the first non-switch positional ROM path only.
- The pinned dependency parser by itself recognizes `[Video]` and `[Emulation]` as host-owned sections, but not `[Lufia2Features]`. The Lufia CMake overlay patches the generated parser to accept `[Lufia2Features]` as host-owned, so the built Lufia executable does not emit an invalid-section warning for it; the generic pass ignores its values and Lufia's later local readers process them.
- Readable files are parsed line by line. A malformed key/value or an invalid value logs an error and parsing continues; the file-level call still reports success. Missing/unreadable files warn but retain the seeded host defaults. Thus a partly malformed existing file is neither wholesale-reset nor wholly rejected.
- The pinned utility reader loads the complete file into a NUL-terminated buffer. Its line helper strips `#` comments only (not `;`), leading spaces/tabs, and trailing spaces/tabs/CR. Key/value splitting uses the first `=` and trims spaces/tabs around the key and before the value. The generic parser is therefore not line-buffer-limited like Lufia's local `fgets` readers.
- Invalid section headers log a warning and cause their following keys to be skipped until the next section header. Lines outside a section and lines without `=` log diagnostics and are skipped. Invalid values generally leave the seeded or earlier value as-is, but conversion is key-specific: some numeric fields accept `strtol`/`atoi` results, narrow or clamp them, and some text fields have explicit fallback behavior. A later valid duplicate assignment overwrites an earlier one in the global host config.
- `!include` is resolved relative to the including file, parsed immediately in place, and limited to nesting depth 10. Consequently, later valid assignments overwrite earlier ones, including assignments from an include when the parent file has a later duplicate key. Unknown/invalid sections do not contribute values.
- A `ReadWholeFile` short read or allocation failure calls the runner's fatal `Die` path rather than returning a recoverable parse error. There is no transaction/rollback of earlier config assignments if a later line is malformed. These failure paths were source-inspected, not injected.
- The generic boolean parser accepts exactly case-insensitive `0/1`, `false/true`, `no/yes`, and `off/on`; trailing characters make the value invalid. Invalid booleans leave the pre-seeded or previously assigned value intact. This differs from Lufia's local boolean reader, which accepts only `1/true/on` and `0/false/off` and returns the Lufia caller's explicit fallback on an invalid literal.
- The pinned dependency's `tests/host/config_roundtrip_test.c` was run against the active Lufia-generated `mmx_config.c.o` by `tools/run_generic_config_roundtrip.py`. Its round-trip coverage passes for fullscreen modes, per-player input sources, VSync legacy and adaptive values, a bare config, display aspect/shader, and rewind opt-in behavior. This checks the generic parser/writer with the Lufia generated overlay. It does not test the local `ReadIniText`/`ReadIniBool` functions or expose an INI reset action.
- The same runner now builds `tools/generic_config_semantics_test.c` against that active parser object and the pinned `util.c`. Its 37 checks confirm representative conversion details: negative `Volume` clamps to zero; malformed `AudioFreq` uses `strtol`'s zero result; `AudioChannels`, `AudioSamples`, `Fullscreen`, and `WindowScale` narrow through their declared integer widths; unknown `OutputMethod` selects SDL; an invalid duplicate boolean retains the preceding valid value; nonzero `Autosave` becomes true; signed `RunAhead` is retained; an invalid `SkipLauncher` retains the seeded false default; parent values after an inline include override the included value; and a missing-file parse seeds the listed host defaults. It also verifies that `ParseConfigFile` does not clear unseeded `fullscreen` or `frame_blend` fields on a repeated call; it seeds selected host defaults rather than zeroing the entire `Config`. This is not a separate reset-to-defaults API. The expected parser diagnostics for intentionally invalid keys and the missing-file fixture are not test failures. This is a representative conversion matrix, not an exhaustive sweep of every key or numeric boundary.
- In Lufia's source path, both the generic parser and Lufia's local visual/feature readers are called with literal `config.ini`. The Lufia argument loop does not accept `--config`: `game --config other.ini` skips the switch but treats `other.ini` as the positional ROM path; `game --config=other.ini` skips that switch and still uses `config.ini`. The documented generic runner flag therefore does not select an alternate INI for this Lufia entrypoint. These are distinct readers of the same fixed file: the generic host parser applies recognized host keys in file order; the Lufia reader later searches for the first matching local key. Do not treat duplicate-key precedence as uniform across the entire INI schema.

**Evidence class:** source behavior is confirmed at the pinned revisions. A headless host startup also confirmed that `[Lufia2Features]` is accepted without an invalid-section diagnostic. Its generated default config produced five generic-parser warnings for `HDMode7Filter`, `HideBottomScanline`, `MotionInterpolation`, `PresentRate`, and `PresentRateHz`: the overlay only whitelists `VisualPreset`, `HDMode7`, and `HDMode7Perspective` in the generic `[Graphics]` parser, while Lufia's subsequent local reader consumes all five warned keys. The UI could not create an OpenGL window under SDL's dummy video driver, no ROM was mounted, and no gameplay/reset behavior was exercised.


## INI write-side behavior and limits

The Lufia launcher persists feature values via `launcher_ini_kv_write` from the pinned `recomp-ui` revision `b36636d4baf3c166c89f1ce91f16f9b248ca287b`; the general runner uses `WriteConfigFile` from pinned `snesrecomp` `678b0656de909ffb9b762ff32dabc9e13425c811`.

- Lufia feature writes are key-scoped: the helper reads the file into memory, edits the first active matching key in the first matching section (or the first matching commented placeholder if there is no active key), or inserts the key/section if absent. Matching of section/key names is case-insensitive. It preserves unrelated lines as it reconstructs the file; blank lines and comments survive, but emitted lines are normalized to LF with a trailing LF. If a section or active key is duplicated, only the first matching section and first active key there are changed; later duplicates remain. Lufia's local read path also returns the first matching key, so later key duplicates remain stale but shadowed.
- The helper opens the target with `wb` and rewrites the reconstructed content directly. Its API returns `void`, and the caller does not receive a write/close error. The source does not show temp-file/rename atomic replacement for this operation. Allocation failures are not checked before subsequent use, and partial-write/close failures are ignored; do not claim crash-safe persistence. If input-file open fails, the helper treats it as an absent/empty file and proceeds to create a section, so read errors are not distinguished from nonexistence.
- Generic `WriteConfigFile` similarly reconstructs config.ini directly with `wb`, replacing selected first matching host keys and preserving unrelated lines/sections, then appending missing managed keys. Its file-open failure logs a warning, but write/close results are not checked. Lufia `[Lufia2Features]` entries are outside its managed key list and pass through untouched.
- `PersistInt`/`PersistText` call the Lufia helper at selected UI changes; the launcher-return path writes its feature settings when the launcher result is not `UNAVAILABLE`. GUI-unavailable fallback does not run that feature-write block.

**Evidence class:** confirmed source behavior and error-reporting limits. The local seven-check harness at `tools/lufia_ini_writer_harness.c` includes the pinned `launcher_ini.inc` implementation and verifies first-section/key selection, duplicate preservation, commented-placeholder fallback, active-key preference, LF reconstruction, and missing key/section insertion. It additionally wraps the output `fopen`/`fclose` calls: an injected output-open failure and a buffered `fopencookie` ENOSPC write failure both reach the helper, and the cookie confirms `fclose` returns failure, while the void helper itself returns without exposing either result. These are controlled libc fixtures, not failures injected into the desktop executable or live Lufia settings.

The pinned `recomp-ui` revision also contains `tests/launcher_settings_test.c`, an integration fixture for settings persistence across Quit, Play, Relaunch and fresh-open paths, including unrelated-value preservation and profile-specific fields. It was configured separately with `BUILD_TESTING=ON`; the declared `recomp-ui-launcher-settings-test` target compiles but its link fails because the target omits definitions of `recomp_camera_begin` and `recomp_camera_resolve`. The already compiled test objects were then linked with temporary no-op definitions of those camera callbacks and the configured SDL3 library; the scripted-backend settings test passed (`launcher settings persistence: PASS`). This manual run tests the launcher's settings C API and INI persistence; it does not validate camera behavior or a real desktop window, and it is not registered in the Lufia root CTest suite.

## Reset snapshot callback and failure boundary

The host baseline is captured by `KeepPowerOnState` from the first completed guest frame (`frame_counter == 0` and state generation zero), not directly from the reset vector. The source comment gives the reason: `RtlReset` needs the HLE sound player initialized, and by that first frame the guest has not yet read input or saves. The capture is `RtlSaveSnapshotToMemory` into a 1 MiB temporary allocation; a zero return discards the allocation and leaves no usable baseline.

`ResetConsole` first copies the current `g_sram` bytes, then calls `RtlLoadSnapshotFromMemory` with that captured baseline, and copies the SRAM bytes back regardless of the snapshot-load result. On success, the runner stops mod audio delivery, resets widescreen OAM history, calls the game's `on_state_loaded` callback, and increments state generation. Lufia's callback is `Lufia2ApplyExecutionState`, which validates the extra Lufia state, reapplies execution/MSU/APU-clock state, and can set `g_fail` if required extension state is missing or incompatible. The desktop loop then observes the changed generation and invalidates derived presentation/game UI caches and rewind history.

This snapshot-load path does **not** call the runner's `hardware_reset` callback; that callback belongs to `RtlReset`. Therefore Lufia's `Lufia2ResetRuntime` hardware-reset hook is not the reset action used by the configured Ctrl+R command. Config files are not part of this snapshot/SRAM copy path. Game SRAM is retained byte-for-byte across a successful reset.

Failure boundary: if the saved snapshot cannot be loaded, `ResetConsole` only logs an error and still restores SRAM. `RtlLoadSnapshotFromMemory` rejects null/short headers and invalid/unsupported versions before calling the serializer, so those failures occur before guest-state mutation. Once the header is accepted, it gives the remaining bytes to a non-transactional `MemorySli` and calls `snes_saveload` in CPU, APU, DMA, PPU, cartridge, then remaining guest-state/RAM order. Each SLI copy is all-or-nothing for that requested chunk; a short chunk sets a sticky error, and later SLI calls do no copies. If truncation occurs after earlier chunks loaded, those earlier core fields remain changed while later ones remain old. The loader then skips the game `state_load_extra` callback when the SLI has errored, returns false before `on_state_loaded` and generation increment, and does not roll the already copied core fields back. `ResetConsole` nevertheless restores SRAM. Thus corrupt/truncated accepted-version snapshots can leave a hybrid core state; the host caller does not set `g_fail` for this false return. The source harness injects a false return from a stubbed loader and confirms SRAM restoration only; it does not exercise the real decoder or verify a particular truncation boundary.

Evidence: Lufia `src/main.c` (`KeepPowerOnState`, `ResetConsole`, `HandleHostCommand`, `ObserveStateGeneration`), `src/lufia2_game_info.c`, and `src/lufia2_runtime.c` at the pinned root commit; runner `runner/src/common_rtl.c` at pinned `snesrecomp` revision `678b0656de909ffb9b762ff32dabc9e13425c811`. This is source tracing only; no ROM or live reset was used.

## Fault-injection test seam inventory

The pinned platform CMake test block is guarded by `SNESRECOMP_PLATFORM_BUILD_TESTS`, which defaults off. Its registered smoke tests cover runtime policy, ROM verification, margin packing, presentation, VSync, presentation timing/continuity, and Mode 7; none names config-file writes, SRAM migration, snapshot load, or `ResetConsole`. The pinned generic `recomp-ui` dependency separately defines `recomp-ui-launcher-settings-test` in its CMake test block. That test includes the real `launcher_ini.inc` and gives normal-path fixture coverage for launcher settings writes, but it does not exercise Lufia's INI reset policy or injected file failures. It is not present in the current configured build tree because platform tests are disabled. The root `Lufia2Recomp` target has no registered host-reset test. `ResetConsole` is a `static` function in `src/main.c` that reads process globals (`g_sram`, `g_sram_size`, and the saved power-on snapshot) and directly calls the runner snapshot loader. There is no injected snapshot-loader or file-I/O callback at this boundary in the pinned source.

The source therefore supports the normal-path and return-failure control-flow conclusions above. The caller harness wraps allocation and joins the actual production reset caller, snapshot loader and SNES serializer without changing production source. `tools/snapshot_decoder_test.c`, run by `tools/run_snapshot_decoder_test.py`, separately includes the actual pinned runner `common_rtl.c` and calls `RtlLoadSnapshotFromMemory` directly. Its synthetic serializer emits three controlled four-byte core chunks; 19 checks exercise header rejection, chunk atomicity, sticky truncation, game-extension gating, post-load order and the complete return path. No failure injection was attempted against the desktop executable. SRAM helper failure checks are now present: the pinned dependency test injects temp-open failure in `RtlTryWriteSram`, and `tools/run_host_sram_write_failure_test.py` extracts actual pinned `RtlWriteSram` and verifies it ignores a backup-rename failure before overwriting the current file. The same test routes the current path to `/dev/full` with the backup obstruction intact; a write/close failure is observed in an independent probe, while `RtlWriteSram` leaves the symlink and reports no failure. These do not fault-inject `ResetConsole` or the full desktop shutdown caller.

`tools/console_reset_test.c`, run by `tools/run_console_reset_test.py`, includes the pinned `main.c` and calls its actual static `ResetConsole` with a synthetic SRAM buffer, baseline bytes, and local snapshot/overlay stubs. Eight assertions cover successful load and forwarded snapshot arguments, byte-for-byte SRAM restoration after both success and a false loader result, missing baseline, and injected temporary-buffer allocation failure. This proves caller control flow only. Together with the direct loader harness above, it still does not cover real SNES serializer field ordering/data, Lufia extension bytes, UI rendering, or live Ctrl+R behavior.

The separate `tools/snapshot_production_serializer_test.c` fixture now links `RtlLoadSnapshotFromMemory` and the pinned production CPU/APU/DSP/SPC/DMA/PPU/cart/joypad/SNES serializer sources. Its 59 checks exercise versions 6–9 and round-trip synthetic core state. They confirm v7 adds exactly seven bytes, v8 adds exactly the serialized joypad module blob, and v9 adds no further bytes for a cart without SuperFX. The test also constructs old v6/v7 wire layouts with 216-byte DMA and 40-byte SNES tails; the actual compatibility branches load the tested CPU/DMA/tail fields and continue through PPU, cart and RAM. The legacy 4-byte multiply/divide copies fit within the current `Snes` object (explicitly guarded by the test), and the synthetic raw member mapping is checked; historical semantics are still unverified. Another case truncates exactly at the emitted PPU header: CPU/APU/DMA chunks are already loaded, the failing PPU and later cart/RAM chunks remain unchanged, and post-load reconciliation is skipped. Optional cartridge coprocessor serializer symbols are test-local no-op stubs with all coprocessor pointers null. The fixture does not include Lufia `state_load_extra`, the host `ResetConsole` caller, retail ROM bytes, or live desktop behavior.

## Lufia game-specific snapshot extension

The Lufia game-info sets `minimum_state_version = 9`. The runner's generic decoder accepts versions 6–9, but this Lufia host rejects v6–v8 before it calls the SNES serializer or the Lufia extension callback. The v6/v7 compatibility harness above therefore validates generic core wire handling with a fixture game-info minimum of 6; it does not imply those versions load in the configured Lufia app.

At version 9, `Lufia2SaveExecutionState` appends these records in order after the SNES core and before snapshot completion:

| Order | Record | Source-defined size / bounds | Load behavior |
| --- | --- | --- | --- |
| 1 | Runner execution residue | A 4-byte size followed by `sizeof(RtlRollbackResidue)` bytes; a further 8-byte CX4 master-clock field only if `cart->cx4` is non-null. The residue itself is a raw ABI-dependent struct. | Requires the stored size to equal the current struct size and validates its magic/version. |
| 2 | MSU state | 16 bytes: magic/version, song, loading song, two booleans, two reserved bytes. | Consumes 16 bytes; validity is only magic and version. Reserved/boolean ranges are not checked. |
| 3 | Native SPC scheduler | A 32-byte header in the current x86-64 build, then 8 bytes per queued access; the queue is capped at 8192 entries. | Checks magic/version, queue count and step count, then consumes each queue item and rebases its due time on the restored APU cycle count. The runtime callback does not combine this helper's boolean result into its execution-valid flag. |
| 4 | APU frame clock | 48 bytes. | A matching magic requires version 1, zero reserved field and `extended` in 0..1. A missing magic is treated as a legacy fixed-frame-clock state and consumes no bytes. |
| 5 | PPU port latches | 48 bytes. | Missing magic is accepted without consuming a chunk. Present data requires version 1, bounded mode/increment/boolean fields and zero reserved bytes. |
| 6 | Movie mark | 24 bytes: magic/version and two 64-bit values. | Invalid or absent data resets the loaded mark to zero and consumes no bytes. |
| 7 | Achievements progress (compiled in this configured build) | Optional 48-byte header plus 1..256 KiB progress bytes. | Save omits it when the client is unloaded, size is zero/too large, or serialization fails. Load validates magic and size, peeks the payload before consuming either block, and defers account/game/hash validation and restore until apply. |

The always-written Lufia records after the runner residue total 168 fixed bytes before the variable native-SPC queue; achievements add their optional header and payload. Consequently the exact total extension length depends on the live SPC queue, achievements client/progress, and whether a CX4 clock is present. This is derived from source layouts and the current build flags, not measured from a real Lufia snapshot.

`Lufia2LoadExecutionState` invokes the sub-loaders in this same order. APU-clock and PPU-port validation failures are folded into `s_loaded_execution_valid`; MSU validity is tracked separately. `Lufia2ApplyExecutionState` sets `g_fail` and refuses the host resume when either runner execution residue or MSU state is invalid. The native-SPC helper return and movie-mark presence do not gate that decision; achievements are applied only when execution and MSU validity both hold. A truncated stream still relies on the outer `MemorySli` sticky error to stop subsequent reads. The 54-check callback harness links the actual runner `RtlSaveExecutionState`/`RtlLoadExecutionState`/`RtlApplyExecutionState`, MSU, native-SPC, and APU-clock state serializers, plus actual PPU-port and movie-mark code. It verifies RBRS v6 residue size/magic/version, rejected size/magic/version inputs, restores CPU registers while retaining the live host RAM pointer, round-trips a one-entry synthetic SPC access queue with due time relative to `Apu.cycles`, rejects SPC step counts above 6 and queue counts above 8192 before payload reads, and checks APU clock staging/apply and invalid header fields. A legacy fixture removes the 48-byte APU clock record and confirms the following PPU record remains aligned, applies correctly, and switches extended timing off without overwriting the current clock values. Achievement payload services remain synthetic; authored queue contents and live extension bytes remain unverified. Peripheral reconciliation calls reached from runner apply are test fixtures, not production hardware execution.

Evidence: `lib/snesrecomp-platform/CMakeLists.txt` test option and registered test names, `src/main.c` static reset function, and the pinned dependency call surface. The real `MemorySli` behavior is now source-executed with synthetic serializer calls; the corresponding outcomes for the production SNES serializer and original Lufia state remain unverified.

### Production serializer order and version gates (source trace)

The dependency's real `snes_saveload` (`runner/src/snes/snes.c`) requests data in this order: CPU, APU, DMA, PPU, cartridge, the `Snes` tail beginning at `hPos`, 128 KiB SNES RAM, the four-byte RAM address, then version-gated joypad fields. Version 7 and later add seven bytes of two-pad strobe/index/latched state; version 8 and later also serialize the joypad module's state blob. The public loader accepts versions 6–9. Version 9 additionally permits cart-specific SuperFX state when the active cartridge has that coprocessor; cartridge serialization can also depend on the loaded cart's SRAM/coprocessor configuration.

The current DMA wire chunk is 222 bytes; an older 216-byte DMA layout is accepted for versions 6–7 only when the bytes at the corresponding offset identify the following PPU header (`PPU0` plus the expected PPU payload size). In that legacy branch the 40-byte SNES tail is decoded field-by-field. Otherwise the current raw `Snes` tail is statically pinned to 96 bytes. Formats 4–5 are rejected by the public loader, so the serializer's explanatory legacy branch for them is unreachable through this load API.

These facts establish the production call order and compatibility branches, but not absolute offsets for the CPU/APU/PPU/cart chunks: several sizes are struct ranges or depend on active cartridge state. They also do not establish that every chunk is independently transactional; only the `MemorySli` request boundary is all-or-nothing. No live production snapshot was decoded in this audit. The separate 19-check core-decoder harness still uses its synthetic serializer, so it proves decoder behavior, not that the production serializer's fields survive truncation at these exact boundaries.

Evidence: pinned dependency `runner/src/snes/snes.c` (`snes_saveload`), `dma.c` (`dma_saveload`), `joypad.c` (`joypad_saveload`), and `common_rtl.c` (`RtlLoadSnapshotFromMemory`, `MemorySli`).

## Reset action effect matrix

| Action | `config.ini` / `platform.ini` | Game SRAM | Emulated console state |
| --- | --- | --- | --- |
| Normal startup | Reads both files; creates either only when absent | Loads/migrates host SRAM through the runner path | Starts from the normal power-on path |
| Launcher “Restore Defaults” | Generic UI route is unavailable for this Lufia game-info because `default_settings` is not assigned; the overlay's Lufia reset calls are therefore not reachable from the button | No erase effect is established | No console-reset effect is established |
| Ctrl+R (`kKeys_Reset`) | No INI reads/writes in `ResetConsole` | Copies current SRAM out and restores it byte-for-byte after snapshot load | Loads the first-frame power-on snapshot; calls `on_state_loaded` on success |
| In-game confirmed save erase | No INI path in the erase handler | Zeros `$700000..$701FFF`, then validates all four slots; each zero checksum mismatch leaves header `$F0` | Returns through menu teardown and wait path |

This matrix is limited to the inspected call paths. External deletion of an INI file is not an in-program reset operation; on a later startup the default-file creation path may recreate an absent file.

## Fresh targeted verification — 2027-01-02

Re-ran the persistence-specific fixtures from the current checkout:

| Runner | Result | Scope |
| --- | --- | --- |
| `run_lufia_ini_reader_harness.py` | 70 passed | Actual local read/default-create helpers, edge values and buffered read/write failures. |
| `run_lufia_ini_writer_harness.py` | 7 passed | Key-scoped writes, duplicate/comment behavior and injected open/close errors. |
| `run_generic_config_roundtrip.py` | generic round-trip passed; 37 semantic checks passed | Pinned generic parser/writer and representative conversions; expected diagnostics come from intentionally invalid fixture values. |
| `run_console_reset_production_test.py` | 9 passed | Actual `ResetConsole`, production snapshot loader/serializer, SRAM preservation, and partial-load failure boundary. The expected reset error line comes from the injected failed-load case. |
| `run_snapshot_production_serializer_test.py` | 59 passed | Synthetic version 6–9 production serializer cases, including legacy layouts and truncation. |
| `run_lufia_snapshot_extension_test.py` | 57 passed | Runtime reset and Lufia snapshot-extension hooks; expected refusal logs come from incompatible synthetic states. |
| `run_host_sram_write_failure_test.py` | passed | Backup-rename and `/dev/full` failure behavior of the host SRAM writer. |

These are source-level fixtures, not a live desktop session or user-provided INI/SRAM data. The nested pinned checkout has a pre-existing uncommitted `src/main.c` change that makes the two default INI creators check `fclose`; its exact patch remains archived at `research/preserved-local-main-config-close-check.patch`. The runs involving those default creators reflect that working-tree file. No change was made to the nested checkout in this continuation.
