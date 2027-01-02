# Save, load, and erase menu flow

## Scope and evidence

This is a bounded source-level map of save-slot UI and action routing. It complements [game saves, SRAM, and host savestates](game-save-sram-and-state-separation.md), which covers record encryption, checksum, validation, and persistence layers.

Inspected source:

- `src/menu/menu_save_erase.c`
- `src/menu/save_menu_parent.c`
- `src/menu/save_menu_build.c`
- `src/menu/save_menu_dispatch.c`
- `src/title/title_selection.c`
- `src/menu/menu_confirmation.c`

The exact root/submodule revisions are recorded in [SOURCE_BASIS.md](../SOURCE_BASIS.md). This is a source map, not an emulator or ROM-backed confirmation.

## Confirmed source facts

### Menu open and slot display

`Lufia2SaveOpenMenu` requests window style `$2B`, builds four slot rows, refreshes the window, prepares cursor state, draws the erase prompt, restores cursor position from saved WRAM, and initializes the save-menu action state. `Lufia2SaveRunAlternateMenu` repeatedly processes slot/character-related actions and dispatches into `Lufia2SaveRunSelection` until the helper returns carry.

The four slot preview records start at `$A5F3` and advance by `$12` (18 bytes) per slot. The slot builder calls the SRAM slot probe first. The probe's carry branch sets the preview pointer to address zero in bank `$7E`; the other branch loads the save record to the save-file buffer and extracts preview data. The contents at that address are not asserted to be zero by this routine.

The 18-byte preview is assembled from:

- five bytes sourced from save-buffer offset `+$03C7`;
- up to four party preview entries sourced from the party IDs at `+$03CD), then mapped through the party-record table at `$82:F2C0) to a record byte whose source routine shifts right once;
- bytes at offsets 15 and 16 sourced from `+$03F8` and `+$03F7`;
- offset 17 from `+$03F4` masked with `$03`.

The exact user-visible meaning of all preview fields is not assigned here; the field layout is the source fact.

### Slot-preview RNG side effects

`Lufia2SaveBuildMenuSlots` iterates A=`0..3` in ascending order and calls `$82:F22B` once per slot. Each `$82:F22B` call invokes `$80:905F` (`Lufia2SaveTestFileHighFlags`), which reads the raw SRAM header high nibble and returns carry set when that nibble is nonzero. On carry set, the slot builder points the preview at `$7E:0000` and does not decode the slot. On carry clear, it calls `$80:914B` (`Lufia2ReadGameFile`) once to construct preview fields. Thus a normal four-row build performs zero to four complete encrypted-slot reads, according to the four raw header checks. `$80:9073` is the separate `Lufia2SaveCheckGameFile` routine; it unconditionally calls the decoder before examining the decoded header, but it is not the routine called by `$82:F22B`.

Each `$80:914B` read loads that slot's seed byte from offset 1, reseeds the shared 55-byte game RNG through `$80:82E7`, then consumes 2,044 scaled draws with bound `$FF` for payload offsets `$0004..$07FF`. Thus each slot whose raw high flags are zero changes the game RNG state during preview construction. Since slots are visited in order, the final state is the post-read state of the highest-index slot whose check returned carry clear; if none did, this builder makes no RNG change. The exact resulting table contents cannot be stated without the SRAM bytes. `Lufia2SaveOpenMenu` calls the four-slot builder at `$82:E947`; `Lufia2SaveRunSelection` also calls it at `$82:EAF4`, so these are concrete menu entry paths for the side effect.

Separate selected-slot checks at `$82:EAA0` and `$82:EB34` also enter `$80:905F`; an existing-file load later reaches `$80:9099`, which calls `$80:914B`. `$80:9073` is separately reached by callers that need decoded-header validation. Their exact accumulated menu-interaction trace depends on which actions and branches execute. These are source-confirmed control effects, not original-ROM runtime observations.

### Save selection and write path

`Lufia2SaveRunSelection` initializes the slot display and cursor, then polls the shared menu input loop. Input return code 3 exits the selection. Code 1 refreshes the slot display. Code 2 selects the current slot, runs the SRAM slot probe, and enters a confirmation/branch sequence.

The selected-file write helper calls the source save preparation routine at `$82:EFC5`, records the current menu slot index in the low two bits of the SRAM header byte while preserving its upper six bits (`header & $FC | slotIndex`), sends the save sound request, updates display flags, and returns through the menu presentation path. The earlier preparation routine is a child boundary in this source map; this report does not claim that every save write completes successfully in all host failure cases.

`Lufia2SaveGameFile` (`$80:90C9`) composes the inner save pipeline: field capture at `$8E:BA0D`, serialization at `$85:C954`, then SRAM writer `$80:9184`. The source-calling harness `tools/save_game_file_pipeline_test.c` verifies this order, JSL versus JSR frame widths, checkpoint and all three unwind boundaries with synthetic child returns. It also checks caller A/X/Y, DBR and stack restoration, plus the no-child and decimal-mode guards, which return a boundary before checkpoint or stack pushes. The entry explicitly clears carry before saving its status frame. Child bodies are stubbed in this test, so the result does not prove saved bytes, host-file durability or retail-ROM parity.

Inside `$85:C954`, `Lufia2SavePackState` starts output at `$7E:3BC8`, writes the 500-byte field/header/item-count prefix, then dispatches seven party pack calls with DP member pointers `$0BAD,$0C6B,$0D29,$0DE7,$0EA5,$0F63,$1021` and a `$3D`-byte cursor stride. It then dispatches Capsule pointer `$119D` at cursor `$3F67`, copies 63- and 28-byte tails, and invokes checksum at cursor `$3FD9` for payload base `$7E:3BC8`, length `$0435`; the returned word is stored at `$7E:3FFD`. The Capsule packer writes `$17` (23) bytes: two header bytes, seven combined form bytes, and fourteen bytes from seven two-byte fields. `tools/save_state_pack_pipeline_test.c` runs the actual parent with synthetic child bodies and verifies the ten-call path plus each of its nine child-unwind boundaries. `tools/save_capsule_record_roundtrip_test.c` executes the actual Capsule pack and unpack routines over synthetic record bytes; the roundtrip fixture preserves seven split form fields and seven two-byte fields with high bytes `$00..$7F`. A second case sets one second byte to `$80`, which returns as `$00` after pack/unpack; whether this bit is outside valid authored data is unknown. The parent test's children supply only expected cursor advances and checksum return; authored values and retail parity are outside these tests.

The five-byte field/header block at output offsets `$05..$09` is now directly checked by the actual pack-pipeline fixture. It copies WRAM `$0A7F,$0A7E,$0A7D,$0A7C,$0A7B` in descending source order; with synthetic values sentinel 7 and IDs `$00,$FF,$01,$FF`, output is `07 FF 01 FF 00`. The menu party-count byte `$0A7A` is outside this copied span. On restore, the same five bytes are written back in reverse order, then the party-pointer builder reads the four IDs and the parent recomputes `$0A7A` by counting IDs whose sign bit is clear. The recovery harness now supplies those IDs in the saved payload and verifies count 2 on its valid restore path. This byte layout is source-executed with synthetic data; exact default IDs and original save records remain unavailable.

The individual party packer `$85:CA22` now has its own source test. `tools/save_party_record_pack_test.c` confirms it emits `$3D` bytes from its input cursor and calls the stat-derivation boundary once followed by eight `$85:CBD2` stat-bit pack helpers. It checks the first 23 direct-copy outputs against a patterned source record: HP `$11`, MP `$13`, experience `$5F..$61`, alternating equipment bytes `$66,$68..$84`, and saved bytes `$94/$95`. It also packs and unpacks a synthetic record through actual `$85:C754`; exhaustive values `$00..$3F` across all 36 bytes at `$96..$B9` return unchanged except `$3F`, which the unpacker expands to `$FF`. Eight high-pair fields at `$12/$14/$26/$28/$75/$77/$7D/$7F` round-trip all `$0..$3` values. All 256 status-byte inputs map to `status & $05`. With synthetic D=0, an input equipment bit `$80` at `$67` is dropped; because the eighth stat lane uses TDC and real caller D is unknown, this does not establish a retail defect. The stat-derivation child remains stubbed and other field values are synthetic; authored values and complete semantic interpretation remain open.

