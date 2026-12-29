# Ancient Cave: generation, entry, and persistence

**Evidence base:** pinned `Cellenseres/Lufia2Decomp` revision `91041650eadc44c80801a24eca026ecf43689590`. Paths and addresses below refer to that checkout. This report is a source trace, not a ROM-data dump or runtime-equivalence claim.

## Floor entry

The floor-entry routine at `$83:9E31` branches on floor `$63` (99): that value selects the exit-destination path. Otherwise, it divides the floor number by ten to select a floor-group record and loads map/header/tile/music inputs from tables. It invokes the floor builder, increments the floor, clears object/chest/link counters, then consumes 1–32 shared RNG draws based on direct-page byte `$40 & $1F`.

**Verified from source:** entry branch, group-index calculation, builder call, counter clears, and RNG burn.
**Unknown:** exact group-table values and whether they match each region/version, since data payloads were not available in the source listing.

## Generation order and layout

`Lufia2CaveBuildFloor` clears the two 16×16 grids; builds eligible item lists; optionally places a story/scroll chest; fills chest contents; places room rectangles; merges/links rooms and deduplicates links; chooses start and stairs; may add a rare treasure room; places objects/chests; derives room shapes; builds the tile map; reads/applies tile sets and decorations; then finishes the floor.

The grid has 256 bytes. Its low six bits encode room ID and upper bits hold flags. Room placement samples row, width, and height within bounded areas. The placement loop stops when the count reaches eight, before filling that attempted rectangle, so this pass can fill at most seven rectangles. The merge phase makes eight passes; duplicate links between the same room pair are reduced to one randomly selected link.

The generated bank-`$7F` header uses:
- entrance record at `$F200`, 10 bytes;
- room-area records at `$F400`, 15 bytes each;
- room-point records at `$F600`, 8 bytes each;
- object records at `$F800`, 4 bytes each;
- `$FF` terminators for variable lists.

These are structures produced by code; complete per-floor payload and all final values are not reconstructed here.

## Items, objects, and randomness

Eligible cave item lists are built from field-usable items after exclusion checks. Below floor 60, the price bound is `(floor + 1) * 1000`; at floor 60 and above, the bound is unlimited. Lists are separated using an item-use bit. Numerical item identities and table contents remain ROM-backed.

Chest category selection uses random-byte thresholds, but exact threshold/table values are unavailable. Object placement makes `4 + RandomBelow(4)` attempts (4–7), with a hard table capacity of 20; chest count is capped at eight. A separate rare 2×2 treasure-room path exists.

The cave shares the game RNG. The implementation uses SNES Mode 7 multiplication registers `$211B/$4217` for scaled random selection. The “random mean” helper adds two 8-bit values with byte wraparound, then shifts right once. Exact global RNG state seeding and cross-system call order still need broader tracing.

## Entry reset and exit

Entry snapshots ranges selected by a table at `$8B20` into WRAM bank `$7F`, carries eligible “blue” inventory/equipment, clears scratch data, and increments the entry count with wrap protection. Cave party reset clears ranges selected by `$84:8B59`, resets the inventory pointer, conditionally gives initial items, then calls default-party and capsule reset paths.

On defeat, inventory mode becomes `$FF`; party state is reset; the defeat counter saturates at `$FFFF`; field/reload bits are set.

On exit, the code may collect carry items, restores ranges from the `$84:8B20` table, chooses the saved or carry-item list by inventory mode, updates time totals and counters with saturation, and refreshes capsule forms/stats.

## What this establishes

- Ancient Cave has its own generation pipeline, data structures, entry snapshot, reset, defeat, and exit/restore paths.
- Floor generation depends on ROM-backed group/item/decorative data and shared RNG state.
- “Completely understood” is not established: table payloads, exact floor layouts, all enemy/loot outcomes, seed reproducibility, and runtime behavior remain open.

## Source locations

- `src/cave/ancient_cave.c`: floor entry and top-level generation
- `src/cave/cave_random.c`: random helpers
- `src/cave/cave_grid.c`: grid and room placement/linking
- `src/cave/cave_objects.c`: object and chest placement
- `src/cave/cave_header.c`: generated header records
- `src/cave/cave_entry.c`, `cave_reset.c`, `cave_exit.c`: lifecycle
- `src/cave/wram.h`, `include/lufia2/ancient_cave.h`: state layout and interface
