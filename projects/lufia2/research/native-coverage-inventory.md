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

The short `$85:ECDB` `Lufia2BattleVramQueueSlot` LLE variant is a different boundary: `85ECDB:M0X0` has 13 instructions and is marked for `BRK` at `$85:ECEE`. The listing-derived image contains opcode `$00` there; the source routine returns a free row at `$85:ECEF` but hands off to `$85:ECEE` when the 16-row upload queue is full. The source bridge therefore covers the normal path and leaves the full-queue trap path in the interpreter. See [battle effect VM and VRAM upload queue](battle-effect-vm-dispatch-and-yield.md).

The short `$81:94CA` `Lufia2BattleEffectSelectPortraitStream` variant also has a documented exceptional handoff. Its only manifest node `8194CA:M1X0` has 18 instructions and a structural-poison reason at listing-derived `$81:94EA`. The C routine returns to `$81:94EA` when the selected target byte is negative or exactly `$04`; its normal path returns at `$81:94E9`. `tools/battle_effect_selection_test.c` executes the source routine for the 16 target/party-ID pairs in `$00..$03`, plus rejected selectors `$04` and `$80`, and passes 18 checks. This matches the source handoff address to the listing poison site and shows that the routine's normal source path and two tested boundary cases are represented. It does not establish authored selector values, behavior for other positive selectors, or the corresponding retail-ROM byte.

The compact `$83:B82F` `Lufia2FieldRefreshMenuSelection` variant needs a separate interpretation. The manifest contains `83B82F:M1X1` (12 instructions), while its pinned function metadata declares entry `M1X0` and the semantic C routine explicitly hands off when X is 8-bit. The two direct `JSL $83B82F` sites visible in the checked-in USA listing are in the `$8E:B000` menu routine, whose metadata entry is M1X0; the C menu routine itself checks PB and accumulator width but does not guard X width. The field-area transition source also calls `$83:B82F` from a wrapper that explicitly requires M1X0, though that call is not present as a textual `JSL` in the listing. The listing-derived image decodes `$83:B845` as `BRK`, which is the manifest poison site. This does not prove the retail byte or resolve whether the X8 context is reachable; it records that the small LLE node is an unsupported width context around a source-mapped menu-selection routine, not evidence that the whole menu behavior is absent. No CFG bound or source behavior was changed.

The compact `$80:F734` `Lufia2FieldLocateCell` case is also a width-analysis artifact in the listing-derived manifest: `$80:F789` is the high byte of `AND #$003E` on the verified M0 path, but decodes as `BRK` if `$80:F81C` is assumed to return M1. A temporary M1X0→M0X0 exit fact for `$80:F81C` makes `$80:F734` AOT-eligible; see [field cell-address CFG width boundary](field-cell-address-cfg-width.md). This probe does not verify retail ROM bytes.

The `$83:8D42` `Lufia2FieldSetupLayerScroll` entry has two listing-derived LLE variants (`M0X1` and `M1X0`, 74 instructions each), both marked by `$83:8DAE`. That byte is the high byte of `ADC #$0080` at `$83:8DAC`; it is an immediate operand when M is 16-bit and looks like `BRK` if decoded with M=8. The source normalizes entry state to A8/X16, and its scaled path calls `PrepareLayerScrollX` (M1X0→M1X0), a left/right coordinate scale (M1X0→M0X0), `PrepareLayerScrollY` (M0X0→M1X0), then another coordinate scale (M1X0→M0X0) before `OpAdcValue(0x0080)`. This supports M=16 at the operand on the reconstructed normal path. The listing also places `STA $1226,X` immediately after the three-byte ADC, consistent with the immediate-byte interpretation. No persistent CFG change was made: the listing is not retail-ROM-verified, and this source-level path trace does not prove every child handoff or caller context.

