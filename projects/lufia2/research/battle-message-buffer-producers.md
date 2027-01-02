# Battle message buffer producers

## Scope and evidence

The battle renderer at `$85:95FE` calls `$81:E73B`, which reads a NUL-terminated string at `$7E:1269` (DB-relative `$1269`). In shared WRAM definitions this byte range also has the field-text alias `WRAM_TEXT_WAIT_ACTOR`; battle code reuses it as message storage. A complete source search shows multiple producers with different contracts. Their source paths are known, but original USA ROM message tables and authored bytes are not mounted here.

## Source-confirmed producer families

| Producer | Source-level write contract | Known context / consumer evidence |
| --- | --- | --- |
| `$85:9150` `Lufia2BattleStatusName` | Copies the NUL-terminated string at DB:X to `$1269`, trims trailing `$10` blank glyphs, and stores the resulting length at `$1266`. | Status recovery and expiry paths call it, append a phrase with `$85:9173`, then show the status message through `$85:95FE`. Status recovery source includes separate per-status rolls and phrase selectors. |
| `$85:94E7` `Lufia2BattleCopyMessageName` | Sets DB to `$85`, then copies exactly 37 bytes from `$85:X` to WRAM starting at `$1269` through `$2180` (`WMDATA`). | Called at multiple USA listing sites. Source inspection confirms the copy operation; those callers' complete user-visible string semantics are not all established by this report. |
| `$85:9510` `Lufia2BattleCopyRecordName` | Copies a 13-byte record name from `$0B77` into `$1269`, zero-filling trailing `$10` blank glyphs; all-blank input clears all 13 bytes. | Used by action-message name selection for item/spell-like record paths. |
| `$85:9532` `Lufia2BattleLoadStatusMessage` | Reads the status-message selector from battle action work `+$0A`, uses it to index pointer table `$85:F2D7`, saves the first selected-record byte at `$1262`, and copies 36 following bytes plus one final byte into `$1269`. Selector zero skips the table copy. | Status and battle follow-up callers use this loader before display; actual pointer values and text bytes are unavailable. |
| `$85:9578` `Lufia2BattleLoadIpActionName` | Resolves an IP/action name through the `$84` record path and copies up to 36 bytes plus a final byte into `$1269`; nonempty input sets `$1266` to 1. | Called by action-message name selection. Record values and actual name text are unknown here. |
| `$85:95C6` `Lufia2BattleLoadIndexedMessage` | Uses A.low as a 0-based index, rejects indices `>=78`, loads a pointer from bank `$A5` table `$DF00`, copies a NUL-terminated string to `$1269`, and sets `$1266` to 1. | Battle results and a special-action path call it. The table contents and resulting authored messages are not present in the workspace. |

The action-message resource parser at `$85:C4F1` is a distinct pipeline: it expands a selected message resource into `$7F:F000`. Its source does not establish that it feeds `$1269` or the `$47` display opcode; keep those paths separate unless a caller/data join is proven.

`tools/battle_indexed_message_test.c` exercises `$85:95C6` with synthetic pointer words and strings. It passes 256 checks across all accepted byte indices `0..77` and rejected indices `78..255`, including returned CPU state and the no-write rejection path. This validates the extracted loader against synthetic bus data only; original pointer words and text bytes remain unavailable.

## Non-text reuse

`$1269` is not permanently a string buffer. `battle_followup.c` reuses the same bytes as enemy-sort keys, and `battle_actions.c`/`battle_script.c` clear the first byte as part of other state transitions. Field code also uses the shared `WRAM_TEXT_WAIT_ACTOR` alias for actor-wait state. Interpret its contents only within a traced producer/consumer interval.

## Interpretation limits

- `$1269` is a shared transient area, so its contents depend on the producer that ran most recently; the address alone does not identify a message class.
- Source call chains establish selected status, result, special-action, and action-name uses. They do not prove every producer's complete reachability or exact display contents.
- Table bases and copy lengths are source facts; exact ROM-resident strings, pointer values, glyph meaning, and rendered parity remain unverified.
- No original ROM or runtime trace was used in this report.

## Reproduction

Inspect `src/battle/battle_status_support.c`, `battle_action_message.c`, `battle_indexed_message.c`, `battle_message_copy.c`, and the call sites in `battle_status_recovery.c`, `battle_status_tick.c`, `battle_results.c`, `battle_special_actions.c`, and `battle_collective_actions.c`. Check [the display renderer report](battle-display-message-opcode-and-renderer.md) for the consumer path and [SOURCE_BASIS.md](../SOURCE_BASIS.md) for pinned revisions. This is source-level documentation; no gameplay code or tests were changed.
