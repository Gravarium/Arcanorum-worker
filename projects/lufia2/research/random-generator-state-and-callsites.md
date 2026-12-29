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

### Boot seed evidence

In `system/boot.c`, the boot path guarded by the matching sound signature stores constant `$96` to `WRAM_RANDOM_SEED_WORK`, then calls the seed routine at `$80:82E7`. The source shows a fixed seed on that path. This does not establish that every boot variant or later mode always reaches the same branch; no other direct call to `Lufia2SeedRandom` appears in the source search performed for this report.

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

## Save-file encryption seed is separate

`system/save.c` also writes a byte to `WRAM_RANDOM_SEED_WORK` while reading or writing a selected SRAM file. That value participates in the save-file byte-stream transform. It is not evidence that the game PRNG table is reseeded at save/load; the main generator table/index and the save cipher's work byte are distinct state paths despite sharing the named work address at different call times.

## Evidence classification and remaining gaps

- **Confirmed in pinned source:** table size and addresses; seed-fill and refill loops; byte index rollover; multiplier-based scaling; boot seed constant on one guarded path; caller families; separate battle-drift register.
- **Not confirmed against original ROM/runtime:** actual seeded output sequence, boot coverage across variants, exact random consumer operand tables, distribution effects at every caller, and whether save/load or gameplay initialization modifies PRNG state through any indirect/native path not found by the call-site search.
- **Still open:** exhaustive semantic caller inventory for every branch in battle scripts and field effects; exact game-facing names for random outcomes; deterministic fixtures from the original ROM; comparison of an emulator trace against source execution.

## Sources

- `lib/lufia2-decomp/src/system/random.c`
- `lib/lufia2-decomp/src/system/boot.c`
- `lib/lufia2-decomp/src/system/save.c`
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
