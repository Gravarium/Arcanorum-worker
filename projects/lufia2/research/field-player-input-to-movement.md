# Field input to player movement

## Scope and evidence

This note joins the pinned source implementation in `upstream/Lufia2SNESRecomp/lib/lufia2-decomp/src/` across `core/joypad.h`, `field/field_update.c`, `field/field_player_commands.c`, `actor/player_controller.c`, `field/field_probe_collision.c`, and `actor/actor_slots.c`. Addresses below are SNES bank:address values represented in those source comments/call sites. Findings are source-level control flow only: no original ROM image or live game session was available for this pass.

## Per-slot update gate and ordering

The bank-$83 actor-slot traversal initializes the current slot index to zero, processes up to `ACTOR_SLOT_COUNT` (40) slots, and advances the index after each selected update. Its selector checks slot state and flags before scheduling primary and secondary update routines. For slot zero, the source chooses `$83:BBF3` in the relevant non-gated branch; the player controller implementation models the associated standard update at `$83:C1B4`. Other slot cases can route through `$83:C7F8` or `$83:D508`. This makes player control part of actor-slot traversal, rather than a free-running field input loop. The exact distinction between every slot-state bit and player-facing role remains partly undocumented.

The standard player update first checks `$7E:09A8` (`WRAM_TEXT_STATE`); a negative value returns without examining player input. Otherwise the source evaluates action input before direction input. If an action path reports handled, it returns immediately. It then reads a player direction, checks whether player input is currently allowed, probes the step when needed, and either accepts an already-running step, takes a blocked-step fallback, turns at an obstacle, or starts the walk action and acknowledges the control change.

## Button representation and action precedence

The field joypad state is held-button words and pending-press bytes in direct page (`DP_BUTTONS_HELD`, `DP_BUTTONS_PRESSED`). The low byte maps A/X/L/R to `$80/$40/$20/$10`; the high byte maps B/Y/Select/Start/Up/Down/Left/Right to `$80/$40/$20/$10/$08/$04/$02/$01` (`core/joypad.h`). The helper called at `$83:867B` tests the A|L mask against low-byte held and pending-press state. Its implementation performs AND/BIT reads and does not itself write a clearing value, so this report does not call it a proven destructive consume operation.

The upstream sampler is `ReadPad` in `system/nmi_uploads.c`, reached by the bank-$80 NMI joypad step. It copies the SNES `$4218` pad word into the held direct-page word and compares it with a per-pad previous word at `$055E`. When the word changed, it saves the new previous word, updates the pending-press word using `~buttons | old_pending`, and reloads a 16-bit countdown at `$055A` to `$0010`. When unchanged, it decrements that countdown; at zero it ORs the previous held word masked by `$0562` into the pending word, then reloads the countdown to `$0004`. It reads pad index 2 and then index 0; the index-0 countdown is returned to the NMI path. These exact operations establish the producer and repeat intervals in frame ticks, but not a fully trustworthy game-facing press/repeat interpretation: the pending-word polarity and subsequent clearing path are not established by this local trace.

The repeat mask `$0562` is written by more than the field controller. `BattlePrepareOpening` stores X=`$0F20`; `Lufia2BattleResults` sets bit `$0080` with OR. `BeginFieldReload` stores the current direct-page register value via TDC into `$0562/$0563`; this local function does not establish D's value at every caller. Consequently, the NMI's repeat operand varies across mode transitions, and the exact per-mode repeat-button set should not be inferred from one snapshot. The source-wide direct-page scan finds no ordinary write that clears `$4A/$4B` in the field action helper; field camera helpers named `ConsumePressed*` only test held/latch bits. Context-specific setup may still initialize the bytes elsewhere.

In `TryPlayerInteraction`, A or L is checked first. If present, the code probes an actor talk target (`$83:BA06`); on a matching actor it attempts actor interaction (`$83:BB08`) and marks the update handled on the carry path. If actor interaction does not take that path, it tries the object-reward handler (`$8E:C05F`) and returns its carry as the handled result. Only when A/L is absent does the code check WRAM offset `$057C` and, when nonzero, test Select through `$83:8674`; the matching branch invokes `$83:83E0` and returns handled. Thus the source establishes action-before-direction precedence and an A/L-before-Select branch, but not the exact user-facing meaning or availability of this route in a normal play session.

## Direction decode and step logic

`Lufia2FieldReadPlayerDirection` reads direct-page byte `$47`, masks it with `$0F`, and if nonzero clears the corresponding bit in direct-page latch `$4B`. It indexes ROM table `$83:D437` with that masked value, stores the result in direct-page `$22` and `WRAM_FIELD_SELECTED_DIRECTION`, then uses the result to index `$83:C1B0` and stores a step code in direct-page `$23`. Carry reports whether a nonzero direction was selected. The actual table bytes are not present in the current archive, so this identifies the decode path but does not claim numeric direction/step mappings.

