# Field event opcode table lookup and dispatch

## Scope and evidence

This note follows one fetched event byte from the pinned decompilation into the $80:E5A4 handler table and through the source dispatcher. It is based on the pinned checkout recorded in [SOURCE_BASIS.md](../SOURCE_BASIS.md), specifically:

- `lib/lufia2-decomp/src/field/field_event_script.c`, `PrepareEventOpcode`, `EventOpcodeHandler`, `Lufia2FieldDispatchEventOpcode`, and `EventRunScript`
- `lib/lufia2-decomp/src/field/event_script_internal.h`, `enum EventOpcodeHandler`
- the downstream script, actor, condition, object-region, object-area, and refresh dispatch helpers

No exact ROM image was mounted for this pass. This is a source-control-flow trace; it does not inspect the bytes stored in the original ROM table.

## Confirmed source behavior

1. The script reader puts the next opcode byte in the accumulator. The handler lookup assumes that A is 8-bit and X is 16-bit. `PrepareEventOpcode` computes `X = (A * 2) mod 65536`; the multiplication by two is an unsigned byte-to-word index scale.
2. `EventOpcodeHandler` reads a 16-bit word from bank `$80` at offset `$E5A4 + X`. Thus the table's source-level contract is one little-endian 16-bit handler target for each byte index. The enum values in `event_script_internal.h` are these handler target offsets (for example `EVENT_OP_GOTO = $D2A2`); the opcode IDs are the separate inline comments (for example `$0A`). Confusing these two numbers gives a false opcode map.
3. The normal script loop (`EventRunScript`) reads an opcode, resolves the target word, and passes that target to `EventScriptOpcode`. It dispatches several handler families to specialized helpers. The default route is `Lufia2EventActorOpcode`; that helper routes condition handlers to the condition family and actor/object actions to their relevant handlers. The selected handler value is a bank-$80 offset in the source model, while calls that need other banks are represented by explicit child/handoff paths.
4. The publicly exposed single-op entry `Lufia2FieldDispatchEventOpcode` is a constrained emulator boundary. It checks bank, A/X width flags, decimal/direct-page state, and stack range; invokes the child for the original opcode-fetch helper; reads the table word; and returns an execution handoff at `$80:handler`. It does not itself run the full script-family dispatcher.
5. The script loop applies its per-tick work cap after reading/resolving the next opcode but before running its handler. On reaching the cap it sets the resume address to `EVENT_OPCODE_LIMIT_HANDOFF` and yields. Selected expensive paths increment `run->total` by 63 or 255 before their helper; ordinary completed handler steps increment it by one. This describes the source scheduler accounting, not an observed original-ROM timing measurement.

## Relation to the byte-label inventory

The existing [byte-label inventory](event-opcode-byte-label-inventory.md) finds 162 enum handler constants, 145 constants with inline opcode comments, and 174 distinct byte IDs explicitly named/ranged in those comments. The table lookup above explains why those comments must be interpreted as opcode-byte → handler-target associations. It does not fill the 82 unlabeled byte values: without the actual `$80:E5A4` words, a missing comment cannot distinguish an unused table slot, another alias, an unannotated handler, or missing documentation.

## Limits and next checks

- The exact 256 little-endian words at `$80:E5A4`, including duplicate aliases and bank assumptions, remain unverified against the US ROM.
- No authored event script was decoded in this pass, so opcode frequency and map/NPC reachability are unknown.
- The dispatcher source does not establish that all table targets are reachable or that every routine has matching original-ROM bytes.
- The existing source-only opcode inventory tool was not changed; this report complements it with the lookup and dispatch contract.
- No emulator or game runtime was used.
