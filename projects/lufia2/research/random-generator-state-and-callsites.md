# Random generator state and call sites

This is a source-level audit of the main game generator and separate random-like paths. No raw ROM or runtime reference fixture is present in the checkout, so the exact sequence is not independently compared against the commercial ROM.

## Main 55-byte table generator

Source: `lib/lufia2-decomp/src/system/random.c`, WRAM definitions in `system/wram.h`.

- Table: 55 bytes at WRAM `$0521-$0557`; seed work byte `$0558`; next-table index `$0559`.
- Seed fill begins by copying the seed-work byte to table entry 54, setting a one-byte scratch value to 1, then running 55 rounds. Each round advances an 8-bit index by 21 modulo 55, computes the 8-bit difference `seed_work - scratch`, moves the old scratch byte into seed work and the selected table slot, and keeps the difference as the next scratch.
- In the normal binary-arithmetic path, the seed index therefore visits all 55 positions because 21 and 55 are coprime. The code also branches on decimal mode and uses BCD arithmetic helpers there; callers must preserve the CPU decimal flag context when reproducing this routine.
- After filling, the next index is set to 54 and the 55-byte table is refilled three times. Refill is in-place: entries 0–23 become old/current entry XOR entry 31 ahead; entries 24–54 become current entry XOR the already-refilled entry 24 behind.
- A draw increments the byte index. If it reaches 55, one refill occurs and index becomes 0. The output is the table byte at that index. Thus the first draw after seed initialization triggers another refill because initialization leaves index 54.
- The scaled-byte routine writes the low byte of A to SNES `$4202`, gets the next table byte, writes it to `$4203`, and returns the product's high byte from `$4217`. For a bound (n), the observed operation is `floor(n * random_byte / 256)`; it consumes one draw and yields 0 through (n-1) for (1 leq n leq 255). Since 256 is not generally divisible by n, this multiply-high mapping can have small bucket-count differences.
- The byte and scaled routines preserve status, X, Y, and DBR through their stack path and execute in 8-bit accumulator/index mode internally. This width handling is part of the call contract.
- `tools/random_scale_exhaustive_test.c` drives the pinned `$80:8299` helper for every bound 1–255 and input byte 0–255. All 65,280 synthetic cases matched `floor(bound × byte / 256)`, advanced the index once, and restored the stack and width state; the bound-100 / output-below-40 predicate accepted 103 of 256 raw bytes, and bound 7 produced result 4 for 36 of 256 raw bytes (the battle recovery comparison). The test models the multiplier high byte and does not check hardware timing or the original ROM stream.

### Boot seed evidence

In `system/boot.c`, the boot path guarded by the matching sound signature stores constant `$96` to `WRAM_RANDOM_SEED_WORK`, then calls the seed routine at `$80:82E7`. The source shows a fixed seed on that path. This does not establish that every boot variant reaches that branch. The save-file reader and writer also call `$80:82E7` with their record seed byte before the encrypted payload transform, as described below.

## Consumers of the main table

The call-site scan groups observed use by subsystem:

| Subsystem | Observed use |
| --- | --- |
| Actor and object scripts | Actor primary handlers draw random timers, direction/leader-relative movement, random jump checks, and random bytes; `object_vm.c` also calls the scaled generator. |
| Field | Area actor spawning calls scaled draws for cell and pixel offsets; field effects route to the scaled routine; text/actor visibility routes through a service that can generate encounters and calls the same generator. |
| World map | World-map sprite/visual placement uses scaled draws; `world_random_word.c` draws two bytes and passes the pair into a separate multiply helper. |
| Battle | Battle setup makes scaled draws for selected encounter sources; target resolution, turn priority, battle scripts and follow-up/action paths call the same table generator. The random-fraction helper consumes scaled draws with bounds 128, 128 and 4 before its assembly-like combination/multiply sequence. |
| Capsule monsters | Capsule skill learning uses scaled draws for its odds and skill-slot selection. |
| Ancient Cave | Cave helpers call the main random-byte routine, then use SNES Mode-7 multiplier registers to scale, select doubled indices or average two draws. Cave generation, connection choice, room objects, loot and object placement call these wrappers extensively. |

These caller groups identify where the sequence advances. They do not prove the semantic meaning of every random operand or every table-driven probability.

## Separate random-like battle register

`battle_drift.c` contains a separate 88-bit shift register beginning at `$122F`. Its routine shifts the register one bit, feeding the outgoing bit back at the far end, and returns a byte. The file uses this path for battle-party sprite drift/shake offsets. This storage and routine are separate from the 55-byte main random table. The mapped consumer is visual drift; this report does not treat it as the game's general combat RNG.

## Save-file encryption shares and reseeds the main generator

The save cipher is not an independent random stream. `Lufia2ReadGameFile` (`$80:914B`) reads the file's seed byte at offset 1 into `WRAM_RANDOM_SEED_WORK`, calls `Lufia2SeedRandom` (`$80:82E7`), then calls the main scaled routine `Lufia2RandomScale` (`$80:8299`) once for each payload byte at offsets `$0004..$07FF`, with A=`$FF` before each call. Its 16-bit Y cursor starts at 4 and stops at `$0800`, so that pass consumes exactly 2,044 bytes from the main table. The scaled output is then used in the inverse byte transform, and the decrypted payload is staged at `$7F:0000`.

