# Field event opcode table lookup and dispatch

> **Semantic scope correction:** the public disassembly `verdite-project/lufia-2-disasm` identifies `$80:CBAE–EA5B` and the `$80:E5A4` handler table as the **map-logic VM**, separate from narrative scripts at `$80:9C72–CBAE`. The pinned local source calls its `$E5A4` loop `EventScriptOpcode`/`EventRunScript`, so this report preserves local identifiers, but the `$E5A4` commands should be described as map-logic commands unless a narrower caller proves another use. The external command catalog resolves the 17 byte IDs that this source enum left unannotated. See [the reconciliation report](external-map-logic-reference.md).

## Scope and evidence

This note follows one fetched event byte from the pinned decompilation into the $80:E5A4 handler table and through the source dispatcher. It is based on the pinned checkout recorded in [SOURCE_BASIS.md](../SOURCE_BASIS.md), specifically:

- `lib/lufia2-decomp/src/field/field_event_script.c`, `PrepareEventOpcode`, `EventOpcodeHandler`, `Lufia2FieldDispatchEventOpcode`, and `EventRunScript`
- `lib/lufia2-decomp/src/field/event_script_internal.h`, `enum EventOpcodeHandler`
- the downstream script, actor, condition, object-region, object-area, and refresh dispatch helpers

No exact ROM image was mounted for this pass. This is a source-control-flow trace; it does not inspect the bytes stored in the original ROM table.

## Confirmed source behavior

1. The script reader puts the next opcode byte in the accumulator. The handler lookup assumes that A is 8-bit and X is 16-bit. `PrepareEventOpcode` computes `X = (A * 2) mod 65536`; the multiplication by two is an unsigned byte-to-word index scale.
2. `EventOpcodeHandler` reads a 16-bit word from bank `$80` at offset `$E5A4 + X`. Thus the table's source-level contract is one little-endian 16-bit handler target for each byte index. The enum values in `event_script_internal.h` are these handler target offsets (for example `EVENT_OP_GOTO = $D2A2`); the opcode IDs are the separate inline comments (for example `$0A`). Confusing these two numbers gives a false opcode map.
3. The normal script loop (`EventRunScript`) reads an opcode, resolves the target word, and passes that target to `EventScriptOpcode`. It dispatches several handler families to specialized helpers. The default route is `Lufia2EventActorOpcode`; that helper routes condition handlers to the condition family and actor/object actions to their relevant handlers. The selected handler value is a bank-$80 offset in the source model, while calls that need other banks are represented by explicit child/handoff paths.
4. The publicly exposed single-op entry `Lufia2FieldDispatchEventOpcode` is a constrained emulator boundary. It checks bank, A/X width flags, decimal/direct-page state, and stack range; invokes the child for the original opcode-fetch helper; reads the table word; and returns an execution handoff at `$80:handler`. It does not itself run the full script-family dispatcher.
5. The script loop applies its per-tick work cap after reading/resolving the next opcode but before running its handler. On reaching the cap it sets the resume address to `EVENT_OPCODE_LIMIT_HANDOFF` and yields. Selected expensive paths increment `run->total` by 63 or 255 before their helper; ordinary completed handler steps increment it by one. This describes the source scheduler accounting, not an observed original-ROM timing measurement.

## Relation to the byte-label inventory

The existing [byte-label inventory](event-opcode-byte-label-inventory.md) finds 162 enum handler constants, 145 constants with inline opcode comments, and 174 distinct byte IDs explicitly named/ranged in those comments. The table lookup above explains why those comments must be interpreted as opcode-byte → handler-target associations. It does not fill the 82 unlabeled byte values: without the actual `$80:E5A4` words, a missing comment cannot distinguish an unused table slot, another alias, an unannotated handler, or missing documentation.

## Push-object script handler join

The actor dispatcher in `field_event_actors.c` routes `EVENT_OP_PUSH_OBJECT_DOWN`, `_UP`, `_RIGHT`, and `_LEFT` to `Lufia2EventOpPushObject`. The source enum in `event_script_internal.h` labels their byte IDs `$5A`, `$5B`, `$5C`, and `$5D` respectively. The helper chooses direction constants `$04/$00/$02/$06`, reads a value operand into `EVENT_PUSH_OBJECT_INDEX`, consumes one additional byte into DP `$22`, then calls `$80:DCDA` (`Lufia2FieldPushPendingObject`). The value reader may resolve an event-variable operand. In the shared push helper, DP `$22` is copied into `WRAM_UNK_7FE4DE` for the claimed actor; the secondary actor-step code later adds this byte to `WRAM_ACTOR_WALK_COUNTER` before its step-animation/progress checks. This establishes a walk-counter increment input, while the field's higher-level design name remains unknown. This is a second caller of the low-level push primitive also reached by the object VM, not evidence that these bytes occur in any particular original map script. See the [movement report](field-movement-and-collision.md) for the shared destination-check and actor-update behavior.

