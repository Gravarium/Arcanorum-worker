# Battle encounter loading, turn queue, and outcome

## Source scope

This report maps a bounded set of native routines from the pinned decompilation:
- `lib/lufia2-decomp/src/battle/battle_encounter_generation.c`
- `lib/lufia2-decomp/src/battle/battle_encounter_loader.c`
- `lib/lufia2-decomp/src/battle/battle_turn_order.c`
- `lib/lufia2-decomp/src/battle/battle_actions.c`
- `lib/lufia2-decomp/src/battle/battle_outcome.c`
- `lib/lufia2-decomp/src/battle/battle_internal.h`

Pinned source revisions are listed in [SOURCE_BASIS.md](../SOURCE_BASIS.md). This is source-level mapping only; no original ROM is mounted in the workspace for a fresh trace or comparison.

## Confirmed from source

### Encounter generation and loading

- `Lufia2BattleGenerateEncounterRecord` is represented at $81:839F and requires 8-bit accumulator, 16-bit index, decimal mode off, direct page zero, and a bounded stack range before taking its native path. Otherwise it hands execution back to the generic executor.
- It reads four words from the encounter table at $81:BE93 using an index derived from a field byte, clears four working words, then selects/expands encounter groups and enemy entries through helper calls. Random child calls are routed to $80:8299. The generated structure is copied to the field encounter write area.
- The source declares a six-enemy bound and an encounter-width limit of $19. The helper adds an enemy only when adding that enemy's group width remains below the limit; the count and selected group slots are separately maintained.
- `Lufia2BattleLoadEncounter` at $81:81E6 first calls setup at $85:DE8E and copies the field battle-style byte to the battle-background field. It branches on the field battle-source byte: a source value that increments to zero takes the special-encounter loader; other nonzero sources perform an additional encounter-generation call before the field loader; zero calls the field loader directly.

### Turn queue

- Enemy queueing scans six enemy record pointers. A non-null record is queued only when its status has no bits in `BATTLE_STATUS_NO_TURN_MASK` ($2C).
- Capsule queueing checks the capsule record pointer and the same no-turn mask.
- Enemy and capsule priority use a 16-bit base priority plus a 16-bit priority bonus, then pass through a randomized priority helper. Enemy queue entries carry the enemy-side marker and slot bit; the capsule entry has its own actor marker.
- Party queueing iterates party slots until it reaches the party-count field. It publishes only records carrying `BATTLE_STATUS_TURN_SELECTED` ($10), reads the staged action for that slot, and uses base priority plus bonus. The source path shown here does not call the same randomized-priority helper for party entries.
- `Lufia2BattleExecuteTurns` at $81:890A walks three-byte queue records until the terminator, routes each staged action through original child routines, and exits early when a child signals carry. This routine also resets effect work and restores the layer-2 tilemap buffer around execution.

### Outcome check

- `Lufia2BattleCheckOutcome` at $85:940? snapshots statuses, then scans six party pointers and six enemy pointers. For non-null records it tests status bit $04.
- The scan maintains one byte for party-side elimination and one for enemy-side elimination. If neither side is eliminated, it returns with carry clear. When the enemy-side elimination byte remains set, the routine stores field battle result 0. Otherwise, when the party-side elimination byte remains set, it stores result 1 and clears status for each non-null party record. Those numeric values are recorded as source behavior; their UI/text interpretation is not inferred here.
- The source tests battle control bit $80 near the terminal branch. The full caller context and all other termination causes still need tracing.

## Inference and unknowns

- The encounter group shuffle and turn-priority helpers imply randomized encounter composition/order, but this report does not reconstruct the complete random distribution or RNG state consumption.
- Table names and field labels include some reconstructed/unknown naming. Exact table semantics should be corroborated against metadata, callers, and ROM bytes when available.
- The current source path does not by itself establish every battle start type, all scripted encounter cases, exact speed formula interpretation, target validity, status interactions, or battle result presentation.
- No battle run, replay, or ROM-to-source fixture was run in this workspace.

## Next bounded steps

1. Trace the concrete field and special encounter loaders into their source tables and record the produced battle-record layout.
2. Follow turn queue insertion/comparison to establish exact ordering and tie behavior, preserving 65816 widths and random call order.
3. Map action dispatch and status ticks as separate bounded reports, then connect caller flow to outcome handling.
