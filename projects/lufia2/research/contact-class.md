# Field contact-class calculation

## Verified behavior

Source: `lib/lufia2-decomp/src/field/field_actor_contact.c`, function `PublishActorContact`. The corresponding generated listing is `recomp/program/usa.asm` around listing lines 48115–48135. Memory-map metadata names the lookups at `$83:B9F6` and `$83:B9FE`.

1. The routine compares the player's and actor's tile coordinates and derives a direction value (the direction is kept in an 8-bit direct-page temporary).
2. It computes the actor-facing lookup index:
   `indexA = (4 + direction - actorFacing) & 6`.
3. It reads one byte from the table at `$83:B9FE + indexA` and stores it in direct page.
4. It tests actor flag mask `$10` at `$7E:1291 + actor slot`.
   - If the bit is clear, the contact class is `$FF`.
   - If the bit is set, it computes `indexP = (playerFacing - direction) & 6`, reads one byte from `$83:B9F6 + indexP`, then adds the saved actor-facing table byte using 8-bit accumulator arithmetic.
5. The result is stored at `$7F:F8A1` (WRAM address as represented by the source). The routine also stores the contact mode at `$7F:F8A3` and the actor's resource slot, calculated as actor ID minus `$50`, at `$7F:F8A4`.
6. The routine then calls the child at `$83:83EB`.

The masks force table indexes to one of `0, 2, 4, 6`. The accumulator is explicitly put in 8-bit mode for the facing operations. The exact byte-add behavior should be read alongside the emulated CPU helper semantics before translating it to a host-language type.

## Evidence gap

The USA listing references both table addresses but does not show the table payload in the inspected region. The file generator's documentation says unlisted ROM regions are zero-filled and the resulting image cannot run the game. Therefore the concrete entries and numeric contact-class meanings are **unknown from this evidence**. Do not infer the values from the indexes alone.

## Open trace

Continue from the child call at `$83:83EB` and trace the consumer of WRAM `$7F:F8A1`, including which values start a field encounter, which values trigger a script, and how the actor resource slot affects dispatch. Then locate the actual table bytes from a complete, authorized ROM image or a complete data-bearing disassembly. Runtime observations should be recorded separately and must identify the exact ROM checksum.

## Reproduction

From the pinned local checkout:

- inspect `lib/lufia2-decomp/src/field/field_actor_contact.c` at `PublishActorContact`;
- inspect `recomp/program/usa.asm` for `LDA $83B9FE,X` and `LDA $83B9F6,X`;
- inspect `scripts/program_listing.py` docstring, which states that non-program data is zero-filled.

This conclusion is static-source backed; no runtime test or ROM execution was used.
