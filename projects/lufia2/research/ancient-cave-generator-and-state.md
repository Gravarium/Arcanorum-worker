# Ancient Cave generation, reset, and item carry

Source inspected at root revision `8c0c315d036ce38f48c18c1c766c78c7082e180b`, especially `lib/lufia2-decomp/src/cave/`, `cave/wram.h`, and the cave function metadata.

## Map-generation structure

- The generator clears a 256-byte room grid and 256-byte shape grid in bank `$7F`. The room grid is a 16×16 array; interior candidate rows use cell indices `$10` through below `$F0`, leaving a border.
- Room/corridor linking uses cell IDs and flag bits in the grid, a worklist in bank `$7F`, and explicit merge/fill passes. Room geometry is then converted into block/tile data, with decoration and tile-set selection from keyed tables.
- Generated map header sections are written at `$7F:F200` (entrance/stairs), `$7F:F400` (15-byte linked-room records), `$7F:F600` (8-byte room-point records), and `$7F:F800` (4-byte chest records). Header sections use `$FF` termination.
- Object placement checks the start/stairs and already placed objects. Chest placement has a separate proximity check. The generator has dedicated paths for story/scroll chests, room chests, equipment, consumables, and spells.

## Item selection and floor rules

The item catalog is read from bank `$96`. A candidate item must be field-usable, not excluded by either flag field, and within the floor price limit. For floors below the unlimited-price threshold `$3C`, the code computes a limit of 1,000 per floor step; at/above that threshold it sets the two-byte price limit to `$FFFF`. Items are split into two lists based on the item-use flag.

The source also defines a 16-bit chest payload and marks the different categories in its high bits. A story chest can be gated by a once-only seen flag; a scroll-chest path has its own floor threshold and probability check. Exact contents still come from ROM tables and game state.

## Spell-chest known-entry fallback

The spell-chest branch at `$83:9192` draws a byte using limit `$23` (35 candidate values, per the Mode 7 random scaling helper), saves it at direct-page `$55`, and calls `$83:C652` (`Lufia2PartyListHasEntry`). That helper scans up to four menu-party ID slots, skips IDs equal to `$FF`, resolves each record through the `$85:9EBA` pointer table, then compares the candidate byte against 36 bytes at record offset `+$96`. It returns carry set on a match.

The caller branches on carry: a match routes to the common-item selection path, which selects a two-byte record from `$91:FFDC` using count `$09`; no match writes the candidate byte to the chest payload and writes marker `$80` as its high byte. This establishes “already present in at least one active party record's 36-byte list” as the fallback condition in source. It does not identify player-facing spell names, prove the candidate domain corresponds to every learnable spell, or establish exact common-item table contents without ROM data. The helper uses the ID array and record table directly; this path does not validate membership via the separately cached pointer words at `$0A80`.

## Random draws

The cave-specific random helpers call the game's random-byte routine, write the resulting bytes through the SNES Mode 7 multiplier registers, and read the multiplier result to scale a draw. The cave has three distinct helpers: scaled random-below, doubled random index, and a mean of two scaled draws. That average uses 8-bit addition/shift, so wrap and carry semantics matter. The cave is deterministic only with the full initial random state and the exact sequence of calls, including RNG consumed by child routines.

### Chest-generation RNG ledger

The source gives a bounded draw-count formula for the chest-content subpath even without the ROM tables. `CaveFirstChests` always consumes one story-chance byte. If that byte is below `$05`, it consumes one more byte to select one of nine story-chest kinds; an already-seen/flagged kind can still fall through without placing the chest. If no story chest is placed, the scroll path consumes one additional byte only when the scroll state is nonnegative and the floor is at least `$15` (21). Either special chest, if placed, advances Y by one two-byte chest word before `CaveChestContents`, leaving seven of the eight content words to fill; otherwise all eight are filled.

