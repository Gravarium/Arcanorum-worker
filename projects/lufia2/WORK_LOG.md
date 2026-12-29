# Work log

This is a record of work represented in this archive. “Mapped” means source or project documentation was inspected for a bounded path; it does not mean the entire system is complete or that original-ROM behavior has been verified.

## Recorded investigations

| Area | Work recorded | Remaining boundary |
| --- | --- | --- |
| Source provenance | Recorded root project and both submodule URLs and pinned revisions; added clean checkout steps in [SOURCE_BASIS.md](SOURCE_BASIS.md). | The source is not original recovered C; no ROM hash is available in this workspace. |
| Host configuration and reset | Separated host INI defaults/persistence from console reset; recorded reset snapshot timing and SRAM preservation. | UI-driven settings reset and all runtime variants remain open. |
| Game saves and persistence | Mapped four 2 KiB SRAM records, read/decrypt, write/encrypt, checksum, validation, clear, battery-file path, and distinction from host savestates. | Full schema and compatibility against real save records are not independently validated. |
| Capsule monsters | Mapped saved fields/strides, table-driven progression, food/form transitions, ability masks, and save packing. | Full original tables and every battle interaction remain open. |
| Ancient Cave | Mapped grid/header construction, random helpers, item filtering, entry/exit carry, and defeat reset. | Full table values, deterministic seed fixtures, and runtime distributions remain open. |
| Startup and frame execution | Mapped desktop initialization order, first guest reset-vector entry, NMI/resume boundary, and host frame loop. | Build variants and fresh ROM runtime/cycle checks remain open. |
| Field movement and collision | Mapped fine/tile coordinate arithmetic, occupancy, directional masks, and height probes. | Full flag meanings, all callers, pushes/vehicles, and runtime cases remain open. |
| Graphics | Mapped PPU line history, frame capture, eligibility, ownership, and fallback boundaries. | Original asset completeness and full visual parity remain unverified. |
| Audio | Mapped host/APU boundary and SPC command/data transfer paths. | No complete ROM-backed track/sample inventory or PCM parity evidence. |
| Actors, objects, scripts | Preserved the bounded VM dispatch/object lifecycle investigation; mapped battle actor markers to the four party, one capsule, and six enemy pointer slots. | Full opcode, dialogue content, caller, event, and runtime population coverage is incomplete. |
| Item use and consumption | Mapped field-menu flag gates, target validation, application-before-consume order, one-unit marker, and reverse-order 96-slot stack search/subtraction. | Relative script pointer construction and shared battle-VM routing are mapped; full opcode-to-table reconciliation, direct-use helper details, retry paths, and runtime fixtures remain open. The opcode ledger records annotated IDs and unannotated routes separately. |
| Item record loader | Mapped item ID lookup, 12-byte name addressing, 54-byte scratch clear, nine direct record bytes, four word-presence masks expanding up to 32 optional words, and concrete consumer offsets. | Full semantic field map, table values, decoder fixtures, and ROM validation remain open. |
| Equipment inventory transfers | Mapped equip, replace, swap, unequip, capacity failure order, discard-lock branch, and recalculation callers from the menu and transfer routines. | Packed inventory ID/quantity fields and the 99-item stack cap are mapped, as is a separate saved 4-bit-per-item counter region (cap 15). Its gameplay meaning, possession-bit caller conventions, strongest-item weighted score arithmetic and stable tie handling are now mapped; score meanings, handler pointer contents, concrete class/member mask values, and runtime fixtures remain open. Item class extraction, member-mask gating, and candidate row availability are mapped. Stack-limit checks, empty-slot scan order, and stack subtraction are mapped. |
| Equipment modifiers | Mapped six equipment slot offsets, item record lookup/load path, seven independent 16-bit modifier additions, all-party and active-party refresh order, and comparison preview storage/arithmetic. | Modifier labels and values, full equip mutation callers, and ROM/runtime fixtures remain open. |
| Party progression | Mapped per-member 24-bit experience thresholds, encoded level checks, six random stat rolls plus one forced-zero slot, seven base-stat accumulators, derived totals/modifier order, cap and override words, and derived-stat refresh. | Exact table bytes, semantic stat labels, all level-cache/caller cases, equipment-modifier producers, and ROM fixture validation remain open. |
| Battle script VM | Mapped $85:B452 fetch/table dispatch, 24-bit cursor, relative jump base, native opcode families, LLE handoff, and 4096-dispatch boundary. Added an 80-ID explicit annotation ledger with unannotated handlers and unresolved route counts separated. | Exact ROM table reachability, five unannotated handler IDs, BRK byte mapping, and full opcode semantics remain open. |
| Field event VM | Mapped $80:E5A4 dispatch, banked event-byte and word readers, eight-slot timer scheduling, WAIT/END pointer behavior, slot-variable operands, relative GOTO, and weighted run-budget handoff. | Opcode-to-ROM table bytes, full operand catalog, map/trigger linkage, and independent ROM runtime verification remain open. |
| Field trigger-to-slot flow | Mapped timer/contact/pending-event ordering, Actor 8–39 touch scan, state/flag gates, nonactive-slot selection, and saved pointer/bank/probe coordinates. | Complete map event-list/condition record formats and concrete ROM script IDs remain open. |
| Field event list/condition records | Mapped the source-level byte-key plus 16-bit relative target scan, $FF termination, list pointer base addition, and condition dispatch loop. | Exact US-ROM records, all caller key semantics, and concrete map/NPC script targets remain open. |
| Arek/Daos evidence | Checked readable project references and shrine resource notes: they establish authored shrine maps/assets, not an extra Arek appearance or hidden USA trigger. | Compressed ROM script/text data and concrete shrine event pointers remain uninspected. |
| Map-to-event linkage | Mapped map-ID strides for event-base/parameter/header tables, $FFFF no-event sentinel, relative script base construction, 10-byte header records, and two published attribute bytes. | Raw US-ROM pointer values and concrete header-object/list-key/script-target joins remain open. |
| Battle flow | Mapped encounter generation/loading, party/enemy/capsule turn queueing, three-byte queue execution, descending 16-bit insertion with stable equal-priority ordering, selected script action-request producers, action-type dispatch, standard attack setup, target-count scaling and per-target work-copy flow, HP/MP/stat/status application, status-tick presentation, source-level outcome checks, enemy EXP/GOLD accumulation, drop-record scan, and result distribution. | Full script opcode/caller coverage, remaining action handlers, target rules, RNG consumption, input tables, and ROM runtime behavior remain open. |

## Validation actually recorded

- Existing Linux build directory: incremental build command returned exit 0.
- CTest: no tests were registered in build/linux.
- Fresh configure: analyzer completed with 34 roots, 1,543 exact AOT variants, 9 LLE variants; final CMake setup was blocked by unavailable OpenGL development libraries after SDL headless configuration.
- No playable ROM or ROM-backed run was performed from this checkout.

See [COVERAGE.md](COVERAGE.md) for the current system ledger and [PROJECT_STATE.md](PROJECT_STATE.md) for current limitations. The reports are linked in [README.md](README.md).
