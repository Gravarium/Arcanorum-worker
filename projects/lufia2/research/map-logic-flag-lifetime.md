# Map-logic flag lifetime and reset paths

## Source trace

External map-logic docs describe 160 flags in `$7F:D100–D113`: IDs `$00..$1F` persist while moving between maps in a dungeon and clear upon reaching the world map; IDs `$20..$9F` clear on each map.

The pinned local source has the same address split, with an important Direct-Page caveat:

1. `Lufia2FieldResetMapEventState` (`field_event_reset.c`, entry `$83:B581`) performs TDC and writes the resulting D-register value across 48 bytes starting at `$7F:D104`. With `D=0`, that clears `$D104–$D113` (the upper 128 flag IDs) and `$D114–$D133` (the 32 variables). It does not write `$D100–$D103`, the first 32 flags.
2. The same routine writes the TDC value into four 64-byte point/area coordinate arrays at `$D1A3`, `$D1E3`, `$D223`, and `$D263`.
3. `$83:B5AD` is not the reset routine: metadata and `field_bootstrap.c` identify it as `Lufia2FieldSelectSceneRecordBase`. `EnterWorldMap` calls that scene-record selector, then later executes two 16-bit TDC stores at `$7F:D100` and `$D102`. Together these write the current D value to all four bytes `$D100–$D103`; they are zero stores only when D is zero.
4. `Lufia2FieldResumeSessionSetup` also calls `$83:B5AD` to select the scene-record base, then calls the map-header loader. The map-event reset at `$83:B581` is instead called by `Lufia2FieldInstallMap` at `$83:B572`, after its resource-loading child. The installer restores M=8 before the JSR, so A8/X16 are established at the reset boundary. In the mapped C path, the installer, `$80:EAE7` resource loader, decompressor, and section handlers contain no TCD/direct-page assignment; `ActorBridgeSupported` for `$80:EAE7` does not require D=0. Thus that modeled path carries the installer-entry D through to the reset. This does not establish installer-entry D, and the native fallback path has not been traced here.
5. The bridge for the session roots `$83:ACB7`, `$83:AD23`, and `$83:ACEF` explicitly accepts the mapped C path only when native mode is active and `D=0`. Session setup contains installer calls at `$83:AD5A`, `$83:B406`, and `$83:8551`. On the world-map route, `EnterWorldMap` calls `$86:919E`; that bridge also requires `D=0` at entry. The mapped `field_session_setup.c` and `world_scene.c` bodies contain no direct-page assignment, but their nested child returns have not all been checked for native fallback behavior. This supports D=0 at these entry boundaries without proving D at the later low-flag stores, every installer call, or every map-install route.
6. The direct call inventory from `Lufia2WorldMapRunSession`, `PrepareWorldMapFrames`, and `RunWorldMapFrames` has 18 unique literal child targets; all 18 have entries in `recomp/decomp_bindings.toml`: `$86:91FE`, `$86:96BC`, `$86:973E`, `$86:974F`, `$86:9758`, `$86:99BF`, `$86:9ADB`, `$86:9BCA`, `$86:9C71`, `$86:9E4F`, `$86:A791`, `$86:A7CE`, `$86:CC3C`, `$86:CCFC`, `$86:CDF5`, `$86:D397`, `$86:E11F`, and `$86:E1B9`. This supports mapped handlers for the direct world-session/frame calls. Binding presence alone does not establish that runtime bridge preconditions succeed on every call, nor does it close nested child/fallback paths within those handlers.
7. `$86:974F` is a dedicated frame-wait bridge. `Lufia2RunNativeFrameWait`'s fixed-span fast path requires `D=0`; its modeled operations save/restore A and poll the NMI counter without writing D. If the timing window check fails, it dispatches to native emulation at the same entry. The mapped `Lufia2WorldWaitForNextFrame` body also only saves A, polls the frame counter, and restores A; this source model has no TCD/direct-page write. So the wait routine itself does not change D in either mapped model. Exact fallback instruction bytes have not been independently checked against the absent retail ROM; other nested world-map child paths remain separate.
8. Bridge wrapper inspection for all 18 direct targets found no path that requires nonzero D. Where wrappers test D, they reject nonzero values; generic width wrappers leave D unconstrained. Thus D=0 itself does not force a direct target into fallback. Other conditions (PB/DB, M/X, stack, timing window, and runtime branch state) may still select fallback, and the nested paths have not all been proven.

The address boundaries match the external persistence rule if the map-installer reset path uses `D=0`: its reset covers flags `$20..$9F`, while the separate world-map TDC stores write `$00..$1F`. In the mapped C path, the reset fill value equals installer-entry D. Session-root and world-map-entry D=0 guards plus bindings for the 18 direct frame/session children narrow the normal route; D=0 does not itself trigger a direct-target fallback, and the `$86:974F` wait routine preserves D in its mapped model and fixed-span fast path. Successful dispatch for every call, exact fallback opcode behavior, nested child paths, and all installer callers have not yet been proved. D after the world-map session returns to `EnterWorldMap` therefore remains open, so the complete lifetime rule is not confirmed.

## Harness evidence

`tools/map_logic_flag_persistence_reset_test.c` executes the actual `Lufia2FieldResetMapEventState` function with a synthetic WRAM bus and deliberately seeds `D=0`. Six checks pass:

- the first 32 flag bytes remain seeded;
- the following 128 flag bytes and 32 variables clear;
- thread pointer/state storage is not touched by this routine;
- all four 64-byte point/area arrays clear;
- an adjacent byte remains intact; and
- execution returns at `$83:B5AC`.

This fixture confirms only the helper's writes under `D=0`; it does not execute the full session setup or world-map branch. The low-32 TDC stores are supported by static source trace through `EnterWorldMap`, not a session-setup harness. The root and `$86:919E` bridge entry guards require D=0, and its 18 direct frame/session child targets are all bound to reconstructed handlers. The `$86:974F` frame wait preserves D in the mapped model; D after the other handlers' nested child paths is unproved.

## Reproduction and limits

Compile using strict C11 warnings-as-errors against the pinned `lufia2_decomp` library; `run_synthetic_c_harnesses.py` includes this file automatically. External persistence semantics come from `docs/map-logic.md` in [verdite-project/lufia-2-disasm](https://github.com/verdite-project/lufia-2-disasm). The exact USA ROM is absent here, so the external rule was not independently verified from local retail bytes. Installer-entry D beyond the guarded session-root entry paths, native fallback behavior, D at the world-map low-flag stores, and authored flag use remain unknown. See the [existing map-change reset audit](map-change-field-event-reset-scope.md), which documents the Direct-Page caveat.
