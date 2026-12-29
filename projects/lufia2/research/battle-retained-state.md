# Battle state retained across encounters

**Evidence base:** pinned `Cellenseres/Lufia2Decomp` revision `91041650eadc44c80801a24eca026ecf43689590`; `src/battle/battle_encounter_state.c` and `src/core/cpu_ops.h`. Static source trace only.

## Character and capsule status normalization

`Lufia2BattleRetainPersistentStatuses` uses a 16-bit accumulator mask of `$FFFA` on seven character status words at `$0BBC + member * $BE`. The shared `OpTestBits` helper implements 65816 TSB/TRB-like behavior: it sets Z from the old value AND A, then for a clear operation writes `value & ~A`. With mask `$FFFA`, the result preserves only status bits 0 and 2 in each of those seven words. The battle header names bit 2 (`$04`) as `BATTLE_STATUS_DOWNED`; bit 0 is not named here. It then writes zero to the capsule status byte at `$10EE`.

This proves the exact source transformation: the code retains the downed bit and bit 0 while clearing the other bits in those seven words. It does not establish every caller and timing context.

## Saved battle submenu choices

The live submenu-choice records start at WRAM `$7E:1363`, with seven bytes per character. The packed saved records start at `$7F:F1BF`, with four bytes per character for seven entries (28 bytes total).

`Lufia2BattleLoadSavedSubmenuChoices` reads each packed entry and rebuilds live fields at offsets 0, 1, 2, 3, 4, 5 and 6. The packed first byte supplies two nibbles; the routine combines those nibbles with stored choice values using byte arithmetic. The store routine reverses that packing by subtracting live values, shifting one difference into the high nibble, ORing the other difference into the low nibble, and copying the remaining stored choice bytes. Exact UI meanings of these fields are not established by this routine alone.

## Remaining encounter writeback

`Lufia2BattleStoreRemainingEncounter` checks the raw field battle source byte. It skips writeback when the value is `1` or `$FF`; for all other byte values, it scans six enemy pointer slots. A non-null pointer is included when that enemy's status byte at record offset 15 does not have `BATTLE_STATUS_DOWNED` (`$04`) set. The routine collects that enemy record's byte at offset `$50` into a compact list and rotates corresponding bits from the enemy group-flags array into a flags byte. Unused slots are filled with `$FF`.

It then multiplies the field contact resource by the 10-byte row size and writes six compacted enemy bytes plus the flags byte into the field encounter record array. This is a source-visible persistence path for remaining encounter state. The meaning of status bit 2, byte `$50`, and the values of the source modes are not named by this path alone.

## Verified facts and limits

**Verified:** seven status words at stride `$BE`; `$FFFA` clear-mask semantics; capsule status zeroing; live/saved submenu record addresses and 7-byte/4-byte strides; packed-nibble load/store arithmetic; source-value skips `1` and `$FF`; six-enemy scan and downed-status/group fields; compact list and `$FF` padding; resource-indexed 10-byte field-row writeback.

**Unknown:** meaning of retained status bit 0; call order and reset/exit boundaries for every helper; UI semantics of every submenu byte; semantic names for battle source values, enemy group field `$50`, and retained bit 0; all resulting data values without ROM/runtime fixtures.

## Source locations

- `src/battle/battle_encounter_state.c`: `Lufia2BattleRetainPersistentStatuses`, submenu load/store, `Lufia2BattleStoreRemainingEncounter`.
- `src/core/cpu_ops.h`: `OpTestBits` mutation and Z-flag behavior.
- `src/battle/battle_internal.h`: `BATTLE_STATUS_DOWNED = $04`.
- `src/system/wram.h`: live and saved submenu addresses/counts.
- Source revision: `91041650eadc44c80801a24eca026ecf43689590`.
