# Project state

## Latest bounded work

- Traced both Cave entry and defeat dispatch through `$84:8888` to `Lufia2AncientCaveResetParty`, which calls `$81:ED35` then `$82:C2FD`. Neither Cave handler directly writes `$7E:0A7F`; the Capsule reset's full body remains conditional on the reused value being `$07`. The Cave exit selects saved versus carried items by inventory mode, applies distinct zero-quantity handling, and accumulates minutes/hours and a 16-bit counter with `$FF`/`$FFFF` saturation. See the [Ancient Cave report](research/ancient-cave-generator-and-state.md). Live `$0A7F` value at either reset call is not established.
- Extended `ancient_cave_exit_test.c` for `$84:890B` to exercise both inventory modes. Two synthetic snapshot rows (2 and 3 bytes, two destination banks) restore through WMDATA; the saved-item branch preserves decoded quantity zero, and the carry branch returns a synthetic blue item with quantity one. A third overlap fixture collects 192 items across the two lookup scans, stores byte count `$C0`, and confirms the 8-bit exit double yields `$80` bytes/64 returned items. This is a conditional source path, not evidence that the original tables reach it. Original lookup/descriptors and retail exit behavior remain unverified.
- Added `ancient_cave_defeat_test.c` for `$84:8B9C`. Four source-execution cases verify inventory-mode `$FF`, child order, reset marker/bit writes, and the 16-bit defeat counter's `$FFFF` saturation at inputs 0, 1, `$FFFE`, and `$FFFF`. Full aggregate passes 77 strict-warning C harnesses plus resource smoke (78 programs total); child target behavior remains stubbed at the mapped boundary.
- Extended `capsule_reset_gate_test.c` to 16,842 checks: all 255 non-`$07` modes, all 256 presence-byte values distributed across seven positions, and boundary values 0, 1, 2, `$80`, `$FF` at every position. Active `$07` runs on zero-filled synthetic data and checks flag clears, seven level resets, 21 experience clears, and 0/1 presence normalization. Authored Capsule records and retail stat/visual refresh remain unverified. The full aggregate passes 77 strict-warning C harnesses plus resource smoke (78 programs total).
- Audited the Ancient Cave party-reset target `$81:ED35` against fresh initialization `$81:EC56`. The former reloads seven default party records and calls two refresh services but does not clear `$09F0..$11D7`; that clear belongs to the initialization helper. Added `ancient_cave_reset_test.c`; full aggregate now passes 75 strict-warning C harnesses plus resource smoke (76 programs total). Callback data are synthetic; default ROM record values remain unavailable.
- Added the final boundary case to `battle_effect_script_spawn_test.c`: with 29 script slots and all 64 actor slots active, spawning into the final free script slot takes `$1BEC` from 93 to 94 (`$5E`). The complete aggregate passes 74 C harnesses plus resource smoke (75 programs total). These are synthetic source-execution fixtures; authored reachability remains unknown.
- Expanded the effect counter audit after tracing every source write: eight C increment statements account for ten `$1BEC` INC instructions in the USA listing because two shared helpers have paired entrypoints. Producers add allocated script or actor slots; shared END removes one. The 30-script/64-actor pools cap valid occupancy at 94 if all were simultaneously full, though reachability is unknown. `battle_effect_actor_lifetime_test.c` confirms a stationary spawn/END round-trip and a further spawn handoff with all 94 slots synthetically occupied, leaving `$1BEC=$5E`. Aggregate remains 74 C harnesses plus resource smoke (75 programs total). This corrects the earlier script-only interpretation; fixture values are synthetic.
- Traced `Lufia2BattleEffectSpawnScript` through first-free search across the 30 slots, field copying, pointer/position setup, `$0101` initialization at offsets `+0/+1`, count increment, and no-slot handoff. Added `battle_effect_script_spawn_test.c`; its two source-execution cases confirm allocation of the first free slot and the full-pool `$81:8FC2` boundary with no count increment. The strict-warning aggregate now passes 73 C harnesses plus resource smoke (74 programs total). Fixture values are synthetic; authored effect streams remain unavailable.
- Mapped the battle-effect root script startup and completion counter: the 8-bit effect selector indexes `$95:8000`, the pointer initializes root slot `$7E:4F92`, and `$7E:1BEC` starts at 1 and tracks active script and actor effect slots. `$81:915B` clears the current slot and decrements that byte; it wraps `0→$FF` without a source guard. Added `battle_effect_end_test.c` with two synthetic source-execution cases (ordinary decrement and underflow boundary). The aggregate at that checkpoint passed 72 strict-warning C harnesses plus resource smoke (73 C programs total). Table values and retail reachability remain unknown.
- Re-ran the documented aggregate command `python3 projects/lufia2/tools/run_synthetic_c_harnesses.py` against the existing decomp/resource libraries. All 71 strict-warning C harnesses and the resource-codec smoke executable passed (72 C programs total). This is synthetic/source execution only; no ROM-backed game data or runtime was used.
- Added `battle_capsule_action_pipeline_test.c` for `$81:AD3B`. Four synthetic lookup high bytes (`$00/$01/$72/$F0`) pass through the real Capsule pointer helper, indexed-message loader and relative-script runner; the test checks effect mapping, pointer+2/bank, message copy and CPU/stack state. `$81:B057` is stubbed at the child boundary. The aggregate runner now passes 71 strict-warning C harnesses plus resource smoke (72 C programs total). No authored Capsule data or ROM was used.
- Extended `battle_enemy_script_route_test.c` with direct `$81:FAC9` cases. Seven route cases now pass, including base+Y pointer setup with bank retention, 16-bit wrap (`$FFFE + 3` → `$0001`), and Y=`0` leaving the seeded cursor untouched without calling `$85:B452`. Synthetic script pointers only.
- Confirmed Capsule script and display storage are disjoint: `$0A42/$0A44` hold the relative-script pointer/bank for `$81:FAC9`, while `$1266/$1269` hold the message count/text populated by `$85:95C6`. The display loader does not clobber the relative-script pointer; Y=`2` starts the relative script at pointer + 2. Static source analysis only.
- Added `battle_indexed_message_test.c` for `$85:95C6`: all 78 accepted indices copy a synthetic terminated string, set the count and restore tested CPU state; all 178 rejected indices hand off without modifying message bytes/count. The aggregate runner now passes 70 strict-warning C harnesses plus resource smoke (71 C programs total). No ROM text/table values were used.
- Resolved the high-byte effect mapping at `$81:AD70`: zero branches to `$FF`; nonzero bytes survive to `$1262`. The intervening `$F0` load is unreachable because zero branches around it and nonzero branches to the store. Cross-checked the 65816 listing bytes and modeled `LoadA8`/`Compare8` flags. Whether the dead instruction is intentional or a source artifact remains open; no ROM runtime was used.
- Closed the Capsule effect consumer path through `$81:895E`: it zero-extends the byte effect ID and reads one of 256 words at `$95:8000 + 2*ID` without another index guard, then runs the shared battle effect engine. Effect `$72` has a distinct presentation route; other IDs use the normal action-effect path, where `$FF` takes the pause branch. The ID semantics, table words and stream bytes remain unavailable. Static source analysis only.
- Traced Capsule lookup output consumers: the low byte feeds the 78-entry `$85:95C6` indexed-message loader, which copies text to `$7E:1269`; the high-byte-derived value is stored as action-effect ID `$1262`, later routed through the `$72` special case or normal effect path (with `$FF` pause behavior). Relative script execution at `$81:FAC9` uses the message pointer/bank fields as its cursor base. Authored pairs, texts, effect meanings and runtime remain unknown. Static source analysis only.
- Traced Capsule action-type producers across the direct battle-script request census. Opcode `$3E` is a confirmed `$0B` producer and supplies one script byte as `$F456`; no direct VM writer emits `$1B`. The generic action-record copy can carry type/parameter bytes at offsets `+6/+8`, but its selected payload is unavailable, so `$1B` producer and authored reachability remain unknown. Updated Capsule, battle-request and coverage reports. Static source analysis only.
- Traced both CapsuleAction dispatch IDs `$0B/$1B` to the same `$81:AD3B` body. The handler itself does not inspect action type; it requires actor `$10`, consumes the 16-bit parameter at `$F456`, resolves through `$81:F476` and the unavailable `$97:F63B` table, then runs the shared action path. Documented that the duplicate IDs have no visible handler-level distinction and their producer-side meaning remains unknown. Static source/listing only; no ROM/runtime validation.
- Added `battle_capsule_followup_parameter_test.c` for `$81:AF37`: with synthetic child returns, actor marker `$10` writes parameter zero, while a party marker takes the weapon-word branch and masks `$0234` to `$0034`. Both cases write Attack type `1` and restore stack/DBR/D at the `$81:A832` boundary. The aggregate runner passes 69 strict-warning C harnesses plus resource smoke (70 C programs total). No authored Capsule-turn reachability is established.
- Distinguished the selected-turn Capsule-actor follow-up from the CapsuleAction handler: actor marker `$10` routes `$81:AF37` through `TDC` into `$F456`; `FollowupContext` and child-return checks require D=`$0000`, then the routine writes ordinary Attack type `1`. The actual CapsuleAction entries are `$0B/$1B`, whose parameter producer remains unknown. Added the source distinction to the Capsule and action-request reports and the coverage ledger. Static source/listing analysis only.
- Added `battle_action_record_parameter_copy_test.c` for the generic `$85:CDE5` record-copy step. Three synthetic 5/5/2-byte spans copy a 12-byte record through DP `$B8` and check `+8/+9` placement at `$F456`, cursor/boundary state, and the following untouched byte. The aggregate runner passes 68 strict-warning C harnesses plus resource smoke (69 C programs total). This verifies a generic source copy contract; Capsule producer/table rows and ROM runtime remain unknown.
- Rechecked Capsule table-data availability: the USA listing contains the `$97:F63B` lookup instructions but no bank-$97 data segment or rows, and no `tables.dat`/game-data payload or `.sfc`/`.smc` image is present in the accessible workspace. Recorded the exact listing boundary in the [Capsule battle report](research/capsule-monster-battle-link-and-turn.md); authored parameter-to-message/effect values remain unresolvable from these local sources.
- Traced direct world-source writes and reads of `$09EA`, which different routines name as `WRAM_WORLD_MAP_RESOURCE_ID` and `WORLD_ENCOUNTER_DISABLED`. Recorded session setup, fixed/alternate scene setup, scene sequence and vehicle writes alongside resource-load, flagged-block, perspective, math-resource and encounter gates in the [resource inventory](research/world-map-resource-and-room-data-inventory.md). A full pinned decompilation-source search found no non-world-module references; listing occurrences align with the bank `$86` routines. This confirms shared use and branch effects, but not stable intended semantics, runtime reachability, or authored resource meanings. Static source/listing analysis only.
- Expanded `world_map_resource_pointer_test.c` to run actual `$86:CDF5` binding before `$86:9F35` resolution. Three synthetic IDs (0, 1, 255) check the 18-byte row offsets, source/tile pointer setup, triple pointer-index stride, bank and CPU/DP state. The aggregate runner passes 67 strict-warning C harnesses plus resource smoke (68 C programs total). Authored pointer-table data remains unavailable.

- The checked-in USA listing shows region pose-class bytes `$40,$20,$00,$60` at `$86:9ED9`. Updated `world_map_region_apply_test.c` to seed that table and exercise all four indices: parameter `$F3` stages as `$43/$23/$03/$63`. This listing-derived table has not been compared with a mounted ROM. Aggregate run passed 66 C harnesses plus resource smoke (67 programs).

- Added `world_map_cell_center_test.c` for `$86:91FE`: 256 input bytes confirm `Y=(input & $FF)*16+8`, the return PC and width state; a decimal-mode case confirms handoff. The aggregate runner passes 66 strict-warning C harnesses plus resource smoke (67 C programs total). This validates the setup coordinate conversion using synthetic inputs only.

- Compared live region application against `$83:8000` field-loop dispatch. A map/transition action requires field-flags/reload conditions; `$86:9E4F`'s mapped stores do not set those fields and the mapped return continues world-frame processing. Documented that a direct reload trigger is unsupported by this path while indirect child/later caller linkage remains open.

- Identified field-side event writers for the same dispatch gate: `EVENT_OP_86` sets field-flags `$80` and reload-flags `$08`, `EVENT_OP_A2` sets field-flags `$20`, and the area-transition handler sets field-flags `$80`. No call from world `$86:9E4F` into those event paths was found; authored linkage remains open.

- Traced world-session continuation: normal `$86:919E` preparation enters `RunWorldMapFrames`, which hands off at `$86:925C`; `Lufia2WorldMapContinueSession` resumes there. The code after the `$83:B21C` call is not a modeled normal return path. Child-unwind exits and authored map/script linkage remain unresolved; the separate port host scheduler is documented as adapter implementation, not retail cadence evidence.

- Extended the world-region report through its actual caller: `$86:9E4F` is called at centered world-map tile positions, followed by `$86:9C71/$86:9ADB`; its fade/reset children return to the world frame loop. Compared staged `$05AC/$05B0/$05B2` against the generic session-loader consumer and documented that their immediate linkage is not established by this call chain. No authored transition data or ROM/runtime trace was available.

- Confirmed the setup consumer for staged world-map destination bytes: `$83:B18E` branches to `EnterWorldMap` for `$05AC < 2` with reload bit 4 clear, `$83:B21C` calls `$86:919E`, and that routine reads `$05B0/$05B1` through `$86:91FE` into world X/Y, then uses `$05B2` in player-pose selection. This is entry-time consumption, not proof that a live `$86:9E4F` region update re-enters the loader; that control-flow connection remains unresolved.

- Added `world_map_region_gate_test.c`, `world_map_region_search_test.c`, and `world_map_region_apply_test.c`. Two gate cases cover `$86:9E4F`; three cases execute real `$86:9EDD`; one passes a synthetic found record through destination staging, actual fade/wait/reset wrappers, target-object read and blank-display setup. `$86:E709` now runs the real multiply-by-`$1D` object indexer against a synthetic SNES multiplier. The real frame-wait routine runs against a synthetic NMI-counter/fade-completion callback. The runner passes 65 strict-warning C harnesses plus resource smoke (66 C programs total). Authored region/class data, NMI timing and live transitions remain unverified.

- Added `world_map_vehicle_restore_test.c`, exercising actual `$86:A1EC` for two synthetic player/object records. It verifies active-selector restoration, X/Y/pose copies, animation child input and call order, clearing `$09E1/$11E3`, final zero A, return PC and CPU state. Aggregate runner passes 62 strict-warning C harnesses plus resource smoke (63 C programs total). Child implementations, authored records and retail vehicle runtime remain open. The restored player routine is documented alongside activation in `research/world-map-vehicle-movement.md`.
- Traced the scene 03/07 wrapper through vehicle depth, animation and plane-offset phases, palette restoration, world-map-mode clear, and conditional call to player restore. This joins the existing activation/restore analysis, while authored tables and child behavior remain open. Details are in `research/world-map-vehicle-movement.md`.
- Joined tile-center input dispatch to the enter/leave vehicle bodies, arrival check, activation, and alternate-scene path. The source predicates are now listed, but input-bit labels and authored mode values remain unknown; see the vehicle movement report.