For each remaining word, `CaveChestContents` draws one category byte. The ordered `CMP` thresholds divide that byte into A 82/256 (`$AE..$FF`), B 45/256 (`$81..$AD`), spell 30/256 (`$63..$80`), equipment 5/256 (`$5E..$62`), common 58/256 (`$24..$5D`), and consumable 36/256 (`$00..$23`). A, B, spell, equipment, and consumable each consume one selection draw after the category draw. The common category uses a two-draw mean. A spell that the active party already has also falls back to that two-draw common selection; the party-list lookup itself consumes no RNG. Thus for `N` remaining words, `C` common-category rolls, and `D` duplicate-spell rolls, the content path consumes `2N + 2C + 2D` RNG bytes. `N` is seven after a placed story/scroll chest and eight otherwise. The chest-content portion therefore ranges from 14 to 32 draws; it is not a fixed 16-draw pass.

This count excludes the rest of floor generation (`CaveCollectItems`, room placement/linking, treasure-room search, object placement, tile shaping, decoration and child services), whose loops and branches add state-dependent draws. It also does not assign authored chest payloads: category tables, item lists, and the live party spell-list bytes are data-dependent. **Evidence class:** call counts and thresholds follow the pinned source and helper bodies; probability and draw formulas are arithmetic consequences; actual per-floor sequences remain unknown. No ROM-backed or runtime trace was available.

## Entry, exit, and defeat

Entry code snapshots selected ranges of game state, carries qualifying blue items from inventory/equipment, and prepares the cave party/inventory. Floor transitions call the generator and map/header setup. Exit scans/carries qualifying blue items, restores the backed-up game ranges through the SNES WRAM ports, then continues the original exit path.

Defeat switches to the cave inventory/reset mode, resets party state and optionally restores the initial item list, reloads capsule/party state, increments the cave defeat counter, and sets original field/reload flags. These are separate from host console reset and host savestates.

## Confirmed facts vs open work

The structures, constants, call paths, and source algorithms above are present in the pinned decompilation. The item/form/chest tables are ROM data references; they were not exhaustively extracted here. No exact ROM or live runtime fixture is available in this workspace, so the floor generator was not replayed or compared to an original emulator in this continuation.

Still open: exact generated floor map records for known seeds; complete table values and item pools; floor numbering and end/exit boundaries across every caller; RNG-state boundary interactions and random calls inside children; room-placement distribution; exact preservation/restoration span list; and a deterministic generation test matrix covering edge floors and capped loops.

## Next bounded validation

Use an exact ROM hash and preserved input SRAM/WRAM fixture, capture the RNG state before floor generation, then compare generated room/shape grids, link list, object/chest list, header sections, inventory, and final CPU/RNG state against the original instruction path. Keep generated maps and table bytes separate from host-side room/widescreen assets.


## Battle defeat map handoff

The field battle transition routes result 1 on map IDs `$F0` and `$F1` to `$84:8B9C` (`Lufia2AncientCaveDefeat`). The session loader treats destination `$F0` as the Ancient Cave generated-floor route and invokes `$83:9E31` when returning from another map; the generator assigns map ID `$F1` at floor `$63` (99). This statically identifies both special battle-loss map IDs as Ancient Cave session IDs. The defeat handler marks inventory mode `$FF`, calls the Cave party reset, increments the defeat counter with 16-bit wrap clamp, and stages field/reload flags. See [battle outcome report](battle-encounters-turn-order-and-outcome.md); original runtime/display behavior was not tested.


## Defeat reset and inventory branch details

`$84:8B9C` writes `$FF` to `WRAM_ANCIENT_CAVE_INVENTORY_MODE` before calling `Lufia2AncientCaveResetParty`. That wrapper clears the Cave party-side VRAM ranges described by the `$84:8B59` table and writes `$1402` to `$0A8D`. It only replays the saved Cave initial-item list when inventory mode is zero, so the defeat call skips that grant. It then invokes `$81:ED35` (`Lufia2PartyResetDefaultRecords`) and `$82:C2FD` (`Lufia2CapsuleReset`). The party-reset routine points at bank `$85` defaults and unpacks seven records, then sets item-record ID 1 and calls two refresh services. It does **not** clear `$09F0..$11D7`; that full range clear belongs to `$81:EC56` (`Lufia2InitializeDefaultRecords`), which is a separate initialization path. A synthetic source-execution harness now verifies the seven unpack calls, both services, restored DBR/stack, and preservation of seeded bytes at `$09F0` and `$7F:0000`. A second harness executes the defeat handler with child calls stubbed and checks mode `$FF`, reset marker `$F0`, ORed reset/reload bits, ordered party/Capsule reset calls, and defeat-count saturation at `$FFFF` for initial values 0, 1, `$FFFE`, and `$FFFF`. Capsule reset only enters its reset branch when `$0A7F == 7`; this exact gate is covered against all 255 other byte values, which return without modifying seeded level/experience/flag bytes. The active `$07` body also returns under synthetic zero-filled table/payload fixtures and writes level 1 to all seven saved capsule-level bytes, zero to 21 saved experience bytes, clears `$11A5` and `$11C2..$11D5`, and normalizes each presence byte `$11BB..$11C1` to zero or one. The 16,842-check harness covers every input byte value distributed across the seven positions plus boundary values 0, 1, 2, `$80`, and `$FF` in every position; all authored data and retail visual/stat refresh results remain dependent on unavailable ROM/WRAM values.

