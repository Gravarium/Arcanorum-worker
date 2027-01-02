# Shared WRAM `$7E:057C` input gate and developer menu paths

## Scope and evidence

This report follows direct reads and writes of WRAM `$7E:057C` in the pinned decompilation. The memory map and common WRAM header call it `unk_7E057C`; individual routines use names that fit their local branch. Findings below keep those source names separate from a single global interpretation. The commercial ROM was not mounted, and no runtime behavior was checked.

## Direct writers and reset behavior

| Source path | Operation | Proven effect |
| --- | --- | --- |
| `$80:8035` boot sequence (`Lufia2RunBootSequence`) | `STZ $7E:057C` | Clears the byte during the boot sequence. |
| `$80:80E1` runtime defaults (`Lufia2InitializeRuntimeDefaults`) | `STZ $7E:057C` | Clears it during runtime-default initialization. |
| `$8E:B0D4` developer controls (`Lufia2FieldRunDeveloperControls`) | If second-pad high byte contains `$20`, reads the byte, XORs with `$FF`, and stores it | Toggles all eight bits between `$00` and `$FF`; subsequent gates test zero/nonzero. This is a source-named developer-input toggle. |

The saved item-counter copy at `$7F:F080..$7F:F17F` is a different address and payload. The inspected save-record copy paths do not serialize `$7E:057C`. This is a bounded source finding, not proof against opaque LLE or generic host-state snapshots.

## Main-menu actions behind the gate

`$82:A432` (`Lufia2MenuRunMainInput`) reaches `MenuMainShortcut` only when `$7E:057C` is nonzero and the first held-button byte at direct-page `$46` has bit `$20`. It then branches on the current main-menu list index:

| List index | Source-visible action |
| --- | --- |
| `0` | Reads five two-byte IDs from bank `$82` table `$A54D` and calls the item-add path once for each, with quantity one. |
| `1` | Sets the pending purchase price to 10,000 and calls `$82:9808` (`Lufia2MenuCreditSelectionGold`) to add it to current gold, subject to the source cap. |
| `2` | Calls the spell-list path using table `$A604` for member IDs `0,4,1,3,6`. |
| `4` | Runs the scene-mode change path; held-button byte at direct-page `$47`, bits `$20` and `$10`, select values 4 and 12, otherwise the scene mode toggles between 7 and `$FF`. |
| `6` | Calls `$82:80953B` with A=2, then writes `$FF` to `$7F:F080..$7F:F168` (233 bytes), leaving `$F169..$F17F` untouched. |

The source establishes gated menu shortcuts with developer/test-like effects. It does not provide the visible menu labels for these numeric list indices or prove which retail input sequence reaches them.

## Other source readers

| Path | Gate effect when `$7E:057C` is nonzero |
| --- | --- |
| `$82:C0AC` Capsule-feeding menu | `FeedCapsuleDebugItem` enters a selected-item route that loads the selected inventory ID and calls `$82:C683` (`Lufia2CapsuleFeedItem`). The internal carry branches and item gates remain those documented in the [Capsule feeding report](capsule-monster-data-growth-and-feeding.md). |
| `$82:BFC5` Capsule screen | Its `ChangeCapsuleLevel` helper adjusts the working Capsule level by one in the direction selected by the menu operand, clamps it to `1..99`, and refreshes the preview. |
| `$83:FC56` field probe input | With second-pad input bit `$80`, sets the helper's carry only for actor slot zero; this changes the caller's probe-allowed result. |
| `$83:FC69` field probe action | With second-pad bit `$80`, stores the special probe action; when released, resets that action to the normal probe action. |
| `$83:B8BF` field actor contact | With contact-button bit `$80`, returns before the normal actor-contact coordinate probe. |
| `$83:8000` field frame loop | `$83:900C` frame selection waits when second-pad high bit `$10` is set. Other direct reads in the field-session dispatch also expose this byte to local callers; their end-to-end meaning is not assigned here. |
| `$83:C1B4` player controller | Enables an additional high-select-button check and child route; the downstream action is not named by this gate alone. |
| `$86:98C6..$86:98DB` world-map movement | If normal tile/vehicle checks did not accept movement, second-pad high bit `$80` can route to `AcceptPlayerMove` instead of the reject path. |

These are separate consumers of the same byte, not evidence that it is one continuous gameplay setting in every scene. The direct-source search found reads in menu, field, actor, and world-map modules; the shown functions give concrete effects for the scoped routes above.

## Safe conclusion and open questions

**Confirmed:** boot and runtime-default paths clear the byte; the field developer-controls routine toggles it from a second-pad high-bit input; menu and field routes use it as a nonzero gate; the main-menu gated actions include item/spell additions, a gold credit, scene-mode changes, and a partial packed-counter-area fill.

**Inference:** the byte behaves as a transient developer/input-mode enable because the named toggle, second-pad trigger, and menu actions align. The raw retail variable meaning and visible controls are not independently validated.

**Unknown:** exact input-device mapping, visible labels for the main-menu list indices, all indirect/LLE readers and writers, whether every listed path is reachable in the commercial game, and original-ROM behavior. No ROM or runtime comparison was performed.