- Added `world_map_vehicle_activation_test.c`, exercising actual `$86:A1C5` for two synthetic kind/song entries. It checks resolver and sound child-call order, player-object Y=`$FFFF`, active selector, phase and flag writes, song table lookup, and width side effect that leaves Y=`$00FF` after `SEP #$10`. Authored song values and transition reachability remain unknown. Aggregate runner passes 61 strict-warning C harnesses plus resource smoke (62 C programs total).
- Added `world_map_motion_state_test.c` for `$86:994C` and `$86:9A44`. Five synthetic byte triples verify the overlapping 16-bit reads at `$1244/$1245`, sum/carry edges, and one fixture checks tile-position save bytes. The source also exposes a `$16CF` load discarded by the next load. Retail term values and higher-level meaning remain open. Aggregate runner passes 60 strict-warning C harnesses plus resource smoke (61 C programs total).
- Added `world_map_motion_records_test.c`, exercising the actual `$86:9470` loader for the five-pointer loop and both Y-input branches. It verifies all ten output words, DP count/offset, input-Y-to-X transfer, last-pointer Y state, and seven optional copy destinations/mirrors using synthetic bank-$86 data. Caller table semantics and retail values remain unknown. Aggregate runner passes 59 strict-warning C harnesses plus resource smoke (60 C programs total).
- Added `world_map_arrival_test.c`, exercising actual stopped `$86:9AB8` and moving `$86:9AB1` arrival entries. The 267 grouped checks include seven stopped-path cases and all 256 moving-mode bytes with matching coordinates/state; only mode `$02` succeeds after the 8-bit subtract-two step. Carry, flag/DP writes, and return/boundary PCs are checked. Authored values and caller timing remain open. Aggregate runner passes 58 strict-warning C harnesses plus resource smoke (59 C programs total).
- Added `world_map_tile_class_lookup_test.c`, exercising the actual `$86:9A71` reader on eight synthetic primary/secondary-list cases. It checks all four X/Y parity offsets, 16-bit list-index sign selection, the tile-ID `5*n+1` class-record address, `$F0` mask, DBR restoration, and stack. This does not identify authored list/table values or terrain meaning. Aggregate runner passes 57 strict-warning C harnesses plus resource smoke (58 C programs total).
- Added `world_map_move_gate_test.c`, exercising the actual `$86:98DB` east-step and move-check source on eight synthetic gate cases. It checks `$30/$40` special-button branches, nonzero vehicle-kind bypass, `$30` direct acceptance, the `$31` helper/restore call boundary, movement byte, carry, coordinates, and stack. The `$86:9AB8` stub bypasses tile lookup; `$86:A1EC` is stub-returned, so tile-table values and internal restoration are not tested. Aggregate runner passes 56 strict-warning C harnesses plus resource smoke (57 C programs total).
- Added `menu_nmi_input_bridge_test.c` for the real `$82:8B4B` menu sampler. Four cases check matched low/high masks, held-gate rejection, pending-bit consumption, output clearing, and carry. This confirms the consumer contract for the shared NMI-held/pending words, not button labels or live menu repeat feel. Aggregate runner passes 55 C harnesses plus resource smoke (56 programs total).
- Added `nmi_pad_repeat_test.c` with five source-execution cases for the `$80:8770` NMI pad step. It checks changed input, held input before/at countdown expiry, release, second-pad indexing, exact pending-word writes, carry, and `$0010/$0004` countdown values. The test uses synthetic `$4218` words and does not infer player-facing button meanings. Aggregate runner passes 54 C harnesses plus resource smoke (55 programs total).
- Added `event_leader_occupancy_test.c` with five actual-handler synthetic cases for `$B6/$B7`. It checks state bit `$02`, first/second cell attribute bit `$01`, the long-state threshold, sprite exclusion, and restoration of the current event slot. The cell index comes from a seeded synthetic multiplier result; the handler table and map/script reachability are not tested. Aggregate runner passes 53 C harnesses plus resource smoke (54 programs total).
- Traced field event handlers `$B6/$B7` through leader slot-0 state and map-occupancy helpers. The new report records the exact bit-0 writes, sprite/state gate, temporary actor-slot selection, and source evidence limits; no authored dispatch-table bytes or gameplay data were available, so this is static source analysis without a new runtime test.
- Added `battle_turn_queue_removal_test.c` for the real queue invalidation/removal functions. Synthetic cases cover first/middle/last compaction, zeroing the final occupied slot, an unchanged miss, and duplicate actor invalidation to `$FF`; five grouped checks pass. The aggregate runner passes 52 C harnesses plus resource smoke (53 programs total). No native turn execution or ROM queue data was used.
- Added `battle_turn_queue_capacity_test.c`, executing the real turn-queue insertion wrapper for eleven synthetic actors. It checks descending 16-bit priorities, stable ties, caller DB/stack restoration, and the zero actor at slot 11 after the eleventh insertion; 23 checks pass. This tests the inferred normal insertion maximum, not collection callers, ROM priorities, RNG, or a twelfth/corrupt entry.
- Refreshed the cached desktop build with `cmake --build build/audit-linux-runtime-gl --parallel 3`; it completed successfully. Python tool tests pass 41/41, and the aggregate runner reports 55 C test harnesses plus the resource-codec smoke program (56 total C programs). These are build/tool checks only; no ROM gameplay runtime was exercised.
- Expanded the full event-timer tick fixture to all eight due slots, each with a synthetic one-byte end script. The recording bus confirms 16 writes in ascending slot order (`$81→$80`, then `$80→0` for each event), all timers clear, return at `$80:CC25`, and stack restoration. Six grouped assertions pass; aggregate runner passes 50 C test harnesses plus resource smoke (51 programs total). No authored event scripts or ROM cadence were tested.
- Expanded the `$63` start-and-end event harness to all eight possible current-slot positions under full occupancy. Each fixture checks the newly staged slot-0 pointer/bank, all eight resulting timer bytes, dispatch return and restored CPU state. It passes 32 grouped assertions; aggregate C runner passes 50 C test harnesses plus resource smoke (51 programs total). These remain synthetic event records and do not establish authored reachability.
- Extended the `$80:E722` event allocator harness with first-free cases at all eight slots. Each case arms all earlier slots, leaves the selected timer nonzero but unarmed, and checks timer, script pointer/bank, event key, bit byte, and probe context. The harness passes 18 checks and the aggregate runner passes 50 C test harnesses plus resource smoke (51 programs total). These are synthetic lists/slots; authored event-block data and ordinary-play occupancy remain unknown.
- Exhausted the field-event timer step for all 256 initial byte values at each of the eight slots (2,048 state/slot cases). Only `$81` reports due (after decrement to `$80`); high-bit values decrement and low-bit values remain unchanged, with `$80` disarming to `$7F`. The timer-step harness passes 2,060 checks, and aggregate runner passes 50 C test harnesses plus resource smoke (51 programs total). This is source execution on synthetic memory; script reachability and real-time cadence remain unverified.
- Exhausted the `$9D/$9E` field-event point-variable index addend: all 256 byte-3 values were run through both copy directions using `$FB` passthrough, covering the full 8-bit `(value-$E0)+addend` wrap domain. The event harness passes 516 checks and the aggregate runner passes 50 C test harnesses plus resource smoke (51 programs total). Indexes above the declared 64-entry point tables are synthetic address behavior only; authored map usage and runtime safety remain unverified.
- Added zero-divisor cases for unsigned `$55` (dividend 1) and signed `$10` (positive dividend 20). The pinned `snesrecomp` `$4206` handler confirms quotient `$FFFF` and remainder=dividend on a zero divisor; the game's helper stores `$FEFF` for both fixtures after its two-stage division. The Battle VM harness passes 756 scenarios and the aggregate runner passes 50 C test harnesses plus resource smoke (51 programs total). This confirms pinned emulator/source behavior, not physical-console behavior, authored operands, ROM bytes, or gameplay reachability.
- Consolidated the `Lufia2ResetRuntime` write set in the reset/persistence audit: startup/resume/counter fields are reset, raster and pending extension-state buffers are invalidated by flags, while SRAM, INI files, core state, and the NMI video observer are outside this callback. The upstream checkout and every derived Lufia artifact remain archived together under `projects/lufia2/`; see README/HANDOVER for the exact clone pins and archive boundary. This is source inspection only, not a live reset or ROM test.
- Exhaustively tested Ancient Cave random-below for all 256 bounds × 256 draw bytes and the random-mean helper for all 65,025 pairs of reachable scaled bytes 0–254. Every result matches the Mode 7 product or wrapped-byte-mean formula and advances the RNG index the expected number of times. The Cave helper harness passes 130,568 checks; aggregate runner passes 50 C test harnesses plus resource smoke (51 programs total). This covers synthetic helpers only, not generator sequences or authored RNG tables.
- Exhaustively exercised all `$40` output-selector bytes 0–255: bytes 0–127 write global variables, and 128–255 write local slots through the `$BE/$C1` bases with selected context. Both local tables are seeded and destinations are checked. The battle VM harness passes 754 scenarios; the aggregate runner passes 50 C test harnesses plus resource smoke (51 programs total). Retail actor bases and authored selector usage remain open.
- Tested `$40` selector addressing at global `$7F` and local `$80/$FF`: the VM writes `$0005` to global `$7F:F50C` and seeded local destinations `$7E:0115/$7E:0313`. Fixtures seed script context `$0A13` separately from local-base choice `$0A52`. Battle VM harness passes 501 scenarios; aggregate runner passes 50 C test harnesses plus resource smoke (51 programs total). Retail actor bases and authored selectors remain open.
- Exhaustively exercised `$40`'s selected-form slice with each of 16 one-hot source bits against forms 1–6. Results match the source three-bit group formula; `$FFFF` at forms 6, 7, and 255 yields `$01`, `$00`, `$00`. The Battle VM harness passes 498 scenarios and the aggregate runner passes 50 C test harnesses plus resource smoke (51 programs total). Retail learned flags and reachable form range remain unverified.
- Added populated-slot filter cases for `$4B/$4C`: type `$03` with explicit mode `$01` increments popup count, while fixed mode `$04` rejects it. The VM harness checks parent cursor and CPU restoration. Battle VM harness passes 399 scenarios; aggregate runner passes 50 C test harnesses plus resource smoke (51 programs total). Other slot-type/mode cells and visible popup output remain open.
- Exhaustively covered all 256 `$3F` capsule-ability jump operands under synthetic ability mask `$05`: indices 1 and 3 branch; zero produces `$80`; indices 1–8 produce one-hot masks; indices 9–255 shift out to zero. Both cursor outcomes are checked. The battle VM harness passes 397 scenarios; the aggregate runner passes 51 C harnesses plus resource smoke. Authored operands and capsule records remain open.
- Completed `$3D` boundary coverage: success consumes one effect byte and returns from child `$81:895E`; no child callback hands off at `$85:B470` before consuming that byte; child unwind returns at `$85:BD57` after it; non-M8 child return hands off at `$85:BD5B`. The three-byte child-frame success, cursor positions, and state exits are synthetic. Battle VM harness passes 143 scenarios; aggregate runner passes 51 C harnesses plus resource smoke.
- Added an actual-VM `$3D` PLAY_EFFECT call fixture: effect byte `$2A` is consumed, child target `$81:895E` receives the expected three-byte frame, and a synthetic RTL return restores caller CPU state before the following end opcode (cursor `$8003`). Battle VM harness passes 140 scenarios; aggregate runner passes 51 C harnesses plus resource smoke. Rendering, assets, and retail effect IDs remain open.
- Added invalid-marker handoff cases for `$44–$46`: all reach `$85:C0D8`; `$44/$45` consume both bytes first (cursor `$8003`), while `$46` hands off after only its offset byte (cursor `$8002`), leaving the branch word unread. Script bank `$96` is retained and DBR is `$85` at the boundary. Battle VM harness passes 139 scenarios; aggregate runner passes 51 C harnesses plus resource smoke.
- Added four actual-VM `$44–$46` party-byte cases using synthetic lookup `$97:FE26[0]=1`, selected actor marker 0, and record offset 4. `$44` writes `$A5` at `$7E:14F0`; `$45` reads it into global variable 0; `$46` takes the relative `$0010` branch for zero and falls through when nonzero, consuming the branch word either way. Battle VM harness passes 136 scenarios; aggregate runner passes 51 C harnesses plus resource smoke. Invalid-marker handoff and retail data remain open.
- Added four actual-VM `$3C` EXTEND_JUMP cases with synthetic stat `$08=7`: zero is unchanged, positive `$0010→$0017`, negative `$FFF0→$FFE9`, and `$8000→$7FF9` under 16-bit modular arithmetic. It consumes no operand bytes. Battle VM harness passes 132 scenarios; aggregate runner passes 51 C harnesses plus resource smoke.
- Closed the missing `$30` nonzero-context branch: marker `$01` and context 1 select `$7E:153C` and publish synthetic result `$09`. Together with existing negative-marker and zero-context cases, all three source branches have VM coverage. Battle VM harness passes 128 scenarios; aggregate runner passes 51 C harnesses plus resource smoke.
- Continued battle-script byte-write coverage through `$27`: `$26/$27` use a synthetic byte-offset table row `$00 → $40`; both consume selector plus byte, and `$26` stores `$5A` at `$F490` while `$27` stores it at `$F48E`. Neighbor bytes stay unchanged in both fixtures. Retail table rows and authored selectors remain open. Battle VM harness passes 127 scenarios; aggregate runner passes 51 C harnesses plus resource smoke.
- Continued battle-script record-write coverage through `$25`: with synthetic selector offset `$40` and CPU D register zero, `$25` consumes two bytes, writes zero at `$F490`, and zero-extends operand `$A5` to `$00A5` at `$F492`; `$F48E` remains unchanged. Nonzero D and retail selector rows are open. Battle VM harness passes 125 scenarios; aggregate runner passes 51 C harnesses plus resource smoke.
- Continued battle-script record-write coverage through `$24`: a synthetic selector row maps selector 0 to offset `$40`; value `$1234` and byte `$A5` land at `$F48E/$F490`, with four operand bytes consumed. The selector offset is synthetic, so retail table values and authored use remain unknown. Battle VM harness passes 124 scenarios; aggregate runner passes 51 C harnesses plus resource smoke.
- Continued battle-script setup coverage through `$23`: the `$23` VM case confirms the operand word `$1234` is consumed in two bytes and modular-negated to `$EDCC` at `$F462`; `$F45A/$F464` become `$20`, while action code and `$F45C` remain unchanged. The handler's final `A=$0005` load is not an action-code store. Battle VM harness passes 123 scenarios; aggregate runner passes 51 C harnesses plus resource smoke.
- Continued battle-script setup coverage through `$21`: a synthetic boundary case confirms `$FFFF` copied to `$F45C`, modular negation of `$7FFF` to `$8001` at `$F462`, fixed `$20` fields/action `$05`, and five-byte operand consumption. The interpreter harness now passes 122 scenarios and the aggregate runner passes 51 C harnesses plus resource smoke. These remain source-execution checks; authored retail operands, exact-ROM comparison, and animation behavior are unresolved.
- Continued battle-script coverage through `$20`: `$1C` leader copy, `$1D` action-work clear, and `$1F/$20` action-record setup writes now have actual-VM boundary fixtures, bringing the interpreter harness to 121 scenarios. `$1D` clears 132 bytes in the zero-fill case; `$1F/$20` write the expected word/bytes while preserving neighbors. `$12`'s `$FFFF/3 → $FF` result remains a documented scratch-contract discrepancy. The aggregate runner passes 51 C harnesses plus resource smoke; authored action data and exact-ROM comparison remain unresolved.
- Consolidated the current battle-VM continuation in this archive: the real `$85:B452` interpreter now has 17 action-writer cases, `$42/$43` call/return paths, `$49` wait-counter zero/nonzero paths, `$4A` repeat-count 1/0 cases, `$4B/$4C` popup-mode cases, two `$4D` living-mask cases, two `$50` mask-gate cases, and three `$51/$52` result-flag cases. CALL checks `$96:FADD` lookup arithmetic and caller cursor/base/bank restoration; WAIT_COUNTER yields at `$85:BE1A`; REPEAT_FRAMES verifies 2 child calls for count 1 and 512 for byte count zero; popup modes verify fixed `$04` versus the explicit operand byte, plus one populated type `$03` accept/reject pair; LIVING_MASK checks pointer presence, down bit `$04`, side bit, and intersection with the incoming mask in both roster domains; F450_MASK checks its positive formula and negative skip; result flags test `$51`'s `$F45A` bit-0 gate and `$52`'s unconditional `$04` OR at `$7F:F4D0`. The `ShowsSlot` source predicate is fully inventoried; only type `$03` modes `$01/$04` have populated-row integration checks, and visible popup output remains unverified. A separate direct `$85:AB28` message-tick harness checks zero, decrement, and expiry at `$7E:1264`; the NMI callback-table row connecting it to polling remains unknown. Authored call records, retail table contents, native loop execution, and visible effect behavior remain open. The pinned clone, reports, harnesses, and progress notes all live under `projects/lufia2/` as the durable project home.
- Fresh workspace recheck: the aggregate runner passes 51 C harnesses plus resource smoke (52 executables). The previous workspace refresh rebuilt the configured `build/audit-linux-runtime-gl` tree, identified `Lufia2Recomp` as an x86-64 ELF with no missing shared libraries, and passed all 41 archive Python tests. These source-level helpers do not establish original-ROM/runtime validation.

- Corrected the primary field-resource index from the earlier mistaken `map_id * 2 + $3F` to the source-backed `map_id * 3 + $3F`. Event bases use a different three-byte table at `$8F:8000`; the two identifier domains must remain separate.
- Added `tools/rom_map_event_index.py`, which extracts map parameter, event base, header pointer, primary resource and optional second-section fields from a 2.5 MiB LoROM image, with optional 512-byte copier-header handling and an SHA-256 comparison to the asset's intended reference. The exact ROM is still absent under `/workspace`, so no retail rows were extracted.
- The optional second-section flags lookup uses 8-bit `ASL`/`TAX`, so its table index is `(map_id * 2) & $FF`; the extractor now preserves this wrap for IDs `$80`–`$FF`. Four synthetic tests cover address conversion, independent table domains, the `$FFFF` event sentinel, copier-header normalization and the wrap. The archive suite passed 35/35 before the audio callsite scanner was added; these tests validate parser mechanics only, not retail data.
- The audio audit now records 11 world-scene child calls to `$86:D378` and their eight distinct A values. `tools/world_sound_wrapper_callsites.py` reproduces the inventory and has a fixture test for immediate numeric loads and same-file named constants. Full archive Python suite after this addition: 36/36 passed; authored scene reachability and SPC output remain open.
- Refreshed the cached Release host with `cmake --build build/audit-linux-runtime-gl --parallel 3`; it completed successfully and the executable remains an x86-64 ELF with no unresolved shared-library dependency. The aggregate runner now passes 47 strict-warning C harnesses plus `resource_codec_smoke.c`. CTest still reports no registered tests. This is build/helper verification only; the original game was not run and the exact ROM remains absent.
- Extracted the 256-word battle-effect dispatch table at `$81:8C5C` from the checked-in USA listing. It has 136 distinct destinations; 99 IDs enter the `$81:8C5A` self-branch, and ID `$70` joins to `$81:9E13` (`Lufia2BattleEffectSendSoundCommand`). Ten destinations lack function-metadata joins, but all lie in type-0 code-omitted runs (nine in run 220, one in run 222). Across the 136 unique destinations, assembled listing bytes classify nine as BRK entrypoints and two as BRA -2 self-branches (`$81:8C5A` fallback and `$81:A1CA`); the remaining 125 join to named function metadata. The unresolved table IDs are `$24–$26`, `$29–$2B`, `$32`, `$35`, `$40–$4F`, `$58`, `$86`, `$8A–$8D`, and `$92–$93`. These bytes have not been independently compared with the retail ROM, and authored-stream reachability/semantics remain open.

Updated 2026-12-30. This is a source audit and reconstruction archive, not a claim that Lufia II has been fully decompiled or that a 1:1 PC port is complete.

## What is actually in scope

The authoritative home for all durable Lufia findings and work products is this `projects/lufia2/` directory. The pinned source clone is kept as `upstream/Lufia2SNESRecomp`; research, tools, tests, patches, and progress notes sit alongside it. The separate workspace clone and scratch binaries are caches, not independent project state. The latest consolidation check is recorded in [HANDOVER.md](HANDOVER.md).

The checked-out project is `Cellenseres/Lufia2SNESRecomp`, a recompilation/runtime project with the standalone `Lufia2Decomp` and `snesrecomp-platform` submodules pinned in [SOURCE_BASIS.md](SOURCE_BASIS.md). It contains a large set of native semantic routines, emulator/platform code, UI and widescreen assets, and documentation. This is the cloned technical basis currently available to continue from.

It is not a recovered original C source tree. SNES behavior comes from 65816 code and data represented in the project/decompilation; source-level C names and comments are reconstruction interpretations. The checkout does not contain the commercial ROM, and this continuation did not inspect the uploaded ROM blob.

## Confirmed progress from the source checkout and carried notes

