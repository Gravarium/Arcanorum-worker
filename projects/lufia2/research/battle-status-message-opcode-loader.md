# Battle status-message opcode and loader

## Scope and evidence

This follows the battle-script handler for opcode `$1E` through `Lufia2BattleLoadStatusMessage`. The pinned USA listing/table join maps `$1E` to `$85:B90B`, but the `BATTLE_OP_STATUS_MESSAGE` enum line has no inline opcode comment. The opcode ID is therefore supported by the checked-in table/listing join, not by an enum annotation. No original ROM file, message table values, or battle runtime trace were available.

## Source-level operation

1. `BattleOpStatusMessage` reads one script byte with the battle-script cursor helper and writes that byte to `BATTLE_ACTION_ARGUMENT + 2` (`$7F:F458`). The base `BATTLE_ACTION_WORK` is `$7F:F44E`, so this byte is work-record offset `$0A`.
2. It calls `Lufia2BattleLoadStatusMessage` at `$85:9532`, then sets `WRAM_BATTLE_WAIT_COUNTER` (`$1264`) to 120 frames.
3. The loader switches to 16-bit accumulator/index widths and reads a 16-bit word from `$7F:F458`, even though the opcode just wrote only its low byte. It first stores that full word at `$1269` (`WRAM_TEXT_WAIT_ACTOR`). If the word is nonzero, it decrements the word, doubles the result, and uses that as an X offset into a pointer table at `$85:F2D7`. No selector bound check appears in this helper.
4. The selected pointer is loaded into Y. The byte at `[Y]` is copied into `$1262` (`WRAM_PALETTE_FADE`). The loader then copies 18 pairs of bytes from `[Y+1...]` into the buffer beginning at `$1269`, followed by one additional byte, for 37 payload bytes total. The saved CPU registers/status and DB are restored before return.
5. If the 16-bit word at `$7F:F458` is zero, the table/payload-copy branch is skipped, but the initial 16-bit zero store to `$1269-$126A` still occurs. The opcode also writes the 120-frame wait counter after the loader returns.

## Width and data provenance boundary

The source establishes the width asymmetry: a one-byte script operand writes offset `$0A`, while the loader reads offsets `$0A-$0B` as a 16-bit index. A source-wide search found no other scalar write explicitly targeting `$7F:F459`. The high byte is nevertheless touched by wider lifecycle helpers:

- `Lufia2BattleClearActionWork` clears 132 bytes beginning at `$7F:F452`, covering both `$F458/$F459`; its fill value comes from TDC/direct-page D. Opcode `$1D` calls this helper, and opcode `$01` calls it after the action child returns. A zero fill follows when D is zero in the caller's CPU context.
- `Lufia2BattleSaveActionWork` and `Lufia2BattleRestoreActionWork` copy all 136 bytes beginning at `$7F:F44E` and `$7F:F4DA`, respectively, so they preserve/copy both bytes together rather than independently assigning the high byte.

The `$1D` (`CLEAR_ACTION_WORK`) test has two contexts. The actual battle-VM route uses D=`$0000` and confirms all 132 bytes `$7F:F452..$F4D5` clear to zero while `$F451/$F4D6` remain `$5A`, with VM cursor and caller state restored. A direct call to the same source helper with D=`$5AA5` verifies alternating little-endian bytes `$A5,$5A` across the full span and preserves both boundary sentinels. Running the whole VM with nonzero D is not equivalent: its direct-page interpreter state is then addressed relative to that D value, so the nonzero-fill case is deliberately isolated at the helper boundary.

These are real clear/copy producers, but they do not prove which one precedes every `$1E` in authored scripts. Therefore the high-byte value remains path-dependent until a concrete script sequence or complete producer closure establishes it. The actual `$85:F2D7` pointer words, payload semantic labels, and visible rendering of these 37 bytes are also unresolved. Do not infer selector meaning or message text from the handler name.

## Reproduction

Inspect `src/battle/battle_script.c` around `BattleOpStatusMessage`, `src/battle/battle_action_message.c` around `Lufia2BattleLoadStatusMessage`, `src/system/wram.h`, and [the opcode-table join](battle-opcode-table-listing-and-handler-join.md) at the exact revisions in [SOURCE_BASIS.md](../SOURCE_BASIS.md). This is a source contract only; no code or game behavior was modified.

The synthetic harness [battle_status_message_loader_test.c](../tools/battle_status_message_loader_test.c) calls the exported loader directly on a 24-bit memory bus that models low-WRAM mirrors from banks `$80-$BF`. Three cases check zero selector behavior, the one-based pointer-table index and exact 37-byte payload copy, and a nonzero high selector byte selecting the corresponding synthetic table word. Fixture pointers/payloads are artificial and do not establish original table contents, opcode-to-message data, authored high-byte values, or visible text.
