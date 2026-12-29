# Battle reward distribution

**Evidence base:** pinned `Cellenseres/Lufia2Decomp` revision `91041650eadc44c80801a24eca026ecf43689590`; `src/battle/battle_results.c`, `battle_loop_internal.c`, and `battle_transition_setup.c`. Static source trace only.

## Result gate and transition

`BattleFinishMainLoop` checks `WRAM_FIELD_BATTLE_RESULT`. A nonzero value returns before transition, reward distribution, or the result sequence. Result zero calls `$85:E7BC`, waits 29 frames, and enters `Lufia2BattleResults` at `$81:D9E1`.

`Lufia2BattlePlayTransition` at `$85:E7BC` is conditional: it returns immediately when `WRAM_BATTLE_EFFECT_SPECIAL_PARTY` is zero, otherwise it builds/animates a transition mask using HDMA and shared random calls. The source establishes this conditional visual transition path; the meaning of that enable byte in all encounters is not established.

## 24-bit reward arithmetic

Battle experience and gold totals use little-endian 24-bit arithmetic. `ResultAddReward` adds three bytes and clamps values above `$98:$96:$7F` (decimal 9,999,999) to that cap. `ResultScaleReward` shifts a 24-bit reward left once and, if no carry leaves the top, shifts it a second time; it clamps after scaling.

At the start of the result routine, battle record byte `$0B51` is tested at bit 3. If set, both the experience and gold reward totals take the scaling path. The exact gameplay name for that flag and any distinction intended by a further bit test in this code are not established by this trace.

## Experience, levels, gold, and item reward

The result routine maps the four battle party IDs back to menu-party indices and processes each non-null battle record. A party member receives the battle experience reward only when its status does not intersect `BATTLE_STATUS_DOWNED` (`$04`). The code then invokes the member progression routine, loops while it reports a level/progression event, and displays the associated message and nonzero stat gains. Exact stat growth still depends on data tables and the called progression routine.

Capsule experience is skipped when byte `$0A7F` has its high bit set. Otherwise the routine resolves the capsule record pointer at `$0A88`, skips the award if that record is downed, adds the same experience reward, and processes capsule progression/messages. Capsule stat-gain display intentionally skips the second party stat line in this routine.

The gold reward is added to the 24-bit saved gold total using the same cap. A nonzero battle item-reward byte invokes an item-record load path and conditionally displays an item result line. The precise conditions that populate the reward fields are outside this result routine.

## Verified facts and limits

**Verified:** nonzero field result skips result/reward flow; zero result gates transition then result screen; optional transition-enable check; 24-bit add and cap at 9,999,999; bit-3 scaling branch; downed-status gate for party and capsule experience; four party-record processing slots; capsule high-bit skip; gold add; conditional item reward UI.

**Unknown:** semantic name of result scaling flag; provenance and exact values of experience/gold/item reward fields; full level/stat progression formulas from all called routines and data; all message/transition timing on original hardware; runtime equivalence.

## Source locations

- `src/battle/battle_results.c`: `Lufia2BattleResults`, reward arithmetic and experience distribution.
- `src/battle/battle_loop_internal.c`: `BattleFinishMainLoop`.
- `src/battle/battle_transition_setup.c`: conditional transition runner.
- `src/battle/battle_internal.h`: `BATTLE_STATUS_DOWNED = $04`.
- Source revision: `91041650eadc44c80801a24eca026ecf43689590`.
