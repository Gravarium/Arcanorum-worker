# Battle encounter loading

**Evidence base:** pinned `Cellenseres/Lufia2Decomp` revision `91041650eadc44c80801a24eca026ecf43689590`; `src/battle/battle_encounter_loader.c`. Static source trace only. ROM tables were not available for value-level verification.

## Encounter source branches

`Lufia2BattleLoadEncounter` at `$81:81E6` first clears six enemy sprite slots and copies the field battle style byte into the battle background ID. It then reads field battle source at `$7F:F8A3` and field battle resource at `$7F:F8A4`.

- With source byte zero, it loads the ordinary field-encounter row.
- With a nonzero source byte, it increments a copy. If this wraps to zero (input `$FF`), it loads a special encounter record from the ROM table rooted at `$97:C53D`.
- Other nonzero source values take a path that calls `$81:839F` using the resource value, then load the ordinary field-encounter row.

The branch behavior is verified. The semantic names and intended callers for every source value are not established solely by this loader.

## Ordinary field encounter

The loader multiplies the field resource index by 10 using the SNES math registers and uses the result as an offset into `WRAM_FIELD_ENCOUNTER_RECORDS`. It reads six enemy-group bytes into six battle group slots. Each non-`$FF` byte increments the enemy count. After those six bytes, it reads one additional byte as the group flags value.

For all six slots it calls child routines `$81:FBC6` and `$81:FB8E` to resolve sprite and size data, stores width and height bytes, and then arranges positions. The arrangement sums the widths of counted enemies, centers the combined span using a fixed screen-width calculation, advances each subsequent X position by the previous width, derives Y from the height and per-slot flag bits, and scales both coordinates by eight for the stored sprite positions.

The fixed row stride is 10 bytes, but this routine visibly consumes the first six group bytes and a following flags byte; interpretation of the other row bytes is not established here.

## Special encounter record

For source `$FF`, the resource selects a pointer from the table at `$97:C53D`. The loader reads six enemy-group bytes, resolves dimensions for each non-`$FF` entry, and then reads six explicit X/Y pairs. It next reads an experience reward word, a gold reward word, and three bytes copied to special-party, special-encounter, and battle-control state. It sets the action-special-result byte to `$FF` after loading.

This is the observed consumption order, not a fully confirmed structure definition. Pointer contents, valid resource IDs, and field meanings for the three trailing bytes require ROM data or further consumers.

## Verified facts and limits

**Verified:** six enemy sprite/group slots; `$FF` empty marker; normal encounter row offset scale of 10; count increments for non-`$FF` group IDs; the extra normal-row flags read; dimension resolver call sites; width-based normal placement; explicit special-encounter X/Y reads; special reward reads; source branch for `$FF`; background ID copy.

**Unknown:** ordinary encounter table payloads; special encounter pointer/data payloads; all group IDs and sprite dimensions; semantic mapping of all source modes and trailing special bytes; exact encounter values for a map/resource; relationship from encounter data to enemy action-selection policy; runtime and original-ROM comparison.

## Source locations

- `src/battle/battle_encounter_loader.c`: `Lufia2BattleLoadEncounter`, `LoadFieldEncounter`, `LoadSpecialEncounter`, `ArrangeEncounterEnemies`.
- Source revision: `91041650eadc44c80801a24eca026ecf43689590`.