Do not treat the Cave inventory-mode write as the `$0A7F` Capsule/session gate. The Cave entry handler clears `$7F:E759`; it does not directly write `$7E:0A7F`. Its event dispatch at `$84:878A` calls `$84:8888` (`Lufia2AncientCaveResetParty`), which then calls `$81:ED35` and `$82:C2FD` in that order. The defeat handler also calls the same reset routine after setting only inventory mode `$FF`. A source-wide direct-store census finds three `$FF` producers (fresh default records, Cave party-default reset, and saved-Capsule-record initialization) and two conditional 7 producers (session destination selection from `$0B51 & $02`, and Capsule menu open-selection). Therefore both traced Cave entry and defeat paths definitely reach `$82:C2FD`, but its full level/experience/flag reset body is conditional on the incoming reused byte still being 7. The source does not establish that for every Cave-entry and defeat history, and this analysis does not prove which value is live at either call on retail hardware.

The Cave exit has a distinct mode test: `Lufia2AncientCaveExit` first collects Cave carry-items only when inventory mode is zero, restores the backed-up game ranges, and calls `ReturnCaveItems`. That helper returns the saved pre-Cave item list when mode is nonzero, otherwise it returns the Cave carry list. Thus `$FF` selects the saved-item branch if/when this exit routine runs; it does not select the carry-item branch. In both paths the item ID is masked to nine bits and the second stored byte is shifted right once for quantity. The carry-list path uses its explicit item count and promotes decoded quantity 0 to 1; the saved-list path terminates on item ID 0 and does not apply that promotion. `ancient_cave_state_transition_test.c` executes both branches with synthetic data. The saved-list case confirms a stored second byte of 1 reaches the item-give child as quantity 0. The carry-list case makes one synthetic inventory ID match one synthetic blue-item lookup entry, then confirms the item-give child sees quantity 1 and the count has been doubled in WRAM for byte-index iteration. A third synthetic case makes each of 96 inventory slots match one entry in each lookup list: 192 items are collected, the one-byte count is stored as `$C0`, then 8-bit `ASL` wraps the byte count to `$80`, so only 64 item records are returned. This proves a source-level truncation path under that synthetic overlap; the original lookup contents and whether they permit such a count are unknown. The harness also exercises entry: it confirms a saturated `$FFFF` entry counter, one inventory blue item copied to `$7F:BF00` and cleared from the live slot, three selected state bytes packed through `$2180`, and the `$84:8888` reset-party child. It also executes two exit snapshot descriptors through the SNES 17-bit WRAM port, restoring a 2-byte and a 3-byte payload to different destination banks. It does not establish authored list/table values or original-ROM behavior. These are source-level decoding rules; authored list contents and practical quantity ranges remain unknown. This does not establish whether every defeat route reaches normal Cave exit without runtime/map data.

### Lookup data availability boundary

The checked-in USA listing has no `org $91...` or `org $94...` segments and no `db` records for these lookup ranges; it contains the code that reads them but not their authored contents. The generated `build/lufia2-pc/generated/program/usa.bin` is assembled from that partial listing, whose `size $280000` image starts zero-filled. At the LoROM offsets corresponding to `$91:FFCA` (`$08FFCA`) and `$94:EEA0` (`$0A6EA0`), the generated image contains zeros. Those bytes are therefore missing-data fill, not evidence that the actual lookup entries are zero. No `.sfc`/`.smc` file is present in the workspace. The synthetic overlap test above only establishes the routine's arithmetic if such matching entries are supplied.

