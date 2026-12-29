# Object-bit pool boundary

## Source contract

The pinned `field_object_bits.c` implementation stores the operand byte at direct-page `$55`, computes the backing byte index as `id >> 3`, and selects a one-bit mask from the byte table at `$80:BE45` using `id & 7`. Test, set, and clear then access `WRAM_FIELD_OBJECT_STATE_BITS` at `$7F:D095 + byte_index`. The helper contains no check that the byte index is below the nine-byte save-state span declared by `field_save_state.c`.

Therefore IDs `$00..$47` address the saved nine-byte pool. ID `$47` reaches byte 8, mask `$80`; ID `$48` reaches byte 9, which is immediately after the declared pool. This is an address calculation fact. It does not show that game event data uses ID `$48` or that the adjacent byte is otherwise invalid during every call.

The object-bit pool is separate from the map-header State/Properties arrays. Do not interpret this helper as modifying map-record bytes 7 or 8; see [map object records and runtime slots](map-object-records-and-runtime-slots.md).

## Reset and save/restore lifecycle

`Lufia2FieldResetObjectAnimation` (`$83:B512`) is not a nine-byte clear. Its callers enter with M=8 and X=16. The helper loads the 16-bit direct-page register value into A without changing M, starts X at 6, and executes two 8-bit stores at pool offsets `X` and `X+1`, then decrements X by two. The four iterations write offsets `6,7,4,5,2,3,0,1`; the value written is the low byte of D. Offset 8 is not written.

The pinned source identifies two direct call sites:

- `$83:8546` in `Lufia2FieldRunMapTransition` (`$83:84E1`) follows the transition setup sequence and calls the reset helper on the normal path.
- `$83:B2A5` in `LoadSessionMap` calls the helper after actor/setup work only when reload-flags bit `$20` is clear. If bit `$20` is set, the routine clears that flag and returns before this call.

`TransferFieldSaveBlocks` separately copies nine bytes at `$7F:D095` to or from the save payload. The USA listing's MVN count is `$0008`, which copies count-plus-one = nine bytes. Therefore save/restore includes offset 8, while the two reset loops described above do not. This proves offset 8 can survive these reset calls and participates in the saved transfer; it does not establish its initial value, whether it is intentionally preserved, or whether any authored event uses IDs `$48..$FF`.

Offset 8 is also a confirmed WRAM alias: `$7F:D09D` is named `WRAM_FIELD_LAST_MOVEMENT_DIRECTION`, and both `player_controller.c` and `field_player_actions.c` write it from the direct-page player direction. `field_item_regions.c` reads the same byte as `OBJECT_FACING` and branches specially on values 0 and 1. Thus object-bit IDs `$40..$47` select individual bits in storage also used for player movement/facing state. The sources establish physical reuse and these callsite behaviors; they do not establish which value domains can overlap in live play, whether authored object-bit IDs reach `$40..$47`, or whether the alias is intentional.

## Synthetic boundary test

`tools/object_bit_pool_boundary_test.c` calls the actual exported set/test/clear and reset helpers on a synthetic 24-bit memory bus and supplies the eight mask-table bytes explicitly. It verifies:

- ID 71 (`$47`) sets, tests, and clears bit 7 of pool byte 8.
- Sentinel bytes before and after that target remain unchanged during the ID 71 set.
- ID 72 (`$48`) set addresses byte 9, outside the nine-byte saved span.
- The reset helper writes offsets 0–7 from D's low byte and leaves offset 8 at its sentinel value.
- The exported helpers return at the expected native return boundaries.

The harness passed all five checks after a clean configure and full `lufia2_decomp` static-library build. Build and invocation commands are in the [project README](../README.md). This harness does not use a ROM, prove authored ID reachability, validate save/load contents, or exercise full event/text script dispatch.

## Remaining questions

- What object-bit IDs occur in original event or text data?
- Which call paths initialize/preserve the shared `$7F:D09D` byte before its first read?
- Do authored event/text operands use IDs `$40..$47`, and if so, how do their bit writes interact with movement/facing reads?
- Is the byte immediately after the pool (address `$7F:D09E`) otherwise shared at any bit-access callsite?
- Does the original US ROM match the pinned listing/source contract?

These require the matching ROM/data or runtime evidence, which was not present in the workspace for this check.
