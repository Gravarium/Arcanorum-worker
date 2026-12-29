# Battle outcome checks and reward gate

**Evidence base:** pinned `Cellenseres/Lufia2Decomp` revision `91041650eadc44c80801a24eca026ecf43689590`; `src/battle/battle_outcome.c`, `battle_loop_internal.c`, and `battle_status_cache.c`. Static source trace only.

## Outcome predicate

`Lufia2BattleCheckOutcome` at `$85:93B7` first captures status bytes into the battle status cache. It then initializes separate party and enemy markers to `$FF`.

The party scan visits four battle party record pointers. For each nonzero pointer, it reads status byte offset 15 and tests `BATTLE_STATUS_DOWNED` (`$04`). If that bit is clear for any referenced party record, the party marker becomes zero. The enemy scan performs the same test across six enemy record pointers. `battle_internal.h` names this status bit `BATTLE_STATUS_DOWNED`.

When both markers are zero, both sides therefore have at least one referenced record with `BATTLE_STATUS_DOWNED` clear, and the function returns carry clear without setting the finished flag. Otherwise it sets `BATTLE_CONTROL_FINISHED`. If the enemy marker is still nonzero, it writes field battle result 0. If the enemy marker is zero but the party marker is nonzero, it writes result 1 and calls a routine that clears party-record status for the four party slots.

This records the code's predicate and branch order. The pinned source labels bit `$04` as downed; the raw marker still means only that a referenced record passed or failed this status test. If both sides have no qualifying record, the enemy-marker branch wins and the function writes result 0.

## Status snapshot and cleanup

The status snapshot helper caches five pointer-based party status bytes and six fixed enemy status bytes. It reads them into the battle status cache before evaluating the outcome. The outcome-specific cleanup calls `Lufia2BattleClearRecordStatus` for the four party-record slots; this report does not assign meaning to each cleared bit.

A separate `Lufia2BattleReleaseDefeatedEnemies` path checks the downed status bit and clears selected enemy records, invalidates their sprite slots, and releases unused graphics groups. That routine tests the same raw bit (`$04`) but applies it in a separate record and sprite cleanup stage; its exact placement relative to every outcome branch requires the full caller trace.

## Result consumer

In `BattleFinishMainLoop`, a nonzero field battle result returns before the reward sequence. Result zero calls `$85:E7BC`, waits 29 frames, and calls `$81:D9E1`. Combined with the outcome writer, result zero follows the reward path and is consistent with the no-enemies branch; result one skips it and is consistent with the no-party branch. These names are deliberately kept as path descriptions because the complete post-battle event and reward contract is not established by this slice alone.

## Verified facts and limits

**Verified:** snapshot-before-check order; four party slots and six enemy slots in outcome scan; pointer null checks; raw status offset 15 and `BATTLE_STATUS_DOWNED` (`$04`) predicate; finished-flag set when either side has no qualifying record; result writes 0/1 and branch order; party status cleanup call; result-zero reward path; defeat cleanup invalidates enemy sprite slots and checks status.

**Unknown:** whether the five cached party status bytes include a capsule actor and how each is later restored; all callers and exact ordering among defeat cleanup, rewards and field handoff; complete result values beyond this path; runtime behavior for simultaneous party/enemy defeat or empty record sets.

## Source locations

- `src/battle/battle_outcome.c`: `Lufia2BattleCheckOutcome` and party status cleanup.
- `src/battle/battle_internal.h`: `BATTLE_STATUS_DOWNED = $04`.
- `src/battle/battle_status_cache.c`: status snapshot and defeated-enemy release.
- `src/battle/battle_loop_internal.c`: `BattleFinishMainLoop` result gate.
- Source revision: `91041650eadc44c80801a24eca026ecf43689590`.
