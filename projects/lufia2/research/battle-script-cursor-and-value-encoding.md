# Battle script cursor and value encoding

## Scope and evidence

This report documents the common fetch primitives used by the battle script VM, not the complete operand layout for every opcode. Evidence is the pinned `lib/lufia2-decomp/src/battle/battle_script.c` and `src/core/memory_internal.h` identified in [SOURCE_BASIS.md](../SOURCE_BASIS.md), with instruction addresses cross-checked against the checked-in USA listing where present. The uploaded ROM is not mounted here, so no direct ROM comparison or runtime boundary test was performed.

## Cursor and opcode fetch

- The live script cursor is a 24-bit direct-page pointer: low word at DP `$BB`, bank byte at `$BD` (`BATTLE_DP_SCRIPT_POINTER` and `BATTLE_DP_SCRIPT_BANK`). `DirectLongPointer` combines these as `low | bank << 16`.
- At `$85:B45E`, the VM reads one opcode byte through that long pointer. It doubles the opcode for the 16-bit table index, then calls `BattleScriptAdvance` once before dispatch. Thus the handler begins with the cursor at the first byte after the opcode.
- `BattleScriptAdvance` increments only the 16-bit low word and writes those two bytes back; it does not carry into the bank byte. This is explicit source behavior. The intended behavior at an operand stream crossing `$FFFF` is not established by this note and has not been compared with the ROM.
- `BattleScriptByte` reads one byte through the current 24-bit pointer, advances the low word once, and restores the caller's processor status. `BattleScriptWord` reads a little-endian 16-bit value through the long pointer, advances the low word twice, and returns it in X.
- `Read16Long` reads its high byte at `(address + 1) & $FFFFFF`. Therefore the read helper's byte address arithmetic wraps across the 24-bit address space, while cursor advancement is a separate 16-bit operation. The edge case where those behaviors disagree is an open verification point.

## Encoded value and variable references

`BattleScriptValue` consumes a little-endian word. If bit 15 is clear, that word is returned as the literal value in X. If bit 15 is set, the value is passed to `BattleScriptRead` as a variable selector and the resolved 16-bit value is returned in X.

`BattleScriptRead` interprets bit 7 of the selector's low byte as the local-variable flag:

- bit 7 clear: low-byte selector is masked to 8 bits, doubled, and indexes 16-bit entries rooted at `$7F:F40E`;
- bit 7 set: selector bits 0–6 select a 16-bit local entry from the active `$BE` or `$C1` local base. `BATTLE_LOCAL_SELECT` at `$0A52` chooses which base.

`BattleScriptWrite` uses the same selector split. Global writes target 16-bit values. Local writes explicitly write low and high bytes to the selected local slot. The backing record context and actor-base calculation are described in the existing battle reports; this note only records the operand representation and common read/write helper contract.

## Concrete operand examples

- `JUMP` (`$03`) consumes a 16-bit little-endian offset and writes cursor low word as `$0A42 + offset`. The script base/bank fields are the jump origin; the opcode fetch itself already advanced past the opcode.
- The shared compare/math operand reader first consumes a destination selector byte, reads the source variable selected by the next byte, then calls `BattleScriptValue` for a 16-bit literal-or-variable operand. The final store uses the first selector byte. Some math opcode bodies have additional operation-specific behavior, so this is not a universal instruction template.
- The unary helper consumes a destination selector byte and a source selector byte, computes a 16-bit result, and writes it through the destination selector. This covers the abs/negate/sign helper path, subject to each handler's exact return address and flags.

## Limits and next step

- The helpers establish byte order and shared representation; they do not prove all handler operand lengths, conditional consumption, or authored script validity.
- The cursor's low-word wrap behavior at a bank boundary needs comparison against an exact ROM or a source/listing region containing the corresponding code path.
- Next bounded work is to map operand consumption handler by handler from each switch dispatch target, keeping fixed-width reads separate from control-flow-dependent reads and helper-child payloads.
