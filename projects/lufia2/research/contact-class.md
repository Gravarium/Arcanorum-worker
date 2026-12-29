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
5. The result is stored at `$7F:F8A1`. The routine also stores the contact mode at `$7F:F8A3` and the actor's resource slot, calculated as actor ID minus `$50`, at `$7F:F8A4`.
6. The routine then calls `$83:83EB`, reconstructed as `Lufia2FieldBattleTransition`.

The masks force table indexes to one of `0, 2, 4, 6`. The accumulator is explicitly put in 8-bit mode for the facing operations. The exact byte-add behavior should be read alongside the emulated CPU helper semantics before translating it to a host-language type.

## What the next dispatcher proves

In `src/field/field_battle_transition.c`, `Lufia2FieldBattleTransition` waits for the field column-upload count and runs children at `$80:93FE`, `$83:8E66`, and `$83:845B`. After the battle result branch, it reads `$7F:F8A3` (the value published as contact mode/source):

- when that byte is not `$FF`, it calls `$83:B8BF` after the transition setup;
- when it is `$FF`, it skips that actor-contact probe.

The transition routine itself has no read of `$7F:F8A1` in its reconstructed C body. In the searched source modules, `$7F:F8A1` is written by the contact routine but has no other direct C read. This leaves the class consumer unresolved; a child call, indirect access, or not-yet-reconstructed native path may still read it.

The encounter resume code in `src/field/encounter.c` uses neighboring fields `$7F:F8A2` (encounter type), `$7F:F8A3` (source) and `$7F:F8A4` (resource). For non-`$FF` source, type 1 calls `$80:93FE`; it then calls an actor routine using resource + `$50`; type 2 selects the mark path at `$8E:BAE7`, while other types select hide at `$8E:BB17`. These branches establish post-battle handling of the neighboring fields. They do **not** prove what contact-class values at `$7F:F8A1` mean.

## Evidence gap

The USA listing references both table addresses but does not show the table payload in the inspected region. The file generator's documentation says unlisted ROM regions are zero-filled and the resulting image cannot run the game. Therefore the concrete entries and numeric contact-class meanings are **unknown from this evidence**. Do not infer the values from the indexes alone.

Next, search the full listing and every direct/indirect read of `$7F:F8A1`, trace children called from `$83:83EB`, and locate the actual table bytes from a complete, authorized ROM image or complete data-bearing disassembly. Runtime observations should be recorded separately and must identify the exact ROM checksum.

## Reproduction

From the pinned local checkout:

- inspect `lib/lufia2-decomp/src/field/field_actor_contact.c` at `PublishActorContact`;
- inspect `lib/lufia2-decomp/src/field/field_battle_transition.c` at `Lufia2FieldBattleTransition`;
- inspect `lib/lufia2-decomp/src/field/encounter.c` at `ResumeFieldAfterBattle`;
- inspect `recomp/program/usa.asm` for `LDA $83B9FE,X` and `LDA $83B9F6,X`;
- inspect `scripts/program_listing.py` docstring, which states that non-program data is zero-filled.

This conclusion is static-source backed; no runtime test or ROM execution was used.
