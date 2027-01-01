# World-map encounter selection and battle handoff

Source inspected at the pinned root revision `8c0c315d036ce38f48c18c1c766c78c7082e180b`, notably `world/world_scene.c`, `world/world_map.c`, and `world/world_random_word.c`. This report follows world-map encounter trigger and group selection; the downstream battle initialization and post-battle paths are covered separately in [battle flow](battle-encounters-turn-order-and-outcome.md).

## When the encounter check runs

`RunWorldMapFrames` calls `$86:9E4F` (apply region record), `$86:9C71` (encounter check), then `$86:9ADB` when both world position coordinates have low nibble `8`. Thus this call chain is centered on a world-map tile position, not every rendered frame position.

The counter at `$7E:11E3` is incremented by the world-map streamer when the camera cell changes and saturates at `$FF`; `$86:9C71` uses it with previous value `$7E:11E4`. After a check that does not start an encounter, the current counter is copied into the previous-counter byte. A completed encounter resets the current counter to zero. This is a camera-cell counter in the inspected source, even though the encounter function uses a step-count local name.

## Normal encounter gate

The source checks, in order:

1. `$7E:09EA != 0` or world-map mode nonzero: reject.
2. Encounter lock `$7E:123F != 0`: reject.
3. If previous count is `$FF`, accept immediately without an RNG draw.
4. Require current count at least 6 and different from previous count.
5. Compute an 8-bit random bound as `min(current + $D6, $FF)`. `$80:8299` returns a scaled byte in `0..bound-1`; encounter is accepted when the result is at least `$DC`.

The exact source-derived normal chance is therefore zero at count 6, then `(bound - 220)/bound` for bound above 220, reaching `35/255` at saturation. This calculation is conditional on the gate and on a qualifying changed counter; it is not a per-button-press rate. `tools/world_map_encounter_chance_test.c` executes `$86:9C71` for all 65,280 `(current, previous)` pairs with previous `$00..$FE`, gates clear, and the RNG child returning 0. It verifies that counts below 6 and equal current/previous pairs skip RNG, while every other eligible pair calls `$80:8299` once with `min(current + $D6, $FF)`, then rejects and records current into `$11E4`. Previous `$FF` is excluded because it takes the separate immediate-accept branch; accepted selection and authored data are not tested. `tools/world_map_encounter_wrap_gate_test.c` covers that separate edge for every current-count byte while special encounters and `$09E0` lock are set. It confirms the normal chance is bypassed, `$09E0` is then read by special selection, no RNG or group-choice child runs, and the current count is remembered. It does not verify the unlocked special path or chosen group. If the count is already saturated and a failed check records previous count `$FF`, the next eligible check takes the immediate-wrap branch. The disabled/mode/lock gates precede this branch. `tools/world_map_encounter_gate_test.c` executes `$86:9C71` on 65,791 rejected-gate fixtures: all 65,536 disabled-byte/map-mode pairs (setting lock only when both are zero), then all 255 nonzero lock values with disabled and mode zero. Every case confirms no RNG or selection child is reached and that `$11E3` is copied to previous count `$11E4`. This covers the reject gates and post-reject update, not eligible chance outcomes or authored encounter tables.

## Region-weight selection

For a normal encounter, the code derives a selector from world tile coordinates:
`((tileY & $FC) << 4) + (tileX >> 2)`. It reads one byte from the selected-cell list at `$7F:E000`, multiplies that selector by 10, and treats the resulting offset as five adjacent two-byte entries in bank `$97`: group byte at `$97:C493 + offset`, weight byte at `$97:C494 + offset`, then stride 2. The routine sums five weights. A zero total exits with no encounter and does not draw the weighted-choice random value. Otherwise it calls the 16-bit scaled-random helper `$86:9E3B`, walks the same five weights cumulatively, and selects the corresponding group byte. The actual loop decrements the cumulative 16-bit sum before comparing it to the choice. Therefore a zero cumulative prefix wraps to `$FFFF` and is considered greater than or equal to any 16-bit choice. `tools/world_map_region_weighted_choice_test.c` confirms this with 18 synthetic cases: sparse weights, a zero-prefix/tail-only row, all-`$FF` 16-bit totals and cumulative boundaries, plus both class-derived kind outcomes. The zero-prefix behavior is source-confirmed; whether any authored table begins with zero weight remains unknown.

