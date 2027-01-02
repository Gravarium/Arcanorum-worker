# Arek in Lufia II: evidence check

## Scope

This is a source-only negative search in the pinned checkout recorded in [SOURCE_BASIS.md](../SOURCE_BASIS.md): root commit `8c0c315d036ce38f48c18c1c766c78c7082e180b`, decomp submodule `91041650eadc44c80801a24eca026ecf43689590`, and platform submodule `25dc98101fa9fdc1aead9c8c0c75c154cf1958b6`.

Searched the checked-in English/Japanese text-support files, USA/Japan reconstructed program listings, decomp metadata and source, and available project-side assets/indexes for `Arek`, `Arec`, the Japanese spelling used in the query, and related `Daos` / intro / god terms. No original ROM or live emulator was available in this workspace, so this does not certify every encoded string, runtime branch, or unextracted graphic.

## Confirmed from the checked-in source

- The literal name `Arek` does not appear in the searchable game text/decomp source set. The only relevant source-tree hit is `Arek Daos Shrine` in the project enhancement/location list, which shows the place name is used by project documentation; it does not establish a second appearance of the character.
- The decompiled intro routine `$80:92A4` (`Lufia2IntroNmi`, `lib/lufia2-decomp/src/title/title.c`) is a bounded title/intro logo state machine. It scrolls rows, uploads the first and second logo tile sets, fades/holds, then finishes. This routine alone is not the whole narrative intro and says nothing about Arek appearing elsewhere.
- The tracked project-side asset files include an intro margin image and widescreen/map/UI resources. The current checked-in asset inventory does not expose a named Arek portrait, sprite, scene, or unused asset by that name.

## Assessment

There is **no positive source evidence yet** for an additional Arek scene, secret trigger, dialogue, or dormant character asset. This is a limited negative finding, not proof that no such content exists. A hidden or cut appearance could be represented by encoded text, anonymous graphics, a numeric event/script ID, or data not included in the checkout.

## What would resolve the remaining uncertainty

1. Obtain the exact US ROM in the active workspace and verify its checksum against the previously recorded reference before treating it as evidence.
2. Enumerate intro and event/dialogue tables from the ROM; search decoded names and all references to the candidate IDs, not just literal ASCII.
3. Trace every reference to Arek/Daos shrine related map, event, and character/resource IDs through callers and dispatch tables.
4. Compare decoded sprite/portrait/palette/tile resources for unmatched or unreferenced assets, then check whether any runtime path can load them.

Until those checks exist, classify “Arek appears again or has a hidden trigger” as **unknown**, not confirmed or disproven.

## Refreshed workspace asset check

The checked-in binary/asset scanner was rerun against the pinned source checkout. It examined 22 files totaling 3,506,133 bytes and found zero raw ASCII hits for `arek`, `arec`, or `daos`. A new two-test regression suite checks case-insensitive literal hits, supported file suffixes, and exclusion of `build/` and `.git/` paths; full Python discovery passes 47 tests. A recursive workspace search found no `.sfc` or `.smc` file. The only `.rom` suffix hits were 32-byte `msu1_demo_vanilla.rom` test fixtures under build directories, not a game image. This narrows the available local evidence but does not detect compressed/encoded strings, pointer-based references, unnamed graphics, or runtime-only appearances. The original-ROM follow-up remains blocked until an actual game ROM is mounted in this workspace.

## Current continuation check

Reran the checked-in scanner and its regression test from the current checkout: 22 opaque asset files / 3,506,133 bytes scanned, zero raw ASCII hits for `arek`, `arec`, or `daos`; both scanner tests pass. This reproduces the bounded negative asset result. It adds no evidence about encoded ROM text, numeric scene/event references, unlabelled graphics, or whether Arek appears in later story scenes. No exact US ROM is present for the data-dependent follow-up.
