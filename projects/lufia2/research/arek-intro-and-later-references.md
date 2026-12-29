# Arek after the intro: source search and limits

**Question:** Is there evidence in the checked project that Arek, the god seen in the opening, appears again later or has an unused scene, trigger, or asset?

## Scope checked

- Main reconstruction checkout `Cellenseres/Lufia2SNESRecomp` at `8c0c315d036ce38f48c18c1c766c78c7082e180b`.
- Its pinned static decompilation `Cellenseres/Lufia2Decomp` at `91041650eadc44c80801a24eca026ecf43689590`.
- Indexed source/document searches for `Arek`, `Alek`, `Daos`, and intro/story terms; relevant intro/NMI source references and repository documentation.

## Findings

### Verified

- The source/docs search finds **Arek Daos Shrine** as a named story-location group in `ENHANCEMENTS.md`. This is evidence for a later location bearing Arek's name, not evidence that the god character appears there.
- The same checkout's shrine graphics notes say the five Daos Shrine maps retain their original layouts, definitions, properties, and pixels; scripts, actor records, palettes, executable code, and non-resource data are unchanged by that graphics repair. This establishes that map/script/actor data are separate resources, but does not identify any Arek actor or script.
- The port contains an intro NMI scene path at native entry `$80:92A4`; its source references identify the intro scene/rendering mode. The inspected text does not identify character-specific intro payloads or any later Arek event.
- The checkout documentation says the game text is extracted from a user-selected ROM into `gamedata/`; exported text files contain ROM-derived text and are not part of this source archive. The static source search therefore does not inspect the complete dialogue/script payload.

### Not found in the checked text source

The searched, indexed source and documentation do not provide a named Arek character record, later Arek dialogue, Arek-specific trigger, or explicit unused Arek resource. Search absence is limited evidence: packed ROM data, numeric resource IDs, and unlabelled graphics can contain content without the words “Arek” or “Alek”.

## Assessment

**Current answer:** the project supports one later connection by name—the Arek Daos Shrine—and does not currently prove another on-screen appearance or a hidden/unused Arek event. There is not enough data here to rule one out.

**Needed to settle the question:** inspect the exact authorized USA ROM's extracted text and map/actor/event tables, then cross-reference numeric resource IDs and references to the shrine's scripts. The source checkout alone omits those payloads. Do not infer a cut scene or unused asset from the shrine name.

## Evidence references

- `ENHANCEMENTS.md`: story map groups including Arek Daos Shrine.
- `patches/SHRINE_GRAPHICS.md`: five Daos Shrine map data and unchanged scripts/actors in the graphics repair.
- `scripts/TRANSLATIONS.md`: ROM-derived `gamedata/text-<name>.dat` and export workflow; extracted text should not be shared.
- `src/lufia2_battle.c` / intro scene references: native intro NMI entry `$80:92A4`; this only establishes an intro rendering path, not character content.
