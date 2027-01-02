# Text-script operand reads and bank wrap

## Scope and evidence

This report follows `Lufia2TextNextByte` in `text_engine.c` into `Lufia2SceneScriptReadOperand` in `field/scene_script.c`. It records the pinned source contract and synthetic execution checks. It does not validate authored dialogue bytes, scene keys, or the retail ROM.

## Confirmed source behavior

- `Lufia2TextNextByte` supplies a simulated JSR frame, calls the shared scene-script operand reader, and removes that frame. The helper does not return the operand as a C value; the guest accumulator, Y cursor, DBR and flags carry the result.
- Operand reads use `DB:Y` and honor the accumulator width. With X16, `INY` advances the 16-bit script cursor. If the incremented Y is nonnegative, the routine returns at `$80:C0CF` without changing the saved script bank.
- When 16-bit Y wraps from `$FFFF` to `$0000`, the routine reads the active script-bank byte at absolute `$09B9` through the current bank's low-WRAM mirror, increments that byte as an 8-bit value, stores it, selects the incremented bank as DBR, restores the prior accumulator width/status, and sets Y to `$8000`.
- If X is 8-bit and `INY` wraps the low byte, the bank-update sequence runs, but the routine returns a boundary at `$80:C0CC` instead of setting Y to `$8000`. The returned CPU state is intentionally left for the outer low-level executor to resume.
- The 8-bit bank increment has no visible special case for `$FF`; it wraps to `$00` according to the source arithmetic. This report does not claim that authored scripts cross that bank edge.

## Synthetic checks

`tools/text_script_operand_cursor_test.c` uses a 24-bit synthetic memory bus and six focused cases:

1. An 8-bit operand at `$92:8000` reads `$A5`, advances Y to `$8001`, and preserves DBR and stack.
2. A 16-bit operand at `$92:80FE` reads `$1234` little-endian and advances Y by one word.
3. An 8-bit operand at `$92:FFFF` reads `$6C`, increments the script-bank byte `$92→$93`, and resumes at `$93:8000`.
4. A 16-bit operand at `$92:FFFF` reads `$A1BC`, with its high byte from `$93:0000` under the source memory helper's 24-bit `address+1` behavior, then increments the script cursor bank `$92→$93` and restarts at `$93:8000`.
5. A script-bank byte `$FF` increments to `$00` on the Y=`$FFFF` cursor wrap.
6. An X8 wrap at Y=`$00FF` increments the bank `$A4→$A5` and returns the `$80:C0CC` boundary with Y=`$0000`.

All six cases pass under `-std=c11 -Wall -Wextra -Wpedantic -Werror`. They establish the current source behavior for controlled memory only. They do not prove which scripts use these cursor states or whether source and retail implementation agree.

## Open questions

- Authored text/script data and actual cross-bank frequency are unavailable in this workspace.
- The X8 handoff's downstream low-level continuation has not been executed; only the exact handoff state is checked.

## Reproduction

From the archive checkout root, after building the pinned decomp library:

```sh
cc -std=c11 -Wall -Wextra -Wpedantic -Werror \
  -Iprojects/lufia2/upstream/Lufia2SNESRecomp/lib/lufia2-decomp/include \
  -Iprojects/lufia2/upstream/Lufia2SNESRecomp/lib/lufia2-decomp/src \
  projects/lufia2/tools/text_script_operand_cursor_test.c \
  build/lufia2-decomp/liblufia2_decomp.a \
  build/lufia2-decomp/liblufia2_resource_format.a \
  -o /tmp/lufia-text-script-operand-test
/tmp/lufia-text-script-operand-test
```