The preceding stat-derivation boundary is also covered independently by `tools/save_party_stat_bonus_test.c`, which invokes actual `$85:CC69`. A controlled `$81:F87F` child records the level selected from the party record and supplies seven synthetic stat words. The real parent subtracts those words from record stats as seven 16-bit values, including modular underflow, increments the member index as an 8-bit value, and restores DBR/stack on success. Child unwind returns at `$85:CC7B` before those writes. This confirms the parent arithmetic and call boundary only; the growth algorithm and its authored tables are separate and remain unvalidated here.

The separate slot-action path checks whether the selected slot is present. One branch enters the name-entry action chain; the other draws/selects the slot and runs the confirmation path before updating SRAM header state and invoking the source SRAM service. The source return/carry values distinguish branches, but their text labels are not available in this report.

### Erase path

`Lufia2SaveRunEraseSelection` builds a two-choice confirmation display, initializes list selection to zero, and polls the menu input loop. Input code 3 leaves the prompt; code 2 advances the confirmation selection. When the current list index is nonzero, the routine leaves the erase path. When it is zero, the routine increments the confirmation selection; after the second qualifying selection it zeroes the entire `$700000..$701FFF` range (8 KiB), calls `$80:9037` (`Lufia2ValidateSaveFiles`), clears two input-mask words to `$8080`, waits, then returns to the menu.

`Lufia2ValidateSaveFiles` sets the selected-file index to 3 and checks slots in descending order through 0. For each slot it calls `$80:90E5` (`Lufia2ValidateSaveFileChecksum`); on checksum mismatch (carry set), it calls `$80:911C` (`Lufia2ClearGameFile`), which clears the save work buffer and writes empty-header byte `$F0` at that slot's first SRAM byte. The validator rotates one invalid/valid carry bit into its direct-page invalid-file byte after each slot.

The all-zero result is now established from the checksum implementation and a synthetic helper test. Each slot checksum spans 16-bit words at offsets `$0004..$07FE`, with a starting accumulator of `$6502`; after the erase, every word is zero and the stored checksum at offsets `$0002..$0003` is also zero. The checksum helper therefore produces `$6502` against stored `$0000` for all four slot bases. The validator's mismatch branch runs for each slot, leaving `$F0` at the first byte of every slot and a four-bit invalid mask `$0F` in DP `$66`; bytes 1..`$07FF` remain zero after the clear helper. `tools/save_zero_sram_checksum_test.c` exercises the extracted `$80:90FC` checksum routine at each of the four slot offsets on an all-zero synthetic SRAM bus. All four checks passed. This is source-level validation of the checksum inputs, not a ROM/runtime or host-file persistence test.

The exact menu prompt wording, label-to-row mapping, and persistence of these memory-mapped SRAM writes to a host file remain separate questions.

### Save-menu processor-state boundary

The source wrappers for the normal save-menu paths add another precise limit to the CPU-state evidence. `SelectionCallerSupported` in `menu_selection_callers.c` and the local `SaveMenuSupported` checks in `save_menu_parent.c` and `menu_save_erase.c` require A8, X16, and decimal mode clear, but do not check or normalize the direct-page register. The mapped wrappers (`Lufia2MenuOpenAlternateSaveSelection` → `$82:E8B2`, and `Lufia2SaveOpenMenu` → `$82:E9D5`) do not themselves set D before entering descendants. Those descendants use direct-page offsets including `$22` for the save-member byte and `$5F` for text-bank staging. Consequently, the synthetic harnesses' D=0 setup confirms behavior under that fixture only; it does not prove the ordinary caller's live D value. The available source trace therefore still leaves ordinary menu save/load D unresolved, while the diagnostic caller's D=0 proof remains separate.

### Active-party stat call pointer boundary

The active loop at `$85:C70E` starts X at 6, reads `Y = [$0A80 + X]`, skips zero Y, then pushes X and calls `$81:F4E9`; it does not store Y into direct-page `$C1`. The raw pinned `usa.bin` bytes at bank-$81 `$F4E9` are `JSR $F4ED; RTL`, and `$F4ED` begins with `LDX $C1`. The reconstructed `Lufia2PartyStatTotalsFar` follows that same wrapper, with `Lufia2PartyStatTotals` calling `DerivedStats`, which reads the record pointer from DP `$C1`. So the nonzero pointer in Y gates the call but is not itself the pointer consumed by this helper.

Immediately before this scan, `$82:994E` rebuilds derived stats for seven records by calling `$81:F4D5`, whose far wrapper stores X into `$C1`; that loop's final record pointer is `$1021`. `$82:C515` updates forms but does not call the derived-stat helper. `$82:C261` can replace `$C1` with the Capsule block `$10DF` when its `$0A7F == 7` branch runs, otherwise it returns without that update. The actual-source tests exercise both outcomes; `tools/save_state_restore_recovery_test.c` now runs `$82:C515/$82:C261` inside the real `$85:C60E` parent. It seeds the fifth header byte at `$7E:3BCD`, which the restore copies to `$0A7F`; context 6 leaves `$C1=$1021`, and context 7 leaves `$C1=$10DF`. In both cases `$82:C261` leaves DBR `$82` through the active-party scan; the parent restores the saved DBR `$7E` at its epilogue. The SNES low-WRAM mirror at `$82:0000-$1FFF` aliases `$7E:0000-$1FFF`, so the active pointer scan and seven mismatch checks still observe the WRAM records under DBR `$82`. The active loop's nonzero Y candidate remains separate from the C1 pointer consumed by `$81:F4E9`; authored ROM/runtime evidence is still needed to determine whether this repeated target behavior matches the retail game.

### Load caller and record decode

In `Lufia2SaveRunSlotActions`, the menu probes the selected slot with `$80:905F`. The probe tests the slot header's high nibble against `$F0`: carry set means the slot is marked empty, matching `Lufia2ClearGameFile`'s empty-header byte `$F0`. That branch enters the name-entry action chain. When carry is clear, the routine reaches `$80:9099` (`Lufia2LoadGameFile`) with the selected menu slot index.

`Lufia2LoadGameFile` calls `Lufia2ReadGameFile`, then inspects the high nibble of the decoded save-buffer header. If that nibble is zero it calls child routines at `$8E:B993` and `$85:C60E`; their full meanings and post-load state transition are outside this source pass. The alternate branch sets bit 0 in a saved status word before returning.

`Lufia2ReadGameFile` resolves the selected 2 KiB slot address, reads the seed byte at slot offset 1 into `WRAM_RANDOM_SEED_WORK`, calls the RNG setup routine, and decodes bytes from offset 4 up to (but not including) offset `$0800` into the save work buffer using a per-byte random helper and subtract/complement/increment operations. It then copies the slot header byte into the buffer. This is a source-level transform trace, not a byte-for-byte fixture test.

After the load helper returns, the menu sets a load-related bit in WRAM, updates the low two SRAM header bits with the selected slot index, requests a sound, and returns with carry clear. The later field/title handoff is not established by this routine alone.

`Lufia2TitleLoadSaveSelectionBits` also reads the low two header bits as selected slot and stores bits 2–3 separately. It probes the selected slot; if the slot is empty (carry set), it initializes the saved cursor to slot value 6 and row 0. Otherwise it initializes cursor value 7 and derives saved column and row bytes from the header. These values are UI navigation state, not the loaded game state.

### Post-decode field and record restoration

The two child calls after the decoded header are now mapped to local implementations:

