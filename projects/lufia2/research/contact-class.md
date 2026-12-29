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
5. The result is stored at `$7F:F8A1`. The routine also stores the contact mode/source at `$7F:F8A3` and the actor's resource slot, calculated as actor ID minus `$50`, at `$7F:F8A4`.
6. The routine then calls `$83:83EB`, reconstructed as `Lufia2FieldBattleTransition`.

The masks force table indexes to one of `0, 2, 4, 6`. The accumulator is explicitly put in 8-bit mode for the facing operations. The exact byte-add behavior should be read alongside the emulated CPU helper semantics before translating it to a host-language type.

## Confirmed battle-setup consumer

The contact class is read in `lib/lufia2-decomp/src/battle/battle_setup_internal.c` by `BattlePrepareOpening`, called by the `$81:8000` battle setup routine. It first checks `$7F:F8A3` (contact source/mode). Only when that byte is zero does it read the class at `$7F:F8A1` and apply these cases:

- `$7F`: set formation marker to `$FFFF`, control flags to 1.
- `$80`: set formation marker to `$FFFF`, control flags to 2.
- `$3F`: call the battle random scaler with argument 2; if the returned value is nonzero, set marker `$FFFF` and control flags to 1.
- `$BF`: same random check, but control flags become 2.
- Other values leave the initialized marker/control flags at 0/3.

This proves specific downstream effects for these four class values in the zero-source branch. It does not prove which table orientations yield them or the narrative/encounter meaning of each class. When source is nonzero, this selector branch is skipped.

## Source writers and context

The value `$FF` at `$7F:F8A3` is an explicit sentinel on scripted encounter paths:

- `Lufia2FieldEncounterHandoff` in `src/field/encounter.c` writes `$FF` and calls `$83:83EB`.
- `StartBattle` in `src/text/text_menu_commands.c` also writes `$FF`, puts the next text byte in `$7F:F8A4`, and invokes the battle setup child `$83:845B`.

That distinguishes this sentinel path from the `source != $FF` post-battle actor path. The contact publisher writes a direct-page-derived value to source and the selected actor slot to resource, so its exact source value depends on the native caller's DP state and remains to be confirmed through caller context.

The same WRAM fields are reused by the world-map encounter flow: `src/world/world_scene.c` writes `$7F:F8A2` as its result, `$7F:F8A3` as encounter-enabled state, and `$7F:F8A4` as the selected group. Interpret these bytes only with the active scene path; they are not globally typed variables.

## Field transition and post-battle handling

In `src/field/field_battle_transition.c`, `Lufia2FieldBattleTransition` waits for the field column-upload count and runs children at `$80:93FE`, `$83:8E66`, and `$83:845B`. After the battle result branch, it reads `$7F:F8A3`:

- when that byte is not `$FF`, it calls `$83:B8BF` after transition setup;
- when it is `$FF`, it skips that actor-contact probe.

The encounter resume code in `src/field/encounter.c` uses neighboring fields `$7F:F8A2` (encounter type), `$7F:F8A3` (source), and `$7F:F8A4` (resource). For non-`$FF` source, type 1 calls `$80:93FE`; it then calls an actor routine using resource + `$50`; type 2 selects the mark path at `$8E:BAE7`, while other types select hide at `$8E:BB17`. For source `$FF`, it follows a separate post-battle flag path. These branches establish post-battle handling of the neighboring fields. They do not further decode the class byte.

## Remaining evidence gap

The USA listing references both facing tables but does not show their payload in the inspected region. The file generator's documentation says unlisted ROM regions are zero-filled and the resulting image cannot run the game. Concrete table entries and their orientation mapping therefore remain **unknown**. We know how four resulting class values affect one battle setup path, but not how the facing tables produce them or whether other classes have uses elsewhere.

Next, recover the actual table bytes from a complete, authorized ROM image or complete data-bearing disassembly. Confirm the contact publisher's direct-page value at its caller, and characterize actor-contact and scripted-battle paths separately. Runtime observations should be recorded separately and must identify the exact ROM checksum.

## Reproduction

From the pinned local checkout:

- inspect `lib/lufia2-decomp/src/field/field_actor_contact.c` at `PublishActorContact`;
- inspect `lib/lufia2-decomp/src/field/field_battle_transition.c` at `Lufia2FieldBattleTransition`;
- inspect `lib/lufia2-decomp/src/field/encounter.c` at `ResumeFieldAfterBattle`;
- inspect `lib/lufia2-decomp/src/text/text_menu_commands.c` at `StartBattle`;
- inspect `lib/lufia2-decomp/src/battle/battle_setup_internal.c` at `BattlePrepareOpening`;
- inspect `lib/lufia2-decomp/src/world/world_scene.c` for the separate world encounter fields;
- inspect `recomp/program/usa.asm` for `LDA $83B9FE,X` and `LDA $83B9F6,X`;
- inspect `scripts/program_listing.py` docstring, which states that non-program data is zero-filled.

This conclusion is static-source backed; no runtime test or ROM execution was used.
