# Lufia II reconstruction archive

This folder is the durable project hub for the Lufia II SNES work: source provenance, the exact cloned technical basis, completed bounded investigations, validation limits, and open coverage. It is separate from the CMS.

All durable Lufia work belongs here: the pinned upstream clone is `upstream/Lufia2SNESRecomp`, and derived reports, tools, test sources, patches, and progress notes sit beside it. The separate workspace checkout is only a same-revision cache. See [the handover](HANDOVER.md) for the consolidation check and [the source basis](SOURCE_BASIS.md) for exact revisions and build evidence.

## Start here

- [Project handover](HANDOVER.md): one-page orientation to the archive, exact cloned basis, existing findings, and limits.
- [Project state](PROJECT_STATE.md): current evidence, progress, and blockers.
- [Work log](WORK_LOG.md): completed investigations and artifacts in this archive.
- [Source basis and reproducibility](SOURCE_BASIS.md): upstream repositories, exact commits, clone steps, build evidence, and ROM availability.
- [Coverage and evidence](COVERAGE.md): system-by-system status; facts, inferences, and unknowns stay separate.
- [Source inventory](SOURCE_INVENTORY.md): upstream documentation and implementation areas indexed for continuation.

## Investigation reports

- [Graphics PPU capture and offload](research/graphics-ppu-capture-and-offload.md)
- [Field scene-graphics resource routing](research/field-scene-graphics-resource-routing.md), [indexer harness](tools/field_scene_graphics_index_test.c), [selector harness](tools/field_scene_graphics_selectors_test.c), and [object-list harness](tools/field_scene_graphics_object_list_test.c)
- [Battle sprite OAM construction](research/battle-sprite-oam-construction.md)
- [Battle enemy graphics-group capacity harness](tools/battle_enemy_graphics_group_capacity_test.c)
- [Battle effect VM dispatch and yield](research/battle-effect-vm-dispatch-and-yield.md), including root stream startup, script allocation/lifetime and boundary tests
- [Battle VRAM queue slot harness](tools/battle_vram_queue_slot_test.c)
- [Battle-effect opcode table from the USA listing](research/battle-effect-opcode-table-listing-and-handler-join.md) and [inventory tool](tools/battle_effect_opcode_table_inventory.py)
- [Battle action-type table](research/battle-action-type-dispatch-table.md), [inventory tool](tools/battle_action_dispatch_table.py), [table tests](tools/test_battle_action_dispatch_table.py), and [special-action guard harness](tools/battle_special_action_guard_test.c)
- [Actor and object script lifecycles](research/actor-and-object-script-lifecycles.md)
- [Field condition indirect table](research/field-condition-indirect-table.md) and [listing inventory](tools/field_condition_dispatch_table.py)
- [Audio SPC command and data paths](research/audio-spc-command-and-data-paths.md)
- [World-map sound-wrapper callsite inventory](tools/world_sound_wrapper_callsites.py) (synthetic scanner test: [test_world_sound_wrapper_callsites.py](tools/test_world_sound_wrapper_callsites.py))
- [Field event immediate sound command path](research/event-immediate-sound-command-path.md)
- [Field event numeric actor opcode `$85` state-write harness](tools/event_opcode_85_state_write_test.c)
- [Field event value/position slot-chain harness](tools/event_value_position_slot_chain_test.c)
- [Map `copy_block` operand-sequence harness](tools/event_copy_block_operand_sequence_test.c)
- [Field object-tile zero-extent boundary harness](tools/field_copy_object_zero_extent_test.c)
- [Field event area-transition handler](research/event-apply-area-transition.md)
- [Field event conditional object-region handler](research/event-conditional-object-region-handler.md)
- [Field event leader occupancy toggles](research/event-leader-map-occupancy-toggle.md)
- [Leader occupancy actual-handler synthetic harness](tools/event_leader_occupancy_test.c)
- [Field event object-region and object-area opcode family](research/event-object-region-area-opcode-family.md)
- [Object-area byte arithmetic harness](tools/field_event_area_arithmetic_test.c)
- [Field tile-copier direct callsite inventory](tools/field_tile_copier_callsites.py) and [crosswalk evidence](research/map-logic-command-handler-crosswalk.md)
- [Arek appearance and hidden-trigger evidence check](research/arek-appearance-and-hidden-trigger-evidence.md)
- [Arek/Daos raw ASCII asset scanner](tools/scan_arek_binary_assets.py)
- [Arek/Daos asset scanner regression tests](tools/test_scan_arek_binary_assets.py)
- [ROM map/event crosswalk extractor](tools/rom_map_event_index.py): map extraction fails closed on a reference mismatch; `--verify-reference` checks only normalized size/SHA-256, while `--allow-unmatched-reference` is an explicit diagnostics-only override. Synthetic identity, CLI-gate, and LoROM tests are in [test_rom_map_event_index.py](tools/test_rom_map_event_index.py).
- [ROM event-list extractor](tools/rom_event_list_index.py): follows a verified map's event-base table entry and X-selected list pointer; optional `--y` applies the Y/2 key, while omitting it inventories the whole list through `$FF`. It resolves relative targets and LoROM bank rollover, and fails closed on a ROM hash mismatch. Source contract and limits are in [the event-list extraction report](research/rom-event-list-extractor.md); synthetic pointer/CLI checks are in [test_rom_event_list_index.py](tools/test_rom_event_list_index.py).
- [Battle action result row harness](tools/battle_action_result_row_test.c): actual `$85:D94F` serialization and `$85:CF68/$85:CFAB` adjustment consumption, including all 256 marker-byte values.
- [Text quest-flag branch sweep](tools/text_flag_branch_exhaustive_test.c): all 256 flag indices with set/clear state through the actual `$15` text goto-if-flag handler.
- [ROM map/event extractor method and limits](research/rom-map-event-index-extractor.md)
- [Poker hand evaluation](research/poker-hand-evaluation-source-map.md)
- [Card-table rounds and payouts](research/card-table-round-and-payout-source-map.md)
- [Board-game session and payouts](research/board-game-session-and-payout-source-map.md)
- [Host settings, console reset, and persistence](research/host-settings-console-reset-persistence.md)
- [Shared WRAM input gate and developer menu paths](research/shared-wram-057c-control-gate.md)
- [Game saves, SRAM, and host savestates](research/game-save-sram-and-state-separation.md)
- [Save, load, and erase menu flow](research/save-load-erase-menu-flow.md)
- [Capsule monster battle link and turn](research/capsule-monster-battle-link-and-turn.md)
- [Capsule combat turn queue and action routing](research/capsule-turn-queue-and-action-routing.md)
- [Capsule monster data, growth, and feeding](research/capsule-monster-data-growth-and-feeding.md)
- [Capsule ability flags and battle-script bridge](research/capsule-ability-battle-script-bridge.md)
- [Ancient Cave generation and state](research/ancient-cave-generator-and-state.md)
- [Ancient Cave random helper synthetic test](tools/ancient_cave_random_test.c)
- [Ancient Cave room-cell link traversal harness](tools/ancient_cave_room_cell_link_test.c)
- [Ancient Cave room-component merge harness](tools/ancient_cave_room_component_merge_test.c)
- [Random generator state and call sites](research/random-generator-state-and-callsites.md)
- [Exhaustive scaled-random-byte synthetic test](tools/random_scale_exhaustive_test.c)
- [World-map resources and room asset inventory](research/world-map-resource-and-room-data-inventory.md)
- [L2RD v6 per-map metadata inventory](research/l2rooms-v6-map-records.csv)
- [World-map movement and vehicle state](research/world-map-vehicle-movement.md)
- [World-map region transition](research/world-map-region-transition.md)
- [World-map region-search harness](tools/world_map_region_search_test.c)
- [World-map region-application harness](tools/world_map_region_apply_test.c)
- [World-map destination cell-center harness](tools/world_map_cell_center_test.c)
- [World-map resource-pointer harness](tools/world_map_resource_pointer_test.c)
- [World-map move-gate source harness](tools/world_map_move_gate_test.c)
- [World-map vehicle activation harness](tools/world_map_vehicle_activation_test.c)
- [World-map tile-class lookup harness](tools/world_map_tile_class_lookup_test.c)
- [World-map motion arrival checks](research/world-map-arrival-and-motion.md)
- [World-map arrival harness](tools/world_map_arrival_test.c)
- [World-map motion record loader](research/world-map-motion-records.md)
- [World-map motion record harness](tools/world_map_motion_records_test.c)
- [World-map motion-state helpers](research/world-map-motion-state.md)
- [World-map motion-state harness](tools/world_map_motion_state_test.c)
- [World-map encounter selection and battle handoff](research/world-map-encounter-selection.md)
- [Startup, main loop, and interrupts](research/system-startup-main-loop-and-interrupts.md)
- [Field movement and collision](research/field-movement-and-collision.md)
- [Directional field collision synthetic harness](tools/field_direction_collision_test.c)
- [Field lower-height probe synthetic harness](tools/field_height_probe_test.c)
- [Push destination gate synthetic harness](tools/field_push_destination_gate_test.c)
- [Event push operand/cursor synthetic harness](tools/event_push_object_operand_test.c)
- [Scene text dictionary expansion synthetic harness](tools/text_scene_dictionary_expand_test.c)
- [Field player input to movement](research/field-player-input-to-movement.md), [actor probe harness](tools/field_actor_probe_test.c), [actor-interaction reject/success harnesses](tools/field_actor_interaction_reject_test.c), [composed interaction test](tools/field_actor_interaction_success_test.c), [typing-sound selector harness](tools/field_interaction_typing_sound_test.c), and [field-to-text-engine bridge harness](tools/field_tick_text_engine_bridge_test.c)
- [NMI pad-repeat source harness](tools/nmi_pad_repeat_test.c)
- [Battle encounters, turn order, and outcome](research/battle-encounters-turn-order-and-outcome.md)
- [Enemy battler-script route synthetic harness](tools/battle_enemy_script_route_test.c)
- [Capsule battle action pipeline harness](tools/battle_capsule_action_pipeline_test.c)
- [Battle result Capsule reward-loop integration harness](tools/battle_capsule_reward_loop_test.c)
- [Field encounter selection synthetic harness](tools/field_encounter_selection_test.c)
- [Field battle return synthetic harness](tools/field_battle_return_test.c)
- [Field event start-list synthetic harness](tools/field_event_start_list_test.c)
- [Event active-slot start/end synthetic harness](tools/event_active_slot_start_end_test.c)
- [Special encounter row synthetic harness](tools/battle_special_encounter_test.c)
- [Battle turn-queue normal-capacity synthetic harness](tools/battle_turn_queue_capacity_test.c)
- [Battle enemy-turn collector synthetic harness](tools/battle_enemy_turn_collection_test.c)
- [Battle turn-queue invalidation/removal synthetic harness](tools/battle_turn_queue_removal_test.c)
- [Battle HP-change integer path](research/battle-hp-change-integer-path.md)
- [Battle MP, attribute, and resource application](research/battle-mp-attribute-resource-application.md)
- [Battle target action: HP, MP, attributes, and status](research/battle-target-action-hp-mp-and-status.md)
- [Battle status tick, expiry, and recovery cycle](research/battle-status-tick-expiry-and-recovery-cycle.md)
- [Battle script action requests](research/battle-script-action-requests.md)
- [Battle script VM to action-request synthetic harness](tools/battle_script_vm_action_request_test.c)
- [Battle popup queue-to-record synthetic harness](tools/battle_popup_queue_record_test.c)
- [Scene-record keyed lookup synthetic harness](tools/scene_record_find_test.c)
- [Scene event-control integration harness](tools/scene_event_control_integration_test.c)
- [Ancient Cave map-header harness](tools/ancient_cave_header_test.c)
- [Ancient Cave object-placement probe harness](tools/ancient_cave_object_probe_test.c)
- [Ancient Cave object insertion harness](tools/ancient_cave_object_add_test.c)
- [Ancient Cave nearby-chest probe harness](tools/ancient_cave_near_chest_test.c)
- [Ancient Cave chest placement harness](tools/ancient_cave_chest_placement_test.c)
- [Ancient Cave room placement harness](tools/ancient_cave_room_placement_test.c)
- [Ancient Cave upper tile harness](tools/ancient_cave_upper_tile_test.c)
- [Ancient Cave block draw harness](tools/ancient_cave_draw_block_test.c)
- [Menu item target-check harness](tools/item_menu_target_check_test.c)
- [Save-menu selection path harness](tools/save_menu_selection_path_test.c)
- [Save-file writer path harness](tools/save_file_write_path_test.c)
- [Save-game outer pipeline harness](tools/save_game_file_pipeline_test.c)
- [Save-state pack pipeline harness](tools/save_state_pack_pipeline_test.c)
- [Capsule save-record roundtrip harness](tools/save_capsule_record_roundtrip_test.c)
- [Party save-record pack harness](tools/save_party_record_pack_test.c)
- [Save-file reader path harness](tools/save_file_read_path_test.c)
- [Field event-flag capture through SRAM encryption/decryption](tools/field_flag_sram_roundtrip_test.c)
- [Save-file clear path harness](tools/save_file_clear_path_test.c)
- [Save-file validation order harness](tools/save_file_validation_order_test.c)
- [Save-file checksum validation harness](tools/save_file_checksum_validation_test.c)
- [Save-file high-flags harness](tools/save_file_high_flags_test.c)
- [Host SRAM backup-rename failure harness](tools/host_sram_write_failure_test.c) and [runner](tools/run_host_sram_write_failure_test.py)
- [Boot reset system harness](tools/boot_reset_system_test.c)
- [Boot SRAM mirror harness](tools/boot_sram_mirror_test.c)
- [Boot NMI wait-step harness](tools/boot_nmi_wait_step_test.c)
- [Boot sequence route harness](tools/boot_sequence_route_test.c)
- [Launcher INI writer harness](tools/lufia_ini_writer_harness.c) and [runner](tools/run_lufia_ini_writer_harness.py)
- [Generic host config round-trip runner](tools/run_generic_config_roundtrip.py)
- [Text prompt timer harness](tools/text_prompt_tick_test.c)
- [Text WAIT_FOR_BUTTON opcode harness](tools/text_wait_button_opcode_test.c)
- [PPU raster-history harness](tools/ppu_raster_history_harness.c) and [runner](tools/run_ppu_raster_history_harness.py)
- [Music song-ID gate harness](tools/music_song_id_gate_test.c)
- [Battle actor markers and record pointers](research/battle-battler-identities-and-record-pointers.md)
- [Battle enemy rewards, experience, gold, and drops](research/battle-enemy-rewards-exp-gold-and-drops.md)
- [Player gold counter and staged arithmetic](research/gold-counter-and-staged-arithmetic.md) and [16-case source harness](tools/gold_arithmetic_test.c)
- [Party, field actor, and battle roster capacities](research/party-field-actor-and-battle-roster-capacities.md)
- [Field actor capacity alias synthetic harness](tools/field_actor_capacity_alias_test.c)
- [Field actor map-record and save lifetime](research/field-actor-map-record-and-save-lifetime.md)
- [Field save-state transfer and all 256 event-flag round trips](tools/field_save_state_transfer_test.c)
- [Menu party membership and record refresh](research/menu-party-membership-and-record-refresh.md)
- [Party level thresholds and stat growth](research/party-level-thresholds-and-stat-growth.md)
- [Party base and derived stat calculations](research/party-base-and-derived-stat-calculation.md)
- [Bank-$96 character record loader contract](research/bank96-character-record-loader-contract.md)
- [Bank-$96 character pointer synthetic harness](tools/bank96_character_pointer_test.c)
- [Bank-$96 character record selector/parser synthetic harness](tools/bank96_character_record_selector_test.c)
- [Party equipment modifier rebuild](research/party-equipment-modifier-rebuild.md)
- [Party equipment modifier synthetic test](tools/party_equipment_modifier_test.c)
- [Equipment and inventory transfer paths](research/equipment-inventory-transfer-paths.md)
- [Equipment unequip synthetic harness](tools/inventory_equipment_unequip_test.c)
- [Equipment equip synthetic harness](tools/inventory_equipment_equip_test.c)
- [Clear equipment synthetic harness](tools/party_clear_equipment_test.c)
- [Item record layout and loader](research/item-record-layout-and-loader.md)
- [Item record loader synthetic harness](tools/item_record_loader_test.c)
- [Item record flag consumers](research/item-record-flag-consumers.md)
- [Item use and consumption flow](research/item-use-and-consumption-flow.md)
- [Packed item counter and shop stock flow](research/item-packed-count-shop-flow.md)
- [Inventory discard synthetic harness](tools/item_inventory_discard_test.c)
- [Shop sale lock synthetic harness](tools/item_shop_sell_lock_test.c)
- [Shop insufficient-gold synthetic harness](tools/shop_insufficient_gold_test.c)
- [Shop gold payment synthetic harness](tools/shop_gold_payment_test.c)
- [Shop successful purchase flow synthetic harness](tools/shop_purchase_flow_test.c)
- [Shop mode-3 purchase stock-preparation harness](tools/shop_purchase_preparation_stock_test.c)
- [Shop exchange purchase synthetic harness](tools/shop_exchange_purchase_test.c)
- [Shop allowed sale flow synthetic harness](tools/shop_sale_flow_test.c)
- [Shop price adjustment synthetic harness](tools/shop_price_adjust_test.c)
- [Shop exchange balance synthetic harness](tools/shop_exchange_balance_test.c)
- [Shop sale price preparation harness](tools/shop_sale_price_prepare_test.c)
- [Battle script VM and item script routing](research/battle-script-vm-and-item-script-routing.md)
- [Spell learning, field use, and data contract](research/spell-learning-field-use-and-data-contract.md)
- [Spell menu stable-partition synthetic harness](tools/spell_menu_stable_partition_test.c)
- [Battle script opcode and handler ledger](research/battle-script-opcode-ledger.md)
- [Battle opcode table and handler join](research/battle-opcode-table-listing-and-handler-join.md)
- [Battle script internal handoff boundaries](research/battle-script-internal-handoff-boundaries.md)
- [Battle script cursor and value encoding](research/battle-script-cursor-and-value-encoding.md)
- [Battle script control and math operands](research/battle-script-control-and-math-operands.md)
- [Battle script variable and group operands](research/battle-script-variable-group-operands.md)
- [Battle script action, call, wait, and repeat operands](research/battle-script-action-call-wait-operands.md)
- [Battle script living-mask opcode](research/battle-script-living-mask.md)
- [Battle script VM action and return harness](tools/battle_script_vm_action_request_test.c)
- [Battle message wait tick harness](tools/battle_message_wait_tick_test.c)
- [Battle status-message opcode and loader](research/battle-status-message-opcode-loader.md)
- [Battle display-message opcode and renderer](research/battle-display-message-opcode-and-renderer.md)
- [Battle message buffer producers](research/battle-message-buffer-producers.md)
- [Battle action-message resource expansion](research/battle-action-message-resource-expansion.md)
- [Battle action-message parser and formatter synthetic test](tools/battle_action_message_parser_test.c)
- [Battle status-message loader synthetic test](tools/battle_status_message_loader_test.c)
- [Indexed battle message loader synthetic test](tools/battle_indexed_message_test.c)
- [Battle script selection and record operands](research/battle-script-selection-record-operands.md)
- [Battle script movement and scaling opcodes](research/battle-script-movement-and-scaling-opcodes.md)
- [Battle script mask, result, and reset opcodes](research/battle-script-mask-result-reset-opcodes.md)
- [Complete battle script operand-width matrix](research/battle-script-complete-operand-width-matrix.md)
- [Battle opcode table inventory tool](tools/battle_opcode_table_inventory.py)
- [Battle opcode table inventory tests](tools/test_battle_opcode_table_inventory.py)
- [Field event VM execution and pointer contracts](research/field-event-vm-execution-and-pointer-contract.md)
- [Field event party refresh and clear mode](research/event-party-refresh-and-clear-mode.md)
- [Field event center-layers operands](research/event-center-layers-operands.md)
- [Field event VM shared budget and handoff](research/field-event-vm-shared-budget-and-handoff.md)
- [Event opcode byte-label inventory](research/event-opcode-byte-label-inventory.md)
- [Event opcode handler-family routing](research/event-opcode-handler-family-routing.md)
- [Unannotated event handler targets and routes](research/event-opcode-unannotated-handler-routing.md)
- [Event opcode candidate IDs from packed table-span metadata](tools/event_opcode_data_span.py)
- [Event opcode candidate-span regression tests](tools/test_event_opcode_data_span.py)
- [Event opcode route inventory tool](tools/event_opcode_route_inventory.py)
- [Event opcode route inventory regression tests](tools/test_event_opcode_route_inventory.py)
- [Aggregate synthetic C harness runner](tools/run_synthetic_c_harnesses.py)
- [Field event opcode table lookup and dispatch](research/field-event-opcode-table-and-dispatch.md)
- [Actor primary-script direct-page path probe](tools/actor_loader_dp_path_audit.py)
- [Event opcode inventory tool](tools/event_opcode_inventory.py)
- [Field trigger to event slot path](research/field-trigger-to-event-slot-path.md)
- [Text-script operand cursor and bank wrap](research/text-script-operand-bank-wrap.md)
- [Battle status tick, expiry, and recovery cycle](research/battle-status-tick-expiry-and-recovery-cycle.md)
- [Battle status tick source-execution harness](tools/battle_status_tick_apply_test.c)
- [Field event list and condition records](research/field-event-list-and-condition-records.md)
- [Field event-list caller selectors](research/field-event-list-caller-selectors.md)
- [Object-graphics event-start harness](tools/field_object_event_start_test.c)
- [Object-VM header event-start harness](tools/object_vm_header_event_start_test.c)
- [Point-event selector integration sweep](tools/field_point_event_selector_sweep_test.c)
- [Arek/Daos evidence inventory](research/arek-daos-evidence-inventory.md)
- [Map ID to field event block](research/map-id-to-field-event-block.md)
- [Map object records and runtime slots](research/map-object-records-and-runtime-slots.md)
- [Object-bit pool boundary](research/object-bit-pool-boundary.md)
- [Object-bit pool boundary test](tools/object_bit_pool_boundary_test.c)
- [Map-change field event reset scope](research/map-change-field-event-reset-scope.md)
- [Map-install D-register test](tools/field_map_install_d_register_test.c)
- [Field dialogue text VM and cursor, including `$CC` scripted-battle level byte](research/field-dialogue-text-vm-and-cursor.md)
- [Text-data catalog and export pipeline](research/text-data-catalog-and-export-pipeline.md)
- [Native and semantic inventory counts](research/native-coverage-inventory.md)
- [Reproducer for function/CFG inventory counts and generated bridge checks](tools/decomp_coverage_inventory.py)
- [Inventory count tests](tools/test_decomp_coverage_inventory.py)
- [Preserved local upstream config-close patch](research/preserved-local-main-config-close-check.patch) (working-tree edit; not part of the pinned upstream commit)
- [Packed game-data run inventory tool](tools/gamedata_run_inventory.py)
- [Packed game-data run inventory tests](tools/test_gamedata_run_inventory.py)
- [Field trigger and condition paths](research/field-event-trigger-and-condition-paths.md)
- [Field map record staging and WRAM aliases](research/field-map-record-staging-and-wram-aliases.md)
- [Map event block and object-condition pointer](research/map-event-block-and-object-condition-pointer.md)
- [Field condition opcode and result flow](research/field-condition-opcode-and-result-flow.md)
- [Menu grid input, cursor, and scrolling](research/menu-grid-input-cursor-and-scroll.md)
- [Menu-to-NMI input bridge synthetic harness](tools/menu_nmi_input_bridge_test.c)
- [Main-menu selection and dispatch](research/main-menu-selection-and-dispatch.md)