The exit also maintains Cave totals separately from the live session fields. It snapshots the current play-time hour/minute bytes into `$7F:E756..E757`, adds them to cumulative Cave time `$0B68..$0B69`, subtracting 60 minutes and incrementing hours when the minute sum reaches 60. Hour addition saturates at `$FF` on 8-bit carry. It adds the current Cave counter `$0B5B..$0B5C` to cumulative `$0B72..$0B73` as a 16-bit sum and saturates at `$FFFF` on carry. After inventory return, it sets then clears bit `$80` in the play-time frame byte while adding the saved Cave duration back to the live play-time fields. It then calls state-refresh children `$82:C515` and `$82:C261`; the final `$82:E746` call receives mode 8. These are source-level widths, branch and saturation behaviors; counter meanings, display formatting, and whether all normal exits reach this handler remain unconfirmed.


## Source-derived generation thresholds (pinned decomp)

The following details come from constants in `lib/lufia2-decomp/src/cave/wram.h` and comparison order in `ancient_cave.c`. They are exact source rules; the bucket percentages below are nominal counts assuming a uniformly distributed raw byte, not a measured runtime distribution.

### Eight ordinary chest-content rolls

For each of the eight 16-bit chest words, the code draws a raw 8-bit random byte and compares in this order:

| Raw byte | Selection branch | Nominal values / 256 | Additional selection |
|---|---|---:|---|
| `$AE..$FF` | list A | 82 / 256 | random index into generated, floor-filtered list A |
| `$81..$AD` | list B | 45 / 256 | random index into generated, floor-filtered list B |
| `$63..$80` | spell | 30 / 256 | one of 35 candidate values; if already found in an active party record, use common-item branch |
| `$5E..$62` | equipment | 5 / 256 | one of 41 table entries |
| `$24..$5D` | common item | 58 / 256 | one of 9 table entries, selected by mean helper |
| `$00..$23` | consumable | 36 / 256 | one of 31 table entries |

The routine uses `CMP` plus carry branches, so thresholds are inclusive at their named byte values. List A/B membership remains dynamic: the generator scans item records, requires the field-usable bit, excludes either exclusion flag, and applies the current floor price cap before appending IDs to the corresponding list. The tables and actual item names/values remain ROM data, not recoverable from these constants alone.

The scaled random-below helper is the Mode 7 multiply result `floor(r*n/256)` for a byte `r` and limit `n`, under the generator's verified D=0 context. The random-index helper doubles the scaled result with an 8-bit `ASL A` before `TAX`; with X16, the byte result is zero-extended into X, so a scaled value `$80..$FF` wraps to `$00..$FE` in steps of two. Known fixed table limits are 9, 31, and 41; the list-selection limit is derived from the low byte of a dynamic list-end pointer, and the original table data is needed to establish whether its scaled result can reach `$80`. The mean helper averages two scaled draws using an 8-bit add followed by a right shift. Its byte wrap must be retained for general limits; the currently identified room-size and common-item limits do not reach the 8-bit sum overflow.

### Special chest gates

- Story chest attempt: a raw byte below `$05` passes the initial roll (5 of 256 nominal byte values). It then chooses one of 9 kinds, checks the corresponding seen flag, and only writes the story item when that flag is clear. The seen-state prevents repeated placement of the same kind.
- Scroll chest: the source requires floor `>= $15` (21 decimal), a nonnegative scroll state, then a scaled draw with limit `$3C` (60) that must be less than the floor. If draws are uniform, the conditional pass fraction is `floor/60` for floors 21 through 59, and 1 for floors 60 and above. This is gated by persistent session state; it is not an independent per-floor guarantee.
- Treasure-room path: a raw byte below `$10` passes the initial 16-of-256 gate. The generator then scans candidate grid positions and requires another raw byte below `$80` for a candidate. If selected, the code attempts 13 object placements and 8 chest placements through the shared collision/proximity helpers; this does not guarantee all 21 records are accepted.

### Room rectangle bounds and floor 99

