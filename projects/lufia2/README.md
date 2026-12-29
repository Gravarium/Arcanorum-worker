# Lufia II reconstruction archive

This folder keeps the investigation notes, reproducible source pins, and progress record for the Lufia II SNES analysis. It is an archive for the separate game project; it is not part of the CMS.

## Contents

- [Project state](PROJECT_STATE.md): what is available, what has been examined, and current limits.
- [Coverage and evidence](COVERAGE.md): system-by-system status with facts, hypotheses, and unknowns kept separate.
- [Source basis and reproducibility](SOURCE_BASIS.md): repository/submodule revisions and local build evidence.
- [Source inventory](SOURCE_INVENTORY.md): upstream docs and implementation areas indexed for continuation.
- [Graphics PPU capture and offload](research/graphics-ppu-capture-and-offload.md): current graphics-path investigation.
- [Actor and object script lifecycles](research/actor-and-object-script-lifecycles.md): event VM dispatch and object lifecycle notes.
- [Audio SPC command and data paths](research/audio-spc-command-and-data-paths.md): host/APU boundary and audio data transfer notes.
- [Host settings, console reset, and persistence](research/host-settings-console-reset-persistence.md): separates INI settings, console reset, SRAM preservation, and derived host state.
- [Game saves, SRAM, and host savestates](research/game-save-sram-and-state-separation.md): maps original four-file encrypted SRAM records and keeps them distinct from host snapshots.
- [Capsule monster data, growth, and feeding](research/capsule-monster-data-growth-and-feeding.md): maps the saved records, table-driven progression, food/form paths, and codec.
- [Ancient Cave generation and state](research/ancient-cave-generator-and-state.md): maps grid construction, random helpers, floor item pools, entry/exit, and defeat reset.
- [Startup, main loop, and interrupts](research/system-startup-main-loop-and-interrupts.md): maps host initialization order and guest frame boundary ownership.
- [Field movement and collision](research/field-movement-and-collision.md): maps fine/tile coordinates, occupancy, directional masks, and height probes.

## Provenance

The analysis is based on the public Lufia2SNESRecomp and Lufia2Decomp source repositories and their pinned submodules. The source checkout does not contain the user's uploaded commercial ROM. Reports must not imply ROM-backed verification unless an exact ROM is actually present and its hash is recorded. Do not remove upstream attribution or present upstream-derived work as independently authored.

