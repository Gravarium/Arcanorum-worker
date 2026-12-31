# External reference: map logic versus event scripts

## Confirmed from the public disassembly documentation

The public repository [verdite-project/lufia-2-disasm](https://github.com/verdite-project/lufia-2-disasm) documents two distinct map-side bytecode systems:

- Narrative/event scripts use the bank-$80 interpreter at `$80:9C72–CBAE`; the documentation counts 1,322 map scripts plus 242 enter scripts, 28,736 commands, and 5,452 text blocks.
- Map logic handles switches, doors, movable pillars, bridges, traps, and dungeon riddles. Its interpreter is `$80:CBAE–EA5B`; programs are in `$8F:8000–$90:BE64`. Documentation counts 146 of 242 maps with programs, 825 table entries, and 13,162 commands; 145 of 181 command types are used.

The map-logic command page describes one-byte command operands and two-byte labels (offsets from the map block), plus thread continuations (`next`, jump, wait, condition, end). It documents flag, variable, place, area, door, map-piece, object, person, and cell operand families. These facts are useful for classifying puzzle behavior and VM state, but they are claims of that external project, not independently verified against the local raw ROM in this workspace.

## Relevance to the local audit

This VM is distinct from the local report's `$80:E5A4` field-event opcode dispatch. Therefore its command counts and opcode definitions do not fill the missing `$E5A4` pointer payload and cannot be joined to the 17 unannotated event IDs. The external docs do provide a clear next comparison target: compare each interpreter's entry/exit and state conventions with the pinned native source, then reconcile map-logic handler definitions and generated per-map programs if the exact source material becomes available.

An additional local-source search found no map-logic interpreter module or command-table implementation in the pinned `lib/lufia2-decomp/src` tree; `$80:CBAE` appears in an internal comment as the event-slot timer boundary. The available local project therefore does not currently implement or expose this map-logic VM as a separately named subsystem. Reproduce this bounded inventory check with:

```sh
rg -ni 'map.?logic|riddle|puzzle interpreter|door.*switch' projects/lufia2 --glob '!upstream/**'
rg -n 'CBAE|EA5B|logic' projects/lufia2/upstream/Lufia2SNESRecomp/lib/lufia2-decomp/src
```

This establishes a local source/documentation gap, not proof that every map-logic behavior is absent from all runtime code: shared or partially reconstructed code may still overlap it.

## Provenance and limits

Read-only public documentation fetched from:

- `docs/map-logic.md` — https://github.com/verdite-project/lufia-2-disasm/blob/main/docs/map-logic.md
- `docs/logic-commands.md` — https://github.com/verdite-project/lufia-2-disasm/blob/main/docs/logic-commands.md
- `docs/script.md` — https://github.com/verdite-project/lufia-2-disasm/blob/main/docs/script.md

The repository README identifies its work as a WIP ca65 disassembly that can rebuild byte-identically from a headerless USA ROM with SHA-1 `a89931c1f29b161b8be717dfab4a4adb54b42b84`. The matching ROM is not present in the workspace, so no byte-identity comparison was performed. No ROM, game asset, or recording was fetched; only documentation was read. Treat the counts and address ranges above as externally documented, not locally reproduced.

## Next work

1. Determine whether any generic event handlers cover map-logic behavior despite the missing dedicated module.
2. Audit whether checked-in local source/data can support reproducible per-command coverage without the ROM.
3. Keep `$E5A4` unresolved until its actual pointer words or a verified ROM-derived table become available.
