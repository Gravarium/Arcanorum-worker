# Event handlers without byte-ID annotations

## Result

The enum inventory in [the byte-label report](event-opcode-byte-label-inventory.md) has 17 handler constants without an inline script-byte annotation. Their source handler targets and native dispatcher routes can still be joined from `event_script_internal.h` and `field_event_script.c`. The address column is a handler target, not a script opcode ID.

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

## Evidence boundary

The main ROM-side dispatcher is `JMP ($E5A4,X)` at `$80:E5A4`; the checked-in USA listing shows the instruction at `recomp/program/usa.asm:8066`, immediately after `TAX`. The source model computes the table offset as the byte opcode multiplied by two and reads a 16-bit handler from bank `$80` (`field_event_script.c`, `PrepareEventOpcode` and `EventOpcodeHandler`). This establishes the dispatch mechanism, but not the table's payload.

The pinned listing has no data rows for the pointer payload at `$80:E5A4`, and the targeted metadata/docs/source search found no separate event dispatch table definition. The separate pinned game-data layout does provide a structural boundary: using its LoROM offset formula, `$80:E5A4` maps to image offset `$0065A4`, inside type-6 (`tables.dat`) run 87, which starts at `$00659E` and ends at `$006722`. From the dispatch-table base to that run boundary is `$017E` bytes, or 191 two-byte slots. This is **inferred capacity**, not verified table extent; type 6 identifies table data generally and the raw bytes are absent.

The opcode comments explicitly annotate 174 distinct IDs, all inside candidate range `$00..$BE`. Taking the 191-slot capacity as the candidate domain leaves these 17 byte IDs without comments: `$06`, `$0B`, `$0E`, `$1A`, `$1F`, `$7A`, `$8C..$92`, `$A8`, `$B9`, `$BB`, `$BE`. There are also 17 handler constants without byte annotations. The matching counts do not prove a one-to-one pairing: the raw pointer words are needed to join each candidate ID to a handler target, establish actual table extent, or prove authored-script reachability. Existing path reports for area transition, immediate sound, center layers, and object-region operations document behavior for selected handlers independently.

This check is reproducible with:

```sh
rg -n 'E5A4|e5a4|EventScriptOpcode' projects/lufia2/upstream/Lufia2SNESRecomp/lib/lufia2-decomp/{metadata,docs,src}
rg -n 'org \$80E5|\$80:E5A4|JMP \(\$E5A4,X\)' projects/lufia2/upstream/Lufia2SNESRecomp -g '*.asm' -g '*.txt' -g '*.csv'
```

The searches locate the source dispatcher and the single listing instruction; they do not read or synthesize ROM bytes. Run-table arithmetic and comment-hole listing are reproduced by:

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
