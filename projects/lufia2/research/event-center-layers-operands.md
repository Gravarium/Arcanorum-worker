# Field event center-layers operands and scroll effects

## Scope and evidence

This report maps the event handler `EVENT_OP_CENTER_LAYERS` at `$80:DB9D` to its operand reads and layer-scroll helper. `$80:DB9D` is a handler address in the source enum, not a confirmed script opcode byte. The enum has no byte-ID annotation for this handler, and the original `$80:E5A4` table is unavailable.

Relevant source:

- `upstream/Lufia2SNESRecomp/lib/lufia2-decomp/src/field/field_event_actor_refresh.c`
- `upstream/Lufia2SNESRecomp/lib/lufia2-decomp/src/field/field_layer_scroll.c`
- `upstream/Lufia2SNESRecomp/lib/lufia2-decomp/src/field/field_scroll.c`
- `upstream/Lufia2SNESRecomp/lib/lufia2-decomp/src/system/wram.h`

## Two byte operands

`EventCenterLayers` reads two consecutive event-script bytes through `Lufia2EventNextByte` (or through the equivalent child-reader path for service execution). It performs both additions in 8-bit accumulator mode with carry cleared:

```text
DP $56 = (WRAM_ACTOR_TILE_X + operand_x) mod 256
DP $58 = (WRAM_ACTOR_TILE_Y + operand_y) mod 256
DP $57 = 0
DP $59 = 0
```

The operands are therefore consumed as unsigned bytes by this code path; there is no sign extension. The low-byte wrap and zeroed high bytes are explicit. `$56/$58` are also the layer helper's `SCROLL_CELL_X/SCROLL_CELL_Y` inputs. `tools/event_center_layers_byte_wrap_test.c` runs the actual local `$DB9D` handler through reader, scroll and sprite child routes for three boundary cases: `$00+$FF=$FF`, `$FF+$01=$00`, and `$05+$FF=$04` (with the corresponding Y cases). It confirms the zero-extended values, two operand reads, both child services, pointer advance and stack/DBR restoration. No authored operand values or map-specific start positions are established.

## Layer-scroll setup

The handler calls `$83:8D42` (`Lufia2FieldSetupLayerScroll`) and then `$83:A21A` (`Lufia2FieldActorSprites`). The scroll setup visits layer indices 6, 4, 2, and 0, corresponding to four two-byte layer entries. Entries with the sign bit set skip target setup but still refresh their coarse-scroll cache.

For entries passed to `SetLayerScroll`, the source has explicit cases for section words 1 and 3 (zero both scroll axes), 2 (scaled-right helper), and 4 (scaled-left helper). Other values use the DP cell inputs to store 16-bit X and Y scroll values:

```text
layer_scroll_x = cell_x * 16 - $0080
layer_scroll_y = cell_y * 16 - $0070
```

The products are implemented as four 16-bit shifts. `CacheLayerScroll` then stores each layer's scroll words shifted right by four. Exact layer section words, scaling table contents, and resulting per-map pixels remain data-dependent.

After the sprite call, the event handler sets bit `$08` in `WRAM_SCREEN_EFFECTS`; the scroll module names that bit `SCREEN_EFFECT_SCRIPTED_CAMERA`. This is a source-confirmed flag assignment, not evidence that the scene data or camera interpolation produces a particular visual result.

## Confirmed and unresolved

**Confirmed from pinned source and synthetic execution:** two byte operands; 8-bit wrapping addition to actor tile X/Y; zeroed high bytes; the `$56/$58` cell-input alias; four layer slots; the exact ordinary target arithmetic; scaled/zero special branches; coarse-cache update; sprite rebuild call; and setting the named scripted-camera bit `$08`. The external catalog's “signed offsets” wording is not supported as a sign-extended 16-bit interpretation by the local handler. Whether 8-bit modular tile-coordinate arithmetic is the intended gameplay interpretation remains unverified.

**Unresolved:** script opcode byte IDs; authored operands; exact layer section values and map data; scaled-helper table contents; scroll timing/interpolation on the original runtime; and visual parity. No ROM-backed script or gameplay run was available.
