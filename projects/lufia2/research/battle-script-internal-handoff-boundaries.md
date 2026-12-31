# Battle script internal handoff boundaries

## Scope

The table/listing join proves which C handler case each non-BRK opcode reaches. This note traces the explicit handoff and child-unwind exits inside the current `Lufia2BattleScriptStep` switch and the helper functions it calls. Evidence is the pinned `lib/lufia2-decomp/src/battle/battle_script.c` and `recomp/program/usa.asm` at the source revisions in [SOURCE_BASIS.md](../SOURCE_BASIS.md).

A handler with a C `case` is not automatically a fully native path. Some case bodies return to an original 65816 PC when a helper or CPU state is outside the native routine's modeled boundary. That is a host execution boundary, not a game-level “wait” or battle result. `LUFIA2_EXECUTION_CHILD_UNWOUND` is also distinct from `ExecutionHandoff`: it means a called child suspended/unwound, so the parent script switch does not continue its current opcode.

## Explicit case-level handoff and unwind routes

| Opcode ID(s) | Handler(s) | Condition | Result / resume point |
| --- | --- | --- | --- |
| all IDs, after 4096 dispatches | any | `opcodes < 4096u` becomes false, so switch receives handler value 0 | `default` handoff to `$85:B470` |
| `$32` | `SELECT_BATTLERS` | selector helper returns false: selection-row construction fails/caps out, or selector lookup reaches an unsupported target | handoff to `cpu->resume_pc`; helper sets it to the relevant selector continuation or `$85:0000 + choice` |
| `$13,$14,$15,$4E` | group-stat handlers | `BattleScriptGroupStat` finds a zero group count | handoff to `cpu->resume_pc`: `$85:C28E` for write-target-stat; `$85:C23E` for the read/average group paths |
| `$44–$46` | party-byte handlers | `BattleScriptPartyByteOffset` sees bit `$80` set in the selected battler marker | handoff to `cpu->resume_pc = $85:C0D8` |
| `$1D,$48,$58,$59` | clear-action-work, clear-message, clear-party-modifiers, clear-enemy-modifiers | called clear routine does not return with `LUFIA2_EXECUTION_RETURNED` | helper copies the child's `result.pc` to `cpu->resume_pc`; switch hands off there |
| `$01` | `DISPATCH_ACTION` | no child callback is supplied | handoff to `$85:B470` |
| `$01` | `DISPATCH_ACTION` | child path returns with accumulator/index widths other than M8/X16 | helper handoff at `$85:B544`; clear-action-work child can also propagate a non-returned result |
| `$2D` | `SUMMON_ENEMY` | no child callback | handoff to `$85:B470` |
| `$2D` | `SUMMON_ENEMY` | summon child unwinds | returns `CHILD_UNWOUND` at `$85:BB1A`; does not continue the parent opcode |
| `$3D,$47` | play-effect, display-message | no child callback | handoff to `$85:B470` |
| `$3D,$47` | play-effect, display-message | child unwinds | returns `CHILD_UNWOUND` at `$85:BD57` or `$85:BE0C` |
| `$3D,$47` | play-effect, display-message | child returns with non-M8/X16 state | handoff to `$85:BD5B` or `$85:BE10` |
| `$4A` | `REPEAT_FRAMES` | no child callback | handoff to `$85:B470` |
| `$4A` | `REPEAT_FRAMES` | frame-wait or effect child unwinds | returns `CHILD_UNWOUND` at `$85:BE2F` or `$85:BE38` |
| `$4A` | `REPEAT_FRAMES` | either child returns with non-M8/X16 state | handoff to `$85:BE33` or `$85:BE3C` |
| `$49` | `WAIT_COUNTER` | 16-bit battle wait counter is nonzero | handoff at `$85:BE1A` to the original polling continuation |
| unmatched handler value | default | table value is neither a mapped handler nor 0 | handoff to `$85:B470`; the pinned USA listing join reports no such table entry |

## Selector sub-boundary

`SELECT_BATTLERS` (`$32`) is a present C case with a data-dependent low-level boundary. It reads a selector word at `$85:BBB6 + 2*selector`. Implemented selector words include `$BBCA`, `$BBF8`, `$BC26`, `$BC39`, `$BC56`, `$BC66`, `$BBCD`, `$BC73`, and `$BC9C`. Other values set `resume_pc` to `$85:0000 + choice` and return false. Three implemented selector branches can also fail after 4096 unsuccessful random attempts and resume inside the selector body (`$85:BDDC`, `$85:BC80`, or `$85:BCA8`). These are source/listing facts; table words, selector data, and authored battle-script inputs were not compared with the mounted ROM because it is absent.

The actual-VM fixture now checks selector index 0 with synthetic table target `$BBCA` (returns to the parent VM, which consumes the following `$00`) and an unsupported target `$BEEF` (hands off at `$85:BEEF` after consuming the selector byte). This verifies both wrapper outcomes without asserting the retail selector-table contents. A further fixture executes the two retry-loop choices `$BBCD` and `$BC73` with synthetic zero masks/lookup data. Both make exactly 4096 scaled-RNG attempts, then hand off respectively at `$85:BBDC` and `$85:BC80`; the observed random-table next index is 26 (`4096 mod 55`), script cursor is `$8002`, and the suspended VM stack is `$1FE8`. The fixture verifies only the retry cap and continuation state, not whether these cases can occur with authored battler data or the retail RNG stream.

## What this closes and what remains open

- The table join's “all 85 non-BRK targets have a case” count is accurate at the switch-label level.
- The report above enumerates the explicit native-to-original PC exits and child-unwind boundaries in the switch and its called helpers.
- It does not prove that a particular opcode's fallback condition is reachable in an authored battle script, nor does it test the original 65816 routine against this native path.
- Helpers that complete and return may still have semantic/data gaps not expressed as a handoff. Full battle-script parity remains open.