Room placement starts from cursor column 1, row 4. Each candidate row offsets by a scaled draw with limit 3 minus one (so the byte-level result is -1, 0, or +1); width and height are one plus a mean draw with limit 4 (nominally 1–4). A rectangle is accepted only when `column + width < 9` and `row + height < 15`. A 1-by-1 accepted rectangle is widened by one column. The accepted-room counter stops at 8, but the code returns immediately when it reaches 8, before calling the fill helper for that rectangle; therefore at most seven accepted rectangles are passed to `Lufia2CaveFillRoom`. Cursor advance and row rollover retain the original 8-bit operations. These bounds describe the source algorithm, not a statement that every floor successfully fills seven rooms.

At floor value `$63` (99), the top-level generator returns early after setting field destination `($0B,$2E)`, destination parameter `$40`, and map ID `$F1`. It does not execute the ordinary floor-generation pipeline for that invocation.

## Evidence limit

No table contents or generated map was reconstructed in this pass because the exact ROM is not mounted in the current workspace. No seed-by-seed ROM comparison or RNG distribution measurement was performed. The threshold table is based on pinned source control flow and constants only.

## Ancient Cave random helper harness

The harness calls the exported Cave random-below, random-index, and random-mean helpers over a synthetic bus. The bus emulates only the Mode 7 multiply result and supplies controlled bytes from the RNG table. It exhausts all 65,536 `(bound, random-byte)` pairs and confirms `floor(bound * random_byte / 256)` plus exactly one RNG-index advance for every pair. It also exhausts all 65,025 pairs of reachable scaled bytes 0–254 through the mean helper at bound `$FF`; every result equals `((first + second) mod 256) >> 1`, including all wrapped sums, and advances the RNG index twice. Other checks confirm random-index doubling as 8-bit `$FE->$FC` with X16 output and invalid entry-bank handoff at `$83:9E1B`; total harness count is 130,568. This verifies helper arithmetic and call context, not Cave floor generation, real RNG tables, authored items, or original-ROM output.

## Entry snapshot and exit restore contract

`Lufia2AncientCaveEnter` selects WRAM destination `$7F:B000` through `$2181/$2183` before it carries blue inventory/equipment items and calls `SaveCaveEntryState`. That helper reads five-byte descriptors at bank `$84:$8B20 + X`: a 16-bit destination offset, an 8-bit destination bank, then a 16-bit byte length. `$FFFF` in the offset field terminates the list. For each descriptor it reads the source bytes from the 24-bit destination pointer and writes them sequentially through `$2180`, so the WRAM port cursor packs all selected ranges contiguously at `$7F:B000`.

`Lufia2AncientCaveExit` uses the same descriptor table and starts the WRAM port at `$7F:B000`. For each range it reads the corresponding bytes through `$2180` and writes them to the descriptor's bank/offset plus Y. This confirms the table-driven save/restore relationship and record layout. `system/wram.h` declares `WRAM_ANCIENT_CAVE_STATE_BACKUP_COUNT = 1931`; neither traced copy loop compares its cursor against that constant. The following saved-item buffer starts at `$7F:BF00`, leaving the reserved backup area `$7F:B000..$7F:BEFF` (3,840 bytes) separate from the item list.

The exact descriptor rows, summed copied length, destination spans, and possible overlaps remain unknown because the `$84:$8B20` ROM data table is absent from the source listing and no ROM is mounted. Therefore 1,931 is a declared size/count constant, not an independently verified sum of copied bytes. Entry-time blue-item carry happens before the snapshot; normal exit collects Cave carry-items before restoring the selected backup ranges and returns the item list afterward. No test establishes whether every descriptor is valid or every exit mode reaches that sequence.

## Floor-eligible item-list count narrowing

`CaveCollectItems` scans `ITEM_RECORD_TABLE_BYTES = $03A4` in two-byte steps, so the source loop visits 466 item-pointer slots. Accepted IDs are appended as two-byte values; list A's end pointer begins at `$0000`, list B's at `$1000`, and each is incremented by two in a 16-bit X register and stored as a word in direct-page `$5D/$60`.

