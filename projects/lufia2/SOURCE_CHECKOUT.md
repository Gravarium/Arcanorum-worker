# Source checkout and provenance

The analysis currently relies on these exact upstream revisions. The main reconstruction source is linked in this repository as a Git submodule at [source/Lufia2SNESRecomp](source/Lufia2SNESRecomp). A normal recursive clone of this archive checks out the pinned main source and its nested submodules. This keeps the project source available under the separate Lufia project directory without copying or rewriting upstream history.

| Repository | Revision | Role |
|---|---|---|
| [Cellenseres/Lufia2SNESRecomp](https://github.com/Cellenseres/Lufia2SNESRecomp) | `8c0c315d036ce38f48c18c1c766c78c7082e180b` | PC-port/recompilation checkout, generated program listings, and bridge code; pinned by the submodule above |
| [Cellenseres/Lufia2Decomp](https://github.com/Cellenseres/Lufia2Decomp) | `91041650eadc44c80801a24eca026ecf43689590` | Static 65816 routine reconstructions, memory map, and function notes; nested dependency of the main checkout |
| [Cellenseres/snesrecomp-platform](https://github.com/Cellenseres/snesrecomp-platform) | `25dc98101fa9fdc1aead9c8c0c75c154cf1958b6` | SNES runtime/platform layer; nested dependency of the main checkout |

The revisions above were checked against the local Git checkout and submodule metadata on 2026-12-29. The archive's top-level submodule pointer uses the main revision shown above; the main checkout records the other two pins in its own submodule metadata.

## ROM and runtime evidence

No ROM file is included in this archive. The current workspace inspection did not find the user-provided ROM, so no checksum comparison or ROM-backed run was performed for this snapshot. No runtime trace was used for the contact-class finding.

Do not copy a ROM, extracted music, graphics, dialogue dumps, or other game assets into this public repository. Keep any local ROM analysis input in the user's authorized private workspace and record only the verified checksum and method when it is available.

## Provenance

These findings describe analysis of the repositories above and the named game. They must not be presented as if the underlying game data or original implementation were independently authored. Keep the upstream pins and any required licenses alongside future reports.