- The root and two submodule revisions are recorded in [SOURCE_BASIS.md](SOURCE_BASIS.md).
- Existing project documentation includes a native runtime audit, verification notes, rendering runtime notes, settings, capture notes, a function index, memory map, architecture overview, SPC driver documentation, and decompilation status.
- World-map and area coverage is now partially documented in [the resource/room report](research/world-map-resource-and-room-data-inventory.md): resource-row binding, bank-$7F tile/block upload, streamed rows/columns, region/entry consumers, map resource selection and transition records. The checked-in L2RD v6 widescreen asset has 98 map metadata entries and a verified internal CRC; its embedded intended ROM hash has not been checked against a ROM file. The report links a small inventory tool. These metadata are not a full map or room catalog.
- The host widescreen path now has a traced runtime map-ID conversion: `$05AC == 0` is the overworld bypass; otherwise metadata key is runtime ID minus one and is compared exactly. Existing L2RD keys are 1–74 and 85–236 (no key 0), so runtime ID 1 has no metadata row. Retail mapping and intent remain unverified without the exact ROM; this is not classified as a defect.
- The pinned `ENHANCEMENTS.md` describes an older L2RD v5/76-map inventory and calls `0x0D` (Foomy Woods) the missing key; the checked-in v6 asset has 98 rows and includes key `0x0D`. This is a confirmed documentation/version mismatch; the exact retail location pairing remains unverified.
- The v6 inventory now records each BG1/BG2 fill mode and source-cell/block values, plus extension and repeat settings. Key `0x0D` has zero sparse patches but both layers source fill from cell `(0,0)`, so the data row still changes edge rendering. The enhanced validator parses all 2,706 paint records and its 23 Python tests pass.
- The 98 L2RD headers use no explicit-block fill or `EXTEND_VISIBLE`; BG1/BG2 source-cell fill counts are 97/96, and each layer uses `EXTEND_FILL` on 65 maps and `EXTEND_MAP` on 33. Repeat-step counts and renderer branch semantics are recorded in the world-map report. These counts describe host metadata only.
- The world-map special encounter gate was rechecked against `$80:8299`: its bound-100 result is the high byte of an 8×8 product, hence 0–99; the compare immediate is decimal 40 (`$28`), not hex `$40`. The report now records rejected `$28..$63` and accepted `$00..$27`; because scaling is `floor(byte × 100 / 256)`, that is 103/256 raw-byte inputs rather than exactly 40%.
- The special encounter group lookup is now bounded to indices 0–14 (`$7E:9DC7..$7E:9DD5`): its clamped level base ranges 0–9 and the scaled random offset ranges 0–5. The source does not expose the table bytes here. The scripted-battle text opcode `$CC` reads the copied `$7F:D4F7` candidate under a zero guard and compares it against `$0B62+X` before updating `$0B62`. The `$0BBB` party-level label has a second source-level consumer at scripted battle command `$80:B909`, which copies it to `$7F:D4F7`; no direct constant-address writer was found in the pinned native C.
- Equipment modifier item words at `$1E..$2A` now map by ordinal to party accumulators `$86..$92` and derived consumers `$29,$2B,$2D,$2F,$31,$33,$35`. Their direct source readers are inventoried: full-vector rebuild/preview consumers and the `$82:BB6E` two-word weighted score pair. The synthetic harness passes 64 checks for sums/wrap, width handoff, six-slot iteration, empty-slot skips, item-ID masking, child-driven item loads, and preview prepare/add/subtract arithmetic. Ordinal 5 contributes to confirmed Agility `$33`; the other semantic names and actual item values remain open.
- The unequip source path now has a separate 14-check synthetic fixture: insertion into an empty slot, merge into an existing quantity-4 stack, rejection at quantity 99, and rejection when all 96 slots are occupied. Failure cases preserve equipment/inventory and skip empty-slot lookup as appropriate. It does not supply original item tables. All 34 archived synthetic C harnesses pass with strict compiler warnings enabled.
- The equipment transfer fixture now passes 30 checks across `$82:F925` and `$82:F97D`: it covers selected-stack decrement/removal, old-item stack merge/free-slot return/direct swap, shop replacement with empty/existing/full inventory routes, and state preservation on capacity failures. All 34 harnesses pass with strict warnings enabled.
- The `$66` equipment-record cross-system scan found the Ancient Cave entry writer: it carries qualifying blue equipment from up to four active party records, appends the packed item to the Cave carry list, and writes `$0200 | 9-bit ID` at the source equipment offset before snapshotting. Save pack/unpack serializes the `$66..$85` party-record span; battle attack setup reads the first equipment word. These are distinct from ordinary menu transfers; computed/LLE paths remain unproven.
- A 12-check fixture now runs `$82:FD15` with the actual packed-count increment routine: all six equipment words clear, and IDs 5, 9, 7 plus two empty ID-zero slots produce the expected packed counter bytes. This confirms literal source behavior, not the player-facing purpose of ID-zero counter changes. The full strict-warning runner passes all 35 C harnesses.
- The packed four-bit counter's five direct increment contexts are now joined with exact A/X inputs: shop sale quantity, discarded inventory stack quantity, one item for equipment discard, one per slot during clear-all, and one on the gated Capsule-feed route. Only the sale path has a confirmed mode-3 stock interpretation; the purpose of the other writers remains unknown.
- The Capsule-feed counter gate is now joined to `$82:C647`: its carry-set route means the item is neither ID `$35` nor that Capsule's table-selected reversion food. Only that route tests item-record bit `$80` at `+$0E`; clear adds one to the packed counter, set skips only the counter update, and both continue through food-tier selection. The bit's authored meaning and the counter's feeding purpose remain unknown.
- The 233-byte `$FF` fill at `$7F:F080..$7F:F168` is now attributed to the list-index-6 path in `$82:A432`'s main-menu input helper, not `$82:A4BE`'s separate selected-item inline-table dispatcher. The gated shortcut indices also add five items, add spells to member IDs `0,4,1,3,6`, credit 10,000 gold, and change scene mode. `$7E:057C` is toggled by a second-pad input in field developer controls, cleared during boot/runtime-default setup, and gates field, map, controller and capsule routes. Its user-facing labels and exact retail reachability remain unknown; see [the shared control-gate report](research/shared-wram-057c-control-gate.md).
- The seven party base-growth accumulators are now joined through `MemberFinish` to stored offsets `$51,$53,$55,$57,$59,$5B,$5D` and, in that order, to derived outputs `$25,$27,$2D,$2F,$31,$33,$35`. Maximum HP/MP are confirmed at `$25/$27`; `$33` is confirmed as Agility by `TARGET_AGILITY` in menu-target eligibility and is capped at 199.
- Party derived-stat consumers confirm record offsets `$25/$27` are maximum HP/MP: restore paths copy them into current HP/MP, and the character summary compares current HP with `$25`. Other derived fields remain unnamed by the inspected source.
- The battle recovery scan now records a concrete register consequence: if the `$20` status is present and its roll misses, the returned 0–6 random byte makes the later `$10`/`$08` `BIT` tests both false; those rolls are skipped. The success/message-return route remains open.
- Added and ran an exhaustive synthetic check of `$80:8299`: all 65,280 bound/input-byte pairs matched the high-byte product, consumed exactly one draw, and restored CPU stack/width state; the bound-100 / output-below-40 predicate accepted 103/256 raw bytes, while bound 7 yields battle recovery result 4 for 36/256 raw bytes. The aggregate run now passes 30 `*_test.c` harnesses plus the resource-codec smoke program (31 executables total); the check does not validate retail RNG data or multiplier timing.
- The special world-map encounter condition shares `$7E:09E1/$09E0` with vehicle activation/movement state. Vehicle activation sets `$09E1=$FF`, vehicle restore clears it, and `$09E0` is used as a song-table index by the vehicle path but as an encounter rejection lock by the special branch. The reports now record this alias and keep the actual authored mode/table meaning unresolved.
- The source paths mapped in this continuation include graphics PPU capture/offload, host settings and resets, original save/SRAM records, capsule progression, Ancient Cave generation, and startup/frame/interrupt ownership. Each is in a separate research report linked from the [archive index](README.md). The Arek/Daos report now distinguishes the title-logo `IntroNmi` from the narrative opening and maps Daos Shrine resources `0x126–0x12A` separately from unrelated shrine graphics repair assets; none of those port/import references proves an additional Arek scene or rules one out in the original ROM.
- Earlier notes carried in the conversation describe actor/object script lifecycle dispatch, pending object records, map object condition checks, and sound command/SPC transfer boundaries. Those notes are preserved as scoped research reports. They do not prove every opcode, caller, or runtime path.
- Host settings and reset behavior are now mapped at source level: config initialization/persistence is separate from console reset; Ctrl+R loads a power-on snapshot and preserves SRAM. The generic launcher's Restore Defaults button is gated by a non-null `default_settings` pointer, which Lufia's zero-initialized game-info does not set; its Lufia-specific reset hooks therefore are not reachable through that button in this configuration. `config.ini` and `platform.ini` are default-created only when absent. The exact first-run template is documented in the host-settings report (OpenGL, CleanHD/2x, VSync on, and listed launcher/gamepad/keymap defaults); an existing file is never replaced by that creation path. Lufia passes literal `config.ini` to the generic and local readers; its own CLI does not implement `--config`, and a separate following path is treated as the positional ROM.
- Original game save handling is mapped through the four 2 KiB SRAM records, read/decrypt, write/encrypt, checksum, validation, clear paths, and the 18-byte menu preview byte contract. `$80:91D3` resolves file indices to bank-$70 bases `$0000/$0800/$1000/$1800`; fixed accesses to `$70:0000` read the first byte of slot 0, which title-selection and save-write code also use as the source for persisted selection/header bits. Writes to slots 1–3 copy that byte's low nibble to their own header. The bits `$02/$03` transfer through `$1559`, but that WRAM byte is context-reused: title save-menu mode 0 uses it for initial cursor row/style lookup, and the first scene-actor rebuild on the traced new-session path resets all 32 object-kind slots to `$FF` before field-loop entry. It does not survive in object-kind slot 0 on that path. The USA listing references a style table at `$82:EF AF` but omits the six-byte region through `$82:EF B4`; three 16-bit entries are only a layout hypothesis. The code has no visible index clamp, so value 3's table read remains unresolved. Direct writers now distinguish normal menu slot-index replacement of bits 0/1, alternate-display setting of bits 2/3, a diagnostic menu's same low-bit update, the boot-time temporary SRAM mirror check, and erase followed by `$F0` empty-header writes. The diagnostic runtime reachability and boot-failure hardware behavior remain open; authored bit meanings remain unknown. Host battery SRAM and emulator savestate slots are documented as distinct layers; real-record compatibility remains untested. The `0x0435`-byte payload tail at `$7E:3BC8` is now mapped to its field-state/item-count copies, seven party records, capsule record, and two saved tails; party six-bit compression and its `$3F` to `$FF` sentinel are identified. Full semantic labels and remaining cursor details are open. Direct write accounting resolves 61 bytes per party and 23 capsule bytes, but leaves 36 bytes of the declared `$0435` checksum span with no identified writer; the pack and restore routines checksum-cover but neither directly writes nor consumes this span. The shared buffer can preserve prior decrypted bytes on a continuation save; the clear-slot path zeroes the full 2 KiB buffer. Pinned PC cold `SnesInit` zeroes all WRAM, so the buffer starts zero on that path; exhaustive pre-save writes through unbound paths remain unverified. The host layer is now traced further: migration is attempted twice during Lufia startup, existing `saves/save.srm` suppresses legacy copy, and normal shutdown uses direct-write `RtlWriteSram`; the dependency's sync/temp/backup `RtlTryWriteSram` is not the desktop call path. The full failure-path evidence and caveats are in the save report. A synthetic 41-check harness also confirms all 36 bytes at offsets `$411..$434` affect the checksum and the routine preserves A/X/Y/DBR/stack; their writer and meaning remain unknown.
- Capsule saved fields, table-driven progression, food/form transitions, ability masks, and save bit packing are mapped at source level. The [capsule data and feeding report](research/capsule-monster-data-growth-and-feeding.md) traces selected-item handling, special-form validation or normal tier selection, branch-specific quantity subtraction, amount lookup, and per-Capsule food-unit meter. Source consumers also separate the per-ID form-state, mapped form, and selected/menu form; adjacent table bases bound several layouts but not the threshold count or data values. Full menu/particle caller order and ROM/runtime verification remain open. [Capsule battle participation](research/capsule-monster-battle-link-and-turn.md) distinguishes `$0A7F` caller-context state and producer sites (default/reset/menu/session; capsule mode checks and battle `$FF` absent gate), `$0A6C` battle record pointer, `$0A88` character/action pointer, turn-status gate, and experience path. Complete action/target behavior remains open.
- Capsule combat now has a second bounded source trace in [the turn/action routing report](research/capsule-turn-queue-and-action-routing.md): queue eligibility, actor marker `$10`, three-byte priority insertion, turn-record selection through `$85:CDFA` (bit index 4, table entry `$85:9EEC + 8`), action-type dispatch, the Capsule handler guard, and `$97:F63B`'s low-byte message/high-byte action-effect use. The selected table word, 12-byte record contents and producer, parameter reachability, text IDs, effect-ID meanings, target/effect contract, formulas, random draws, and runtime validation remain open.
- Ancient Cave floor generation, grid/header layout, random helper arithmetic, item filtering, entry/exit blue-item carry, and defeat reset are mapped from source. Exact table data and deterministic original-runtime reproduction remain open.
- Desktop initialization order, first reset-vector run, NMI/resume boundary, and host frame loop are now mapped at source level. Exact boot/runtime behavior across all build variants remains open.
- The field-menu item-use path is now partially mapped in [the item-use report](research/item-use-and-consumption-flow.md): context flag gates, zero/nonzero effect branches, target check, application, one-unit consumption, and reverse-order stack search are documented. Relative menu item/spell and battle item/equipment script addressing now links to the shared $85:B452 battle VM. Native opcode families and LLE fallback boundary are mapped; the opcode ledger now separates 80 explicit IDs, five unannotated handler constants, and eight IDs without named constants from the historical route count; exact ROM table mapping and item-script data/runtime fixtures remain open.
- The selected inventory discard path `$82:FC1F` now has an archived 19-check synthetic harness at [item_inventory_discard_test.c](tools/item_inventory_discard_test.c). Against the pinned decomp library, it validates the protected-item `$20` flag, 16-bit slot clear, per-item packed-counter update and saturation, empty-slot rejection, and stack restoration. This covers the modeled source path only; original-ROM/runtime parity remains unverified.
- The shop-sell path `$82:DEA4` now also has an 8-check synthetic harness at [item_shop_sell_lock_test.c](tools/item_shop_sell_lock_test.c), covering `$20` refusal, packed-slot preservation, empty-slot refusal, and stack restoration. The allowed interactive sale path remains outside this small fixture.
- The direct item-record flag gates are now consolidated in [item-record-flag-consumers.md](research/item-record-flag-consumers.md): `$20` blocks selling/discarding; `$40/$01` gate item-use routes by context; `$02` gates shop paths that count equipped copies and prepare equipment previews; and `$08` is tested by the equipped-item predicate. Those are caller effects, not a fully decoded flag schema; record values and the remaining meanings are still open.
- The item loader and record representation are partially mapped in [the item record report](research/item-record-layout-and-loader.md): 9 direct bytes, 4 masks controlling up to 32 decoded words, 9-bit ID lookup, name stride, and source-backed field consumers. Full field semantics and item data values remain open.
- Equipment mutation is now partially mapped in [the transfer report](research/equipment-inventory-transfer-paths.md): equip, replace, swap, unequip, inventory-capacity failure ordering, discard-lock check, and stat-refresh callers. The inventory ID/quantity fields and 99-item stack cap are mapped, along with one saved 4-bit counter per item ID (two item counters per byte, cap 15). The counter is used as mode-3 shop stock and to build a nonzero-count shop list; the reason equipment removal, discard, and Capsule paths increment it remains open. Strongest-item score arithmetic and equal-score ordering are mapped, but human-readable score meanings and pointer-table contents remain open. Item class bit selection, member-mask intersection, row eligibility, and the zero-mask nontermination case are now mapped; concrete mask meanings still need item data/runtime confirmation. Source mechanics for limit checks, empty-slot scans, and stack subtraction are now mapped.
- Equipment modifier flow is now partially mapped in [the equipment report](research/party-equipment-modifier-rebuild.md): six member slots, seven 16-bit item modifier words, all-record and active-party rebuild ordering, and the separate comparison preview region. Explicit equip/replace/unequip/discard/strongest-item callers and their refresh timing are documented in [the transfer report](research/equipment-inventory-transfer-paths.md); indirect writes, exact modifier names/data, and ROM/runtime confirmation remain open.
- Party, field actor and battle roster capacities are now distinguished in [the roster report](research/party-field-actor-and-battle-roster-capacities.md): active menu/battle party capacity 4, equipment stat traversal of 7 records, four scene party ID entries plus one `$FF` terminator and a separate five-byte follower trail, 40 shared actor slots, a separate capsule pointer, and six enemy pointer slots. Text party add/remove commands check duplicates/capacity, update the four IDs, shift IDs on removal, restore the fifth byte to `$FF`, and trigger field actor rebuild; exact mapping from party IDs to follower trail indices remains open.
- Party progression is partially mapped in [the level report](research/party-level-thresholds-and-stat-growth.md): per-member fixed-point experience thresholds, level-check flow, seven random-scale calls with slot 5 overwritten (six effective random gains), cap limiting, and derived-stat refresh. [Base and derived stat arithmetic](research/party-base-and-derived-stat-calculation.md) records the table stride, seven base accumulators, modifier sums, one cap, and override words. Table bytes, semantic stat labels, and original-ROM fixtures remain open. The level-threshold harness now passes 795 synthetic checks: all encoded levels `$62..$FF` yield `$98967F`, tested X/DBR/stack are restored, and a synthetic level-1 start-step fixture yields 10. These do not validate original growth tables or reachability. A separate 16-check stat-growth harness confirms the Y=6..0 loop makes seven random-scale calls before slot 5 is zeroed, and checks cap/zero handling plus the synthetic BRK boundary; its child outputs are fixtures. A separate 24-check level-up harness confirms threshold-cache mismatch returns 2, one-below-cap returns 0, cap equality at level `$62` increments to `$63` and refreshes the cache, and max level `$63` does not increment. The battle-results caller retries the one-level operation while carry is set, requests sound `$44`, then consumes nonzero gain bytes `$0A38..$0A3E` for acknowledgement-gated result lines.
- The battle script VM is documented in [the VM routing report](research/battle-script-vm-and-item-script-routing.md), [opcode ledger](research/battle-script-opcode-ledger.md), and new [listing-table join](research/battle-opcode-table-listing-and-handler-join.md): the 93 words in the pinned USA listing map to 85 named handler targets and eight BRK targets, and all 85 named targets have current C switch cases. This does not independently verify the listing against the absent exact ROM or establish authored script reachability; individual cases can still hand off internally.
- The previously unknown RNG subsystem is now partially mapped in [the RNG report](research/random-generator-state-and-callsites.md): 55-byte table seed/refill and wrap rules, multiplier scaling, guarded boot seed, major caller families, and separate Ancient Cave and battle-drift paths. Original-ROM output fixtures and a complete semantic callsite inventory remain open.
- The spell subsystem is partially mapped in [the spell report](research/spell-learning-field-use-and-data-contract.md): bank-$95 record lookup, per-member 36-slot learn lists and eligibility checks, and a stable in-place two-group menu partition by record bit `$40`. The member-switch path resolves `WRAM_MENU_SPELL_MEMBER` through `$82:9971` and sets DP `$2A` to that member's record `+$96`; first-open setup and whether every sort entry uses that path remain open. Field-use cost/flag/target/script ordering, separate MP deduction, and battle-script entry are also mapped. Table bytes, effect-script catalog, and original-ROM runtime verification remain open.
- Field dialogue/text control is now partially documented in [the text VM report](research/field-dialogue-text-vm-and-cursor.md): per-map eight-byte scene-record selection, facing interaction probe through point record into a scheduled event slot, event-VM scene-control operand through keyed record lookup into text-pointer installation; it also maps banked script pointers, byte classification, opcode-table dispatch, subscript and return flow, choice target selection, dictionary-pointer lookup and pre-measurement, glyph upload and print pacing. Actual text, per-NPC target records, full opcode semantics, and ROM/runtime confirmation remain open.
- The field-event interpreter is now documented in [the field-event VM report](research/field-event-vm-execution-and-pointer-contract.md): banked byte/word reads, opcode-table dispatch, eight event slots, WAIT/END behavior, variable operands, relative GOTO, and execution-budget handoff. [The trigger-to-slot report](research/field-trigger-to-event-slot-path.md) adds the field update order, contact scan, pending-event gates, and slot initialization. [The list/condition report](research/field-event-list-and-condition-records.md) maps the source-level 8-bit key/16-bit relative target list shape and condition dispatch loop. [Map-ID to event-block mapping](research/map-id-to-field-event-block.md) documents the separate per-map event-base table and 10-byte header-record attribute publish path. [Map object record analysis](research/map-object-records-and-runtime-slots.md) distinguishes those records from the 3-byte pending-position list and two placement/shape lists, all using the shared $7E:F000 work window in different phases. A specific consumer now confirms map-record byte 8 bit 4 gates one object-actor reaction path; the separate opcode-controlled object-state bitmap has a bit-index lookup but broader bit meanings remain open. [Map-change event reset scope](research/map-change-field-event-reset-scope.md) records the map install call order, exact WRAM ranges cleared by $83:B581, the TDC/D-register dependency, and the distinct text-opcode-$AA and field-save transfer for script flags D100-D103. Session setup separately TDC-initializes the eight timer bytes; this is not generalized to ordinary map changes. Higher flag-ID semantics and full slot lifecycle remain open. The central reset/timer/save-transfer instruction sequences were cross-checked against the cloned `recomp/program/usa.asm` listing, not against a fresh ROM dump. The listing has no $8F section, so it does not supply the map-specific `$8F:8000` table bytes. The [Arek/Daos inventory](research/arek-daos-evidence-inventory.md) finds shrine-map/asset evidence but no readable source evidence of a further Arek story appearance or secret trigger; compressed ROM data is not covered by that search. This is source-level coverage only; ROM table/data verification and complete event-to-map linkage remain open.
- Battle source paths are partially mapped across separate reports: [encounter/turn flow and outcome](research/battle-encounters-turn-order-and-outcome.md), [target HP/MP/stat/status application](research/battle-target-action-hp-mp-and-status.md), [actor markers and record-pointer slots](research/battle-battler-identities-and-record-pointers.md), [script action requests](research/battle-script-action-requests.md), and [enemy rewards and drops](research/battle-enemy-rewards-exp-gold-and-drops.md). Findings cover encounter generation, target-count scaling, standard attack setup, status ticks, dispatch, reward accumulation and distribution. They remain bounded source evidence, not full battle coverage.
- Field movement and collision are partially mapped: fine-position math, occupancy, directional masks, height probes, vehicle fallback, object/script push, listed-actor steps, actor-to-point movement with bank-$91 secondary-script install, and primary opcodes `$11/$2E` for listed-point approach and target/blocked-event dispatch. Exact script rows, complete flag meaning, authored map/event records, caller/runtime composition, and ROM-backed cases remain open.
- The item-reward overflow route is now traced through its cursor setup: `$82:9D55` loads cursor-grid ID `$E0`; `$82:89C4` reaches `$82:891E`, which reads the row-count byte from `$A6:F518+$E0+3` into `$14F7+X`. Since `$14ED` starts at row 1 and shared input bounds rows by that count, row 4 needs a count of at least 5. The authored layout byte is absent, so the possible discard route is still not proven reachable. Details and branch caveats are in [the field input/reward report](research/field-player-input-to-movement.md).
- The two item `$20` tests in that path are distinct: `$82:B104` checks bit `$20` of item-record byte 0 returned by `$81:F194`; cross-callers show the same bit blocks sale and equipment discard, and the Ancient Cave collector names it `ITEM_FLAG_EXCLUDED` and skips marked records. `$82:FC1F` checks bit `$20` at full-record offset `$0D`, named `INVENTORY_NO_DISCARD`. These source labels do not establish which authored items carry the bit or their visible descriptions.
- The first item-record byte now has a partial consumer ledger in the field/item report: `$02` is Ancient-Cave field usability, `$08` is the equipment-slot test, `$20` is Cave exclusion plus sale/discard protection and a special row attribute, while `$01/$40` participate in separate row-attribute branches. The bits are source-consumer facts, not a complete schema; record values and the UI meanings of draw attributes are unavailable.
- Inventory discard and shop stock now share a mapped saved per-item counter: `$82:FC1F` supplies selected stack quantity to `$82:FC97`, which adds at most 15 and saturates the nibble before 16-bit `STZ` clears the full packed inventory word. `$82:FC7D` reads that nibble, `$82:E433` builds a nonzero-count shop list, mode-3 purchase preparation limits purchases from that stock, and successful mode-3 transactions decrement it. Other increment callers (equipment removal, discard, and a gated Capsule path) still need intent/transaction analysis. Main-menu list index 6 also writes `$FF` over `$7F:F080..$7F:F168` (233 bytes), short of the full 256-byte save span; that write's purpose and user-facing label are unknown. The strict-C11 helper harness now passes 19 synthetic checks, including ID-zero read/write asymmetry and list construction; the underflow case does not establish a reachable game input. See [the shop-flow report](research/item-packed-count-shop-flow.md) and [README](README.md).
- Current validation: the incremental `cmake --build build/linux --parallel 2` succeeds in the separate workspace cache at the same pinned upstream revision. CTest reports no registered tests. The archive's Python utility suite passes all 9 tests (`python3 -m unittest discover -s projects/lufia2/tools -p 'test_*.py' -v`); these cover opcode/room inventory tools. The synthetic action-message harness passes 10 checks: seven parser/dictionary/remap cases and three formatter cases for one-line pad, newline row pad/final pad, and control+payload column accounting. It verifies output bounds, NUL/sentinel, and CPU/stack restoration. The bus uses immediate multiplication and separate synthetic formatter source/output buffers; this does not establish SNES timing, the original caller layout, or ROM text. A fresh configure completed decomp manifest/CFG analysis but stopped at missing OpenGL development libraries after using SDL's headless configuration flag. See [SOURCE_BASIS.md](SOURCE_BASIS.md).

On 2026-12-30, refreshed checks against the archived source: a clean configure and full `lufia2_decomp` static-library build succeeded; the existing full host executable rebuilt successfully and has no missing shared libraries; all 35 strict-warning C synthetic harnesses passed; all 23 Python utility tests passed. CTest still reports no registered tests. These checks cover source-defined logic and synthetic fixtures, not original ROM data or full gameplay. Exact commands and artifact limits are in [SOURCE_BASIS.md](SOURCE_BASIS.md).

- The field-script flag save path is now traced end to end in [the reset report](research/map-change-field-event-reset-scope.md): save-game call order captures D100-D103 into the 2-KiB work buffer, packs the record/checksum, then writes/encrypts the selected SRAM file; load reverses the path. This is pinned-source evidence only; there is still no fresh ROM or real-save runtime comparison.

## Current blockers to stronger completeness claims