The later `CaveChestFromList` path reads only the low byte of that 16-bit end pointer, shifts it right once to form an 8-bit random limit, then selects the list entry. Because both list bases are even and list A starts at low byte zero while list B starts at `$1000` (also low byte zero), the effective limit is `candidate_count mod 128`. For 1–127 candidates this is the full count. At 128 candidates the limit becomes zero and the index resolves to the first list element; at 129 it becomes one, and so on. The 16-bit append pointer itself can still address the appended entries, but the selector narrows the count before choosing.

This is a confirmed arithmetic property of the source. It is not evidence that an Ancient Cave list actually contains 128 or more candidates: the exact item-record bytes and flags are unavailable, so actual list sizes and gameplay impact remain unknown. The random-index helper's 8-bit doubling does not overflow for a nonzero list limit of at most 127, since its scaled result is at most 126; the distinct count alias occurs when the low-byte-derived limit wraps.

## Floor-entry RNG prelude and generation phase order

The `$83:9E31` floor entry performs a random-byte prelude before its floor-99 (`$63`) special-case check. It reads direct-page byte `$40`, masks to five bits, adds one, stores the count in DP `$54`, and calls the main random-byte routine exactly that many times while decrementing `$54`. The draw count is therefore 1–32 for any byte value in DP `$40`; the source does not establish a player-facing meaning for `$40` here. This means the floor-99 return still advances the shared 55-byte RNG table by those draws before it writes destination `($0B,$2E)`, parameters `$40`, and map `$F1`. The number cannot be fixed without the incoming DP `$40` value and the indirect state/call path that supplied it.

For ordinary floors, the entry then selects floor-band parameters and header/music fields, may issue a music child call when the selected music differs from `$099D`, always calls the field/session child at `$83:B5D3`, and then enters the builder. The builder's source order is fixed: clear room/shape grids; collect floor-eligible item lists; attempt story/scroll chest; generate ordinary chest contents; place rooms; link and deduplicate them; place the start; attempt treasure room; place objects/chests; shape cells; prepare/draw tile map; read/apply tile sets; read/apply decorations; finish/pack generated sections. Each phase has internal conditional draws and child calls, so fixed phase order alone is not a fixed total draw count. On successful return, the floor byte increments once; failed tile-set or decoration reads hand off before that increment.

Evidence is pinned-source control flow in `cave/ancient_cave.c` around `$83:9E31`, `$83:9013`, and `$83:99C7`. The role of DP `$40` is now identified as the NMI frame counter; its exact value at floor-entry, data-table values, child-side RNG use, and total generator draw count remain unresolved. A synthetic floor-99 entry test now executes the actual prelude and early return; no original ROM, authored floor fixture, or complete generated-floor runtime test was used.

## Floor-entry caller and DP `$40` boundary

The recovered C tree has one direct callsite for `$83:9E31`: `LoadSessionMap` in `field/field_session_setup.c` at `$83:B26D`. It is reached only while loading destination map `$F0`, after `WRAM_FIELD_TRANSITION_SOURCE_MAP` tests nonzero and `WRAM_UNK_7FE696` tests zero; that branch sets map-flag bit 0 and calls the generator before the remaining session-map children. This narrows the ordinary field caller, but does not prove there are no indirect/native-only callers.

That caller does not write direct-page byte `$40` in the branch before the child call. `system/wram.h` names offset `$40` `DP_NMI_FRAME_COUNTER` (with D=0 in the field loop), and `system/nmi.c` increments that byte in `RestoreNmiFrame`. So the floor entry consumes `(NMI_frame_counter & $1F) + 1` random bytes: 1–32 draws, with the exact draw count tied to the current low five bits of the NMI frame counter, not to the cave floor number. Session children/NMIs before the call can affect the count; this source trace does not establish the exact counter value on any particular transition or the full timing path. The current counter can also be reset by other named callers such as alternate-display paths, so no general monotonic lifetime is claimed.

`Lufia2BattleEntry` (`$81:8821`) calls `BattleBeginSession`, whose `ClearBattleWorkArea` executes `STZ DP+$40`. This is the same `$7E:0040` byte as the NMI frame counter only when D is zero. `Lufia2WorldMapCheckEncounter` requires `cpu->direct_page == 0` at its entry, then calls `$81:8821` from `$86:9D9A`; however, before that call it runs two children (`$86:9DD6` and `$86:D32D`) through `SceneChild`, whose post-call checks do not validate D. Thus D=0 is established at the world-map caller entry, but not explicitly rechecked at the battle call boundary; the world-map reset is suggested under the child-preservation convention, not a fully proven register fact.

