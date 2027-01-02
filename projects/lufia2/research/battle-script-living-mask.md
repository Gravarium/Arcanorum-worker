# Battle script living-mask opcode

## Source behavior

Opcode `$4D` dispatches to `$85:BE56` and consumes no operand byte. `BattleOpLivingMask` reads the incoming target mask from `$7F:F450`, calls the shared active-mask builder, ANDs that result with the original mask, and writes the filtered byte back to `$7F:F450`.

The input's high bit selects the roster domain:

| Input bit 7 | Record-pointer words read | Output side bit |
| --- | --- | --- |
| clear | `$7E:0A64..$0A6C` (five words: four party entries plus the Capsule slot) | clear |
| set | `$7E:0A6E..$0A78` (six enemy entries) | `$80` |

The helper scans pointer words from the highest slot down to slot zero. A zero pointer contributes an inactive bit. A nonzero pointer contributes an active bit only when byte `+$0F` in that record has status bit `$04` clear. The finished mask's least-significant bit corresponds to slot zero. For enemies the helper adds `$80` as a side marker; the final AND still preserves only bits present in the incoming mask.

This establishes the source predicate and bit order, not the semantic names for each of the six enemy slots or the origin of the incoming target mask. It also does not test the original ROM's pointer/status records.

## Synthetic VM cases

`tools/battle_script_vm_action_request_test.c` now calls the real `$85:B452` interpreter with two `$4D` fixtures:

- Party input `$1F`: slot pointers include a null row; active record statuses leave slots 0 and 3 up, producing `$09`.
- Enemy input `$B9`: statuses and a null row produce active bits `$35`; intersection with `$39` yields `$31`, and the enemy side bit remains set, so the final byte is `$B1`.

Both cases check the no-operand cursor advance, VM return, stack, banks, and register widths. Their rows are synthetic and do not establish authored party or enemy formation state.
