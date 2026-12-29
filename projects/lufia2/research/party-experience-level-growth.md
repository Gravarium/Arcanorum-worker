# Party experience curve and level-up growth

**Evidence base:** pinned `Cellenseres/Lufia2Decomp` revision `91041650eadc44c80801a24eca026ecf43689590`; `src/party/experience.c`, `level_up.c`, and `stat_growth.c`. Static source trace only. ROM-resident growth factors and member-specific start steps were not present for value-level calculations.

## Experience threshold calculation

`Lufia2PartyExperienceForLevel` at `$81:F9E9` takes member ID from direct-page `$09FA` and the level from `$09FE`. It selects the member's growth row in bank `$97`, with row size `$70`, and starts from the member's big-endian step word at `$97:B99E` plus two bytes per member.

For levels below `$62` (98), it accumulates a 32-bit step sum. The growth factor changes every eight levels. `PartyGrowStep` updates the 32-bit step with byte products through the SNES multiply registers, implementing a fixed-point growth recurrence from the member's table factor. The function converts the accumulated sum to a 24-bit experience threshold by taking the sum above its low byte and subtracting 10.

At level 98 or above, it writes experience `$98967F` (9,999,999) directly. The curve table values, exact threshold numbers per character, and valid member IDs cannot be recovered from this source alone.

## Level-up check and cap

`Lufia2PartyLevelUpCheck` at `$81:F979` reads the character record's level byte at offset `$0E`, calculates the corresponding requirement, compares the stored three-byte threshold and current 24-bit experience, and increments the level when the current threshold is met. It stops incrementing when the record level is `$63` (99). On a successful increment it calculates and writes the next level threshold.

The battle reward path calls `$81:F7CA`; the C reconstruction applies stat growth only when the check returns its level-up result. Experience threshold records are 24-bit values, matching the experience field at WRAM `$0A2A-$0A2C`.

## Stat gain per level

`Lufia2PartyStatGrowth` at `$81:F7ED` obtains the member level and uses the shared random helper `$80:8299` with limit 5 to fill stat-gain work bytes. The seventh gain work byte at index 5 is explicitly zeroed. Seven stat words and seven per-stat bound/work words are processed. Gains are limited so the resulting stat value does not exceed the corresponding bound plus gain; the routine then applies the adjusted target to the character record. If the record is already too far above the allowed target, the source enters a boundary at `$81:F87E`, so that condition is not silently treated as a normal clamp.

The exact seven stat meanings, random sequence values, bound values, table rows, and behavior at every boundary still require complete source/data and runtime fixtures.

## Verified facts and limits

**Verified:** 24-bit experience storage; 98 curve cap and 9,999,999 threshold; bank-`$97` growth-factor rows of size `$70`; member-specific start-step lookup; factor refresh every eight levels; 32-bit fixed-point accumulation; level byte offset `$0E`; level cap 99; level-up result gates stat growth; per-level gain calls use random limit 5; gain work array/boundary checks and explicit zero at index 5.

**Unknown:** all table payloads and numeric thresholds; correct table row mapping for each character; exact rounding behavior of every recurrence intermediate absent table inputs; semantic mapping of all seven stat slots and whether the bounds are base stats or current targets; level-up stat values for a concrete character/level; original-ROM equivalence.

## Source locations

- `src/party/experience.c`: `Lufia2PartyExperienceForLevel` and growth-step arithmetic.
- `src/party/level_up.c`: `Lufia2PartyLevelUpCheck`.
- `src/party/stat_growth.c`: `Lufia2PartyApplyLevel` and `Lufia2PartyStatGrowth`.
- Source revision: `91041650eadc44c80801a24eca026ecf43689590`.
