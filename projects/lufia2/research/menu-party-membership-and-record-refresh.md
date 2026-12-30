# Menu party membership and record refresh

## Scope and evidence

This report follows the four-entry menu party list through add/remove, record-pointer refresh, status clearing, and selected recovery helpers. Evidence is the pinned recovered C source `lib/lufia2-decomp/src/party/party_records.c`, WRAM definitions in `src/system/wram.h`, and the corresponding USA listing around bank-$81 offsets `$F5ED-$F7BD` in `recomp/program/usa.asm`.

“Confirmed” below means present in those checked-in source/listing paths. It does not mean ROM table values or live game behavior were verified.

## Confirmed source facts

- The menu-side party list uses a count byte at WRAM `$0A7A`, four ID bytes beginning at `$0A7B`, and four rebuilt record-pointer words beginning at `$0A80`. This is a four-slot working list, not the seven-record roster traversal or the separate follower trail.
- Add scans slots 0 through 3. It treats an entry with bit 7 set as an available slot, rejects an ID already found, and returns a distinct full-list result if no slot matches. On insertion it writes the ID, increments `$0A7A`, and calls the pointer rebuild. The exact player-facing meaning of the return codes is not assigned here.
- Remove searches for the first matching ID. If the count is zero after decrement, it returns the source's empty-list result without shifting. Otherwise it shifts subsequent IDs left through the four-slot array, writes `$FF` to the final slot, rebuilds pointers, and reports success. This is the source loop behavior; it does not establish how callers ensure the requested ID is valid.
- Pointer rebuild processes exactly four entries. For IDs whose bit 7 is clear, it masks to the low byte, doubles the ID to index the 16-bit table at `$85:9EBA`, and stores the fetched word in the matching `$0A80` slot. IDs with bit 7 set produce a zero pointer. This explains why the add scan can use a high-bit-marked byte as its open-slot condition.
- Status clear visits the four pointer slots and writes zero to record offset `$0F` only for nonzero record pointers.
- The combined recovery helper copies two 16-bit maximum/current pairs in every nonzero party record: `$25 -> $11` and `$27 -> $13`. The two narrower entry points copy only one pair each. Recovery is skipped when status byte `$0F` has bit `$04` set. The combined helper increments the recovery counter at `$0B59` and backs it down if the increment wrapped to zero.
- The USA listing contains the matching byte-width list scan/shift and the record-pointer table lookup. The recovered C reproduces the relevant 65816 width changes for these paths; concrete table contents at `$85:9EBA` are data, not recoverable from this listing excerpt.

## Boundaries and unknowns

- The low-byte character-ID namespace, actual table entries, and whether every stored ID is a valid table index need ROM/data confirmation.
- The source shows a four-slot menu list, but callers and story-specific party assembly determine when it is populated. This report does not infer a maximum story roster.
- The bit-$04 status gate is a machine-level condition. A player-facing label or a general status meaning is not established by this path alone.
- No original ROM, SRAM, or live runtime fixture was available for this trace. No behavior beyond the listed source/listing paths is claimed.

## Reproduction pointers

Inspect `src/party/party_records.c` functions `Lufia2PartyAddMenuMember`, `Lufia2PartyRemoveMenuMember`, `Lufia2PartyPointers`, `Lufia2PartyClearStatuses`, and the three `Lufia2PartyRestore*` entries; compare to the USA listing around `$81:F5ED`, `$81:F60B`, `$81:F78D`, and `$81:F7BD`.

## Synthetic membership-capacity checks

`tools/party_menu_membership_capacity_test.c` runs the actual add/remove and pointer-rebuild routines over a synthetic WRAM bus. It adds four distinct IDs and checks the four rebuilt pointers, confirms a duplicate and fifth ID return the source's distinct rejection values without changing the list, removes a middle entry and verifies compaction/pointer refresh, then confirms attempting to remove the final entry returns the empty-list result and leaves state unchanged. All 27 assertions pass. This verifies the reconstructed source paths against controlled table bytes; IDs and record offsets are synthetic and do not identify story characters or runtime roster contents.
