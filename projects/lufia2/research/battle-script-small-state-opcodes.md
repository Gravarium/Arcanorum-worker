# Battle script small state opcodes `$5A–$5C`

## Source-derived contract

- `$5A` (`FADE_VALUE`, `$85:BFA5`) consumes one byte and stores it at `$7E:1262` (`WRAM_PALETTE_FADE`).
- `$5B` (`CLEAR_F8A5`, `$85:BFAE`) consumes no operand and stores the low byte of the CPU direct-page register D at `$7F:F8A5`.
- `$5C` (`ALTERNATE_ACTION`, `$85:BFB6`) consumes no operand and stores `$FF` at `$7F:FAB6` (`WRAM_BATTLE_ACTION_ALTERNATE`).

The source names do not establish player-facing meanings or downstream uses beyond these writes.

## Synthetic validation

The actual VM harness checks `$5A` with `$7D`, `$5B` with D=`$0000`, and `$5C` with a preloaded destination byte. It verifies the byte writes, operand cursor lengths, `$00` termination, and caller CPU-state restoration. These cases use a synthetic handler table and do not establish retail script occurrence or visible palette/action behavior.
