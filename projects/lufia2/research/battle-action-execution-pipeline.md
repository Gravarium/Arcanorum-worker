# Battle action execution pipeline

**Evidence base:** pinned `Cellenseres/Lufia2Decomp` revision `91041650eadc44c80801a24eca026ecf43689590`; source files `src/battle/battle_actions.c`, `battle_action_work.c`, and `battle_action_dispatch.c`. Static source trace only. This report follows an already queued battler through action loading and dispatch; it does not reconstruct enemy choice policy.

## From queued actor to action record

`Lufia2BattleExecuteTurns` at `$81:890A` walks the three-byte turn queue. A zero actor byte ends the list. An actor byte of `$FF` is skipped. Otherwise the loop calls `$85:CDAA` to load a turn record, calls `$81:A79A` to prepare/execute that actor's action, then calls `$85:937D` to remove that actor from the queue. It advances by three bytes between entries.

The record loader `Lufia2BattleLoadTurnRecord` copies 12 bytes from the turn-record pointer at direct-page `$B5`; the action-record loader `Lufia2BattleLoadActionRecord` first clears action work and copies 12 bytes from the action-record pointer at direct-page `$B8`. `Lufia2BattleActionRecordPointer` chooses an entry by shifting a bit mask until it finds the first set bit and then indexes a pointer table at `$85:9EEC`. This is a record-address lookup path, not an explanation of how enemy-specific actions are selected or how the bit mask is produced. The traced routine has no zero-mask exit: it shifts until a set bit reaches carry, so callers must provide a nonzero mask for this path to return; whether the original caller contract guarantees that is not established here.

## Preparation and dispatch

`Lufia2BattlePrepareAction` at `$81:A79A` begins by calling `$85:CCCE` to clear the action work area. For the special actor byte `$20`, it takes a separate setup path. Other actors are resolved through `$81:B2B5`; the routine checks the battler status against the no-turn mask and checks the turn-selected bit before deciding whether to route the staged action.

The staged action byte at `$7F:F44E` controls the next step. A negative/high-bit-set value triggers the configured-script path through `$81:B1C9`; value `$10` takes the item-script path through `$81:B1A3`; other values continue through action dispatch at `$81:A832`. These branches are directly visible in the pinned source wrapper.

`Lufia2BattleDispatchAction` resolves target data, writes the target request, resolves the actor record, and reads the action type at action-work offset 6. It masks that value to five bits and uses it as a 2-byte index into a dispatch table at `$81:A867`. The C switch implements handlers whose table targets include attack, spell, item, defend, collective action, IP action, capsule action, wait, alternate attack and follow-up paths. The actual table payload is not included in this trace, so the exact numeric action-type-to-handler mapping is not asserted.

## What this establishes and what remains open

**Verified:** queue entry processing order; 3-byte entry stepping; zero and `$FF` handling; turn/action record copy sizes; direct-page pointer roles; action-record pointer table address; actor/status gating; staged-action branches; action type field and 5-bit dispatch index; implemented handler target set.

**Not established:** the routine that generates the enemy's action choice; enemy-specific action list contents and conditions; how/when enemy action masks are formed; dispatch table payload values; ROM-backed behavior for a particular enemy or encounter; equivalence against a running original game.

The prior [enemy effect-script report](battle-enemy-effect-scripts.md) describes a later effect-record pipeline. It must not be conflated with the decision logic that selects an enemy action.

## Source locations

- `src/battle/battle_actions.c`: queue iteration and action preparation routing.
- `src/battle/battle_action_work.c`: action/turn record copying and pointer selection.
- `src/battle/battle_action_dispatch.c`: action-type dispatch.
- Source revision: `91041650eadc44c80801a24eca026ecf43689590`.