The field-player route is traced further: `$83:C1B4`'s `Lufia2PlayerSlotStandardUpdateWithServices` can route a high-Select interaction through `PlayerNativeService` target `$83:83E0` at `$83:C1CC`; `Lufia2FieldEncounterHandoff` calls field transition `$83:83EB`; that transition calls `$83:845B`, which calls battle entry `$81:8821` at `$83:8474`. The pinned metadata for `$83:C1B4` marks DP/DB dynamic and says its 21 child frames preserve live boundaries, so D is not established as zero at the start of this route. The standard-update guard and `PlayerControlChild` do not set D, and `FieldEncounterHandoff`, `FieldBattleTransition`, `EncounterBattleSequence`, and `BattleEntry` contain no direct-page transfer. Their nested child calls are not all covered by that `$83:C1B4` metadata contract, so exact D preservation up to `$81:8821` is still open. `ClearBattleWorkArea` writes DP+$40; it aliases NMI frame counter `$7E:0040` only if D is zero at that instruction. A reset during Ancient Cave field battles is therefore unconfirmed. Any later Cave prelude count also depends on intervening field NMI increments.

Evidence: `field/field_session_setup.c` `LoadSessionMap` (`$83:B26D` callsite), `system/wram.h` (`DP_NMI_FRAME_COUNTER = $40`), `system/nmi.c` `RestoreNmiFrame`, and `cave/ancient_cave.c` `Lufia2AncientCaveGenerateFloor` (`$83:9E31` prelude). Source callsite search found the direct recovered call; no ROM-backed call graph or runtime register capture was available.


## Floor-entry prelude source-execution test

`tools/ancient_cave_floor_prelude_test.c` executes actual `$83:9E31` for all 256 byte values of DP `$40` twice. At floor `$63` (99), the prelude makes `(DP $40 & $1F) + 1` calls to the shared random-byte routine, then takes the early `$839EA1` return before the builder and any child call. With the synthetic RNG index seeded at 54, every case crosses the `$36` refill boundary on its first draw and the final index is checked against `(54 + draws) mod 55`. It also checks destination `$0B/$2E/$40`, map `$F1`, clearing map-flag bit 0, unchanged floor, zero child calls, and restored S/DBR. At floor 1, zero-filled synthetic parameter-table rows and current music ID 0 select the ordinary path without the optional music child; all 256 DP `$40` values reach the `$83:B5D3` session child, where a controlled unwind checks target, callsite, frame size, RNG index, floor byte, and DBR. The test also sweeps floor values 1–98 at DP `$40=$1F`, models the `$4204/$4205 ÷ $4206` SNES divider, tags each `$839F4F` row distinctly, and verifies the actual lookup selects `(floor-1)/10` before the session-child handoff. Ten band representatives load distinct nonzero music IDs from the derived second lookup index and verify the optional `$8093FE` music child/callsite occurs before the session child. Total: 620 passing cases.

This isolates the NMI-byte-to-RNG-count contract, its index wrap/refill, and the ordinary floor-1 pre-builder handoff under one synthetic table row. It does not validate random table bytes, authored floor values, the rest of the ordinary floor builder, phase-level total draws, or original-ROM runtime behavior.

## Synthetic generated-header builder test

`tools/ancient_cave_header_test.c` executes the actual `Lufia2CaveBuildMapHeader` routine with two linked room cells, two room-point candidates (one filtered by a zero column), and two chest records with opposite kind-bit states. It checks the fixed entrance bytes, two 15-byte room-area rows and `$FF` terminator, room-point byte fields and terminator, two 4-byte object rows with kind outputs 1/2 and terminator, and section offsets `$0200/$0400/$0600/$0800` at `$7E:F006/$F002/$F010/$F026`. Caller DB/PB/stack are restored.

This validates the source builder's formatting and bounded record-loop behavior only. Room-coordinate payloads, authored input links/chests, actual generated floors, and original-ROM output remain unverified.
