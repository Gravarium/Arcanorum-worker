# Game save files, SRAM, and host savestates

Source inspected at root revision `8c0c315d036ce38f48c18c1c766c78c7082e180b`, including `lib/lufia2-decomp/src/system/save.c`, `save_file_check.c`, `src/main.c`, `src/lufia2_game_info.c`, and the decomp status/metadata.

## Original game save format path

- The reconstructed game uses an 8 KiB SRAM backing store. The save-file address helper maps one of four game file indices to a 2 KiB slot; the decomp status describes the complete slot size and the routines that read/write it.
- `$80:9099` loads a game file and preserves the original success/error carry behavior. It dispatches the SRAM reader at `$80:914B`, decrypts slot offsets `$0004..$07FF` into matching offsets in WRAM `$7E:3800` and copies slot header byte `$00` to buffer offset `$00` (the read routine does not copy offsets `$0001..$0003`), then follows the original menu/party load children.
- `$80:90C9` saves through packing children at `$8E:BA0D` and `$85:C954`, then the writer at `$80:9184`.
- The slot reader/writer use the original random stream and a seed byte in the SRAM record. The checksum helper at `$80:90FC` sums 16-bit words from record offset 4 up to offset `$800), starting with `$6502`; the checksum is written at offset 2. The record's first byte is finalized with the low nibble of the global SRAM flag byte. Preserve widths, carry/decimal mode, call frames, and the original random calls when changing any of this code.
- Save validation at `$80:9037` checks all four files, clears invalid files, and returns/records the original four-bit validity result. The save-menu clear path at `$80:911C` clears the selected record and writes its `$F0` marker. The decomp metadata labels `$7E:3800` as a phase-reused 2 KiB buffer; it is not dedicated exclusively to save data.

## Save payload pack/unpack structure

The state packer at `$85:C954` and restore path at `$85:C669` are reciprocal over the save payload tail. Both use a working buffer beginning at WRAM `$7E:3BC8`; the declared copied payload length is `$0435` bytes, ending immediately before the stored checksum at `$7E:3FFD`. The current evidence establishes these components and call order:

- Before per-character packing, the state path copies two five-byte blocks, then 234 bytes from field state `$7E:0A8A` (indices `$00..$E9`), then 256 packed item-count bytes from `$7F:F080` (indices `$00..$FF`). Together these sequential copies emit 500 bytes. The two five-byte blocks are source-address facts; their complete semantic labels remain unresolved.
- Seven party input records are visited in order at WRAM `$7E:0BAD`, `$7E:0C6B`, `$7E:0D29`, `$7E:0DE7`, `$7E:0EA5`, `$7E:0F63`, and `$7E:1021` (stride `$BE`). The packer and unpacker process each via the paired party-record routines.
- In each party input record, the routines preserve selected HP/MP and experience bytes, 16 alternating equipment/modifier bytes in offsets `$66..$84`, two saved bytes at `$94..$95`, and the tail `$BA..$BC`. Thirty-six six-bit fields at `$96..$B9` are packed four per three output bytes. On restore, encoded `$3F` expands to `$FF`. Level, stat data, selected high bits of vitals/modifiers, and status are separately bit-packed through three stat-bit planes and high-pair bytes. The stat children are part of the call contract, so exact byte ownership must retain original 8/16-bit width and carry behavior.
- The capsule record is packed after all seven party records. Its routine copies header bytes at offsets `$06..$07`, packs seven form fields from `$1E..$24`, and copies the word-field bytes in `$2D..$3A`, carrying high bits through a separate bit accumulator. Two raw save tails follow: 63 bytes of capsule saved stats from `$7F:F180` and 28 battle submenu-choice bytes from `$7F:F1BF`.

### Output-cursor arithmetic and unresolved 36-byte span

The explicit output writes in the party routine account for 61 bytes per input record: 23 selected vitals/experience/equipment/saved bytes; 27 bytes for 36 six-bit fields; 3 raw tail bytes; one level byte; three accumulated stat-bit planes; one equipment high-bit byte; and three high-pair/status bytes. The eight `$85:CBD2` child calls only shift A into the three direct-page planes and do not increment X. The initial `$85:CC69` child calculates party stat bonuses; its nested `$81:F87F` base-stat function saves and restores X. The capsule routine emits 23 bytes (2 header + 7 form + 14 word-field bytes).

Using the writer's sequential X cursor and those source writes gives this aggregate:
- fixed field/item-count prefix: 500 bytes (`$000..$1F3`);
- seven party payloads: 427 bytes (`$1F4..$39E`);
- capsule payload: 23 bytes (`$39F..$3B5`);
- raw tails: 91 bytes (`$3B6..$410`);
- declared payload length: `$0435` (1077 bytes), leaving relative offsets `$411..$434` (36 bytes) with no write identified in these routines.

This is a confirmed accounting discrepancy between the inspected sequential writes and the declared checksum span. The `$85:C60E` restore routine validates the same `$0435` span before unpacking, then restores the same field/count prefix, seven party records, capsule data, and 63+28-byte tails. Its direct unpack cursor likewise ends at relative `$410`; it does not consume `$411..$434` after the checksum passes. Therefore the current pack/restore contract both checksum-covers and leaves the 36-byte span semantically untouched in these routines. The 36 bytes may be reserved, written by a path not yet covered, or affected by a cursor contract outside these helpers; their meaning and initialization are unknown. The enclosing `$80:90C9` save routine calls field-state capture at `$8E:BA0D`, then this packer at `$85:C954`, then the SRAM writer at `$80:9184`; field-state capture writes only through `$7E:3BBA`, below the `$7E:3BC8` payload start, and the outer writer encrypts the completed buffer into SRAM. That wrapper order does not identify a writer for the trailing span. Do not label them as padding or assume their saved values.

The composed `field_flag_sram_roundtrip_test.c` seeds distinct bytes at relative `$411..$434`, invokes the actual outer save/packer/record checksum and confirms those marker bytes remain unchanged before the SRAM write. The full payload comparison after actual decryption confirms they survive the slot roundtrip. After field restore, a second actual outer save also leaves the marker intact, modeling the source-level behavior of a subsequent save. This proves preservation for the tested source path, not how the bytes are initialized in a normal session or what they mean. Further call/cursor tracing is still needed to resolve that.

These routines specify the field and source-region contracts, but not every semantic label or the final output offset for each compressed party field. The seven per-party output sizes and the mapping of all packed stat/status bits still need a traced cursor ledger or a verified fixture; do not infer them from the aggregate record length. The packer calculates and stores the checksum only after these regions are written; restore later validates each party member and may call a repair/preparation child. In `$85:DE6C`, `Lufia2SaveRecordChecksum` loads the passed `$0435` length, decrements Y to `$0434`, then sums descending through index 0 before returning. Thus all 1,077 bytes are read by the checksum even though the direct serializer writes accounted for above stop at relative `$410`; the remaining 36 bytes are checksum-covered. The helper does not establish whether those bytes were intentionally reserved or retain prior buffer contents.

### Per-party sequential cursor ledger

The seven calls to `$85:CA22` begin at the field/item prefix end, relative payload offset `$01F4`. Each call executes the same sequential X writes and consumes exactly `$3D` (61) bytes. The paired unpacker reads in the same order and advances X across each corresponding region. Offsets below are relative to `$7E:3BC8`, not absolute WRAM addresses.

| Per-member relative range | Bytes | Packer operation | Party source read or accumulator |
| --- | ---: | --- | --- |
| `$00..$16` | 23 | Direct byte copies | Party offsets `$11`, `$13`, `$5F..$61`, alternating `$66..$84`, and `$94..$95` |
| `$17..$31` | 27 | Nine groups of three packed bytes | 36 bytes from `$96..$B9`; low-six-bit payloads plus the separate accumulated bits described by the routine |
| `$32..$34` | 3 | Direct byte copies | Party tail `$BA..$BC` |
| `$35` | 1 | Level shifted left once | Party offset `$0E` |
| `$36..$38` | 3 | Direct-page accumulator copies | Three `$85:CBD2` child-produced stat-bit bytes |
| `$39` | 1 | Accumulated equipment-related bit byte | Loop reading odd offsets `$67,$69,...,$73` |
| `$3A` | 1 | Four source values combined into pairs | Offsets `$12,$14,$26,$28` |
| `$3B` | 1 | Four source values combined into pairs | Offsets `$75,$77,$7D,$7F` |
| `$3C` | 1 | Three source values combined with status bits | Offsets `$81,$83,$85` and status byte `$0F` |

The resulting member bases and inclusive output ranges are:

| Member call order | Payload-relative range |
| ---: | --- |
| 0 | `$01F4..$0230` |
| 1 | `$0231..$026D` |
| 2 | `$026E..$02AA` |
| 3 | `$02AB..$02E7` |
| 4 | `$02E8..$0324` |
| 5 | `$0325..$0361` |
| 6 | `$0362..$039E` |

This closes the per-member cursor accounting and joins all seven calls to the existing `$01F4..$039E` aggregate. It does not establish semantic names for the 36 six-bit fields or the accumulator bits, nor does it provide authored member values. The remaining `$0411..$0434` span is outside every listed per-member range and remains checksum-covered but unwritten/unread by these serializer routines.

### Six-bit codec and accumulator lanes

For each group of four party bytes `a0..a3` from `$96..$B9`, the packer emits three bytes `p0..p2`. The first value's six bits occupy the high two bits of each output; the other three values occupy the low six bits:

```text
p0 = ((a0 & $30) << 2) | (a1 & $3F)
p1 = ((a0 & $0C) << 4) | (a2 & $3F)
p2 = ((a0 & $03) << 6) | (a3 & $3F)
```

The unpacker reconstructs `a0` from `(p0 & $C0) >> 2`, `(p1 & $C0) >> 4`, and `(p2 & $C0) >> 6`, and takes `a1..a3` from each output's low six bits. It maps any decoded `$3F` to `$FF`. `OpTestBits` at the p1 merge is the source's TSB-style set operation: it ORs the shifted p1 bits into the saved p0 bits; the bit positions do not overlap. These are exact source transforms, not names for the 36 fields.

The three bytes at member-relative `$36..$38` are bit lanes. Eight calls to `$85:CBD2` feed the low three bits of seven 8-bit reads from the seven words at `WRAM_PARTY_BASE_STAT_WORK` offsets `$0A1C + 2*n`, followed by the low three bits of `TDC` (the live CPU direct-page register). For input values `v0..v7`, packed lane `j` (`j=0,1,2`) contains `bit_j(v0)` in bit 7 through `bit_j(v7)` in bit 0. Restore consumes the high bit from each lane for seven 16-bit stores to party offsets `$51,$53,...,$5D`, using the live D value as the starting accumulator for each word. It shifts each lane after every consume. The eighth bit remains after those seven iterations; `$22` is then overwritten by the equipment-high-byte reconstruction, while `$23/$24` have no later read in this unpack routine. The specific entry D and intended role of the eighth TDC-derived bit are not established by this report.

The member-relative `$39` byte is formed by seven `LSR`/`ROL` steps over the low bits of party offsets `$67,$69,$6B,$6D,$6F,$71,$73`, followed by `ASL`. Its output bits 7..1 therefore contain those seven source bit-0 values in the listed order; output bit 0 is zero. Restore consumes that byte in reverse offset order `$73` down to `$67`, shifting each recovered bit into a value derived from live D with `TDC`/`ROL`. This describes the source transformation; it does not assign a gameplay meaning to those odd offsets or establish D's value at the caller.

For the two four-field high-pair bytes at member-relative `$3A` and `$3B`, the packer performs three `ASL A` pairs and ORs the following source byte each time. The raw expression is `(f0 << 6) | (f1 << 4) | (f2 << 2) | f3`, truncated to eight bits, for source lists `$12,$14,$26,$28` and `$75,$77,$7D,$7F`. The unpacker extracts two-bit slices in reverse field order. The packer does not mask each input before OR, so the clean two-bit interpretation requires the source values' higher bits to be zero; that value-range precondition is not proved here.

The `$3C` status/high-pair byte similarly combines source offsets `$81,$83,$85` into bits 7..2. Its bottom two bits are exactly `((status & $04) >> 1) | (status & $01)` for the status byte at `$0F`: the LSR result carries status bit 2 to packed bit 1, and its carry adds status bit 0 to packed bit 0. The unpacker maps those two bits back to status bits 2 and 0 and extracts the other fields from their high-pair slices. This trace does not establish what the remaining status bits mean or whether another save path preserves them.

### Direct-page entry proof boundary

The packed party routine's `TDC` input makes the caller's live D register relevant. The source metadata for `$80:90C9` (`Lufia2SaveGameFile`), `$85:C954` (`Lufia2SavePackState`), and `$85:CA22` (`Lufia2SavePackPartyRecord`) records M/X widths but no direct-page entry contract. Their inspected bodies do not assign D before the nested pack calls. The restore wrappers `$80:9099` and `$85:C60E` likewise expose no metadata D contract or local D initialization before `$85:C754`.

The USA listing and pinned source identify two save-file callers: the ordinary save-menu path reaches `$80:90C9` from `$82:EB61`; the field-diagnostics menu reaches it from `$85:83CA`. The mapped ordinary menu chain is `$82:E95D` (`Lufia2SaveRunAlternateMenu`) → `$82:EAF4` (`Lufia2SaveRunSelection`) → `$82:EB61` (write selected file). These wrappers and `$80:90C9` record M/X conditions but do not assign `cpu->direct_page`. The initial D at `$82:E95D` and D after its nested menu children are not established; source metadata has no D contract for that entry. The diagnostics handler requires D=0 on entry and checks D=0 after each child call, so its save call is reached with D=0. This proves one diagnostic caller context only. The corresponding normal load route to `$85:C60E` is also not bounded to D=0 here. Therefore the exact codec behavior for ordinary menu saves/loads remains conditional on their live D; the diagnostic route alone cannot supply that value.

### Synthetic checksum coverage across the full payload span

`tools/save_record_checksum_tail_test.c` invokes the extracted `$85:DE6C` helper with a `$0435` length on a synthetic 24-bit bus. Starting from a zeroed payload, it sets each of the 1,077 byte offsets `$0000..$0434` individually and requires the result to differ from baseline. This includes all 36 bytes at `$0411..$0434`. It then checks the result against a separate byte-level `ADC`/`XBA` reference model for 36 deterministic payloads: all `$FF`, two arithmetic ramps, and 33 LCG-generated patterns. Five additional checks confirm preservation of A, X, Y, DBR and stack. The focused run passes 1,118 checks under strict C11 warnings-as-errors compilation.

This verifies per-offset checksum influence and the byte-wise carry/XBA result for 36 deterministic payloads. It is not exhaustive over all possible 1,077-byte payloads, and it does not show that the normal packer writes the 36-byte tail, explain its role, or establish original-save values. The cursor mismatch and possible persistence from previously loaded SRAM remain as documented above.

## Save-menu preview record

The save-menu decoder at `$82:F22B` first checks the save-file validity path, then reads/decrypts a valid file before creating its preview. Four preview records begin at WRAM `$7E:A5F3`, spaced by `$12` bytes. The code populates the 18-byte record as follows:

| Preview offset | Source/operation |
| --- | --- |
| `0` | Count of non-`$FF` entries among four roster bytes. |
| `1..5` | Five bytes copied from save-buffer address `$7E:3BC8..$7E:3BCC`. |
| `6` | Explicit zero. |
| `7..10` | Four roster bytes copied from `$7E:3BCE..$7E:3BD1`. |
| `11..14` | Per-roster-slot level preview derived from the member index and the table at `$82:F2C0`; an empty `$FF` slot is not written. |
| `15` | Byte read from `$7E:3BF8`. |
| `16` | Byte read from `$7E:3BF7`. |
| `17` | Low two bits read from `$7E:3BF4`. |

These are preview-source contracts, not complete semantic labels for the saved header fields. By the state-packer layout, `$7E:3BCE..$7E:3BD1` is the last four bytes of the five-byte block copied from field header `$7E:0A7B`; `$7E:3BF4/$3BF7/$3BF8` fall at field-state offsets `$22/$25/$26` in the subsequent copy. The menu reads these bytes after decrypting the whole save record. This proves their use in preview construction, not their meaning in gameplay. The first five preview bytes come directly from the first five-byte block copied from the party record at `$7E:0BAD`.

## Save-buffer reuse and trailing-byte provenance

The save work area is the 2 KiB WRAM range `$7E:3800..$7E:3FFF`, but it is phase-reused:

- `Lufia2ReadGameFile` decrypts slot offsets `$0004..$07FF` into matching buffer offsets and separately copies byte `$00`; it does not copy buffer offsets `$0001..$0003`. The final 36 bytes under discussion lie within `$07D9..$07FC`, so a valid-record load does refresh all 36 from the selected SRAM slot.
- `ClearSaveWorkBuffer` writes zero across all `$800` bytes when the game clears a save slot.
- Battle command setup writes only the first `$C0` bytes at `$7E:3800..$7E:38BF` as staging. Battle tile-rectangle code later uses `$7E:3800` as a source buffer; the inspected copy path reads that source and writes to the field-layer tilemap. Menu alternate-graphics selection reads the byte at `$7E:3810`.
- Normal save packing overwrites the captured field prefix and the mapped serialized payload, then calculates a checksum. It does not clear the full 2 KiB buffer first.

Thus a continuation save after a valid record was loaded can carry forward the trailing 36 bytes from the selected SRAM slot: the decrypt loop refreshes them on load, and the next pack leaves them unchanged. Restore also leaves them semantically unused. A clear-slot operation zeroes the whole buffer. For the pinned PC runtime, cold `SnesInit` calls `snes_reset(g_snes, true)`; `snes_reset(..., true)` zeroes all `0x20000` WRAM bytes, so the buffer starts zero on that hard-reset path. Lufia's own `Lufia2ClearStartupWorkRam` only clears the WRAM mirror offsets `$0000..$1DFF` and does not reach `$7E:3800`. The enumerated Lufia source references show no later writer to the final 36 bytes before save except full-record load or full-buffer clear, but an exhaustive run through every unbound path was not performed. This supports zero for the pinned runtime's fresh cold start with no intervening writer; it is not an original-hardware or complete runtime proof. These are source-path implications, not evidence that the game assigns semantic meaning to those bytes. The buffer alias explains how bytes can persist; it does not identify their intended format role.

### Address-boundary cross-check

The working buffer base is `$7E:3800`; the packed checksum payload starts at `$7E:3BC8` (`$3800 + $03C8`). Relative tail `$0411..$0434` therefore maps to absolute WRAM `$7E:3FD9..$3FFC`. The SRAM decrypt loop starts at buffer offset 4 and increments X until `$0800`, so that whole region is copied from the selected save slot before its save-state pack call. In the packer, output X begins at `$03C8`; the mapped prefix/party/capsule/tail writes stop at relative `$0410`, after which the checksum reads through `$0434`.

A bounded source-name search found other buffer aliases in save-menu preview code, field-save-state capture, battle command staging, and battle tile-source paths. The named save-menu offsets (`+$03C7`, `+$03CD`, `+$03F4`, `+$03F7`, `+$03F8`) all resolve below absolute `$7E:3FD9`; battle command setup clears only `$7E:3800..$38BF`; field-state capture writes its last named bytes at `$7E:3BBA`. These paths do not overlap the 36-byte tail by their explicit offsets. This cross-check narrows the named references but cannot rule out every dynamic pointer alias or unbound runtime writer.

## Host SRAM persistence

The game info sets the SRAM file path to `saves/save.srm` for the non-Japanese path and the configured Japanese save directory for Japanese language. The Lufia entry calls `RtlMigrateLegacySram("lufia2")` after anchoring the working directory to the executable and before config parsing. After `SnesInit`, it ensures the save directory and calls `RtlReadSram`, which calls migration again with the game-info title before opening the generic path. In the pinned `snesrecomp` dependency, migration runs only when the save root is exactly `saves`, the legacy title is nonempty, and `saves/save.srm` does not already exist. It copies `saves/<legacy_title>.srm` in 4 KiB chunks into `saves/save.srm`; it does not delete the legacy file, and the copy loop does not check write/close errors. Existing generic SRAM wins and suppresses migration.

`RtlReadSram` reads exactly the configured SRAM size into the allocated backing buffer and logs an error if the read is short. The routine does not clear the unread tail on that error; the effect therefore depends on the buffer's prior initialization. It does not validate game-save records; the game's own save validation is a separate path.

The pinned runner source narrows the ordinary desktop cold-start case: `cart_load` allocates cartridge RAM and immediately zeroes the whole allocation before `SnesInit` exposes it as `g_sram`; only afterward does desktop startup call `RtlReadSram`. Therefore, on a fresh ROM-backed desktop boot, a short SRAM file leaves the unread suffix zero-filled. The generic reader itself does not clear that suffix, so a later direct call on the same live allocation would retain its previous contents. However, the inspected netplay shutdown caller explicitly zeroes all of `g_sram` after switching back to the personal save root and before calling `RtlReadSram`; that known repeated-read path also starts with a zero suffix. `np_apply_sram_blob` separately zero-fills the remainder when an incoming blob is shorter than SRAM. `ResetConsole` is separate: it snapshots and restores SRAM around `RtlLoadSnapshotFromMemory`, and does not call `RtlReadSram`.

Evidence paths are pinned `snesrecomp` revision `678b0656de909ffb9b762ff32dabc9e13425c811`: `runner/src/snes/cart.c` (`cart_load`, `malloc` followed by `memset`), `runner/src/common_cpu_infra.c` (`SnesInit` assigns cart RAM to `g_sram`), Lufia desktop `src/main.c` call order (`SnesInit` then `RtlReadSram`), and `runner/src/netplay/snes_netplay.c` shutdown/blob handlers. No short-file fixture or injected host I/O failure was run.

### Netplay guest SRAM boundary

The pinned netplay guest path redirects the generic save root to `saves/netplay` and creates that directory; the host keeps the ordinary `saves` root. Since `RtlSramFilePath` and save-slot path construction use the current root, guest SRAM and host savestate slots resolve under the sandbox while the guest session is active. On guest shutdown, the code writes the host-synchronized SRAM mirror while the sandbox root is still selected, switches back to the ordinary root, zeroes the in-memory SRAM, then reads the personal `saves/save.srm`. The source comment explains the clear: `RtlReadSram` does nothing if no personal file opens, so without the clear sandbox bytes could remain in memory and later be written by normal shutdown.

This confirms the inspected host/guest file-routing sequence. It does not establish netplay protocol correctness or the exact SRAM content the host synchronized. The path and ordering are source-confirmed in pinned `runner/src/netplay/snes_netplay.c`, `runner/src/common_rtl.c`, and Lufia desktop `src/main.c`; no live netplay session was run.

There are two host write functions in the pinned dependency. `RtlTryWriteSram` writes to `.tmp`, checks full write, flush and OS sync, rotates the prior file to `.bak`, then renames the temp file into place with a rollback attempt. However, the Lufia desktop normal-shutdown path calls `RtlWriteSram`, not `RtlTryWriteSram`. `RtlWriteSram` renames the current file to `.bak` without checking the result, writes the new current file directly with `fopen("wb")`/one `fwrite`/close, and logs only if opening fails; it does not check short writes, flush/sync, or restore the backup on failure. The inspected dependency has no desktop call site for `RtlTryWriteSram`; its definition and declaration alone do not make it the active save path.

The dependency contains `tests/data_pack/check_sram.py`, which extracts actual save-root/path and writer functions from pinned `runner/src/common_rtl.c`, compiles them, and runs against a temporary directory. I ran it with the POSIX feature macro required for `fileno` under this environment's strict C11 compiler. Its test passes: first and second `RtlTryWriteSram` saves publish current and backup contents; a directory at `save.srm.tmp` forces temp-open failure and confirms the existing current/backup files remain unchanged; then `RtlWriteSram` succeeds on the normal direct path.

Added `tools/host_sram_write_failure_test.c` with `tools/run_host_sram_write_failure_test.py`, which extracts the actual pinned `RtlSetSaveRoot`, `RtlEnsureSaveDir`, `RtlSramFilePath`, and `RtlWriteSram` definitions and runs them in a temporary working directory. The fixture makes `save.srm.bak` a nonempty directory so `rename(save.srm, save.srm.bak)` fails, then confirms the active `RtlWriteSram` path ignores that failure and overwrites `save.srm` with the new eight-byte SRAM image while leaving the obstructing directory intact. A second case replaces the current path with a symlink to `/dev/full` while preserving the backup obstruction. An independent probe confirms `/dev/full` reports a write or close failure; `RtlWriteSram` then runs and leaves the symlink in place without returning a failure status or logging an open error. This exercises the function's unchecked sink-error path under Linux, not the whole desktop shutdown process. Short-write handling and all failure behavior on Windows/other platforms remain unverified; `RtlTryWriteSram` sync/close/publish rollback failures, migration partial writes, and interrupted shutdown also remain open.

Console reset is different: `ResetConsole` saves the current SRAM bytes aside, loads the captured power-on snapshot, then restores SRAM. Thus the host reset returns emulated hardware/runtime state while retaining game save data and host INI settings.

## Host savestates are a third layer

The savestate menu writes RTL snapshots, not the game's 2 KiB save records. Slot files are indexed by both selected game save file and host state slot. Additional `.thumb` and `.meta` files carry the displayed thumbnail and map metadata. A `.bound` marker and a one-time scan remove legacy unbound state files so state slots stay associated with the selected game save. Loading a host snapshot calls `RtlLoadSnapshot`; it is not the game's encrypted SRAM load routine.

The snapshot includes extra game execution, MSU, SPC, and APU clock state through the game-info hooks. The game-info minimum snapshot version is 9. This compatibility number applies to host snapshots, not original SRAM records.

## Evidence and limits

The pinned decomp status contains historical verification notes for original-ROM comparisons of save, validation, checksum, and encrypted read/write routines. For the save/random-seeding area it reports 34,447 runs comparing CPU state, all WRAM, the 8 KiB SRAM backing, ordered writes, and SRAM reads; those harnesses use synthetic SRAM and explicitly do not read or write real save files. This is substantial upstream routine evidence, but it is not an independently rerun check in this workspace and does not establish real-file compatibility. The fixture/runner is not materialized here. A new local synthetic-SRAM round trip is documented below; no retail ROM or authored SRAM record is present, and no real record checksum or file compatibility is claimed.

Open items: short reads/writes outside the `/dev/full` sink case; `RtlTryWriteSram` sync/close/publish rollback failures; migration partial writes and interrupted shutdown; every save-menu/power-loss path; the complete per-byte plaintext record schema and version/compatibility rules; real-ROM and cross-language save compatibility; and runtime behavior for corrupted records under actual caller states. The `RtlTryWriteSram` temp-open failure and the active `RtlWriteSram` backup-rotation and `/dev/full` sink failures are covered as helper tests; these do not exercise the complete desktop shutdown caller.


## SRAM namespace migration and write variants

At desktop startup Lufia calls `RtlMigrateLegacySram("lufia2")`; `RtlReadSram` also calls the migrator using the runtime game's internal title. In the pinned `snesrecomp` source, migration is restricted to save root exactly `saves`, and maps `saves/lufia2.srm` to the generic `saves/save.srm`. If `save.srm` can be opened for reading, migration stops even when it is empty or incomplete. Otherwise it copies the legacy file in 4096-byte chunks to a newly opened `save.srm`; the loop does not validate final write counts, flush, fsync, or close status. It keeps the legacy file. A copy failure can therefore leave a destination that blocks a later retry; exact partial-failure outcomes are not exercised.

The Japanese program path selects a separate save root (`LUFIA2_JAPANESE_SAVES`) before `RtlReadSram`; the migration routine deliberately refuses any root other than literal `saves`. This protects the distinct Japanese layout from the `lufia2.srm` migration rule. The launcher metadata advertises `save.srm` for USA/non-Japanese and the language-specific root's `save.srm` for Japanese.

Two runtime SRAM write functions have different guarantees. `RtlTryWriteSram` writes a `.tmp`, checks full write/flush/fsync-or-commit/close, rotates one `.bak`, then renames; on publication failure it attempts to restore `.bak`. `RtlWriteSram` instead renames current to `.bak` and writes the new current file directly, checking only whether `fopen` succeeded; write and close results are unchecked. The Lufia host calls `RtlWriteSram` at shutdown. These source-level branches explain why normal SRAM writes and the separate retry-capable writer must not be summarized as one persistence behavior.

**Evidence class:** confirmed from pinned source and Lufia call sites. No SRAM fixture, migration fixture, failure injection, ROM, or runtime test was used.

## Captured event flags through SRAM encryption

The actual top-level save routine at `$80:90C9` calls field-state capture (`$8E:BA0D`), packed-state creation (`$85:C954`), then game-file writing (`$80:9184`). `field_save_state_transfer_test.c` verifies the 0x22C-byte captured field block starts at save-buffer offset `$12`; event-flag IDs `$00..$FF` occupy its first 32 bytes. `save_game_file_pipeline_test.c` separately checks the caller's three-child order, but stubs those children.

`tools/field_flag_sram_roundtrip_test.c` composes actual `Lufia2SaveGameFile`, field capture, `Lufia2SavePackState`, `Lufia2SavePackPartyRecord`, `Lufia2SavePackStatBits`, `Lufia2SaveDerivePartyStatBonuses`, `Lufia2PartyBaseStats`, `Lufia2SavePackCapsuleRecord`, `Lufia2SaveRecordChecksum`, file write/checksum, file read/decryption, field restore, `Lufia2RandomScale`, and `Lufia2SeedRandom`. It seeds synthetic field and record bytes including event flag `$FF`, runs the outer save at `$80:90C9`, writes slot 2 through the 2 KiB SRAM transform, clears and reads/decrypts the same slot, then poisons the live 0x22C-byte field destination and verifies actual restore reinstates it. The party-stat/game-record data is synthetic, the cold-start random table begins zeroed, and the SNES multiply registers are modeled in the test bus; the random algorithm and seed refill are actual source routines. The test compares every payload byte `$04..$07FF` after readback. The one-program strict C11 warnings-as-errors fixture passes.

This composes the source-level save pipeline end to end through the SRAM buffer, but it does not validate original ROM tables, actual party/capsule records, the retail RNG sequence, host filesystem writes, or retail SRAM compatibility. Runtime persistence after the frontend writes SRAM remains a separate host-side path.
