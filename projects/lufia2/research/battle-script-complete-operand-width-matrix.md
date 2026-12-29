# Battle script operand-width matrix

## Scope and counting

The table below accounts for every table ID `$00–$5C` (93 IDs) using the pinned native C handler call paths and the checked-in USA opcode table. “Bytes” means bytes consumed after the opcode byte. A count is the source-model cursor consumption, not proof that an authored script uses the instruction. `BRK` means the table target decodes as a BRK route in the listing; there is no native C operand contract for it.

## Complete ID matrix

| Opcode ID(s) | Handler family | Operand bytes | Main layout |
| --- | --- | ---: | --- |
| `$00` | `END` | 0 | terminator |
| `$01` | `DISPATCH_ACTION` | 0 | state-driven child call |
| `$02` | BRK | N/A | original BRK target |
| `$03` | `JUMP` | 2 | relative word |
| `$04` | `JUMP_IF_F42E` | 2 | branch-or-skip word |
| `$05` | `RANDOM_JUMP` | 3 | threshold byte + branch-or-skip word |
| `$06–$0B` | compare/jump | 5 | variable selector + encoded word + branch-or-skip word |
| `$0C–$0F` | set/add/subtract/multiply | 3 | in-place/destination selector + encoded word |
| `$10` | signed divide | 3 | variable selector + encoded word (low byte used as divisor) |
| `$11` | random scale | 1 | in-place variable selector |
| `$12` | long divide | 2 | two variable selectors |
| `$13–$15` | group-stat average/write | 2 | variable selector + stat-offset byte |
| `$16–$18` | bitwise operations | 3 | in-place variable selector + encoded word |
| `$19–$1B` | absolute/negate/sign | 1 | in-place variable selector |
| `$1C` | leader ID | 1 | destination selector |
| `$1D` | clear action work | 0 | state clear helper |
| `$1E` | status message | 1 | message selector byte |
| `$1F` | set `$F45C` | 2 | literal word |
| `$20` | set `$F45E/$F460` | 2 | two bytes |
| `$21` | movement setup | 5 | word + encoded word + byte |
| `$22` | movement by stats | 5 | word + encoded word + consumed byte |
| `$23` | step setup | 2 | word |
| `$24` | record word/byte | 4 | selector + encoded word + byte |
| `$25` | record byte clear | 2 | selector + byte |
| `$26–$27` | record byte writes | 2 | offset selector + byte |
| `$28–$2A` | fixed action setup | 0 | fixed action state |
| `$2B` | action 3 | 2 | word argument |
| `$2C–$2D` | spell action / summon | 1 | ID/argument byte |
| `$2E` | action 13 | 0 | fixed action state |
| `$2F–$30` | party flag count / side leader | 1 | destination selector |
| `$31` | BRK | N/A | original BRK target |
| `$32` | select battlers | 1 | internal selection-table selector |
| `$33–$34` | BRK | N/A | original BRK targets |
| `$35–$36` | set `$0A62` variants | 1 | byte (the conditional form writes a scratch word) |
| `$37` | jump back | 0 | state-driven |
| `$38–$3B` | BRK | N/A | original BRK targets |
| `$3C` | extend jump | 0 | state-driven |
| `$3D–$3E` | play effect / action 11 | 1 | effect/argument byte |
| `$3F` | jump if capsule ability | 3 | ability-index byte + branch-or-skip word |
| `$40` | capsule abilities | 1 | destination selector |
| `$41` | action 12 | 0 | fixed action state |
| `$42` | call | 2 | sub-script table index word |
| `$43` | return | 0 | restores saved caller state |
| `$44–$45` | write/read party byte | 2 | selector/offset + byte/offset |
| `$46` | jump if party byte zero | 3 | record offset + branch-or-skip word |
| `$47` | display message | 2 | encoded wait value word |
| `$48–$49` | clear message / wait counter | 0 | state-driven |
| `$4A` | repeat frames | 1 | repeat count byte |
| `$4B` | show popups | 0 | fixed popup mode |
| `$4C` | show popups mode | 1 | explicit mode byte |
| `$4D` | living mask | 0 | state-driven |
| `$4E` | average actor stat | 2 | variable selector + stat-offset byte |
| `$4F` | `END_FF` | 0 | terminator with `$FF` result |
| `$50–$52` | mask / result flags | 0 | state-driven and fixed flag bits |
| `$53–$54` | queue action 9/25 | 1 | action-argument byte |
| `$55` | unsigned divide | 3 | variable selector + encoded word (low byte used as divisor) |
| `$56` | set timer | 2 | encoded value word |
| `$57` | scale action | 3 | bias word + always-consumed byte |
| `$58–$59` | clear party/enemy modifiers | 0 | state clear helpers |
| `$5A` | fade value | 1 | fade byte |
| `$5B–$5C` | clear `$F8A5` / alternate action | 0 | state writes |

The ID ranges in the table are exhaustive and non-overlapping: all 85 non-BRK routes have an operand count in the source model, while the eight BRK IDs are marked N/A.

## Conditional-consumption checks

- Comparison and state-condition jumps consume a two-byte word on both outcomes: taken path treats it as an offset; untaken path consumes it and continues.
- `$3F` capsule-ability and `$46` party-byte tests have the same fixed word behavior after their one-byte test operand.
- `$13–$15/$4E` read their selector and stat offset before a zero-group handoff.
- `$44–$46` read their relevant operand bytes before a selected actor-marker handoff.
- `$57` always consumes its final byte in both actor-match and fallback paths.
- Child calls do not add bytes to the parent script cursor beyond any explicit operands listed above.

## Detailed reports and limits

The [cursor report](battle-script-cursor-and-value-encoding.md) defines the common encoded value and cursor behavior. Specific families are traced in the [control/math report](battle-script-control-and-math-operands.md), [variable/group report](battle-script-variable-group-operands.md), [action/call/wait report](battle-script-action-call-wait-operands.md), [selection/record report](battle-script-selection-record-operands.md), and [movement/scaling report](battle-script-movement-and-scaling-opcodes.md). Native-to-original boundaries are in the [handoff report](battle-script-internal-handoff-boundaries.md).

All counts are derived from the pinned reconstruction and checked-in listing, not a byte comparison against the uploaded exact ROM. The matrix does not prove script data values, authored reachability, opcode semantic equivalence, or runtime parity.
