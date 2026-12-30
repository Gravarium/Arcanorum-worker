# World-map motion-state helpers

Source inspected at the pinned root revision `8c0c315d036ce38f48c18c1c766c78c7082e180b`, mainly `world/world_motion_services.c` and the world-scene call sites.

## Motion-term sum at `$86:994C`

`Lufia2WorldMapSumMotionTerms` requires M=8/X=16, then switches to M=16. It first loads `$86:16CF`, but replaces A immediately with the word at `$86:1244`. It clears carry and adds the 16-bit word at `$86:1245`, then returns to M=8 at `$86:995A`. The result remains in A and the addition's carry remains visible. The two words overlap at `$86:1245`: for bytes `b0,b1,b2`, the inputs are `$b1b0` and `$b2b1`. They are not independent 16-bit fields. A world-scene call site invokes this entry from `$86:97B3`; the caller then exchanges the accumulator bytes and continues DMA setup.

## Saved tile position at `$86:9A44`

`Lufia2WorldMapRememberTilePosition` reads the byte at `$7E:11F2` and stores it at `$7E:11F6`, then reads `$7E:11F4` and stores it at `$7E:11F7`. It returns at `$86:9A50`. One world-scene caller invokes it from site `$86:ADEA` after display/DMA setup. This report does not assign semantic names beyond the source's tile-position labels or establish when a user-visible transition occurs.

## Synthetic source-execution check

`tools/world_map_motion_state_test.c` calls both actual source functions. Five byte-triple cases check the overlapping 16-bit operands, wrapped sum and carry, including `$FFFF+$FFFF`; one case checks tile X/Y copy destinations. The test also checks return PC, width mode, DBR and stack. Its three input bytes and tile coordinates are synthetic.

## Evidence limits

The overlap, arithmetic, read/write sequence, call sites and CPU-mode transitions are source-backed. The retail values at `$1244..$1246`, the purpose of the discarded `$16CF` read, the higher-level meaning of the sum, tile-save timing, and original-ROM behavior remain unresolved.
