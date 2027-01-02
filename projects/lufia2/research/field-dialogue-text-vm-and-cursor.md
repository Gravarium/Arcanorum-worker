# Field dialogue text VM and cursor path

### Text-state subtract-variable command

The `$80:A3FF` handler reads a selector and one operand byte. It indexes the byte variable array at `$7E:079E + selector`, computes `initial - operand` modulo 256, and writes the result back to that slot. A source-inclusion harness exhausts all 256 selector values, all 256 initial bytes and all 256 operand bytes (16,777,216 cases), checking adjacent variable canaries and script cursor/CPU return. This is source-level behavior; authored operands and the `$80:CA14` opcode-table entry remain unknown.

### Text-state palette-word commands

The `$80:B7A6`, `$80:B7B4` and `$80:B7C2` handlers share a three-byte read: selector, low data byte and high data byte. The selector is doubled in 8-bit A, transferred to 16-bit X, and used as a byte offset into the CGRAM buffer. Add and subtract use 16-bit accumulator arithmetic; set loads the full DP word. The test now covers 879,617 source-level cases: all selectors against six boundary word values, every 16-bit payload for add/sub against four current values, every set payload at five selectors, plus one actual three-byte set command that crosses `$80:FFFF` to `$81:8000`. It checks the `$73` update, selected output word, cursor advance, synchronized script-bank/DBR rollover and CPU/stack return. Decimal mode is clear in these fixtures. This does not identify authored operand values, original palette contents or rendered colors.

The three values above are native handler addresses, not text opcode bytes. `TextOpcodeIndex` doubles the script opcode and `TextEngineRun` reads a handler word from `$80:CA14 + 2*opcode`. A repository-wide search finds the indirect jump at that table (`usa.asm` `$80:9D3B`) but no table definition or data rows; the active USA listing contains only the jump instruction. The focused harnesses call the handler dispatcher by native address, so they do not establish which opcode byte selects add, subtract or set. All three opcode IDs and authored-script reachability stay unresolved until the table bytes are available.

### Text-state glyph-offset command

`Lufia2TextExecuteStateCommand` `$80:B7EF` reads two bytes. The first is shifted left once while A is 8-bit and stored in DP `$54`; the second is written to Mode-7 register `$211B`, followed by zero to the same register, then `$40` to `$211C`. The routine reads the low word of the Mode-7 product, adds the stored 8-bit doubled selector with carry clear, and stores the 16-bit sum at `$7E:125D`. It then clears typing-sound state and returns after consuming two bytes. The source-inclusion harness exhausts all 65,536 operand pairs using a synthetic register stub for precisely those writes and the product read. Since the shift is 8-bit, selector bit 7 is discarded. This is source-level arithmetic evidence; the stub is not a hardware timing model, and authored operands/rendered glyph offsets remain unknown.

### Text-state no-op dispatch

The `$80:B33E` switch case returns handled without reading operands or writing memory. A source-inclusion harness covers all 256 accumulator low-byte values with varied legal CPU flags, DBR, X/Y and stack values; the full CPU-state struct remains unchanged and the bus write count stays zero. An unrecognized handler address returns false. This proves only the checked-in C dispatch contract, not which scripts use the branch.

### Text mosaic-transition state command

The `$80:BA00` branch of `Lufia2TextExecuteStateCommand` consumes no script bytes and writes fixed values to five state bytes: `$F8` to `$7F:D0F2`, `$00` to `$7F:D0F3`, `$01` to `$7E:09AA`, `$00` to `$7E:0582`, and `$88` to `$7E:0581`. A source-inclusion harness checked all 256 initial-byte patterns and canaries around those destinations. This establishes the checked-in C behavior only. Battle transition code separately uses `$C4` for its fade-control write; the values are distinct and no equivalence is inferred. The visual transition, authored command bytes, and exact retail runtime path remain unverified.

Status: bounded source-level mapping. This report does not claim that all dialogue scripts, text strings, or opcode meanings have been recovered.

## Evidence basis

- Checkout recorded in [SOURCE_BASIS.md](../SOURCE_BASIS.md): `Cellenseres/Lufia2SNESRecomp`, including the pinned `Lufia2Decomp` submodule.
- Inspected source:
  - `lib/lufia2-decomp/src/field/field_event_control.c`
  - `lib/lufia2-decomp/src/field/field_scene_records.c`
  - `lib/lufia2-decomp/src/field/field_update.c`
  - `lib/lufia2-decomp/src/field/field_event_script.c`
  - `lib/lufia2-decomp/src/field/field_event_conditions.c`
  - `lib/lufia2-decomp/src/field/field_event_triggers.c`
  - `lib/lufia2-decomp/src/field/field_record_search.c`
  - `lib/lufia2-decomp/src/field/field_object_motion_resources.c`
  - `lib/lufia2-decomp/src/field/field_bootstrap.c`
  - `lib/lufia2-decomp/src/field/scene_bootstrap.c`
  - `lib/lufia2-decomp/src/field/field_interaction.c`
  - `lib/lufia2-decomp/src/field/field_actor_contact.c`
  - `lib/lufia2-decomp/src/actor/object_vm.c`
  - `lib/lufia2-decomp/src/actor/player_controller.c` (native child-service routing)
  - `lib/lufia2-decomp/src/text/text_engine.c`
  - `lib/lufia2-decomp/src/text/text_internal.h`
  - `lib/lufia2-decomp/src/text/text_script_commands.c`
- The source models native 65816 state and banked memory accesses. This pass did not read an original ROM, execute the game, or validate concrete NPC dialogue data.

## Confirmed source behavior

### Event request to script pointer

`Lufia2FieldBeginEventControl` stores the requested field-event key from WRAM `$120A`, calls `Lufia2SceneScriptFindRecord` (native entry `$80:C12E`), then writes the selected Y pointer to the text script pointer at `$09B7`. It proceeds to prepare text/event-control state. The preparation path sets the text state to `$80`, clears caller and return-bank state, prepares the window/tile setup, and initializes the speaker/request fields to `$FF`.

