# Event opcode byte-label inventory

> **Scope correction:** these are byte IDs for the local `$80:E5A4` dispatcher, which the external map-logic disassembly identifies as `LogicCommandTable`, not evidence of narrative event-script IDs. The external catalog resolves the remaining 17 IDs; see [the map-logic reconciliation](external-map-logic-reference.md).

## Result

Ran [`tools/event_opcode_inventory.py`](../tools/event_opcode_inventory.py) against the pinned checkout identified in [SOURCE_BASIS.md](../SOURCE_BASIS.md). It inspects only the `EventOpcodeHandler` enum and its inline byte-ID comments.

| Measure | Result |
|---|---:|
| Handler constants in enum | 162 |
| Handler constants with opcode-ID comments | 145 |
| Handler constants without opcode-ID comments | 17 |
| Distinct byte IDs explicitly named or ranged in comments | 174 |
| Byte IDs assigned to multiple different constants | 0 |

Two constants intentionally cover multiple byte IDs: `EVENT_OP_END` covers 11 IDs (`$00,$07,$2C-$2E,$56,$62,$93,$9B,$AC,$AD`) and `EVENT_OP_POINT_ARITHMETIC` covers `$41-$54` (20 IDs). A separate targeted search found all 162 enum constant names referenced somewhere in `lib/lufia2-decomp/src/field/*.c`; that confirms source use, not table reachability.

## Interpretation

The inventory shows that one handler can serve several byte IDs, and that 17 handler constants have no byte-ID annotation in this enum. The comments explicitly label 174 of the 256 possible byte values. The remaining bytes are **not classified as unimplemented** by this result: some may be routed through other VM families, represented elsewhere, or simply lack a label in this enum.

Because the exact ROM is unavailable in the active workspace, this does not inspect the `$80:E5A4` table bytes, identify all table aliases, establish authored-script reachability, or prove runtime behavior. The list is a reproducible source-comment inventory, not a complete ROM opcode map.

## Reproduce

From the archive checkout root after initializing `projects/lufia2/upstream/Lufia2SNESRecomp`:

```sh
python3 projects/lufia2/tools/event_opcode_inventory.py
```

Expected output includes 162 handler constants, 145 constants with byte-ID comments, 17 without, and 174 explicitly labeled byte IDs. Override the source location with `--source-root PATH` if the pinned checkout is elsewhere.