After the input-allowed helper, the controller preserves a running step when that helper returns carry set. Otherwise it probes the leader position and direction-blocked path. A blocked probe tries the vehicle-transition routine `$8E:BBAF`; if that does not consume the action, the controller turns using the current direction plus `$18`, calls primary actor action `$83:D350`, then item-region handler `$8E:B63B`. For an unblocked probe, it refreshes the leader/facing step code, inspects the selected map-attribute cell, and turns if bit `$01` is set. If no turn is needed, it calls `$83:FC69` to update the probe-action state, dispatches primary actor action `$83:D350`, advances actor movement through `$83:C0FA`, and checks the field-control request bit. The push primitive and event/object VM paths are documented separately in `field-movement-and-collision.md`.

The input-allowed and probe-action helpers use `$7E:057C`, direct-page `$47`, and slot/state bytes to gate a special control state. When the relevant high input bit `$80` is present, the probe-action updater stores `$10` in `$7F:E4DE`; otherwise, if that state currently equals `$10`, it replaces it with `$08`. These are exact source operations, not confirmed semantic labels for the two values.

## Facts, inference, and unknowns

**Confirmed from the pinned source:** actor-slot traversal has 40 slots; its traversal begins at slot index zero; text-state negative bit suppresses normal player input handling; action checks precede direction decode; A/L action probing precedes the conditional Select branch; direction decode uses `$47`, `$4B`, `$83:D437`, `$83:C1B0`, `$22`, and `$23`; movement has distinct ongoing-step, blocked/vehicle, turn, and walk-start paths.

**Inference:** the slot-zero `$83:BBF3` path is the normal player-controller route because the controller code resumes at `$83:C1B4`, immediately following the slot-selection boundary. This relation is supported by neighboring source flow but remains a source-structure inference, not a ROM execution trace.

**Unknown:** values of the direction tables and their complete mapping; semantic polarity and full initialization/lifetime of the pending-press word; D at every field-reload caller; full `$0562` value per mode and the exact repeat-button set after each transition; exact labels for `$7E:057C`, `$7F:E4DE` values `$08/$10`, and the mode-specific Select behavior; authored map/actor records that reach each action branch; original-ROM parity.

## Reproduction

The source joins can be rechecked with targeted searches in the pinned source:

```sh
rg -n 'ReadPad\(|Lufia2FieldTakeButtons|Lufia2FieldReadPlayerDirection|Lufia2PlayerSlotStandardUpdate|Lufia2FieldProbeInputAllowed|Lufia2FieldUpdateProbeAction' upstream/Lufia2SNESRecomp/lib/lufia2-decomp/src
```

No new runtime fixture was run for this report. Existing synthetic tests do not establish original input-table values or map-specific behavior.

## A/L actor-probe and interaction join

Following the A/L branch through `field_talk.c`, `field_actor_probe.c`, and `field_interaction.c` closes the source-level actor-target path:

1. `$83:BA06` starts from the leader's tile X/Y, probes its tile height through `$83:F988`, reads facing, and dispatches through the ROM direction table at `$83:BA54`. Direction handlers adjust DP probe X/Y (`$8F/$91`) and use map attributes `$01`, `$10`, and `$20` to decide whether to test an extra cell or reject the probe. A final blocked-bit check gates the actor scan. Actual table entries and map attributes are not available here, so no direction-to-cell list or reachability claim is made.
2. `$83:BAC2` scans actor slots from index 8 through the 40-slot actor table. Slots with actor-state bit `$04` set are skipped. A candidate must match probe Y and the horizontal predicate: exact actor tile X, with an additional actor-X-plus-one comparison when `$7F:E216 >= 2`. The matching slot index is returned through direct-page scratch and carry. This is a geometric source predicate, not proof that all candidate actors are NPCs.
3. For an eligible target, `$83:BB08` saves the actor slot and copies the actor ID into `$7E:09AB` and `$7E:09AC` (`WRAM_FIELD_INTERACTION_ACTOR_ID` and facing-actor ID). It invokes `$80:BFE7`, which uses scene-record group offset X=6 and writes the result to `$7E:09B7`; `$FFFF` rejects the interaction. The same routine rejects actor-state bit `$80`, otherwise sets bit 0, updates facing toward the leader, calls the group-facing helper, prepares field text-control state, and selects an interaction variant. Variant selection derives `(actor field $7E:1291 >> 5) + $45` when the actor-ID finder succeeds. None of these steps by itself proves that text is rendered: `field_event_control.c` installs the text pointer only in a separate event-control request path.