1. The exact US ROM is absent from the present workspace, so ROM hash, raw asset extraction, and ROM-to-source comparisons cannot be independently repeated here.

Latest host validation: a clean SDL headless configure and full `Lufia2Recomp` build succeeded after explicitly passing CMake the installed versioned `libOpenGL.so.0`, `libGLX.so.0`, and `libGL.so.1` paths plus `OpenGL_GL_PREFERENCE=LEGACY`. The native analyzer processed 34 roots / 1,552 exact variants / 100,980 edges and emitted 1,543 AOT / 9 LLE variants. The x86-64 executable links with no missing shared libraries. CTest reports no registered tests, and no ROM runtime check was possible because the ROM is absent. Exact configure/build commands and the GLVND link-target detail are in [SOURCE_BASIS.md](SOURCE_BASIS.md).
2. Runtime behavior is only covered where tests/replays and fixtures exist. Prior notes are not a substitute for re-running those artifacts.
3. Full map/event, dialogue, battle, item, save, RNG, sound, and graphics coverage is not yet demonstrated. Capsule, Ancient Cave, and movement/collision are partially mapped but lack complete catalogs and independent ROM runtime validation. Use [COVERAGE.md](COVERAGE.md) as the conservative ledger.
4. Some paths depend on live PPU/APU state, caller context, or unavailable asset payloads. Keep these classified as unknown until evidence closes the gap.

## Working rules

For each next subsystem, state the exact source revision/files and evidence; classify conclusions as confirmed, inferred, or unknown; preserve original 65816 width, flags, ordering, and memory effects; add no guessed original values; and record the smallest reproducible build/test result. Do not equate function inventory size, an emulator build, or a successful sample replay with whole-game completeness.


## Event VM bounded source audit

The existing event VM report includes the dispatch-budget audit: 174 distinct IDs are explicitly named or ranged in opcode comments in the pinned source enum, `$80:E5A4` is indexed by `opcode*2`, and a weighted 4096 per-tick budget can hand off at `$80:CC3F`. An earlier count of 155 omitted the expansion of the END and point-arithmetic ID ranges. Heavy opcode families add 63 or 255 units. This is source-comment coverage only; full ROM table values, every operand contract, event data joins, and reachability remain open.

A targeted follow-up checked the pinned USA listing and decomp metadata/docs/source for the 17 handler constants lacking byte-ID comments. The game-data run map places `$80:E5A4` inside `tables.dat`; its remaining table-type run has capacity for 191 word slots. Subtracting the 174 annotated IDs leaves 17 candidate IDs (`06 0B 0E 1A 1F 7A 8C–92 A8 B9 BB BE`), equal in count to unannotated handler constants. This is a structural inference only; absent pointer bytes prevent pairing candidates to handlers or proving actual table extent/reachability. See [the evidence-boundary report](research/event-opcode-unannotated-handler-routing.md) and [the candidate-span tool](tools/event_opcode_data_span.py).

## Text VM interpreter pass

Expanded the dialogue report with byte-class thresholds, the `$80:CA14` indexed command dispatch, subscript/pointer-bank handling, glyph-to-VRAM upload and delay order, and choice/variable branching. Coverage is still source-only: the exact US-ROM text/command tables and concrete NPC dialogue graph were not examined. This pass used no ROM and ran no build/tests/emulator.

Mapped the pinned `scripts/text_tool.py` export surface and its dependencies in [the text-data report](research/text-data-catalog-and-export-pipeline.md): nine statically sized name/label tables, metadata for 112 unique US menu roots, and a 242-scene extraction loop. `text_strings.json` contains addresses and usage kinds, not text bytes; exact strings and per-scene runs are read from first-start `gamedata`, which is absent in this workspace. The report records this as a precise data boundary, not a closed dialogue catalog.

Followed the host's first-start data path through `LoadVerifiedRom` and `Lufia2GameDataExport`: the US input is size- and SHA-1-allowlisted (expected source SHA-1 recorded in the report), the image is split into six CRC-checked L2GD files, and the packed layout covers `0x2804C8` bytes with code runs omitted. Added `tools/gamedata_run_inventory.py` and regression tests; the report records per-type run and serialized-byte counts. No source-run table values or actual ROM-derived data were inferred.

The new inventory validates all 1,237 packed runs sum to `0x2804C8`; its three focused parser tests passed and the full Python suite reached 26 tests. The event-span tool then added five candidate-domain cases; the latest full Python run passes 31 tests. These are source-layout checks only; they do not validate any ROM digest or exported file payload.

## Enemy action decision pipeline boundary

The battle queue's randomized priority determines when an enemy is scheduled. At execution, `$81:B1C9` resolves a per-battler script offset from record `+$4A` and character key at `+$50`, or uses the bank-$85 fallback `$EF20`; `$81:FAC9` enters the `$85:B452` VM. VM handlers can write action-code/argument requests at `$7F:F454/$7F:F456`. This confirms the queue and action-selection path are separate, but the per-enemy scripts, bank-$96 table bytes, fallback contents, and complete choice policy remain unknown. The `$7F:F5A6` staging-array producer gap is separate. Source/listing audit only; no ROM/runtime validation in this pass. See [battle report](research/battle-encounters-turn-order-and-outcome.md) and [action-request report](research/battle-script-action-requests.md).

The target-action source-pointer audit also bounds `$85:CE21` as the direct recovered-C caller of `$85:CE6F`: it does not assign DP `$B5..$B7`, so the 136-byte action source remains inherited/unknown at that boundary. The separate 12-byte action and turn copies through `$B8` and `$B5` do not establish its producer. See [target-action report](research/battle-target-action-hp-mp-and-status.md).

The battle-script VM's direct `$7F:F454/$7F:F456` action-request writers are now fully enumerated within `battle_script.c`: 14 opcodes write action codes, with each argument path and write width recorded. This does not establish which opcode streams occur in original battle scripts or cover indirect writers outside that file. See [action-request report](research/battle-script-action-requests.md).

The consumer boundary is also mapped: opcode `$01` calls `$81:A832`, which saves the action-work span, re-resolves target mask `$F450`, then reads `$F454 & $1F` and dispatches through `$81:A867`. Handler paths read `$F456` as a byte or word. The checked-in USA listing at `$81:A867` provides all 32 table words; an inventory joins every index to one of 18 named handlers. Retail-ROM comparison and authored type occurrence remain open; see [action-type table](research/battle-action-type-dispatch-table.md).

Party action staging independently confirms that type/parameter fields at `$1B83/$1B85` copy to selected-record offsets `+6/+8`, matching dispatcher field offsets `$F454/$F456`. The exact long-pointer initialization connecting that selected record to dispatcher work remains unverified. Source-defined party type codes now join to the `$81:A867` listing table: attack, begin spell, begin item, defend, and IP. See [action-request report](research/battle-script-action-requests.md).

At `$81:A79A`, a party actor with status bit `$10` is explicitly assigned dispatch type `$0F` and skips the normal action-record reload before `$81:A832`. The USA listing table maps `$0F` to `Lufia2BattleFollowupAction`; exact caller context and full behavior remain open. See [action-type table](research/battle-action-type-dispatch-table.md).

## Latest bounded field audit

The new trigger/condition report records source-defined interaction point-record structure, the selector-byte-to-event-start path, position-event selector entry, a distinct rectangle-search helper, and event conditions over leader positions, map cells and object lists. This improves the field trigger execution model but does not close the data side: exact ROM point/event/scene records, their loaders, concrete NPC and map joins, full operands and reachability still require data evidence. No ROM-byte read, build, test, or runtime work occurred in this pass.

## Latest map-data staging finding

Follow-up on the Object-VM push branch: the header byte `+5 >= 2` path resolves a pending slot by matching probe X/Y, derives `key-$10`, and calls the field push handler. The handler applies secondary-probe and map/ground checks (attribute bit `$80`, cell values `$01/$09`, tile-height equality); only its allowed path performs actor claim/update work. It returns normally after a denied move, and the caller proceeds without reading a distinct success flag. These conditions are source facts; gameplay labels and authored-map reachability remain unknown. Details: [map object records](research/map-object-records-and-runtime-slots.md).

The adjacent object-record transition is also bounded: header byte `+6` optionally spawns an actor; header byte `+9` optionally routes a placed-object update. A found pending slot is invalidated when header bytes `+7 OR +8 == 0`; the update sequence copies and renders object tiles, adjusts object height, refreshes attributes, and clears occupancy bit `$08`. Concrete records and ROM-backed reachability remain open in the same report.

The pending-list offset contract is now source-mapped: `$7E:F028` feeds a 16-bit X offset to the 3-byte `slot/X/Y` scan at `$7E:F000 + X`, and map install invokes that initializer at `$83:B575`. The map-header loader is the candidate source of the bytes, but concrete map values, copy length and buffer lifetime remain unverified.

Consumer inventory for maprecord bytes 7/8 now covers state masks `$02/$20/$08/$10` and property masks `$02/$04`: point-record/jump gating, object-apply actions 1/2, interaction selection, leader reaction, and movement event/height branches. These are caller effects, not semantic field names; details and callsite limits are in [map object records](research/map-object-records-and-runtime-slots.md).

The field-event cell-type branch is another confirmed state consumer: state bit `$01` is tested by the IF/UNLESS cell-type opcode pair after the attribute-key gate; a clear gate returns A=`0`. This is a raw predicate mapping, not a decoded map-object label.

A WRAM lifetime alias also surfaced: the byte-8 maprecord array at `$7F:D386..$7F:D465` overlaps the declared world-scene stream buffer beginning `$7F:D400`; the world-scene reset explicitly stores at `$7F:D400` (Properties slot 122). This proves physical reuse, not concurrent corruption. Whether map properties must remain live during that scene phase is unverified; see [map object records](research/map-object-records-and-runtime-slots.md).

`Lufia2EventMapObject` now joins the maprecord key to an offset-`$16`, stride-10 search and publishes record bytes `+1` (flags), `+2..+3` (source X) and `+4..+5` (16-bit width). The Object-VM `byte+5 >= 2` test is therefore the width field's high-byte threshold (`>= $0200` as an unsigned word); its units and gameplay interpretation remain unknown.

Selected downstream consumers establish Source-X/Y as tile-copy inputs, Width plus object-height as pending-region bounds, record flags `$02` as a region mark/remove/restore gate, and mask `$22` as an object-attribute refresh gate. The region bounds are formed and compared in 8-bit arithmetic with no explicit wraparound interval path. Save/restore paths show these are mutable working fields after load. Exact units, overflow cases, map values and full flag names remain open.

Static maprecord bytes and script object bits are confirmed separate: inspected MapHeaderPublish is the only explicit writer of the byte-7/byte-8 arrays; Event bit test/set/clear changes the nine-byte save-state pool at `$7F:D095`. The ID-to-byte helper has no bound check; IDs 0–71 fit the saved pool, while authored use of higher IDs is unknown. The reset helper's two 8-bit stores per iteration cover pool bytes 0–7 from D's low byte and leave byte 8 untouched. Its transition caller and conditional map-session caller are traced in [the object-bit pool report](research/object-bit-pool-boundary.md); save/restore copies all nine bytes. Pool byte 8 aliases `$7F:D09D`, also used for player movement direction/object facing. Whether authored IDs `$40..$47` exercise this shared byte, and its first-use initialization, remain open.

Event bit operands preserve literal bytes `$00..$BF`, remap `$C0..$FA` to `$00..$3A`, and route `$FB..$FF` through event variables. Variable results load one byte, remap `$C0..$DF` to `$00..$1F`, and leave `$E0..$FF` unchanged; the static result domain remains `$00..$FF`. Text `TEST_OBJECT_BIT` passes its next byte directly. Both interfaces can exceed the nine-byte saved pool's ID range `$00..$47`; actual ROM/text values remain unavailable, so no runtime defect is claimed.

Source cross-reference shows `$7E:F000` is reused by different field record families rather than defining one universal record type. `Lufia2FieldLoadMapHeader` selects normal map or Cave header pointer/bank and copies the header to Y=`$F000` through `$83:057D`, bound to `Lufia2RamBlockMove` (`A+1` bytes). For the initial-position lookup, `$80:C05C` enters `$80:BFAA` with X=`$0E`; BFAA reads the 16-bit list offset from `$7E:F00E`, then scans key/X/Y triples at `$7E:F000 + offset` with stride 3. Other confirmed callers use offset slots `$02/$04/$06/$10/$14/$16/$22/$26` with separate record strides and payload uses. Pending-object initialization separately reads its direct list offset from `$7E:F028`, walks 3-byte coordinate records, and calls `$83:FB51`. Under its `$F0` gate, the probe leaves the attribute key in X and reads the state byte at the map-record array index `key - $10`; downstream object/event consumers subtract `$10` before re-finding or dispatching that header record. `ObjectChooseInteractionRecord` then branches on state masks `$10/$08`, properties mask `$02`, and header byte `+5` versus 2 (raw meanings unresolved). Actual map values and branch reachability remain open; see [map-record staging](research/field-map-record-staging-and-wram-aliases.md) and [map object records](research/map-object-records-and-runtime-slots.md).

## Latest map event pointer join

Source cross-reference confirms that `Lufia2FieldInitializeMapEvents` writes `$91:B8B5 + mapID*2` into `$7F:D1A0`, the same WRAM location declared as `WRAM_FIELD_OBJECT_CONDITION_LIST_OFFSET` and consumed by the object-condition list readers in bank `$91`. Event-script-base lookup is a separate `mapID*3` table at `$8F:8000`, with `$FFFF` sentinel and offset/bank rebasing. Added the dedicated report and index entry. ROM values and complete per-map joins remain open.

## Scene lookup and text installation

Source tracing now connects map-selected scene base/bank (`$87:8010/$87:8012`, stride 8) to field scene-control request-byte lookup and target text-pointer installation. The record reader handles relative targets and bank advance in the pinned source. This closes a source-level architectural path while preserving the unresolved data layer: no exact table bytes, per-map keys, NPC callers, dialogue text or full runtime reachability was verified. The expanded source chain is recorded in the dialogue VM and event-trigger reports.

## Scene-text reference expansion contract

Added the source-defined `$0A` scene-text dictionary reference format: two offset bytes masked to 12 bits plus a third byte whose upper nibble encodes length minus two; dictionary bytes are copied from bank `$87` into `$7E` output and the expanded result ends with NUL. Dictionary contents and concrete text records remain unavailable; the finding does not provide any full dialogue extraction.

## Scene resource path distinction

The map-record report now includes the indexed scene-graphics resource list: normal map index table `$CFFBA6`, resource pointer table `$CFFC98`, Cave-specific WRAM pointer, bank `$A1`, count mask `$7F`, offset array and two-byte per-record header staging. This is distinct from `$87` dialog scene blocks and the other map/event data paths. No resource table values or actual assets were verified.

## Actor-keyed Scene search

Source cross-reference adds an actor-keyed Scene lookup: `ObjectReactToMapRecord` passes an Actor ID to the shared Scene selector with X=`6`, and handles no record by setting actor flag `$04` and timer `$09`. Event-control uses X=`4` with a script request byte. This expands the known source call graph, but the selector meanings, concrete records and displayed behavior remain unverified.

## Scene lookup format and cursor boundary

The keyed scene search reads a group-relative directory word, then searches entries containing one key byte and one 16-bit target offset, terminating on `$FF`; miss is `$FFFF`. Scene operands are little-endian byte reads. Pointer wrap after reading `$FFFF` advances the bank and resets the cursor to `$8000`. The search body lacks an explicit iteration counter, so concrete terminator/data verification remains an open ROM-level task.

## Session reset and pointer refresh

Documented field-session sequences in `map-change-field-event-reset-scope.md`: the resume-setup path initializes map events, selects map scene base/bank, loads header and then performs actor installation; the `LoadSessionMap` path orders transition/actor work before event and scene-base initialization. Event call records are written with TDC fill and map-specific script/condition pointers are recomputed. Scene base/bank are overwritten, while script-bank/cursor are not cleared by the selector routine itself. Exact TDC value remains dependent on CPU direct-page state.

## Scene-bootstrap text lifecycle

Added source-traced start/transition/resume record codes, map-text pointer pair and temporary base restore, plus exact `SceneResetTextState`/`SceneBootstrapClearText` field lists. This improves the map-reset and text-state audit without claiming all scene WRAM is cleared: script bank, cursor, return pointers, choice state and actor data remain separately open.

## Battle turn queue audit

Added source-traced queue ordering: actor plus 16-bit priority records, descending sort, stable equal-priority insertion, enemy/capsule status gating, randomized spread path (`$0D`, two draws), and party base+bonus path. Recorded D-register-dependent underflow correction and left full-capacity queue behavior unverified. No battle runtime or ROM fixture was used.

## Battle turn queue capacity follow-up

Bounded normal collection to four party slots, six enemy slots and one capsule slot (11 active maximum with a 12-slot turn queue). Documented `$FF` invalidation tombstones, left-compacting removal and final-slot zeroing. The insertion primitive itself is unguarded for nonstandard duplicate/extra insertions; no universal overflow claim is made.

## Latest battle continuation

Queue consumption is now linked to the prior insertion/removal audit in [the battle report](research/battle-encounters-turn-order-and-outcome.md): the turn executor's `$00` end marker, `$FF` tombstone skip, live-action load/stage path, carry-controlled early exit, and post-queue cleanup are documented. The action dispatcher rechecks the no-turn mask for non-`$20` actor markers and routes masked actors to the immediate skip handler. These findings are source-only; the side effects behind the follow-up child, timing of status changes, full table bytes, and runtime outcome remain open.


## Battle status-gate continuation

The turn-gate mask is now cross-referenced with the source status-recovery path in [the battle report](research/battle-encounters-turn-order-and-outcome.md). It is composite `$2C`, covering `$04`, `$08`, and `$20`; `$04` is named downed, while `$08` and `$20` are processed by per-status cure checks alongside `$10`. Their original names and exact status data remain unresolved. This connects queue eligibility and dispatch/presentation gates to status processing without claiming full status semantics.


## Timed status expiration continuation

The battle report now maps the per-target expiration timer: selected record flag `$80`, countdown byte `+6`, and timer-zero branch clearing actor-status bit `$80` before the expiration message. The scan skips downed/unresolved targets and walks two selector-mask groups. The no-turn bits `$04/$08/$20` are not cleared by this expiration path. `Lufia2BattleExecuteTurns` calls expiry `$85:9099` followed by recovery `$85:8F67` after the zero terminator; an early carry exit bypasses it. Runtime behavior remains unverified.


## Status target-slot mapping

The status scan now joins to the battle roster pointer table: $81:B2B5 maps party-side bits to four party pointers plus Capsule at index 4, and enemy-side bit 7 offsets six enemy indices by five. Exact scan masks and addresses are recorded in the battle and roster reports. This confirms the Capsule is included in party-side target scanning despite having a separate declared pointer.


## Status UI to roster alignment

The five status-marker records and five icon sprite states align with pointer indices 0–4: four battle party members plus Capsule. Source maps marker activation, status-byte copy, hidden conditions and table-driven icon cycling. The icon tables and rendered parity are not audited, so this is a structural mapping only.


## Status icon table evidence limit

The USA listing shows icon/period table references but omits their data locations. Its generated code-only image cannot supply the values, so icon-to-status names and period mappings remain unknown until a matching ROM or data dump is available. The structural five-slot UI mapping remains source-confirmed.


## Status recovery dataflow limit

Status cure order and roll inputs are source-mapped, including the unusual live-A behavior across iterations. The USA listing does not contain the $85:8Fxx recovery routine, so the register behavior has not been verified against a raw US-ROM execution trace. Keep status semantics partial.


## Status marker lifecycle continuation

Marker synchronization occurs in the status-message path; shared frame-input upkeep advances the five status icons before waiting for the frame counter. The 45-frame status-message loop uses this upkeep. Battle results clears marker sentinels and five sprite-state words, not all marker bytes or the underlying status fields. This is now recorded in the battle report; other reset/lifecycle contexts remain open.


## Battle status marker reorder

Party formation swaps move IDs, battler pointers and complete four-byte marker records together, while Capsule slot 4 remains outside party reorder. This closes the source-level question of whether an ordinary party swap leaves an actor's status marker behind. Visual/runtime confirmation remains open.


## Command and turn status masks

Source distinguishes no-command mask $3C from no-turn mask $2C. The party turn builder tests bit $10 and stages action type $0F, but status recovery also processes bit $10; its semantic meaning is therefore not established as pure selection bookkeeping. The report now records consumers without assigning a player-facing name. Runtime behavior remains untested.


## Host INI fallback follow-up

Local Lufia INI readers' case handling, comment trimming, first-key behavior, boolean literals, truncation, and per-setting defaults are now documented in the host settings report. Missing files get defaults; existing malformed files are not regenerated. Generic launcher ParseConfigFile behavior remains outside the local reader trace.


## Generic host INI parser boundary

The host settings report includes the `snesrecomp` parser at revision `678b0656de909ffb9b762ff32dabc9e13425c811` and Lufia's generated config overlay. The generic parser accepts `[Lufia2Features]` as a host-owned section through that overlay, then ignores its values; Lufia's later local reader consumes them. A headless startup confirmed this section is not warned as invalid. Five graphics keys still trigger generic “Can't parse” diagnostics because only three game-owned keys are whitelisted there; the later local visual reader consumes the five warned keys. The dummy video driver could not create the OpenGL window, and no ROM/runtime reset was exercised.

