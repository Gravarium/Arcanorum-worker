# Battle script VM and item script routing

## Scope and evidence

This report connects field/menu item, spell, and battle equipment script pointers to the battle script VM in the pinned source basis from [SOURCE_BASIS.md](../SOURCE_BASIS.md). Primary source:

- `lib/lufia2-decomp/src/battle/battle_relative_script.c`
- `lib/lufia2-decomp/src/battle/battle_script.c`
- `lib/lufia2-decomp/src/battle/battle_action_script.c`
- `lib/lufia2-decomp/src/battle/battle_action_support.c`
- `lib/lufia2-decomp/docs/DECOMP_STATUS.md`

The ROM is not present for a fresh byte-level or runtime verification.

## Routing established by source

- `$81:FAC9` is the shared relative script runner. It takes base pointer/bank from WRAM, adds the 16-bit Y offset to the pointer, and calls `$85:B452` via the VM's script pointer state. Y=0 skips dispatch.
- Menu item application sets base to the item record pointer in bank $96 and obtains Y from item record `+$16`.
- Menu spell application sets base to the spell record pointer in bank $95 and obtains Y from spell record `+$12`.
- Battle item-script setup uses item record pointer/bank $96 and the record offset at `+$1C`; zero routes to fallback script `$85:EF24`.
- Battle equipment-item script setup uses each equipped item's item-record pointer and the same record field `+$1C`, then calls the same relative runner. Thus item, spell, and equipment script data share the VM dispatch mechanism while using different data banks and record offsets.

## VM dispatch structure

At `$85:B452`, the VM reads one opcode byte from the 24-bit script cursor, doubles it to index a 16-bit handler table at `$85:B483`, advances the cursor, and dispatches by the resolved handler address. Immediate words and bytes are read little-endian from the same cursor. The script base at `$0A42/$0A44` is used by jump operations; the live cursor is held in direct-page pointer/bank fields.

The native dispatcher has source handlers for these broad families:

- termination and control flow: end, relative jump, random jump, conditional comparisons, call/return, backward and extended jumps
- variables and arithmetic: set, add/subtract, multiply/divide, scaling, bitwise operations, absolute value, negate, sign
- battler/stat state: battler selection, group/stat aggregation and writes, party-byte reads/writes, flags, leader and capsule-ability checks
- battle action state: action selection/queueing, spell action, summon, action work/record clearing, modifier clearing, timers, result flags
- presentation and waits: status messages, display messages, effects, frame repeat/wait, popups, fade control

This family list summarizes the native switch in `battle_script.c`; it is not an opcode-by-opcode semantic catalog. The [opcode/handler ledger](battle-script-opcode-ledger.md) records the source's explicit IDs, unannotated handler constants, and unresolved table reachability.

## Coverage boundary

- The dispatcher comment explicitly leaves other opcodes to the low-level interpreter (LLE). Unknown/unimplemented table targets hand off at `$85:B470`; they are not treated as proven no-ops.
- `DECOMP_STATUS.md` records a 93-route table with native cases and original BRK/unimplemented gaps. Its detailed acceptance receipts are in the upstream private workspace and are not reproduced here. No claim is made that every route or every item script has a native semantic reconstruction.
- The host-side loop limits native dispatch to 4096 iterations; after the budget it replaces the resolved handler with zero, which reaches the default handoff at $85:B470. This is visible in the C dispatcher and must be retained as a reconstruction boundary unless the surrounding interpreter contract is separately proven.
- Since no item/script data was extracted in this workspace, the exact opcode sequences used by individual items, equipment and spells remain unknown. The shared VM routing proves common execution infrastructure, not content equivalence or full script behavior.

## Next bounded work

1. Build an opcode/handler ledger from `BATTLE_OP_*` entries, the table at `$85:B483`, and the decomp status notes, separating native cases, LLE handoffs, and original BRK routes.
2. Trace the field event VM separately; do not assume that using the same relative runner makes it the same script language.
3. Validate item and equipment script offsets against an exact ROM or lawful extracted fixture and record the extraction identity.
