# Object-bit pool boundary

## Source contract

The pinned `field_object_bits.c` implementation stores the operand byte at direct-page `$55`, computes the backing byte index as `id >> 3`, and selects a one-bit mask from the byte table at `$80:BE45` using `id & 7`. Test, set, and clear then access `WRAM_FIELD_OBJECT_STATE_BITS` at `$7F:D095 + byte_index`. The helper contains no check that the byte index is below the nine-byte save-state span declared by `field_save_state.c`.

Therefore IDs `$00..$47` address the saved nine-byte pool. ID `$47` reaches byte 8, mask `$80`; ID `$48` reaches byte 9, which is immediately after the declared pool. This is an address calculation fact. It does not show that game event data uses ID `$48` or that the adjacent byte is otherwise invalid during every call.

The object-bit pool is separate from the map-header State/Properties arrays. Do not interpret this helper as modifying map-record bytes 7 or 8; see [map object records and runtime slots](map-object-records-and-runtime-slots.md).

## Synthetic boundary test

`tools/object_bit_pool_boundary_test.c` calls the actual exported set/test/clear helpers on a zero-initialized 24-bit synthetic memory bus and supplies the eight mask-table bytes explicitly. It verifies:

- ID 71 (`$47`) sets, tests, and clears bit 7 of pool byte 8.
- Sentinel bytes before and after that target remain unchanged during the ID 71 set.
- ID 72 (`$48`) set addresses byte 9, outside the nine-byte saved span.
- The exported helpers return at the expected native return boundaries.

The harness passed all four checks after a clean configure and full `lufia2_decomp` static-library build. Build and invocation commands are in the [project README](../README.md). This harness does not use a ROM, prove authored ID reachability, validate save/load contents, or exercise full event/text script dispatch.

## Remaining questions

- What object-bit IDs occur in original event or text data?
- Is byte 9 intentionally shared with another live field at all callsites?
- Does the original US ROM match the pinned listing/source contract?

These require the matching ROM/data or runtime evidence, which was not present in the workspace for this check.
