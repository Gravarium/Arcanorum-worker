# Save record structure map

This map separates facts established by the pinned static C reconstruction from semantic meanings that still need confirmation. It is not a binary save-file dump.

## Outer SRAM slots

Source: `lib/lufia2-decomp/src/system/save.c` and `save_file_check.c`.

| Property | Verified shape |
|---|---|
| Slot count | 4; boot validation starts at index 3 and decrements through 0 |
| Slot span | `$0800` bytes (2048 bytes) |
| Slot offset | `file_index << 11`; offsets are `0000`, `0800`, `1000`, `1800` from the SRAM base |
| Header byte | offset `0`; invalid/empty handling masks with `$F0`, and clear writes `$F0` |
| Random seed | offset `1`; read before the payload transform |
| Outer checksum | 16-bit value at offsets `2–3`; computed from 16-bit words at offsets `4` through `$7FE`, initial sum `$6502` |
| Payload transform | read/write paths call the original bank-$80 random routine as a byte-stream key operation |

Offsets are relative to the selected SRAM slot. The SRAM-presence check compares the mirror separated by `$2000`. These facts describe the code path and address arithmetic; hardware/runtime edge cases remain untested here.

## Inner packed state record

Source: `src/system/save_state_pack.c`, `save_state_restore.c`, `save_party_pack.c`, `save_party_unpack.c`, and `save_capsule_record.c`.

The packer builds an inner record in WRAM beginning at `$7E:3BC8`. The declared data span is `$0435` bytes (`$3BC8–$3FFC`); a 16-bit inner checksum is written at `$7E:3FFD–$3FFE`. The pack/restore functions call the checksum routine with this record address and size.

| Packed component | Source-side evidence | Length/shape proved | Meaning limits |
|---|---|---|---|
| Initial and field header bytes | `PackSaveFieldState` copies 5 bytes via the party-record pointer, then 5 bytes from `$0A7B` | 10 bytes total | Exact per-byte names are not established by this routine alone |
| Field state buffer | `$0A8A`, enum `LUFIA2_SAVE_FIELD_STATE` | `$EA` = 234 bytes | Contents include the field state block, but every byte's meaning needs the memory map/callers |
| Packed item counts | `$7F:F080`, enum `LUFIA2_SAVE_PACKED_ITEM_COUNTS` | `$100` = 256 bytes | Stored as a separate span; full item-ID/count interpretation is not established here |
| Character records | Seven source bases `$0BAD + n*$BE`, each passed through party pack/unpack | Seven records, source stride `$BE` | The packer explicitly handles vitals, 24-bit experience, equipment/modifier bytes, level/status, base-stat bonuses and 6-bit fields |
| Capsule record | Source at `$119D`, dedicated pack/unpack routine | Dedicated packed record; field groups use low three bits plus carried high bits, with word fields at offsets `$2D–$3A` | Exact semantic names for every packed field remain separate work |
| Capsule saved tail | `WRAM_CAPSULE_SAVED_STATS` | `$3F` = 63 bytes | Memory map resolves this as 7 × (5 stat increments + 1 level + 3 experience) in contiguous spans |
| Battle submenu choice tail | `WRAM_BATTLE_SAVED_SUBMENU_CHOICES` | `$1C` = 28 bytes, 7 four-byte records | In-memory choice records are seven bytes each; the saved representation is compacted |

The source record cursor and exact composition can be followed in `Lufia2SavePackState`. The packer writes a record checksum after these components; restore recomputes and compares the checksum before rebuilding state.

## Character record fields established by the packer

Within each source character record, the pack/unpack code explicitly touches:

- level at offset `$0E`;
- status at `$0F`;
- HP and MP low bytes at `$11` and `$13`, with high bits handled by packed high-pair logic;
- experience at `$5F–$61` (three bytes);
- equipment and modifier ranges beginning at `$66`;
- saved auxiliary bytes at `$94–$95`;
- six-bit field block `$96–$B9`;
- remaining tail through `$BD`.

These addresses come from paired pack/unpack code. “Touched by serialization” does not by itself identify game-facing names for every field or prove every call-context invariant.

## Restore ordering

`Lufia2SaveRestoreState` first recomputes the inner record checksum. If it differs from the stored checksum, it returns through the failure branch without running the unpack path. On a matching checksum it restores field state and packed counts, unpacks all seven character records, restores capsule data and submenu choices, then invokes follow-up party/character services and checksum-related checks.

This establishes the high-level source order. It does not establish that every service, event flag or hardware-dependent state is fully understood.

## Open work

- Match the inner record offsets to a complete annotated field table and prove the cursor position after each packer child.
- Validate outer and inner checksum spans with an authorized exact ROM and controlled save fixtures.
- Identify reserved bytes, header-bit meanings, seed behavior and all regional/version differences.
- Confirm actual save-menu caller flows for load, overwrite, clear, and invalid-file recovery.
- Verify that all capsule and active-party state survives a save/load round trip.

No ROM, SRAM image or save data is included in this report.
