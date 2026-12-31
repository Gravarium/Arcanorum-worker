# Map-logic handlers without local byte-ID annotations

## Result

The enum inventory in [the byte-label report](event-opcode-byte-label-inventory.md) has 17 handler constants without an inline command-byte annotation. Their source handler targets and local dispatcher routes can still be joined from `event_script_internal.h` and `field_event_script.c`. The address column is a handler target, not a command ID.

| Handler constant | Target | Source dispatcher route |
| --- | ---: | --- |
| `EVENT_OP_UPDATE_OBJECT_REGION` | `$80:D03D` | `EventScriptOpcode` → `Lufia2EventObjectRegionOpcode` |
| `EVENT_OP_UPDATE_OBJECT_REGION_ALT` | `$80:CDD2` | `EventScriptOpcode` → `Lufia2EventObjectRegionOpcode` |
| `EVENT_OP_COPY_OBJECT_REGION` | `$80:D051` | `EventScriptOpcode` → `Lufia2EventObjectRegionOpcode` |
| `EVENT_OP_UPDATE_OBJECT_REGION_VALUE` | `$80:D065` | `EventScriptOpcode` → `Lufia2EventObjectRegionOpcode` |
| `EVENT_OP_UPDATE_OBJECT_REGION_AT` | `$80:D087` | `EventScriptOpcode` → `Lufia2EventObjectRegionOpcode` |
| `EVENT_OP_UPDATE_OBJECT_AREA` | `$80:CE1B` | `EventScriptOpcode` → `Lufia2EventObjectAreaOpcode` |
| `EVENT_OP_COPY_OBJECT_AREA` | `$80:CE27` | `EventScriptOpcode` → `Lufia2EventObjectAreaOpcode` |
| `EVENT_OP_UPDATE_OBJECT_SIZE` | `$80:CE33` | `EventScriptOpcode` → `Lufia2EventObjectAreaOpcode` |
| `EVENT_OP_DRAW_OBJECT_AREA` | `$80:D01D` | `EventScriptOpcode` → `Lufia2EventObjectAreaOpcode` |
| `EVENT_OP_COPY_OBJECT_RECORD` | `$80:CDD9` | `EventScriptOpcode` → `Lufia2EventCopyObjectRegion` |
| `EVENT_OP_REFRESH_PARTY` | `$80:D5BC` | `EventScriptOpcode` → `Lufia2EventRefreshOpcodeWithServices` |
| `EVENT_OP_REFRESH_PARTY_CLEAR_MODE` | `$80:D5EB` | `EventScriptOpcode` → `Lufia2EventRefreshOpcodeWithServices` |
| `EVENT_OP_CENTER_LAYERS` | `$80:DB9D` | `EventScriptOpcode` → `Lufia2EventRefreshOpcodeWithServices` |
| `EVENT_OP_BEGIN_SCENE_CONTROL` | `$80:D6B4` | `EventScriptOpcode` → `Lufia2EventControlOpcode` |
| `EVENT_OP_APPLY_AREA_TRANSITION` | `$80:E50B` | actor/object fallback → `Lufia2EventActorOpcode` |
| `EVENT_OP_IMMEDIATE_SOUND` | `$80:D2BB` | actor/object fallback → `Lufia2EventActorOpcode` |
| `EVENT_OP_CONDITIONAL_OBJECT_REGION` | `$80:D5F2` | actor/object fallback → `Lufia2EventActorOpcode` |

`EventScriptOpcode` explicitly recognizes the first 14 entries above before its actor/object fallback. The last three are explicit cases in `Lufia2EventActorOpcode`. This confirms that the constants have source-level consumers; it does not establish that each is reachable from a retail script byte.

## Evidence boundary and external ID resolution

The local listing shows `JMP ($E5A4,X)` at `$80:E5A4` (`recomp/program/usa.asm:8066`), and local C computes the command-table offset as byte ID multiplied by two. The independent public disassembly `verdite-project/lufia-2-disasm` explicitly identifies this same address as `LogicCommandTable`, with map-logic interpreter `Logic_Run` at `$80:CBAE` and byte-ID domain `$00..$BE`. This corrects the earlier categorization of the local dispatcher as narrative event-script dispatch: the local source name `EventScriptOpcode` is not sufficient evidence for narrative-script semantics.

The pinned listing has no data rows for the pointer payload. Its separate pinned game-data layout places `$80:E5A4` inside type-6 (`tables.dat`) run 87, yielding an inferred 191 two-byte slots. The external command catalog independently documents a `$00..$BE` (191-slot) map-logic domain, strongly matching that extent. Neither source provides the absent workspace ROM bytes for independent verification.

The external catalog resolves the 17 unannotated IDs by name: `$06 put`, `$0B sound`, `$0E put_above`, `$1A exit`, `$1F put_xy`, `$7A put_plain`, `$8C persons_step`, `$8D copy_area`, `$8E copy_block`, `$8F chest`, `$90 redraw_area`, `$91 put_hidden`, `$92 copy_area_hidden`, `$A8 put_var`, `$B9 free_picture`, `$BB story`, `$BE camera_party`. The ten additional IDs in local comments (`$07,$2C,$2D,$2E,$56,$62,$93,$9B,$AC,$AD`) match external documentation that those IDs behave as `end`. This resolves command ID/name coverage for all 191 slots. The 17 local handler constants still cannot be paired one-to-one with those command names based on matching counts alone; exact pointer words are still needed for that handler-target join and for retail reachability.

The original local source check is reproducible with:

```sh
rg -n 'E5A4|e5a4|EventScriptOpcode' projects/lufia2/upstream/Lufia2SNESRecomp/lib/lufia2-decomp/{metadata,docs,src}
rg -n 'org \$80E5|\$80:E5A4|JMP \(\$E5A4,X\)' projects/lufia2/upstream/Lufia2SNESRecomp -g '*.asm' -g '*.txt' -g '*.csv'
```

The searches locate the local dispatcher and listing instruction; they do not read ROM bytes. Run-table arithmetic and local comment-hole listing are reproduced by:

```sh
python3 projects/lufia2/tools/event_opcode_data_span.py
```

The output deliberately labels its 17 byte values as candidates and leaves handler joins unresolved.

## Reproduce

From the archive checkout root:

```sh
python3 projects/lufia2/tools/event_opcode_inventory.py
```

The output names the 17 constants. Their target addresses and dispatcher family are recorded above from the pinned header and dispatcher source. This remains source-only; no ROM bytes or runtime scripts were read.
