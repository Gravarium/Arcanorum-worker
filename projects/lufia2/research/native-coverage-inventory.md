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

## Why 31 manifest variants remain LLE-only

The tool also summarizes reasons from each `lle_only` node. In the current manifest, 31 mode-specific variants group into 30 unique entry addresses. Twenty-one of those addresses match a named function in `functions.toml`; nine do not. The nine unmatched entries each decode as one instruction in this generated listing and carry a BRK-site/structural-poison reason:

`81:9663`, `81:96C5`, `81:976A`, `81:97D7`, `81:9998`, `81:A129`, `81:A1C8`, `81:A1C9`, and `81:A263`.

Reason families overlap. Across the 31 variants, 27 have `structural_poison` (26 distinct entry addresses), 27 cite a BRK site, 10 have a truncated call continuation, 9 have an unproven callee exit/direct-call edge, and 2 have a suppressed indirect-call edge. These are analyzer reasons, not independent missing-feature counts. In the pinned `snesrecomp` analyzer, the LLE-only disposition is selected for structural poison, unproven callee exit, unstable exit facts, or truncated call continuation. A suppressed indirect-call reason by itself is not among those disposition conditions.

Several LLE-only entry addresses still match semantic function metadata, including the field event tick, text engine step, battle script, actor updates, and Ancient Cave generator. Therefore LLE-only here describes the native CFG/AOT manifest classification for those width contexts; it does not establish that the named game-level C routines are absent. The nine one-instruction BRK nodes also must not be promoted to authored or reachable retail code without an exact-ROM comparison. Their addresses exactly match the nine BRK-start unjoined targets in the battle-effect opcode table inventory; the tenth unjoined effect target `$81:A1CA` starts with a self-branch. See [battle-effect opcode table report](battle-effect-opcode-table-listing-and-handler-join.md). This crosswalk reconciles the two inventories but does not establish opcode use or retail reachability.

The inventory tool's JSON now includes a sorted `lle_only_nodes` array with each mode-specific CFG key, instruction count, matched semantic function name/source (when present), and complete analyzer reasons. This makes each of the 31 dispositions auditable without copying the long per-node reason strings into this report. It does not infer reachability or whether an interpreter path is semantically covered by C.

One useful example is `808638:M0X0`, matched to `Lufia2MainNmi` in `src/system/nmi.c`. Its conditional calls at `$80:8650` and `$80:8657` target `$80:0067` and `$80:006C`; these low-bank addresses alias WRAM under the SNES map. `Lufia2NmiInvokeCallback` reads a 24-bit JSL operand from the three bytes after either stub address, pushes the JSL frame, and hands off to that dynamic bank/address. `Lufia2NmiReturnCallback` models the stub's RTS continuation after the callback returns. `Lufia2InitializeRuntimeDefaults` creates both templates as `JSL $000000; RTS`, while `Lufia2InstallSceneNmi` writes target word then bank byte, using the bank byte as the enabled gate. `nmi_wram_callback_test.c` runs the actual initializer, scene installer, NMI JSR entry, callback resolver, synthetic callback RTL, and stub RTS for both sites; thirteen checks pass.

The pinned host bridge's `DirectNmiCallbackTarget` has an explicit six-target allowlist for native NMI callback dispatch: `$80:92A4` `Lufia2IntroNmi`, `$82:939C` `Lufia2MenuNmi`, `$83:9FA9` `Lufia2FieldNmiUploads`, `$85:8DC5` `Lufia2BattleNmiUploads`, `$86:81A9` `Lufia2SelectScreenNmi`, and `$86:CEF6` `Lufia2WorldMapNmiUploads`. Source writers are `Lufia2InitializeStartupImage` in `system/screen.c`, `Lufia2MenuInitializeDisplayState`, `Lufia2FieldRestore` through `Lufia2InstallSceneNmi`, `BattleLoadBaseGraphics` through the same installer, `Lufia2SelectScreenRun`, and `Lufia2WorldMapResetSceneState`, respectively. The USA listing contains literal target-install sequences for the first five targets (at listing lines 2098, 79740, 47213, 13912, and 78237). The world-map C routine writes `$86:CEF6`, but the listing block at `$86:D2D6` does not contain `LDX #$CEF6` or another obvious equivalent; it ends with opaque-looking instructions `LDA #$8586 / ROR A`. The Japan listing has no `$86` segment, so it cannot provide an alternate-region cross-check for this block. This is a real source/listing mismatch, not a confirmed USA-assembly mapping. Because the checked-in listing is not verified against the exact retail ROM, whether the listing is incomplete, the source is corrected from additional evidence, or the target is installed elsewhere remains unknown. These mappings do not prove runtime reachability or frequency.