## Listed-actor one-cell step opcodes

The actor dispatcher sends `$97..$9A` (`STEP_ACTOR_DOWN/LEFT/UP/RIGHT`) to `EventOpStepActor` in `field_event_actors.c`. The handler saves the current actor slot, reads one raw event byte, adds `$4F`, and resolves that value through `Lufia2EventFindActorId`. It copies the selected actor's tile X/Y to DP probe cells, adjusts one axis by exactly `$+1` or `$-1` according to the handler, and stores the resulting coordinates in that actor's `WRAM_ACTOR_CLAIMED_OBJECT_RECORD` and `WRAM_ACTOR_CLAIMED_PENDING_OBJECT` entries. It then writes `$20` to `$7E:070A`, clears bit 0 of actor state, sets that actor's primary timer to zero, reloads the actor primary script, restores the prior actor slot, and returns to the next event opcode.

The reload's immediate source-level chain is now bounded: `$83:D416` transfers D to A, reads the selected actor's `$070A` byte in M8, performs an 8-bit `ASL A`, transfers A to X in X16, reads a word from `ROM_PRIMARY_SCRIPT_OFFSETS` at `$91:A1D4 + X`, adds base `$A1D4` with 16-bit arithmetic, and stores the resulting address with script bank `$91` in that actor slot's primary-script record. The effective index is `(D & $FF00) | ((selector << 1) & $00FF)`: TDC copies D's high byte, while the M8 shift discards selector bit 7. With D=`$0000`, selector `$20` reads row `$91:A214`, values `$80..$FF` alias `$00..$7F`, and the 128-word lookup span is `$91:A1D4..$91:A2D3`. With nonzero D high byte, the long indexed read moves outside that span and can carry into another ROM bank. The function metadata records M1X0 but not D. A CFG pass over all 2,307 metadata roots found six direct calls to `$83:D416`; each retained `dp=ENTRY` at the call site, with no known D assignment in that caller body. This leaves the inherited D value unresolved rather than proving D=`$0000`.

The checked-in USA listing's entry sequence at `$80:8000` narrows the startup side of that uncertainty: after `REP #$20`, it loads `$0000` and executes `TCD`, so D is explicitly zero before it jumps to `$80:8035`. This is direct listing evidence for the initial startup path. It does **not** prove D at the six later loader call sites: the current per-function CFG analysis starts each root with unknown DP and does not propagate register state across the complete runtime call graph. A future closure pass must check every intervening callee/caller path for D writes or verify a runtime trace before promoting those callsite values to zero.

Inspection of `src/core/child_call.h` confirms an important propagation detail. `CallChildWithFrame` simulates only the JSR/JSL return frame, then invokes the child callback with the same mutable `Lufia2CpuState *`; it does not save or restore `direct_page`. Consequently, a preceding reconstructed child could change D unless its own implementation/source proves otherwise. This rules out assuming that the parent call wrappers preserve the startup D value. The six parent bodies contain no direct DP assignment before the recorded loader sites, but their nested child paths still need a D-preservation audit.

A targeted source-tree census using `rg --pcre2 'cpu->direct_page\s*=(?!=)'` found exactly one explicit assignment in `lib/lufia2-decomp/src`: `src/system/boot.c:79`, the boot initialization setting D to zero. This confirms that the C implementations do not otherwise assign this field directly. It does not exclude register mutation in the 65816 interpreter or in code reached through `ExecutionHandoff`; those are present in several caller families, including party-scene and sprite-selection paths. Therefore D=0 is established at boot and likely preserved inside direct C-only spans, but this census alone cannot resolve the later callsite entry values or their handoff/resume paths.

One caller has a stronger local contract: `$83:A96B` is inside `Lufia2ActorRebuildSceneState`, whose `ActorSceneOwnerContext` rejects any entry with nonzero D. Thus the native C body begins only with D=0. The body itself contains no direct-page assignment. If its normal-return child calls preserve D, `$83:D416` at `$83:A96B` also sees D=0; however `CallChildWithFrame` does not enforce that preservation, so interpreter/LLE child returns remain the unresolved seam. The other four parent functions have no equivalent D=0 entry guard in their C wrapper/source. This is a conditional source-model result, not a confirmed runtime value at the ROM call site.

