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

Actual-VM variable-output fixtures also cover `$1C`, `$2F`, and `$30`. `$1C` copies the full word at `$11E8` through its one-byte destination selector. Tests verify zero, `$0027`, and `$FFFF` without narrowing the value; `$2F` returns zero when `$F450` has bit 7 set, otherwise scans five party pointers in `$0A64..$0A6C` and counts nonnull records whose status byte `+$0F` has bit `$04`. `$30` writes a side-leader byte through its selector: a negative `$F44E` marker reads `$15FE`; otherwise the script context chooses `$0A7A` when zero and `$153C` when nonzero. The tests now cover all three `$30` branches: negative marker → `$07`, nonnegative marker with zero context → `$03`, and nonzero context → `$09`. These are synthetic inputs, not labels for the source bytes' gameplay meaning.

`$35` stores its one-byte operand at `$0A62`. `$36` always consumes its byte into direct-page scratch, then tests `$7F:F42E`; zero leaves `$0A62` unchanged, nonzero writes a 16-bit scratch word. Since only the low scratch byte is assigned by the handler, the high byte comes from its previous value. Actual-VM cases verify unconditional `$35=$39`, `$36` no-write with condition zero, and `$36` writing `$1234` from operand `$34` plus seeded scratch high byte `$12` when the condition is nonzero.

For `$55` (`UNSIGNED_DIVIDE`, `$85:B71D`), the first byte selects the in-place variable. The handler reads its 16-bit unsigned value, then reads a 16-bit encoded value (bit 15 selects a variable; otherwise it is an immediate) and uses only that value's low byte as the divisor. It clears the high dividend byte, invokes the shared 24/8 SNES hardware-divider path, and writes the 16-bit quotient back through the original selector. Thus the operand span is three bytes after the opcode; the encoding's high byte is a variable/immediate tag, not part of the divisor.

The actual-VM fixture passes `$14 / $03 = $06`, `$FFFF / $01 = $FFFF`, and `$FFFF / $FF = $0101`. The harness models divider MMIO and verifies the result write and cursor after the following `$00`. A zero-divisor case with initial dividend `1` now also runs through the VM. The pinned `snesrecomp` runner's `runner/src/snes/snes.c` `$4206` handler independently confirms the model: divisor zero sets `divideResult=$FFFF` and `multiplyResult=divideA`. The helper's two-stage 24/8 sequence then writes `$FEFF` in this fixture, not a plain `$FFFF`. This is confirmed for the pinned emulator source and reconstructed VM path, not physical-console behavior or authored game data. The shared battle VM harness passes 756 synthetic scenarios; the aggregate runner passes 51 C harnesses plus resource smoke.

For `$56` (`SET_TIMER`, `$85:BE22`), `BattleScriptValue` consumes a tagged 16-bit immediate or variable value and writes the full word to `$7E:1264`, the counter polled by `$49` (`WAIT_COUNTER`). The actual-VM fixture writes `$1234` and checks two operand bytes, counter value, following end-opcode consumption, and restored CPU state. Counter ticking is covered separately by the wait-tick harness; this test does not model elapsed time.

## Group-stat operations

| Opcode ID(s) | Handler family | Bytes after opcode | Source-derived layout and boundary |
| --- | --- | ---: | --- |
| `$13` | `AVERAGE_TARGET_STAT` | 2 | Destination variable selector, then stat-offset byte. Computes the target-side group result and writes through the first selector. |
| `$14` | `WRITE_TARGET_STAT` | 2 | First selector supplies the value read; second byte selects the target stat offset. The group helper applies the value to the target mask. |
| `$15` | `AVERAGE_LOCAL_STAT` | 2 | Destination selector, then stat-offset byte. Local target choice comes from `$0A52`, not another script operand. |
| `$4E` | `AVERAGE_ACTOR_STAT` | 2 | Destination selector, then stat-offset-table index; resolves selected actor-side slots and writes the arithmetic mean through the destination selector. |

The two operands are read before the group calculation. If the selected group count is zero, the helper returns a handoff at `$85:C23E` or `$85:C28E`; the cursor has already consumed both script operands. That source-level exit is distinct from an authored battle result.

The target-average `$13` fixture now also uses a local destination selector `$82`. With `$0A:52=0`, the destination resolves through battler A's `$BE` local base (`$1000`) to `$7E:1029`; the synthetic two-target mean 10 is written there, while the global destination sentinel remains unchanged. The `$15` fixture uses `$0A:52=1` and `$82`, resolving through battler B's `$C1` local base (`$1100`) to `$7E:1129`; its one-target mean 11 is written locally and the global sentinel remains unchanged. These confirm the shared selector's local write path for these setups. Authored local-selector use and retail reachability remain unknown.

For `$4E`, the dispatch target is `$85:B81C`. The handler reads the stat-offset selector through `$85:9E47`, takes the actor-side byte from `$7F:F44E`, and visits the six low mask bits. Each set bit is resolved by the battle script slot selector against the zero-context (`$0A80`) or active-context (`$0A64`) base table. It adds the selected unsigned 16-bit stat to a 24-bit scratch sum and increments an 8-bit member count. A one-member group copies the low word directly; a larger group supplies count and the 24-bit sum to the shared divide helper, then writes the quotient through the first operand's variable selector. No rounding adjustment is visible in this path. A zero-member group hands off at `$85:C23E` after consuming both operands.

