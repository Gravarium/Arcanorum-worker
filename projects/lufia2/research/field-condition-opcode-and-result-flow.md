# Field condition opcodes and result flow

## Scope and evidence

This report follows the field event condition dispatcher in the pinned `Lufia2Decomp` checkout. It complements the event-list, trigger, and event-VM reports. The exact source files inspected were:

- `src/field/field_event_conditions.c`
- `src/field/event_script_internal.h`

Revision pins are in [SOURCE_BASIS.md](../SOURCE_BASIS.md). This is a source-level mapping. No ROM bytes or runtime event trace were available for this pass.

## Condition result contract

The result byte and the latest condition operand are stored at named WRAM locations. For a selected event slot, the store helper writes:

- the latest operand byte to that slot's variable array;
- the condition result byte to that slot's bit/result array.

The “keep” path writes both values and advances to the next opcode. Conditional branch helpers also save the result and operand, then choose between the encoded goto target and skipping the following two-byte branch operand. The branch decision uses the condition result's negative/sign bit. The inversion helper XORs the result byte with `$FF`.

A separate compare-against-script-flag path preserves result bit 7 and sets result bit 0 when the tested condition differs from the addressed script flag. This means the stored condition byte carries more than a simple C boolean; reducing it to 0/1 without preserving the high bit would lose source behavior.

## Confirmed opcode families in the source dispatch

The opcode IDs below are the byte IDs documented beside handler addresses in `event_script_internal.h`. The ID-to-handler mapping is source-side reconstruction metadata.

| Opcode IDs | Source behavior |
| --- | --- |
| `$12/$6D/$13` | Read a position and compare it with the leader's tile X/Y. The first two conditionally branch on the result; `$13` stores/compares the condition with a script flag. |
| `$14` | Test script flag n first. If not set, classify the following value as a single cell, box, or list of boxes, run the map-cell condition, then branch on the inverted condition. |
| `$15/$16/$6E`, `$17/$18/$6F`, `$72/$73/$74` | Test map-cell masks `$09`, `$08`, or `$01`; each family has a result/store variant, goto-if variant, and goto-unless variant. Position operand values select one cell, a box, or a box list. |
| `$04/$05/$70` | Evaluate a placed-object condition against a flag or conditionally branch. Position operands select cell/box/list-style object scans; the object condition adds `$10` to the input mask/type byte before scanning. |
| `$75/$76/$77` | Evaluate the `$7F:D0F4` condition, keep its result, or branch on it/inverted it. The helper starts with result `$01`; when field-control bit 0 is set and the current claimed object record matches, it changes result to `$81`. |
| `$87/$88/$89` | Compare two positions for shared tile identity; keep, branch-if-true, or branch-if-false. The shared-tile helper maps both positions to cells and returns `$FF` when they share a tile. |
| `$94/$95/$96` | Compare two tile blocks in a layer; keep, branch-if-match, or branch-if-not-match. This reads the layer selected by X and checks the corresponding map block data. |
| `$20` | Read an actor list terminated by `$FF` and branch unless all listed actors have actor-flags bit 5 set. A 64-entry safety bound hands off if no terminator is found in that banked scan. |

Other opcodes are not handled by this condition dispatcher and return the source's handoff result. The ordinary event opcode dispatcher owns those handlers.

## Additional memory and arithmetic details

- The leader-position check compares both tile coordinate bytes after parsing the script position operand.
- Map-cell lookup uses the field-map-attribute array and a mask selected by the opcode family. Position operands below `$60` are treated as a single cell, values from `$60` through below `$80` as a box, and values at/above `$80` as a list; high values at/above `$E0` take a separate box path in the cell parser.
- The shared-tile test resolves each position to a layer cell, then compares the low ten bits of each corresponding tile word. Its result is `$FF` on a shared tile and zero otherwise.
- The block-match helper compares candidate block data and may check a second layer when field-object flags request it. Exact meaning of every map attribute and flag is not assigned here.
- Object condition scans reuse the object-in-box routine after constructing a one-cell/two-cell region or parsing an area operand.
- The condition entry validates bank `$80`, accumulator width 8-bit, index widths 16-bit, direct page zero, decimal off, and an expected stack range before executing the source-side routine.

## Hypotheses and unknowns

- The opcode IDs are attached by comments in the reconstructed source. They are not independently validated against the commercial ROM in this pass.
- The meaning of high condition-result bit 7 in every downstream consumer is not fully traced. Only the preservation and comparison behavior above are established.
- The contents and intended semantic labels of condition tables, map records, script operands, and specific map/NPC uses remain unknown.
- The full opcode inventory is larger than this condition dispatcher; this report does not claim complete event VM coverage.
- No ROM-backed test, event playback, or timing validation was run.

## Reproduction

Read the two source files listed above at the exact submodule revision documented by [SOURCE_BASIS.md](../SOURCE_BASIS.md). No generated ROM data is required for this source-level report.