`Lufia2WriteGameFile` (`$80:9184`) first calls `Lufia2RandomScale` with A=`$70` (the value remains from the save-file bank setup), stores the scaled result in the file seed byte at offset 1 and in `WRAM_RANDOM_SEED_WORK`, calls the same `Lufia2SeedRandom`, then calls `Lufia2RandomScale` with A=`$FF` for the 2,044 payload bytes at offsets `$0004..$07FF`. Therefore save and load both reseed and advance the shared 55-byte table/index; a save additionally consumes one main-table byte before reseeding, with the stored seed constrained by multiply-high scaling to `$00..$6F`. Each payload transform consumes one table byte and uses its scaled result. The resulting post-save/load random state is part of the save/load execution order, not a separate cipher-only state. File checksum work occurs outside this byte loop and does not add a main-table draw in these traced paths.

This finding is source-confirmed for the two recovered file routines. The pinned upstream `lib/lufia2-decomp/docs/DECOMP_STATUS.md` separately reports 34,447 original-ROM save/load runs comparing CPU state, all WRAM, SRAM, writes and reads, and describes the seed and encrypted transform paths. Those are historical upstream validation claims; their fixture and runner are not present in this workspace, so this continuation did not independently reproduce them. Higher-level save-menu reachability, host savestate treatment of the PRNG, and exact per-input ROM trace parity remain open here.

Save-menu reachability is now joined for preview construction. `Lufia2SaveBuildMenuSlots` calls the slot builder four times in order. Each slot builder calls `$80:905F` (`Lufia2SaveTestFileHighFlags`), which checks the raw SRAM header and does not decode a file. Carry set selects the `$7E:0000` preview pointer; carry clear calls `$80:914B` exactly once to decode that slot for preview fields. Normal construction therefore performs zero to four 2,044-draw seed/reseed passes. Its final PRNG state is the post-read state of the highest-index slot whose raw high flags are zero; if there is no such slot, preview construction leaves RNG state unchanged. `$80:9073` is the separate `Lufia2SaveCheckGameFile`, whose `$80:907F` child does decode before checking the decoded header, but `$82:F22B` does not call it. `Lufia2SaveOpenMenu` and `Lufia2SaveRunSelection` both call the four-slot builder. This is a source-level side effect; exact SRAM seed bytes and exact post-menu table contents remain unavailable.

## Direct C-source RNG helper inventory

A pinned-source search for direct C calls to `Lufia2RandomScale` finds these 12 call sites. Line numbers refer to the exact submodule revision in `SOURCE_BASIS.md`:

| Source location | Enclosing helper / observed role |
| --- | --- |
| `party/capsule.c:805` | `RandomBelow`, used by Capsule skill learning |
| `text/text_actor_visibility.c:49` | child bridge for native `$80:8299` |
| `battle/battle_script.c:447` | battle random-fraction construction |
| `battle/battle_script.c:1064` | selection-row shuffle choice |
| `battle/battle_script.c:1236` | battler-selection operation |
| `battle/battle_script.c:1675` | random-jump operation |
| `battle/battle_target_resolution.c:63` | target-mask resolution |
| `field/field_effects.c:676` | screen-effect child bridge for `$80:8299` |
| `field/field_area_spawn.c:24,29` | randomized cell and pixel coordinate components |
| `world/world_map.c:1074,1081` | world sprite-chain variation |

The source also has 10 direct calls to the C wrappers `Lufia2CallRandomScale` / `Lufia2CallRandomByte`: seven in `actor/actor_primary.c`, one in `actor/object_vm.c`, and two cave call paths (`cave/ancient_cave.c`, `cave/cave_random.c`). The wrappers model native calls and are not an independent RNG. Separately, many source functions pass literal child target `$80:8299` into call adapters; these indirect/native edges are not counted in the 12 direct C calls above. Therefore this inventory is reproducible and complete only for lexical direct calls to the two C helpers, not a complete native call graph or a semantic count of draws. The exact native-target references can be enumerated with `rg -n '0x808299u'` under the pinned `src` tree, but each result still needs caller-specific branch and operand analysis.

That broader exact-literal search currently returns 87 matching source lines across 34 C/header files. It is a line count, not a call count: it includes dispatch cases, target comparisons, shared adapter definitions, and call arguments. Among the concrete caller families visible in those results are save encryption, party/capsule growth and feeding, battle setup/effects/status/target application, field/world scene motion, card-table games, poker decisions, and board-game steps/results. This adds the minigame RNG consumers to the subsystem inventory. To reproduce the matching-line count from the repository root: `rg -n '0x808299u' projects/lufia2/upstream/Lufia2SNESRecomp/lib/lufia2-decomp/src --glob '*.[ch]' | wc -l`. Converting those lines to a complete list of actual native call edges requires resolving adapter arguments, generated/dynamic `site` values, branch conditions, and wrapper/case references; no claim of 87 executed calls is made.

