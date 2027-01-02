# Battle opcode table: USA listing and handler join

## Scope and evidence

The pinned USA assembly listing has an indexed jump at `$85:B478` through `$85:B483`. The 93 little-endian words at `$85:B483..$85:B53C` are present as `db` rows in `recomp/program/usa.asm`. The inventory tool reads those rows, joins their 16-bit targets to `BattleOpcodeHandler` in the pinned C source, checks for a C `switch` case, and decodes unlabelled target addresses from the assembled code-only listing.

This establishes an exact table-to-listing mapping within the checked-in source snapshot. It does not independently compare the listing bytes to an uploaded USA ROM file. The assembled image fills non-code domains with zero; it is used only to decode these table targets and is not playable game data.

## Reproducible inventory

Run from the archive root:

```sh
python projects/lufia2/tools/battle_opcode_table_inventory.py
```

The same tool accepts `--json` for machine-readable output. The generated mapping below is from that tool.

Focused regression check:

```sh
python -m unittest discover -s projects/lufia2/tools -p 'test_battle_opcode_table_inventory.py' -v
```

This verifies the entry/target counts, the eight exact BRK routes, the five handler IDs missing source comments, and agreement for every ID that is already annotated in C.

Table `85:B483`: 93 opcodes, 90 unique targets; 85 entries with C switch cases, 0 named handler entries without a C case, 8 original-BRK entries, 0 unmatched entries.

