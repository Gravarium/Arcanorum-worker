# Event opcode handler-family routing

> **Scope correction:** this local route inventory follows `$80:E5A4`, which the external disassembly identifies as the map-logic command table. Local source names such as `EventScriptOpcode` are retained when referring to code symbols, but this report does not describe the separate narrative-script interpreter. See [the command-ID reconciliation](external-map-logic-reference.md).

## Result

A new [route inventory tool](../tools/event_opcode_route_inventory.py) compares the 162 `EVENT_OP_*` enum target constants against the field VM's three dispatch functions and two table-driven groups. On the pinned source checkout it finds every named constant in at least one route:

| Source route | Distinct handler constants |
| --- | ---: |
| `EventScriptOpcode` | 57 |
| `Lufia2EventActorOpcode` | 71 |
| `Lufia2EventConditionOpcode` | 17 |
| `kEventCompares` table | 12 |
| `kEventCellOps` table | 9 |
| Union across routes | 162 / 162 |

The per-route figures are not additive: four names are referenced by both the main script dispatcher and the actor/object dispatcher (`SPAWN_IN_AREA`, `PLACE_OBJECT`, `OBJECT_TILES_AT`, and `OBJECT_TILES_AT_POSITION`). The main dispatcher uses those references to account for expensive work before forwarding to the actor/object handler.

## Route structure

- `EventScriptOpcode` handles VM control/variable operations directly and routes object-region, object-area, scene-control, refresh, layer/camera, and other special entries to dedicated helpers. Variable compare handlers are selected through the 12-entry `kEventCompares` table.
- Its default path calls `Lufia2EventActorOpcode`, which routes actor placement/movement/action, spawn/hide/show, object interaction/push, point operations, and map-transition/sound handlers. Its default path calls `Lufia2EventConditionOpcode`.
- `Lufia2EventConditionOpcode` handles condition branches and cell/leader/object tests. Nine cell-condition handler constants are selected by `kEventCellOps`.

This accounts for source-level enum references and dispatch routing only. It does not show that the absent original `$80:E5A4` ROM table points every byte to these constants, and it does not prove authored scripts or runtime reachability.

## Reproduce

From the archive checkout root after initializing the pinned submodule:

```sh
python3 projects/lufia2/tools/event_opcode_route_inventory.py
```

Expected output:

```text
enum handler constants: 162
EventScriptOpcode: 57
Lufia2EventActorOpcode: 71
Lufia2EventConditionOpcode: 17
kEventCompares table: 12
kEventCellOps table: 9
unique routed constants: 162 / 162
unrouted enum constants: 0
```

Use `--source-root PATH` when the pinned checkout is elsewhere.
