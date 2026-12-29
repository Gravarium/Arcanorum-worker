# Random encounter generation

**Evidence base:** pinned `Cellenseres/Lufia2Decomp` revision `91041650eadc44c80801a24eca026ecf43689590`; `src/battle/battle_encounter_generation.c`. Static source trace only. The ROM-resident encounter pool and party-count table values were not available.

## Entry and source tables

`Lufia2BattleGenerateEncounterRecord` at `$81:839F` receives a selector in A, uses it to address four words from a table at `$97:BE93`, and initializes direct-page work fields for group candidates, width, group count, and generated enemies. It then selects available enemy groups, determines how many enemies to request using the active party count and a ROM table at `$85:9EA1`, expands the selected groups, shuffles the generated enemy list, selects per-enemy encounter flags, and stores the result through `StoreGeneratedEncounter`.

The group-selection code examines up to eight candidate bytes loaded from those four table words. It drops `$FF` entries, applies random selection/shuffling to the remaining candidates, and writes the compacted group candidates into a direct-page list. The candidate values themselves and their exact table encoding are unknown without the ROM payload.

## Party-size and width constraints

The routine counts nonnegative party IDs in four party-ID slots at WRAM `$0A7B` before indexing the party encounter-count table at `$85:9EA1`. It also randomizes the requested enemy count and selected group indices using the shared helper at `$80:8299`.

Each candidate group is resolved through the sprite and size child routines `$81:FBC6` and `$81:FB8E`. `Lufia2BattleAddEncounterEnemy` accumulates the group width and only stores that group/count when the updated width compares below `$19`; candidates that exceed or meet this threshold are not added on that path. The output arrays have six enemy slots. The generated list is then shuffled using calls to the same random helper.

The source establishes the width test and its comparison threshold; it does not establish exact generated formation outcomes without the table values, enemy dimensions, seed and full random call history.

## Flags and output

`SelectEncounterFlags` visits six generated enemy slots, skips `$FF`, resolves a per-enemy value via `$81:FB79`, combines a random result with that value, and rotates bits into an encounter flag byte. This byte is stored alongside the generated enemy list.

`StoreGeneratedEncounter` writes the result at an address derived from the caller's encounter selector into `WRAM_BATTLE_ENCOUNTER_WRITE_BASE`. The output includes the six enemy bytes, a count byte, and zero-filled bytes in the region written by this routine. The semantic name and later use of this destination record are not fully established here.

## Verified facts and limits

**Verified:** entry at `$81:839F`; four-word source-table read from `$97:BE93`; up to eight candidate bytes are checked for `$FF`; party count derives from four party-ID slots; party count indexes `$85:9EA1`; group choices, count calculation and enemy-list shuffling invoke `$80:8299`; group width uses sprite/size child routines; width acceptance compares against `$19`; six output enemy slots; encounter flag construction and output write path.

**Unknown:** all table values; whether candidate bytes are group IDs, weighted alternatives or another encoding; exact party-count outputs; random-helper call counts for every branch; full width/formation data; encounter-selector meaning; final output record consumers; concrete layouts and runtime equivalence.

This report traces generation mechanics only. It does not infer a game's map-specific encounter tables or enemy action policy.

## Source locations

- `src/battle/battle_encounter_generation.c`: `Lufia2BattleGenerateEncounterRecord`, `SelectEncounterGroups`, `CountEncounterEnemies`, `Lufia2BattleAddEncounterEnemy`, `ExpandEncounterGroups`, `ShuffleEncounterEnemies`, `SelectEncounterFlags`.
- Source revision: `91041650eadc44c80801a24eca026ecf43689590`.
