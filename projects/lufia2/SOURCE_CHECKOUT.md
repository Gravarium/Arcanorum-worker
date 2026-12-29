# Source checkout and provenance

The analysis currently relies on these exact upstream revisions. Record this information so later work can be reproduced and so findings are not detached from their evidence.

| Repository | Revision | Role |
|---|---|---|
| [Cellenseres/Lufia2SNESRecomp](https://github.com/Cellenseres/Lufia2SNESRecomp) | `8c0c315d036ce38f48c18c1c766c78c7082e180b` | PC-port/recompilation checkout, generated program listings, and bridge code |
| [Lufia2Decomp](https://github.com/) | `91041650eadc44c80801a24eca026ecf43689590` | Static 65816 routine reconstructions, memory map, and function notes |
| [snesrecomp-platform](https://github.com/) | `25dc98101fa9fdc1aead9c8c0c75c154cf1958b6` | SNES runtime/platform layer |

The second and third repository URLs are intentionally not guessed here; resolve and replace them with their canonical URLs from the local submodule metadata before relying on them as direct links.

## ROM and runtime evidence

No ROM file is included in this archive. The current workspace inspection did not find the user-provided ROM, so no checksum comparison or ROM-backed run was performed for this snapshot. No runtime trace was used for the contact-class finding.

Do not copy a ROM, extracted music, graphics, dialogue dumps, or other game assets into this public repository. Keep any local ROM analysis input in the user's authorized private workspace and record only the verified checksum and method when it is available.

## Provenance

These findings describe analysis of the repositories above and the named game. They must not be presented as if the underlying game data or original implementation were independently authored. Keep the upstream pins and any required licenses alongside future reports.