- `$8E:B993` is the entry for `Lufia2RestoreSavedFieldState`. It copies a 0x22C-byte span beginning at `$7E:077E` (the start of the named event-flag area) back from the save buffer; the span extends through `$7E:09A9` and includes all four actor descriptor arrays at `$081E..$091D`. Separate transfers copy actor/object runtime state (0x164 bytes), object state bits (9 bytes), scene bytes (9 bytes), and script flags (4 bytes) to their live WRAM/bank-$7F destinations. It also restores three field-state bytes, background state, map ID, and layer-table offset; the high bytes of the map ID and layer offset are zeroed.
- The 256 event-flag IDs occupy the first 32 bytes of that captured span (`$7E:077E..$079D`): the flag ID selects byte `id >> 3`, and the one-hot bit mask comes from ROM table `$80:BE45` indexed by `id & 7`. `field_save_state_transfer_test.c` now runs every ID as a one-hot synthetic bit through the actual capture and restore routines, checking that the selected bit survives and all other flag bits remain clear (67,940 total checks in that fixture). The copy test does not validate the absent mask-table bytes or identify quest meanings.
- `$85:C60E` is `Lufia2SaveRestoreState`. It first calls a setup helper, computes the checksum over save payload bytes beginning at buffer offset `$3BC8` for `$0435` bytes, and compares it with the saved checksum at `$7E:3FFD`. A mismatch returns through the checksum-failure path without applying party/capsule records. On a match, it restores field/item-count spans, unpacks seven character records, restores the capsule record and the two saved tails, prepares the party through five child helpers, rebuilds four menu-party pointers, scans those four entries from slot 3 down to slot 0 while skipping zero pointers, then checks the seven restored character records and conditionally calls a follow-up service.
- The remaining child targets also have source entrypoints: `$81:F789` is `Lufia2PartyPointersFar`, `$82:994E` is `Lufia2PartyRebuildAllEquipmentStats`, `$82:C515` is `Lufia2CapsuleSetForms`, `$82:C261` is `Lufia2CapsuleLoadStats`, and `$81:F4E9` is `Lufia2PartyStatTotalsFar`. Together with the save helper names below, this resolves the address-only labels in the parent restore sequence; it does not establish all child semantics, authored tables, or runtime effects.

This closes the previously unknown identity of the two direct post-decode calls, but not every downstream field-init, party-preparation, or error-recovery effect. It also remains a source trace only; no SRAM fixture was loaded through the runtime.

### Restore-helper follow-through

Several deeper helper targets in the restore path resolve to concrete source routines:

- The pre-check call to `$81:EC56` is `Lufia2InitializeDefaultRecords`. It initializes record buffers, copies default party IDs and inventory, unpacks the seven default party records, sets the capsule-context sentinel, and calls three menu/inventory services. It runs before the saved-payload checksum gate in `$85:C60E`.
- `$85:DE6C` is `Lufia2SaveRecordChecksum`. It walks the requested byte span using the source's 8-bit accumulator / byte-swap accumulation sequence and returns the checksum word for comparison.
- `$85:C754` is `Lufia2SaveUnpackPartyRecord`. It restores HP/MP and experience bytes, equipment bytes, saved fields, six-bit packed values, stat high-bit planes, and packed high pairs. The six-bit sentinel `$3F` expands to `$FF` in the reconstructed field.
- `$85:C8CF` is `Lufia2SaveUnpackCapsuleRecord`. It separates form-field high bits from their low three-bit values and restores packed low bits into capsule word fields.
- `$85:C932` is `Lufia2SaveFlagPartyLevelMismatch`. It compares the saved 24-bit experience and next-level threshold from most-significant byte to least-significant byte; unsigned compare carry means experience is greater than or equal. That condition increments the 8-bit direct-page mismatch counter when the saved level is not exactly 99. The parent clears the counter, calls this helper for seven records, and runs `$81:EC56` when the aggregate is nonzero. Thus the helper's `!=99` test would also flag a synthetic level above 99, while the parent can add at most seven flags in this pass. `tools/save_party_level_mismatch_test.c` executes the real helper for below/equal/above 24-bit boundaries, level 99, level 100, and counter wrap; it verifies the source comparison and byte arithmetic, not that an authored save contains any such record.
- `$85:CBDC` is `Lufia2SaveRestorePartyBaseStats`. It loops over seven party records, selects each saved level, calls the source level/experience helpers, and writes the resulting base-stat values into the selected record.

These source links explain more of the call sequence. `tools/save_state_restore_recovery_test.c` executes actual `$85:C60E` in four controlled routes: valid checksum with Capsule context 6, valid checksum with context 7, valid checksum with a party mismatch that calls `$81:EC56` again, and checksum mismatch that skips party/Capsule preparation and mismatch checks. The checksum child executes actual `$85:DE6C`; the fixture precomputes the expected value with the same helper, stores it for valid routes, and flips one bit for the failure route. Actual `$85:C754` party unpack runs on every checksum-valid route, and `$85:C8CF` Capsule record unpack runs in both clean routes over synthetic packed payload; the mismatch route uses a distinct member-3 party fixture: its packed member-3 payload decodes to level 20 and experience `$010000`, while actual `$85:CBDC` computes threshold `$000194` from synthetic growth tables; the actual `$85:C932` call then triggers the fallback. The actual `$85:CBDC` then reconstructs stat fields and the threshold using actual `$81:F87F/$81:F9E9` children and synthetic growth/base-stat tables; authored growth tables and retail threshold values remain open. `$82:F846` now executes actual equipment rebuild, including the six-slot clear/select/load/accumulate helpers; in the mismatch fixture two synthetic records equip IDs 5 and 9. The `$81:F1C5` child executes actual `Lufia2LoadItemRecord` against synthetic bank-$96 pointer/record data and bank-$9E names; mask bits decode the seven fixture modifier words into the item buffer. The `$81:F789` child executes actual `Lufia2PartyPointersFar`; `$82:994E` executes actual `Lufia2PartyRebuildAllEquipmentStats`, including seven `$81:F4D5` calls over `$0BAD,$0C6B,$0D29,$0DE7,$0EA5,$0F63,$1021`; `$82:C515/$82:C261` execute actual Capsule form/stat helpers. The active scan calls actual `$81:F4E9` in slot-3-to-slot-0 order, skipping empty pointers. Context 6 retains `$C1=$1021`; context 7 switches it to `$10DF`; both calls in a route read that same DP pointer while Y successively names `$0C6B/$0BAD`. The callback sets PB from the child target, and the synthetic bus models the SNES `$80-$BF` low-WRAM mirror. `$82:C261` leaves DBR `$82` through the scan, and `$85:C60E` restores DBR `$7E` at return. The seven `$85:C932` calls execute actual source against synthetic records. This verifies parent branch/order and helper composition under controlled fixtures, not checksum compatibility with an authored save, authored equipment/Capsule data, or retail save behavior.

### Field save-menu caller

`Lufia2FieldRunSaveMenu` prepares field state, writes title state 5, dispatches through the title state handler at `$82:E746`, clears field reload flags, and restores the field context. The title-selection helper file contains separate routines for save selection and title selection mode; those routines are not equivalent to host INI settings or host savestates.

## Hypotheses and unknowns

- Internal menu input codes are not player-facing labels.
- Text pointers, exact YES/NO row labels, slot-empty wording, and confirmation prompt text are not recovered in this report.
- Full call graph and file-specific behavior behind all child boundaries (`$82:EFC5`, host SRAM persistence, load callbacks, and name-entry effects) require separate traces.
- Save/load behavior against a real SRAM fixture, interrupted writes, and host I/O failure injection were not tested.
- This report does not validate title selection, continue/new-game reset behavior, or every load-slot path against original ROM data.

## Reproduction

Read the source files listed above at the exact submodule revision documented in [SOURCE_BASIS.md](../SOURCE_BASIS.md). No ROM bytes are copied into this archive.


## Restore post-load rebuild sequence

