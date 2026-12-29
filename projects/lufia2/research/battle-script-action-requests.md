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

These are selected concrete producers only. They are not an exhaustive mapping from every script opcode to all action IDs or battle work fields.

## Confirmed flow boundary

The request record is read by battle action preparation/dispatch routines. The dispatcher masks action type to five bits and selects a handler from its pointer table. For a selected action, the target-preparation path then copies and updates per-target action work before calling the target-application routine. The available source establishes this chain, but does not show that the script request record itself directly contains HP change, hit chance, variance, or status chances.

## Open points

- Complete opcode-to-action inventory, script-bank origins, and direct caller order.
- Full meaning of the condition and argument fields for each action type.
- Which action handlers construct each per-target field and which instead use a script or table.
- Original ROM values and runtime outcomes are not independently validated here.