The scene script record lookup scans keyed records through an `$FF` terminator. For a matched key, it reads a relative word and resolves the target against the record base in the associated bank. The operand reader advances Y and, on 16-bit pointer wrap, advances the script bank and resumes at `$8000`. This is a banked data contract, not evidence that every map/NPC key or target has been enumerated.

### Text state and dispatch loop

Relevant WRAM fields identified in `text_internal.h` and `text_engine.c` include:

- `$099B`: text state
- `$099E/$09A0`: script base pointer/bank used by relative GOTO targets
- `$09B7/$09B9`: current script pointer/bank
- `$1252/$1254`: caller pointer/bank for a subscript
- `$1257/$1259/$125A`: return pointer/bank/count work state
- `$126A-$126E`: choice index, table pointer/bank, and entry count

### Region-coordinate state command

The `$80:ABF9` handler reads two script bytes. For selector values below 2, it clears `$7E:09E7` and stores the second byte at `$7E:09E6`. For selector values 2–255, it stores the first and second bytes at `$7E:05C0/$7E:05C1`. `tools/text_region_coordinates_test.c` exhausts all 65,536 byte pairs and checks both writes, two-byte cursor advance and CPU/stack return state. The source does not establish human-facing coordinate names or authored command usage.

### Layer-section state command

The `$80:B67D` handler transforms its first byte into a 16-bit X selector and writes the following two script bytes to `WRAM_FIELD_LAYER_SECTION_WORD + X` and `+X+1`. The named workspace base is `$7F:D020`, with `WRAM_FIELD_LAYER_SECTION_WORD_COUNT = 4`; the handler has no local check limiting X to 0–3. `tools/text_layer_section_test.c` exhausts all 256 selector values × all 65,536 two-byte payloads and checks the direct destination arithmetic and three-byte cursor advance. This does not establish that authored scripts use selectors outside the named four-word span.

### Brightness fade state commands

The `$80:B9B2` fade-out and `$80:B9DA` fade-in handlers use one byte in two parts: the low nibble is stored at `$7F:D08F` as frames per step, and four logical right shifts place the high nibble at `$7F:D090` as brightness step. Fade-out initializes `$7F:D091` to 15 and sets screen-effect bit 0; fade-in initializes brightness to 0 and sets bit 1. Both clear the frame counter `$7F:D092`; `OpTestBits` preserves unrelated bits in `$7E:1261`. `tools/text_brightness_fade_test.c` exhausts both handlers × all 256 operand bytes × all 256 screen-effect bytes (131,072 cases), checking the pointer and CPU return state too. This proves source staging and byte arithmetic, not authored fade values or visual timing.

### Sound-suppression state command

`Lufia2TextExecuteStateCommand` dispatches `$80:AC73` to the sound-suppression updater. It consumes one byte through `Lufia2TextNextByte`, then applies `SEC; SBC #$FF`: only operand `$FF` leaves carry set and clears map-flag bit `$02`; every other byte produces borrow and sets that bit. `tools/text_sound_suppression_test.c` checks all 256 initial map-flag bytes × all 256 operand bytes, including normal script-pointer advance from Y `$8100` to `$8101` and stack/DBR return. It does not assert an opcode-table byte or authored-script reachability. Pointer bank rollover remains a separately tested reader path and is not composed through this command fixture.

### Actor-control state command and unresolved script byte

The source names a text-state command handler `SET_ACTOR_CONTROL` at native entry `$80:ADEC`. `Lufia2TextExecuteStateCommand` is called by the text interpreter after its specialized opcode handlers; the command then calls `Lufia2TextNextByte` with continuation address `$80:ADEE`, so it consumes one byte operand from the current banked text script. A zero operand sets bit 0 of `$7E:09A6`; every nonzero byte clears that bit. Field actor movement code consults this gate when updating the five-byte action-history trail (see the actor capacity report). The new [`text_actor_control_test.c`](../tools/text_actor_control_test.c) executes all 65,536 actor-control-byte/operand-byte pairs through the actual state-command dispatcher and verifies bit-0 set/clear behavior, preservation of other bits, pointer advance, and caller-state return. This does not identify a script opcode-table byte or any authored use.

This handler address is not itself the script opcode byte. The text interpreter obtains a handler by indexing the bank-$80 table at `$CA14 + 2*opcode`, but the corresponding table contents are not present in the pinned source listing available here. The exact opcode byte that resolves to `$80:ADEC`, and whether authored text scripts invoke it, therefore remain unknown. In particular, do not identify it with byte `$B5`: the separate `TEXT_OP_B5` handler is `$80:ADD1` and has different state effects.

**Evidence class:** handler address, dispatch family, one-byte operand read, and zero/nonzero bit behavior are source-confirmed. Opcode-to-handler table row and authored-script reachability are unverified because table data and the exact ROM are unavailable in this workspace.

The text step entry is `$80:9CB8`. The print-delay check can defer a step. Each active step selects the script data bank and restores any finished nested-script frame, then stores the current Y pointer and classifies the next byte. With the text-state mode bit enabled, source distinguishes:
- byte below `$10`: opcode path, indexed as `opcode * 2` into the native handler table at `$80:CA14`;
- byte `$10-$7F`: glyph path;
- byte `$80-$FF`: subscript selector, transformed by subtracting `$80` and looked up in the long table at `$8E:EA00`, with target based at `$8E:EA00`.

When the text mode bit is clear, the engine closes the current window before continuing through its state-dependent path. The source keeps opcode/word execution budget limits (4096) and may return or hand off to code outside the native cases. A limit is a safety boundary of this implementation, not evidence that actual original scripts use that many operations.

### Prompt auto-advance timer

`Lufia2TextPromptTickWithServices` (`$80:9C80`) reads the 8-bit timer at `$7E:1265`. If nonzero, it increments the elapsed byte at `$7E:1266` modulo 256, then compares the configured timer against the incremented elapsed value and returns while `timer >= elapsed` (unsigned 8-bit compare). Equality still waits; continuation is possible only after elapsed becomes greater than the configured value. If the timer is zero, the tick instead checks a newly pressed A/L input and returns when neither is pressed.

