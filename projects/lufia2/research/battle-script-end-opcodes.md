# Battle script end opcodes `$00` and `$4F`

## Source behavior

Both IDs dispatch to the shared end case and return from the battle-script VM at `$85:B482` after restoring the saved index registers, accumulator, status, and data bank. Neither opcode reads an operand. Both write `$0A5B` (`BATTLE_SCRIPT_RESULT`) before returning:

- `$00` (`END`, handler `$85:B473`) transfers the CPU direct-page register D into the 8-bit accumulator and stores its low byte.
- `$4F` (`END_FF`, handler `$85:B476`) loads `$FF` into the 8-bit accumulator and stores it.

This is a VM return/result-byte distinction. The report does not assign a gameplay meaning to the result byte or infer which form authored scripts use.

## Synthetic validation

The actual VM harness dispatches `$4F` from a one-byte script and checks result `$FF`, cursor advance by one byte, return PC `$85:B482`, and CPU state restoration. Existing script fixtures terminate with `$00`; their zero direct-page setup leaves the result byte zero. These tests use synthetic handler-table words and context only. Retail table data and authored occurrence remain unverified.