After choosing a group it reads the current tile's world-map class through `$86:9A71`. Class `$10` stores encounter kind 0; any other class stores kind 4. Group, kind, and enabled state are staged at `$7F:8A4`, `$7F:8A0`, and `$7F:8A3` respectively. The table bytes and meanings of kind 0/4 are not present in this source-only report. `tools/world_map_region_weight_empty_test.c` covers all 65,536 byte-valued tile-X/tile-Y pairs with previous count `$FF`, normal selection, and zero-filled tile-list/weight fixtures. It records the actual `$7F:E000 + selector` read and confirms `selector = ((tileY & $FC) << 4) + (tileX >> 2)`, then verifies zero total weight returns at `$86:9D56` without RNG or later class lookup. This confirms local source addressing with synthetic data, not authored map entries or weights.

## Special encounter branch

When `$7E:09E1` is nonzero, the code uses special encounter selection instead of region weights. A nonzero lock byte at `$7E:09E0` rejects. Unless previous count is `$FF`, it resets current count to zero and draws with bound 100. `$80:8299` returns the high byte of the SNES 8×8 product `random_byte × bound`, so the result is 0–99. The 8-bit compare uses decimal 40 (`$28`): results `$28..$63` are rejected, and `$00..$27` are accepted (40 possible scaled output values). Since the helper scales one uniform byte as `floor(random × 100 / 256)`, the accepted raw random-byte values are 0–102, giving `103/256` of byte inputs, not exactly 40%. The synthetic exhaustive check in [`random_scale_exhaustive_test.c`](../tools/random_scale_exhaustive_test.c) confirms that the bound-100/threshold-40 combination accepts 103 of all 256 raw byte values. A previous `$FF` skips this gate. `tools/world_map_special_encounter_index_test.c` drives the actual special-selection path with previous count `$FF`, controlled scaled RNG values `$00..$05`, and all 256 party-level bytes. It verifies the selection index `random + floor(min(max(level - 30, 0), 18) / 2)`, the synthetic group-table byte loaded at `$86:9DC7 + index`, kind byte 3, and enabled flag before forcing child unwind at the encounter handoff. The resulting index domain is 0–14 under these inputs. This checks selector arithmetic and source writes only; the table bytes and runtime battle are synthetic/not covered.

### Shared vehicle-state aliases

The gate's `$7E:09E1` and `$7E:09E0` addresses overlap the world-map movement routine's `WORLD_VEHICLE_ACTIVE` and `WORLD_VEHICLE_KIND` fields. The vehicle activation path `$86:A1C5` writes `$FF` to `$09E1`, then reads `$09E0` as an index into the song table at `$86:A410`; the restore path `$86:A1EC` clears `$09E1`. The encounter path therefore uses live state that is also read and written by vehicle code, rather than a separately allocated encounter flag/lock pair. This supports a state-dependent encounter branch associated with the same world-map mode, but does not identify which authored mode or vehicle the ROM data assigns. `$09E0`'s role as a nonzero encounter lock is a local branch meaning; elsewhere it is an index, so the exact value and cross-phase lifetime remain open.

The branch then draws with bound 6 and derives a table index from the byte at `$7E:0BBB`: subtract decimal 30, clamp underflow to 0, cap the result at decimal 18, shift right once, then add the random value 0–5. The pre-random base is 0 for level bytes 0–31, 1 for 32–33, then rises by one every two levels through base 8 at 46–47; level bytes 48–255 cap at base 9. Therefore the only reachable table indices are 0–14, read as bytes `$7E:9DC7..$7E:9DD5`. The selected group is staged with encounter kind 3.

### `$0BBB` consumer cross-check

The source names this byte `WORLD_PARTY_LEVEL` in the world-scene routine. A second direct consumer is the text-menu command handler `$80:B909` (`START_SCRIPTED_BATTLE`): it copies `$7E:0BBB` to `$7F:D4F7` before entering the encounter sequence. Text opcode `$CC` (`$80:B69F`) later reads `$7F:D4F7`; if `$0B62` is zero, it compares that candidate with byte `$0B62+X` and may store the candidate at `$0B62`. A lexical search of the pinned native C found these two direct reads of `$0BBB` and no direct constant-address write; this supports the reconstructed party-level label but does not identify the byte's original producer, lifetime, the X-selected record meaning, or whether the text-opcode consumer uses the same value instance.

