# Battle script variable and group operands

## Scope and evidence

This report extends the partial fixed-layout map with variable operations, group-stat operations, party-byte operations, and capsule ability tests. Counts are script bytes after the opcode. The source basis is the pinned `battle_script.c` and `usa.asm` referenced by [SOURCE_BASIS.md](../SOURCE_BASIS.md). This is a source/listing contract, not evidence that every form occurs in authored scripts.

## Variable arithmetic and state operations

| Opcode ID(s) | Handler | Bytes after opcode | Source-derived layout |
| --- | --- | ---: | --- |
| `$0F` | `MULTIPLY` | 3 | One in-place variable selector, then one encoded 16-bit operand. Result is written back through the selector. |
| `$10` | `DIVIDE` | 3 | One in-place variable selector, then one encoded 16-bit value. The handler feeds the value's low byte to the divide helper, normalizes the selected value's sign, restores result sign, and writes back. |
| `$11` | `RANDOM_SCALE` | 1 | One in-place variable selector. The selected variable supplies the bound; the scaled random result replaces it. |
| `$12` | `LONG_DIVIDE` | 2 | Two variable selector bytes, read in order; the result is written through the first selector. |
| `$55` | `UNSIGNED_DIVIDE` | 3 | One in-place variable selector, then one encoded 16-bit value. The handler feeds the value's low byte to the divide helper and writes the quotient back through the selector. |
| `$1C` | `LEADER_ID` | 1 | One destination variable selector; the leader ID is written to it. |
| `$2F` | `PARTY_FLAG_COUNT` | 1 | One destination selector; the count result is written to it. |
| `$30` | `SIDE_LEADER` | 1 | One destination selector; the side-leader result is written to it. |
| `$35` | `SET_0A62` | 1 | One byte copied to `$0A62`. |
| `$36` | `SET_0A62_IF_F42E` | 1 | One byte is always consumed into scratch; if `$7F:F42E` is nonzero, a 16-bit scratch word is written to `$0A62`. The high byte comes from the adjacent scratch byte, so this is not safely summarized as a byte-only write. |
| `$56` | `SET_TIMER` | 2 | One encoded 16-bit value written to the battle wait counter. |

`MULTIPLY` and signed `DIVIDE` use the common selector-plus-value pattern from the control/math report. `RANDOM_SCALE` differs: it reads the selected variable as the bound and consumes no second value word. `LONG_DIVIDE` reads two byte selectors and performs its long divide using their values; its result store is keyed by the first selector.

## Group-stat operations

| Opcode ID(s) | Handler family | Bytes after opcode | Source-derived layout and boundary |
| --- | --- | ---: | --- |
| `$13` | `AVERAGE_TARGET_STAT` | 2 | Destination variable selector, then stat-offset byte. Computes the target-side group result and writes through the first selector. |
| `$14` | `WRITE_TARGET_STAT` | 2 | First selector supplies the value read; second byte selects the target stat offset. The group helper applies the value to the target mask. |
| `$15` | `AVERAGE_LOCAL_STAT` | 2 | Destination selector, then stat-offset byte. Local target choice comes from `$0A52`, not another script operand. |
| `$4E` | `AVERAGE_ACTOR_STAT` | 2 | Destination selector, then stat-offset byte; resolves the actor-side group and writes the result. |

The two operands are read before the group calculation. If the selected group count is zero, the helper returns a handoff at `$85:C23E` or `$85:C28E`; the cursor has already consumed both script operands. That source-level exit is distinct from an authored battle result.

## Party-byte operations

| Opcode ID(s) | Handler | Bytes after opcode | Source-derived layout and flow |
| --- | --- | ---: | --- |
| `$44` | `WRITE_PARTY_BYTE` | 2 | One selector/record-offset operand and one value byte. The value is stored at the computed party-byte location. |
| `$45` | `READ_PARTY_BYTE` | 2 | One destination variable selector and one record-offset operand. The read byte is written to the destination variable. |
| `$46` | `JUMP_IF_PARTY_BYTE_ZERO` | 3 | One record-offset operand, then one branch-or-skip word. The word is consumed on both outcomes; it is interpreted as a relative jump offset only when the byte is zero. |

The helper derives a byte location from the selected party record and a lookup at `$97:FE26`, multiplying that lookup result by six and adding the operand. The storage symbol is `WRAM_UNK_7E14E6`; this report does not assign a gameplay name to that record. For `$44/$45`, the first selector/offset byte is saved while the second byte is consumed. `$46` reads only its offset byte before the always-consumed word.

If the chosen actor marker has bit 7 set, the native path exits at `$85:C0D8` after operand bytes are read. See the [handoff report](battle-script-internal-handoff-boundaries.md) for this boundary.

## Capsule ability operations

| Opcode ID(s) | Handler | Bytes after opcode | Source-derived layout |
| --- | --- | ---: | --- |
| `$3F` | `JUMP_IF_CAPSULE_ABILITY` | 3 | One ability-index byte plus one branch-or-skip word. The word is consumed either way; taken path uses it as a relative jump offset. |
| `$40` | `CAPSULE_ABILITIES` | 1 | One destination variable selector. The current capsule ability mask is computed and written through it. |

The `$3F` mask starts at `$01`; the handler decrements the immediate byte and shifts the mask until the counter reaches zero. It then compares that mask with the computed capsule ability mask. A zero immediate wraps through 255 decrements before termination. The selector and ability-index byte are distinct encodings even though each occupies one byte.

## Limits

This closes operand length for the handlers listed above, not their complete game semantics. Table values, authored script occurrences, ROM-backed script samples, and all other battle opcode families remain open. No raw ROM or runtime comparison was performed.
