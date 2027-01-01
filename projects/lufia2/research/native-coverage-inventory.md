# Native and semantic inventory counts

## Purpose and revision boundary

This report gives reproducible counts for two different inventories in the active checkout. It intentionally does not give a whole-game completion percentage: semantic-function metadata entries, CPU-mode-specific control-flow variants, and runtime execution frequency do not share a denominator.

The pinned source is root `8c0c315d036ce38f48c18c1c766c78c7082e180b` with `lib/lufia2-decomp` at `91041650eadc44c80801a24eca026ecf43689590`. The upstream file `docs/decomp/NATIVE_RUNTIME_AUDIT.md` names a different basis in its header (root `8b3b2d7`, decomp `b80e8d3`) and reports an instrumented 5,399-frame replay. Its replay counts and binding percentage are not measurements of the active pinned checkout and are excluded here. `DECOMP_STATUS.md` contains dated incremental checkpoints; counts in an individual checkpoint are not a current whole-game total unless reproduced against the active files.

## Reproduced counts

`tools/decomp_coverage_inventory.py` reads the active `metadata/functions.toml` and the generated `lufia2-gen/program_manifest.json` from the successful `build/audit-linux-clean-gl` build.

| Inventory | Count | Meaning |
|---|---:|---|
| Function metadata entries | 2,307 | Rows in `functions.toml`; every row's metadata status is `verified`. |
| Unique function metadata addresses | 2,307 | No duplicate entry addresses in that file. |
| Native CFG variants | 1,552 | Address plus accumulator/index-width variants in manifest `nodes`. |
| AOT-eligible variants | 1,521 | Manifest disposition, not proof of source-level semantic C for every instruction. |
| LLE-only variants | 31 | Manifest disposition; these remain on the interpreter path under that generated configuration. |
| Manifest root contexts | 34 | Entry PC and M/X width contexts passed to the native CFG analysis. |

The manifest's `instruction_count` fields sum to 329,275 across variants (319,953 for AOT-eligible and 9,322 for LLE-only). The same address can occur in multiple M/X variants, so this is a sum of variant instructions, not unique ROM bytes. The 2,307 metadata entries and 1,552 CFG variants count different objects and must not be divided to estimate coverage.

The three available generated manifests under `build/lufia2-pc`, `build/audit-linux-clean-gl`, and `build/audit-linux-runtime-gl` currently report the same format-3 counts (1,552 nodes; 1,521 AOT-eligible; 31 LLE-only; 34 roots). The clean-GL manifest SHA-256 is `f36139fe322f2c3429a3a21b20c836ec094fdb2e31e25b990505d48da5e3cb50`; the metadata file SHA-256 is `b9a195385565fdc70d8287f8112bcda9f248bbb78fc33f5d5f67265bc3d774c1`. The `build/lufia2-pc` folder has a manifest and CMake cache but no generated Makefile or `build.ninja`; it is included only as a cross-cache count check, not as the successful build tree.

## Reproduction

From the archive root, after the desktop build has generated the manifest:

```sh
python3 projects/lufia2/tools/decomp_coverage_inventory.py
python3 -m unittest discover -s projects/lufia2/tools -p 'test_*.py' -v
```

The tool accepts `--functions` and `--manifest` paths for another pinned checkout/build. It rejects duplicate function addresses, malformed node counts, and invalid or duplicate root contexts. The unit tests use tiny temporary fixtures and do not involve ROM data.

## What these counts do not establish

- They do not measure how much original authored game data is present. The active workspace still lacks the exact US ROM and exported `gamedata` files.
- They do not measure dynamic reachability, runtime frequency, or completeness of every map, event, dialogue, battle, graphics, or audio path.
- AOT eligibility is a property of the generated native program manifest, not a claim that an entire gameplay feature was reconstructed in C.
- `status = "verified"` is the metadata status of a function entry; it is not a whole-game parity certificate.