For this actor-scene caller, the generated build manifest marks each immediate child target before `$83:A96B` as `verified` and `selected`: `$83:AC7A`, `$83:F7D4`, `$83:AB4F`, `$83:A9D0`, `$83:A6DF`, `$83:A746`, `$83:AA30`, `$80:8299`, `$83:A97E`, and `$80:C01D`. `ActorBridgePushedChild` uses `cpu_dispatch_call_pc_pushed` when a native entry exists and only enters the interpreter for a missing entry or an unexpected frame return. This rules out the immediate missing-entry interpreter fallback for those targets in the checked manifest snapshot. It does not rule out a deeper child handoff or unexpected frame return, so D at `$83:A96B` is still conditional on those paths.

That remaining normal-path question is now checked against the generated USA code listing with [`actor_loader_dp_path_audit.py`](../tools/actor_loader_dp_path_audit.py). Because the upstream analyzer seeds every root's DP as caller-inherited, the tool makes an in-memory-only adaptation to seed the root and leaves the pinned upstream file unchanged. Starting at `$80:8035` with D=0, recursive analysis finds the `$83:B3F7` JSL to `$83:A82E` with D=0, M8, X16. An independent `$83:A82E` analysis seeded with D=0 explores 190 states, reports no stops or truncation, and finds eight `$83:D416` call occurrences (loop/state variants), all with DP=0. This closes the actor-scene loader's D value for all paths the generated listing analyzer reaches from these seeded roots. The evidence remains listing-derived: it is not an original-ROM byte comparison or a runtime trace, and the analyzer cannot prove that all actual retail branches/data match this incomplete listing image.

The same tool seeds the other four parent roots with D=0. `$80:A74D` reaches `$80:A78A` with D=0 (34 states); `$83:C947` reaches `$83:C985` with D=0 (27 states); `$84:8204` reaches `$84:8260` and `$84:82B5` with D=0 (91 states); and `$8E:BB2E` reaches `$8E:BB84` with D=0 (55 states). Each root analysis reports no stops or truncation. This shows the five additional unique loader call sites preserve D=0 throughout their analyzed generated-listing paths **if entered with D=0**. Their actual runtime entry D values are still not established by this check, so do not promote the conditional to a confirmed runtime fact.

As a broader consistency check, the tool seeds all 2,307 metadata roots with D=0 and inspects every statically returned outcome: 2,376 outcomes preserve D=0, with zero nonzero-D outcomes and zero truncated roots. There are 249 roots with no statically reachable return; the census explicitly does not claim D preservation across those tail/handoff paths. This supports a D=0 invariant for ordinary returning paths in the generated listing, but does not close those nonreturning paths or establish the runtime entry state of every game mode.

The checked-in USA listing has no `org $91` segment. In its generated 2.5 MiB LoROM image, the 256 bytes for the D=0 lookup words `$91:A1D4..$91:A2D3` map to offset `$08A1D4` and are all zero-filled; this includes the `$20` row at offset `$08A214`. That is omitted-data fill, not evidence that the original pointers are zero. No matching `$91` pointer table or script payload was found in the project's text/resource indexes.

There is a separate selector-input table used by party-scene setup: `Lufia2FieldRebuildPartyActors` reads bytes from `$84:82D0 + actor slot` into `$7E:070A`. The USA listing explicitly emits `$03,$0A,$0A` at `$84:82D0..$84:82D2`; the two following bytes through `$84:82D4` are generated fill before the next code origin at `$84:82D5`, so they are not established values. This table supplies selector bytes to `$83:D416`; it is not the missing `$91:A1D4` table of 16-bit pointers, and it does not explain the event handler's explicit `$20` selector. `tools/actor_primary_script_loader_test.c` executes the actual loader for all 256 selector bytes with D=`$0000`, checks bit-7 aliasing, pointer addition, bank store, untouched guards, and caller CPU state. Four more cases vary incoming A's high byte at D=0, and four probe nonzero D high bytes to confirm the index carries D into X. The 264 focused synthetic cases verify mechanics only; actual caller D state and authored table rows remain unresolved. The original `$91` pointer word and bytes at its resulting script address remain unavailable, so neither the script's behavior nor a later collision check can be established. The exact collision answer remains open until authored ROM data or a traced runtime state is available.

This event handler does not itself call the directional field-collision helper or the object-push destination checker. It stages a one-cell coordinate change and restarts the actor primary script; whether the ensuing actor-script path performs additional collision/occupancy work must be answered from that script and its runtime state. No authored event script bytes were inspected, so opcode reachability and real operand values are unknown.

## Actor-to-point movement opcodes

The actor dispatcher sends `$AF..$B2` (`MOVE_ACTOR_AF/B0/B1/B2`) to `EventOpMoveActor`; the source enum calls this family “send actor n to a target.” `EventActorDirection` supplies paired bytes: `$04/$00`, `$00/$01`, `$02/$02`, and `$06/$03`. `EventActorTarget` consumes a point operand through `Lufia2EventArea`, copies its coordinates to DP probe bytes, and passes the low paired byte to `Lufia2ActorMovementStep`. That helper only adjusts the probe X or Y by one tile using its direction table; it is not itself a collision check. The resulting probe coordinates are written to the selected event point's X/Y arrays.