## Battle transition and restore

After group selection, the routine enables encounter state, animates the world-map transition, saves player pose and world tile coordinates, then calls `$81:8821`. Result value 1 leaves through the existing field/game-over handoff at `$83:ACEF`. Other results restore the saved world position/pose, rebuild the encounter scene, and clear the current counter. Exact result semantics are not renamed here.

## Evidence limits

This maps the source-defined trigger cadence, counter saturation, chance arithmetic, region weight lookup, special group-index arithmetic, staged encounter fields, and battle handoff. Original tables, map-specific group/weight values, ROM/runtime behavior, and the player-facing meaning of encounter kinds are unresolved without the matching ROM/data payload and runtime trace.


## Join from world selection into battle setup

The shared WRAM fields resolve at the next layer. World encounter selection writes style/kind to `$7F:F8A0`, source/enabled byte `$7F:F8A3 = 1`, and the selected group/resource to `$7F:F8A4`; `$7F:F8A2` is the battle result byte. At `$81:81E6`, `Lufia2BattleLoadEncounter` copies `$7F:F8A0` to `WRAM_BATTLE_BACKGROUND_ID`. It reads source `$7F:F8A3`: source `$FF` takes the separate special-record path, whereas world source 1 takes the generated group path. That path passes `$7F:F8A4` as the group selector to `$81:839F` (`Lufia2BattleGenerateEncounterRecord`), then loads generated encounter slot 0. So the world's branch chosen from `$7E:9DC7` is not the battle loader's source-`$FF` special encounter table at `$97:C53D`; both world normal and world special group choices enter the group generator.

The generator stores the six selected enemy group bytes in the record region beginning at `$7F:F756`; the loader reads those six bytes into the enemy sprite-group slots at `$1345..$134A`, then reads the following byte for its encounter-position/flag work. The group table at `$97:BE93` and concrete selected values remain unavailable here. The battle loader's direct use of `$7F:F8A0` establishes that the local world-scene “kind” byte becomes the battle-background ID; its visual mapping still requires the table/assets and runtime.


## Generated encounter record construction

The battle-side group generator at `$81:839F` first reads four 16-bit group-table words from `$81:BE93 + group*8` (the caller supplies the selected group byte). It shuffles the eight candidate group bytes with scaled RNG, skips `$FF` entries, and stores the surviving group/count pairs in scratch. `CountEncounterEnemies` derives a target enemy count from the active party count and the party-count-indexed byte at `$85:9EA1`, then adds a randomized value based on that byte; it seeds the current group count/width and calls the add-enemy helper for additional choices. The helper adds a group only when the accumulated encounter width plus that group's measured width stays below `$19`; group width comes from child routines `$81:FBC6` and `$81:FB8E`. The chosen groups are expanded into enemy keys, padded to six entries with `$FF`, shuffled, and passed through per-enemy flag selection using `$81:FB79` plus a 0..99 RNG draw against `$64`. The resulting six enemy keys and packed flag/count byte are stored in the encounter record area; loader consumption is described above.

This describes control flow and arithmetic only. Group-table words, enemy widths, `$85:9EA1` values, RNG outcomes and exact flag meaning are unavailable in this source-only workspace. The routine also has a `$FF` early case when the first two fetched group-table words are both `$FF`; its exact resulting record semantics should be checked against data/runtime before assigning a player-facing meaning.


## Enemy-group key to encounter dimensions

The group-width path is now resolved through two lookup helpers. `$81:FBC6` (`Lufia2CharacterSpriteWord`) takes the low byte of the group key, indexes a word table at `$96:85C0`, and uses the resulting record offset with the word field at `$96:85CF`. `$81:FB8E` (`Lufia2SpriteCoordinatesPacked`) decrements that returned byte, indexes a word in `$97:CA64`, and masks it with `$1F1F`. The loader stores the low byte in encounter width `$7E:1339..$133E`, then swaps accumulator bytes and stores the high byte in encounter height `$7E:133F..$1344`; the corresponding six group keys occupy `$7E:1345..$134A`. The generator's `<$19` accumulated-width check therefore uses the low-byte dimension returned by this lookup chain. This is a source-level interpretation of the named WRAM fields and byte flow; concrete table entries and visual measurements require the matching ROM/data payload.