The `$85:C60E` verified restore body now resolves the five post-unpack child targets through the pinned function index: `$85:CBDC` restores party base-stat fields; `$81:F789` is the far party-pointer entry; `$82:994E` (`Lufia2PartyRebuildAllEquipmentStats`) walks the seven party records, invoking `$82:F846` then `$81:F4D5` (`Lufia2PartyDerivedStats`) per record; `$82:C515` (`Lufia2CapsuleSetForms`) updates forms for present capsule monsters; and `$82:C261` (`Lufia2CapsuleLoadStats`) builds capsule stats when the capsule context gate is 7. After these calls, `$85:C60E` scans four active-party pointer entries in reverse slot order and calls `$81:F4E9` (`Lufia2PartyStatTotalsFar`) for non-null entries, then checks all seven restored party records through `$85:C932`. The Y pointer gates the call, while `$81:F4E9` consumes the separate DP `$C1` pointer; see the pointer-boundary section above.

The call ordering and destination names are supported by the pinned `src/system/save_state_restore.c`, `src/party/party_records.c`, `src/party/party_equipment.c`, `src/party/stats.c`, and `src/party/capsule.c`, plus `docs/FUNCTION_INDEX.md`. This is a source-level restore trace: concrete save records, table payloads, and ROM/runtime confirmation remain unavailable in this workspace. The function index names do not by themselves establish every helper's complete gameplay semantics.


## Save payload field-state byte ranges

The pack and restore routines use the same sequential field prefix beginning at `$7E:3BC8`. The first five bytes are copied through the DP long pointer initialized to `$7E:0BAD`, the next five map to `$7E:0A7B..0A7F`, the next `$EA` bytes map to `$7E:0A8A..0B73`, and the following `$100` bytes map to `$7F:F080..F17F` (`WRAM_UNK_7FF080`). Thus the field-state/item-count prefix occupies `$1F4` bytes and ends immediately before the per-member record stream at save-buffer offset `$01F4` (`$7E:3DBC`).

This is a byte-range and copy-direction fact from `src/system/save_state_pack.c`, `src/system/save_state_restore.c`, and `src/system/wram.h`. It does not assign gameplay meanings to the first five pointer-target bytes or the packed item-count array beyond the named copy destination. Remaining record/tail bytes are covered by the adjacent report sections; the 36-byte unexplained checksum-covered region remains unresolved.


## Search boundary for the 36-byte gap

A whole `lib/lufia2-decomp` search for `3bc8`, `SAVE_RECORD_DATA`, and `SAVE_RECORD_SIZE` finds the payload base/size references in `src/system/save_state_pack.c` and `src/system/save_state_restore.c`, with no additional matching direct literal use in another source file. This supports the bounded statement that the modeled pack/restore functions do not directly write or consume the remaining 36 bytes. It does not prove that no computed pointer, indirect bus access, or unmodeled runtime path reaches them. The 36 bytes therefore remain unidentified checksum-covered state; they are not labeled padding or assumed zero.


## Sequential pack cursor accounting

The source-level pack cursor now closes the directly written prefix with exact offsets (all ranges are relative to `$7E:3BC8`; end offsets below are exclusive):

| Payload range | Size | Producer |
| --- | ---: | --- |
| `$000..$1F4` | `$1F4` (500) | field/header/item-count prefix |
| `$1F4..$39F` | `$1AB` (427) | seven `$3D`-byte party records at `$85:CA22` |
| `$39F..$3B6` | `$17` (23) | capsule record at `$85:CB7B` |
| `$3B6..$3F5` | `$3F` (63) | saved capsule stats tail |
| `$3F5..$411` | `$1C` (28) | saved battle submenu choices |
| `$411..$435` | `$24` (36) | checksum-covered, no identified pack writer or restore consumer |

The first five sizes sum to `$411` bytes. The checksum length is `$435`, so the remaining `$24` bytes are exactly the suffix shown. Sizes follow the cursor increments and bounded loops in `save_state_pack.c`, `save_party_pack.c`, and `save_capsule_record.c`; tail lengths follow the save/restore tail copy loops and WRAM counts in `wram.h`. This establishes where the modeled sequential path stops, not what the suffix means. Computed or indirect accesses are still not excluded, and the 36 bytes are not asserted to be padding or zero.


## Save-copy API call-site follow-up

A whole-source call-site search for `Lufia2SaveCopyBuffer` and `Lufia2SaveCopyRecordTail` found only the two pack-side calls for field state/item counts and the two pack-side calls for Capsule stats/submenu choices, plus their corresponding two restore-side calls apiece. No other decomp-source caller of these generic cursor-based copy helpers was found. This narrows the modeled serializer path: the unexplained `$24`-byte suffix is not omitted because another caller of these copy APIs fills it. The result does not rule out a computed direct bus write, a child with an independently derived address, or a runtime path outside the modeled C source; the suffix remains checksum-covered but unidentified.

## Empty-slot name entry and initialization boundary

`Lufia2SaveRunSlotActions` at `$82:EA3B` polls the menu and passes the selected list index to `$80:905F`. On carry set, the routine enters the empty-slot branch: it calls `$86:8B32` and `$82:838F`, clears direct-page `$22` (the save member index), calls `$82:9971`, pulls X, clears `$7E:0B51`, and enters `Lufia2MenuNameEntryActions`. On carry clear, it follows the existing-slot branch and eventually calls `$80:9099` with the selected slot index, updates the low two SRAM header bits, then returns through the existing-file flow.

`Lufia2MenuNameEntryActions` initializes `$7E:155B`, runs the name-entry setup/draw helpers, then polls input. The code-8/code-4 action reaches `$82:EC53` only when the child at `$82:ECAF` leaves carry clear; the routine first calls confirmation helper `$80:953B` and child `$86:8B32`. This establishes a source-level name-entry return site, but this function itself does not call `$81:EC56` or a save writer.

The address `$81:EC56` is `Lufia2InitializeDefaultRecords`. Its behavior is independently mapped above. Besides the saved-state restore callers `$85:C60E` and `$85:C74D`, the field-session startup reaches it through `$83:ACB7` → `$83:ADCA` (`Lufia2FieldResetScene`) → `$81:EC35` (`Lufia2StartDefaultRecords`) → `$81:EC56`. The reset wrapper calls `$81:EC56` before the title/save-selection fork, so default records are initialized before the empty-slot name-entry route. The remaining unknown is whether later session children change any of those defaults before the first field-loop frame.

**Evidence class:** these branches and calls are confirmed in the pinned decompilation/recompilation source at the revision in `SOURCE_BASIS.md`. The address join is also present in `docs/FUNCTION_INDEX.md` and the checked-in USA disassembly listing. There is no mounted exact ROM or runtime trace in this workspace, so this is not a claim about a tested playthrough.

### Outer field/menu dispatcher boundary

The field caller `Lufia2FieldRunSaveMenu` at `$83:8386` prepares the field save context, clears direct-page `$6A`, writes `$05` to direct-page `$30`, and calls `$82:E746` (`Lufia2TitleStateDispatch`). That dispatcher indexes an inline bank-$82 target table using `$30`, then hands off to the selected target. This confirms the field save-menu entry reaches a state-table boundary, but the table-selected continuation after name entry cannot be assigned from the C control flow alone. The table bytes and state value after `$82:EC53` still need a listing/ROM-backed data join.

### State-$05 table target from the USA listing

The checked-in USA listing can be assembled with `scripts/program_listing.py`; the resulting code image has `$82:E746 = LDA $30; JSR $8028`. The inner dispatcher uses the JSR return address as the base for its inline 16-bit table and computes the selected byte offset as `2 * state + 1`. For the field caller's state `$05`, that selects the word at `$82:E755`, bytes `61 E8`, hence target `$82:E861` in bank `$82`.

The pinned function index identifies `$82:E861` as `Lufia2MenuOpenAlternateSaveSelection`. Its source calls `$82:E8DE` (save-selection preparation), `$82:8069`, writes `$01` to `$7E:155A`, calls `$82:E8B2` (save-selection loop), then runs the common finish path. This closes the dispatch target for the field save-menu entry. It does not expose the state byte/table path after `$82:EC53`; that remains a separate unresolved continuation.

