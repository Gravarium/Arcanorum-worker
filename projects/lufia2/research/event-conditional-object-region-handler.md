# Field event conditional object-region handler

## Scope and evidence

This source trace follows the handler represented by `EVENT_OP_CONDITIONAL_OBJECT_REGION` in the pinned `Lufia2Decomp` checkout. The handler address is `$80:D5F2`; this is the reconstructed dispatch target, not a confirmed event-script byte value. No original ROM bytes or runtime event trace were available.

## Confirmed source path

1. The handler reads one event byte and saves it as the conditional object ID. The service form obtains the same byte through the event reader child.
2. It loads a 16-bit list offset from `$7E:D1A0`, switches the data bank to `$91`, and scans from `$91:B8B5 + offset`. Each examined candidate advances Y by three bytes. The first byte is masked with `$1F` before comparing with the event operand; `$FF` terminates the search.
3. If no matching ID is found before the terminator, it stores the requested ID at `$7E:120A` and follows the missing-object message path through `$85:8415`. The non-service path returns to the event interpreter after that message call.
4. On a match, it stores the low-five-bit record ID in `WRAM_FIELD_SELECTED_OBJECT_RECORD_ID`, loads that record's action header (`$83:87A3`) and region header (`$83:8874`), then calls the condition selector/resolver (`$8E:C338` and `$8E:C34F`).
5. The selected record pointer is retained in direct-page scratch. The resolver returns an event-flag bitmask in A and byte index in X. `BIT` against `$7E:093B + X` chooses the coordinate pair: when the bit test is nonzero, offsets `+2/+4`; when it is zero, offsets `+6/+8`. These 16-bit values become the working object Source-X and Width. The handler also copies record byte `+1` into the object flags, calls `Lufia2FieldUpdateEventObjectRegion` at `$80:D0BA`, restores Y and DB, and returns to the next event opcode.

`tools/event_chest_missing_object_service_test.c` executes the exported service form in two cases: a `$FF` terminator at the initial offset, and a nonzero offset followed by two nonmatching three-byte records and then `$FF`. It records the actual list-byte reads and checks the three-byte scan stride. Both cases reach `$85:8415` with `X=$8743` while DBR is `$91`, then return to the event boundary with the requested ID in `$7E:120A`, Y advanced by one, and the caller's DBR/stack restored. This demonstrates the pinned C service path only; it does not determine what DBR the external catalog's `$86:8743` notation intended or verify the absent `$E5A4` pointer word.

`tools/event_chest_matched_object_service_test.c` follows the match branch through the actual service, `Lufia2FieldSelectObjectCondition`, `Lufia2FieldResolveObjectCondition`, and `Lufia2FieldUpdateEventObjectRegion`. Synthetic three-byte-list data with object ID `$0D` and flag `$29` runs six cases: ordinary and extended condition selectors, each with its resolved mask present or absent, plus two matches beginning at a nonzero list offset after two preceding three-byte entries. The nonzero-offset fixtures carry the extended marker in the target list entry, which the search masks for comparison but the selector later uses as condition metadata. The extended selector moves the tested event-flag byte index by 32; both ordinary and extended cases therefore choose the record's `+2/+4` pair when the selected mask is set and `+6/+8` when clear. The cases preserve the selected record ID, condition-extension state, object flags, child order, script cursor, DBR, and stack through the `$80:CC35` service boundary. Each also confirms the actual region updater reaches `$80:D111` and performs attribute writes. The action/region header child bodies remain controlled returns, so authored header lookup and rendered pixel parity remain unverified.

## Update and presentation path

`Lufia2FieldUpdateEventObjectRegion` first saves the currently working region. With flag `$02`, it calls `Lufia2FieldMarkRegionObjects`, stores the returned accumulator in `WRAM_FIELD_REGION_CHANGED_FLAGS`, and branches on its negative flag. The mark helper scans 48 slots and, for each already-active slot whose X/Y is in the half-open region, ORs `$01` into that slot's flags. Therefore the caller's negative result indicates at least one active in-region slot was newly marked. The remove routine selects slots satisfying both the active sign bit `$80` and mark bit `$01`; after copying the object tiles and clearing its attributes, the caller restores the saved region and then invokes the restore routine. Restore uses the same two-bit selector, clears `$01` before loading the object header and placing the pending object, then the caller restores the saved region again. This is a source-confirmed selection/state sequence; exact user-facing flag meaning is still unassigned.

`field_event_object_region_update_test.c` has three actual-update fixtures: empty, a 1×1 `$02` region, and an overlapping active pending slot. The overlap fixture sets up a synthetic header-list row and pending tile word, then lets the real mark, remove, region-copy, attribute, restore, and pending-placement functions execute; it reaches `$80:D111`, leaves the slot flag at `$80` (mark bit `$01` cleared), and produces additional attribute writes. A separate assertion still checks the non-overlap 1×1 case's exact attribute write `$7E:4062=$57`. The test then mutates the working fields and verifies `Lufia2FieldRestoreObjectRegion` restores packed position/DP bytes, source, size, and flags. These fixtures validate source behavior with synthetic inputs only; authored record matches and rendered pixel parity remain unknown.

`tools/field_initial_object_region_apply_test.c` now calls the actual `$83:873F` initial-region wrapper with two controlled `$83:8874` header outcomes. Carry clear returns after the header check and leaves the working Source-X/Width unchanged; carry set consumes the synthetic record words at `X+$02/X+$04`, then calls the tile-copy and region-tile children in order. The harness verifies the two branch paths, values, return PC, DB and stack. Its header and tile children are stubs, so this is not evidence that a retail record is found or that the rendered object pixels match.

The associated service entry `Lufia2FieldUpdateConditionalObjectRegion` invokes the same handler with a child reader. It checks the cell-probe CPU context and reports child unwinds/handoffs through the source runtime boundary; it is not a second independent opcode implementation.

## Limits

- The exact script byte that selects `$80:D5F2`, actual condition-list offset values, and authored three-byte list entries are data-dependent and unverified.
- The selector/resolver names and calls are established, but the semantic meaning of each record field and the authored map-level result are not fully assigned.
- This path updates object-region working state; it does not by itself prove a visible object change or any particular NPC/trigger behavior.
- No ROM-backed test, event playback, or timing validation was run.

## Reproduction

Inspect `src/field/field_event_actors.c` around `EventOpConditionalObjectRegion` and `Lufia2FieldUpdateConditionalObjectRegion`, plus the handler constant in `src/field/event_script_internal.h`, at the exact revisions in [SOURCE_BASIS.md](../SOURCE_BASIS.md).
