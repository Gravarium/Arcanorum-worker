# Battle script modifier clear opcodes `$58` and `$59`

## Source-derived contract

`$58` dispatches to `$85:BF97` and calls the party modifier reset at `$85:DA71`. `$59` dispatches to `$85:BF9E` and calls the enemy modifier reset at `$85:DA9C`. Both consume no operands. The party helper scans the five 16-bit pointer entries at `$7E:0A80..$0A88`; the enemy helper scans six entries at `$7E:0A6E..$0A78`. Null pointers are skipped. For each nonzero pointer, seven 16-bit words are zeroed at record offsets `$37,$39,$3B,$3D,$3F,$41,$43`. The helper restores the caller's data bank and returns through the VM clear-work wrapper; if the helper's CPU/stack precondition fails, the wrapper hands off at the helper's native continuation.

The code establishes pointer counts and field offsets, but does not define the gameplay meaning of each modifier word or prove authored opcode occurrence.

## Synthetic validation

The actual VM harness exercises both opcodes with nonzero records plus one null pointer per table. It verifies all seven words clear for each populated record, adjacent words at `$35` and `$45` remain unchanged, the following `$00` is consumed, and CPU/stack state is restored. The fixtures use synthetic pointer tables and records; retail data and gameplay effects remain unverified.
