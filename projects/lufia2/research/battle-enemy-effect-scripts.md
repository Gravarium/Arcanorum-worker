# Battle enemy effect-script records

**Evidence base:** pinned `Cellenseres/Lufia2Decomp` revision `91041650eadc44c80801a24eca026ecf43689590`; source file `src/battle/battle_effect_enemy_scripts.c`. Static source trace only. This report covers effect-script record setup and target resolution. It does **not** establish the policy that chooses an enemy's action.

## Record layout and initialization

The routine uses a base at WRAM `$7E:4F0B` and an 11-byte stride. It reads or writes the target field at offset 10. A script record receives a script address at offset 3; parameters at offsets `$13,$15,$17,$19`; horizontal and vertical positions at `$1F,$21`; speeds at `$1B,$1D`; an adjustment at `$23`; and a target at `$25`. The latter offsets are passed to an indexed child-script frame, not all within the 11-byte enemy record itself.

`InitializeEnemyScript` copies the active script address and four parameter words, takes two low-byte position values from the effect stream, zeros both speeds, copies a third stream word as adjustment, initializes two leading bytes to `$0101`, and stores target minus one. Its arithmetic is performed with 16-bit accumulator width for these fields, with explicit 8-bit masking on the two positions.

## Enemy target-script scan

`Lufia2BattleEffectSpawnEnemyScripts` at `$81:940E` reads a long pointer from direct-page `$C3`, advances that stream pointer twice, reads the battle effect target count, then scans six records at base `$4F0B`, stride 11.

For a record whose target byte has its sign bit set, the routine decrements the byte, masks it with `$7F`, indexes a ROM table at `$96:FFEC`, and sets bit 7 in the resulting value before calling child routine `$81:B2B5`. For a target byte equal to 5, it instead supplies `$10` to that child routine. When the resolved target record has bit 2 set in its target flags at offset 15, the routine calls child `$81:8FAB`, initializes an effect-script record from stream parameters, and increments the active-script count at WRAM `$7E:0A09`.

These are verified branches in the pinned C reconstruction. The table contents at `$96:FFEC`, the target resolver's full semantics, and which concrete enemy actions produce these records are not established by this report.

## Listed target-script path and clearing

`Lufia2BattleEffectSpawnListedTargetScripts` at `$81:9FAB` uses the same stream pointer and target count, saves the four parameter words, and calls `$81:8FAB` for each listed target while stepping the record base by 11 bytes. It then initializes each resulting effect-script record and increments the active count.

`Lufia2BattleClearTargetRecords` at `$81:C586` clears 12 records of 11 bytes each from `$4F0B`, then writes `$FF` to offset 9 in each record. Twelve is the cleared record capacity in this routine; it does not prove that twelve enemies can act in one encounter.

## AI boundary and open work

The effect-script dispatcher transforms target/parameter stream data into active visual or action-effect records. It is not, by itself, the enemy decision-making algorithm. The decision policy, enemy-specific action lists, conditions and table values require tracing the action-preparation/script producers and their ROM data.

**Verified:** six-record scan in this dispatcher; 11-byte stride and target offset; target-byte branches; table lookup address; child call addresses; bit-2 gate; effect-script record initialization; 12-record clear loop and disabled marker.

**Unknown:** ROM lookup values; semantic mapping from each target byte to actor identity; enemy-specific action-selection rules and conditions; relation between every effect script and its battle action; runtime results for particular encounters.

## Source locations

- `src/battle/battle_effect_enemy_scripts.c`: `BattleSpawnTargetScripts`, `Lufia2BattleEffectSpawnEnemyScripts`, `Lufia2BattleClearTargetRecords`, `Lufia2BattleEffectSpawnListedTargetScripts`.
- Source revision: `91041650eadc44c80801a24eca026ecf43689590`.