| ID | Target | Route | Handler / target opcode |
| --- | --- | --- | --- |
| `$00` | `$85:B473` | C case | `BATTLE_OP_END` |
| `$01` | `$85:B53D` | C case | `BATTLE_OP_DISPATCH_ACTION` |
| `$02` | `$85:B550` | original BRK | `BRK` |
| `$03` | `$85:B551` | C case | `BATTLE_OP_JUMP` |
| `$04` | `$85:B560` | C case | `BATTLE_OP_JUMP_IF_F42E` |
| `$05` | `$85:B582` | C case | `BATTLE_OP_RANDOM_JUMP` |
| `$06` | `$85:B598` | C case | `BATTLE_OP_JUMP_IF_EQUAL` |
| `$07` | `$85:B5AD` | C case | `BATTLE_OP_JUMP_IF_NOT_EQUAL` |
| `$08` | `$85:B5C2` | C case | `BATTLE_OP_JUMP_IF_GREATER` |
| `$09` | `$85:B5E7` | C case | `BATTLE_OP_JUMP_IF_LESS` |
| `$0A` | `$85:B60A` | C case | `BATTLE_OP_JUMP_IF_GREATER_EQUAL` |
| `$0B` | `$85:B62D` | C case | `BATTLE_OP_JUMP_IF_LESS_EQUAL` |
| `$0C` | `$85:B670` | C case | `BATTLE_OP_SET` |
| `$0D` | `$85:B67C` | C case | `BATTLE_OP_ADD` |
| `$0E` | `$85:B698` | C case | `BATTLE_OP_SUBTRACT` |
| `$0F` | `$85:B6B7` | C case | `BATTLE_OP_MULTIPLY` |
| `$10` | `$85:B6D2` | C case | `BATTLE_OP_DIVIDE` |
| `$11` | `$85:B73B` | C case | `BATTLE_OP_RANDOM_SCALE` |
| `$12` | `$85:B753` | C case | `BATTLE_OP_LONG_DIVIDE` |
| `$13` | `$85:B77B` | C case | `BATTLE_OP_AVERAGE_TARGET_STAT` |
| `$14` | `$85:B7A8` | C case | `BATTLE_OP_WRITE_TARGET_STAT` |
| `$15` | `$85:B7CF` | C case | `BATTLE_OP_AVERAGE_LOCAL_STAT` |
| `$16` | `$85:B849` | C case | `BATTLE_OP_AND` |
| `$17` | `$85:B864` | C case | `BATTLE_OP_OR` |
| `$18` | `$85:B87F` | C case | `BATTLE_OP_XOR` |
| `$19` | `$85:B89A` | C case | `BATTLE_OP_ABS` |
| `$1A` | `$85:B8B4` | C case | `BATTLE_OP_NEGATE` |
| `$1B` | `$85:B8CC` | C case | `BATTLE_OP_SIGN` |
| `$1C` | `$85:B8EB` | C case | `BATTLE_OP_LEADER_ID` |
| `$1D` | `$85:B904` | C case | `BATTLE_OP_CLEAR_ACTION_WORK` |
| `$1E` | `$85:B90B` | C case | `BATTLE_OP_STATUS_MESSAGE` |
| `$1F` | `$85:B91F` | C case | `BATTLE_OP_SET_F45C` |
| `$20` | `$85:B92C` | C case | `BATTLE_OP_SET_F45E` |
| `$21` | `$85:B93D` | C case | `BATTLE_OP_MOVE_SETUP` |
| `$22` | `$85:B96E` | C case | `BATTLE_OP_MOVE_BY_STATS` |
| `$23` | `$85:B9B8` | C case | `BATTLE_OP_STEP_SETUP` |
| `$24` | `$85:B9DA` | C case | `BATTLE_OP_RECORD_WORD_BYTE` |
| `$25` | `$85:BA02` | C case | `BATTLE_OP_RECORD_BYTE_CLEAR` |
| `$26` | `$85:BA28` | C case | `BATTLE_OP_RECORD_BYTE_26` |
| `$27` | `$85:BA47` | C case | `BATTLE_OP_RECORD_BYTE_27` |
| `$28` | `$85:BA64` | C case | `BATTLE_OP_ACTION_1` |
| `$29` | `$85:BA81` | C case | `BATTLE_OP_ACTION_4` |
| `$2A` | `$85:BA8A` | C case | `BATTLE_OP_ACTION_6` |
| `$2B` | `$85:BA93` | C case | `BATTLE_OP_ACTION_3` |
| `$2C` | `$85:BAA6` | C case | `BATTLE_OP_SPELL_ACTION` |
| `$2D` | `$85:BB15` | C case | `BATTLE_OP_SUMMON_ENEMY` |
| `$2E` | `$85:BB46` | C case | `BATTLE_OP_ACTION_13` |
| `$2F` | `$85:BB4F` | C case | `BATTLE_OP_PARTY_FLAG_COUNT` |
| `$30` | `$85:BB7E` | C case | `BATTLE_OP_SIDE_LEADER` |
| `$31` | `$85:BBA1` | original BRK | `BRK` |
| `$32` | `$85:BBA2` | C case | `BATTLE_OP_SELECT_BATTLERS` |
| `$33` | `$85:BCCD` | original BRK | `BRK` |
| `$34` | `$85:BCCE` | original BRK | `BRK` |
| `$35` | `$85:BCCF` | C case | `BATTLE_OP_SET_0A62` |
| `$36` | `$85:BCD8` | C case | `BATTLE_OP_SET_0A62_IF_F42E` |
| `$37` | `$85:BCED` | C case | `BATTLE_OP_JUMP_BACK` |
| `$38` | `$85:BD2B` | original BRK | `BRK` |
| `$39` | `$85:BD2B` | original BRK | `BRK` |
| `$3A` | `$85:BD2B` | original BRK | `BRK` |
| `$3B` | `$85:BD2B` | original BRK | `BRK` |
| `$3C` | `$85:BD2C` | C case | `BATTLE_OP_EXTEND_JUMP` |
| `$3D` | `$85:BD54` | C case | `BATTLE_OP_PLAY_EFFECT` |
| `$3E` | `$85:BD5E` | C case | `BATTLE_OP_ACTION_11` |
| `$3F` | `$85:B652` | C case | `BATTLE_OP_JUMP_IF_CAPSULE_ABILITY` |
| `$40` | `$85:B8F7` | C case | `BATTLE_OP_CAPSULE_ABILITIES` |
| `$41` | `$85:BD6E` | C case | `BATTLE_OP_ACTION_12` |
| `$42` | `$85:BD77` | C case | `BATTLE_OP_CALL` |
| `$43` | `$85:BDB2` | C case | `BATTLE_OP_RETURN` |
| `$44` | `$85:BDCB` | C case | `BATTLE_OP_WRITE_PARTY_BYTE` |
| `$45` | `$85:BDDA` | C case | `BATTLE_OP_READ_PARTY_BYTE` |
| `$46` | `$85:BDF3` | C case | `BATTLE_OP_JUMP_IF_PARTY_BYTE_ZERO` |
| `$47` | `$85:BE06` | C case | `BATTLE_OP_DISPLAY_MESSAGE` |
| `$48` | `$85:BE13` | C case | `BATTLE_OP_CLEAR_MESSAGE` |
| `$49` | `$85:BE1A` | C case | `BATTLE_OP_WAIT_COUNTER` |
| `$4A` | `$85:BE2B` | C case | `BATTLE_OP_REPEAT_FRAMES` |
| `$4B` | `$85:BE43` | C case | `BATTLE_OP_SHOW_POPUPS` |
| `$4C` | `$85:BE4C` | C case | `BATTLE_OP_SHOW_POPUPS_MODE` |
| `$4D` | `$85:BE56` | C case | `BATTLE_OP_LIVING_MASK` |
| `$4E` | `$85:B81C` | C case | `BATTLE_OP_AVERAGE_ACTOR_STAT` |
| `$4F` | `$85:B476` | C case | `BATTLE_OP_END_FF` |
| `$50` | `$85:BE68` | C case | `BATTLE_OP_F450_MASK` |
| `$51` | `$85:BE7D` | C case | `BATTLE_OP_NORMAL_RESULT_FLAG` |
| `$52` | `$85:BE96` | C case | `BATTLE_OP_RESULT_FLAG` |
| `$53` | `$85:BEBF` | C case | `BATTLE_OP_ACTION_9` |
| `$54` | `$85:BEDA` | C case | `BATTLE_OP_ACTION_25` |
| `$55` | `$85:B71D` | C case | `BATTLE_OP_UNSIGNED_DIVIDE` |
| `$56` | `$85:BE22` | C case | `BATTLE_OP_SET_TIMER` |
| `$57` | `$85:BEF5` | C case | `BATTLE_OP_SCALE_ACTION` |
| `$58` | `$85:BF97` | C case | `BATTLE_OP_CLEAR_PARTY_MODIFIERS` |
| `$59` | `$85:BF9E` | C case | `BATTLE_OP_CLEAR_ENEMY_MODIFIERS` |
| `$5A` | `$85:BFA5` | C case | `BATTLE_OP_FADE_VALUE` |
| `$5B` | `$85:BFAE` | C case | `BATTLE_OP_CLEAR_F8A5` |
| `$5C` | `$85:BFB6` | C case | `BATTLE_OP_ALTERNATE_ACTION` |
