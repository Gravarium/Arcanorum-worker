# Source inventory

The implementation remains in `Cellenseres/Lufia2SNESRecomp` at revision `8c0c315d036ce38f48c18c1c766c78c7082e180b`, with submodule revisions in [SOURCE_BASIS.md](SOURCE_BASIS.md). This archive records findings and progress; it does not duplicate or replace that source checkout.

## Key upstream documentation

| Path in source repository | Scope |
| --- | --- |
| `README.md` | Project setup and high-level use |
| `docs/RENDERING_RUNTIME.md` | Rendering/runtime architecture |
| `docs/SETTINGS.md` | Runtime settings |
| `docs/decomp/CAPTURE.md` | Capture workflow |
| `docs/decomp/NATIVE_RUNTIME_AUDIT.md` | Selected native execution and fallback evidence; the document itself contains bounded replay results and explicit exclusions |
| `docs/decomp/VERIFICATION.md` | Detailed semantic/consumer verification records, many scoped to individual routines and experiments |
| `lib/lufia2-decomp/docs/ARCHITECTURE.md` | Standalone decomp architecture |
| `lib/lufia2-decomp/docs/DECOMP_STATUS.md` | Decomp status log; entries are incremental and do not imply whole-game completeness |
| `lib/lufia2-decomp/docs/FUNCTION_INDEX.md` | Function catalogue |
| `lib/lufia2-decomp/docs/UNREFERENCED_FRAGMENTS.md` | Unreferenced code fragments |
| `lib/lufia2-decomp/docs/MEMORY_MAP.md` | Memory-map catalogue |
| `lib/lufia2-decomp/docs/RECOMP_ENTRIES.md` | Recompilation entry inventory |
| `lib/lufia2-decomp/docs/SPC_DRIVER.md` | SPC driver and audio architecture |
| `lib/lufia2-decomp/docs/CAPTURE_RESEARCH.md` | Capture-related research notes |
| `lib/lufia2-decomp/metadata/functions.toml`, `symbols.toml`, `memory_map.toml`, `spc_functions.toml` | Machine-readable names, addresses, and subsystem metadata |

## Useful implementation locations

- `src/lufia2_ppu_capture.c`: line history to portable PPU frame capture.
- `src/lufia2_ppu_offload.c`: eligibility, capture ownership, presenter job freeze, and fallback boundaries.
- `cmake/Lufia2PpuOffload.cmake`: generated PPU source integration and pinned-core API checks.
- `scripts/runtime_ppu_offload.py`: guarded PPU line/write hook insertion.
- `assets/widescreen/` and `assets-src/`: project-side layout/room resources; these are not the complete original ROM asset set.
- `lib/lufia2-decomp/src/`: semantic routines and metadata-backed subsystem code.

## Interpretation cautions

The upstream verification documents include historical and sometimes private-checkpoint evidence. A routine-level original-ROM matrix, a replay, or a compile result is only evidence for its stated scope. Do not extrapolate it to untested callers, other game areas, entire subsystems, or a full PC-port parity claim.