The poker adapter family now has a six-site operand/branch map in the [poker report](poker-hand-evaluation-source-map.md): `$84:BDF9` uses a rank-derived bound; `$84:BE32/$84:BFAB` use the selected opponent profile value (initialized values 50/40/30); `$84:BE60/$84:BF88` use bound 100; and each site is branch-gated. All draws still advance this shared generator; the data-dependent route, not a separate poker RNG, controls how many occur.


Capsule skill learning now has a caller-bounded RNG trace in the [Capsule report](capsule-monster-data-growth-and-feeding.md): post-battle results skip the attempt for the source's negative `$0A7F` gate or a downed capsule; otherwise the first bound-8 draw continues only on result zero (32 of 256 byte values), and only then a bound-3 draw selects one of three slots. That second scaling has byte buckets 86/85/85. The selected slot may still fail its form availability, already-learned, or nonzero record-skill checks. The attempt consumes one or two main-RNG draws, and the final learn chance depends on unavailable ROM tables/flags.

The [card-table report](card-table-round-and-payout-source-map.md) records A bounds and gates for matched native sites: fixed 21/5/6/12/4/5/10 cases, selected-state bounds (`4 - selection`, attempt count, and `$84:DC55`'s helper-derived A), and two jackpot/bonus bounds loaded from bank-$84 tables `$F2F0/$F2FC`. `$84:DC55` has five direct callers: four run attribute helpers that can set A to 30 on timer expiry or preserve inherited A; the fifth runs the frame helper, which returns A=0 or 16 depending on repeat flag/timer state. Actual table values and full menu-session draw counts remain unresolved; each executed native call consumes one byte from the shared generator, including the zero-bound case.

Board-game loop counts now follow the counter width and termination flag. Initialization `$84:D765` stores 49 to M16 DP `$22`, then loops until its post-body decrement is negative: values 49 through 0 yield 50 bodies × bounds `[96,5,1,16,7]` = 250 draws. `ShuffleCells` similarly stores 24 and gets 25 swaps × two draws at bound 25 = 50; `ShuffleDrawOrder` stores 80 and gets 81 swaps × two draws at bound 25, then bounds 30 and 60. Because it calls `ShuffleCells` first, `ShuffleDrawOrder` consumes 214 draws on normal completion. Bound 1 returns zero but still advances the shared table. A child handoff/abort can stop these paths early. Complete session totals still depend on callers and later branches.

## Evidence classification and remaining gaps

- **Confirmed in pinned source:** table size and addresses; seed-fill and refill loops; byte index rollover; multiplier-based scaling; boot seed constant on one guarded path; subsystem caller families; the 12 direct C `Lufia2RandomScale` calls and 10 wrapper calls listed above; file save/load cipher reseeding, seed scaling, and 2,044-byte stream consumption; separate battle-drift register.
- **Not independently confirmed in this workspace:** exact seeded output sequence for a supplied input, boot coverage across variants, exact random consumer operand tables, distribution effects at every caller, and any indirect/native PRNG-state mutation outside the traced call paths. Historical upstream save/load comparisons are recorded above but were not rerun here.
- **Still open:** exhaustive semantic caller inventory for every branch in battle scripts and field effects; exact game-facing names for random outcomes; deterministic fixtures from the original ROM; comparison of an emulator trace against source execution.

## Sources

- `lib/lufia2-decomp/src/system/random.c`
- `lib/lufia2-decomp/src/system/boot.c`
- `lib/lufia2-decomp/src/system/save.c`
- `lib/lufia2-decomp/docs/DECOMP_STATUS.md` (historical verification report, not rerun here)
- `lib/lufia2-decomp/src/system/wram.h`
- `lib/lufia2-decomp/src/cave/cave_random.c`
- `lib/lufia2-decomp/src/cave/ancient_cave.c`
- `lib/lufia2-decomp/src/cave/cave_objects.c`
- `lib/lufia2-decomp/src/cave/cave_grid.c`
- `lib/lufia2-decomp/src/battle/battle_drift.c`
- `lib/lufia2-decomp/src/battle/battle_script.c`
- `lib/lufia2-decomp/src/battle/battle_turn_order.c`
- `lib/lufia2-decomp/src/battle/battle_target_resolution.c`
- `lib/lufia2-decomp/src/battle/battle_setup_internal.c`
- `lib/lufia2-decomp/src/field/field_area_spawn.c`
- `lib/lufia2-decomp/src/field/field_effects.c`
- `lib/lufia2-decomp/src/text/text_actor_visibility.c`
- `lib/lufia2-decomp/src/actor/actor_primary.c`
- `lib/lufia2-decomp/src/actor/object_vm.c`
- `lib/lufia2-decomp/src/world/world_map.c`
- `lib/lufia2-decomp/src/world/world_random_word.c`
- `lib/lufia2-decomp/src/party/capsule.c`