The controller's ordering has a concrete consequence: when `$83:BA06` returns a target, it calls `$83:BB08` and marks the input handled immediately. The later `$8E:C05F` object-reward path is therefore reached only when the actor probe did not return a target. This is source control flow, not a claim about a particular map or visible result. The map-specific Scene selector and its X=6 result contract are separately documented in `field-dialogue-text-vm-and-cursor.md`.

**Unknown:** contents of `$83:BA54`, concrete map attribute bytes, exact semantics of actor-state bits `$04/$80/$01`, actor record IDs and corresponding Scene rows, whether the selected variant starts a script in every caller context, and whether a target produces dialogue, an item, or another interaction. No ROM/runtime validation was performed.

## A/L object-reward fallback

When the actor-target probe returns no actor, `TryPlayerInteraction` calls `$8E:C05F`. This reward check first requires field input-lock offset `$17AA` to be zero. It then invokes the shared point-record search at `$83:B851` with initial cursor X=`$26`, stride Y=`4`, and the current probe coordinates in DP `$8F/$91`. The finder walks `$7E:F000 + X` by four bytes, stops at record-leading `$FF`, and compares X/Y at record offsets `+1/+2`. This is a separate use of the shared search helper from event triggers, whose observed caller uses a three-byte stride; the record interpretation is therefore caller-dependent.

For a matching record, the reward routine examines WRAM offset `$05B6` (`REWARD_CONTEXT`). `BIT #$01` selects the context-reward branch; otherwise it reads the record's leading ID byte and searches a three-byte-stride condition list rooted by the word at `$7F:D1A0` into the `$91:B8B5` data region. Each candidate key is masked with `$1F`; `$FF` terminates the search. Only a matching key reaches the condition-reward branch. Thus an A/L press with no actor target can be handled by a point-record reward path, gated by input lock and either context state or a matching condition record.

The downstream branches index reward values, test collected/choice state, and may enter spell/item description and announcement code. Those table payloads and authored map rows are absent, so this report does not assign a player-facing meaning to the four-byte record, the context bit, reward IDs, or the branch result text. No original ROM/runtime case was used.

## Select-to-transition branch and `$057C` alias

If A/L did not take priority, `$057C` is nonzero, and the Select press test succeeds, the controller calls `$83:83E0`. `Lufia2FieldEncounterHandoff` stores `$FF` in source byte `$7F:F8A3`, then calls `$83:83EB` (`Lufia2FieldBattleTransition`). That transition waits for field-column uploads, runs transition/fade children, and calls the encounter/battle sequence. `$FF` is the recorded source sentinel in this route; exact user-facing purpose and originating mode remain unassigned. The controller returns with the Select branch handled.

The `$057C` address has source-local aliases in several subsystems: `DEVELOPER_INPUT_ENABLED` in `field_developer_controls.c`, `WORLD_MOVEMENT_ENABLED` in `world_scene.c`, `INPUT_PAUSE_ENABLED` in battle frame input, and `MAIN_MENU_SHORTCUTS` in main-menu dispatch. Boot and screen setup clear the byte. In `Lufia2FieldRunDeveloperControls`, second-pad high-byte bit `$20` (Select) XOR-toggles `$057C`; that routine is exposed through the diagnostic bridge, and no normal field-loop call to it was found in the pinned source search. The checked-in source search found no other ordinary nonzero store to `$057C`. Thus the source strongly suggests that the player's Select-to-transition branch is gated by a developer/diagnostic input-enable state after reset, but the absence of a caller in the modeled source and the shared aliases leave actual retail reachability unproven.

The `$83:83EB` post-battle/return branch is described separately in [battle encounters, turn order, and outcome](battle-encounters-turn-order-and-outcome.md). This join adds the player-controller call site and the `$FF` source write; map/session-specific state remains unverified.

## Reward value tag and announcement path

The reward-resolution helpers stage a two-byte `REWARD_VALUE` at `$7F:D4EF` before the common description path. In `DescribeObjectReward`, the high byte is tested by its negative/sign flag:

- Sign set: the low byte is written to `WRAM_MENU_SPELL_RECORD_ID` (`$0A0B`), then child `$81:F414` is called.
- Sign clear: the low byte is written to `WRAM_ITEM_RECORD_ID` (`$0A06`); high-byte bit 0 is stored in the adjacent ID byte, then child `$81:F1C5` is called.

