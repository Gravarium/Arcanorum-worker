# External reference: map logic and local opcode audit

## Confirmed from the public disassembly documentation

The public repository [verdite-project/lufia-2-disasm](https://github.com/verdite-project/lufia-2-disasm) documents two bytecode systems:

- Narrative scripts use the bank-$80 interpreter at `$80:9C72–CBAE`; its docs count 1,322 map scripts plus 242 entry scripts, 28,736 commands, and 5,452 text blocks.
- Map logic handles switches, doors, movable pillars, bridges, traps, and dungeon riddles. Its interpreter is `$80:CBAE–EA5B`; programs are in `$8F:8000–$90:BE64`. Its docs count 146 of 242 maps with programs, 825 table entries, and 13,162 commands; 145 of 181 command types are used.

The map-logic command page describes one-byte command operands and two-byte labels (offsets from the map block), plus thread continuations (`next`, jump, wait, condition, end). It documents flag, variable, place, area, door, map-piece, object, person, and cell operand families. These are claims from that external analysis, not locally reproduced from raw ROM bytes.

## Reconciliation with the local `$E5A4` table

Correction to the earlier local audit: map logic is **not separate** from the dispatcher at `$80:E5A4`. The external disassembly identifies `Logic_Run` at `$80:CBAE` and `LogicCommandTable` at `$80:E5A4`; its command-number domain is `$00..$BE` (191 slots). The pinned local code also models a dispatcher at `$80:E5A4` in `field_event_script.c`, under the source-level name `EventScriptOpcode`. That local name does not establish that this is the narrative script VM. The external docs put narrative scripts in `$80:9C72–CBAE` and map logic in `$80:CBAE–EA5B`.

Cross-checking the external `tools/formats/logic/commands.txt` with the local enum's inline byte annotations gives an exact set reconciliation:

- The external command catalog has 181 unique command IDs.
- The local enum explicitly annotates 174 distinct byte IDs and lists ten additional IDs as aliases of its `end` handler.
- The 17 external IDs missing from the local annotations are exactly the 17 previously unannotated candidates: `$06 put`, `$0B sound`, `$0E put_above`, `$1A exit`, `$1F put_xy`, `$7A put_plain`, `$8C persons_step`, `$8D copy_area`, `$8E copy_block`, `$8F chest`, `$90 redraw_area`, `$91 put_hidden`, `$92 copy_area_hidden`, `$A8 put_var`, `$B9 free_picture`, `$BB story`, and `$BE camera_party`.
- The ten local extra IDs `$07,$2C,$2D,$2E,$56,$62,$93,$9B,$AC,$AD` are documented by the external command page as behaving like `end`.

Thus all 191 IDs in the `$00..$BE` domain are accounted for by external command rows and local annotations/aliases. The earlier claim that the 17 IDs could not be joined to map logic was incorrect. Command IDs and documented names are resolved through the external catalog. A follow-up comparison of external `db/modules/logic/labels.txt`, external operand declarations, and local enum target names now joins all 17 semantically: seven have strong name/behavior matches, and the ten placement/copy commands have individual name/operand matches rather than only family-level candidates. These joins still do not recover or independently verify the pointer words in this workspace's absent ROM image, or prove authored map-program reachability. Details and confidence boundaries are in the [command-handler crosswalk](map-logic-command-handler-crosswalk.md).

An additional local-source search found no module called map logic. Instead, the pinned source models the dispatcher and timer/script machinery under `field_event_script.c`, with enum `EventOpcodeHandler`. This is a naming and coverage boundary; source filenames alone cannot distinguish semantic subsystems.

Reproduce the local naming search with:

```sh
rg -ni 'map.?logic|riddle|puzzle interpreter|door.*switch' projects/lufia2 --glob '!upstream/**'
rg -n 'CBAE|EA5B|logic|E5A4' projects/lufia2/upstream/Lufia2SNESRecomp/lib/lufia2-decomp/src
```

## Provenance and limits

Read-only public documentation and command catalog:

- `docs/map-logic.md` — https://github.com/verdite-project/lufia-2-disasm/blob/main/docs/map-logic.md
- `docs/logic-commands.md` — https://github.com/verdite-project/lufia-2-disasm/blob/main/docs/logic-commands.md
- `docs/script.md` — https://github.com/verdite-project/lufia-2-disasm/blob/main/docs/script.md
- `tools/formats/logic/commands.txt` — https://github.com/verdite-project/lufia-2-disasm/blob/main/tools/formats/logic/commands.txt

The external repository README identifies its WIP ca65 disassembly as byte-identical when built from a headerless USA ROM with SHA-1 `a89931c1f29b161b8be717dfab4a4adb54b42b84`. That ROM is not present here, so the claim and table words were not independently checked. No ROM, game asset, or recording was fetched.

## Next work

1. **Completed at source level:** compare local `$80:CBAE` timer/resume/dispatch behavior with the external map-logic description. The eight-slot layout, wait countdown, same-tick pending-event continuation, actor waits, and local opcode budget are documented in [the scheduler cross-check](map-logic-thread-scheduler-crosscheck.md). Retail frame timing and authored programs remain unverified.
2. **ROM-dependent:** reproduce the external command checker against the exact USA ROM matching SHA-1 `a89931c1f29b161b8be717dfab4a4adb54b42b84`. Until those exact bytes are available, keep raw `$E5A4` pointer words and authored per-map runtime reachability unverified.

The `$BE camera_party` command now has an actual-handler byte-wrap test; its external “signed offset” wording is explicitly compared against the local 8-bit modular implementation in the [command crosswalk](map-logic-command-handler-crosswalk.md). Further source-only priority is to deepen other individual command tests and crosswalks where operands and control flow can be exercised without authored map records.