**Reproduction:** From the upstream submodule root, `python3 -c 'import sys; sys.path.insert(0,"scripts"); import program_listing; from pathlib import Path; b=program_listing.assemble(Path("recomp/program/usa.asm").read_text()); print(b[0x16755:0x16757].hex(" "))'` prints `61 e8`. The assembler fills unlisted asset regions with zero; this claim is only about the table bytes present in the checked-in USA program listing, joined to the verified source address map, not a byte comparison against the user's separate ROM.

### Follow-up mode table after state-$05 entry

`Lufia2MenuOpenAlternateSaveSelection` calls `$82:E8B2`. That routine copies direct-page `$30` into `$7E:1558`, calls `$82:F660`, reloads `$7E:1558`, and dispatches through `$82:E8CB`. The USA listing at `$82:E8CB` starts with `JSR $8028`; its inline table includes bytes `F4 EA` at `$82:E8D8`. If the mode reaching this dispatch is still `$05`, the selector's `2 * state + 1` lookup reads `$82:E8D8` and targets `$82:EAF4`, which the function index identifies as `Lufia2SaveRunSelection`.

The direct recovered path therefore establishes: field state `$05` → `$82:E861` → `$82:E8B2` → mode-table dispatch; the mode-5 table entry is `$82:EAF4` (`Lufia2SaveRunSelection`). `$82:E8B2` reloads the mode after `$82:F660`. The helper copies field and inventory buffers into disjoint snapshot ranges and does not write `$7E:1558`, so the mode-5 edge remains `$82:EAF4` for this traced helper path. This is a source/listing-derived menu route and does not prove a new-game transition or the name-entry path's continuation.

### Empty-slot name editor writes and return edge

The empty-slot branch at `$82:EA84–EA94` clears direct-page `$22`, calls `$82:9971`, then tail-jumps to `$82:EBF2`. `$82:9971` (`Lufia2PartySelectActiveEquipmentMember`) reads the selected slot index from DP `$22`, uses it to read a word from `$7E:0A80 + 2*slot`, and stores that word in DP `$2A`. The name-entry routines use DP `$2A` as their base pointer.

`Lufia2MenuInsertNameEntryCharacter` at `$82:F523` rejects insertion when the list count is 5. Otherwise it resolves the selected grid cell through the bank-$8E character table at `$8E:CB9F` and stores that byte at `DP[$2A] + currentCount`. It then calls the glyph renderer and increments the count. `Lufia2MenuRemoveNameEntryCharacter` decrements the count, clears the corresponding byte at `DP[$2A] + newCount`, and clears the final display tile. These are source-level mutations to the selected record and the name-entry UI state; no name-table values are asserted here.

For the entry route that tail-jumps to name entry from `$82:EA3B`, the successful action path reaches the native `RTS` at `$82:EC53`; the USA listing confirms that this returns to the `$82:EA35` call site. `Lufia2SaveRunMenuActions` then tests carry: carry clear returns from that menu action, while carry set resumes its input loop. The other entry route from `$82:E9D5` tail-jumps directly to `$82:EBF2` and has a different return address, described below. The return carry comes from the last child call on the name-entry confirmation path and is not given a player-facing meaning in this report. The name-entry routine itself does not call the save writer or `$81:EC56`; the enclosing field-session reset has already invoked `$81:EC56` before opening this menu. The return still does not establish a subsequent SRAM write.

### Mode-$00 caller and carry-dependent menu exit

The same `$82:E8CB` listing table has `$41 E9` at `$82:E8CE`, so mode `$00` targets `$82:E941` (`Lufia2SaveOpenMenu`) when that mode reaches the dispatch. The routine at `$82:E941` prepares the save window and calls `$82:E9D5` (`Lufia2SaveRunMenuActions`). At entry, `$82:E9D5` compares `$7E:09C2` with 6. If it is not 6, it calls `$82:EA3B` (`Lufia2SaveRunSlotActions`); the empty-slot branch there can tail-jump to `$82:EBF2`. Its `$82:EC53` RTS returns to `$82:EA38`, where carry clear returns from `$82:E9D5` to `$82:E95C` and carry set resumes the menu input loop.

If `$7E:09C2` is 6, `$82:E9D5` skips `$82:EA3B` and enters its own input loop. On its confirm path it clears DP `$22`, calls `$82:9971`, copies the menu list index to `$7E:0B51`, and tail-jumps directly to `$82:EBF2`. The name editor's `$82:EC53` RTS then returns to `$82:E95C`, the call site in `$82:E941`; it does not return to `$82:EA38`. `Lufia2TitleLoadSaveSelectionBits` sets `$7E:09C2` to 6 when the selected SRAM slot is empty, so this direct route is the source-established branch for an empty slot selected through that title-selection setup.

After the `$82:E9D5` child returns, `$82:E941` returns to its own caller at `$82:E95C`. The confirmation child's carry is retained as a branch input, but the menu layer does not assign it a player-facing meaning. This mode-$00 chain is distinct from mode `$05` → `$82:EAF4` (`Lufia2SaveRunSelection`). Both table lookups use `$82:E8CB` after `$82:F660`; the now-mapped helper leaves the mode byte `$7E:1558` untouched. The mode-$00 path has two different name-entry routes: `$7E:09C2 == 6` tail-jumps directly from `$82:E9D5`, while other values call `$82:EA3B`, whose own empty-slot test can also tail-jump to the editor. Neither route proves a later SRAM write; the title state `$00` empty-slot route is followed into field-session setup below.

## Outer title and field caller boundary

The post-menu callers separate the title path from the in-field save path:

- `Lufia2TitleOpenSaveSelection` (`$82:E75D`) calls save-selection preparation, the `$8E:E6EA` child, clears the selection-reference word, runs `$82:8069`, sets `$7E:155A` to 0, and calls the shared `$82:E8B2` mode dispatcher. When that returns normally, it calls `SelectionCallerFinish`, which tests bit `$80` of `WRAM_PLAY_TIME_FRAMES`, then returns at `$82:E77B`.
- `Lufia2MenuOpenAlternateSaveSelection` (`$82:E861`) does related setup, sets `$7E:155A` to 1, and calls the same mode dispatcher. Its normal return also goes through `SelectionCallerFinish`, then returns at `$82:E87A`.
- The field save-menu caller `Lufia2FieldRunSaveMenu` sets title-state byte `$30` to `$05`; after the state dispatch returns, it clears field reload flags and calls `$83:85DC` (`Lufia2FieldReloadMap`) before fading in. The reload path loads the map header and rebuilds scene actors without calling `$83:ADCA` (`Lufia2FieldResetScene`), so the descriptor bytes restored by `$8E:B993` remain the staging inputs to that rebuild. The actor-array spans and load ordering are traced in [the actor map-record/save lifetime report](field-actor-map-record-and-save-lifetime.md). This remains separate from title state `$00`.

None of these outer wrapper bodies directly calls `$81:EC56` (default-record initialization), a save writer, or `Lufia2FieldBeginSessionSetup`. The shared `$82:E8B2` snapshots buffers, dispatches its mode handler, then clears menu layers and display requests with frame waits; those post-handler effects are now mapped at source level. The title state `$00` empty-slot return is followed below through the session selector into the field loop. It does not directly call `$81:EC56` or a save writer.


### `$82:F660` field and inventory snapshot

The shared child at `$82:F660` is `Lufia2MenuSaveFieldBuffers` (`src/menu/menu_context_services.c`). With its expected CPU widths (A 8-bit, X/Y 16-bit, decimal clear), it performs two byte copies:

- `$7E:0100..$7E:11D7` (4,312 bytes, the low OAM/field buffer span) → `$7E:93C0..$7E:A497`.
- `$7F:F080..$7F:F1DA` (347 bytes, the packed inventory-count span) → `$7E:A498..$7E:A5F2`.

