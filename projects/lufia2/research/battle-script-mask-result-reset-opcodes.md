# Battle script mask, result, and reset opcodes

## Scope and evidence

This report maps no-operand mask, result-flag, clear, and state-reset handlers. Evidence is the pinned `battle_script.c` and current USA listing in the source basis. It distinguishes values loaded from battle state from immediate script bytes. No exact-ROM or runtime comparison was performed.

## No-operand handler map

| Opcode ID(s) | Handler | Script bytes | Source-derived state effect |
| --- | --- | ---: | --- |
| `$1D` | `CLEAR_ACTION_WORK` | 0 | Calls the action-work clear helper. A non-returning helper path is handed off by the VM; see the [handoff report](battle-script-internal-handoff-boundaries.md). |
| `$48` | `CLEAR_MESSAGE` | 0 | Calls the battle-message clear helper, with the same helper-return boundary. |
| `$4D` | `LIVING_MASK` | 0 | Computes the active-battler mask, intersects it with the existing byte at `$F450`, and writes the result back to `$F450`. |
| `$4F` | `END_FF` | 0 | Ends the VM with result byte `$FF`. |
| `$50` | `F450_MASK` | 0 | If the mask byte at `$0A5D` is not negative, writes `($F450 | $EF) & $0A5D` back to `$F450`. Otherwise it leaves `$F450` unchanged. |
| `$51` | `NORMAL_RESULT_FLAG` | 0 | If bit 0 of `$F45A` is clear, ORs `$02` into the battle result flags at action-work `+$82`; otherwise it returns without changing them. |
| `$52` | `RESULT_FLAG` | 0 | ORs `$04` into the same result-flag word. |
| `$58` | `CLEAR_PARTY_MODIFIERS` | 0 | Calls the party-modifier clear helper; a non-returned helper result is propagated to the VM handoff. |
| `$59` | `CLEAR_ENEMY_MODIFIERS` | 0 | Calls the enemy-modifier clear helper; a non-returned helper result is propagated to the VM handoff. |
| `$5B` | `CLEAR_F8A5` | 0 | Writes the low byte of the CPU direct-page register to `$7F:F8A5`. With the VM's usual direct-page value of zero this clears the byte; the C body itself writes TDC's value. |
| `$5C` | `ALTERNATE_ACTION` | 0 | Writes `$FF` to the alternate-action state byte. |

These handlers are state-driven: none of their values come from an operand after the opcode. The `CLEAR_*` names identify source routines, not a fully enumerated list of all fields they touch; detailed helper write sets belong in their subsystem reports.

## Mask formulas

- `$4D` calls `BattleActiveMask` using the current `$F450` byte and then ANDs the returned mask with the saved `$F450` value before writing it back.
- `$50` first tests `$0A5D`'s sign bit. If clear, it applies the literal byte formula `($F450 | $EF) & $0A5D`; if set, it performs no write.
- The [selection/record report](battle-script-selection-record-operands.md) covers the related `$32` selector-table operation. `$4D/$50` have no table-index operand themselves.

## Boundaries

- `$51`/`$52` write fixed flags into a shared word; their consumers and result-screen meanings are not inferred here.
- `$5B` clears only when the active direct-page register is zero. The normal VM context establishes that expectation, but other entry conditions need a CPU-state audit.
- `END_FF` returns from the VM; `WAIT_COUNTER` and helper handoffs remain separate control paths documented elsewhere.
- No authored battle scripts or raw ROM bytes were used to validate reachability or field values.

## Synthetic `$51/$52` flag cases

The VM harness runs the real `$85:B452` interpreter with `$51` twice and `$52` once. The result word is `$7F:F4D0` (`WRAM_BATTLE_ACTION_WORK + $82`); each fixture starts from `$0081`, preserving unrelated bits:

| Opcode | `$F45A` bit 0 | Result word after dispatch |
| --- | ---: | ---: |
| `$51` | clear | `$0083` |
| `$51` | set | `$0081` (no flag change) |
| `$52` | either | `$0085` |

All three streams have no operand and resume at the following end opcode. This confirms the branch and OR behavior in source with synthetic state; it does not identify downstream consumers or the player-facing meaning of bits `$02/$04`.

## Synthetic `$50` mask cases

The VM harness also exercises `$50` with both sign branches of `$0A5D`. With mask `$5F` (sign clear) and initial `$F450=$A5`, the source formula gives `($A5 | $EF) & $5F = $4F`. With mask `$80` (sign set) and initial `$F450=$35`, the handler leaves `$F450` unchanged. Both opcodes consume no operand and return through the following `$00`. This confirms the source arithmetic and sign gate with synthetic bytes; it does not identify which authored mask values occur or what each mask represents.