The actual-source harness `tools/text_prompt_tick_test.c` checks ordinary and equality waits, the `$FE→$FF` boundary, `$FF→$00` wrap, and the zero-timer/no-button wait. The wrap fixture shows that a configured timer `$FF` remains in the wait branch after elapsed wraps, because every 8-bit elapsed value is `<= $FF`. Opcode `$49` can write the full byte to `$1265`; whether authored scripts use `$FF` there is unknown. This records the C/source comparison semantics and does not establish original-ROM behavior or intended timer range.

The `tools/text_prompt_tick_test.c` harness exhaustively checks all 65,536 `(timer, elapsed)` byte pairs against the actual handler: it verifies the 8-bit elapsed increment when timer is nonzero, no increment on timer zero, expected wait versus close branch, and stack/program-bank return. It also reaches the real close-window branch from the prompt timer and checks input gating. At timer zero, A (`$80`) and L (`$20`) each advance/close when both held and newly pressed; X (`$40`) does not. These cases seed the direct-page held/pressed bytes and verify stack/bank return. The cases do not model button polling over frames or authored user input. The same harness reaches the real close-window branch from the prompt timer. With timer 3, elapsed 3, and text state `$08`, the tick increments elapsed to 4, takes the strict `timer < elapsed` path, clears the text state and returns with the synthetic stack and program bank restored. This complements the equality case (timer 3 / elapsed 2 increments to 3 and remains waiting) and `$FF` modulo-wrap case. These are synthetic source tests, not authored script or retail-ROM evidence. It is a source-level boundary fixture; no authored timer value or ROM behavior is inferred.

The source also ties this counter to text opcode `$01` (`WAIT_FOR_BUTTON`, handler `$80:9DB3`). That handler zeros `$1266`, stores the already-advanced script Y back to `$09B7`, leaves `$1265` untouched, and exits the text step. In command mode (text-state bit 0 clear), opcode `$49` reaches the byte-store handler `$80:B837` and writes its one-byte operand to `$1265`. `tools/text_wait_button_opcode_test.c` composes a synthetic `$49,$FF,$01` stream through the actual text engine, then calls the actual prompt tick: `$1265` becomes `$FF`, `$1266` is reset by `$01` and advanced to 1 by the next prompt tick, and the comparison remains in the wait branch. It also checks cursor and CPU return state. This confirms the source-level setter/reset/tick relationship; authored occurrence of that operand sequence and the original dispatch table remain unknown.

### Subscript and end behavior

The subscript call stores the caller's Y and script bank, indexes the `$8E:EA00` offset table, adds the `$EA00` base, updates the current script pointer, and selects the subscript bank. End opcode handling checks whether a caller bank is active: with no caller it uses the finish-script path or hands off; with a caller it restores the caller bank and pointer and clears caller state. A second return-pointer/count mechanism is checked at the start of each step to unwind counted nested work. Exact script data and all nesting patterns are not present in the report evidence.

### Scripted-battle level byte and opcode `$CC`

