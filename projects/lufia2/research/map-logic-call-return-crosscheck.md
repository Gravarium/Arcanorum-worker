# Map-logic call/return source cross-check

## Confirmed in the pinned local source

The map-logic opcode table routes `$A9` to the shared `EventOpCall` body at
`$80:D79B` and `$AA` to `EventOpReturn` at `$80:D849`. The call handler reads
argument selectors/literals, saves the caller cursor and bank together with
the slot condition and four local variables in a 10-byte call frame, then
installs the callee cursor. The return handler decrements the slot depth,
locates that frame, restores the condition/locals, and resumes the saved
cursor/bank. The `$FC..$FE` selectors are resolved through the caller's local
variable bytes before the child cursor becomes active.

## Synthetic execution evidence

`tools/map_logic_call_return_test.c` runs the real `Lufia2FieldRunEventScript`
dispatcher and actual local `$D79B`/`$D849` opcode bodies. A synthetic root
program passes three arguments (`$FE`, literal `$55`, `$FC`) to a callee; the
callee returns with `$AA`, and the root finishes with `$00`. Seven checks pass:
dispatch/return order, resumed cursor and bank, restored four locals, restored
condition/depth, saved return cursor/bank, observed argument substitutions,
and CPU stack restoration.

This verifies the local code path with constructed bytes. It does not establish
that any authored retail map invokes these opcodes, prove ROM table pointer
words, or validate runtime behavior against the exact US ROM. The matching ROM
is not mounted in the workspace. Call-frame capacity still has the separately
documented 13th-frame overlap with call-depth bytes `$D4E6/$D4E7`. `$A9`
increments per-slot depth before writing the frame; the thirteenth frame's
condition bytes then overwrite depth slots 0 and 1. Reachability from authored
scripts is unknown.

`tools/map_logic_call_depth_overlap_test.c` runs the actual local `$A9` handler
through 13 nested synthetic calls, then stops at a synthetic leaf `$00`. Its
three assertions confirm 14 dispatches (13 calls and the leaf), the thirteenth
tag at frame offset `$78`, and the configured condition bytes `$5A/$35` now
occupying depth slots 0/1. This demonstrates the write alias through execution
of the local C handler, with constructed scripts and condition state only; it
does not show that retail-authored scripts reach depth 13.

Reproduce with:

```sh
python3 projects/lufia2/tools/run_synthetic_c_harnesses.py \
  --library-dir build/lufia2-decomp
```