The sizes come from `WRAM_UNK_7E93C0_COUNT` and `WRAM_UNK_7EA498_COUNT` in `src/system/wram.h`. The matching restore helper `Lufia2MenuRestoreSavedFieldBuffers` at `$82:F682` copies those spans back in the reverse direction (`src/menu/menu_record_services.c`). The 72-byte save-menu preview begins at `$7E:A5F3`, immediately after the second snapshot, so these copies do not overwrite that preview. The snapshot destinations also do not overlap `$7E:1558`; consequently the `$82:E8B2` caller's mode byte is not changed by `$82:F660` itself.

This closes the earlier uncertainty specifically for the `$82:F660` edge: mode `$05` written by the field caller survives this helper and reaches the `$82:E8CB` mode table, whose checked-in listing entry dispatches to `$82:EAF4`. It does not resolve effects of later child calls in `$82:E8B2`, nor prove a new-game initialization or the first gameplay-scene handoff.

**Reproduction:** inspect `src/menu/menu_context_services.c` (`Lufia2MenuSaveFieldBuffers`), `src/menu/menu_record_services.c` (`Lufia2MenuRestoreSavedFieldBuffers`), and the listed WRAM constants in `src/system/wram.h`. These are pinned source findings; no separate-ROM runtime comparison was performed in this pass.


### Selection cleanup after the mode handler returns

`Lufia2MenuRunSaveSelection` (`$82:E8B2`) performs these calls in order: `$82:F660` snapshots, `$82:E8CB` dispatches the selected mode handler, `$82:838F` clears menu layers, `$82:93C2` waits for another NMI frame-counter change, and `$86:8DBB` clears display-request state. The latter calls occur only after `$82:E8CB` returns; they are menu teardown, not the initial new-game handoff.

`$82:838F` (`Lufia2MenuClearLayers`) writes zero words across `$7E:2000..$7E:27FE` and `$7E:3000..$7E:37FE`, sets the redraw flags to `$88`, and invokes `$82:93C2` through its redraw-wait boundary. `$82:93C2` saves the incoming accumulator and processor status, switches A to 8-bit, and polls direct-page NMI frame counter `$00` until it changes; its source model caps polling at 65,536 iterations and then hands off at `$82:93C8` if no change is observed. On success it restores status and A and returns at `$82:93CE`. `$86:8DBB` then clears HDMA enable `$420C`, direct-page menu input/frame/layer/palette/tilemap request bytes, and the four bytes at `$7E:1565..$7E:1568`.

This closes the effects of three post-dispatch children at source level. If any of these waits or children exits through a non-return boundary, later cleanup is not reached on that execution. The original ROM's frame timing and these boundary paths have not been compared against a separate ROM/runtime capture.


### Title state `$00` to empty-slot name entry and return

The `$82:E746` title-state dispatcher has an inline table in the checked-in USA listing. Its first word is `$E74B = 5D E7`, so state `$00` targets `$82:E75D` (`Lufia2TitleOpenSaveSelection`). This is the title-selection caller, distinct from the in-field caller's state `$05` → `$82:E861`.

For the empty-slot case traced above, `$82:E75D` loads the selected SRAM slot state through `$82:E998`; the empty-slot result sets `$7E:09C2` to 6. The caller sets inner mode `$7E:1558` from DP `$30` (state `$00`) and enters `$82:E8B2`. `$82:F660` does not alter that mode. `$82:E8CB` therefore selects `$82:E941` (`Lufia2SaveOpenMenu`), whose `$82:E9D5` action loop sees `$7E:09C2 == 6` and, on confirm, tail-jumps to name entry `$82:EBF2`.

After the editor's `$82:EC53` RTS, control resumes at `$82:E95C` in `$82:E941`; that wrapper returns to the `$82:E8CB` dispatch, which then returns to `$82:E8B2`. The shared dispatcher performs its post-handler layer/frame/display cleanup and returns to `$82:E75D`; that caller runs `SelectionCallerFinish` and returns at `$82:E77B` to the code that invoked `$82:E746`. The title-state caller then resumes `$83:ACB7` (`Lufia2FieldBeginSessionSetup`); that continuation is mapped below. The routine had already called `$81:EC56` through its pre-menu scene reset. No SRAM write is established on the name-entry path.

**Listing reproduction:** in `recomp/program/usa.asm`, the `$82:E746` block begins with `LDA $30; JSR $8028` and the inline targets start `5D E7 7C E7 ...`; state `$00` uses the first word `5D E7` → `$E75D`. This is a checked-in listing/source join, not a byte comparison to a mounted ROM.


### Startup evidence for title state `$00`

The checked-in USA listing also contains an outer entry sequence that executes `STZ $30; STZ $31; JSL $82E746` (listing lines 46809–46812). Since DP `$30` is the state input consumed by `Lufia2TitleStateDispatch`, this is direct listing evidence that this entry invokes the title dispatcher with state `$00`; the table above maps it to `$82:E75D`. The listing resumes at `$83:AD1C`; the caller continuation is now joined through `$83:ACB7` to the field loop for the empty-slot index branch, as documented below.


### Empty-slot result into field-session setup

`$83:ACB7` is `Lufia2FieldBeginSessionSetup`, the target of `Lufia2StartFieldSystem`. When direct-page `$47` bit `$80` is set, it enters `RunSessionSelection`: after setup children it clears DP `$30/$31` and calls `$82:E746`, which dispatches title state `$00` to `$82:E75D`. On return from the title/menu call, the routine tests bit `$80` of `$7E:0B51`.

The empty-slot branch in `$82:E9D5` copies `WRAM_MENU_LIST_INDEX` into `$7E:0B51` before entering name entry. The save UI has four slot previews (`SAVE_PREVIEW_COUNT = 4` in `src/menu/save_menu_build.c`), and the same list index is passed as the slot selector to `$80:905F`; for these four slot IDs, the stored value is `$00..$03`. Thus bit `$80` is clear and `RunSessionSelection` takes `SelectSessionDestination`, rather than the saved-session resume branch. The destination selector tests mask `$02`. Slot indices `$00/$01` select `SessionDestination(map=3, parameter=2, position=3)`; indices `$02/$03` select `SessionDestination(map=$68, parameter=2, position=3)`. Both branches write destination parameter 2, destination X 3, and reload flag 1. The source does not identify why slot-index bit 1 selects map `$68` or provide its human-readable map name.

`PrepareSessionMap` processes this destination, installs session position/actors, and reaches `StartSessionMap`; its normal completion hands off to `$83:8000` (`Lufia2FieldRunLoop`). This gives source-level paths from empty-slot name entry to the field loop: slot indices `$00/$01` route through map ID 3 and `$02/$03` through map ID `$68`. The listing/source does not identify the human-readable map name here, and no separate-ROM runtime comparison was made. The direct `$81:EC56` call occurs earlier in the same session startup, through `$83:ADCA` → `$81:EC35`, before title selection. Later mutations of those initialized records before the field-loop handoff remain open.

**Reproduction:** inspect `$83:ACB7`/`RunSessionSelection`/`SelectSessionDestination`/`PrepareSessionMap` in `src/field/field_session_setup.c`, `$80:8000` in `docs/FUNCTION_INDEX.md`, the empty-slot store in `src/menu/save_menu_dispatch.c`, and the four-slot constant in `src/menu/save_menu_build.c`. The list-index domain conclusion uses the four save slots and their slot-selector call; keep the exact ROM row values marked as listing/source-derived until runtime data is available.


### Default-record initialization occurs before title selection

The previous call-site note was incomplete because `$83:ADCA` reaches the initializer through a child-call wrapper rather than a direct C call expression. The verified source chain is `$83:ACB7` (`Lufia2FieldBeginSessionSetup`) → `$83:ADCA` (`Lufia2FieldResetScene`) → `$81:EC35` (`Lufia2StartDefaultRecords`) → `$81:EC56` (`Lufia2InitializeDefaultRecords`). `$83:ADCA` executes before the DP `$47` branch that can enter title/save selection. `$81:EC35` calls `$81:EC41` first, then `$81:EC56`; both calls are represented by pushed child frames in the C model and by `JSL` in the checked-in USA listing.