The text-menu handler `START_SCRIPTED_BATTLE` at `$80:B909` copies `$7E:0BBB` to `$7F:D4F7` before entering the encounter sequence. Text opcode byte `$CC` dispatches to `$80:B69F` (`TextOpRaise0B62`). That handler first checks `$0B62`; only when the base byte is zero does it load candidate `$7F:D4F7`, compare it with byte `$0B62+X`, and, when the candidate is greater than or equal, store the candidate into `$0B62`. This is the exact source-level use of the copied byte. The meaning and producer of `$0BBB`, the live X selector, the extent of the indexed `$0B62` data, and whether authored text scripts combine these paths remain unresolved. The world-map special encounter also reads `$0BBB` under the source label `WORLD_PARTY_LEVEL`; see [the encounter report](world-map-encounter-selection.md#0bbb-consumer-cross-check).

### Choice menu

Choice opcode `$0B` moves the cursor for up/down input and wraps within the stored choice count. A/L confirms and follows the selected entry's target. The target is read through the stored choice table bank and pointer, then added to the script base and switched back to the base bank. B closes the window and resumes the appropriate text-state path. `tools/text_choice_navigation_test.c` now executes the actual choice opcode handler over six synthetic input cases. Four navigation cases check up/down, wrap from first to last and last to first, simultaneous-direction precedence, cursor-tile erase/draw, and script cursor/CPU return. A confirmation case follows a synthetic table offset through script-base addition and publishes the selected target pointer/bank; a B case closes the window while leaving the script pointer/bank unchanged. Twenty-eight assertions pass. The fixture does not identify visible choice strings or actual choice outcomes in individual NPC scripts.

### Glyph and pacing path

The engine has a 16-byte-per-glyph font source at long address `$9A:F970` (source constant `$9AF970`), and the glyph upload destination uses VRAM word base `$1800`. Glyph rendering fills a 16-row buffer and uploads through the PPU/DMA helper. Text line advancement adds `$0400` to the stored line start. Print countdown, row queueing, glyph advance, and typing-sound updates are separate parts of the text step; a source mapping of these routines does not establish exact frame pacing for all script contexts.

### Field event VM to text VM bridge

A more specific caller path is visible in the pinned source:

1. The field event VM dispatches handler `EVENT_OP_BEGIN_SCENE_CONTROL` (handler address `$80:D6B4` in the source enum). Its dispatch path assigns a heavy-opcode budget weight and calls `Lufia2EventControlOpcode`.
2. That opcode routine reads the next event-script byte through `Lufia2EventNextByte`. It preserves the event script data bank and Y cursor, sets the scene-record search index to X=4, and calls `Lufia2FieldBeginEventControl` in bank `$83`.
3. `Lufia2FieldBeginEventControl` stores the operand byte at WRAM `$120A`, calls `Lufia2SceneScriptFindRecord` using X=4, and stores the returned Y pointer as the active text pointer at `$09B7`. It then prepares text state `$80`, clears caller/return banks, tests an actor-state bit and calls the field object-slot marker, and sets speaker actor/request to `$FF`.
4. Control returns to the event interpreter after the operand has been consumed. The field update path (`Lufia2FieldEventTickWithServices`) first runs event/timer child calls, then checks text state: prompt-related bits route to the prompt tick; otherwise a negative text state routes to `Lufia2TextEngineStepBodyWithServices`.

`tools/field_tick_text_engine_bridge_test.c` composes the field-event lookup with the actual text opcode loop. Its first fixture starts in text state `$80` with cursor `$7E:8000`, script byte `$01`, and handler-table entry `$9D:B3`; the field tick calls its two timer children, executes `WAIT_FOR_BUTTON`, advances the text pointer to `$8001`, clears prompt elapsed, and changes text state to `$82`. The second fixture first calls actual `Lufia2FieldBeginEventControl` with synthetic request key `$42`. A synthetic per-map Scene record rooted at `$87:8000` matches the key and installs text pointer `$87:8060`; the text script begins with actual opcode `$0B CHOICE`. Pressed A selects entry 1 in a synthetic two-entry relative-target table, whose offset `$0090` resolves against the Scene base `$8000` to `$87:8090`. That target runs actual `$1A SET_FLAG` with flag index `$0B`, then actual `$15 GOTO_IF_FLAG`; synthetic mask `$80:BE48=$08` makes the branch taken to Scene-base offset `$0010` (`$87:8010`), where actual `$01 WAIT_FOR_BUTTON` exits at `$80:9DB2`. The test checks request key, installed pointer, final pointer `$87:8011`, flag byte `$7E:077F` bit `$08`, choice index 1, and restored field caller state. This confirms a source path from a Map-Logic event request through a keyed Scene record and text choice into a flag-gated dialog continuation. All record/table/mask/script bytes are synthetic; it does not identify original NPC keys, choice text, quest flags, authored targets, or rendered runtime behavior.

The actor integration fixture now composes beyond the selector boundary: actual `$83:BB08` resolves synthetic actor key `$23` through the X=6 Scene finder and installs `$87:8100/$87`. The following `$80` field tick runs its two timer children, dispatches actual choice opcode `$0B`, and handles a synthetic A press on entry 1. Its choice table offset `$0030` plus script base `$8100` forms target `$87:8130`. The selected path runs actual `$1A` (`SET_FLAG`) with operand `$0B`, then actual `$15` (`GOTO_IF_FLAG`) with the same flag and relative target `$0050`. With a synthetic 8-byte one-hot mask table, flag 11 sets bit 3 of event-flag byte 1 at `$077F`; the true branch reaches `$87:8150` and executes actual `$01` (`WAIT_FOR_BUTTON`). The harness checks final pointer `$87:8151`, text state `$82`, and restored CPU frame; an `$FF` sentinel at the false-branch fallthrough is not reached. This composes actor-keyed selection, field tick, choice, event-flag mutation, conditional branch, follow-up opcode, and engine return. Scene/script bytes and flag masks remain synthetic; no authored quest flag or choice row is claimed.

`tools/text_flag_branch_exhaustive_test.c` directly sweeps the actual `$15 GOTO_IF_FLAG` handler over all 256 byte-sized flag indices in both clear and set states (512 cases). It checks the derived 32-byte event-flag index, one-hot mask, clear-state operand skip, set-state relative goto, bank selection, and caller CPU/stack contract. The synthetic mask table uses powers of two. At this direct-handler boundary the enclosing text loop has not yet copied its next Y into `$09B7`; the test deliberately checks that publication remains for the next text-loop head. This exhausts the handler's byte input domain, not authored quest-flag use or ROM values.

The expanded `scene_event_control_integration_test.c` now executes `Lufia2EventControlOpcode` as well as the lower keyed-record helper. Its third synthetic case starts with a script key at bank `$85`, Y=`$9000`, and verifies one-byte cursor advance, request-key storage, keyed pointer `$87:8060`, and restoration of PB/DBR/stack. This checks the local `$D6B4` handler contract; it does not prove the raw `$BB` word in the absent `$E5A4` table.

The source also contains `Lufia2SceneScriptSelectRecord`, a distinct call site for the same keyed record finder; it uses X=6 and writes the result to `TEXT_SCRIPT_POINTER` `$09B7` while the finder stores the selected bank at `$09B9`. The audited `$83:BB08` actor-interaction parent supplies its selected actor ID as the key to this selector, so this is a direct actor-keyed text-script-pointer path distinct from the event-VM route (X=4 plus a script operand). Exact retail actor rows and pointer targets remain unavailable.

### Dictionary references and pre-measurement

The text-layout source (`text_layout.c`, native entry `$80:C652`) performs a measuring pass before text rendering. It walks script bytes, saves/restores the current script bank and pointer, and stores the maximum width and line count in the text work area.

The source-level dictionary reader takes a 16-bit dictionary index, reads a word from the pointer table at `$8E:EA00 + 2*index`, then scans bytes at `$8E:EA00 + offset` until a zero terminator. The text measurement parser invokes this reader for subscript-style bytes (`>= $80`) and for its explicit text control forms `$05` and `$06`, which consume an additional index byte. This establishes that at least some visible text is composed through dictionary references rather than stored as plain one-byte glyphs. The parser also has special handling for newline/control bytes and glyph-width records; the report does not assign meanings beyond those observed branches.

This is strong source evidence for a dictionary-indexed text representation and window sizing, but not a decoded dictionary. Although the cloned `recomp/program/usa.asm` listing contains reads from `$8E:EA00`, it does not supply the actual bank data values in this workspace. The dictionary strings, pointer values, exact English text, and complete byte-to-character map therefore remain unknown here.

### Per-map scene record bases

The scene-record finder does not identify a map on its own. Field setup first selects a per-map base from an eight-byte record table beginning at `$87:8010`: it multiplies the current field map ID by eight, reads the word at the record start, adds `$8000` to form the bank-window pointer, and reads the adjacent bank byte with `$87` added. Those values become the scene-record base/bank consumed by the keyed lookup.

The separate `Lufia2SceneRunMapText` path also indexes the same table with map ID times eight, but reads fields at offsets `+3` and `+5` for a script pointer/bank and then enters the text engine after scene-script pointer setup. Thus the source contains both a keyed scene-record path used by event control and a map-selected text path. The current source establishes their distinct setup; it does not provide table contents or prove how every map uses the map-text path.

### Interaction probe to event-script slot

The source also provides a bounded path from a facing interaction into the field event VM:

1. `Lufia2ObjectStartInteractionEvent` probes the next tile from the object's/player-facing context and calls `Lufia2FieldStartEventAtProbe`.
2. The probe path invokes `Lufia2FieldFindPointRecord` with a three-byte record stride. The search walks the staged record window at `$7E:F000), compares the probe coordinates with record bytes at offsets +1 and +2, and stops on a leading `$FF` byte.
3. On a match, the caller reads the record's leading byte, doubles it to form the Y selector, and calls `Lufia2FieldStartEvent`. This is a staged point-record-to-event-list selection; the value is not established as a human-readable NPC ID.
4. `EventStartBody` resolves that selector through the field event list machinery. If it finds a startable entry, it chooses an available one of eight event slots, arms its timer, and saves the event script pointer/bank plus the probe coordinates. The event script can then execute the scene-control handler described above, which carries a separate request key into the scene-record lookup.

Position events have a separate caller that enters the same event start routine with its own selector. This means facing interaction and position-trigger scripts converge on event-slot scheduling, but they need not select the same event list. The staged record at `$7E:F000`, the event-list data, scene-record data and text dictionary are separate parts of the chain; their exact original values are not in the checked-in source artifacts.

## Classification

- **Confirmed from pinned source:** facing interaction probe → staged point-record match → event-list selection → event-slot pointer/bank capture; per-map eight-byte scene record selection; event-VM scene-control handler → operand byte → keyed scene-record lookup → text pointer installation → per-field-tick text dispatch; dictionary-pointer lookup and NUL-terminated entry scan during pre-measurement; event key lookup and relative-target formation; text pointer/bank state; `$1260` text-typing sound consumer and due-phase toggle through `TextTypingSoundDue` → `$84:8766` deferred sound queue, gated by window mode and field-map mute bit `$02`; byte-classification thresholds; subscript offset-table addressing; choice navigation and pointer selection; glyph data stride and VRAM base; explicit handoff and bounded dispatch behavior.
- **Inference:** the event-control path is the bridge used for field/NPC dialogue when an event request resolves to text. A concrete NPC-to-text request should be traced through its caller and real scene records before asserting an individual dialogue route.
- **Unknown:** actual dialogue and dictionary strings, concrete point-record/event-list joins, per-map scene-table values and NPC request keys, and full byte-to-character mapping; complete opcode meanings and operands; concrete NPC/map key-to-script targets; every subscript target; exact SPC/sample mapping for actor-selected typing-sound values and script-dependent timing; complete original-ROM/runtime parity.

## Source-level scene actor placement

`Lufia2TextPlaceNextSceneActor` (`$80:BC3D`) branches on bit `$10` of `WRAM_FIELD_RELOAD_FLAGS`. With the bit clear, it calls `$80:BC98` to place the next scene actor and increments the DP `$A7` actor-slot cursor. With the bit set, it calls `$80:C0B7` twice to perform the existing-actor lookup path and leaves that cursor unchanged. `tools/text_next_scene_actor_test.c` executes both branches with synthetic WRAM and checks child order, target/site/frame, slot state, and CPU/stack return state; it also forces unwind at each of the three child sites and verifies the returned site and outstanding frame. This confirms a source routine contract, not which branch any authored scene takes.

`Lufia2TextFindFreeActorSlot` (`$80:C1C3`) scans the 40-byte actor-sprite table at `$7E:05D2` in ascending X order for `$FF`. If it finds a free slot, it stores X at DP `$A7`, enters `$84:82D5` to prepare actor offsets, and returns with carry clear at `$80:C1DE`; if all 40 entries are occupied it returns carry set at `$80:C1D6` without storing a new slot. The offset helper computes DP `$A9 = 2 * slot` and DP `$AB = 3 * slot` for the tested valid range 0–39. `tools/text_free_actor_slot_test.c` checks every first-free index and the full-table route against the actual source. This describes allocation arithmetic only; it does not identify scene populations or actor meanings.

`Lufia2TextPlaceActorFromScript` (`$80:BC98`) issues five child calls in source order: actor-offset preparation `$84:82D5`, two `$80:C0B7` value lookups, then `$80:C01D` and `$80:C1A7`. The first lookup result is stored as the actor ID at `$7E:05FA + slot`; the second is stored in the actor-sprite table `$7E:05D2 + slot`. The source then computes the 8-bit result of `actor_id - $4F` with carry set before the final two child calls. `tools/text_place_actor_from_script_test.c` verifies the ordered call boundaries and synthetic values around `$4F`, including `$4E`, `$4F`, and `$FF`; it also forces an unwind at each child call and confirms the reported site and outstanding frame. The lookup meanings and authored values are not identified by these fixtures.

`Lufia2TextSetWindowMode` (`$80:BCBC`) stores the mode byte returned from `$80:C0B7` and tests bit `$02`. When clear, it returns to the text dispatcher without palette upload. When set, it temporarily widens A/X, copies `$20` bytes from `$A6:BFE0` to `$00:0500` (WRAM mirror `$7E:0500`), restores 8-bit A, stages DP `$73 = $80`, invokes `$80:BF0B`, then restores the saved DBR and Y. `tools/text_window_mode_test.c` checks mode `$03` for the bit-set branch, both child unwind boundaries, the copy destination and state return. If the second child unwinds, DBR remains `$00` and Y `$0520` with a five-byte outstanding stack difference; the normal return restores DBR/Y. It does not establish original palette bytes or which scenes use each mode.

The four scene-setup handlers share `SceneSetupContext`: PB must be `$80`, A8/X16, D=0, decimal clear, and stack `$1F10..$1FFC`. Child-driven handlers also require a non-null child callback. `tools/text_scene_setup_guard_test.c` checks each of the seven individual invalid contexts across `Lufia2TextFindFreeActorSlot`, `Lufia2TextPlaceActorFromScript`, `Lufia2TextPlaceNextSceneActor`, and `Lufia2TextSetWindowMode`, plus the null-child route for the latter three. All 31 fixtures hand off at the entry PC without a child call. These are source entry contracts; they do not prove which runtime caller supplies those contexts.

## Next bounded closure

Locate and document one concrete field caller that raises an event request, then join its request key through the scene-record base and target using actual ROM data. This requires the exact ROM or a checked-in extracted data artifact. Until then, do not claim a complete dialogue catalog.


## Text-Interpreter: Byteklassen, Steuerfluss und Render-Takt

Weitere Quellcodeprüfung des Text-/Cutscene-Interpreters (`src/text/text_engine.c` und `src/text/text_script_commands.c`):

- `$80:9CB8` ist der Engine-Schritt. Vor dem Lesen wird der Druck-Countdown geprüft; wenn er nicht abgelaufen ist, yieldet der Schritt. Sonst lädt `TextStepEnterScript` den gespeicherten Scriptpointer und Scriptbank, setzt die Datenbank auf diese Bank und behandelt ausstehende Subscript-Rückkehrzähler.
- `TextScriptHead` speichert Y als Scriptpointer und klassifiziert den nächsten Bytewert: unter `$10` wird er als Steueropcode weitergereicht; `$10..$7F` wird als Glyphnummer gesetzt und zum Druckpfad geleitet; ab `$80` wird der Subscript-Aufrufpfad genommen. Das ist der Quellcodevertrag dieser Funktion, nicht eine Dekodierung aller Textbytes im Original-ROM.
- Steueropcodes werden über `$80:CA14 + opcode*2` zu Handleradressen aufgelöst. Die Engine verarbeitet danach eine Folge spezialisierter Familien (Cave/visibility/script/state/actor/scene/field/render/tile/system/menu/party/color/object/camera). Ein unbekannter oder nicht abgeschlossener Pfad kann an eine native Adresse zurückgeben; das ist kein Beweis, dass das ROM-Steuerbyte undefiniert ist.
- Subscript-Offsets liegen laut Quellkonstanten in einer Tabelle ab `$8E:EA00`; Call/Return-Zustand umfasst Scriptpointer und Bank plus einen Wiederholungszähler. Die Text-Bank wird für jedes Script als DB geladen. Byte-/Pointerübergänge über Bankgrenzen müssen daher im Interpreterpfad erhalten bleiben.
- Glyphdruck speichert den Scriptpointer, erzeugt aus 16 Byte Fontdaten pro Glyph 32 Byte Tilematerial mit Attribut, queued die VRAM-Kopie an Basisadresse `$1800` und setzt Druckdelay/Typing-Sound. Ein Zeilenupload kann den Druckschritt zusätzlich unterbrechen. Textsichtbarkeit ist daher an Tick-/Uploadfortschritt gebunden; ein Dialogdump allein bildet die sichtbare Ablaufreihenfolge nicht ab.
- Choice-Setup speichert Anzahl, Scriptbank und Tabellenpointer; die Auswahlroutine navigiert über den Choice-Index und berechnet aus dem Pointer die gewählte Zielposition. Der Textbericht zeichnet dadurch eine belegte Auswahl-Kontrollflusskomponente auf; ohne konkrete Daten sind weder sichtbare Antworttexte noch deren konkrete Zielskripte bestimmt.
- Im Scriptcommand-Modul behandelt ein Befehl Typing-Sound/zeitgesteuerte Pause, ein anderer wiederholt Scriptbytes, ein anderer initialisiert Choice-Tabelle, und `$80:A041` verarbeitet einen Variablenvergleich mit Branchziel. Dies zeigt, dass Textskripte neben Glyphen auch Zustand, Zeit und Verzweigungen enthalten.

### Evidenzgrenzen dieses Zusatzes

Bestätigt sind hier nur im gepinnten Quellcode sichtbare Schwellen, Pointer-/Bank- und Dispatchabläufe, benannte Zustandsfelder und Render-Takt. Nicht geprüft wurden die Originalbytes bei `$80:CA14`/`$8E:EA00`, die reale Liste aller Textopcodes, konkrete Text-/Choice-Daten, NPC→Event→Scene→Text-Ziele oder sichtbare Laufzeitreihenfolge. Keine ROM, kein Emulator und kein Build/Test wurden in dieser Arbeitseinheit verwendet.


## Mapabhängige Scene-Record-Basis und Event-Control-Join

Die Feldinitialisierung wählt eine separate Scene-Record-Basis pro Map. `Lufia2FieldSelectSceneRecordBase` berechnet `mapID * 8`, liest das Offsetwort ab `$87:8010 + mapID*8`, addiert `$8000` und setzt `WRAM_SCENE_RECORD_BASE`; das Bankbyte liegt bei `$87:8012 + mapID*8`, wird um `$87` rebased und in `WRAM_SCENE_RECORD_BANK` gespeichert. Das ist eine eigene Szene-Record-Tabelle und nicht die Map-Event-Skriptblock-Tabelle ab `$8F:8000`.

Der Quelljoin für eine Event-Control-Anforderung ist:

1. Das Event-Opcode `EVENT_OP_BEGIN_SCENE_CONTROL` liest ein Byte aus dem Feld-Eventscript.
2. Es ruft `Lufia2FieldBeginEventControl` in Bank `$83` auf; die Routine speichert das Requestbyte bei `$7E:120A` und ruft `Lufia2SceneScriptFindRecord` auf.
3. Der Caller setzt `X=4`. `FindRecord` verwendet den request key aus A und den mapabhängigen `SCENE_RECORD_BASE/BANK`-Zustand. Es liest Wortwerte über den Scene-Operandreader und sucht einen Bytekey; `$FF` liefert den no-match-Pfad (`Y=$FFFF`).
4. Beim Treffer liest der Pfad einen Wortoffset, addiert die Scene-Basis, setzt die passende Scriptbank und sucht die Zielposition auf. `FieldBeginEventControl` schreibt das resultierende Y in `TEXT_SCRIPT_POINTER`; danach wird Text-Control-Zustand vorbereitet und der Textengine-Step aufgerufen.

Der Reader behandelt relative Scene-Werte bankübergreifend: Werte mit gesetztem Vorzeichenbit werden als Ziel-Y verwendet; nichtnegative relative Werte werden um `$8000` rebased und erhöhen die Scenebank. Diese Pointerbehandlung ist im Source abgebildet; konkrete Offsetwerte und die komplette genaue Unterrecordstruktur sind nicht durch extrahierte ROMbytes bestätigt.

Damit ist der Kontrollpfad **Map-ID → Scene-Basis/Bank → Event-Request-Key → Scene-Record-Suche → Textpointer** auf Source-Ebene geschlossen. Er belegt weder, welcher NPC einen konkreten Key liefert, noch den Dialogtext oder die Auswahl des passenden Map-Records im Original-ROM. Diese Datenjoins bleiben offen.


## Scene text reference codec

Inspected `text/scene_text_resources.c` and added `tools/text_scene_dictionary_expand_test.c`. `Lufia2TextExpandSceneString` scans source bytes at `$87:8000 + X` until NUL and writes to destination Y in WRAM bank `$7E`, then stores a NUL at the expanded end. A literal byte is copied directly. On byte `$0A`, the routine reads two bytes as a 16-bit dictionary offset masked with `$0FFF`, then reads the high nibble of the next byte and adds 2 for a copy length of 2–17. **Cursor detail:** after the copy helper, X is restored to the position of that third metadata byte, rather than advanced past it. The outer loop reads that same byte again; zero terminates, while a nonzero byte is processed as another source byte. Three strict-warning source-execution cases verify literal copy, 2-byte and 17-byte dictionary copies, 12-bit offset masking, this overlapping cursor behavior, output NUL and CPU/stack restoration. These cases prove the checked C routine's behavior only. The USA listing available here omits the body at `$80:C9C0`, and no exact ROM dump or dictionary payload is mounted, so the overlap and format are not confirmed against original bytes. Actual dictionary values and decoded strings remain unknown.

## Scene-Record-Sucher und direkte Call-Sites

Der gemeinsame `Lufia2SceneScriptFindRecord`-Helper erhält nicht nur einen Request-Key; seine Caller wählen auch unterschiedliche Recordgruppen über X:

- `Lufia2FieldBeginEventControl` wird nach `EVENT_OP_BEGIN_SCENE_CONTROL` aufgerufen. `field_event_control_script.c` setzt `X=4`, und `field_event_control.c` speichert den Event-Request-Key bei `$7E:120A`, sucht den Record und schreibt den resultierenden Y-Pointer als `TEXT_SCRIPT_POINTER`.
- `Lufia2SceneScriptSelectRecord` setzt `X=6`, ruft denselben Finder mit dem Schlüssel in A auf und schreibt Y nach `$7E:09B7`. Eine workspaceweite Quelltextsuche findet drei direkte Aufrufstellen:
  - `Lufia2FieldTryActorInteraction` kopiert die ausgewählte Actor-ID in das Requestregister, ruft die Suche auf und lehnt die Interaktion bei `$FFFF` ab. Bei Treffer folgen weitere Actor-State-Prüfungen und Facing-/Interaction-Schritte. Dieser Pfad allein zeigt noch keinen Textengine-Aufruf.
  - `Lufia2FieldActorContact` probt überlappende Actors. Nur wenn Map-Flagbit 0 clear ist, wird dieselbe Actor-ID als Schlüssel übergeben; ein gefundener Pointer setzt Carry und kehrt zurück, während No-Match in die Actor-Contact-Veröffentlichung weiterläuft.
  - `ObjectReactToProbedActor` übergibt die gefundene Actor-ID nach Kollisions-/Höhenchecks. Bei `$FFFF` setzt der Caller Actor-Flagbit `$04` und Primärtimer `$09`, dann springt die Object-VM weiter. Die sichtbare Wirkung dieser Felder bleibt unbenannt.

`PlayerNativeService` enthält einen Dispatcher-Eintrag für `$80:BFE7`, der einen bereits angeforderten Child-Call auf die Auswahlroutine weiterleitet; er ist kein vierter Gameplay-Caller. Die drei direkten Caller sind getrennte Kontexte und teilen den Finder, den X-Gruppenoffset 6 und den Ergebnis-Pointer. Es ist nicht belegt, dass jeder Treffer einen Dialog startet.

Die Konstanten X=`4` und X=`6` sind hier beobachtete Finder-Eingänge; ihre exakten Feldnamen/Recordgruppen sind nicht aus den vorhandenen Quellkommentaren bestätigt. Ein plausibler Datenaufbau mit getrennten Schlüsselgruppen ist eine **Hypothese**, bis die tatsächlichen Scene-Bytes untersucht sind. Die Map-ID-abhängige Scene-Basis/Bank bleibt der gemeinsame äußere Rahmen.


## Scene-Record-Suchrecord und Bankgrenze

Die Quellroutine `Lufia2SceneScriptFindRecord` liefert noch genauere Suchregeln:

- Der Caller übergibt einen Schlüsselbyte in A und einen Gruppenoffset in X. Die Routine beginnt bei `SCENE_RECORD_BASE + X`, liest dort ein Wort, addiert die Basis und springt zu der daraus berechneten Suchposition.
- Danach liest der Suchloop je einen Byte-Schlüssel. `$FF` ist der Terminator und liefert `Y=$FFFF` als No-Match-Ergebnis. Bei Gleichheit liest `SceneRecordReadOffset` das folgende Wort als Zieloffset; bei Ungleichheit konsumiert `ReadWord` ebenfalls genau dieses 16-Bit-Feld und fährt mit dem nächsten Eintrag fort. Das belegt im Suchbereich Records aus Byte-Key plus Wortoffset, mit einzelnem `$FF`-Endbyte.
- `Lufia2SceneScriptReadWord` ruft den Operand-Byte-Reader zweimal auf und fügt die Bytes little-endian zusammen. `Lufia2SceneScriptReadOperand` inkrementiert Y; wenn der Inkrement von `$FFFF` nach `$0000` das High-Bit löscht, inkrementiert er die Scenebank und setzt Y auf `$8000`. Der Scene-Reader modelliert damit die LoROM-Scriptfenstergrenze explizit.
- Im `FindRecord`-Suchloop steht kein eigener Zähler-/Budgetabbruch; der gezeigte Pfad endet am `$FF`-Sentinel oder bei einem Handler-Handoff/unerwarteten CPU-Kontext. Daraus folgt keine Aussage über reale ROM-Datenintegrität oder das Verhalten außerhalb der modellierten Funktionsgrenzen.

Die Recordform und das Ende sind Quellcodefakten. Die Datenbytes an den mapabhängigen Scene-Basen, die konkrete Anzahl an Schlüsseln, alle existierenden Keys und der genaue inhaltliche Sinn von Gruppenoffsets `X=4`/`X=6` bleiben offen.


## Scene-Bootstrap: Start-, Transition-, Resume- und Map-Text

`scene_bootstrap.c` ergänzt den Event-Control-Pfad um eigene Szenenstart-Routen:

- `Lufia2SceneRunInitialRecord`, `Lufia2SceneRunTransitionRecord` und `Lufia2SceneRunResumeRecord` rufen denselben Saved-Record-Pfad mit A=`0`, `1` bzw. `2` auf. Dieser Pfad setzt X=`2`, sucht über `Lufia2SceneScriptFindRecord`, schreibt einen Trefferpointer nach `$7E:09B7`, setzt den Textzustand zurück, führt die Textengine aus und räumt danach Textzustand/-control auf.
- `Lufia2SceneRunStartRecord` nutzt ebenfalls den Record-Finder; bei Nicht-Fund (`Y=$FFFF`) wird der Textstart übersprungen. Der genaue inhaltliche Sinn der Recordcodes 0/1/2 ist nur als Funktions-/Callerbezeichnung sichtbar, nicht aus ROM-Daten verifiziert.
- `Lufia2SceneRunMapText` berechnet `mapID*8` in derselben `$87:8010`-Tabelle, liest jedoch einen zweiten Pointer-/Bank-Paarbereich bei Tabellenoffset `+3/+5` statt dem Scene-Record-Basis-Paar `+0/+2`. Der Zielpointer wird banknormalisiert und als `$7E:09B7` gespeichert; danach setzt die Funktion `WRAM_SCENE_RECORD_BASE` temporär auf `$8000` und stellt den vorigen Wert nach dem Textengine-Aufruf wieder her.
- `Lufia2SceneResetTextState` löscht nur Battle-Display-Mode, Scene-Text-Auxiliary und `TEXT_STATE`. `SceneBootstrapClearText` löscht `TEXT_STATE` und `SCENE_TEXT_CONTROL`. Dies sind konkrete begrenzte Text-Resetmengen, kein pauschales Löschen aller Scene-/Dialog-WRAM-Felder.

Der Quellcode zeigt damit getrennte Einstiegspfade für saved scene records und map text sowie ein temporäres Basis-Override. Die exakten Tabellenbytes, Recordinhalte, Texte, Aufrufhäufigkeiten und Original-Runtime-Reichweite sind offen.


### Synthetic scene-record lookup test

`tools/scene_record_find_test.c` executes the actual `Lufia2SceneScriptFindRecord` routine against controlled scene-bank images. Four cases resolve the first key, skip a nonmatching key and resolve the second, stop at `$FF` with Y=`$FFFF`/carry set, and read a matching record whose key is at `$87:FFFF` and whose two-byte offset is at `$88:8000`. The boundary case returns target Y=`$8040` with caller state restored, proving this source model advances the operand bank on the key-byte wrap and reads the following word from the next scene bank. Matched cases verify the target pointer formed by adding the scene base to the selected 16-bit offset; all cases verify stack, PB/DB, width and cursor state. These controlled bytes do not establish that any authored scene record crosses this boundary.

The table is synthetic and uses group offset X=`4`, matching the event-control caller. It confirms the source lookup contract only; real per-map scene records, keys, dialogue targets, and runtime reachability remain unknown.


### Event-control installation integration test

`tools/scene_event_control_integration_test.c` composes the actual `Lufia2FieldBeginEventControl` caller with the actual scene-record finder, event-control preparation, and object-slot marker. A synthetic keyed record installs text pointer `$8060` in bank `$87`; a no-match `$FF` sentinel leaves the pointer at `$FFFF`, and the caller still runs its preparation path. Both cases check request-key storage, text-state `$80`, caller/return-bank clears, window-tile-base clear, speaker/request `$FF`, control-change byte `$FF`, print countdown zero, CPU return state, actor-state bit 0, and slot flags 5–39.

This confirms the caller composition and that this C source does not gate setup on the finder's carry result. It does not show that an authored scene request can miss, nor establish retail bytes or visible dialogue.
# Speaker selection in the narrative text VM

This is a source-level handler contract, not a decoded dialogue sequence. The text interpreter reads a byte and resolves a 16-bit handler word from `$80:CA14 + 2*opcode`. The available USA listing shows the indirect jump but not these table words, so native handler addresses below cannot be called script opcode IDs.

`TextOpSetSpeaker` handles nine enum targets that have no inline byte-ID comments:

| Native handler | Source behavior |
| --- | --- |
| `$80:A06E` (`TEXT_OP_SET_SPEAKER`) | Reads one script byte, stores it to speaker actor `$7E:09AB`, updates speaker/typing-sound state, then enters the common window-open path. |
| `$80:B8F9` (`TEXT_OP_REFRESH_SPEAKER`) | Refreshes speaker-derived typing-sound state and continues without reading an operand or opening a new window. |
| `$80:BC19`, `$80:BC1D`, `$80:BC21`, `$80:BC25`, `$80:BC29`, `$80:BC2D`, `$80:BC31` | Select fixed actor slots `0, 1, 2, 3, 5, 4, 6`, respectively; then update speaker state and enter the common window-open path. |

`TextUpdateSpeaker` looks up the chosen actor via `Lufia2EventFindActorId`. On a found actor it reads `$7E:1291` for the actor slot, shifts the byte right five places, adds `$45`, and writes the result to the typing-sound field. No semantic label for `$1291` or authored speaker/actor values is inferred here. The exact text bytes selecting these handlers, their script frequency, and their connection to specific NPC conversations remain unknown without the original `$CA14` table and scene text data.

Evidence: `src/text/text_engine.c` enum and `TextOpSetSpeaker` / `TextUpdateSpeaker`; direct table lookup in `TextEngineRun`. No ROM table was read and no live dialogue was executed.
