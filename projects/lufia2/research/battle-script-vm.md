# Battle script VM: interpreter and reconstructed subset

**Evidence base:** pinned `Cellenseres/Lufia2Decomp` revision `91041650eadc44c80801a24eca026ecf43689590`; `src/battle/battle_script.c`. Static source trace only. This describes the interpreter implementation and does not include ROM-resident battle scripts or their per-enemy meanings.

**Coverage caveat:** the source file itself says “other opcodes run on LLE.” The C reconstruction implements the VM loop and a subset of handlers; it does not claim that every native opcode handler has been ported into C.

## Interpreter state and dispatch

The VM entry is `$85:B452`. Its instruction cursor is a 24-bit direct-page pointer at `$BB-$BD`; the script base and bank are at WRAM `$0A42/$0A44`. At each step it rebuilds battler variable bases for the current two battler bytes, fetches one opcode byte, advances the cursor, doubles the opcode to index a 16-bit handler table at `$85:B483`, then dispatches the resolved handler.

Global battle variables begin at `$7F:F40E`; the condition word is `$7F:F42E`. A script variable operand with bit 7 clear selects a global 16-bit variable. With bit 7 set it selects a per-battler local variable under a selected battler base (`$BE` or `$C1` direct page). The script can set and read the two battler selectors independently.

A script terminates through opcode handlers `$00` and `$4F`. The interpreter dispatches at most 4096 opcode steps in one call; after that, its switch forces an unrecognized handler handoff. This bounds a single interpreter invocation but does not establish how callers recover from malformed or looping ROM scripts.

## Implemented command families

The C dispatcher has cases for these families:

- **Control flow:** absolute script-relative jump; random jump; equal/not-equal and signed greater/less comparisons; conditional jump on the battle condition word; capsule-ability branch; backward/extended movement jumps; subscript call and return.
- **Variables and arithmetic:** set, add/subtract, AND/OR/XOR, absolute value, negate, sign, 16-bit multiply, unsigned divide, signed divide, long divide, and scaled random value. Operand fetches can read literal words or indirect variable operands. Arithmetic uses 16-bit values in multiple paths; comparison explicitly branches using signed negative/overflow flags. Division and multiplication use reconstructed helper routines and SNES arithmetic registers.
- **Battler and party state:** select battlers, read/write battler record words and bytes through offset tables, derive leader ID, read/write party bytes, count party flags, inspect living battlers, and apply battler masks.
- **Action/effect setup:** write action work fields, create action records, scale action parameters, movement/step setup, queue follow-up actions, dispatch an action, summon an enemy, select spell action, display status/message/effect, show popups, wait on a counter, and clear action/message/party/enemy modifier work.
- **Capsule and script state:** test/read capsule abilities, set timers, set result flags, change palette fade, and mark alternate-action state.

Representative exact field writes include opcode `$20` setting `$7F:F45E/$7F:F460`, opcode `$1F` setting `$7F:F45C`, and movement setup opcodes `$21/$23` writing movement/action fields including `$7F:F45A/$7F:F462/$7F:F464`. These effects are source-backed; actual operand values and usage for a given enemy depend on script data not present in the checkout.

Subscript call opcode `$42` reads a table-based pointer from ROM near `$96:FADD`, saves caller cursor/base/bank state, and switches the active script bank to `$96`. Return opcode `$43` restores the saved caller state. The number of nested callers supported and concrete script graph are not established by this source-only report.

## Evidence boundary

**Verified:** VM entry and state addresses; cursor fetch/advance; handler-table dispatch; global/local variable selection; listed command-family implementation; arithmetic and condition-flag branches; subscript state save/restore; per-call 4096-step dispatch guard.

**Unknown:** handler-table bytes for all 256 opcode values; actual scripts and operand streams in the ROM; per-enemy action selection conditions, priorities and script references; complete nested call capacity; runtime behavior for a chosen encounter; exact match against the original ROM.

The VM is distinct from the host-side action-type dispatcher in [battle-action-execution-pipeline.md](battle-action-execution-pipeline.md), and from effect-script target setup in [battle-enemy-effect-scripts.md](battle-enemy-effect-scripts.md). Those systems consume or prepare action/effect records; their existence does not prove which script an enemy chooses.

## Source locations

- `src/battle/battle_script.c`: variable readers/writers, arithmetic helpers, opcode handlers, `Lufia2BattleScriptWithChildren`, and actor-record resolver.
- Source revision: `91041650eadc44c80801a24eca026ecf43689590`.