Added regression coverage for the field-event route inventory. The test verifies all 162 enum handler names appear across the main, actor/object, condition, compare, and cell-operation routes; verifies per-route counts `57/71/17/12/9`; and checks that the only multi-route names are the four script-cost-prefixed actor/object handlers. The full Python inventory suite passed 12 tests. This is a source inventory check, not a byte-level `$80:E5A4` ROM table or authored-script reachability test.

Extended the L2RD v6 inventory CLI with `--details` and captured all 98 metadata rows in `research/l2rooms-v6-map-records.csv`. Each row includes the host metadata's map ID, dimensions, kind, paint band, codec, patch count, payload size, and BG1/BG2 void-mode codes. The CSV is explicitly not an original-ROM map catalog; a regression test re-derives and compares it against the checked-in asset. All 14 Python inventory tests passed.

Added a synthetic Ancient Cave random-helper test against the pinned decomp library. Seven checks cover Mode 7 scale (`$FF*$FF -> $FE`), the random-index helper's 8-bit doubling/wrap into X16 (`$FE -> $FC`), the wrapped two-draw mean (`$FE+$FE -> $FC >> 1 = $7E`), two RNG-index increments, and the wrong-bank handoff. This exercises the extracted helpers with a minimal synthetic register model, not the complete floor generator or ROM RNG state.

Traced Ancient Cave entry/exit snapshot mechanics through the same five-byte descriptor table at `$84:$8B20`: destination word, bank byte, length word, terminated by `$FFFF`. Entry streams selected source ranges into `$7F:B000` through `$2180`; exit replays those packed bytes to each descriptor destination. The named backup count is 1,931, but the loops are table-terminated and do not enforce it. The exact table rows and copied-byte sum remain unverified without ROM data. The separate saved-item list begins at `$7F:BF00`.

The Cave item-list source path now has a precise count boundary: it scans 466 two-byte item-pointer slots, appends selected IDs with 16-bit list-end pointers, then the chest selector reads only the end pointer's low byte and divides by two. With the even list bases, the selection limit is candidate count modulo 128; the source can append beyond 127, but exact ROM item flags are needed to know if either list reaches that boundary. This is a confirmed source arithmetic fact, not a confirmed retail-game defect.

Added `tools/run_synthetic_c_harnesses.py` because the pinned decomp CTest project registers no tests. Against the freshly built decomp/resource-format libraries, it compiled and ran all 28 `*_test.c` files plus `resource_codec_smoke.c`: 29 C harnesses passed. The Python inventory suite also passed all 14 tests. These are synthetic source checks only; no ROM-backed game session was available.


## INI write-side follow-up

The host settings report now maps both key-scoped Lufia setting persistence and generic runner config writes. Each reconstructs config.ini directly through `wb`; duplicate active keys beyond the first are retained, and the Lufia write helper does not return file-write success. Crash-safe/atomic persistence has not been established, and no fault-injection or live config test was run.


## SRAM migration follow-up

The save report now records `saves/lufia2.srm` → `saves/save.srm` migration guards, the Japanese-root exclusion, and the difference between normal shutdown's direct SRAM write and the checked temp/backup variant. A readable but partial generic SRAM file suppresses migration by source rule; actual corrupt/partial compatibility and failure recovery remain untested. No ROM/save fixture was used.


## Test availability and focused capsule harness

`cmake --build build/linux --parallel 2` passed in this pass. `ctest --test-dir build/decomp-tests -N` still reports zero registered tests; the embedded decomp CMake does not register its top-level resource-cli test and the root disables optional platform smoke tests. To add a reproducible check despite that gap, archived `tools/capsule_resume_test.c` and documented a standalone build/run command in `README.md`. A fresh standalone `lufia2_decomp` build succeeded, and the harness compiled with `-Wall -Wextra -Wpedantic -Werror` and passed 213 synthetic checks for capsule offset math, saved level/24-bit experience/stat load/store, record-pointer math, level cap, ability unlock conditions, all seven food-meter pointers, food classification, and per-ID form-state-to-mapped-form lookup. It also checks selected/menu form-field separation. It does not test the full feeding threshold/animation loop and is not a ROM runtime test. The coverage ledger records both the zero-test CTest status and this harness result.


## Manifest coverage metric

The current local generated manifest reports 2,307 verified and selected function records and zero unmatched bindings at source revision `8c0c315d036ce38f48c18c1c766c78c7082e180b`. This is a static replacement-integration count only; it does not close data-table, map/event, runtime or original-ROM gaps. See `SOURCE_BASIS.md` and `COVERAGE.md` for the precise evidence boundary. No ROM was mounted.


## Resource decoder pass

Source tracing now covers the 680-entry SNES resource pointer table and `$80:8E9D` stream decoder format, including its non-consuming literal tokens, high-token flag bits, compact/extended references, overlap copy, and empty-stream edge. The extractor CLI's ROM gate is only size/title/region; exact ROM hash validation belongs to the separate host verifier. No ROM file is mounted now, so no compressed game resources were extracted or cross-checked. See the world-map/resource report.


## Resource decoder smoke evidence

A synthetic C smoke check passed against the resource decoder for literal output, overlapping back-references, bad-reference detection, and the zero-length stream edge. The test source is archived under `tools/resource_codec_smoke.c`; it is not part of CTest and does not validate any actual ROM stream. The ROM remains absent from the current workspace.


## Enemy formation reorder follow-up

Source tracing now covers the `$85:E174` enemy reorder and its target-mask/turn-queue remapping. Display, auxiliary, battler and action records follow the six-slot permutation; bytes marked with bit 7 are preserved by the target remapper, live queue actors are remapped, and `$FF` tombstones are skipped. This is a data-identity path, not enemy AI behavior. Runtime and ROM data validation remain open.


## Enemy action-selection boundary

The shared loader boundary is clarified: `$85:CCCE` clears the action work area; `$85:CDFA` selects a pointer-table entry from A.low's first set bit and bit-7 offset; then 12 staging bytes are copied from `$7F:0000+X` through the direct-page pointer at `$B8`. The slot-reorder path keeps six enemy records aligned and remaps targets. The staging producer, pointer-table contents, AI choice policy and field semantics remain unresolved.


## Action pointer selector follow-up

Mapped all four direct `$85:CDFA` calls in the USA listing and linked party-derived selectors and generic B5/B8 record-copy paths to the C model. The selector arithmetic is known (first set bit, bit-7 base offset 6, 16-bit pointer fetch at `$85:9EEC+2*index`); table bytes remain unavailable. Enemy AI selection is still not established.


## Enemy battler-script route

Enemy-side action dispatch is now connected to script execution: actor high-bit route loads its action record and calls `$81:B1C9`; battler record offset `$4A` selects a relative script offset, with character ID at `$50` resolving the bank-$96 base. Zero offset falls back to `$85:EF20`; `$81:FAC9` builds the banked pointer and invokes `$85:B452`. This maps script delivery, not the enemy's action-choice rules or script/table contents.


## Battler record pointer continuation

The enemy script path now has a source-traced actor-to-record step: enemy turn collection produces `$80 | one-hot-slot`; `$81:C5CF` decodes that to a pointer from `$85:9EC8`. Non-enemy markers resolve party slots 0–3 and Capsule slot 4 through `$0A64`. This connects the queue identity to the battler script record before script dispatch; raw pointer data and zero-marker runtime behavior remain unknown.


## Enemy battler-record source

The `$50` script-related record field is now tied to its source: active enemy slot keys at `$1345` flow through the six-slot setup and `$81:FC0B`, which stores the key at `$50` and resolves the bank-$96 source record through `$96:85C0`. Empty `$FF` slots zero their pointer. The `$4A` script-offset source and its concrete data values are still unknown.


## Script offset producer narrowed

The `$4A` word read by battler-script dispatch is written by the `$81:FC0B` record builder when its bank-$96 source contains selector 7 in a zero-terminated selector/word list. The copied 16-bit payload becomes destination offset `$4A`. This traces the producer mechanism; actual payload values, presence in each enemy record, and referenced script contents remain data/runtime gaps.


## Archive and source checkout verified

The archive was freshly cloned at commit `9115bd990abed37c8363acce84a2f70f1d00d473`. Recursive submodule materialization succeeded: `projects/lufia2/upstream/Lufia2SNESRecomp` is pinned to the analyzed `8c0c315d036ce38f48c18c1c766c78c7082e180b`, and both dependencies match their listed revisions. This confirms the cloned source used by the audit is reachable from this separate Lufia project area and reproducible with its attribution intact. It is a pinned upstream gitlink, not a second copy of the source tree. No ROM was mounted or executed during this check. Details: [SOURCE_BASIS.md](SOURCE_BASIS.md).


## Enemy action staging remains unresolved

The pinned battle C source confirms a six-row, 12-byte-per-enemy action staging region at `$7F:F5A6`, used by formation reorder and target remapping. A targeted search of the checked-in battle C sources found no producer for those rows; the shared action loader's 12-byte copy from `$7F:0000+X` also has no identified producer there. Enemy AI selection, action-record fields/values, and raw data/runtime confirmation remain open. See [the battle report](research/battle-encounters-turn-order-and-outcome.md).


## Enemy action row field boundary

The checked-in USA listing cross-checks the source-defined six-row/12-byte enemy action permutation. Its target-bit remap touches only bytes at row offsets `+0` and `+2` when bit `$80` is set; all other row bytes are moved unchanged by that pass. Field meanings and producer remain unresolved. See [the battle report](research/battle-encounters-turn-order-and-outcome.md).


## Reproduced room metadata check

The L2RD v6 inventory tool completed successfully from the recursive archive checkout: 98 unique metadata entries, valid CRC32, 81 raw paint encodings and 17 codec-2 entries, with 2,706 total paint records. Its embedded ROM hash was not verified against a ROM. See the [world-map inventory report](research/world-map-resource-and-room-data-inventory.md).


## Vehicle movement boundary

The blocked/region movement fallback `$8E:BBAF` now has its current/destination attribute checks and two player callers mapped in the movement report. Both cells must return attribute byte `$06`; the source does not establish a player-facing terrain name for `$06`. It queues actor update script `$48` or `$49` under distinct saved-state checks. Runtime and script meaning remain open.


## World-map movement and vehicle state

Added a separate [world-map vehicle/movement report](research/world-map-vehicle-movement.md). It documents directional target steps, the high-nibble tile-class lookup, `$30/$40` gate branches, and activation/restore routines. Bytes `$7E:09E0/$09E1` are shared with world-scene target-state/pending fields; their meanings are contextual. Original table values and semantic names remain open.


## World-map encounter selection

The new [encounter report](research/world-map-encounter-selection.md) maps the tile-center call, camera-cell counter and saturation edge, normal/special RNG gates, weighted group selection, and battle handoff. Source table values and semantic names for encounter kinds remain unresolved; the exact ROM was not used.


## World encounter to battle-loader join

The encounter report now follows staged world fields into battle loading: $7F:F8A0 becomes the battle-background ID; world sets source $7F:F8A3 to 1 and group/resource $7F:F8A4; the loader therefore calls the group generator and loads generated slot 0. Its source-$FF special-record path is distinct from the world special group-selection branch. The generator's six group bytes flow through $7F:F756..$7F:F75B into enemy group slots $1345..$134A. Table contents and background semantics remain open. See [world encounter report](research/world-map-encounter-selection.md).

## Generated battle encounter construction

The group generator reads four table words per selected group, shuffles candidate group bytes, skips `$FF`, expands selected group/count pairs into enemy keys, pads to six slots, shuffles the result and derives a packed count/flag byte. It adds groups under the accumulated width limit `$19`, with widths obtained from child routines `$81:FBC6/$81:FB8E`; per-enemy flags use `$81:FB79` plus an RNG draw. Concrete tables and semantics remain unknown. See the [world encounter report](research/world-map-encounter-selection.md).

## Enemy-group dimension lookup chain

The group generator's width input now traces to `$81:FBC6` (group key -> bank-$96 sprite word lookup) followed by `$81:FB8E` (sprite key minus one -> packed bank-$97 word masked with `$1F1F`). The loader stores low byte as encounter width at `$1339..$133E`, high byte as height at `$133F..$1344`, and group keys at `$1345..$134A`. Table contents and actual measurements remain unverified. See [world encounter report](research/world-map-encounter-selection.md).

## Field encounter record load and persistence

Direct source-zero battles select a field record at `$7F:F756 + 10 * $7F:F8A4`; the loader consumes six group bytes plus the following flag/work byte. After battle, `$85:EEA1` collects retained group keys, packs their group flags, pads six slots with `$FF`, and writes seven bytes back at that record index. This write is skipped for source 1 and `$FF`; other source meanings remain unresolved. Actor contact stages resource as actor ID minus `$50`, but contact-mode semantics/data population remain open. See [battle report](research/battle-encounters-turn-order-and-outcome.md).

## Battle outcome and field return

Outcome scan `$85:9418` checks four party and six enemy pointers; non-null records with status bit `$04` clear count as present. It writes result 0 when no enemy remains, or 1 when no party remains while enemies do. The field transition routes result 1 on maps `$F0/$F1` through `$84:8B9C` and otherwise to `$83:ACEF`; non-1 results return through field fade, source-dependent `$83:B8BF`, and `$80:E722`. Exact special-map/event semantics remain open. See [battle report](research/battle-encounters-turn-order-and-outcome.md).

### Battle exit contact-rescan link

The `$83:B8BF` call in field return is indexed as `Lufia2FieldProbeActorContact`; the field-trigger implementation scans actor slots 8–39 for contact/overlap and checks contact edges. Ordinary non-`$FF` source return therefore re-enters this scan before `$80:E722` resumes the field path. The exact actor/event is map-data dependent. See [battle report](research/battle-encounters-turn-order-and-outcome.md) and [field trigger report](research/field-event-trigger-and-condition-paths.md).

### Post-battle event list entry

After the field contact rescan, the transition calls `$80:E722` with `X=0`, `Y=$000C`; the event VM uses `Y/2`, so this selects list entry 6 relative to the current field event base. If the base bank is active and a matching condition/script exists, the VM allocates a free event slot and stages its pointer/bank and context. Map-specific script contents and conditions remain open. See [battle report](research/battle-encounters-turn-order-and-outcome.md) and [event VM report](research/field-event-vm-execution-and-pointer-contract.md).

### Map-dependent event base

`$80:E844` initializes the current event base from map ID: table `$8F:8000` is indexed at stride 3 for offset word plus bank byte; `$FFFF` produces base `$FFFF:$FF` (inactive), otherwise base is offset + `$8000` and bank + `$8F`. It also clears event-call records and loads a separate map parameter from `$91:B8B5`. The post-battle selector 6 is therefore resolved in map-specific event data. Concrete table entries/script body remain open. See [battle report](research/battle-encounters-turn-order-and-outcome.md) and [map event mapping](research/map-id-to-field-event-block.md).

### Fixed field event-start callsite selectors

The event VM report now indexes fixed-X callsites to `$80:E722`: map header `Y=$1E` → entry 15; pending init `$04` → 2; probe dispatcher `$02` → 1; position event `$06` → 3; session paths `$00/$20/$00` → 0/16/0; menu reload `$14/$22` → 10/17; battle return `$0C` → 6. These are decoded `Y/2` keys only; X selects a base-relative list-table offset and script meanings/data remain map-dependent. See [event VM report](research/field-event-vm-execution-and-pointer-contract.md).

### Map event base listing cross-check

`recomp/program/usa.asm` independently shows the `$80:E844` `$8F:8000,X` compare/rebase path and bank read at `$8F:8002,X`. The listing has no `org $8F` segment, so it confirms consumer instructions but not per-map event table values. Concrete event bases remain a ROM/data gap. See [map event report](research/map-id-to-field-event-block.md).

## L2RD inventory parser tests

Added `tools/test_l2rooms_inventory.py` with five synthetic cases: valid raw and codec-2 maps, duplicate IDs, payload CRC mismatch, and compressed decoded-size rejection. The exact current test file and archived parser ran via unittest in `/tmp`; all 5 passed. This validates structural checks only and does not verify original ROM identity or map payload correctness. Reproduction command: `python3 -m unittest discover -s projects/lufia2/tools -p 'test_*.py' -v`.

## Special loss fade path

For result 1, high-bit source, and resource other than 11/37, the battle exit uses `$85:EAEF`: it requests message index `$F22A`, sends sound calls `$80:96CC/$80:9692` with A=`$D2`, fades battler IDs `$0F..0` through `$81:B444` using palette level `$40` down by 2, copies CGRAM buffer to `$7F:F1DB`, holds 45 frame-upkeep calls, then performs a final `$0E..0` screen-brightness sequence. Message/sound data and visual parity remain open. See [battle report](research/battle-encounters-turn-order-and-outcome.md).

## Ancient Cave battle defeat linkage

Result 1 on map `$F0/$F1` invokes `$84:8B9C` (`Lufia2AncientCaveDefeat`). Session destination `$F0` invokes the Ancient Cave floor generator `$83:9E31`; when floor is `$63` (99), that generator writes map ID `$F1`. The defeat path marks inventory mode `$FF`, calls the Cave party reset, increments a 16-bit defeat counter with wrap clamp, and stages field/reload flags. This confirms the map-ID relationship; player-facing presentation/runtime remains open. See [battle](research/battle-encounters-turn-order-and-outcome.md) and [Ancient Cave](research/ancient-cave-generator-and-state.md) reports.

### Ancient Cave defeat reset details

Defeat mode `$FF` makes `Lufia2AncientCaveResetParty` skip the Cave initial-item grant, then call default party-record reset and conditional Capsule reset (`$0A7F == 7`). If the Cave exit later runs, nonzero inventory mode selects the saved pre-Cave item list after backed-up state restoration; mode 0 instead selects Cave carry-items. The route to normal Cave exit after every defeat is not established without runtime/map data. See [Ancient Cave report](research/ancient-cave-generator-and-state.md).

### Enemy action staging whole-checkout search

A whole-checkout search found the WRAM declaration and one direct C use: `battle_followup.c` copies/permutates six 12-byte action rows with enemy formation order, then remaps target bits at row offsets +0 and +2. The USA listing has corresponding copy/store/fixup instructions. No other direct symbol/address reference or producer was found across recovered C, metadata, and the listing. Computed-pointer writes or runtime/data-driven paths are not excluded; producer and AI choice policy remain unknown. See [battle report](research/battle-encounters-turn-order-and-outcome.md).

## Latest capsule action and Arek evidence checks

The Capsule battle report now traces the action work parameter at `$7F:F456` through the doubled-word lookup at `$97:F63B`, the low-byte message lookup, and the high-byte effect-ID consumers. The shared consumer has a `$FF` 60-frame pause branch and a separate `$72` result/presentation branch. The expanded synthetic turn-eligibility check passes for a null pointer plus all 224 status-byte values intersecting the no-turn mask (225 checks total). Original table values and a Capsule-specific producer/reachable record are not established; no ROM/runtime validation was performed.

The readable-text scan for `Arek/Arec/Daos` was rerun on the pinned checkout and returns the same four files already listed in the Arek report. This confirms only the checkout's readable names and comments; encoded ROM text, numeric event references and hidden runtime triggers remain untested.

These additions are archived in [the Capsule battle report](research/capsule-monster-battle-link-and-turn.md), [Coverage](COVERAGE.md), and [Work log](WORK_LOG.md).

The Capsule action-pointer helper also has six passing strict C11 synthetic checks for parameter doubling, 16-bit wrap, bank-crossing lookup, and result arithmetic. No original table words were used; source-data reachability is still unknown.


Battle target-action preparation now has one synthetic empty-target-mask check: flag `$0100` plus zero selected targets stores count zero and exits without child calls or division. This closes only the source control-flow edge; real action producers, nonempty target scaling, and ROM/runtime confirmation remain open.


Battle target preparation now has a synthetic two-target scaling fixture (11 passing checks) using factor `$80`; it validates signed and positive scaling/truncation, the second field range, status-chance word division at offset +120, divider and multiplier call counts, and copied working fields. Target bias/application children are stubs. The empty-mask test checks both stored count fields. Original factor table, real action producers, and target outcome/runtime evidence remain open.


The target-action report now traces the `$85:D025` action-bias producer: script-context and action-flag gates, two actor-marker resolver calls, byte addition and six shifts, conditional `$60` addition, and `DAMAGE_FACTOR` storage. Five synthetic wrapper checks pass with resolver return values stubbed. Actor-index and enemy-group data plus gameplay meaning remain unresolved.


The actor-bias resolver now has four synthetic checks for its non-enemy lookup, active-enemy scan/group-flag complement, and no-enemy fallback. Its source-defined table-derived group index has no local bounds check; original data and valid index domain remain unknown.


The target-action report now details the HP/MP application clamp order at 16-bit width: original nonzero changes are recorded before bounds, HP clamps at max/zero, and MP adjusts its working delta at max/zero. This is a source trace only; no full parent-path fixture or original-ROM runtime check was added. A separate exact-pointer ledger for the cloned technical basis and archive boundary is in [HANDOVER.md](HANDOVER.md) and [SOURCE_BASIS.md](SOURCE_BASIS.md).