The second NMI stub at `$7E:006C` has a separate gate at DP `$6F`. `Lufia2MainNmiResume` reaches it only when that byte is nonzero; the new gate fixture checks both skip and enter branches at `$6A` and `$6F`. In the active decomp source, explicit `$6F` references are the NMI read, runtime template/bank clear, boot clear, and field-reload copy of the current D low byte into both `$6A/$6F`. The source has no identified nonzero secondary-stub installer, and `Lufia2InstallSceneNmi` only targets the primary stub. This is a bounded static source census, not proof the secondary callback is unreachable: native/data-driven writes or uncovered paths may still set it. The NMI harness now passes seventeen checks total.

The checked-in USA listing provides a broader direct-reference census. `rg -ni '\$6f\b' recomp/program/usa.asm` finds six lines total: three `STZ $6F` reset/default writes (startup at listing lines 15 and 28, runtime defaults at line 115), the NMI `LDA $6F` gate (line 637, `$80:8653`), one `STA $6F` after `TDC` in the bank-$83 field-reload block (line 42431), and `ADC ($6F)` in bank `$85` (line 67291), which reads through a direct-page pointer rather than storing to the gate byte. No `STA/STX/STY` with direct `$6F` destination appears elsewhere in the USA listing. This strongly supports the source observation that no explicit nonzero secondary bank installer is present in the checked-in listing. The field-reload write still copies D's low byte, so its runtime value depends on the entry D state; no claim is made that every call reaches it with D=0.

## Port-side native callback fast-path gates

The guest NMI routine and the host's optional direct-NMI fast path are separate evidence. In `src/decomp_bridge/nmi_callback_sequence.c`, callback target resolution first requires `DirectNmiStackReady`: `g_snes` exists, the machine is currently in NMI and not IRQ, the CPU RAM pointer matches the live SNES RAM, and the CPU is not in emulation mode. It also requires PB `$80`, opcode `$22` (JSL) at the stub, RTS opcode `$60` four bytes later, and one of the six named targets.

The direct child-call bridge adds stack range `$1F02..$1FFB`, scheduler-clear, quiet tracked-frame range, remaining-step-budget, compiled target and call-tracking checks; debug/trace environment variables disable the fast path. If these gates fail, the bridge returns control to the normal instruction path. These are emulator optimization boundaries, not original-game callback enable/disable semantics, and do not establish callback reachability or game behavior by themselves.

The tool reports reason-family counts, matched/unmatched metadata addresses, and per-variant LLE details. It does not guess whether a reason can be resolved, whether a context is reachable, or whether a semantic C function replaces that native path at runtime.

## Function entry metadata by source folder

The same tool groups the 2,307 metadata entries by the first directory under `lib/lufia2-decomp/src/` and checks each referenced source path. All entries have a source path, the paths point to 565 distinct files, and none is missing from the pinned checkout:

| Source folder | Metadata entries |
|---|---:|
| `menu` | 607 |
| `battle` | 538 |
| `field` | 411 |
| `world` | 297 |
| `party` | 121 |
| `system` | 121 |
| `actor` | 77 |
| `item` | 46 |
| `cave` | 39 |
| `text` | 29 |
| `title` | 21 |

These are folder-based counts from the `source` field. They are not canonical gameplay subsystem counts: shared services and Capsule-related functions may live in other source folders, and an entry count does not measure algorithm size or feature completeness.
