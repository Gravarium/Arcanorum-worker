# Enemy defeat rewards, experience, gold, and drops

## Source scope

This report follows the enemy defeat path in `battle_target_action.c`, the item-drop routine in `battle_action_support.c`, and the result distribution path in `battle_results.c`, plus reward field declarations in `system/wram.h`. Exact revisions are in [SOURCE_BASIS.md](../SOURCE_BASIS.md). This is source-level evidence only; no ROM-backed loot fixture or runtime battle was available.

## Enemy record reward bytes and name caution

When a target marker has enemy-side bit $80 and its HP reaches zero, `DefeatTarget` places the enemy ID from actor-record offset $50 into $09FA and calls $81:FBDB. The called helper reads four bytes from the enemy resource record selected through the pointer table at $96:85C0 and writes them to $09FC-$09FF.

The defeat caller then consumes:
- $09FC-$09FD as a 16-bit value added to the 24-bit battle experience reward;
- $09FE-$09FF as a 16-bit value added to the 24-bit battle gold reward.

The helper's source comment/name calls these bytes a “sprite box,” but this callsite demonstrably consumes the first and second words as experience and gold inputs. Treat the field naming as unresolved and preserve the callsite-backed behavior.

The three-byte reward accumulators are declared at WRAM $1605 (experience) and $1608 (gold); item reward is at $160B.

## Drop record scan

- The drop routine starts from the same enemy resource pointer table at $96:85C0, then scans the extension beginning at record offset $21 (decimal 33).
- It advances through tagged three-byte entries until a zero terminator. When the tag byte equals 3, it reads the following 16-bit drop record.
- The routine derives a chance byte by exchanging the record's bytes and shifting the high byte right by one. It calls the random-scale child with range 100; only a sample below that chance advances to a second roll with range 4. The second sample must equal 1.
- On both passing conditions, it stores the low nine bits of the record ORed with $0200 as the dropped-item value. A zero drop record or terminator leaves the drop output zero.
- Defeat handling performs the drop roll only while the battle item-reward field is zero, then copies the output into that field. This source path therefore preserves the first nonzero item reward already stored by another path.

`tools/battle_enemy_drop_roll_test.c` now executes the actual drop helper over five synthetic records: it skips a tag other than 3, confirms the chosen 16-bit word's high byte shifted right once gives the chance (`$B1 >> 1 = 88`), checks that roll 88 fails the strict-below comparison, checks that a successful first roll requires second roll 1, and verifies the stored item value is `($B155 & $01FF) | $0200 = $0355`. Zero record and initial zero terminator make no RNG calls. This confirms the consumer arithmetic/control path with hand-built records and controlled RNG returns. Exact table contents and real probabilities for each enemy remain unavailable without the original data/runtime fixture.

The helper harness does **not** enter `DefeatTarget`. The caller-side gate and copy are established by reading that actual source branch: it checks `$160B`, calls `$81:FB1A` only on zero, then copies `$09F9` to `$160B`. The separate status-tick reward harness exercises the enemy EXP/gold addition branch but not this drop call. Therefore “an existing nonzero item reward prevents later drop rolls” is source-confirmed, not an end-to-end harness result. A complete target-action harness would also need synthetic hit, damage, status and RNG child behavior; that larger integration remains open.

## Result distribution

- Battle result presentation at $81:D9E1 uses 24-bit addition for reward totals and clamps totals at 9,999,999 (bytes $7F,$96,$98 in little-endian order).
- Each non-downed party battler record receives the full battle experience reward in its experience field. The routine then checks for level progression and runs the level/stat display path.
- If the capsule is present and not downed, it also receives the full battle experience reward through its capsule progression path.
- The accumulated gold reward is added once to the player's gold. If an item reward is present, the result path passes it to `$81:F085` and shows the item line only when that routine returns carry clear. `$81:F085` loads the packed reward's quantity into `$09F4`, calls `$81:F0A2`, then tests the entire 16-bit `$0A06`: zero returns carry clear; any nonzero value returns carry set. A full inventory preserves `$0A06`, and a matching stack that exceeds 99 repacks the excess quantity there, so both routes suppress the item line and this parent contains no retry branch. The direct 12-check `$81:F0A2` synthetic harness also confirms an exact-fit merge with an ID whose bit 8 is set leaves `$0A06=$0100`; under the caller's full-word test that would return carry set despite no quantity remainder. Whether any authored reward ID reaches that edge is unknown without the reward table bytes; preserve this source behavior rather than infer a visible message or retail defect.
- The result routine loads `$7E:0B51` and tests mask `$03`; scaling runs when either low bit is set (`($0B51 & $03) != 0`). It applies independently to the 24-bit experience and gold totals: shift left once, shift left a second time only if the first shift did not overflow, then clamp to the shared cap. This is a source-proven numeric gate, not a confirmed mode label. The byte is context-reused: the empty-slot name-entry path writes the menu slot index, the valid-load path sets bit `$80` while preserving low bits, and session setup reads bit `$80` and mask `$02` for separate resume/destination branches. Those producers do not establish which low-bit values are present at every battle-results call; see the [save/load report](save-load-erase-menu-flow.md).

`tools/battle_capsule_reward_loop_test.c` now also runs the actual `$81:D9E1` result parent with an empty party and absent Capsule to isolate final gold handling. Three synthetic cases confirm no scale when `$0B51 & 3 == 0`, a fourfold gold reward when bit `$01` is set, and the 9,999,999 cap when scaling would exceed it. Two more cases compose the result parent with actual `$81:F085` `Lufia2InventoryReceive` and `$81:F0A2` `Lufia2InventoryAdd`: an empty slot accepts packed item `$0205`, clears the remainder and reaches the item-result line; a full 96-slot inventory leaves `$0205` pending and skips that line. The `$81:F1C5` item-record loader remains a controlled child, and all tables/records are synthetic. These checks test source flow and numeric gates only; they do not identify a game mode or establish which `$0B51` values or reward records the retail battle path supplies.

## Limits

- No enemy resource bytes were read from a mounted original ROM in this workspace; no per-enemy EXP/GOLD/drop catalog is claimed.
- The helper's name/comment conflicts with how the defeat callsite consumes its four output bytes; resolve against table metadata and ROM documentation before renaming the record fields globally.
- Reward distribution to members is source-visible, but exact level curves/stat tables and alternate battle modes still require separate tracing.