The target-action report now maps the eight-step add/remove status chance mask path and its merge algebra. A four-case synthetic first-step fixture passes against the pinned local decomp library; full-loop, random-child, authored-table, and original-ROM evidence remain open. The test and reproduction command are in the archive README.


The status-roll analysis is now connected to the `$80:8299` RNG scaling contract: a limit-100 call returns `0..99`, and the add/remove merges use a sample-below-chance threshold for chance bytes `0..100`. This establishes operation order, not original frequency or table values. The synthetic four-case step fixture uses in-range values and passes locally.


A local synthetic regression sweep reran the eight listed battle/capsule harnesses and passed 268 checks total (5 action bias, 4 actor bias, 11 multi-target scaling, 1 empty target mask, 6 Capsule action-pointer arithmetic, 225 Capsule turn eligibility, 4 status-roll first-step checks, 12 action-record pointer checks). These fixtures do not use original ROM data or validate live gameplay.


The action-record pointer report now follows `$85:CDFA` slot arithmetic and the party staging writes to `$7F:0000+X`. Its 12-case synthetic lookup test checks arithmetic against fixture table pointers; the table contents and handoff from the 12-byte command record to the 136-byte DP `$B5` source action remain open.


Status chance provenance is partially mapped: eight chance words live in the copied 136-byte source action; negative HP changes overwrite two removal offsets based on side-marker difference, and multi-target flag `$0100` divides the whole chance-word range by target count. The pointer setup for authored source action records and other chance producers remain open.


The new [battle status lifecycle report](research/battle-status-tick-expiry-and-recovery-cycle.md) maps the after-queue order of HP ticks, timed-status expiry, and recovery scans. It records source-level masks and timer fields, while keeping status names, chance tables, and the incoming DP `$54` tick-scratch state unresolved. No live ROM path was tested.


The status-tick report now traces the immediate caller chain (`BattleRunFrame` → `$81:890A` → `$81:C600`) and confirms neither wrapper seeds DP `$54` before the tick. Its first-tick value depends on predecessor state not yet closed across all action paths; the report leaves it unknown.


## Battle status tick scratch producer

The [status tick report](research/battle-status-tick-expiry-and-recovery-cycle.md) records the 16-bit width flow and `$85:DCEA` producer. Three bounded draws form a 16-bit fraction; the high-word multiply gives `F=floor(L*R/65536)`, with `L=ceil(HP/20)` and `F` in `0..L-1`. The tick amount is `max(1, F+floor(L/2))` for the mapped source path. The ceiling uses `D=0`, initialized at boot with no later source-level direct-page/TCD write found. Previous-turn scratch provenance is closed; original ROM tables, exact RNG sequences, and runtime parity remain open.

## Latest local build check

The pinned source checkout rebuilt successfully with `cmake --build build/linux --parallel 2`. CTest still registers zero tests. Four existing standalone harnesses passed 235 synthetic checks total: 213 capsule-resume, 4 event point-variable, 6 event set-point, and 12 event timer-step checks. These are narrow source-helper checks and provide no original-ROM/runtime parity evidence.

## Save-payload suffix call-site boundary

The [save/load report](research/save-load-erase-menu-flow.md) now records a whole-source caller search for the generic save-buffer and tail-copy APIs: only the known pack/restore field/item-count and Capsule/submenu tail call pairs were found. No extra API caller accounts for the checksum-covered 36-byte suffix. Direct computed writes and unmodeled runtime paths remain possible; the suffix is still unknown.

## Platform test-suite boundary

The source CTest configuration registers no decomp test because its `resource-cli` registration is gated on a missing test script. Platform CMake test generation is blocked by five referenced test files absent from the pinned submodule. Runtime-policy and ROM-verification smoke sources pass when compiled directly. The original Mode 7 smoke has fixture setup errors; an archived, unapplied test-only patch sets OBJ capacities, clears stale OBJ subscreen enable before null-OBJ renders, and aligns native window coordinate checks with a 256-pixel canvas. The corrected temporary copy passes. The source submodule remains pinned and unchanged.

## Music resource path

The [audio report](research/audio-spc-command-and-data-paths.md) now traces text song de-duplication, the `$80:941A` loader, `$3253` header check, header `+1A` branch, fixed/dynamic sample-list passes, 32-entry cache, header upload and mode `$12` handoff. The distinct prepare and play wrappers issue modes 7 and 2 after successful loading. A strict C11 synthetic test passes 39 checks for the 32-slot cache clear/reverse lookup helpers, including the `$FFFF` miss sentinel; authored sample values and PCM parity remain unverified. Static caller tracing bounds sample-list iteration to 32 bytes and shows the two-byte cache count is read as X16 but only its low byte increments in M8 on a unique value; `$FF` table-value reachability remains unknown. The audio source report also distinguishes field/text byte readers from the battle wrapper DP-pointer source and the world wrapper incoming-A boundary; those last two exported wrappers have no direct C callers found in the pinned source search. Song/sample IDs, table bytes, SPC timing and PCM equivalence remain unknown.

## Arek evidence check and archive location

A bounded source-only search found no positive trace of another Arek scene, secret trigger, dialogue, or named asset in the pinned checkout. The result is not proof of absence because encoded script/text IDs, anonymous art, and a mounted exact ROM were not checked. Details and follow-up checks: [Arek appearance and hidden-trigger evidence](research/arek-appearance-and-hidden-trigger-evidence.md).

All durable Lufia work remains grouped in this repository's separate `projects/lufia2/` area. The source basis, exact pinned root/submodule commits, clone instructions, and upstream submodule pointer are documented in [SOURCE_BASIS.md](SOURCE_BASIS.md). This project folder is separate from the CMS area.


## Ancient Cave chest and room-generation bounds

The Ancient Cave report now records exact source thresholds for six ordinary chest-content branches (raw byte bucket counts 82/45/30/5/58/36), dynamic floor-filtered item lists, story/scroll/treasure gates, nominal scaled-draw semantics, room-rectangle limits, and the floor-99 direct route to map `$F1`. The control flow returns when the accepted-room count reaches eight before filling that rectangle, so the fill helper receives at most seven. A small arithmetic check verified the chest buckets cover all 256 byte values. This is pinned-source evidence only; ROM table contents and seed-by-seed original execution remain unverified. Full notes: [Ancient Cave generation and state](research/ancient-cave-generator-and-state.md).

## Event value alias joined to object probes

The event VM report now establishes a cross-module alias: value operand `$BF` indexes `$7F:D133`, adjacent to 31 ordinary global value bytes `$A0..$BE`. Object probe routes `$86/$87` write mode 0/1 there before event startup; event opcode `$A7` writes the probed cell value there; map-event reset clears the full 32-byte span. This reconciles the 31-value count with operand range `$A0..$BF` without assigning one global semantic to the alias. Authored `$BF` uses and map/runtime context remain open.

## Object-bit pool boundary check

The new [object-bit boundary report](research/object-bit-pool-boundary.md) and [synthetic harness](tools/object_bit_pool_boundary_test.c) call the pinned exported Test/Set/Clear/reset helpers. Five checks passed: ID `$47` maps to byte 8 / mask `$80`, set-test-clear works there without changing sentinels, ID `$48` computes an access to byte 9 beyond the nine-byte saved span, and reset writes bytes 0–7 while preserving byte 8. This confirms helper indexing/reset behavior only; ID `$48` authored reachability and byte-8's shared direction/facing use remain unknown without ROM-backed data/runtime evidence.

Lifecycle follow-up maps both `$83:B512` callers: normal field-map transition setup at `$83:8546`, and conditional session map load at `$83:B2A5` when reload-flags bit `$20` is clear. The reset's 8-bit stores cover offsets 0–7 only, while save/restore transfers all nine pool bytes. The last byte therefore survives these reset calls and aliases the separately named movement/facing byte `$7F:D09D`; authored object-bit IDs `$40..$47` and first-use initialization remain open.
Latest pinned-source maintenance check: `cmake --build build/linux --parallel 2` passed; `ctest --test-dir build/linux --output-on-failure -N` found zero registered tests. Git checkout remained clean at root commit `8c0c315d036ce38f48c18c1c766c78c7082e180b` with both expected submodule pins.

Latest fresh build check (2026-12-29): clean CMake configure and `lufia2_decomp` target build both passed from the pinned `lib/lufia2-decomp` subproject. This confirms the static decomp library compiles in this workspace. No desktop executable, ROM, or runtime path was exercised; see [SOURCE_BASIS.md](SOURCE_BASIS.md).

Host-build follow-up: the native analyzer completed 34 roots / 1,543 exact AOT variants / 9 LLE variants. SDL console mode selected dummy/offscreen video and removed the X11/Wayland configure requirement. The full launcher still stops in pinned `recomp-ui` at unconditional `find_package(OpenGL REQUIRED)`. OpenGL development headers/libs are absent and no `sudo` executable exists here; no host executable was produced. Diagnostic root-CMake edits were reverted; the upstream submodule is clean.

Save-menu follow-up distinguishes the outer callers of the name editor: title mode `$00` and field state `$05` both return through `$82:E8B2`, then execute their own wrapper finish path. Those wrappers do not directly call default-record initialization, a save writer, or field-session setup. The shared `$82:F660` snapshot and `$82:838F`/`$82:93C2`/`$86:8DBB` post-dispatch cleanup are now source-mapped; the checked-in title entry clears DP `$30` and calls `$82:E746` with state `$00`; title state `$00` → `$82:E75D` → empty-slot name entry → `$82:E77B` return is joined; empty-slot result now follows session selection by slot index: `$00/$01` to map `$03`, `$02/$03` to map `$68`, then `$83:8000` (`Lufia2FieldRunLoop`); default-record initialization is now confirmed before title selection via `$83:ADCA` → `$81:EC35` → `$81:EC56`; later mutations and ROM/runtime confirmation remain open; see [save/load/erase flow](research/save-load-erase-menu-flow.md).
## Event opcode handler/comment inventory

A reproducible inventory tool now counts 162 `EVENT_OP_*` handler constants, 145 constants with inline opcode-byte labels, 17 without labels, and 174 distinct byte IDs explicitly documented/ranged in comments. Two handlers have multiple byte IDs (END: 11; point arithmetic: 20); no ID in the comments is assigned to multiple constants. This is source-comment coverage only, not a reconstruction of the `$80:E5A4` ROM table; the 82 unlabeled byte values are not thereby proven unsupported. See [inventory report](research/event-opcode-byte-label-inventory.md) and [tool](tools/event_opcode_inventory.py).
## Battle HP-change integer path

Source tracing of `$85:D0CD` now records the signed HP-delta transformation, random variance call order, exact two-stage 24-bit multiply/truncation, 16-bit intermediate wrap, defense underflow behavior at D=0, and damage-factor reduction. The formulas and limits are in [battle-hp-change-integer-path.md](research/battle-hp-change-integer-path.md). Parent target-action verification exists in pinned upstream records, but this pass did not rerun it; full action-record/script input provenance and ROM RNG sequence checks remain open.

## Battle MP and attribute integer paths

The new [MP, attribute, and resource application report](research/battle-mp-attribute-resource-application.md) traces the source arithmetic and application order. MP uses a signed-delta path distinct from HP, including complement-without-increment for negative deltas, an unsigned 16×8 variance product, defense subtraction with zero on underflow, and a negative-path re-negation. Attribute fields use seven relative offsets, a sign bit in the low byte, 16×8 multiplication, hardware 24/8 division by 100, then a rounded half-step before applying the sign. Resource application records requested deltas before clamping, applies HP first, skips ordinary MP/attribute updates on the defeat branch, and keeps scripted and non-scripted attribute destinations separate. These are source-level operation facts; semantic labels, original table values, ROM-backed inputs, and runtime outcomes remain open. The new report is indexed in [README](README.md).


## Field event opcode lookup and dispatch boundary

The new [opcode table and dispatch report](research/field-event-opcode-table-and-dispatch.md) traces the next script byte through `X=2*A`, the 16-bit read at bank-$80 `$E5A4+X`, and the source dispatcher. It separates byte IDs from target offsets and distinguishes the public one-op handoff boundary from the full interpreter loop. The per-tick opcode work cap and 1/63/255 accounting are source facts. Exact table words, authored-script reachability, and ROM/runtime confirmation remain open.


Width-aware analysis of the code-only USA listing from `$80:CC35` at entry M1/X0 resolves the apparent event-index discrepancy: the sequence decodes as `ASL A; XBA; LDA #$00; ROL A; XBA; TAX`, preserving the ninth index bit from ASL carry and yielding full `opcode*2` through `$01FE`. This confirms consistency between the pinned listing and C model, but not fresh exact-ROM bytes. The code-only listing contains no identified `$E5A4` table data rows. See [the opcode dispatch report](research/field-event-opcode-table-and-dispatch.md).


## Event opcode handler-family coverage

A new [route inventory report](research/event-opcode-handler-family-routing.md) and [reproducible tool](tools/event_opcode_route_inventory.py) compare the 162 enum handler targets against the script, actor/object, and condition dispatch functions plus the 12-entry compare and 9-entry cell-condition tables. All 162 named constants are accounted for in source routing; four appear in both script and actor/object dispatch because the outer loop charges heavy work before semantic handling. This is source coverage only, not a byte-level `$E5A4` ROM-table map or authored-script reachability proof.


## Event VM budget and resume boundary

The new [shared-budget report](research/field-event-vm-shared-budget-and-handoff.md) clarifies that one zeroed `EventRun` is shared across due slot scripts and fork-nested runs within a timer-body invocation. The 4096 check follows opcode-byte fetch/index preparation but precedes table-word/handler execution; at the limit the native path hands off at `$80:CC3F` with the opcode index prepared. Nine weighted dispatch sites add fixed 63/255 units, so the value is not a hard post-handler ceiling or measured SNES cycles. Original runtime continuation timing remains unverified.


## Latest actor-capacity clarification

The field-session actor installer scans descriptor indices 62–0, then checks descriptor 63's map byte separately. A match routes through `$8E:BC99` and emits reserved actor `$FD`; the helper consumes descriptor-63 bytes at `$091D/$08DD/$085D` for actor sprite/tile coordinates. Both regular and reserved emission use the active-slot counter without an explicit 40-slot guard. This tightens the source-capacity gap but cannot establish a real overflow because per-map bank-$87 descriptor payloads are absent. See [the roster capacity report](research/party-field-actor-and-battle-roster-capacities.md).

## Actor descriptor persistence boundary

The [actor map-record/save lifetime report](research/field-actor-map-record-and-save-lifetime.md) traces descriptor loading from bank `$87`, mutation by `RevealActor` and `SetObjectLocation`, and consumption by actor scene rebuild. The 0x22C-byte capture span beginning at `$7E:077E` extends through `$09A9` and includes all four descriptor arrays `$081E..$091D`; the matching load helper restores that span. Both traced startup title-load and in-field save-menu load continuations restore the saved descriptors and then reload/rebuild the map without calling `$83:ADCA` to reread them from bank `$87`. Text-handler targets `$A63A/$B2B1` are identified, but their `$80:CA14` script-byte IDs are not. The separate actor runtime block at `$05D2..$0735` is also saved.

## Battle pointer-table cross-consumer

The party-status detail path also reads the `$85:9EEC` pointer table used by `$85:CDFA`: the status panel resolves a `$7F:0000` slot and reads its byte `+6` for the icon tile lookup, while action-record loaders copy 12 bytes from the selected slot. This source cross-reference is recorded in the [battle report](research/battle-encounters-turn-order-and-outcome.md). Table contents, exact selector domain, and complete enemy AI selection remain unresolved.

Follow-up narrowed the staging-producer gap: `$85:92D8` (`Lufia2BattlePublishPartyAction`) calls `$85:CDFA` with a staged party actor marker and writes four 16-bit fields at selected-slot offsets `0, 2, 6, 8`. This confirms a party-side producer only. The bit-7 enemy-slot producer and population of the six `$7F:F5A6` enemy action rows remain unknown.

## Bank-$96 character record parser

The new [record-loader report](research/bank96-character-record-loader-contract.md) traces `$81:FC0B` from the `$96:85C0` pointer table through fixed source reads and destination offsets, then the zero-terminated selector/payload list. Enemy creation invokes this same constructor; selector 7 writes the record word at `$4A` used as a relative battler-script offset. Character records, selector values, payloads, and full field meanings remain data-dependent.

## Event sound request bridge

The new [immediate sound report](research/event-immediate-sound-command-path.md) maps the field event operand through `Lufia2SendImmediateSound`, the map-flags bit `$02` gate, command threshold `$8F`, `$2140` write, mode-4 `$2142/$2143` writes, and the `$CD/$EF` reply/clear sequence. The handler address `$80:D2BB` remains distinct from an unknown script opcode byte; event sound IDs and exact SPC output are not established.

## Event party refresh handlers

The new [party-refresh report](research/event-party-refresh-and-clear-mode.md) maps both handler variants through actor-slot update, sprite/OAM rebuild, and record-offset setup. The clear-mode handler clears DP `$72` bit 0 first; the sprite routine later reads that bit and can set `$72` to `$80`. The data byte's semantic name, script opcode IDs, and map-specific actor contents remain unknown.

## Event center-layers handler

The new [center-layers report](research/event-center-layers-operands.md) maps the two unsigned byte operands into DP `$56/$58` cell inputs, the four-layer scroll setup, the helper's zero/scaled/default target branches, coarse-cache updates, sprite rebuild, and the named scripted-camera flag `$08`. Script byte IDs, authored operands, section tables, and rendered behavior remain unresolved.

## Event area-transition handler

The new [area-transition report](research/event-apply-area-transition.md) maps one event key through `$7E:F006`'s 16-bit list offset into a 9-byte-stride record scan, then follows record fields `+5..+8` into destination parameters, coordinates, map override, and reload flags. Low-nibble branches 0/1/7 and their child targets are source-mapped; exact data and completion of those child continuations remain open.

## Console reset follow-up

The host reset path is now followed through its caller and pinned runner callback boundary. Ctrl+R loads a snapshot captured after the first guest frame, preserves current SRAM around that load, and on successful load invokes `on_state_loaded` plus host generation-based cache/rewind invalidation. It does not call the `hardware_reset` hook and does not rewrite either INI file. If snapshot load fails, the host logs and still restores SRAM; the caller does not set `g_fail`, while the runner skips the load hook and generation increment. Partial core-state effects on a malformed snapshot remain untested. See the reset/failure subsection in [the host settings report](research/host-settings-console-reset-persistence.md). No ROM or runtime reset test was used.

## Ancient Cave RNG sequence follow-up

The `$83:9E31` generator entry consumes 1–32 main-RNG bytes from `(DP $40 & $1F)+1` before checking the floor-99 special route; DP `$40` is the D=0 field-loop NMI frame counter, so the exact prelude length depends on that counter's low five bits, not the cave floor. The floor-99 route therefore advances RNG before leaving for map `$F1`. Ordinary floor generation then follows a fixed phase order from grid clearing and item/chest setup through room linking, object placement, tile/decoration application, and finish. Internal branches and child calls still make total draws data- and state-dependent. Exact transition-time counter and child-side RNG effects remain open. See [the Ancient Cave report](research/ancient-cave-generator-and-state.md). No ROM or runtime generator fixture was available.

## Capsule feeding continuation follow-up

The source call sequence from item selection through ordinary tier handling, food description, particle application, selected meter check, and possible form advancement is now joined. Ordinary-route item removal precedes classification/tier handling; accepted food reaches `$82:CBD2` and `$82:CB10`, particle updates cap the meter at `$20`, and the form path is taken only after the caller reads exact `$20`. Successful special-form food uses a separate eligibility/table path and removes the item only after a match. Data tables and rendered/runtime timing remain open. See the feeding continuation subsection in [the Capsule report](research/capsule-monster-data-growth-and-feeding.md). No new ROM/runtime test was run.

## Capsule food-unit synthetic validation

Extended the archived capsule harness with a synthetic child dispatcher for `$82:C492` and `$82:D150`, then directly exercised `Lufia2CapsuleApplyFoodUnit`. A strict `-Wall -Wextra -Wpedantic -Werror` compile against the pinned-source build cache succeeded; all 241 checks passed. New assertions cover all seven ID-to-meter offsets, odd/even particle-counter behavior, `$1F→$20` increment, and no increase above `$20` while staged amount drains. This is a unit-level synthetic test, not the integrated menu/animation path or a ROM runtime check.

## Packed inventory consumption synthetic validation

Added `tools/item_inventory_consume_test.c` for the item-menu one-unit marker, the 96-slot reverse scan, and the packed quantity removal helper. The strict C11 warnings-as-errors build passed and the synthetic harness passed 17 checks: highest matching slot selection, duplicate stack preservation, decrement and exact depletion, no-match preservation, bulk partial/exact removal, and caller stack restoration. This does not execute item target/application or use original item data. See the reproduction command in [README.md](README.md) and limits in [the item-use report](research/item-use-and-consumption-flow.md).

## Save-file cipher and main RNG state

