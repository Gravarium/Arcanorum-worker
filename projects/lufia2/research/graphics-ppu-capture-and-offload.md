# Graphics PPU capture and offload

Source inspected at root revision `8c0c315d036ce38f48c18c1c766c78c7082e180b`, notably `src/lufia2_ppu_capture.c`, `src/lufia2_ppu_offload.c`, `cmake/Lufia2PpuOffload.cmake`, and `scripts/runtime_ppu_offload.py`.

## Confirmed source behavior

### Frame capture

`Lufia2CapturePpuFrame` walks all visible scanlines and reads the per-line register snapshot supplied by `Lufia2LineRegisters(y)`. It groups consecutive lines into raster bands only when the captured register state and layout are identical. The band model carries mode/priority, brightness and forced blank, main/sub enables and windows, color math/fixed color, BG tilemap/character addresses, scroll, size/tile geometry, and per-layer layout margins/elastic segments.

The frozen frame capture also refers to PPU VRAM, CGRAM, OAM and high OAM, records optional per-line CGRAM history, and includes canvas/layout metadata. Static assertions check that the portable register offsets and OAM table sizes match the pinned PPU structure. The source comments explain that line-dependent register history is needed because HDMA can vary state by scanline.

This is a renderer input snapshot. It does not by itself establish the meaning or completeness of the original game assets, nor does a capture prove that a particular presenter rendered it pixel-identically.

### Raster-history validity and consumers

`Lufia2DrawPpuFrame` owns the per-line capture. In the native PPU-timeline build it passes the 225-row register buffer to `Lufia2PpuTimelineDraw` and stores that call's Boolean result in `s_line_regs_valid`. In the fallback build it copies registers before each `ppu_runLine` for lines 0 through 224, drives HDMA for those rows, and sets validity true only after the loop completes. `Lufia2LineRegisters(y)` exposes row `y+1` for `0 <= y < 224`; it does not itself check the validity flag. `Lufia2PpuRasterHistory` returns rows beginning at row 1 and the fixed row stride, while its Boolean return carries validity.

Both `Lufia2ResetRuntime` and the successful state-load application path clear `s_line_regs_valid` and reset raster-memory flags. They invalidate the host's derived raster cache without clearing the backing line buffers; a later successful draw repopulates/validates the history.

`Lufia2CapturePpuRasterEffects` checks that validity, a non-null row base, a stride at least `PPU_SAVESTATE_REGS_SIZE`, BG index below 4, non-null output arrays, and `line_count <= 224` before copying each row's BG scroll pair and mosaic byte. Its output row 0 therefore corresponds to the captured visible line 1, matching the `Lufia2LineRegisters(y)` offset. `ObserveHandoffRaster` calls this after `Lufia2DrawPpuFrame` and drops the observation on failure. Intro `StaticBackdropLines` instead falls back to all 224 lines when capture fails; `Lufia2IntroWidescreenObserve` records zero usable lines on failure. These are host-side consumer policies around emulated raster state, not game mechanics.

`tools/ppu_raster_history_harness.c` source-includes the real capture helper and uses controlled row data. Its runner checks exact BG2 scroll/mosaic extraction and rejection for invalid history, null rows, BG index 4, each null output, line count 225, and a stride one byte shorter than the register block; reject cases preserve output sentinels. This does not exercise the native-timeline producer, caller-specific fallback behavior, runtime timing, or visual parity.

### Offload eligibility and fallback

`Lufia2PpuOffloadBegin` first checks the caller's eligibility and the recorded renderer policy. It then checks presenter capabilities and rendering mode (the path admits forced blank or supported mode 1/mode 7), canvas bounds, required renderer flags, and pending raster memory flags. It detaches previous presenter jobs, copies the PPU state needed for the reference path, prepares elastic layout state, and begins line recording only after those checks pass.

At end capture, `Lufia2PpuOffloadEndCapture` requires all visible lines to have been recorded and a valid portable capture. It freezes the capture into a frame/job payload. Menu and indexed-object paths can build additional presenter-specific data. Any failed eligibility or incomplete capture returns no offload frame, leaving caller-side native/serial rendering available.

### Generated PPU integration

`lufia2_add_ppu_offload` requires exactly one current PPU source, runs `runtime_ppu_offload.py` to create a generated PPU source, and verifies HDMA ownership APIs in the pinned core before defining the native timeline integration.

The script inserts a line hook before the normal `PpuDrawWholeLine` boundary. If the offload recorder accepts a line it returns early from the pixel renderer; otherwise the original draw call remains. It also inserts a PPU-write hook while recording so the offload layer can handle memory-write ownership. The script checks anchors and fails if source shape is ambiguous. It also patches deferred sprite-row work.

## Port behavior versus original game behavior

Widescreen margins, elastic layout, presenter capability selection, GPU/indexed/primitive jobs, and the serial fallback are host-port and renderer implementation concerns. They should not be described as original Lufia II mechanics. The PPU register history and VRAM/CGRAM/OAM values are emulated SNES rendering state; original game content still depends on ROM data and the execution that populates that state.

## Unknowns / validation gaps

- No ROM is present in the current workspace, so original graphics tables, tile/map payloads, and ROM checksums were not inspected here.
- The source path establishes capture/offload decisions but not complete support for every PPU mode or every original raster effect. The explicit supported-mode checks are bounded to the path above.
- No current visual differential was run against a known-good emulator capture in this continuation.
- Historical build/test evidence is listed separately in [SOURCE_BASIS.md](../SOURCE_BASIS.md); it is not evidence of full-game rendering equivalence.

## Useful next checks

1. With the exact ROM mounted, record its SHA-256 and capture representative title, map, battle, menu, and Ancient Cave frames from an independent reference emulator.
2. Compare per-line registers, VRAM/CGRAM/OAM, and final pixels separately so host layout changes are not mistaken for original game behavior.
3. Exercise rejection/fallback boundaries for unsupported modes, missing raster history, and mid-frame memory changes.
4. Add or restore a reproducible test harness around these boundaries before claiming parity.