The opcode then reads a value operand into `DP_ACTOR_SLOT`, rebuilds that actor's record offsets, invokes `Lufia2EventActorAction` with action byte `$74 +` the high paired byte, consumes one raw byte into `WRAM_UNK_7FE4DE`, and sets actor flag bit `$10`. The action values are `$78/$74/$76/$7A`. `Lufia2ActorPrimaryActionCore` (`$83:D350`) routes actions `>=4` to `Lufia2ActorInstallSecondaryScript`: it indexes the bank-$91 pointer table at `$91:8000` by `action*2`, adds `$8000` to the fetched word, stores the result as the actor's secondary-script pointer with bank `$91`, and sets actor-state bit `$80`. Thus these four event cases install a table-selected secondary actor script (unless an earlier state gate selects the same installer); their eventual movement behavior depends on the bank-$91 table/script bytes. This establishes the source path, not the table values or authored script behavior. The semantics of actor flag bit `$10` and actual USA operands remain open.

## Limits and next checks

- The exact 256 little-endian words at `$80:E5A4`, including duplicate aliases and bank assumptions, remain unverified against the US ROM.
- No authored event script was decoded in this pass, so opcode frequency and map/NPC reachability are unknown.
- The dispatcher source does not establish that all table targets are reachable or that every routine has matching original-ROM bytes.
- The existing source-only opcode inventory tool was not changed; this report complements it with the lookup and dispatch contract.
- No emulator or game runtime was used.


## Raw listing and 65816 width resolution

A targeted search of `recomp/program/usa.asm` finds the dispatcher sequence represented textually as `JSR $E8B9; ASL A; XBA; LDA #$2A00; XBA; TAX; JMP ($E5A4,X)`. The immediate text does not annotate M width, so it must be decoded with the known entry state rather than read as a literal instruction sequence.

Reassembled the code-only USA listing with `scripts/program_listing.py` and ran `scripts/cfg65816.py`'s `Analyzer` from `$80:CC35`, entry `M1/X0` (the function metadata contract). The path reached the indirect jump in 15 explored states. The width-aware decode around dispatch was:

```text
80CC35 JSR $E8B9  M1/X0
80CC38 ASL A      M1/X0
80CC39 XBA        M1/X0
80CC3A LDA #$00   M1/X0
80CC3C ROL A      M1/X0
80CC3D XBA        M1/X0
80CC3E TAX        M1/X0
80CC3F JMP ($E5A4,x) M1/X0
```

This resolves the apparent discrepancy. In M1, the `LDA #$2A00` text contributes a one-byte immediate `$00`; the following byte `$2A` is the separate `ROL A` opcode. `ASL A` puts opcode bit 7 into carry and shifts the low seven bits left. The following XBA/LDA/ROL/XBA sequence places that carry bit in the high byte of A and the shifted low byte in A's low byte. With X16, TAX therefore obtains the full unsigned `opcode*2` value from 0 through $01FE. The source C expression is consistent with the listing-level instruction path, including opcodes at or above $80.

This validates the reconstruction against the pinned textual listing and its declared M/X contract, not against a freshly supplied ROM image. Exact US-ROM bytes and the 256 table words at `$80:E5A4` remain unverified. The code-only listing has no identified data rows for those table entries; this is not evidence that the entries are absent from the ROM.

## Reproduce the width-aware listing check

From the pinned source checkout root, this analyzes only the generated code-only listing. Missing non-code resources and table data are zero-filled, so the test deliberately stops at the indirect jump:

```sh
python3 - <<'PY'
import sys
from pathlib import Path
sys.path.insert(0, 'scripts')
import cfg65816
import program_listing
image = program_listing.assemble(Path('recomp/program/usa.asm').read_text(encoding='utf-8'))
rom = cfg65816.LoRom(image)
summary = cfg65816.Analyzer(rom, state_limit=10000).analyze(0x80cc35, 1, 0)
for pc in sorted(summary.instructions):
    if 0x80cc35 <= pc <= 0x80cc3f:
        mode = sorted(summary.modes[pc])[0]
        insn = cfg65816.decode(rom, pc, *mode)
        print(f'{pc:06X}', insn.text(), mode)
print('states', summary.states, 'stops', summary.stops)
PY
```

Observed decode: `80CC35 JSR $E8B9`, `80CC38 ASL A`, `80CC39 XBA`, `80CC3A LDA #$00`, `80CC3C ROL A`, `80CC3D XBA`, `80CC3E TAX`, and `80CC3F JMP ($E5A4,x)`; every listed instruction is M1/X0. The walker reports 15 states and stops at the dynamic indirect jump.