Correction to the earlier save-menu count: `$82:F22B` calls `$80:905F` (`Lufia2SaveTestFileHighFlags`), a raw header probe, then decodes once at `$80:914B` only when carry is clear. Four-slot preview construction invokes zero to four whole file decodes, and its final RNG state is from the highest-index decoded slot; if all four raw high nibbles are nonzero, it leaves RNG unchanged. `$80:9073` is the distinct decoded-header validation routine. The save and load routines themselves still each consume 2,044 scaled payload draws after reseeding, with save also scaling one `$70`-bound seed draw. Source references and coverage were corrected; exact slot bytes and original-ROM sequence parity remain open.

The RNG audit now records 12 direct source calls to `Lufia2RandomScale` and 10 calls through the native-call wrapper helpers, with pinned-source file/line references and caller roles. Literal `$80:8299` child-target references form an additional indirect/native layer and are not included in that count; exhaustive runtime call-graph coverage and per-branch draw counts remain open. See [the RNG report](research/random-generator-state-and-callsites.md).

A lexical scan finds 87 matching source lines with native target `$80:8299` across 34 pinned C/header files; this includes adapters, comparisons and dispatch cases, not 87 calls. The references surface RNG use in card games, poker and board-game flows alongside battle, party, field, world and save paths. They are indexed as a broad search boundary; exact dynamic sites, execution conditions and runtime draw totals are still open.

The board-game RNG paths use inclusive M16 counters with negative termination: initialization is 50 bodies / 250 draws; cell shuffle is 25 swaps / 50 draws; draw-order shuffle is 81 swaps / 162 draws plus two special rolls. The draw-order function includes the nested cell shuffle, totaling 214 draws on normal completion. Its clear loop writes 13 words from line totals through the adjacent completed-lines field. The reports correct prior shorthand counts of 49 iterations, 24 swaps, and 80 swaps; later complete-session totals and ROM trace parity remain open.

Poker opponent action and stake matching now have six RNG sites joined to their gates and A bounds: one rank-derived bound, three profile-bound call sites, and two bound-100 call sites. Branches determine which draws execute. Each executed call advances the shared main RNG once; exact probability outputs and full-session consumption remain data- and history-dependent. See the poker and RNG reports.

The card-table native RNG sites now have source-mapped bounds/gates: three initialization rolls at 21, optional mode roll at 5, jackpot/bonus bounds from `$84:F2F0/$84:F2FC`, selection chance `4 - selection`, round rolls at 6/12/4, regular outcome at 6, alternate loop at 5, symbol attempts, and a session command at 10. Table bytes, unjoined command input A, and complete-session draw totals remain unknown; see the card-table and RNG reports.

The formerly unjoined `$84:DC55` input has five direct callers. Four pass through attribute-timer helpers that produce A=30 on expiry or preserve inherited A; the `$84:DE71` frame-wait path returns A=0 or 16 according to repeat bit `$10` and delay underflow. The zero-bound case still consumes a draw. Exact inherited A on non-expiry attribute paths and native runtime behavior remain open.

Enemy/capsule turn-priority jitter now has an exact source-level RNG budget: from the wrapped 16-bit base-plus-bonus `P`, spread `$0D` yields `H=floor(P*13/256)` and range 1 if `H=0`, otherwise `H+2`; two random fractions each consume bounds `[128,128,4]`, totaling six main-RNG draws on normal completion. The result is `P-range+draw1+draw2` with 16-bit clamp branches. Boot sets D=0 and the traced queue/priority helper path does not reassign it, so normal source-path underflow clamps to zero; arbitrary indirect-entry and runtime states remain open. See the battle and RNG reports.

Capsule post-battle skill learning now has a caller and draw-budget trace: `$0A7F` negative-bit and non-downed gates, bound-8 result-zero check, then bound-3 slot selection with 86/85/85 raw-byte buckets; the selected slot must still pass form mask, unlearned-bit, and nonzero skill-record checks. It consumes one draw on the failed odds branch and two after the odds pass. `$0A7F` is context-dependent: battle setup treats `$FF` as no-Capsule and field setup uses `7` for its Capsule-enabled branch, while menu code reuses the byte for scene/selection state; the selected Capsule ID is separately `$11A3`. Exact form-specific success distribution and persistence lifetime remain data-dependent; see the Capsule and RNG reports.

On successful Capsule skill learning, returned A is used by `$85:95C6` as an index into 78 bank-$A5 message pointers at `$DF00`; the pointed-to terminated name is copied into the battle text buffer, then separate `$7E:$F1CD` result text is displayed. The source does not prove all skill IDs are below the loader's 78-entry bound because the authored skill table values are unavailable. Exact names and result wording remain open.

The five bytes at `$7E:09A1..$09A5` are now traced as a gated, newest-first history of marked per-actor action values: index 0 receives the actor's `$7FE466` action latch OR `$80`, and older entries shift toward index 4. Actor script opcodes `$19/$1F` consume the high-bit marker. This array is not a five-member party capacity; exact command semantics remain open.

The history gate is `$7E:09A6` bit 0: internal text-state handler `$80:ADEC` (`SetActorControl`) reads one byte operand at continuation `$80:ADEE`, sets bit 0 for zero, and clears it for nonzero input; the movement history writer runs only while clear. Field presentation reset and map reload clear the byte. The text dispatch table is indexed at `$80:CA14`, but its data row is absent, so the actual script opcode byte, authored-script reachability, and user-facing control label remain unknown. This is not the separate `$B5` text opcode handler at `$80:ADD1`.

Battle sprite construction is now separately mapped from host PPU capture: final battle setup calls `$81:B5C4`; the actor path scans 64 `$2D`-byte records and gates on present/visible state, calculates screen bounds, and assembles tile/palette/priority/size OAM data. The shared `$81:B705` appender packs five-byte source records into four-byte OAM entries, and the builder applies configured position overlays. Full animation producers, source tables/assets, complete OAM-to-PPU joins, and ROM visual parity remain open; see the battle sprite OAM report.

One animation producer is joined: effect actor slots share the `$7E:54B7`, 64×`$2D` layout. The actor-slot countdown starts at 64; moving spawns store `$40-countdown` at `+$25`, giving their own slot index 0–63, while stationary spawns store `$FF`. The effect processor adds that indexed slot's velocity to position with 16-bit arithmetic. `Lufia2BattlePlayEffect` clears each actor-slot active byte, then loops script slots → actor slots → upload/render changes; it ends on zero active count and has a 4096-iteration handoff limit at `$81:8A76`. The effect frame then rebuilds sprite lists and requests a sprite rebuild on the relevant path. This is one effect mechanism, not a complete animation catalog; authored command streams and timing relative to the outer battle loop remain open.


Battle effect VM dispatch is now mapped at the source boundary: 30 script slots and 64 actor slots use a shared banked cursor and a doubled-byte handler lookup through `$81:8C5C`; known command families cover control, spawn/routing, and PPU/background work, with unknown handlers handed to the child executor. Yield persists pointer and timer in the slot; repeat state uses slot offsets `+7/+8`. Exact handler table bytes and authored streams remain unavailable. See the dedicated effect VM report.


The effect graphics command is joined to NMI VRAM transfer: it reads resource/destination/length words, resolves a source pointer through `$85:EF53`, decompresses to `$7E:DF00`, and queues a 6-byte row in one of 16 slots at `$7E:1A8F`. Battle NMI drains rows in descending slot order through DMA channel 6 to `$2118`, then clears the row length. Resource table values and runtime timing remain data-dependent.

Conditional effect sound is joined to the SPC command boundary: `$81:9F8B` consumes one byte, and only sends it to `$80:953B` when the first inactive script slot is at/after `$7E:4FE7` and the special-party state is zero. `$80:953B` accepts values below `$8F`, writes `$2140` and mode 4 to `$2142/$2143`, then waits for the sound-driver handshake. The condition's game meaning and actual sound IDs remain unknown; see the effect VM and audio reports.


Correction/extension to the effect graphics join: `$85:EF53` is the effect/display local key-to-resource-ID table, not the compressed stream pointer table. `$80:8E9D` takes that resource ID, indexes the shared 680×3-byte resource-address table at `$A7:8000`, then decompresses the located stream to `$7E:DF00`. The host extractor implements the shared-table contract but supplies no original table/payload data. Repository `assets/` has no raw effect resource table or stream dump.

## Latest field-control continuation

Added a source-backed join from actor-slot traversal and joypad state through action priority, direction decode, collision/vehicle fallback, and walk start. The A/L branch covers actor scan and no-actor reward lookup; reward tag/announcement routing joins operation 4 to `$82:E746` state 4 → `$82:E80C` → `$82:F9F2` inventory-add. Result `$02` takes packed insertion; 99-stack/no-empty-slot failures set carry and gate further item-selection setup when quantity is below 2. Exact UI intent, reward rows and map data remain open. The Select branch with `$057C` nonzero writes source `$FF` and enters `$83:83EB`; boot/screen clear `$057C`, and its only nonzero source store found is second-pad Select in the diagnostic-exposed routine, so retail reachability remains unproven. No original ROM/runtime fixture was used. See `research/field-player-input-to-movement.md` and `research/battle-encounters-turn-order-and-outcome.md`.


## Reward overflow selection continuation

Followed the capacity carry path from `$82:E80C` through `$82:E8B2` and the `$82:E8CB` inline mode dispatcher. Mode 4 targets `$82:B104`, whose item-list loop handles cursor/navigation, checks a nonzero selected ID through `$81:F194` bit `$20`; the clear-bit branch additionally requires `$7E:1562` to be zero before it can return through `$86:8B32`. `$82:E80C` copies DP `$31` to `$1562` immediately before dispatch. The object-reward caller sets DP `$31=0` and DP `$30=4` before `$82:E746`; the checked `$82:E80C` setup preserves these values, so the selector dispatch reaches `$82:B104` and `$1562=0`. `$82:8069` is a grid-fill routine that leaves `$31` alone. Other callers reuse DP `$31` for save-member results, selection-kind bytes, and Capsule IDs, so it remains context-local. The `$82:B14B` action table routes list indexes 0–4 to close selection, pending-item actions, list selection, inventory sort, and list selection; it contains no direct discard entry; indexes 2/4 can reach `$82:AB9A` through list selection when both slots match and `$7E:14ED=4`. That handler calls `$82:FC1F`; on its eligible path, `$82:FAF4` leaves the selected stack quantity in A, `$82:FC97` adds the clamped quantity to the saved per-item four-bit counter, and 16-bit `STZ` clears the full packed inventory word. `$82:B183` loops through pending-item actions; `$82:B1CE` calls the packed inventory add helper with quantity 1 for a nonzero selected ID, with no removal in that handler. The selector loop contains no packed-inventory write. The object-reward caller sets DP `$30=4` and `$31=0` before `$82:E746`; `$09CF` holds the reward ID and survives the initial capacity failure. After the conditional discard path, list index 0 calls `$82:B1CE`, which retries `$82:F9F2` using that staged ID in the checked path. Success depends on an available slot and eligible item classification. `$7E:14ED` is the cursor row for item index 2, initialized to 1 by item-selection setup and changeable through shared cursor input; whether the configured bounds permit 4 and authored row visibility remain open; `$82:E80C` itself does not retry after `$82:E8B2`. No ROM image/runtime session was used. Details are in `research/field-player-input-to-movement.md`.
## Packed-counter initialization boundary

The source path for `$81:EC56` (`Lufia2InitializeDefaultRecords`) calls `InitializeRecordBuffers`, which writes zero through WMDATA `$2180` after setting the WRAM port `$2181/$2183` to address `$09F0`, bank 0. Its `$7E8` writes cover `$7E:09F0..$7E:11D7`, exclusive end `$7E:11D8`; the packed item counter at `$7F:F080` is outside this direct clear. Separately, the pinned PC runtime's `SnesInit` hard-reset path zeroes all `$20000` WRAM bytes, so a fresh PC cold start begins with the counters zero; host console reset is a snapshot restore path instead. This does not establish original-hardware power-on contents or all writes before a new-game save. Report and coverage ledger updated. Source-only evidence; no new test or ROM/runtime check.
## Capsule feed item-record bit location

The `$82:C683` packed-counter gate tests `$8000` on a 16-bit word starting at decoded item-record offset `+$0D`; the tested high bit is therefore bit 7 of adjacent direct byte `+$0E`. This ties the feed condition to the loader's first-nine-direct-byte record layout but assigns no semantic label. The packed-counter, item-record, and Capsule feed reports are cross-linked through their existing index entries. Source-only trace; no ROM/runtime check.
## Capsule-feed adjacent-byte gates

The feed routine reads the item-record start at `+$0D` in two modes: an 8-bit `$20` test on byte `+$0D` and a later 16-bit `$8000` test on the word starting there, which reaches bit 7 of adjacent byte `+$0E`. These are distinct source conditions; their semantic names remain unassigned. The item-record and Capsule-feed reports now record the two-width relationship.


## Field actor capacity boundary

The session actor installer has no visible destination bound while scanning up to 63 ordinary descriptors and a separate reserved `$FD` descriptor. The 40-byte sprite array at `$7E:05D2` ends exactly where actor IDs begin at `$7E:05FA`; destination 40 therefore aliases sprite output onto actor ID slot 0. The parallel identity write lands at `$7E:0622`, actor-state slot 0. This makes the first overflow effect concrete at the source layout level, but there is still no per-map bank-$87 payload to show that a retail map reaches destination 40. See `research/party-field-actor-and-battle-roster-capacities.md`. The exact upstream clone and all derived Lufia records remain consolidated under `projects/lufia2/`; no changes were made to the pinned upstream source.


## Field actor capacity alias harness

Added `tools/field_actor_capacity_alias_test.c`; a fresh decomp-library configure/build passed, strict C11 harness compilation passed, and all 11 synthetic checks passed. Ordinary destination 40 writes sprite data to actor-ID slot 0 and identity to actor-state slot 0; `$80:C1A7` then clears flags at `$075E`, modifies object-state slot 0 at `$064A`, and writes tile X/Y at `$070A/$0732`. The reserved `$FD` helper writes `$FD` to actor-state slot 0, then its sprite overwrites actor-ID slot 0; its state-byte operation reaches object-state slot 0. These synthetic helper checks do not prove any retail scene can reach 41 matching actor descriptors. See the actor capacity report and README reproduction commands.


## Project location and first spell-list entry

The Lufia project hub is `/workspace/Arcanorum-worker/projects/lufia2/`. Its reports, tools, patch archive, and progress files are tracked by the Arcanorum-worker repository; `upstream/Lufia2SNESRecomp` is the pinned Git submodule at `8c0c315d` (upstream tag `v1.0.2`). The separate `/workspace/Lufia2SNESRecomp` checkout is a clean same-revision duplicate, with no source divergence; project documentation already identifies it as a workspace cache. The Arcanorum branch is pushed to its configured GitHub origin.

Spell-list first-open trace is now connected: `$82:B370` validates and stores the selected member, calls `$82:B5ED` to build DP `$2A` as that member's record base plus `$96`, then calls `$82:9984` and `$82:A658` to enter list input. The mapped sort action later reaches `$82:B3AD`; member switching returns through `$82:B5ED`. This closes the source-level initial pointer setup for the normal spell-list route. A separate indirect CONFIG MUSIC-left table bug can misdispatch to `$82:B3AD`; DP `$2A` on that route is unknown. Original-ROM/runtime outcomes remain unverified. No code change or test was needed for this source trace.


## Spell sorter indirect CONFIG misdispatch

Cross-checked `$82:B3AD` call coverage against the pinned upstream assembly and feature notes. The normal list route reaches the sorter through `$82:A6EB` after `$82:B370` has called `$82:B5ED` to bind DP `$2A`. However, `patches/RECOMP_FEATURES.md` documents a separate indirect route: the supported US CONFIG menu left table for MUSIC resolves to `$82:B3AD` because the `$82:BF51` table pointer overlaps the next instruction and produces `$AD $B3`. The host feature corrects the target to `$82:BFAD`; disabling it preserves the bad dispatch. DP `$2A` at that malformed route is not established, so do not project the normal spell pointer invariant onto it. Updated spell report and coverage. Source/patch documentation only; no runtime test or ROM file was available.


## CONFIG misdispatch inherited direct-page pointer

Traced the malformed CONFIG path into `$82:B3AD`. `$82:BF13` (`Lufia2MenuRunOptionsScreen`) dispatches selected rows through `$82:BF4F`/`$82:BF5B`; `Lufia2MenuDispatchInlineTable` stages the inline table pointer/target in DP `$5D/$5F/$60`, not `$2A`. Neither recovered local routine writes `$2A` before handing off to the selected target. The bad MUSIC-left row therefore enters the sorter with inherited DP `$2A`; prior callers and child setup do not yet establish its exact value. The sorter then uses that word as its 36-slot list base, so any precise corruption extent is unknown. Address note: upstream feature notes call `$82:BF3F` the CONFIG dispatcher, distinct from `$81:BF3F`, which the binding inventory identifies as battle item-command code. Spell report updated to remove a stale unresolved-first-open note and to record this distinction. Source-only trace, no ROM/runtime validation.


## CONFIG sound setting to SPC port request

Traced the correct `$82:BFAD` CONFIG sound target alongside the misdispatch. It toggles bit 0 of `$7E:0B54`, passes the new byte to `$80:9623` (`Lufia2SoundDriverWrite0D`), writes that byte to `$2140`, publishes mode `$0D` to `$2142/$2143`, then waits through `$80:9A0A` before options refresh. Exact audible meaning, original-ROM interaction, and SPC timing remain unverified. Updated audio report and coverage. Source-only trace; no additional test was needed.


## Erase path validation service correction

Corrected the save erase report: `$80:9037` is `Lufia2ValidateSaveFiles`, not a host SRAM-write service. After `$82:EE28` zeroes `$700000..$701FFF`, the validator checks four files from slot 3 down to slot 0. It calls `$80:90E5` for each checksum; on mismatch it calls `$80:911C`, which clears the work buffer and writes `$F0` to that slot's first SRAM byte. Its direct-page invalid-file byte is updated by one rotate per slot. The exact all-zero checksum results are not inferred. Updated save-flow report and persistence coverage; no runtime validation.


## Zeroed SRAM checksum determination

Resolved the all-zero erased-slot checksum: `$80:90FC` starts its 16-bit word sum at `$6502` and adds bytes `$700000 + slot*$0800 + $0004..$07FE` as little-endian words. After clearing, all added words and stored checksum bytes `$0002..$0003` are zero, so every slot produces `$6502` versus `$0000`. The validator therefore takes its mismatch/clear branch for slots 3..0; each gets header `$F0`, and its four rotate inputs yield invalid mask `$0F`. Added `tools/save_zero_sram_checksum_test.c`; a fresh decomp static-library build succeeded and all 30 archived C harnesses passed, including 4 zero-slot cases. This validates source routines with synthetic SRAM, not original-ROM runtime or host-file persistence. Updated save-flow report, README and coverage.


## Reset behavior comparison

Added a compact action matrix to the host reset report: startup reads/creates INIs and loads/migrates SRAM; Lufia's launcher Restore Defaults button is unavailable because its game-info has no `default_settings`; Ctrl+R restores the first-frame console snapshot while preserving SRAM; in-game Erase zeroes 8 KiB SRAM then validates all four slots and writes `$F0` empty headers. The matrix is scoped to the inspected call paths and does not treat external INI deletion as an in-app reset. Documentation-only consolidation; no test or runtime interaction.


## Party-stat display cross-check

The `$82:E4D5` shop-party renderer reads seven 16-bit member-record values beginning at offset `$29` and advancing by two, covering `$29,$2B,$2D,$2F,$31,$33,$35`. This confirms all derived outputs are displayed in a shared stat row but does not identify label text or remaining stat meanings. Maximum HP, maximum MP, and Agility remain the only named outputs supported by current source consumers. See `research/party-base-and-derived-stat-calculation.md`; exact label payload and ROM/runtime confirmation remain open.


## Capsule-to-party derived-stat join

`$82:D270` points the shared stat routine at capsule work record `$7E:10DF`, clears primary modifiers `$74..$84` and secondary modifiers `$86..$92`, then `$82:D283` writes six base-plus-growth values at `$51,$55,$57,$59,$5B,$5D` and calls `$81:F4D5`. These feed shared outputs `$25,$2D,$2F,$31,$33,$35`; no write to base offset `$53` appears in this six-value loop, so Capsule `$27` remains unexplained. Updated capsule and party stat reports, coverage, and this state note; code/source table values and UI meanings remain unresolved.


## Ancient Cave RNG counter reset boundary

The Cave floor prelude reads DP `$40`; the normal NMI path increments it and alternate-display routines reset it. Battle entry calls `ClearBattleWorkArea`, which writes `STZ DP+$40`; this aliases the named NMI counter only when D=0. The battle helper does not establish that register locally, so the possible effect on Cave's 1–32 prelude draws is conditional. Updated the Ancient Cave report and coverage; no transition runtime state was inferred.


## Battle caller direct-page join

Joined both battle routes to `$81:8821`. The world-map caller enters with D=0 but runs `$86:9DD6`/`$86:D32D` through a wrapper that does not recheck D. The field-player route is `$83:C1CC` → `$83:83E0` → `$83:83EB` → `$83:845B` → `$83:8474`; those wrappers also do not establish or check D. `BattleBeginSession` clears DP+$40, but an NMI-counter reset is proven only if D=0 at the actual battle entry. No Ancient Cave field-battle reset is established. Updated the Cave report and coverage with the call paths and limits.