The compact `$81:F7ED` `Lufia2PartyStatGrowth` LLE case is instead an explicit exceptional boundary. Its 73-instruction `81F7ED:M1X0` variant is poisoned at `$81:F87E`; the listing branch at `$81:F83D` reaches that BRK when a cap-limited stat gain is at least five. The C routine sets a boundary result with `resume_pc=$81:F87E` for that condition. `tools/party_stat_growth_limits_test.c` passes 24 checks, including the adjacent outcomes: a four-point limit returns normally at `$81:F87D`, while a five-point limit hands off at `$81:F87E`. This identifies the boundary in the reconstructed source model; it does not establish whether authored retail records can reach it or verify the raw ROM byte.

One concrete LLE-only case is `$81:895E` (`81895E:M1X0`). Unlike the nine unmatched one-instruction BRK entries, this address is present in `metadata/functions.toml` as verified `Lufia2BattlePlayEffect` (`src/battle/battle_effect_engine.c`) and has a generated host bridge binding in `recomp/decomp_bindings.toml` to `Lufia2DecompBridge_81895E`. That bridge calls the C routine and routes child calls and boundary handoffs through the emulator dispatch layer. The C routine initializes the effect engine, runs actor slots and uploads until completion or handoff. The USA listing also has seven direct `JSL $81895E` callers. Thus the LLE-only manifest disposition does not mean this battle-effect behavior has no C implementation or host binding. The `M1X0` node has 301 instructions, 304 recorded demands (32 direct calls and 272 static-dispatch edges, all marked `aot_exact`), and only the `truncated_call_continuation` reason. The pinned build's analyzer source defines this reason as any decoded `JSR/JSL` that is not marked `terminal_jsr` and has no CFG successors. The decoder can produce no successors both when a call continuation is genuinely unavailable and when its callee has a proven empty exit-mode set; the reason name does not distinguish these cases. To identify the site, the analyzer was rebuilt with temporary diagnostic output and rerun against the build's checked-in-listing-derived `generated/program/usa.bin`, effective CFG, and the same 34 saved roots. It reproduced the 1,552-node manifest and reported two nonterminal calls with no successors: `JSR ($8C5C,X)` at `$81:8AA4` and `$81:8B15`. Both sites resolve the same 136 static-dispatch targets. The analyzer reports eleven unknown-callee-exit candidates per site: the `$81:8C5A` self-branch plus the ten unjoined effect targets listed in [battle-effect opcode table report](battle-effect-opcode-table-listing-and-handler-join.md) (`$81:9663`, `$81:96C5`, `$81:976A`, `$81:97D7`, `$81:9998`, `$81:A129`, `$81:A1C8`, `$81:A1C9`, `$81:A1CA`, `$81:A263`). This explains the LLE reason in the active listing-derived analysis: the indirect effect-handler dispatch lacks return proofs for those candidates, so its caller continuation is not proven. The result was reproduced from the assembled listing input, not the exact retail US ROM; it does not establish those handlers' retail bytes or gameplay reachability. This case is distinct from `808638:M0X0` below, where unresolved dynamic NMI stub targets are involved.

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

## Game-system evidence map

The source-folder counts above should be read together with the topic reports. This table marks the evidence that is already present and the principal gap that still prevents an original-game completeness claim. “Mapped” means source paths and control flow have been documented; it does not mean every original data row or runtime outcome is verified.

