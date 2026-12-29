# Arek after the intro: source search and limits

**Question:** Is there evidence in the checked project that Arek, the god seen in the opening, appears again later or has an unused scene, trigger, or asset?

## Scope checked

- Main reconstruction checkout `Cellenseres/Lufia2SNESRecomp` at `8c0c315d036ce38f48c18c1c766c78c7082e180b`.
- Its pinned static decompilation `Cellenseres/Lufia2Decomp` at `91041650eadc44c80801a24eca026ecf43689590`.
- Recursive case-insensitive search over the checkout's non-build text files for `Arek`, `Alek`, and `Daos`, plus targeted inspection of intro/NMI source references and repository documentation.

## Findings

### Verified

- The recursive text search found four files with these names: `ENHANCEMENTS.md` has the sole “Arek” match and names **Arek Daos Shrine** as a story-location group; `patches/SHRINE_GRAPHICS.md` and `scripts/european_import.py` mention Daos Shrine maps; `scripts/frue_import.py` says Foomy takes the place of Daos. No “Alek” match was found. The shrine name is evidence for a later location bearing Arek's name, not evidence that the god character appears there.
- The shrine graphics notes say the five Daos Shrine maps retain their original layouts, definitions, properties, and pixels; scripts, actor records, palettes, executable code, and non-resource data are unchanged by that graphics repair. This establishes that map/script/actor data are separate resources, but does not identify any Arek actor or script.
- The pinned decomp source implements intro NMI entry `$80:92A4` in `lib/lufia2-decomp/src/title/title.c`. It dispatches a state byte through a table at `$80:92B7` and handles scroll-row DMA, two logo-tile uploads from WRAM `$7E:2000` and `$7E:2800`, fades and hold timing. The routine establishes an intro rendering/state path; its C logic does not name Arek or identify the loaded pictures' semantic content.
- The checkout documentation says the game text is extracted from a user-selected ROM into `gamedata/`; exported text files contain ROM-derived text and are not part of this source archive. The static source search therefore does not inspect the complete dialogue/script payload.

### Not found in the checked text source

The searched text source does not provide a named Arek character record, later Arek dialogue, Arek-specific trigger, or explicit unused Arek resource. Search absence is limited evidence: packed ROM data, numeric resource IDs, and unlabelled graphics can contain content without the words “Arek” or “Alek”.

## Assessment

**Current answer:** the project supports one later connection by name—the Arek Daos Shrine—and does not currently prove another on-screen appearance or a hidden/unused Arek event. There is not enough data here to rule one out.

**Needed to settle the question:** inspect the exact authorized USA ROM's extracted text and map/actor/event tables, then cross-reference numeric resource IDs and references to the shrine's scripts. The source checkout alone omits those payloads. Do not infer a cut scene or unused asset from the shrine name.

## Evidence references

- `ENHANCEMENTS.md`: story map groups including Arek Daos Shrine.
- `patches/SHRINE_GRAPHICS.md`: five Daos Shrine map data and unchanged scripts/actors in the graphics repair.
- `scripts/frue_import.py`: Daos's resource ID is used by a Frue Lufia monster import comment; this does not establish an unused Arek character.
- `scripts/TRANSLATIONS.md`: ROM-derived `gamedata/text-<name>.dat` and export workflow; extracted text should not be shared.
- `lib/lufia2-decomp/src/title/title.c`: intro NMI state path at `$80:92A4`, table at `$80:92B7`, tile upload sources and fade/hold handlers.
