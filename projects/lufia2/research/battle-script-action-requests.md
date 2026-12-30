# Battle script action requests

## Scope and evidence

This report maps selected action-request writes in `lib/lufia2-decomp/src/battle/battle_script.c`. The interpreter entry, full opcode catalogue, and all script callers are not covered here. The exact source snapshot is pinned in [SOURCE_BASIS.md](../SOURCE_BASIS.md). No ROM or battle runtime was used in this pass.

## Request record boundary

The script interpreter names two fields at $7F:F454 and $7F:F456 as `BATTLE_ACTION_CODE` and `BATTLE_ACTION_ARGUMENT`. The corresponding routines write action type/argument pairs that are later consumed by battle action selection and dispatch. These writes are distinct from the per-target action work area at $7F:F452 described in the [target-action report](battle-target-action-hp-mp-and-status.md); the selected action handlers and subsequent target-preparation path bridge the two layers.

## Confirmed examples

- Script opcode $28 writes action code 1 and a zero argument, then initializes related message/wait state.
- The script action-3 opcode writes code 3 and a 16-bit argument read from the script stream.
- Several action opcodes write code 4, 6, 13, or 12. The shown helper writes the code byte; its callers may separately prepare arguments.
- The action-11 opcode writes code 11 and reads a byte into the action argument.
- The spell action opcode reads a spell ID, checks whether the actor can use it, and writes code 18 plus the spell ID when usable. When not usable, it writes code 2 and sets the condition field to 2; the usable path stores the actor-derived condition value.
- The summon-enemy opcode checks graphics capacity. On the available path it writes code 7 and the requested enemy byte as the argument; on the unavailable path it writes code 2.
- A queue-action helper writes its requested action number and a byte argument, then publishes the resulting condition.

The examples above were an initial selection; the direct action-code/action-argument writers in this interpreter are now exhaustively listed below. This inventory does not include unrelated battle work fields.

## Direct action-request writer census

A source-wide search of `battle/battle_script.c` for writes to `$7F:F454` (`BATTLE_ACTION_CODE`) and `$7F:F456` (`BATTLE_ACTION_ARGUMENT`), joined to the opcode-handler table in the [opcode-table report](battle-opcode-table-listing-and-handler-join.md), gives the following direct writer set. “Unchanged” means this handler has no write to that field in the traced branch; it may retain an earlier request value.

| Script opcode | Action code written | Argument effect | Branch/width detail |
| --- | --- | --- | --- |
| `$21` | `5` | no direct write | Movement setup also writes `$F45A/$F45C/$F462/$F464` and reads a value plus byte from the script stream. |
| `$22` | `10` | no direct write | Movement-by-stats setup writes motion fields and uses script/stat values. |
| `$28` | `1` | writes zero | Both fields are written as 16-bit words. |
| `$29` | `4` | no direct write | One-byte action-code write. |
| `$2A` | `6` | no direct write | One-byte action-code write. |
| `$2B` | `3` | writes a 16-bit script word | Code is written as a byte; the argument as a word. |
| `$2C` | `18` if usable, otherwise `2` | writes the spell ID in either branch | Code and argument are written as words; usability also changes the condition field. |
| `$2D` | `7` if enemy capacity is available, otherwise `2` | available branch writes the requested enemy byte as a word; unavailable branch leaves the argument untouched | The capacity child sets the branch; condition is updated in either branch. |
| `$2E` | `13` | no direct write | One-byte action-code write. |
| `$37` | `1` | writes the current direct-page A value as a word | The opcode then runs its jump-back/movement logic; the argument is not fetched here as a script operand. |
| `$3E` | `11` | writes one script byte | Both writes are byte-width. |
| `$41` | `12` | no direct write | One-byte action-code write. |
| `$53` | `9` | writes one script byte as a word | Shared queue-action handler. |
| `$54` | `25` | writes one script byte as a word | Shared queue-action handler. |

This closes the direct VM-writer census for the two named fields in this source file: 14 opcodes write the action code; the listed subset writes an argument as shown. It does not prove which opcodes occur in authored enemy, Capsule, or item scripts, whether indirect code writes exist outside this interpreter, or how every action handler constructs its downstream 136-byte target record. No ROM bytes or runtime were used.

## Confirmed flow boundary

The request record is read by battle action preparation/dispatch routines. The dispatcher masks action type to five bits and selects a handler from its pointer table. For a selected action, the target-preparation path then copies and updates per-target action work before calling the target-application routine. The available source establishes this chain, but does not show that the script request record itself directly contains HP change, hit chance, variance, or status chances.

## Open points

- Complete opcode-to-action inventory, script-bank origins, and direct caller order.
- Full meaning of the condition and argument fields for each action type.
- Which action handlers construct each per-target field and which instead use a script or table.
- Original ROM values and runtime outcomes are not independently validated here.