| System area | Existing evidence | Main remaining boundary |
|---|---|---|
| Startup, host runtime, reset and persistence | [startup/main loop](system-startup-main-loop-and-interrupts.md), [settings and console reset](host-settings-console-reset-persistence.md), [game SRAM vs host state](game-save-sram-and-state-separation.md), [save/load/erase](save-load-erase-menu-flow.md) | Real user files, all filesystem-failure outcomes, original save compatibility, and live desktop/runtime parity are not established. |
| Field movement, actors and collisions | [input to movement](field-player-input-to-movement.md), [movement/collision](field-movement-and-collision.md), [actor/map record lifetime](field-actor-map-record-and-save-lifetime.md), [map objects/runtime slots](map-object-records-and-runtime-slots.md) | Full authored map/object data and every reachable collision/transition case need the matching ROM or deterministic reference traces. |
| Field events, conditions and dialogue | [event VM and pointer contract](field-event-vm-execution-and-pointer-contract.md), [event dispatch table](field-event-opcode-table-and-dispatch.md), [trigger path](field-trigger-to-event-slot-path.md), [dialogue VM](field-dialogue-text-vm-and-cursor.md), [text export pipeline](text-data-catalog-and-export-pipeline.md) | Opcode/source routes are documented broadly, but authored scripts, dialogue text, map-specific trigger rows, and complete runtime reachability are data-bound. |
| World map and travel | [movement state](world-map-motion-state.md), [vehicle movement](world-map-vehicle-movement.md), [encounter selection](world-map-encounter-selection.md), [resource/room inventory](world-map-resource-and-room-data-inventory.md) | Existing asset metadata does not pass the exact ROM identity check; complete map, vehicle, and encounter table values remain unverified. |
| Battle, scripts, actions and rewards | [battle opcode ledger](battle-script-opcode-ledger.md), [operand width matrix](battle-script-complete-operand-width-matrix.md), [turn order/outcome](battle-encounters-turn-order-and-outcome.md), [enemy rewards](battle-enemy-rewards-exp-gold-and-drops.md), [action messages](battle-action-message-resource-expansion.md) | Many handlers and arithmetic paths are source-mapped, while authored enemy/character/action records, encounter compositions, opaque edges, and real battle parity remain open. |
| Party, progression, magic and equipment | [party stats](party-base-and-derived-stat-calculation.md), [level thresholds](party-level-thresholds-and-stat-growth.md), [spell learning/use](spell-learning-field-use-and-data-contract.md), [equipment rebuild](party-equipment-modifier-rebuild.md), [inventory transfers](equipment-inventory-transfer-paths.md) | Runtime formulas and transaction paths have synthetic coverage in bounded areas; original stat, spell, item and equipment values still need validated data. |
| Items and Ancient Cave | [item records](item-record-layout-and-loader.md), [item flags](item-record-flag-consumers.md), [item use](item-use-and-consumption-flow.md), [packed counts/shop](item-packed-count-shop-flow.md), [Cave generation/state](ancient-cave-generator-and-state.md) | Record schemas and state paths are partial/source-defined; authored item catalogs, Cave tables, generated floor outcomes, and ROM execution are unverified. |
| Capsule monsters | [growth/feeding](capsule-monster-data-growth-and-feeding.md), [battle link/turn](capsule-monster-battle-link-and-turn.md), [ability bridge](capsule-ability-battle-script-bridge.md), [turn routing](capsule-turn-queue-and-action-routing.md) | The code paths are substantially joined, but species/form/ability tables, battle action rows, authored text/effects, and complete retail reachability remain data-bound. |
| Menus and side activities | [menu cursor/grid](menu-grid-input-cursor-and-scroll.md), [main menu](main-menu-selection-and-dispatch.md), [board game](board-game-session-and-payout-source-map.md), [card table](card-table-round-and-payout-source-map.md), [poker](poker-hand-evaluation-source-map.md) | Rules and state transitions are source-audited in bounded reports; full UI assets, authored odds/tables, and visual/runtime parity are not established. |
| Graphics and audio | [PPU capture/offload](graphics-ppu-capture-and-offload.md), [SPC command/data paths](audio-spc-command-and-data-paths.md) | Host/APU transfer logic is analyzed and some synthetic paths are exercised; original graphics/audio payloads, timing, and PCM comparison require the exact ROM. |

This is a navigation and evidence-boundary map, not a denominator for progress. The 2,307 metadata entries, 1,552 CFG variants, 113 topic reports, and the system rows above count different kinds of work and must not be combined into a completion percentage.
