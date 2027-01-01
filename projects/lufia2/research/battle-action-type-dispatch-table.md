# Battle action-type dispatch table

## Evidence and dispatch contract

The checked-in USA listing places 64 table bytes immediately after `JMP ($A867,X)` in the `$81:A832` dispatcher. The dispatcher reads the staged action type at `$7F:F454`, masks it with `$1F`, doubles the result, and uses the resulting word offset to select one little-endian 16-bit target from `$81:A867`. `tools/battle_action_dispatch_table.py` assembles the listing, extracts all 32 words, and joins each bank-$81 target to pinned function metadata. This is a listing/source join, not an independent comparison with the supplied retail ROM or proof that every type is authored/reachable.

| Type | Target | Pinned handler |
| --- | --- | --- |
| `$00` | `$81:A8A7` | `Lufia2BattleSkipAction` |
| `$01` | `$81:A8A8` | `Lufia2BattleAttackAction` |
| `$02` | `$81:A968` | `Lufia2BattleBeginSpellAction` |
| `$03` | `$81:AA1B` | `Lufia2BattleBeginItemAction` |
| `$04` | `$81:AAD0` | `Lufia2BattleDefendAction` |
| `$05` | `$81:AB07` | `Lufia2BattleContinueAction` |
| `$06` | `$81:AB94` | `Lufia2BattleCollectiveAction` |
| `$07` | `$81:AC72` | `Lufia2BattleAction07` |
| `$08` | `$81:AB0C` | `Lufia2BattleIpAction` |
| `$09` | `$81:AF7A` | `Lufia2BattleBeginUncostedSpellAction` |
| `$0A` | `$81:AB07` | `Lufia2BattleContinueAction` |
| `$0B` | `$81:AD3B` | `Lufia2BattleCapsuleAction` |
| `$0C` | `$81:AD8D` | `Lufia2BattleWaitAction` |
| `$0D` | `$81:AE0F` | `Lufia2BattleAlternateAttackAction` |
| `$0E` | `$81:AEE1` | `Lufia2BattleWaitLongAction` |
| `$0F` | `$81:AF37` | `Lufia2BattleFollowupAction` |
| `$10` | `$81:A8A7` | `Lufia2BattleSkipAction` |
| `$11` | `$81:A8A8` | `Lufia2BattleAttackAction` |
| `$12` | `$81:A977` | `Lufia2BattleSpellAction` |
| `$13` | `$81:AA2E` | `Lufia2BattleItemAction` |
| `$14` | `$81:AAD0` | `Lufia2BattleDefendAction` |
| `$15` | `$81:AB07` | `Lufia2BattleContinueAction` |
| `$16` | `$81:AB94` | `Lufia2BattleCollectiveAction` |
| `$17` | `$81:AC72` | `Lufia2BattleAction07` |
| `$18` | `$81:AB0C` | `Lufia2BattleIpAction` |
| `$19` | `$81:AF89` | `Lufia2BattleUncostedSpellAction` |
| `$1A` | `$81:A8A7` | `Lufia2BattleSkipAction` |
| `$1B` | `$81:AD3B` | `Lufia2BattleCapsuleAction` |
| `$1C` | `$81:AD8D` | `Lufia2BattleWaitAction` |
| `$1D` | `$81:AE0F` | `Lufia2BattleAlternateAttackAction` |
| `$1E` | `$81:AEE1` | `Lufia2BattleWaitLongAction` |
| `$1F` | `$81:A8A7` | `Lufia2BattleSkipAction` |

## Source-level observations

- All 32 table slots join to named functions; there are 18 unique handler addresses. Several types intentionally share a handler, and several handler families have paired entrypoints.
- Types `$0B` and `$1B` both target `$81:AD3B` (`Lufia2BattleCapsuleAction`). The handler body does not inspect the action-type byte, so this source-level dispatch has no visible `$0B/$1B` fork; the reason for the duplicate IDs and any producer-side distinction remain unknown. See the [Capsule battle report](capsule-monster-battle-link-and-turn.md).
- Type `$02` targets `Lufia2BattleBeginSpellAction`, while `$12` targets `Lufia2BattleSpellAction`; `$03` and `$13` similarly target the begin-item and item handlers. The C bodies confirm the begin variants perform their own parameter load before entering the shared run path, while the paired variants enter that run path directly. Keep these distinct type values and entrypoints.
- The recovered party-command producers write types `1` (attack), `2` (spell), `3` (item), `4` (defend), and `8` (IP); the table maps them to Attack, BeginSpell, BeginItem, Defend, and IP handlers respectively. `$0F`, written by the selected-turn route, maps to `Lufia2BattleFollowupAction`.
- `NONE=0` maps to Skip. The table masks to five bits, so any high bits in the staged action byte do not select a different row.

## Special-action BRK handoffs

The native CFG for dispatcher `$81:A832` remains LLE-only in its analyzed `M1X0` context (635 instructions), with structural poison at `$81:AB6A` and `$81:AD8C`. Both sites join to explicit guards in `battle_special_actions.c`:

- Types `$08/$18` select `Lufia2BattleIpAction` at `$81:AB0C`. It reads the 16-bit action parameter at `$7F:F45C` and hands off to `$81:AB6A` when the value is zero.
- Types `$0B/$1B` select `Lufia2BattleCapsuleAction` at `$81:AD3B`. It reads the actor marker at `$7F:F454` and hands off to `$81:AD8C` when the byte is negative or is not the Capsule marker `$10`.

The new [special-action guard harness](../tools/battle_special_action_guard_test.c) runs the IP zero-parameter case and Capsule actor values `$0F` and `$80`; all three return the matching boundary before any child call. This verifies the mapped C guards only. It does not establish authored action records or retail/runtime reachability for invalid states.

## Reproduce

From the archive root:

```sh
python3 projects/lufia2/tools/battle_action_dispatch_table.py
python3 -m unittest discover -s projects/lufia2/tools -p 'test_battle_action_dispatch_table.py' -v
```

The tool/test use only the pinned assembly listing and function metadata. Actual action parameters, per-enemy script values, authored type occurrence, and independent ROM/runtime parity remain open.