Both routes then pass `$0B77` (the 54-byte record buffer) to `$8E:B5FB`. This proves a tagged spell/item distinction at this caller and the widths used to stage the IDs; it does not prove that the branch has granted or added the reward yet, nor name the result of those child routines.

The announcement selector reads the reward tag/description state and writes actor claim animation fields. A sign-set reward stores animation `$1C` and timer `$0A`, returning byte `$35`. For a sign-clear reward, description-kind values at least `$40` are reduced by `$40`, stored as animation with timer `$18`, and also return `$35`. Lower values are stored directly with timer `$0A`; description-flags bit `$20` selects return byte `$36`, otherwise `$33`. These byte outputs and WRAM writes are source facts; their display labels and table-generated values are unavailable.

The common presentation path calls screen/fade and field-render children, selects a facing action through `$83:C1A5`, sets text pointer `$E000` in bank `$7E` at position `$0440`, and writes `$C4` to the message timer. Its wait loop advances field frames and checks for counter `$C8`, with a source guard of 4096 loop iterations; a later NMI-frame change poll has a 65536-iteration guard. Then the function copies the reward bytes into remaining-value state. The nonnegative route writes ordinal 1 and operation 4 before calling `$82:E746`.

That state-table edge is now joined to the checked-in USA listing: `$82:E746` dispatches through the inline table at `$82:E74B`; selector 4 reads the word at `$82:E753`, bytes `0C E8`, and targets `$82:E80C`. The pinned function index and source identify this as `Lufia2MenuOpenItemSelection`. It calls `$82:F9F2` (`Lufia2InventoryAddMenuItem`) first. That helper classifies the ID via `$82:FA2E`; result `$02` takes the packed-inventory route. It checks for an existing stack and either increments it (capped at 99) or seeks an empty entry in the 96-slot inventory. A quantity exactly at 99 or no empty slot returns with carry set; the normal completion clears the staged selected-ID byte and returns carry clear. Other possession-class results bypass the packed-inventory write and also finish carry clear, without a source-level name assigned here. `$82:E80C` enters further selection-menu setup only when carry is set and item quantity is below 2. The reward caller wrote quantity 1 before dispatch, so its call satisfies that quantity comparison if the value survives as traced. This closes the dispatch and capacity-failure gate, not the UI's exact purpose or the authored reward row.

## Reward overflow selection dispatch

The carry-set/quantity-below-2 branch at `$82:E80C` prepares menu state, clears `$7E:1556` (`WRAM_MENU_SELECTION_REFERENCE`), calls `$82:8069`, saves direct-page `$30` to `$7E:1558`, then calls `$82:E8B2`. `$82:E8B2` preserves that mode, calls `$82:F660`, reloads the preserved byte and dispatches through `$82:E8CB`. The mode dispatcher uses an inline relative-address table; the entry for mode value 4 resolves to `$82:B104` (`Lufia2MenuRunItemSelection`). The upstream source models the dispatcher, and the USA listing provides the inline bytes. This establishes that mode 4 reaches the item-list selector; it does not establish that every reward overflow caller enters with mode 4, because this path inherits `$30` rather than assigning it here.

At `$82:B104`, the selector writes `$FFFF` to `$7E:0A7A` (`WRAM_MENU_LIST_MODE`), prepares the list through `$82:9D55`, and loops on `$82:8B08` input results. Result 2 follows list-index/cursor handling and repeats. Result 3 checks the current selected ID; zero permits close, while a nonzero ID reads the item record at `$81:F194` and tests bit `$20`. If bit `$20` is clear, the routine checks `$7E:1562` and permits close only when that byte is zero. If bit `$20` is set, this branch does not permit close and repeats the selection loop. A permitted close invokes `$86:8B32` and returns. Results 6/7 take a separate navigation path and repeat. These are source-level state and branch facts; names for the input result codes and item-record bit are not established here.

**Still unresolved:** the selected item ID and `$7E:1562` meaning at this call site; how this selector's returned state is consumed after `$82:E80C`; whether another caller performs a remove/replace operation; and whether a full-inventory reward is discarded, queued, or otherwise handled. The traced selector loop itself contains no packed-inventory write. No ROM image or runtime session was used, so do not describe this as a proven replacement prompt or reward-loss policy.

Reproduction searches: `rg -n 'Lufia2MenuOpenItemSelection|Lufia2MenuRunSaveSelection|Lufia2MenuRunItemSelection|Lufia2MenuDispatchSaveMode' upstream/Lufia2SNESRecomp/lib/lufia2-decomp/src`; inspect `menu_inventory_capsule_callers.c`, `menu_selection_callers.c`, `menu_dispatch_callers.c`, `title.c`, and the `$82:E8CB` region in `recomp/program/usa.asm`.
