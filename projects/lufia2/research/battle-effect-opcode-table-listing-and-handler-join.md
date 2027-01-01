# Battle-effect opcode table from the USA listing

## Table and dispatch path

The battle-effect engine has separate script-slot and actor-slot command loops. `EffectPrepareCommand` reads a command byte from the current 24-bit stream cursor, advances the cursor, doubles the byte in 16-bit A, and moves the result to X. The script path masks A to `$00FF` before doubling; the actor path starts from its slot-derived low-byte state. Both paths use `JSR ($8C5C,X)` in bank `$81`, so the indexed word table at `$81:8C5C` has 256 candidate opcode entries. The command engine's dispatch helper reads the selected little-endian word and treats it as a bank-$81 target.

The checked-in USA assembly listing includes the table bytes. `tools/battle_effect_opcode_table_inventory.py` assembles that listing using the pinned `scripts/program_listing.py`, reads all 256 table words, and joins destination addresses to `lib/lufia2-decomp/metadata/functions.toml`. Current results:

- 256 opcode entries and 136 distinct destinations.
- 99 entries point to `$81:8C5A`; its assembled listing bytes are `$80 $FE`, a self-branch (`BRA` with relative operand `$FE`), so these entries enter the same fallback loop.
- 157 entries point elsewhere. They cover 135 distinct non-fallback destinations; 125 join to named function metadata and 10 do not.
- Opcode `$70` targets `$81:9E13`, `Lufia2BattleEffectSendSoundCommand`.
- Across the 136 unique destinations, the assembled listing begins 9 at `$00` (`BRK`), 2 at `$80 $FE` (`BRA -2` self-branch: the default `$81:8C5A` and `$81:A1CA`), and the remaining 125 join to named function metadata. This classifies the checked-in listing bytes only; it is not an independent ROM-byte comparison.

## `$70` sound command contract

The command loop consumes the opcode byte before dispatch. At `$81:9E13`, the sound handler reads the next byte through the effect stream pointer in direct page `$C3..$C5`, calls `$80:953B`, preserves Y across that child, increments the 24-bit stream pointer by one, and returns at `$81:9E21`. Therefore a command byte `$70` consumes a following sound-value byte. The shared sender writes values below `$8F` to `$2140` and requests driver mode 4 on `$2142/$2143`; values `$8F..$FF` bypass that port send. Pointer advancement still happens after the wrapper call.

This establishes a listing-derived dispatch ID and the handler's source-level operand contract. It does not show that any authored effect stream contains `$70`, identify which sound values occur, or verify the table against a separately mounted retail ROM. The 10 destinations without function metadata all fall in type-0 `code (omitted)` runs in `lufia2_game_data_layout.h`: nine are in run 220 (`$81:8E92..$81:A25E`; those targets span `$81:9663..$81:A1CA`), and `$81:A263` is in run 222. Separately, assembling the checked-in USA listing yields `00` as the first byte at nine of those targets (`$81:9663`, `$81:96C5`, `$81:976A`, `$81:97D7`, `$81:9998`, `$81:A129`, `$81:A1C8`, `$81:A1C9`, `$81:A263`), which encodes a 65816 `BRK`; `$81:A1CA` begins `80 FE`, a self-branch. This is a fact about the checked-in listing and its generated manifest, not an independent comparison with the retail ROM. It also does not establish that any authored effect stream reaches those destinations. Their higher-level semantics and runtime reachability remain unresolved. Cross-checking `research/native-coverage-inventory.md` shows that the nine BRK-start addresses are exactly the nine LLE-only entry addresses that lack function metadata in the generated native manifest; the remaining unjoined effect target, `$81:A1CA`, is the self-branch and is not in that unmatched-BRK set. This is an address-set equality between two generated/listing inventories, not evidence that those opcodes are used or that the retail ROM contains the same bytes.

## Unjoined target-to-opcode mapping

The table targets below are listing-derived. This maps opcode IDs to destinations but does not prove that authored effect streams contain those IDs.

| Target | Effect opcode IDs | Assembled listing entry bytes |
| --- | --- | --- |
| `$81:9663` | `$24–$26` | `00 C2` |
| `$81:96C5` | `$29–$2B` | `00 5A` |
| `$81:976A` | `$32` | `00 A7` |
| `$81:97D7` | `$35`, `$40–$4F` | `00 A9` |
| `$81:9998` | `$58` | `00 A7` |
| `$81:A129` | `$86` | `00 A9` |
| `$81:A1C8` | `$8A` | `00 00` |
| `$81:A1C9` | `$8B` | `00 80` |
| `$81:A1CA` | `$8C–$8D` | `80 FE` |
| `$81:A263` | `$92–$93` | `00 A9` |

## Reproduce

From the archive root:

```sh
python3 projects/lufia2/tools/battle_effect_opcode_table_inventory.py
python3 -m unittest discover -s projects/lufia2/tools -p 'test_battle_effect_opcode_table_inventory.py' -v
```

The fixture test verifies little-endian LoROM table extraction; the listing test checks the 256-row count, fallback count, unique-target count, and `$70` → `$81:9E13` function join.