`$81:EC56` clears and points the default-record buffers, copies default party IDs and inventory, unpacks seven default party records, writes the capsule-context sentinel, then runs the inventory/menu services listed above. Therefore, the empty-slot title/name-entry route does reach initialized default records, but this initialization precedes the menu; the editor's typed name is then stored into the selected party record. The valid-slot path later restores saved records through the separate `$85:C60E` path. This establishes ordering, not a byte-for-byte result for the absent ROM data or all later session mutations.

`tools/default_records_initialize_test.c` now executes the actual initializer with synthetic bank-$85 defaults and a modeled SNES WRAM-port clear. Four `$81:F7BD` lookups and seven `$81:ED8E` member unpack calls run as actual source; the harness verifies their ordering and the resulting party-ID/pointer layout, capsule sentinel, and gold/inventory staging. Its final `$81:F1C5/$82:994E/$82:C261` calls remain controlled child boundaries. This is composition coverage for the initialization path, not a check of retail default bytes or complete service effects.

An instrumented run of the synthetic harness initially observed DBR `$FF` at the first final-service boundary after entering `$81:EC56` with DBR `$7E`; S returned to `$1FF0`. The trace localized writes to `$7E:1FF0` to `MemberRecordByte` during member identity restoration. That first fixture had initialized the `$85:9EBA` pointer table but not the inline source payloads. A temporary trace of the seven actual `$81:ED8E` entries showed source offsets `$B2AC,$B2C9,$B2E6,$B303,$B320,$B33D,$B35A`: start `$85:B2AC`, stride `$1D`. Since `RestoreMemberIdentity` scans until `$FF`, the zero-filled synthetic payloads produced an unterminated-name scan and writes through the stack mirror; DBR `$FF` was fixture corruption, not evidence of a source helper register defect.

The archived harness now seeds seven 29-byte synthetic payloads at those inline source offsets, places `$FF` at name offset 10, and asserts that `$81:EC56` restores DBR `$7E`. The focused strict-warning harness passes, and `run_synthetic_c_harnesses.py` passes all 140 C harnesses plus resource-codec smoke (141 programs total). The three tail services remain controlled stubs. This closes the fixture-induced DBR anomaly for this synthetic case only; it does not validate the omitted retail payload, original-ROM register behavior, or the reverted restore-parent composition attempt.

The corrected fixture also enabled a bounded parent integration. `save_state_restore_recovery_test.c` runs actual `$81:EC56` at the pre-check `$85:C60E` child boundary and again at the level-mismatch fallback, including actual `$81:F7BD` table lookups and seven `$81:ED8E` member unpacks on each initializer call. Its three tail services also execute actual source: `$81:F1C5` item-record loading, `$82:994E` equipment/stat rebuilding (including nested slot/item/modifier calls), and `$82:C261` Capsule-stat loading. Explicit counters assert one of each service for every initializer invocation. All four restore routes pass. In the valid-checksum mismatch case, the assertions distinguish values captured before fallback (decoded level 20, experience `$010000`, threshold `$000194`) from the final state after default reset (three party slots, IDs 0–3, four default pointers, cleared equipment, zero experience). The parent coverage uses synthetic default, item, and growth-table bytes; it does not exercise the missing retail payload or establish original-ROM parity.


The initializer data source `$85:B2A1` is outside the checked-in USA code listing (bank `$85` begins at `$85:B452`); the listing assembler zero-fills omitted payloads. Therefore source control flow proves when and how defaults are installed but cannot supply their original names, stat values, inventory item IDs/counts, or complete 2,024 WRAM-port writes. The current `/workspace` also contains no mounted `.sfc`/`.smc`/ROM archive.


On the normal map-3 setup path, `$83:B5AD` selects the map's scene-record base/bank before `StartSessionMap`. Its reload-bit-0 branch calls `$80:C12E` with A=`$02` (from `$7E:05B8`) and X=`$0004`; the finder compares A against keys in the map-specific scene-record list. The returned Y is written to `$7E:09B7`, then event-control setup `$83:BB76` and text-engine step `$80:9CB8` run before the field-loop handoff. The lookup algorithm is source-mapped; presence/value of key `$02` and the selected script bytes are not available without the map-3 payload.


The map-specific scene-record pointer table at `$87:8010` is also omitted from the checked-in USA listing (there is no bank-$87 `org` section). Thus the source can identify the map-ID index and record-search key but not the Map 3 base/bank or initial script target.

## Cross-system `$7E:0B51` state byte

A whole-source direct-reference census in the pinned C decomp gives three writers and three consumer families for `$7E:0B51`:

- Cold guest startup clears WRAM `$0000..$1DFF` with 16-bit stores, which covers this byte before title selection.
- The title empty-slot/name-entry branch stores the selected four-slot list index (`$00..$03`) here.
- The field save-menu empty-slot branch clears it; the valid-slot load branch uses TSB with `$80`, setting the resume bit while preserving low bits.
- Field session setup tests bit `$80` for resume versus new destination, then tests mask `$02` for map `$03` versus `$68` when bit `$80` is clear.
- The alternate-scene path reaches `$8E:B2EE` from the `RunAlternateScene` call site `$80:BACE`; the text-command case `$80:BAC9` also starts it at child-call site `$80:BAD1`. At alternate-display entry, before loading its display resource, the code updates SRAM `$70:0000` only when mask `$02` of `$0B51` is clear; it shifts the byte and uses original bit 0 (carry) to choose whether to clear SRAM flag `$04` and set `$08`, or clear `$08` and set `$04`. The exact visible option label and full flag semantics are not identified here.
- Battle results tests mask `$03`; any nonzero low value enters the experience/gold scaling path. The shift-and-clamp arithmetic is documented in the [enemy reward report](battle-enemy-rewards-exp-gold-and-drops.md).

For the direct title empty-slot path, the same `$00..$03` value therefore selects the destination branch and is later read by battle result scaling: slot indices `$00/$01` select map `$03`; `$02/$03` select map `$68`; indices `$01..$03` satisfy the reward-scaling gate. This is a source-level dataflow implication, not a confirmed player-facing mode or balance rule. The valid-load TSB path preserves whatever low bits already exist; cold startup clears them, but field-menu and indirect/runtime mutations can make other call contexts differ. C and USA-listing searches found only these direct access sites; computed-pointer writes are not excluded. No ROM or battle runtime was used.

## SRAM header low-nibble data path

The first byte at SRAM `$70:0000` has distinct source consumers and writers that clarify how the alternate-display flags persist:

- `Lufia2TitleLoadSaveSelectionBits` shifts right twice, masks with `$03`, and stores SRAM bits `$02..$03` as a value `$00..$03` at WRAM `$7E:1559` (the first byte of a 32-entry field object-kind array). It separately masks `$700000` with `$03` and passes that slot index to `$80:905F`.
- `Lufia2SaveRunSlotActions` replaces only SRAM bits `$00..$01` with the selected slot index, preserving bits `$02..$07`. `Lufia2SaveWriteGameFile` copies only the header's low nibble to save-record byte 0; the high nibble is used by save-file validity/empty checks.
- The alternate-display update at `$8E:B2EE` can change bits `$02/$03` of `$700000`: when `$0B51 & $02` is clear, source bit 0 chooses encoded value `$08` or `$04` while the opposite bit is cleared. Those values are therefore read back as the two-bit value placed in `$1559` on a later title selection.