The VM harness now has one-member, two-member, six-member, and empty-group cases. Its synthetic bus models the SNES divider registers `$4204–$4206` and `$4214–$4217`; values 10 and 11 yield 10, confirming truncation of the odd mean. The first six-member fixture supplies `$FFFF` in every selected record, so the 24-bit sum is `$05FFFA` and division by six returns `$FFFF`. A second uses `$FFFF,$FFFE,$FFFD,$FFFC,$FFFB,$FFFA`, producing `$05FFEB`; division truncates the remainder and returns `$FFFC`. Both exercise nonzero high bytes in the sum through the actual `$4E` VM route. The one-member case verifies direct-copy behavior and selector write; the empty case verifies the `$85:C23E` handoff after both operands. These are source-execution tests with synthetic tables, not retail data or gameplay-runtime validation.

## Party-byte operations

| Opcode ID(s) | Handler | Bytes after opcode | Source-derived layout and flow |
| --- | --- | ---: | --- |
| `$44` | `WRITE_PARTY_BYTE` | 2 | One selector/record-offset operand and one value byte. The value is stored at the computed party-byte location. |
| `$45` | `READ_PARTY_BYTE` | 2 | One destination variable selector and one record-offset operand. The read byte is written to the destination variable. |
| `$46` | `JUMP_IF_PARTY_BYTE_ZERO` | 3 | One record-offset operand, then one branch-or-skip word. The word is consumed on both outcomes; it is interpreted as a relative jump offset only when the byte is zero. |

The helper derives a byte location from the selected party record and a lookup at `$97:FE26`, multiplying that lookup result by six and adding the operand. The storage symbol is `WRAM_UNK_7E14E6`; this report does not assign a gameplay name to that record. For `$44/$45`, the first selector/offset byte is saved while the second byte is consumed. `$46` reads only its offset byte before the always-consumed word.

Actual-VM fixtures seed lookup byte `$97:FE26[0]=$01`, select Battler A with a valid marker, and use record offset 4; the computed byte location is `$7E:14E6 + (6*1 + 4) = $7E:14F0`. `$44` writes `$A5` there. `$45` reads `$A5` from there and writes it through destination selector 0 to `$7F:F40E`. `$46` with zero at the computed location takes the relative `$0010` branch and ends at cursor `$8011`; with nonzero `$A5`, it consumes the same word and falls through to the end opcode at cursor `$8005`. The tests use synthetic table/data values and confirm these specific selected-actor paths. Invalid-marker cases are tested separately below.

If the chosen actor marker has bit 7 set, the native path exits at `$85:C0D8`. Actual-VM invalid-marker fixtures confirm `$44/$45` have consumed both operand bytes at that point (cursor `$8003`), while `$46` has consumed only its offset byte (cursor `$8002`) and has not read its branch word. The boundary state retains script bank `$96` and leaves data bank `$85`. These fixture paths are recorded in [the handoff report](battle-script-internal-handoff-boundaries.md); the values are synthetic.

## Capsule ability operations

| Opcode ID(s) | Handler | Bytes after opcode | Source-derived layout |
| --- | --- | ---: | --- |
| `$3F` | `JUMP_IF_CAPSULE_ABILITY` | 3 | One ability-index byte plus one branch-or-skip word. The word is consumed either way; taken path uses it as a relative jump offset. |
| `$40` | `CAPSULE_ABILITIES` | 1 | One destination variable selector. The current capsule ability mask is computed and written through it. |

The `$3F` mask starts at `$01`; the handler decrements the immediate byte and shifts the mask until the counter reaches zero. It then compares that mask with the computed capsule ability mask. A zero immediate wraps through 255 decrements before termination. The selector and ability-index byte are distinct encodings even though each occupies one byte. `$40` computes the current capsule mask and writes it through the destination selector.

Actual-VM fixtures seed selected Capsule ID 1, form 2, and packed ability word `$002D` at `$11CC`; the helper shifts by three bits and returns `$05`. `$40` writes that mask to global variable 0. `$3F` with ability index 3 tests bit `$04` and takes its relative branch; index 2 tests absent bit `$02`, consumes its word, and falls through. A form-0 fixture with `$FFFF` packed flags also returns zero, exercising the helper's 16-bit decrement wrap to its terminating zero after 65,535 shifts. These tests use synthetic Capsule data; retail packed flags and authored use remain unverified.

Additional `$40` actual-VM fixtures test each one-hot source bit 0–15 against forms 1–6. The output matches `(packed >> (3 * (form - 1))) & 7`, including the final one-bit group at form 6. With `$FFFF`, form 6 returns `$01`; forms 7 and 255 return zero after the repeated three-bit shifts. This exhausts the packed-word bit positions for the tested positive forms; it does not establish retail flag values or reachable forms.

The one-byte `$40` output selector also uses the shared variable writer. Actual-VM fixtures exhaust selector bytes 0–255: 0–127 address the global word range `$7F:F40E..$7F:F50C`; 128–255 address local slots through the selected `$BE/$C1` base and low-seven-bit index. For local cases, fixtures alternate context/local selection 0/1 and seed the corresponding `$0A80/$0A64` base rows, checking the calculated destination and write. The explicit edge cases include `$7F→$7F:F50C`, `$80→$7E:0115`, and `$FF→$7E:0313`. This verifies the complete selector byte domain against synthetic tables; actual battler-local base contents and authored selectors remain open.

## Limits

This closes operand length for the handlers listed above, not their complete game semantics. Table values, authored script occurrences, ROM-backed script samples, and all other battle opcode families remain open. No raw ROM or runtime comparison was performed.