- [L2RD room inventory tool](tools/l2rooms_inventory.py)
- [L2RD synthetic parser tests](tools/test_l2rooms_inventory.py): run with `python3 -m unittest discover -s projects/lufia2/tools -p 'test_*.py' -v`
- [Resource decoder synthetic smoke check](tools/resource_codec_smoke.c): covers literal output, overlapping back-references, invalid pre-output references, and the empty stream; see the matching entry in [WORK_LOG.md](WORK_LOG.md#resource-codec-synthetic-smoke-check)

## Provenance

The technical basis is the attributed upstream project and its pinned submodules. This archive records what was inspected and what remains uncertain; it does not claim the upstream code or reconstructed behavior as independently authored. The original commercial ROM is not stored here. See [SOURCE_BASIS.md](SOURCE_BASIS.md) for exact revisions and the workspace limitation.

## Reproducible capsule resume checks

The standalone `tools/capsule_resume_test.c` uses a synthetic 24-bit memory bus. It checks capsule ID offset formulas, saved level/24-bit experience/stat load and store, record-pointer math for seven IDs and four forms, the level-experience cap, ability unlock/reject/already-learned paths, all seven food-meter pointer offsets, special/reversion/ordinary food classification with synthetic item IDs, per-ID form-state-to-mapped-form lookup while checking the selected/menu field remains separate, raw special-state `$09` indexing at `$8E:E48E`, and the food-unit child path across seven IDs, odd/even particle counts, meter saturation, and the `$1F→$20` boundary. Its latest run passes 328 synthetic checks, including save/load field round trips for all seven Capsule IDs. It does not use a ROM or test the complete feeding threshold/animation/menu flow.

From the archive checkout root, after initializing `projects/lufia2/upstream/Lufia2SNESRecomp` recursively:

```sh
cmake -S projects/lufia2/upstream/Lufia2SNESRecomp/lib/lufia2-decomp -B build/lufia2-capsule-tests -DLUFIA2_BUILD_TOOLS=OFF -DBUILD_TESTING=OFF
cmake --build build/lufia2-capsule-tests --parallel 2 --target lufia2_decomp
cc -std=c11 -Wall -Wextra -Wpedantic -Werror -Iprojects/lufia2/upstream/Lufia2SNESRecomp/lib/lufia2-decomp/include projects/lufia2/tools/capsule_resume_test.c build/lufia2-capsule-tests/liblufia2_decomp.a build/lufia2-capsule-tests/liblufia2_resource_format.a -o build/lufia2-capsule-resume-test
build/lufia2-capsule-resume-test
```

## Synthetic item-record loader checks

`tools/item_record_loader_test.c` runs the pinned `$81:F1C5` loader against synthetic banked item/name data and the SNES low-WRAM bank mirror. Its 84 checks cover the nine direct record bytes, item-name copy/termination, mask-group and sparse slot expansion, little-endian word order, and repeated loads. It confirms slots 0–15 are cleared between loads while inactive slots 16–31 retain previous bytes outside the clear span. It verifies source-defined decoding only; the records are synthetic and provide no original item values or ROM parity evidence.

## Reproducible packed-inventory consumption checks

`tools/item_inventory_consume_test.c` drives the menu one-item consumer through synthetic child dispatch into the requested-item scan and slot-removal helper. Its 17 checks cover last-matching-slot selection in a 96-slot inventory, duplicate stack preservation, partial decrement, exact depletion, no-match behavior, bulk removal, and stack restoration. It uses synthetic item IDs and packed quantities and does not execute item application/target selection or compare with a ROM.

From the archive checkout root, after initializing the source submodule and building the decomp library as above:

```sh
cc -std=c11 -Wall -Wextra -Wpedantic -Werror -Iprojects/lufia2/upstream/Lufia2SNESRecomp/lib/lufia2-decomp/include projects/lufia2/tools/item_inventory_consume_test.c build/lufia2-capsule-tests/liblufia2_decomp.a build/lufia2-capsule-tests/liblufia2_resource_format.a -o build/lufia2-item-inventory-consume-test
build/lufia2-item-inventory-consume-test
```

## Reproducible saved per-item counter checks

`tools/item_packed_count_test.c` runs `$82:FC97`, `$82:FCC7`, `$82:FC7D`, and `$82:E433` with synthetic item IDs and counter bytes. Its 9,233 checks include exhaustive reads across all 512 item IDs and their 512 aliases, plus every amount byte against every prior nibble value for both increment parities. ID zero remains a reader special case even though its nibble can be written. The decrement helper has no lower-bound guard; caller reachability of over-decrement is unknown. The harness does not use ROM item values or verify the full shop/runtime transaction.

From the archive checkout root, after initializing `projects/lufia2/upstream/Lufia2SNESRecomp` recursively:

```sh
cmake -S projects/lufia2/upstream/Lufia2SNESRecomp/lib/lufia2-decomp -B build/lufia2-item-count-tests -DLUFIA2_BUILD_TOOLS=OFF -DBUILD_TESTING=OFF
cmake --build build/lufia2-item-count-tests --parallel 2 --target lufia2_decomp
cc -std=c11 -Wall -Wextra -Wpedantic -Werror -Iprojects/lufia2/upstream/Lufia2SNESRecomp/lib/lufia2-decomp/include projects/lufia2/tools/item_packed_count_test.c build/lufia2-item-count-tests/liblufia2_decomp.a -o build/lufia2-item-packed-count-test
build/lufia2-item-packed-count-test
```

## Reproducible inventory-discard checks

`tools/item_inventory_discard_test.c` exercises the selected-item discard routine through synthetic child dispatch. Its 19 checks cover the successful path (item flag record load, full 16-bit slot clear, per-item counter increment, and stack restoration), the item-record `$20` no-discard flag, an empty slot, and a quantity-99 stack whose counter increment clamps at 15. Test records and IDs are synthetic; this validates the pinned decomp implementation and caller wiring only, not the original ROM or gameplay data.

From the archive checkout root, after initializing `projects/lufia2/upstream/Lufia2SNESRecomp` recursively:

```sh
cmake -S projects/lufia2/upstream/Lufia2SNESRecomp/lib/lufia2-decomp -B build/lufia2-item-discard-tests -DLUFIA2_BUILD_TOOLS=OFF -DBUILD_TESTING=OFF
cmake --build build/lufia2-item-discard-tests --parallel 2 --target lufia2_decomp
cc -std=c11 -Wall -Wextra -Wpedantic -Werror -Iprojects/lufia2/upstream/Lufia2SNESRecomp/lib/lufia2-decomp/include projects/lufia2/tools/item_inventory_discard_test.c build/lufia2-item-discard-tests/liblufia2_decomp.a -o build/lufia2-item-inventory-discard-test
build/lufia2-item-inventory-discard-test
```

`tools/item_shop_sell_lock_test.c` uses synthetic child dispatch to check the `$82:DEA4` shop-sell lock path. Eight checks cover the `$20` refusal route, preservation of the packed inventory slot, rejection-message child, stack restoration, and the empty-slot path. It does not simulate a completed or allowed sale.

`tools/shop_insufficient_gold_test.c` composes the actual `$82:E02C` shop-buy routine and `$82:9855` selection-gold checker with a controlled child boundary. Synthetic fixtures cover a price one gold above balance and the `$60` full-inventory quantity boundary; both return rejection at `$82:E0A8`, preserve gold, and restore caller state. Successful purchase is covered separately; authored shop data remains untested.

`tools/shop_gold_payment_test.c` composes actual `$82:9855` check and `$82:983D` debit helpers. Four synthetic cases cover affordable, exact, 24-bit borrow, and insufficient-price behavior. It verifies the helper contract, not the complete inventory purchase flow.

`tools/shop_purchase_flow_test.c` composes the actual shop-buy parent, affordability check, item-receive wrapper, `$82:FAA0` inventory quantity increment, and gold debit helper. Two synthetic ordinary purchases cover both an existing two-unit slot growing by 3 and a new three-unit slot in the first empty entry; both change gold 500→380 and check call order and stack restoration. The actual `$82:FB1F` count/classifier runs against a synthetic bank-$97 sentinel table; the destination slot for the existing-stack path and the presentation/input services remain controlled.

`tools/shop_exchange_purchase_test.c` composes actual exchange-unit purchase, gold check/debit, unit-value lookup, and exchange-balance credit. Synthetic quantity 3 at unit value 7 charges 120 gold and credits 21 exchange units; table bytes and SNES multiply service are synthetic/modelled.

`tools/shop_sale_flow_test.c` now composes a sale→mode-3 repurchase round trip through actual item-record permission/load, sale-price preparation, list construction, inventory/gold transaction helpers, and mode-3 stock decrement. A synthetic item record with price 1001 yields sale price 501; selling two units changes gold 200→701 and stock to 2, then buying one back changes gold 701→200, puts one unit in inventory, and leaves stock/list count 1. UI choices and record data are synthetic. `tools/item_shop_sell_lock_test.c` separately checks the actual `$20` refusal flag. No authored ROM or rendered UI validation is claimed.
`tools/shop_purchase_preparation_stock_test.c` exercises actual mode-3 item selection and stock-limit preparation for empty stock, one available unit, and cases where listed/equipped quantities reduce the general cap below stock. It checks zero-stock quantity/message routing and stock limits 0/1/4/1 on synthetic counters and list data; equipment-count and UI services are controlled.

`tools/shop_price_adjust_test.c` directly tests actual `$82:9918` across all 65,536 X values plus conditional discount gates. It verifies ceil-half rounding and the nonzero-mode requirement (first party ID 1 and discount item `$0167`). Authored item data/reachability remain outside the fixture.

`tools/shop_exchange_balance_test.c` checks actual exchange-balance credit, affordability, and spending across eight synthetic cases, including saturation at `$98967F`, 24-bit carry/borrow, exact balance, insufficient balance, and the 24-bit overflow wrap behavior.

`tools/shop_sale_price_prepare_test.c` composes actual `$82:D970`, `$82:DA13`, `$82:9918`, and `$81:F1C5` item-record loading. A synthetic bank-$96 pointer selects an item record whose direct price bytes are 1001; the path checks slot ID/quantity, adjusted 501-gold display and purchase price, zero high byte, and default sale quantity. Pointer, name, and item payload remain synthetic.

```sh
cc -std=c11 -Wall -Wextra -Wpedantic -Werror -Iprojects/lufia2/upstream/Lufia2SNESRecomp/lib/lufia2-decomp/include projects/lufia2/tools/item_shop_sell_lock_test.c build/lufia2-item-discard-tests/liblufia2_decomp.a -o build/lufia2-item-shop-sell-lock-test
build/lufia2-item-shop-sell-lock-test
```


## Reproducible battle action-record pointer checks

`tools/battle_action_record_pointer_test.c` checks the exported `$85:CDFA` action-record slot resolver with 12 synthetic one-hot markers and a fixture pointer table. It validates the low-bit position plus the optional high-bit base of 6 and the 16-bit lookup result; fixture pointer contents are not original table data.

From the archive checkout root, after initializing `projects/lufia2/upstream/Lufia2SNESRecomp` recursively:

```sh
cmake -S projects/lufia2/upstream/Lufia2SNESRecomp/lib/lufia2-decomp -B build/lufia2-battle-action-record-tests -DLUFIA2_BUILD_TOOLS=OFF -DBUILD_TESTING=OFF
cmake --build build/lufia2-battle-action-record-tests --parallel 2 --target lufia2_decomp
cc -std=c11 -Wall -Wextra -Wpedantic -Werror -Iprojects/lufia2/upstream/Lufia2SNESRecomp/lib/lufia2-decomp/include projects/lufia2/tools/battle_action_record_pointer_test.c build/lufia2-battle-action-record-tests/liblufia2_decomp.a -o build/lufia2-battle-action-record-pointer-test
build/lufia2-battle-action-record-pointer-test
```


## Reproducible battle status-roll step checks

`tools/battle_status_roll_step_test.c` calls the exported status-roll first-step boundary with a synthetic 24-bit bus. Four checks cover add/remove chance inputs below and equal to the threshold, the 8-bit mask rotation, the four-byte Y decrement, and the next boundary PC. It does not execute the full eight-roll loop or random child.

From the archive checkout root, after initializing `projects/lufia2/upstream/Lufia2SNESRecomp` recursively:

```sh
cmake -S projects/lufia2/upstream/Lufia2SNESRecomp/lib/lufia2-decomp -B build/lufia2-battle-status-tests -DLUFIA2_BUILD_TOOLS=OFF -DBUILD_TESTING=OFF
cmake --build build/lufia2-battle-status-tests --parallel 2 --target lufia2_decomp
cc -std=c11 -Wall -Wextra -Wpedantic -Werror -Iprojects/lufia2/upstream/Lufia2SNESRecomp/lib/lufia2-decomp/include projects/lufia2/tools/battle_status_roll_step_test.c build/lufia2-battle-status-tests/liblufia2_decomp.a -o build/lufia2-battle-status-step-test
build/lufia2-battle-status-step-test
```


## Reproducible SPC transfer-progress checks

`tools/spc_progress_test.c` exercises the extracted header/payload progress helpers over a synthetic 24-bit memory bus. It checks ordinary cursor advancement, 16-bit source wrap and source-bank rollover (including bank-byte wrap), then exhausts all 65,536 payload remaining counts. For every count it verifies subtraction by two, the `remaining >= 3` continuation gate, and sequence increment by two modulo 256. It does not emulate CPU-port handshakes, run the SPC driver, inspect a ROM, or test sound data.

From the archive checkout root, after initializing `projects/lufia2/upstream/Lufia2SNESRecomp` recursively and building the standalone decomp library as shown above:

```sh
cc -std=c11 -Wall -Wextra -Wpedantic -Werror -Iprojects/lufia2/upstream/Lufia2SNESRecomp/lib/lufia2-decomp/include projects/lufia2/tools/spc_progress_test.c build/lufia2-capsule-tests/liblufia2_decomp.a -o build/lufia2-spc-progress-test
build/lufia2-spc-progress-test
```

The current run passes 65,548 synthetic checks. This is separate from CTest, which registers no tests in the current root build.

## Reproducible event timer step checks

`tools/event_timer_step_test.c` uses a synthetic 24-bit memory bus and calls the extracted event-timer step API directly. Its 2,060 checks cover all 256 initial byte values at each of the eight timer-slot positions, plus ascending two-slot continuation boundaries and the final descending armed-slot scan. Only `$81` reports due; values with bit 7 set decrement and values with bit 7 clear remain unchanged, while `$80` disarms to `$7F`. This verifies the extracted step/control contract only; it does not run an event script, establish frame cadence, or compare against a commercial ROM.

From the archive checkout root, after initializing `projects/lufia2/upstream/Lufia2SNESRecomp` recursively:

```sh
cmake -S projects/lufia2/upstream/Lufia2SNESRecomp/lib/lufia2-decomp -B build/lufia2-event-timer-tests -DLUFIA2_BUILD_TOOLS=OFF -DBUILD_TESTING=OFF
cmake --build build/lufia2-event-timer-tests --parallel 2 --target lufia2_decomp
cc -std=c11 -Wall -Wextra -Wpedantic -Werror -Iprojects/lufia2/upstream/Lufia2SNESRecomp/lib/lufia2-decomp/include projects/lufia2/tools/event_timer_step_test.c build/lufia2-event-timer-tests/liblufia2_decomp.a -o build/lufia2-event-timer-step-test
build/lufia2-event-timer-step-test
```

The local run passed all 2,060 checks. It is separate from CTest, which registers no tests in the existing root build.

## Reproducible full event timer tick check

`tools/event_timer_tick_dispatch_test.c` calls the full `Lufia2FieldEventTimerTick` implementation with all eight timers set to synthetic `$81` and one-byte end scripts in each slot. Its recording bus checks the 16 timer writes in ascending slot order, all eight script-end disarms, the returned PC, and stack restoration (six grouped assertions). It demonstrates the full eight-slot same-tick path in the current source model; it does not identify authored scripts or verify original-ROM frame cadence.

```sh
cc -std=c11 -Wall -Wextra -Wpedantic -Werror -Iprojects/lufia2/upstream/Lufia2SNESRecomp/lib/lufia2-decomp/include projects/lufia2/tools/event_timer_tick_dispatch_test.c build/lufia2-decomp/liblufia2_decomp.a build/lufia2-decomp/liblufia2_resource_format.a -o build/lufia2-event-timer-tick-test
build/lufia2-event-timer-tick-test
```

The current run passed all six grouped checks.

## Reproducible four-slot party membership checks

`tools/party_menu_membership_capacity_test.c` drives the actual party add, remove, and pointer rebuild routines with synthetic member IDs and a synthetic record-pointer table. Its 27 checks cover four successful insertions, duplicate/full rejection, middle removal and compaction, pointer refresh, and the final-member guard. The test verifies the four-slot menu list only; it does not infer a maximum story roster or map/NPC population.

```sh
cc -std=c11 -Wall -Wextra -Wpedantic -Werror -Iprojects/lufia2/upstream/Lufia2SNESRecomp/lib/lufia2-decomp/include projects/lufia2/tools/party_menu_membership_capacity_test.c build/lufia2-decomp/liblufia2_decomp.a build/lufia2-decomp/liblufia2_resource_format.a -o build/lufia2-party-membership-test
build/lufia2-party-membership-test
```

The current run passed all 27 checks.

## Reproducible object-bit pool boundary checks

`tools/object_bit_pool_boundary_test.c` calls the pinned exported object-bit set/test/clear and animation-reset helpers on a synthetic 24-bit memory bus. It verifies ID 71 maps to bit 7 of the ninth saved byte, ID 72 addresses the following byte, and reset writes bytes 0–7 from D's low byte while preserving byte 8. The ID 72 case documents the helper's unchecked address calculation; it is not evidence that an authored game event uses that ID or that the resulting adjacent byte is valid game state.

From the archive checkout root, after initializing `projects/lufia2/upstream/Lufia2SNESRecomp` recursively:

```sh
cmake -S projects/lufia2/upstream/Lufia2SNESRecomp/lib/lufia2-decomp -B build/lufia2-object-bits-tests -DLUFIA2_BUILD_TOOLS=OFF -DBUILD_TESTING=OFF
cmake --build build/lufia2-object-bits-tests --parallel 2 --target lufia2_decomp
cc -std=c11 -Wall -Wextra -Wpedantic -Werror -Iprojects/lufia2/upstream/Lufia2SNESRecomp/lib/lufia2-decomp/include projects/lufia2/tools/object_bit_pool_boundary_test.c build/lufia2-object-bits-tests/liblufia2_decomp.a -o build/lufia2-object-bit-pool-test
build/lufia2-object-bit-pool-test
```

## Reproducible point-offset opcode checks

`tools/event_point_opcode_test.c` runs synthetic `$83` and `$84` scripts through `Lufia2FieldRunEventScript`, with synthetic opcode-table entries and a 24-bit memory bus. It verifies X/Y point selection, staging into `$7F:D223/$7F:D263`, and 8-bit wrap (`$10 + $FA = $0A`; `$FE + $03 = $01`). This checks the reconstructed interpreter path on supplied synthetic bytes, not any original script, event meaning, ROM table value, or player-facing use.

From the archive checkout root, after initializing `projects/lufia2/upstream/Lufia2SNESRecomp` recursively and building the decomp library as shown above:

```sh
cc -std=c11 -Wall -Wextra -Wpedantic -Werror -Iprojects/lufia2/upstream/Lufia2SNESRecomp/lib/lufia2-decomp/include projects/lufia2/tools/event_point_opcode_test.c build/lufia2-event-timer-tests/liblufia2_decomp.a -o build/lufia2-event-point-opcode-test
build/lufia2-event-point-opcode-test
```

The local run passed all four checks.

## Reproducible point-variable opcode checks

`tools/event_point_variable_test.c` runs synthetic `$9D/$9E` scripts through the reconstructed interpreter. Its 516 checks cover both copy directions with `$FB` passthrough plus an offset, including all 256 byte-3 values and therefore every computed 8-bit point index. Two additional paths use a global value operand `$A0` reading `$E2` from `$7F:D114`, then adding 3 to select point index 5. The first operand resolves slot-local value 2 as the variable-table index. Indexes above the declared 64-entry point tables are synthetic address checks only; original map use, bounds safety, and authored opcode meaning remain unverified.

From the archive checkout root, after initializing the pinned source recursively and building `lufia2_decomp` as shown above:

```sh
cc -std=c11 -Wall -Wextra -Wpedantic -Werror -Iprojects/lufia2/upstream/Lufia2SNESRecomp/lib/lufia2-decomp/include projects/lufia2/tools/event_point_variable_test.c build/lufia2-event-timer-tests/liblufia2_decomp.a -o build/lufia2-event-point-variable-test
build/lufia2-event-point-variable-test
```

The local run passed all four checks.

## Reproducible set-point opcode checks

`tools/event_set_point_test.c` runs synthetic `$55/$69` scripts through the event interpreter. Six cases cover direct and value-table target selection with a point-box source, the active slot's one-cell box (including 8-bit plus-one wrap), found and missing map-list records, and the actor-position path. They also check that the latter two fallback cases preserve untouched direct-page box bytes. These checks exercise source-defined branches on synthetic data; they do not establish original map/event usage.

From the archive checkout root, after initializing the pinned source recursively and building `lufia2_decomp` as shown above:

```sh
cc -std=c11 -Wall -Wextra -Wpedantic -Werror -Iprojects/lufia2/upstream/Lufia2SNESRecomp/lib/lufia2-decomp/include projects/lufia2/tools/event_set_point_test.c build/lufia2-event-timer-tests/liblufia2_decomp.a -o build/lufia2-event-set-point-test
build/lufia2-event-set-point-test
```

The local run passed all six checks.

## Reproducible capsule turn eligibility checks

`tools/capsule_turn_eligibility_test.c` calls the source-extracted capsule turn queue routine on a synthetic 24-bit bus. The harness verifies that a null capsule record pointer leaves the 36-byte turn-queue region untouched, then tests all 224 status-byte values whose bits intersect the shared `$2C` no-turn mask; each masked case also leaves the queue untouched. Both branches return before random-priority generation. The fixture does not test an eligible Capsule turn, action parameters, original battle data, or ROM/runtime behavior.

From the archive checkout root, after initializing the pinned source recursively and building `lufia2_decomp` as shown above:

```sh
cc -std=c11 -Wall -Wextra -Wpedantic -Werror -Iprojects/lufia2/upstream/Lufia2SNESRecomp/lib/lufia2-decomp/include projects/lufia2/tools/capsule_turn_eligibility_test.c build/lufia2-capsule-tests/liblufia2_decomp.a -o build/lufia2-capsule-turn-eligibility-test
build/lufia2-capsule-turn-eligibility-test
```

The strict local C11 run passed 225 checks.

## Reproducible capsule action-pointer checks

`tools/capsule_action_pointer_test.c` calls the source-extracted `Lufia2CapsuleActionRecordPointer` against a synthetic 24-bit bus. Six fixtures check parameter doubling as a 16-bit value (including wrap at `$8000/$FFFF`), table-word fetch across the `$97→$98` bank boundary, and 16-bit base-plus-offset result arithmetic. The synthetic words are test fixtures and do not claim original action-table values or Capsule-action reachability.

`tools/battle_action_record_parameter_copy_test.c` exercises the generic `$85:CDE5` action-record copy span in 5+5+2-byte steps with a synthetic DP `$B8` destination. It checks all 12 destination bytes, including parameter offsets `+8/+9`, cursor/return boundary, and the untouched byte after the record. It does not establish retail record contents, table pointer values, or Capsule-action reachability.

`tools/battle_capsule_followup_parameter_test.c` calls `$81:AF37` with synthetic children for a Capsule marker and a party marker. It checks that the Capsule follow-up writes parameter zero, the party branch masks a synthetic weapon word to `$01FF`, both choose Attack type `1`, and the handler reaches `$81:A832` with stack/DBR/D restored. It does not establish authored Capsule-turn reachability.

`tools/battle_capsule_action_pipeline_test.c` calls `$81:AD3B` with synthetic bank-$97 Capsule offset/lookup words, a synthetic bank-$A5 message pointer and string, and child callbacks through `$85:95C6` and `$81:FAC9`. Its `$81:B057` child now calls actual `Lufia2BattleRunActorAction`; the fixture sets the source-defined disabled flag so the real handler follows its early return at `$81:B089`. Four cases check lookup high bytes `$00/$01/$72/$F0` and effect IDs `$FF/$01/$72/$F0`, plus message copy, relative script pointer+2/bank, stack/DBR/D widths and call order. These fixtures verify this bounded source path only; they do not supply authored Capsule table rows, execute enabled presentation/effect behavior here, or validate ROM behavior.

From the archive checkout root, after initializing the pinned source recursively and building `lufia2_decomp` as shown above:

```sh
cc -std=c11 -Wall -Wextra -Wpedantic -Werror -Iprojects/lufia2/upstream/Lufia2SNESRecomp/lib/lufia2-decomp/include projects/lufia2/tools/capsule_action_pointer_test.c build/lufia2-capsule-tests/liblufia2_decomp.a -o build/lufia2-capsule-action-pointer-test
build/lufia2-capsule-action-pointer-test
```

The local strict C11 run passed all six checks.

## Reproducible battle zero-target check

`tools/battle_zero_target_mask_test.c` calls `Lufia2BattlePrepareTargetedAction` with a synthetic empty target mask and the source action's multi-target scaling flag set. It checks normal return at the loop exit, a stored target count of zero, and no child call (so no division or per-target application occurs). It tests this one control-flow edge only; it does not supply authored action values, exercise a selected target, or validate ROM/runtime behavior.

From the archive checkout root, after initializing the pinned source recursively and building `lufia2_decomp` as shown above:

```sh
cc -std=c11 -Wall -Wextra -Wpedantic -Werror -Iprojects/lufia2/upstream/Lufia2SNESRecomp/lib/lufia2-decomp/include projects/lufia2/tools/battle_zero_target_mask_test.c build/lufia2-capsule-tests/liblufia2_decomp.a -o build/lufia2-battle-zero-target-test
build/lufia2-battle-zero-target-test
```

The local strict C11 run passed.

## Reproducible battle multi-target scaling checks

`tools/battle_multi_target_scale_test.c` drives `Lufia2BattlePrepareTargetedAction` with two selected targets and the multi-target flag set. Its synthetic factor is `$80`; the harness calls the extracted 16×8 multiply helper and models the SNES divider registers. Eleven checks cover target counts, signed scaling and truncation in the first field range, division in the second range, a synthetic status-chance word at offset +120 divided from 99 to 49 and copied to the working action, other copied work fields, and the multiply/divide/target child call counts. Target bias/application children are stubbed, so this validates preparation/scaling only. It does not use original table values or verify damage outcomes or ROM/runtime behavior.

From the archive checkout root, after initializing the pinned source recursively and building `lufia2_decomp` as shown above:

```sh
cc -std=c11 -Wall -Wextra -Wpedantic -Werror -Iprojects/lufia2/upstream/Lufia2SNESRecomp/lib/lufia2-decomp/include -Iprojects/lufia2/upstream/Lufia2SNESRecomp/lib/lufia2-decomp/src projects/lufia2/tools/battle_multi_target_scale_test.c build/lufia2-capsule-tests/liblufia2_decomp.a -o build/lufia2-battle-multi-target-scale-test
build/lufia2-battle-multi-target-scale-test
```

The local strict C11 run passed all eleven checks.

## Reproducible battle action-bias checks

`tools/battle_action_bias_test.c` exercises the extracted `Lufia2BattleCalculateActionBias` wrapper with synthetic actor-resolver return bytes. Five cases cover script-context gating, action flag `$40`, the target-record bit-0 condition, action flag `$80` suppressing the `$60` addition, and the final 16-bit work-record store. It does not test the actor resolver's ROM lookup table or assign meaning to the returned bias bits.

From the archive checkout root, after initializing the pinned source recursively and building `lufia2_decomp` as shown above:

```sh
cc -std=c11 -Wall -Wextra -Wpedantic -Werror -Iprojects/lufia2/upstream/Lufia2SNESRecomp/lib/lufia2-decomp/include -Iprojects/lufia2/upstream/Lufia2SNESRecomp/lib/lufia2-decomp/src projects/lufia2/tools/battle_action_bias_test.c build/lufia2-capsule-tests/liblufia2_decomp.a -o build/lufia2-battle-action-bias-test
build/lufia2-battle-action-bias-test
```

The local strict C11 run passed all five checks.

## Reproducible actor-bias lookup checks

`tools/battle_actor_bias_flag_test.c` exercises the extracted `Lufia2BattleReadActorBiasFlag` routine with synthetic actor-index and enemy-group data. Four checks cover the non-enemy table-bit path, active-enemy scan and mapped group-flag complement, and the no-qualifying-enemy fallback. The table/group bytes are fixtures; this does not establish original values or player-facing semantics.

From the archive checkout root, after initializing the pinned source recursively and building `lufia2_decomp` as shown above:

```sh
cc -std=c11 -Wall -Wextra -Wpedantic -Werror -Iprojects/lufia2/upstream/Lufia2SNESRecomp/lib/lufia2-decomp/include projects/lufia2/tools/battle_actor_bias_flag_test.c build/lufia2-capsule-tests/liblufia2_decomp.a -o build/lufia2-battle-actor-bias-flag-test
build/lufia2-battle-actor-bias-flag-test
```

The local strict C11 run passed all four checks.


## Platform smoke-test finding

The CTest gap is partly structural: the decomp CMake file gates its only test on an absent resource CLI test script, and platform CMake references five test sources missing from the pinned submodule. Direct compilation and execution of present runtime-policy and ROM-verification smokes passed. The original Mode 7 smoke failed because its fixtures left OBJ capacities unset, retained OBJ-only subscreen state while passing no OBJ frame, and checked native window positions on a widened canvas. A temporary copy with these test-fixture corrections passed; the unapplied patch is [here](patches/snesrecomp-platform-mode7-smoke-fixture.patch). No pinned source file or game behavior was changed.


## Reproducible battle status-message loader checks

`tools/battle_status_message_loader_test.c` directly calls the extracted status-message loader on a synthetic 24-bit bus with low-WRAM bank mirrors. Three checks cover selector zero (initial two-byte buffer store and skipped table load), selector 1 (one-based table entry and exact 37-byte payload copy), and selector `$0100` (upper selector byte affects the 16-bit table index). Table words and payload bytes are synthetic fixtures; this does not establish original message data or execute the static battle-script opcode.

From the archive checkout root:

```sh
cmake -S projects/lufia2/upstream/Lufia2SNESRecomp/lib/lufia2-decomp -B build/lufia2-status-loader-tests -DLUFIA2_BUILD_TOOLS=OFF -DBUILD_TESTING=OFF
cmake --build build/lufia2-status-loader-tests --parallel 2 --target lufia2_decomp
cc -std=c11 -Wall -Wextra -Wpedantic -Werror -Iprojects/lufia2/upstream/Lufia2SNESRecomp/lib/lufia2-decomp/include projects/lufia2/tools/battle_status_message_loader_test.c build/lufia2-status-loader-tests/liblufia2_decomp.a -o build/lufia2-status-message-loader-test
build/lufia2-status-message-loader-test
```

The fresh static-library build succeeded and all three synthetic checks passed.

## Reproducible relative battle-script pointer checks

The existing `tools/battle_enemy_script_route_test.c` now includes three direct `$81:FAC9` cases in addition to its enemy/configured routes. They verify base+Y cursor setup with bank preservation, 16-bit pointer wrap (`$FFFE + 3 = $0001`), and Y=`0` returning without invoking `$85:B452` or changing the seeded cursor. All seven grouped source-level route checks passed; the fixtures do not use authored script pointers or ROM data.

From the archive checkout root:

```sh
cc -std=c11 -Wall -Wextra -Wpedantic -Werror -Iprojects/lufia2/upstream/Lufia2SNESRecomp/lib/lufia2-decomp/include -Iprojects/lufia2/upstream/Lufia2SNESRecomp/lib/lufia2-decomp/src projects/lufia2/tools/battle_enemy_script_route_test.c build/lufia2-decomp/liblufia2_decomp.a build/lufia2-decomp/liblufia2_resource_format.a -o build/battle-enemy-script-route-test
build/battle-enemy-script-route-test
```

## Reproducible indexed battle-message loader checks

`tools/battle_indexed_message_test.c` calls `$85:95C6` with a synthetic 24-bit bus. Its 256 checks exercise all valid indices `0..77` and every rejected byte index `78..255`. Valid fixtures verify pointer-word lookup, terminated-string copy, message count, register/stack/DBR restoration, and message writes through caller DB `$A5`; rejected fixtures verify the handoff and that message buffer/count remain unchanged. Table words and strings are synthetic, so this does not establish retail message values or Capsule action reachability.

From the archive checkout root, after building the pinned decomp libraries:

```sh
cc -std=c11 -Wall -Wextra -Wpedantic -Werror -Iprojects/lufia2/upstream/Lufia2SNESRecomp/lib/lufia2-decomp/include projects/lufia2/tools/battle_indexed_message_test.c build/lufia2-decomp/liblufia2_decomp.a build/lufia2-decomp/liblufia2_resource_format.a -o build/battle-indexed-message-test
build/battle-indexed-message-test
```

The strict C11 run passed all 256 synthetic checks.

## Save checksum coverage of the trailing span

`tools/save_record_checksum_tail_test.c` calls the extracted `$85:DE6C` checksum routine with the declared `$0435` payload length. It toggles each byte at offsets `$0411..$0434` independently and confirms each changes the checksum, then checks that A, X, Y, DBR and the stack return to their input values. All 41 synthetic checks passed. This proves checksum coverage of the 36-byte span; it does not identify a writer, semantic meaning, or establish that a normal save initializes those bytes.

From the archive checkout root, after initializing submodules:

```sh
cmake -S projects/lufia2/upstream/Lufia2SNESRecomp/lib/lufia2-decomp -B build/lufia2-save-checksum-tests -DLUFIA2_BUILD_TOOLS=OFF -DBUILD_TESTING=OFF
cmake --build build/lufia2-save-checksum-tests --parallel 2 --target lufia2_decomp lufia2_resource_format
cc -std=c11 -Wall -Wextra -Wpedantic -Werror -Iprojects/lufia2/upstream/Lufia2SNESRecomp/lib/lufia2-decomp/include projects/lufia2/tools/save_record_checksum_tail_test.c build/lufia2-save-checksum-tests/liblufia2_decomp.a build/lufia2-save-checksum-tests/liblufia2_resource_format.a -o build/lufia2-save-record-checksum-tail-test
build/lufia2-save-record-checksum-tail-test
```

## Erased SRAM checksum result

`tools/save_zero_sram_checksum_test.c` calls the extracted `$80:90FC` save-file checksum with each of the four slot indices against an all-zero synthetic SRAM bus. The source routine initializes its 16-bit sum to `$6502` and adds zero words from slot offset `$0004` through `$07FE`; each stored checksum at `$0002..$0003` is `$0000`, so all four compare as mismatches. `$80:9037` then routes every slot through `$80:911C`, which writes the empty header `$F0`. The test checks the four exact `$6502` results plus stack and data-bank restoration. It does not execute the full validation caller or test host SRAM persistence.

From the archive checkout root:

```sh
cmake -S projects/lufia2/upstream/Lufia2SNESRecomp/lib/lufia2-decomp -B build/lufia2-save-zero-tests -DLUFIA2_BUILD_TOOLS=OFF -DBUILD_TESTING=OFF
cmake --build build/lufia2-save-zero-tests --parallel 2 --target lufia2_decomp lufia2_resource_format
python3 projects/lufia2/tools/run_synthetic_c_harnesses.py --library-dir build/lufia2-save-zero-tests --build-dir build/lufia2-save-zero-test-bins
```

At this save-check run, all 30 then-existing archived C harnesses passed against the pinned static decomp library, including the four zero-slot checksum checks.

## Reproducible music sample-cache checks

`tools/music_sample_cache_test.c` verifies the 32-slot cache clear and descending lookup with synthetic bytes. The 39 checks cover all cache slots, boundary preservation, highest-slot duplicate selection, slot zero, miss wrap to `$FFFF`, and `$FF` equality. It does not test real sample IDs, the SPC driver, or audio output.

From the archive checkout root after initializing submodules:

```sh
cmake -S projects/lufia2/upstream/Lufia2SNESRecomp/lib/lufia2-decomp -B build/lufia2-music-cache-tests -DLUFIA2_BUILD_TOOLS=OFF -DBUILD_TESTING=OFF
cmake --build build/lufia2-music-cache-tests --parallel 2 --target lufia2_decomp
cc -std=c11 -Wall -Wextra -Wpedantic -Werror -Iprojects/lufia2/upstream/Lufia2SNESRecomp/lib/lufia2-decomp/include projects/lufia2/tools/music_sample_cache_test.c build/lufia2-music-cache-tests/liblufia2_decomp.a -o build/lufia2-music-sample-cache-test
build/lufia2-music-sample-cache-test
```

## Reproducible party experience threshold checks

`tools/party_experience_cap_test.c` calls the extracted party threshold routine with synthetic memory. It checks every encoded level `$62..$FF` for output `$98967F` and verifies X, DBR and stack restoration. A level-1 fixture checks the start-step byte exchange and fixed-point threshold result with a synthetic step. All 795 checks passed; this does not validate original growth-table contents or gameplay reachability.

From the archive checkout root after initializing submodules:

```sh
cmake -S projects/lufia2/upstream/Lufia2SNESRecomp/lib/lufia2-decomp -B build/lufia2-party-experience-tests -DLUFIA2_BUILD_TOOLS=OFF -DBUILD_TESTING=OFF
cmake --build build/lufia2-party-experience-tests --parallel 2 --target lufia2_decomp
cc -std=c11 -Wall -Wextra -Wpedantic -Werror -Iprojects/lufia2/upstream/Lufia2SNESRecomp/lib/lufia2-decomp/include projects/lufia2/tools/party_experience_cap_test.c build/lufia2-party-experience-tests/liblufia2_decomp.a -o build/lufia2-party-experience-cap-test
build/lufia2-party-experience-cap-test
```

## Reproducible party stat-growth limit checks

`tools/party_stat_growth_limits_test.c` drives the extracted stat-growth routine with synthetic caps and deterministic child rolls. It checks seven random-scale calls, all seven output stats, zero-cap handling, limited gains, normal CPU state restoration, and the reconstructed five-point overshoot boundary. All 16 checks passed. It does not verify original growth tables or random outputs.

From the archive checkout root after initializing submodules:

```sh
cmake -S projects/lufia2/upstream/Lufia2SNESRecomp/lib/lufia2-decomp -B build/lufia2-party-growth-tests -DLUFIA2_BUILD_TOOLS=OFF -DBUILD_TESTING=OFF
cmake --build build/lufia2-party-growth-tests --parallel 2 --target lufia2_decomp
cc -std=c11 -Wall -Wextra -Wpedantic -Werror -Iprojects/lufia2/upstream/Lufia2SNESRecomp/lib/lufia2-decomp/include projects/lufia2/tools/party_stat_growth_limits_test.c build/lufia2-party-growth-tests/liblufia2_decomp.a -o build/lufia2-party-stat-growth-limits-test
build/lufia2-party-stat-growth-limits-test
```

## Reproducible equipment modifier arithmetic checks

`tools/party_equipment_modifier_test.c` uses synthetic member/item records and a child fixture to check all seven independent 16-bit accumulator sums, per-word wraparound, width-state handoff, the complete six-slot rebuild loop, preview prepare/add/subtract, and 65,536 input tuples for both auto-equip score calculations. It passes 196,672 checks with strict C11 warnings. `tools/inventory_equipment_unequip_test.c` adds 14 source-only checks across empty-slot insertion, existing-stack merge, the 99-unit stack limit, and a full 96-slot inventory. `tools/inventory_equipment_equip_test.c` checks 30 source-only conditions across `$82:F925` and `$82:F97D`, including stack decrement/removal, old-item merge, free-slot return/direct swap, shop replacement with and without capacity, and failure preservation. `tools/party_clear_equipment_test.c` passes 305 checks across all seven party-record pointers, all 42 equipment slots, and the full packed-counter span. Original item tables and runtime cases remain untested.

From the archive checkout root after initializing submodules:

```sh
cmake -S projects/lufia2/upstream/Lufia2SNESRecomp/lib/lufia2-decomp -B build/lufia2-equipment-modifier-tests -DLUFIA2_BUILD_TOOLS=OFF -DBUILD_TESTING=OFF
cmake --build build/lufia2-equipment-modifier-tests --parallel 2
python3 projects/lufia2/tools/run_synthetic_c_harnesses.py --library-dir build/lufia2-equipment-modifier-tests --build-dir build/lufia2-equipment-modifier-test-bins
```

## Reproducible party level-up check transitions

`tools/party_level_up_check_test.c` executes the reconstructed level-up checker with synthetic bank-$85 member pointers and WRAM values. Its 24 checks cover stale threshold cache (result 2), experience just below cap (result 0), exact cap at level `$62` (increment/cache refresh/result 1), and exact cap at level `$63` (no increment/result 0), plus threshold output and state restoration. It does not validate original growth tables or title/gameplay data.

From the archive checkout root after initializing submodules:

```sh
cmake -S projects/lufia2/upstream/Lufia2SNESRecomp/lib/lufia2-decomp -B build/lufia2-party-level-check-tests -DLUFIA2_BUILD_TOOLS=OFF -DBUILD_TESTING=OFF
cmake --build build/lufia2-party-level-check-tests --parallel 2 --target lufia2_decomp
cc -std=c11 -Wall -Wextra -Wpedantic -Werror -Iprojects/lufia2/upstream/Lufia2SNESRecomp/lib/lufia2-decomp/include projects/lufia2/tools/party_level_up_check_test.c build/lufia2-party-level-check-tests/liblufia2_decomp.a -o build/lufia2-party-level-up-check-test
build/lufia2-party-level-up-check-test
```


## Reproducible field actor capacity alias checks

`tools/field_actor_capacity_alias_test.c` calls the exported ordinary and reserved session-actor restore helpers at synthetic destination 40. Eleven checks confirm the ordinary sprite/identity writes alias actor-ID slot 0 and actor-state slot 0; the reserved `$FD` path writes `$FD` into actor-state slot 0, overwrites actor-ID slot 0 with its sprite, and reaches object-state slot 0 for its state-bit clear. The ordinary `$80:C1A7` apply step also reaches `$070A`, `$0732`, and `$075E` beyond the named 40-slot actor arrays. This verifies the pinned decomp helper behavior with synthetic memory only; it does not establish that any authored map reaches destination 40 or validate retail runtime behavior.

```sh
cmake -S projects/lufia2/upstream/Lufia2SNESRecomp/lib/lufia2-decomp -B build/lufia2-field-actor-tests -DLUFIA2_BUILD_TOOLS=OFF -DBUILD_TESTING=OFF
cmake --build build/lufia2-field-actor-tests --parallel 2 --target lufia2_decomp
cc -std=c11 -Wall -Wextra -Wpedantic -Werror -Iprojects/lufia2/upstream/Lufia2SNESRecomp/lib/lufia2-decomp/include projects/lufia2/tools/field_actor_capacity_alias_test.c build/lufia2-field-actor-tests/liblufia2_decomp.a -o build/lufia2-field-actor-capacity-alias-test
build/lufia2-field-actor-capacity-alias-test
```

## Reproducible Ancient Cave random helper checks

`tools/ancient_cave_random_test.c` uses a synthetic 24-bit bus with controlled RNG table bytes and a minimal Mode 7 multiplier. It exhausts all 65,536 bound/draw-byte pairs for scaled random-below and all 65,025 pairs of reachable scaled bytes for the wrapped mean, plus index-wrap and invalid-bank handoff checks (130,568 checks total). It does not execute the full floor generator or compare generated output to a ROM.

```sh
cmake -S projects/lufia2/upstream/Lufia2SNESRecomp/lib/lufia2-decomp -B build/lufia2-ancient-cave-rng -DLUFIA2_BUILD_TOOLS=OFF -DBUILD_TESTING=OFF
cmake --build build/lufia2-ancient-cave-rng --parallel 2 --target lufia2_decomp
cc -std=c11 -Wall -Wextra -Wpedantic -Werror -Iprojects/lufia2/upstream/Lufia2SNESRecomp/lib/lufia2-decomp/include projects/lufia2/tools/ancient_cave_random_test.c build/lufia2-ancient-cave-rng/liblufia2_decomp.a build/lufia2-ancient-cave-rng/liblufia2_resource_format.a -o build/ancient-cave-rng-test
build/ancient-cave-rng-test
```

## Reproducible scaled random-byte checks

`tools/random_scale_exhaustive_test.c` calls the pinned `$80:8299` implementation for every bound 1–255 and every possible input random byte 0–255 (65,280 combinations). A synthetic bus models the SNES 8×8 multiplier's high-byte result and verifies the returned value equals `floor(bound × byte / 256)`, the RNG index advances once, and the helper restores stack and M/X width state. It also checks that bound 100 with threshold 40 accepts 103 of 256 raw input bytes and bound 7 yields the battle recovery result 4 for 36 of 256 bytes. This verifies the decomp routine under the test bus; it does not verify SNES multiplier timing or the retail ROM RNG sequence.

```sh
cc -std=c11 -Wall -Wextra -Wpedantic -Werror -Iprojects/lufia2/upstream/Lufia2SNESRecomp/lib/lufia2-decomp/include projects/lufia2/tools/random_scale_exhaustive_test.c build/lufia2-ancient-cave-rng/liblufia2_decomp.a build/lufia2-ancient-cave-rng/liblufia2_resource_format.a -o build/lufia2-random-scale-exhaustive-test
build/lufia2-random-scale-exhaustive-test
```

## Reproducible aggregate C harness run

CTest registers no tests in the pinned decomp project. This runner compiles every `tools/*_test.c` plus `resource_codec_smoke.c` with strict warnings and runs each executable against the built decomp/resource-format libraries. The latest workspace run passed all 330 direct `*_test.c` harnesses, 13 dedicated runners, and the resource-codec smoke program (344 C programs total). The battle result-row harness executes the actual `$85:D94F` serializer and checks 30 WRAM-port writes; the text flag branch harness exhausts all 256 flag values in both states (512 cases). Python unittest discovery passes 55 tests, and the cached Linux-GL runtime build succeeds. These checks use synthetic tables, memory, or register models; they are not ROM-backed game tests.

```sh
cmake -S projects/lufia2/upstream/Lufia2SNESRecomp/lib/lufia2-decomp -B build/lufia2-decomp -DLUFIA2_BUILD_TOOLS=OFF -DBUILD_TESTING=OFF
cmake --build build/lufia2-decomp --parallel 2 --target lufia2_decomp
python3 projects/lufia2/tools/run_synthetic_c_harnesses.py
python3 -m unittest discover -s projects/lufia2/tools -p 'test_*.py' -v
```

## Conditional object-region matched path

`tools/event_chest_missing_object_service_test.c` runs the miss path with an immediate `$FF` and with two nonmatching records from a nonzero offset, checks the actual three-byte read stride, and verifies `$85:8415` handoff state. Its two focused cases use synthetic list data.

`tools/event_chest_matched_object_service_test.c` runs the actual conditional-object service, action/region header loaders and searches, condition selector/resolver, and `$80:D0BA` object-region updater against synthetic three-byte-list and event records. Six fixtures cover ordinary and extended selectors, each with its flag set and clear, plus two matches after prefixes of two records. Each verifies the selected coordinate/size pair, loaded header ID/position, child order, selected ID, cursor, DBR, stack, and actual object-attribute writes. Authored header/list values and rendered pixel parity are unverified.

Focused strict C11 run: 6 cases pass. The latest aggregate passes 244 direct C harnesses, 8 dedicated runners, and 1 resource-codec smoke program (253 total).

## Event object-region update path

`tools/field_event_object_region_update_test.c` calls the actual `$80:D0BA` update with no child stubs. It covers an empty region, a 1×1 `$02` region with the source 8×8 multiply model and synthetic tile/catalog data, and a third case with one active pending slot inside the region. The overlap case supplies a synthetic header-list entry and pending tile word; the real updater marks the slot, removes its tile/attributes, copies the region, restores the pending object, and clears mark bit `$01`. It completes at `$80:D111` and observes more attribute writes than the no-overlap case. The test also calls `Lufia2FieldRestoreObjectRegion` after corrupting working fields, checking position/DP, Source-X, width/height, flags, PB/DB, and stack restoration. Pending X/Y are adjacent bytes at `$7F:D046/$7F:D047` and are saved as one word. Authored records and rendered pixel parity remain unverified.

Focused strict C11 run: all 3 cases pass. The latest aggregate passes 244 direct C harnesses, 8 dedicated runners, and 1 resource-codec smoke program (253 total).

## Event object-region update path

`tools/field_event_object_region_update_test.c` calls the actual `$80:D0BA` update with no child stubs. It covers an empty region, a 1×1 `$02` region with the source 8×8 multiply model and synthetic tile/catalog data, and a third case with one active pending slot inside the region. The overlap case supplies a synthetic header-list entry and pending tile word; the real updater marks the slot, removes its tile/attributes, copies the region, restores the pending object, and clears mark bit `$01`. It completes at `$80:D111` and observes more attribute writes than the no-overlap case. The test also calls `Lufia2FieldRestoreObjectRegion` after corrupting working fields, checking position/DP, Source-X, width/height, flags, PB/DB, and stack restoration. Pending X/Y are adjacent bytes at `$7F:D046/$7F:D047` and are saved as one word. Authored records and rendered pixel parity remain unverified.

Focused strict C11 run: all 3 cases pass. The latest aggregate passes 244 direct C harnesses, 8 dedicated runners, and 1 resource-codec smoke program (253 total).

`tools/field_mark_region_objects_test.c` calls the actual region-marker helper directly. Two fixtures check half-open left/top versus right/bottom bounds, active-record gating, first/last pending slots, `$81` changed output, and the non-toroidal result of an 8-bit right-edge wrap. This isolates the marker; the full `$02` update path and authored records remain open.

## Reproducible Capsule growth arithmetic checks

`tools/capsule_stat_growth_test.c` calls the actual `$82:D31C` growth accumulator with a synthetic rate table. It compares all six stat rows, four form values, and levels 1–99 against the source-derived 16-bit reference formula, including the 16-level table groups and form-dependent shifts. It passes 9,504 assertions across 2,376 combinations. Table rates are synthetic; this does not establish the original Capsule stat curves.

```sh
cc -std=c11 -Wall -Wextra -Wpedantic -Werror -Iprojects/lufia2/upstream/Lufia2SNESRecomp/lib/lufia2-decomp/include projects/lufia2/tools/capsule_stat_growth_test.c build/lufia2-decomp/liblufia2_decomp.a build/lufia2-decomp/liblufia2_resource_format.a -o build/lufia2-capsule-growth-test
build/lufia2-capsule-growth-test
```

The current run passed all 9,504 assertions.

## Battle-result Capsule reward-loop integration

`tools/battle_capsule_reward_loop_test.c` runs the actual `Lufia2BattleResults` parent with empty synthetic party records and controlled service children. Four cases cover an active Capsule, the 9,999,999 experience cap, the `$0A7F=$FF` inactive gate, and a downed Capsule. In the active cases, the `$82:CD83` child returns carry clear twice and carry set on the third call, verifying the parent repeats level-up presentation twice, attempts `$82:CD1F` once after the loop, and emits the remaining-experience line once. The tested reward is synthetic; the level-up child’s carry outcomes are controlled, so this verifies parent sequencing and reward addition/clamping rather than the internals of level/stat calculation.

```sh
cc -std=c11 -Wall -Wextra -Wpedantic -Werror -Iprojects/lufia2/upstream/Lufia2SNESRecomp/lib/lufia2-decomp/include -Iprojects/lufia2/upstream/Lufia2SNESRecomp/lib/lufia2-decomp/src projects/lufia2/tools/battle_capsule_reward_loop_test.c build/lufia2-decomp/liblufia2_decomp.a build/lufia2-decomp/liblufia2_resource_format.a -o build/lufia2-battle-capsule-reward-loop-test
build/lufia2-battle-capsule-reward-loop-test
```

Focused run: four scenarios pass. The latest aggregate run passes 244 direct C harnesses, 7 dedicated runners, and one resource-codec smoke program (252 total).

## Reproducible Capsule level-threshold checks

`tools/capsule_experience_threshold_test.c` calls the source threshold builder and its step-growth child over a synthetic 24-bit memory bus, then exercises the experience-range and level-up routines. It checks 16 threshold levels under five synthetic growth-factor bytes, 50 range level/factor combinations, and four level-up branch cases (600 assertions), including the explicit level-98+ cap, 24-bit wrapping, the `$113E/$1141` pair, saved-level/experience/stat transfer on the carry-set path, and level/stack restoration. The fixture factors and WRAM values are synthetic; this validates source arithmetic and branch/dataflow only, not retail thresholds or gameplay.

```sh
cc -std=c11 -Wall -Wextra -Wpedantic -Werror -Iprojects/lufia2/upstream/Lufia2SNESRecomp/lib/lufia2-decomp/include -Iprojects/lufia2/upstream/Lufia2SNESRecomp/lib/lufia2-decomp/src projects/lufia2/tools/capsule_experience_threshold_test.c build/lufia2-decomp/liblufia2_decomp.a build/lufia2-decomp/liblufia2_resource_format.a -o build/lufia2-capsule-experience-threshold-test
build/lufia2-capsule-experience-threshold-test
```

The current focused run passed all 600 assertions. The latest full aggregate run passes 244 direct C test harnesses, 8 dedicated runners, and the resource-codec smoke executable (253 executables total).