This confirms the byte-level persistence and the transfer into `$1559`, but `$1559` is reused by save-menu and field-object phases. In title save-menu mode `$7E:1558 == 0`, `Lufia2SavePrepareSlotDisplay` reads `$1559` to set its initial cursor row to stored value plus one and doubles the value to index `ROM_SAVE_WINDOW_STYLES_LONG`; the table contents are not identified here. The field memory map records `$1559` as the first entry of the 32-slot object-kind array, and `Lufia2FieldApplyObjectParameters` later compares that array against a requested kind. On the traced title-to-field destination path, the value is consumed by the save menu, then the first field map reload calls the scene-actor rebuild, which writes `$FF` to all 32 kind slots before the field loop. The persisted value therefore does not remain in object-kind slot 0 through that traced handoff. This does not identify the visible option behind the alternate display or all other contexts. Do not infer more from `$04/$08` than the proven two-bit value transfer and save-menu cursor/style lookup. No ROM data or runtime save cycle was available.

## SRAM slot base and fixed header alias

`Lufia2ResolveSaveFileAddress` at `$80:91D3` maps the incoming 8-bit file index to X by `XBA`, loading zero into the low accumulator byte, switching A to 16-bit width, and shifting left three times. With index in the high byte after `XBA`, the result is `index * $0800`. The save routines set the long-pointer bank to `$70`, so the four selected slot bases are:

| File index | Long SRAM slot base |
| ---: | --- |
| 0 | `$70:0000` |
| 1 | `$70:0800` |
| 2 | `$70:1000` |
| 3 | `$70:1800` |

The bounded address arithmetic comes from `src/system/save.c`; each slot occupies `$0800` bytes and the erase path clears `$700000..$701FFF` (four slots / 8 KiB). `Lufia2ReadGameFile` resolves the selected base and reads its seed at `base+1`, payload at `base+$0004..$07FF`, then header at `base+0`. `Lufia2ClearGameFile` resolves the selected base and writes `$F0` at that base. `Lufia2SaveTestFileHighFlags` and checksum validation likewise use the resolved slot index.

Some header operations are fixed-address accesses rather than selected-slot accesses. `Lufia2TitleLoadSaveSelectionBits` reads `$70:0000` directly for both the low two-bit selection value and bits `$02/$03`; it does not first resolve a selected slot. `Lufia2SaveWriteGameFile` also reads `$70:0000` directly, masks its low nibble, then stores that nibble at offset 0 of whichever slot was resolved for the write. Therefore the persistent selection/header byte at `$70:0000` is physically the first header byte of slot 0, and a write to slots 1–3 copies its low nibble into the target slot header. This is a byte/address relation, not evidence for the UI meaning of the bits or for a separate SRAM control record. Slot 0's header being both a save header and the fixed source of selection bits is confirmed by these access paths; broader authored intent remains unknown. No ROM or live SRAM fixture was available.

## Fixed `$70:0000` writer census

The direct-source census finds these operations on the fixed byte at `$70:0000`, distinct from slot-indexed accesses:

| Source path | Effect on fixed byte | Evidence / limit |
| --- | --- | --- |
| `SaveMenuWriteSelectedFile` (`src/menu/menu_save_erase.c`) | Replaces bits `$00/$01` with the selected list index, preserving bits `$02..$07` (`header & $FC | index`). | Normal save-selection path; the source call chain is mapped in this report. |
| `Lufia2SaveRunSlotActions` (`src/menu/save_menu_dispatch.c`) | Performs the same low-two-bit replacement after an existing-slot load. | Source path mapped; later title selection reads these two bits directly from slot 0's header. |
| `Lufia2FieldDiagnosticsControl` (`src/field/field_diagnostics_control.c`) | Reads the low two bits for its file selection and writes the selected file index while preserving the upper six bits. | Diagnostic control source path; ordinary retail reachability is not established by this report. |
| `UpdateDisplaySaveFlags` (`src/text/alternate_display.c`, `$8E:B2EE`) | If `$0B51 & $02` is clear, replaces one of bits `$02/$03` with `$04` or `$08`, clearing the opposite bit and preserving other bits. | Called from a mapped alternate-scene path; visible option label remains unknown. |
| `BootSaveMemoryResponds` (`src/system/boot.c`) | Saves the byte to DP `$54`, temporarily stores zero, compares `$70:0000` with mirror `$70:2000`, and restores the saved byte only on equality. | SRAM-presence/mirror test, not a persistent flag update on the successful path. The source exits on failure before the restore store; hardware behavior on that branch is not inferred. |
| `Lufia2SaveRunEraseSelection` and `Lufia2ValidateSaveFiles` | Erase first zeros all `$2000` bytes; validation then writes empty header `$F0` at each resolved slot base, including slot 0 / `$70:0000`. | Source path and four-slot validation order are mapped above. |

`Lufia2WriteGameFile` additionally reads the fixed byte and copies its low nibble into the selected record's header; this mutates `$70:0000` only when slot 0 itself is the target. `Lufia2ReadGameFile`, the high-flags probe, and checksum validation read a resolved slot base; title selection, save-menu flag updates, alternate-display state, and the boot check use the fixed slot-0 address. This census covers direct constant-address source accesses found by search. Computed aliases or host-side writes are outside that direct-reference claim; no live SRAM trace was available.

## `$7E:1559` title-to-field lifetime

`Lufia2TitleLoadSaveSelectionBits` writes `(SRAM[$70:0000] >> 2) & 3` to `$7E:1559`. In the title menu branch where `$7E:1558` is zero, `Lufia2SavePrepareSlotDisplay` reads that byte twice: it writes `value + 1` to `SAVE_INITIAL_CURSOR_ROW`, then uses `value * 2` as the index into `ROM_SAVE_WINDOW_STYLES_LONG` at `$82:EF AF`. The code path applies no range check before this lookup. The checked-in `recomp/program/usa.asm` listing shows the `LDA $82EFAF,X` reference, then resumes at `org $82EFB5`; it does not include bytes for `$82:EF AF..$82:EF B4`. That six-byte gap is consistent with three 16-bit table entries, but the bytes themselves and the actual style meanings are not present, so this is not a confirmed table decode. If the stored two-bit value is 3, the source computes offset 6 and reads starting at `$82:EF B5`; whether that value occurs in authored SRAM and what that read represents are unknown. This is a concrete save-menu use, separate from the byte's later address alias with the field object-kind array.

The empty-slot/session destination path reaches `StartSessionMap` and then calls `$83:85DC` (`Lufia2FieldReloadMap`) at child site `$83:B427`. That reload calls `$83:A76D` (`Lufia2FieldRebuildSceneActors`) at child site `$83:8649`. `Lufia2FieldRebuildSceneActors` iterates the 32 object slots from 31 down to 0; `PrepareSceneObject` stores `$FF` to `$7E:1559 + X` unconditionally before checking the slot's object-state bit. Thus slot 0 is reset on the final iteration, before the field loop handoff at `$83:8000`. This closes the traced title-value lifetime through the new-session path: it is used by the save UI and then overwritten before ordinary field-loop execution. It does not exclude other paths or indirect writers outside the mapped calls, and no ROM/runtime observation was made.


## Save-window style-table listing gap

The USA listing contains `LDA $82EFAF,X` but skips to `org $82EFB5`, omitting bytes `$82:EF AF..EF B4`. Three 16-bit entries are a layout hypothesis only; the two-bit input is not clamped in the mapped menu code, leaving index 3's read unresolved. No table content or retail label is asserted.


## Synthetic save-menu selection path

`tools/save_menu_selection_path_test.c` executes actual `Lufia2SaveRunSelection` with synthetic child returns. One confirmation case follows the 19-call save route, verifies the selected slot index is passed to the `$80:90C9` writer child, and checks that the low two bits of the SRAM header at `$70:0000` are replaced by the selected slot while upper bits remain. A second case follows the 8-call cancel route and verifies the SRAM header is unchanged. Both cases check caller stack and bank restoration and exact child order.

The `$80:90C9` file writer and other child routines are boundary stubs; this does not exercise RNG/SRAM encoding, I/O failures, preview contents, or original save data. It validates menu orchestration and slot-header mutation only.