The `$83:C1B4` function metadata explicitly labels DP/DB as dynamic and notes that its children preserve live boundaries. This rules out assuming D=0 for the player-triggered field path; it still does not provide the concrete D value for a particular encounter. The battle-start write aliases `$7E:0040` only for D=0.


## Unannotated event handler targets

Joined all 17 `EventOpcodeHandler` constants without byte-ID comments to their pinned target addresses and dispatcher family. Fourteen are handled by explicit `EventScriptOpcode` branches; three are selected by `Lufia2EventActorOpcode` after the fallback. See [the route table](research/event-opcode-unannotated-handler-routing.md). The target addresses do not reveal the original script-byte values; the `$80:E5A4` table payload and authored script reachability remain open.


## Save party output cursor

Traced the seven pack/unpack calls to exact output ranges. Each writes/reads `$3D` bytes, with the first at `$01F4..$0230` and the seventh at `$0362..$039E` relative to `$7E:3BC8`. Operation/source segments are recorded in the [save report](research/game-save-sram-and-state-separation.md). This closes the party cursor arithmetic, not the semantic labels for all packed fields or the trailing `$0411..$0434` gap.


## Save codec bit mapping

The save report now gives the exact 4-to-3 six-bit group formula/inverse, identifies the three stat lanes and their TDC-sourced eighth input, and maps the seven equipment bits plus high-pair/status slices. Algebra checks passed for the six-bit group domain, status byte, in-range two-bit pairs and equipment masks. These checks do not prove authored value ranges or the caller's live D; semantic labels and the 36-byte payload gap remain open.


## Save codec caller D

The field-diagnostics save call at `$85:83CA` has D=0, established by the menu entry guard and per-child return checks. The ordinary menu save caller at `$82:EB61` and the normal load path have no D contract in the inspected metadata; save/restore wrappers do not assign D locally. The codec's live-D behavior is therefore caller-dependent until the normal menu path is traced farther.

The ordinary save chain is now bounded through `$82:E95D` → `$82:EAF4` → `$82:EB61`; these parents only declare M/X conditions, and the nested children leave the caller's exact D unestablished. Do not treat this as proof of D=0.

## Latest bounded battle update

The shared outcome predicate `$85:93B7` is now joined to its three recovered call contexts: loop entry, after a prepared queued action, and one action-presentation checkpoint. Carry behavior and branch-specific continuation are recorded in the battle report and coverage. This sharpens the timing of the existing result scan without assigning result names or proving every battle-end cause. It remains source-only; the uploaded ROM is not present in this workspace, and runtime parity has not been tested.


The latest battle follow-up resolves the finish flag: `$85:93B7` sets `$80` in the battle-control byte via TSB. The main frame clears mode flags `$01/$02` while finished and exits after turn-processing; result-0 has a separate finalizer path. Result labels and child presentation semantics remain unverified.

A further result-path join shows result 0 enters the optional battle transition and `$81:D9E1` reward/report routine (party/Capsule experience, gold, item reward and a battle counter); nonzero skips that finalizer route. This supports the no-enemies result branch's reward continuation without claiming every exceptional exit or localized text meaning.


The result-zero sequence also sets A to decimal 29 for `$80:93FE` (`Lufia2PlaySong`) before entering battle rewards. This confirms a request value in the source path, not its authored track name or audible behavior.


Battle reward scaling is now stated as an exact source condition: low mask `$03` of `$7E:0B51` nonzero. The byte is also reused for save/session flow; its player-facing meaning and value at every battle-result caller are not proven.


Correction: the four empty-slot values `$00..$03` all clear resume bit `$80`, but they do not all clear destination mask `$02`. Indices 0/1 route to map `$03`; indices 2/3 route to `$68`. This is source-confirmed; map names and the rationale remain open.


The corrected startup destinations map to existing host L2RD metadata rows through the renderer's `runtime ID - 1` lookup: runtime `$03` → key `$02` (48×50, 16 paint records), and runtime `$68` → key `$67` (50×50, 45 paint records). This does not establish original map names, retail correspondence, or full room contents.

A cross-system census of `$7E:0B51` now links cold startup clear, title/field save-menu writes, session routing, alternate-display SRAM flags, and battle reward scaling. On the direct title empty-slot path, selected index 0/1 routes to map `$03`, 2/3 to `$68`, and indices 1–3 pass the reward scaler gate. This relationship is source-derived; it does not establish a named mode or eliminate computed/indirect writes.


The `$0B51` cross-system census now also traces its alternate-scene consumer: ``RunAlternateScene` at `$80:BACE` and text-command case `$80:BAC9` / child call site `$80:BAD1` reach `$8E:B2EE`, whose entry conditionally updates SRAM `$70:0000` using `$0B51` mask `$02` and low bit 0. Visible labels and complete SRAM flag semantics remain unknown.

The SRAM header trace now joins alternate-display bits `$02/$03` to title selection: those bits are shifted/masked into `$7E:1559`, the first slot of a 32-entry object-kind array later consulted by field object-parameter matching. Save writing carries the header low nibble into record byte 0 and slot selection replaces only bits 0/1. Semantic names and scene-rebuild lifetime for slot 0 remain unconfirmed.

The follow-slot review now closes the source-side writer census: `$7E:09A1..$09A5` is an action-history queue populated from three per-actor `$7F:E466 + actor_slot` latch writers, with the current value ORed with `$80` when a gated step completes. The queue retains no actor slot/member ID; scene-party IDs are a separate four-member-plus-terminator array. Authored scene population and runtime action meanings still require bank-$87 records or a runtime trace. See `research/party-field-actor-and-battle-roster-capacities.md`.

Capsule form-state follow-up maps the seven `$11BB..$11C1` writer paths: selection writes `1`, reset normalizes nonzero to `1`, set-all clears the array, and successful special evolution/reversion sets/clears bit `$08`. The form refreshers use the complete state byte as a direct `$8E:E485` index; an evolved state `9` therefore reads `$8E:E48E`, adjacent to the next named table at `$8E:E48A`. The source and a synthetic harness confirm this address path, but original bytes, intentional overlap, and visible meaning remain unknown. See `research/capsule-monster-data-growth-and-feeding.md`.

The Capsule battle trace now separates queue scheduling from parameter loading: the queued actor `$10` selects a turn record through `$85:CDAA`/DP `$B5`, then the Capsule action route loads through `$85:CDD0`/DP `$B8` before reading the 16-bit field at `$7F:F456`. Turn marker and priority do not establish that value. The selected pointer words, record contents, and authored parameter range remain unknown. See `research/capsule-turn-queue-and-action-routing.md`.

- The battle item-command builder `$81:BF3F` now has two additional raw item-record consumers documented: it forwards bytes at offsets `+$10` (before the 12-byte name) and `+$0F` (after quantity/unit output) to `$2118`; `+$0D` contributes a high-bit gate. These are confirmed PPU stream positions only; field meanings and the rendered tilemap remain unresolved. See [item record layout](research/item-record-layout-and-loader.md).
- A follow-up to the item-record consumer census maps battle action reads at `+$18`/`+$16` (the primary word and its zero-value fallback passed to the message builder) and `+$30` (an effect-path byte). Exact message contents and effect mapping remain unavailable. These battle callers do not prove that the menu application's separate `+$16` use has the same semantic meaning. Details: [item record layout](research/item-record-layout-and-loader.md).
- Added the normal battle attack's `+$1A` item-record consumer: `$81:A8A8` reads its word for an attack message, uses an actor-dependent bank-$85 fallback when zero, and repeats the read for a target-record item. Message data and pointer values remain unavailable. See [item record layout](research/item-record-layout-and-loader.md).
- Added `tools/item_record_loader_test.c`, exercising the actual `$81:F1C5` loader on synthetic banked data with SNES low-WRAM mirrors. The harness passes 84 checks for name copy/termination, nine direct bytes, mask-bit slot routing, sparse/full records, little-endian words, and repeated-load behavior: slots 0–15 are cleared but inactive slots 16–31 retain bytes beyond the `$0B77..$0BAC` clear range. This tests the source decoder with fixtures only, not retail record contents or ROM parity. The complete strict-warning C runner now passes all 36 harnesses.
- The loader's retained upper-slot behavior now has a focused follow-up: with all 32 words loaded and all masks then cleared, slots 0–15 read as zero after the next load, while slots 16–31 retain their earlier values because the loader clear stops at `$0BAC` and those slots begin at `$0BAD`. Whether any consumer can read an inactive stale slot remains an open consumer/mask-gate join.
- Joined the loader's highest fixed-offset consumer at `+$34`: the item description path reads it as a secondary-description ID and uses a nonzero ID to select a six-byte record through bank-$84 table `$84:8F10`. It falls within the cleared range. The checked decomp C reference census found no named fixed consumer beyond `+$34`, and none of optional slots 16–31; native-listing-only or unimplemented paths are not excluded.
- The item-record `+$10` byte now has a named source consumer: `$80:8B73` `MenuItemName` reads `$0B87` as `ITEM_ICON` and stores it in the low byte of an item-name tile. `$81:BF3F` emits the same byte before each battle item name. The icon/tile role is source-confirmed; authored icon values and graphics remain unavailable.
- Continued battle encounter reconstruction: field map selection resolves a map-indexed table base at `$97:B9AC`, then indexes encounter slot; Ancient Cave map `$F0` instead indexes `$7F:F966` directly. The generated encounter input indexes four words at `$97:BE93`, and the ordinary battle loader writes six group keys plus a packed group-flag byte into a 10-byte field record (zeroing its last three bytes). The special `$FF` source route resolves `$97:C53D` rows and reads six group keys, six coordinate pairs, a skipped byte, experience/gold words, and three control bytes. Table contents and authored meanings remain unavailable. See the [battle report](research/battle-encounters-turn-order-and-outcome.md).
- Added `tools/field_encounter_selection_test.c` for `$81:8351`. Its 22 checks exercise the normal-map pointer-base-plus-slot lookup, the Ancient Cave direct table path, the slot-times-10 hardware multiplier result, selected index/DB and child call, state restoration, and rejection of slot `$20`. The full strict-warning C runner now passes all 37 harnesses; fixtures are synthetic and do not supply authored table values.


The `$FF` special battle encounter loader now has `tools/battle_special_encounter_test.c`: 19 synthetic checks cover the table-pointer/row reads, interleaved X/Y bytes, `$FF` group skips, enemy counts, EXP/gold, trailing control bytes, background, child calls, and caller stack/DB restoration. The strict-warning aggregate runner passes 38 C harnesses. This validates the source routine against controlled inputs only; bank-$97 authored row data, actual dimension child behavior, and ROM/runtime parity remain open. Project files and the pinned clone remain under `projects/lufia2/` in this workspace repository.


Followed the `$FF` row's three control bytes beyond loading. Setup call order confirms row `$18` reaches `BattleApplyScenario` as values 1/2/3 (two party layouts and an encounter flag); `$19` feeds battle mode/finished bits; `$17` gates special-party palette/grid and conditional-sound behavior. Documented context-dependent WRAM aliases and preserved the distinction between source consumers and unavailable authored row values. No runtime or ROM data was used.


The special encounter harness now invokes the real `$81:FBC6` and `$81:FB8E` source routines with synthetic tables instead of returning hard-coded packed dimensions. This verifies the table-index chain and stored width/height slots while keeping every input synthetic; actual table payloads remain unavailable. All 38 harnesses still pass.


Extended the same synthetic special-row harness through `BattleApplyScenario`: row selector 2 applies the mapped fixed party layout, and selector 3 writes the encounter flag. The special row's other synthetic selector values remain fixture choices. All 38 harnesses pass.


Added `tools/field_battle_return_test.c` for `$83:83EB`. Twenty-eight assertions exercise result-0 returns for ordinary sources and `$FF`, including that `$FF` skips the actor-contact rescan but still starts event-list entry 6 with X=0/Y=$0C. Result-1 tests cover the `$F0` Cave defeat route and the ordinary `$83:ACEF` handoff. The bus simulates fade completion by clearing the flag on read; it does not test NMI cadence or visual behavior. The aggregate runner now passes 39 C harnesses.


The field battle-return harness now calls the actual `Lufia2FieldStartEvent` routine from its synthetic `$80:E722` child. With the no-event-block bank sentinel `$FF`, the nested routine returns at `$80:E72A` and leaves all event-slot timers untouched. This adds a checked no-op return case; map-specific event list contents and reachable event starts remain open. The field transition harness now passes 28 checks; the aggregate still passes 39.


`tools/field_event_start_list_test.c` now runs `Lufia2FieldStartEvent` on a synthetic event block. It verifies battle-return selector Y=`$0C` resolves list key 6, follows the relative pointer to a staged script, initializes one slot and copies the probe context; a missing key ending in `$FF` leaves the slot unused. Ten checks pass after adding first-free and all-armed allocator cases; the aggregate runner passes 40 C harnesses. No authored event block data was available or inferred.


The field event-start harness now tests allocator boundaries as well as pointer lookup: nonzero timer `$7F` is treated as free by the sign-bit gate, and an all-eight-armed fixture wraps to slot 0 and writes a new event there. Ten checks pass. Source behavior is confirmed; whether all slots can be armed in ordinary play and the consequences of replacing slot 0 remain open. Aggregate: 40 C harnesses pass.


Added `tools/event_active_slot_start_end_test.c`, which runs the real event script dispatcher on synthetic opcode `$63` with all eight timer slots armed. It confirms the nested start runs before current-slot end: the new event is staged in slot 0, then the current slot is disarmed; when current slot is 0, the new pointer remains but its armed timer is cleared. Ten assertions pass. This is a source behavior under controlled state; actual script bytes and all-eight reachability remain unknown. Aggregate C harnesses: 41 pass.

## Current continuation: event timer full-tick dispatch

Added [`event_timer_tick_dispatch_test.c`](tools/event_timer_tick_dispatch_test.c) under the Lufia II project archive. It invokes the actual `Lufia2FieldEventTimerTick` source path with two synthetic `$81` timers and two synthetic `$00` end scripts. Its recording bus confirms sequential same-tick behavior and timer writes: slot 0 decrement/end, then slot 1 decrement/end. Ten assertions pass. The run is source/harness evidence only; no commercial ROM or runtime capture was used, and authored slot occupancy/frame cadence remain unknown. The aggregate runner currently includes 41 C harnesses plus the resource codec smoke executable.

## Workspace verification (2026-12-30)

- Aggregate synthetic C runner: 42 `*_test.c` harnesses plus `resource_codec_smoke.c` all pass.
- Python tool suite: 31 tests pass.
- Fresh full PC-project configure in `/tmp/lufia2-pc-build` completed native static analysis and emitted/reused all nine banks (34 roots, 1,543 exact AOT variants, 9 LLE variants), then stopped because the host is missing OpenGL development headers/libraries. `CMakeLists.txt` forces `SNESRECOMP_PLATFORM_ENABLE_OPENGL=ON`; SDL console mode does not remove that renderer dependency. The fresh configure was blocked, but the already configured `build/audit-linux-runtime-gl` tree was incrementally rebuilt successfully: `Lufia2Recomp` is an x86-64 ELF and `ldd` reported no missing libraries. This is an incremental build of an existing configured tree, not a clean configure in the current container.


The full-project analyzer input at `/tmp/lufia2-pc-build/generated/program/usa.bin` was assembled by the pinned `scripts/program_listing.py` from `recomp/program/usa.asm`. That script explicitly leaves graphics, text, maps, and sound zero-filled, so this is a code-analysis image, not the commercial ROM or a playable game image. The analyzer completed 34 roots / 1,552 exact variants / 100,980 edges; code generation emitted nine banks (1,543 exact AOT variants and nine LLE variants). No fresh ROM hash or gameplay run was performed.

Added [`party_menu_membership_capacity_test.c`](tools/party_menu_membership_capacity_test.c): 27 synthetic checks pass for four member insertions, duplicate/full rejection, middle removal and pointer rebuild, and a final-member removal guard. This directly validates the source-level menu-party capacity; the 40 field actor slots remain a different shared NPC/actor capacity.

Added [`capsule_stat_growth_test.c`](tools/capsule_stat_growth_test.c): 9,504 assertions pass across 2,376 synthetic combinations. Source arithmetic is now explicit: rate index `stat*8 + floor(counter/16)`, compare that group with the selected form, apply 0/1/2 right shifts, accumulate in 16 bits, then shift the sum right four. Expanded [`capsule_experience_threshold_test.c`](tools/capsule_experience_threshold_test.c) to 258 passing synthetic checks: 16 levels under two fixture factors, 20 experience-range cases, and four level-up branch cases. It covers the 24-bit threshold accumulator, Mode 7 multiplier recurrence, wrap-before-cap behavior, direct cap at level 98+, the context-dependent `$113E/$1141` fields, level-up comparison/carry paths, and saved-state writes. Original factor/stat table values and retail thresholds remain unknown. Aggregate count is 44 C harnesses plus the resource-codec smoke executable.

Previous workspace recheck: `tools/run_synthetic_c_harnesses.py` passed all 44 C harnesses plus the resource-codec smoke executable (45 total), and `cmake --build build/audit-linux-runtime-gl --parallel 3` completed. This remains an incremental build and synthetic source validation; the clean-configure prerequisites and original-ROM runtime checks are still open.

## Bank-$96 character record selector parser

Added `tools/bank96_character_record_selector_test.c`, which calls the actual `$81:FC0B` constructor against synthetic bank-$96 records. It verifies selector 5 consumes but does not copy its `$BEEF` payload, selectors 6/7/8 write destination words `$48/$4A/$4C`, high selectors 133/134/255 exercise the 8-bit shift and carry into 16-bit addition, and the character ID/name plus return/DBR/stack state. The aggregate runner passes 46 C harnesses plus resource smoke (47 executables). The fixture models `$96:09F2` as the low-WRAM mirror `$7E:09F2`, resolving the apparent caller/DBR mismatch from the USA listing plus the pinned SNES memory map. No authored record bytes or ROM runtime were used.

## Spell menu stable partition

Added `tools/spell_menu_stable_partition_test.c` around the actual spell-member preparation, member-pointer resolver and `Lufia2MenuSortSpells` routine. A synthetic member slot confirms DP `$2A` resolves to the selected record base plus `$96`, and the member MP byte is published. A synthetic 36-slot list with four spell IDs, a hole and remaining `$FF` entries is then stably partitioned by fixture record flags. All 44 assertions pass, including every output slot, child calls, return PCs and CPU context. Aggregate runner passes 47 C harnesses plus resource smoke (48 executables). Fixture flags are invented test inputs, not retail spell data or a claim about group labels.

## Enemy battler-script route

Added `tools/battle_enemy_script_route_test.c` around `$81:B1C9` and `$81:B1A3`. It invokes actual battler-pointer lookup `$81:C5CF`, character pointer helper `$81:FCE2`, and relative-script adapter `$81:FAC9`. Synthetic battler offset `$4567` plus character key `$37` resolves to VM pointer `$96:EB27`; zero battler offset selects `$85:EF20`. Configured offset `$0102` plus base `$A000` selects `$96:A102`; configured zero selects `$85:EF20`. All four cases pass with expected return and CPU state. This is a controlled source-call-chain check, not an authored enemy AI/record/script result. Aggregate suite has 48 C harnesses plus resource smoke.

Added `tools/battle_script_vm_action_request_test.c`, which calls the actual `$85:B452` interpreter with synthetic `$21`, `$22`, `$28`, `$29`, `$2A`, `$2B`, `$2C`, `$2D`, `$2E`, `$37`, `$3E`, `$41`, `$53`, and `$54` streams. It checks action-code/argument values, operand widths, movement-record writes, `$22` arithmetic over two fixture stats, both `$37` branches, both `$2D` capacity outcomes, both `$2C` spell-usability branches using synthetic spell/stat data. All seventeen cases return through the end opcode with stack, DBR, widths, and cursor verified. For `$2D`, the unavailable branch preserves the prior action code and argument while setting condition 2. Authored spell-table and actor values remain unknown. This is source-level behavior with synthetic bytes; authored streams and retail handler-table values remain unknown. The aggregate runner passes 49 C harnesses plus resource smoke. The VM entry/cursor precondition is recorded in the [action-request report](research/battle-script-action-requests.md).

## Enemy script table data boundary

`$96:85C0` resolves to image offset `$0B05C0`, packed game-data run 1220 (`tables`, `[0x0A8000,0x0B8000)`). The code-only USA listing's zero bytes at that address are placeholders, not evidence that the bank-$96 character/script pointer table is empty. Exported `gamedata/tables.dat` and the exact ROM are absent, so entries and script content remain open. The reusable `gamedata_run_inventory.py --address 96:85c0` lookup and the battle report record this boundary.

## Bank-$96 character pointer arithmetic

`$81:FCE2` masks the byte ID in 16-bit A, doubles it to a 0..`$01FE` table byte offset, reads a 16-bit bank-$96 relative word, and adds `$85C0` with 16-bit arithmetic. It has no local table/ID/pointer bound check and restores Y/DBR; the actual relative words remain unavailable. New `bank96_character_pointer_test.c` checks the actual helper for all 256 synthetic IDs and register/stack state (1,792 assertions); it does not validate authored data.
