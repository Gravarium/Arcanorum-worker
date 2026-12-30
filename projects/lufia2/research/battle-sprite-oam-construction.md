# Battle sprite OAM construction

## Scope and evidence

This report follows game-side battle sprite-list construction and OAM assembly in the pinned `Lufia2Decomp` source. It complements [the PPU capture/offload report](graphics-ppu-capture-and-offload.md), which covers the host renderer input path. It does not claim that the original sprite graphics, animation tables, or final pixels are available in this workspace.

Inspected source:

- `lib/lufia2-decomp/src/battle/battle_setup_internal.c`
- `lib/lufia2-decomp/src/battle/battle_monster_oam.c`
- `lib/lufia2-decomp/src/battle/battle_sprite_build.c`

The exact pinned revisions and missing-ROM limitation are recorded in [SOURCE_BASIS.md](../SOURCE_BASIS.md). This was a source-only trace; no ROM, emulator, build, or visual comparison was used.

## Confirmed path

`BattleFinalizeSetup` calls display setup and status-marker synchronization, then calls `BattleBuildSprites` before setting `BATTLE_SPRITE_REBUILD_REQUEST` to `$FF`. The game-side build routine is `$81:B5C4` (`Lufia2BattleBuildSprites`). It resets the direct-page OAM count, emits enabled groups from fixed or indirect five-byte sprite-source records, handles an additional overlay group, appends two trailing groups, applies sprite-position overlays, and returns with the build mode byte `$40` stored at direct-page `$72`.

The shared append helper `$81:B705` reads a byte count of five-byte source records and produces four-byte OAM entries. It packs four source attributes into one high-OAM byte when alignment permits; otherwise it appends a single entry and merges its two attribute bits into the existing packed byte. Its count and source cursors advance by four records or one record accordingly. This describes layout and packing, not the meaning of each source-record field beyond the fields directly used by this helper.

The actor-record path `$81:8E92` scans 64 records from `$7E:54B7` to `$7E:5FF7` at stride `$2D`. It visits an actor only when its present byte at `+0` and visible byte at `+$26` are nonzero. `$81:8EEA` derives a list selector from the actor kind byte at `+$29`, folds the large-sprite byte at `+$2A` into the screen bounds, and computes corners from base position (`+$1B/+1D`) plus offsets (`+$1F/+21`). The code stores left/top coordinates and rejects an entry when the far X or Y corner is negative or reaches the exclusive limits `$0110` or `$00E0`.

For accepted entries, the writer copies the tile byte at `+$27`; combines kind, palette (`+$28`) and priority (`+$2B`) into the low OAM attribute byte; and incorporates the large-sprite value into the packed high-OAM size bit. Kind zero derives a four-way selector from `$7E:15AB`. The writer advances the selected list cursor by five bytes and increments its list count. After scanning, the routine publishes three totals at `$7E:15DB` onward. The source supports these exact operations; it does not name the user-facing meaning of the kind values or identify the assets those tile indices select.

## Effect actor frame and sprite-rebuild join

The battle effect engine defines its actor slots as the same `$7E:54B7` base, 64-record count, and `$2D` stride. On the actor-slot pass, a nonzero active byte gates work; the slot timer is decremented and its effect command stream runs when the timer reaches zero. Before processing an actor slot, `$81:8B08` checks its motion-target byte at `+$25`. A negative value skips the link. Otherwise that byte indexes another `$2D`-stride slot; the engine adds that linked slot's X/Y velocities (`+$1B/+1D`) to its X/Y positions (`+$1F/+21`) and writes the sums into the current slot's positions. There is no local `<64` check before the indexed record read; actual operand values and reachability are unavailable, so no out-of-range use is claimed. This confirms one source-level linked-position update path with 16-bit arithmetic; it does not identify which authored effect scripts use it.

`Lufia2BattlePlayEffect` initializes the effect state by clearing the active byte of each of the 64 actor slots. Each iteration of its outer frame loop then processes script slots first, actor slots second, and upload/render changes third. The upload path rebuilds actor sprite lists through `$81:8E92`, routes requested status/BG uploads, calls the sprite routine, and requests sprite rebuilding. The frame counter advances after the upload work; a zero active-count result ends the effect, while the source loop has a 4096-iteration guard that hands back to `$81:8A76`. The separate actor slot-step routine also sets `BATTLE_SPRITE_REBUILD_REQUEST` to `$FF`. Thus some battle effects feed live actor/OAM state before a rebuild request; exact frame cadence relative to the outer battle loop, script/table values, and visual timing remain data- and runtime-dependent.

## Separation from animation and host rendering

This path assembles positions, tile indices, palette/priority attributes, size bits, and packed OAM state from live WRAM. It does not establish how the original game updates every actor tile/position field over time, the full animation frame sequences, or the graphic data behind those tile indices. The `$15AB` rotation input is one confirmed changing selector, not evidence that all animation uses that counter.

The later PPU capture/offload code snapshots the emulated PPU state and decides whether a host renderer can consume it. Widescreen layout, indexed/primitive presenter jobs, GPU selection, and serial fallback belong to the port. They do not define the game-side actor/OAM behavior above.

## Open checks

- Exact source-record table contents and the sprites emitted by each fixed group remain data-dependent.
- The complete mapping from actor kinds and list totals to final SNES OAM/PPU transfer is not joined here.
- Animation update producers for all position/tile fields and all actor/effect frame sequences remain untraced; one linked effect-slot position path is documented above.
- ROM-backed graphics, per-line render captures, and pixel differential results are unavailable in this workspace.

