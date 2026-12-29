# Shared RNG: seed, refill, and scaled draws

**Evidence base:** pinned `Cellenseres/Lufia2Decomp` revision `91041650eadc44c80801a24eca026ecf43689590`; main recomp checkout `Cellenseres/Lufia2SNESRecomp` at `8c0c315d036ce38f48c18c1c766c78c7082e180b`. This is a static trace of the common RNG service, not a seed-by-seed ROM comparison.

## WRAM state

- 55-byte table: `$7E:0521–$7E:0557` (`WRAM_RANDOM_TABLE_COUNT=55`).
- Seed work byte: `$7E:0558`.
- Next table index: `$7E:0559`.

The state is global shared WRAM. Any caller advances the same index, so adding or removing a random call in one subsystem changes later outcomes in other systems.

## Boot seed path

In the traced boot routine, the startup branch that matches the sound signature loads constant `$96` into the seed work byte and calls `$80:82E7`. The branch that does not match that signature does not call the seed routine in this boot block; the alternate branch's RNG initialization remains to be traced.

The seed routine fills the 55-byte table by:
1. writing the initial seed to table entry 54 and setting a scratch byte to 1;
2. running 55 iterations, advancing a table index by 21 modulo 55;
3. subtracting scratch from the current seed byte (8-bit wrap, or decimal arithmetic when the CPU decimal flag is set), then moving the old scratch into both the seed-work byte and selected table entry;
4. storing next index 54 and running three lagged-XOR refills.

Because 21 is coprime to 55, the 55 stepped indices visit every table slot once. The seed state is byte-sized; subtraction and index arithmetic preserve the routine's 8-bit behavior.

## Refill and draw

Refill performs a 55-byte lagged XOR:
- for indices 0–23, new[i] = old[i] XOR old[i+31];
- for indices 24–54, new[i] = old[i] XOR new[i−24] (the implementation reads the table slot already rewritten in this pass).

The next index increments modulo 55. When incrementing 54 produces 55, the routine refills and resets the index to 0; therefore after seeding the first draw also performs a refill before reading table byte 0.

`$80:82C7` returns the next table byte. `$80:8299` scales that byte: it multiplies the 8-bit caller limit A by the random byte using the SNES 8×8 multiply registers and returns the product's high byte. For nonzero A, the result lies in `0..A−1`; mathematically it is `floor(A × random_byte / 256)`, so limits that do not divide 256 have the usual finite-byte uneven bucket counts.

## Cross-system implications

- One `RandomByte` or `RandomScale` call consumes one byte from the shared table. A refill occurs on every 55th index wrap.
- The battle turn-priority helper uses two random fractions, each assembled from three `RandomScale` calls (limits 128, 128 and 4), for six scaled draws per randomized enemy/capsule priority. See `research/battle-turn-order.md`.
- Ancient Cave floor entry burns a variable 1–32 shared draws based on a direct-page value, before generation work. See `research/ancient-cave-lifecycle-generation.md`.
- All other systems using `$80:8299` or `$80:82C7` share this state. Their complete cross-system call order is not yet enumerated.

## Verified and open

**Verified:** table size and WRAM addresses; 21-step seed index over 55 slots; 8-bit/decimal-aware seed subtraction; three seed-time XOR refills; lag values 31 and 24; first draw wrap behavior; scaled draw uses the multiply high byte.

**Open:** alternate boot branch seeding; where/when the seed routine is called after resets or save loads; whether title/menu/field/battle use additional reseeding; exact initial seed source in other regions; and a complete call-order/call-count inventory. Reproducible concrete sequences require fixtures for initial WRAM state and execution order.

## Source locations

- `src/system/random.c`: seed fill, XOR refill, byte draw, scaled draw.
- `src/system/wram.h`: table, seed and next-index addresses.
- `src/system/boot.c`: constant seed and conditional boot call.
- `src/battle/battle_script.c`, `battle_turn_priority.c`: composite random-fraction use.
- `src/cave/ancient_cave.c`, `cave_random.c`: Ancient Cave draw usage.
