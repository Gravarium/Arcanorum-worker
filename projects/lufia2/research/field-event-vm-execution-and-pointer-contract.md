# Feld-Map-Logic-VM: Ausführung, Pointer und Timer

**Arbeitsstand:** statische Quellcodeanalyse  
**Belegstufe:** Implementierungsdetails im lokalen decomp-Projekt nachvollziehbar; vollständige Übereinstimmung mit US-ROM und alle ROM-Datenwerte hier nicht neu verifiziert. Kein Emulator- oder Spieltest in dieser Arbeitseinheit.

## Kernergebnis

Der hier untersuchte Interpreter bedient die Feld-Map-Logic in Bank $80. Der externe Disassembly ordnet `$80:E5A4` und den Loop ab `$80:CBAE` der **Map-Logic-VM** zu; die narrative Text-/Dialog-VM ist ein separater Pfad (`$80:9C72–$80:CBAE`). Die lokalen Funktionsnamen `EventRunScript` und `EventScriptOpcode` sind Implementierungsnamen und belegen für sich keine narrative Bedeutung. Der Map-Logic-Interpreter liest ein Opcode-Byte an der aktuellen Skriptposition, multipliziert es mit zwei und lädt den Handler-Zieloffset aus der Tabelle bei `$80:E5A4`. Danach führen spezialisierte Handler Parameterlesen, Zustandsänderungen, Sprünge, Warte-/Yield-Verhalten oder einen Handoff an nicht abgedeckte native Routinen aus.

Die Map-Logic-VM ist kein Dialoginterpreter: Ihre Handler delegieren in Objekt-, Actor-, Party-, Szenensteuerungs- und Kartenlogik. Ihre Slots, Timer und Flags beschreiben diesen Map-Logic-Pfad. Dialog-/Textabläufe sind separat im Text-VM-Bericht zu untersuchen; die Battle-VM hat ebenfalls einen eigenen Dispatchpfad.

## Belegte Ausführungsstruktur

| Teil | Beobachtung aus Source |
|---|---|
| Dispatch | `Lufia2FieldDispatchEventOpcode` erwartet CPU-Kontext in Bank $80, A8, X16, Dezimalmodus aus, DP=0 und zulässigem Stackbereich. Es ruft den Byte-Reader als Child auf und liefert anschließend den indirekten Zieloffset aus der Tabelle bei $80:E5A4 zurück. |
| Opcode-Index | Der Opcode wird als 8-bit Wert behandelt; `PrepareEventOpcode` berechnet den Tabellenoffset `opcode * 2`. |
| Run loop | `EventRunScript` liest den nächsten Byte, wählt den Handler und interpretiert die Handler-Rückgabe: NEXT setzt fort, END und YIELD beenden den aktuellen Durchlauf, alle übrigen Flows geben einen Handoff-PC zurück. |
| Arbeitsbudget | `EVENT_OPCODE_LIMIT` ist 4096. Handler mit großen Nebenwirkungen addieren zusätzlich 63 oder 255 Einheiten zu `run.total`; beim Erreichen des Limits wird an die Originalroutine bei $80:CC3F übergeben. Das ist ein Schutz-/Ausführungsbudget im Port, kein nachgewiesenes Spiel-Limit pro Skript. |
| Eventslots | `EVENT_SLOT_COUNT` ist 8. Timerwerte und Pointer liegen laut internen Konstanten bei $7F:D18C und $7F:D134. Timer werden in `RunEventTimerBody` pro Slot geprüft; fällige Scripts werden fortgesetzt. |
| WAIT | Opcode $11 liest einen Byte-Wert, markiert den Slot-Timer mit Bit 7 und speichert die Fortsetzungsadresse (Y und DB) im Slotpointer. Liefert YIELD, damit der Scriptlauf für diesen Tick endet. |
| END | Der END-Handler disarmt den aktuellen Slot, indem er das Timerbyte aus dem Direct-Page-Slotindex speichert, und liefert END. Mehrere Opcode-IDs teilen sich laut Enum diesen Handler. |
| Script-Pointer | Byte-Lesen inkrementiert Y; beim Überlauf in den Bereich außerhalb des Bankfensters wird die Eventbank erhöht und Y auf $8000 gesetzt. Rückwärtslesen vermindert analog die Bank, wenn Y unter $8000 fällt. |
| Word-Operanden | Zwei Bytes werden low byte first gelesen; danach wird M auf 16-bit gesetzt. |
| Relative GOTO | `Lufia2EventGoto` liest ein Wort, addiert es zur Event-Skriptbasis und setzt die Eventposition. Ein nicht genommenes GOTO-Ziel wird mit zwei Byte-Leseoperationen übersprungen. |
| Variablen | Variablenoperanden `$FB-$FF` dereferenzieren slotrelative Bytes; ein gelesener Wert `$C0-$DF` wird in den Variablenoperanden-Callers auf Index `$00-$1F` reduziert. Das ist keine direkte `$C0-$DF`-Slotreferenz. Value-Operanden `$A0-$BF` verwenden eine separate WRAM-Tabelle; `$FB` bleibt dort ein Literal. Adressformel und Call-Frames stehen im Folgeabschnitt. |


The 4096 budget's shared lifetime, charge sites and exact handler-boundary handoff are detailed in [the event VM budget report](field-event-vm-shared-budget-and-handoff.md).

## Opcode- und Handlerumfang

Die Quelle routet 162 verschiedene `EVENT_OP_*`-Zielkonstanten vollständig über den primären Map-Logic-Dispatcher, Actor-/Object-Dispatcher, Condition-Dispatcher und zwei Tabellen: 57, 71, 17, 12 und 9 Einträge pro jeweiliger Route; vier Handler kommen in zwei Routen vor. Eine separate Kommentar-Inventur benennt 174 unterschiedliche Byte-IDs. Ein externer Disassembly ergänzt 17 noch unkommentierte IDs im `$00..$BE`-Bereich, sodass der öffentliche Katalog 191 Map-Logic-Kommandos umfasst. **Das beweist weder die 191 Original-Pointerwerte noch eine 1:1-Zuordnung der lokalen 17 unannotierten Handlerziele zu den 17 extern benannten IDs.** Dafür fehlen in diesem Workspace die Tabellenbytes der exakten ROM. Details: [Handlerfamilien](event-opcode-handler-family-routing.md), [unannotierte Ziele](event-opcode-unannotated-handler-routing.md) und [Tabellen-/Dispatchpfad](field-event-opcode-table-and-dispatch.md).

Die Enum-Tabelle in `field/event_script_internal.h` führt Handlerziele mit Opcode-Kommentaren. Der Dispatch in `field_event_script.c` routet zusätzlich Gruppen an spezialisierte Module:

- Kartenobjektregionen und Objektflächen: `field_event_object_region.c` / `field_event_object_area.c`
- Parteiaktualisierung und Ebenenzentrierung: `field_event_actor_refresh.c`
- Szenensteuerung: `field_event_control_script.c`
- Fork/Fork-if und Scriptfluss
- Actor-, Objekt-, Positions- und Bewegungsoperationen: `field_event_actors.c`
- Zell-, Flag-, Objekt- und Kartenbedingungen: `field_event_conditions.c`
- Punkt-/Koordinaten- und Feldoperationen in weiteren `field_event_*.c)-Modulen

Die Enum hat viele symbolisch benannte Einträge, aber einige Handler heißen absichtlich nur `EVENT_OP_XX`. Das ist ein Zeichen für noch ungeklärte Bedeutung, nicht für fehlende Dispatchmechanik. Handlernamen sind interne Arbeitsbezeichnungen und nicht automatisch Spielbegriffe.

## Wichtige Zustands- und Bitbreitenregeln

- Der Interpreter modelliert CPU-Bitbreiten und Statusflags über `Lufia2CpuState`; seine Guards geben an nicht unterstützten CPU-Kontexten an die originale Laufzeitadresse ab.
- Die Eventposition besteht praktisch aus Y plus Eventbank/DB-Zustand; Fortsetzung und Wait speichern beide Teile.
- Opcode- und Operandbytes werden 8-bit gelesen. Wortoperanden sind 16-bit little-endian.
- Das Skriptfenster ist $8000-$FFFF; Bankwechsel werden im Reader explizit nachgebildet. Der Handler- und Operandpfad muss daher mit Cross-bank-Skripten rechnen.
- Ein Handoff bedeutet: Der untersuchte native Pfad übernimmt an der angegebenen Adresse. Es bedeutet nicht automatisch, dass der Opcode im Original unbekannt oder unsupported ist.

## Quellen

- `lib/lufia2-decomp/src/field/field_event_script.c`: opcode-handler dispatch, loop, Wait/End, GOTO und Timerlauf
- `lib/lufia2-decomp/src/field/field_event_reader.c`: Byte-/Wortleser, Bankwechsel und Pointersetzung
- `lib/lufia2-decomp/src/field/field_event_pointer.c`: Veröffentlichung der laufenden Eventposition
- `lib/lufia2-decomp/src/field/event_script_internal.h`: Tabellen-Handlerzuordnung, Slot- und Budgetkonstanten
- `lib/lufia2-decomp/docs/DECOMP_STATUS.md`, Abschnitt „Literal VM opcode dispatch prefixes“: dokumentierter Präfixvertrag $80:CC35 bis Dispatch bei CC3F. Der dort beschriebene Differentialcheckpoint belegt den geprüften Präfix, nicht die Vollständigkeit aller Eventskripte.

## Offene Punkte

1. Original-ROM-Tabellenbytes und alle Handlerziele erneut gegen die exakte US-ROM-Prüfsumme verifizieren; sie waren in dieser Arbeitseinheit nicht lokal verfügbar.
2. Jedes Opcode-Byte mit Operandlayout und Zustandswirkung in ein vollständiges Ledger überführen; unbekannte Handlerbezeichnungen beibehalten, bis Code-/Datenbelege reichen.
3. Eventscript-Datenquellen und Pointerketten mit Map-/Objekttriggern verknüpfen, damit die statische VM-Abdeckung zu konkreten Spielereignissen wird.
4. Save-/Persistenzpfade der Eventflags und Slotzustände separat prüfen; ein Feld in WRAM ist nicht automatisch dauerhaft gespeichert.
5. Zusammenhängende Tests/Builds nach einer konkreten semantischen Änderung ausführen; dieser Bericht dokumentiert eine lesende Analyse und beansprucht keinen neuen Build.

## Fazit

Die vorhandene Implementierung modelliert bereits zentrale Mechanik einer mehrslotigen Feld-Event-VM: bankübergreifendes Lesen, Dispatch, relative Kontrollflüsse, Slotvariablen, Timer und Yield/End. Die offene Arbeit liegt vor allem darin, alle Opcode-/Operandverträge und Datenquellen systematisch zu verknüpfen und bestätigte Original-ROM-/Laufzeitpfade klar von reiner Sourceabdeckung zu unterscheiden.


## Dispatcher-/Budgetaudit der Event-VM

Zusätzliche Quellcodeprüfung der Opcode-Dispatchgrenze (pinned local source, read-only): `event_script_internal.h` enthält 174 eindeutige Opcode-Byte-IDs in Handlerkommentaren, im Bereich `$00..$BD`; die extrahierte Menge hat keine doppelten IDs. Die ältere Zählung von 155 hatte die ID-Bereiche der END- und Punktarithmetik-Handler nicht expandiert. Das ist eine Zählung kommentierter Enum-Zuordnungen, keine ROM-Tabelle und kein Beleg, dass die übrigen Tabellenindizes unbenutzt sind. Die eigentliche ROM-Dispatchstruktur liest weiter aus `$80:E5A4` mit `opcode * 2` als Offset; deren 256 Tabellenwörter wurden in dieser Arbeitseinheit nicht aus ROM ausgelesen.

`EventRunScript` erhöht zuerst den Dispatchzähler und liest das Opcodebyte, prüft danach `run->total >= 4096` und gibt beim Erreichen an `$80:CC3F` ab. Reguläre NEXT/END/YIELD-Pfade erhöhen `total` danach um eins. Einige kostspielige Handler werden zusätzlich gewichtet: Layer-Redraw und Objektregion/-flächen sowie Party-/Scene-Operationen addieren 255, Scroll und Spawn-in-Area addieren 63; damit ist die 4096-Grenze ein gewichtetes Arbeitsbudget und keine garantierte Obergrenze von 4096 tatsächlich ausgeführten Handlern. Der genaue Effekt hängt davon ab, welcher Handlerpfad erreicht wird.

Der Quell-Dispatch teilt die Arbeit in erkennbare Familien: Objektregion/-fläche und Record-Kopien; Partyrefresh/Ebenenzentrierung; Scene-Control; Fork/Fork-if; Redraw/Scroll/Spawn; Kamera-/PPU-/Shake-Steuerung; Variablenvergleiche und -änderungen; sowie den Actor-Opcode-Fallback. `EVENT_OP_19`, `$1E`, `$2B`, `$85`, `$86`, `$A2`, `$B6`, `$B7` und `$B8` bleiben numerische Symbolnamen. Ihre direkten Quellverträge sind für diese neun IDs dokumentiert; menschenlesbare Spielbegriffe, konkrete ROM-Tabellenwerte und Einsätze in Skriptdaten bleiben unbestätigt. `$14` wird separat im Bericht zu den Feldbedingungen behandelt. Bedeutungsvolle interne Symbolnamen sind ebenfalls keine Bestätigung der Original-Opcode-Dokumentation.

### Belegstatus

- **Bestätigt aus Quellcode:** 174 verschiedene IDs sind in Enum-Kommentaren explizit genannt oder durch Bereiche festgelegt; Tabellenadressierung `$80:E5A4 + opcode*2`; das 4096-Gewichtslimit und der Handoff bei `$80:CC3F`; die genannten gewichteten Handlergruppen und Dispatchfamilien.
- **Nicht bestätigt:** Inhalt aller 256 Original-Tabellenwörter, Operandenlängen/-formate für jede ID, ROM-gebundene Häufigkeit/Erreichbarkeit und ob nicht kommentierte Indizes genutzt werden.
- **Nicht ausgeführt:** kein Build, Test, Emulatorlauf oder ROM-Bytevergleich in dieser Arbeitseinheit; ausschließlich statische Quellcodeprüfung.


## Fixed event-start selectors by caller

`$80:E722` receives a list-table offset in X and a list key encoded as `Y/2`. The audited fixed-X callsites show these selectors (hex Y → decoded key):

- `$83:B663` map-header setup: `X=0`, `Y=$1E` → key `$0F` (15).
- `$80:EADC` pending-object initialization: `X=0`, `Y=$04` → key 2.
- `$83:BE21` probe dispatcher: `X=0`, `Y=$02` → key 1.
- `$80:E7E9` position-event starter: `X=0`, `Y=$06` → key 3.
- `$83:B4F2` session transition: `X=0`, `Y=$00` → key 0.
- `$83:852C` session transition: `X=0`, `Y=$20` → key `$10` (16).
- `$83:85A5` session transition: `X=0`, `Y=$00` → key 0.
- `$8E:B2A7` menu reload: `X=0`, `Y=$14` → key `$0A` (10).
- `$8E:B026` field-menu reload: `X=0`, `Y=$22` → key `$11` (17).
- `$83:8456` post-battle return: `X=0`, `Y=$0C` → key 6.

These are callsite selectors only. X participates in choosing the event-list table relative to the map event base; other callers derive X/Y dynamically from object/event records. The selector numbers do not establish player-facing event names or identical script contents across maps. Source paths are `field_map_load.c`, `field_pending_initialization.c`, `field_probe_dispatchers.c`, `field_event_triggers.c`, `field_session_setup.c`, `field_menu.c`, and `field_battle_transition.c`.

`tools/field_event_start_list_test.c` exercises the actual `$80:E722` entry with synthetic bytes. For X=0/Y=`$0C`, the fixture follows the event-base word to a key list, finds key 6, adds its relative script offset, and verifies the resulting `$90:$9200` script pointer/bank and slot initialization. A missing key followed by `$FF` allocates no slot. A boundary case uses base `$F000` plus relative offset `$2000`; the actual 16-bit pointer helper crosses into the next bank and starts a slot at `$91:$9000`. The finder clears carry after the matching target is set, so this arithmetic overflow does not look like the missing-key sentinel result. The harness checks the event key copied into slot variables, probe X/Y context, and stack/bank restoration. Its baseline checks include one first-free case for each of the eight slot positions: every earlier timer is armed (`$81`), the selected timer is nonzero with bit 7 clear (`$7F`), and the list script and context are published at that slot. It also checks the all-eight-armed path: after scanning slots 0–7, the source resets X to 0 and still allocates there. The code has no explicit full-slot rejection at this point. Whether normal play can reach that all-armed state and the effect of replacing slot 0 remain open. The same harness exhausts all 256 Y lowbytes with three representative highbytes (`$00/$01/$FF`): 768 runs confirm the key is `(uint8_t)Y >> 1`, including identical lookup for odd/even inputs. Three additional X-selected routes (`$0000`, `$000A`, `$8000`) use distinct pointer entries; `$8000` also crosses the base-pointer boundary into the next bank before resolving the list. Fixture offsets and script bytes describe the parser path only, not any authored map event block.

Opcode `$63` (`EventOpStartEventAndEnd`) calls that same allocator before ending its current event. The current slot is therefore still marked armed during allocation. `tools/event_active_slot_start_end_test.c` runs the real script dispatcher with eight synthetic armed timers and opcode `$63` for all eight possible current-slot indexes. In every case the allocator wraps to slot 0 and stages the new script there; `EventOpEnd` then disarms the original current slot. When current slot is 0, the new slot-0 pointer remains but its timer is cleared; when current slot is 1–7, slot 0 stays armed at `$81` and the selected current timer is cleared while all others remain `$80`. The harness passes 32 grouped assertions, checking the return boundary, pointer table, full timer array and restored CPU state for each position. This demonstrates source ordering under synthetic full occupancy, not that any authored script or ordinary game path reaches it.


## Byte-level behavior for numeric opcode labels

The named handler implementations allow a bounded source contract without assigning player-facing names:

| Opcode | Confirmed source effect | Remaining uncertainty |
| --- | --- | --- |
| `$19` | Reads the current slot byte at `$7F:D14C + DP[$A7]`; if bit 7 is set it skips the next two-byte word, otherwise it takes the word through `Lufia2EventGoto`. | Concrete script operands and player-facing purpose. |
| `$1E` | Tests bit 0 of that same slot byte. Clear takes the next word as a goto target; set advances over two bytes and then applies the `$19` bit-7 branch. | Meaning of the two target alternatives in actual script data. |
| `$2B` | Tests bits 0 and 7: it skips the next word only when bit 0 is set and bit 7 is clear; otherwise it takes the goto. | Script-data use and named semantic role. |
| `$79` | Reads one following byte and writes it to `WRAM_UNK_7FE316`. | Purpose and lifetime of the byte. |
| `$14` | Sets the cell mask to `$09`, reads/resolves one value operand, and tests the corresponding script-flag bit. If set, it consumes a relative target word and jumps. If clear, the resolved value selects cell-at (`<$60`), cell-box (`$60..$7F`), or cell-list (`≥$80`) evaluation, then uses the condition-false goto tail. | The operand's authored values, map-cell semantics, and concrete script use. |
| `$86` | Sets bit 7 in `WRAM_FIELD_FLAGS`, then sets bit 3 in `WRAM_FIELD_RELOAD_FLAGS`. | Why these two bits are paired and which event data invokes it. |
| `$A2` | Sets bit 5 in `WRAM_FIELD_FLAGS`. | Gameplay meaning and event-data reachability. |
| `$AB` | Writes `$FF` to `$7F:D0BF`, resetting the stair/slope rectangle state latch used by `$83:B66E`. | Which authored scripts call this reset and at what point in each transition. |
| `$B5` | Clears bit 3 in `WRAM_SCREEN_EFFECTS`, preserving the other seven bits. | Camera/control meaning and callsite context. |
| `$B8` | Sets bit 0 at direct-page offset `$72`. | Meaning and lifetime of that direct-page field in this handler context. |

These are source effects from `field_event_script.c`, `event_script_internal.h`, `system/wram.h`, and the TSB helper in `core/cpu_internal.h`. They do not prove the IDs' original-ROM table entries or that any particular campaign script reaches them. No ROM or runtime data was used.

`tools/event_flag_or_cell_goto_test.c` runs actual opcode `$14` through `Lufia2FieldRunEventScript` with synthetic flag `$00` set. Three checks establish that the set flag takes the relative goto and executes END at the target without running the fallback cell evaluator. This validates only the set-flag branch; the cell-at/box/list branches, authored operands, and ROM dispatch row remain data/runtime-unverified.

The plain flag branches `$01` and `$0C` share the `$80:D2A2` relative-goto tail. `$01` takes the goto when the selected bit is set; `$0C` takes it when the bit is clear. The operand is passed through the event-variable resolver, then `$80:E898` maps an 8-bit index `n` to `X = n >> 3` and a mask loaded from `$80:BE45[n & 7]`. The handler ANDs that mask with `$7F:D100,X`; an untaken branch consumes exactly the two-byte target word, while a taken branch adds that word to the event's 16-bit base pointer and restores the pointer in the base bank. `tools/event_script_flag_goto_test.c` exercises both opcodes for literal indices `$00-$FA` with each corresponding flag state (1,004 cases), then tests every stored byte value for each variable selector `$FB-$FF`, both states, and both opcodes (5,120 cases). The resolver maps stored values `$C0-$DF` to `$00-$1F`; other byte values pass through. Its eight mask bytes are synthetic powers of two: it validates index/byte selection and branch/cursor flow, not the missing retail mask table contents. The separate `event_slot_variable_operand_normalization_test.c` checks seven representative stored values for each selector. Authored script operands, mask-table bytes, map reachability, and runtime parity remain unverified.


`tools/event_slot_bit_branch_test.c` executes `$19`, `$1E`, and `$2B` through the actual VM for all four combinations of slot bits 0 and 7 (12 cases). It checks the selected relative target versus word-skip path, the `$1E` second-target branch, END cursor, dispatch count, slot disarm, and restored stack. These are synthetic branch fixtures; the bit meanings and authored opcode reachability remain unconfirmed.

`tools/event_small_state_opcode_test.c` executes `$79`, `$AB`, `$B5`, and `$B8` for all 256 byte inputs each (1,024 cases). It checks the `$79` write value, `$AB`'s `$FF` store, `$B5` bit-3 clear, `$B8` bit-0 set, unchanged neighboring bytes, and VM cursor/stack return. The fixture models the SNES WRAM mirror for bank-$90 absolute accesses. These are source state-write checks, not evidence of player-facing semantics or authored reachability.

`tools/event_field_flag_set_test.c` executes `$86` and `$A2` across all 256 initial field-flag bytes and four initial reload-flag patterns each (2,048 cases). It checks `$86` ORs `$80` into field flags and `$08` into reload flags, while `$A2` ORs `$20` into field flags and leaves reload flags alone. Neighbor bytes are sentinels. The fixture models SNES WRAM mirrors from banks `$80-$BF` to `$7E:0000-$1FFF`, because these handlers use DBR-relative absolute accesses while the script runs in bank `$90`. This verifies bit preservation and the modeled bus alias for synthetic state; gameplay meaning and authored use remain unknown.

## More byte-level behavior for numeric actor opcodes

| Opcode | Confirmed source effect | Remaining uncertainty |
| --- | --- | --- |
| `$85` | Reads a value operand, resolves a position operand, stores the resulting X/Y bytes to `$7E:05BD/$05BE`, reads one more byte into `$7E:05BF`, then writes `$FF` to `$7F:D0BF` to reset the stair/slope rectangle state latch. | Authored uses and valid facing values remain unknown. `$05BD/$05BE` and `$05BF` have mapped cross-system consumers below. |
| `$B6` | Sets bit 1 in the leader state byte at `$7E:0622`, then clears that actor's map occupancy through `$83:FA12`. | Authored purpose and event-data reachability. |
| `$B7` | Clears bit 1 in `$7E:0622`, then marks that actor's map occupancy through `$83:FA3F`. | Authored purpose and event-data reachability. |

The `$B6/$B7` handlers save the current event slot, temporarily select actor slot zero for actor-record offset resolution, run the map-occupancy operation, and restore the event slot. `$85` writes are confirmed from `field_event_actors.c` and `system/wram.h`; the B6/B7 state and map-record sequence is confirmed in the same source plus actor occupancy helpers. No player-facing alias or concrete event script is inferred.

## `$85` output fields: cross-system data flow

The three bytes at `$7E:05BD..$05BF` are not wholly undocumented scratch. A whole-source search across the decomp C tree finds these roles:

- `$05BD/$05BE` are the active session tile X/Y staging pair. `InstallSessionPosition` in `field_session_setup.c` receives coordinates through three scene-record routes (`$80:C05C`) or copies the field destination pair on another reload-flag route, then copies the result into `$05BD/$05BE` and direct-page `$9F/$A1`. The session transition setup later copies `$05BD/$05BE` to actor tile X/Y for actor slot 0. `field_vehicle_transition.c` also stages probe X/Y there. `system/field_save_state.c` copies both bytes into and out of the saved field-state record.
- `$05BF` is consumed as an actor-facing value by field session transition setup, where it is copied to `WRAM_ACTOR_FACING` and `$7E:066A`. Session start also derives the same pair from the high nibble of `WRAM_FIELD_DESTINATION_PARAMETERS`, and vehicle transition stages `WRAM_ACTOR_FACING` into `$05BF`. `text_scene_commands.c` and `$85` both write a following script operand to `$05BF`; thus a facing/control role is confirmed for mapped consumers, but valid authored byte values and the exact meaning in every `$85` call remain unverified. `$05BF` is saved/restored with the same field-state record.
- `$7F:D0BF` is distinct from `$05BF` and is read by actual C routine `$83:B66E`, `Lufia2FieldStairRects`. It searches the 15-byte stair records first and the 5-byte slope records second. Bits 0–6 are compared with the current rectangle ID; a mismatch resets the byte to `$FF`. The Y-endpoint paths use bit 7 as a phase latch: one endpoint sets it, the other clears it, and each path publishes only on the phase transition. A publish stages target X/Y at `$05BD/$05BE` and actor facing at `$05BF`; the routine then writes the current record ID into bits 0–6 while preserving the phase bit. `$85` and `$AB` write `$FF`, which is therefore a confirmed stair/slope-state reset.

The mapped call context is `Lufia2FieldPrepareRegionProbe` (`$83:823B`) → region-control continuation `$83:8265` → `$83:B66E` → `$83:B747`. The USA listing at `$83:8265` loads leader actor tile X/Y from `$06BA/$06E2` into DP `$8F/$91`, then calls the stair/slope routine before the area-rectangle routine. The C region-control continuation preserves the same B66E-then-B747 order. This confirms that the latch is consumed as part of the mapped field actor/region probe, while not proving the exact post-`$85` frame timing for any authored script.

The normal field-frame order reaches this probe through the tenth/last update service `$83:81C6` → `RunFieldTriggers`. That routine first ticks event timers (`$80:CBAE`), checks contact, and tests the pending-event gates. On an eligible pending event it prepares leader probe coordinates (`$83:C0EF`), starts a script slot (`$80:E722`), then ticks event timers again before calling `ProbeFieldRegions`. `Lufia2FieldStartEvent` initializes a new slot timer to `$81`; `EventTimerSlotDue` decrements it to `$80`, masks with `$7F`, and runs the slot on that same tick. Therefore a newly started script can execute `$85` before `$83:B66E` in the same normal frame if `$85` is reached in the executed script prefix. This is a source-order/VM-timer inference, not proof of any authored script's opcode sequence or exact yield point.

`tools/field_stair_rect_state_test.c` calls actual `$83:B66E` with synthetic record lists in eight cases: first-edge reset, alternating endpoint publication, mismatched-ID reinitialization, interior/nonmatching position, and the distinct stair record gate. It checks the latch, staged destination/facing, `$05B5` bit `$20`, return PC and stack. This confirms the source state machine, not authored record values, scripts that invoke `$85/$AB`, or retail-runtime reachability. The save-state copy confirms this state is persisted, but not which authored encounters use it.

`tools/event_opcode_85_state_write_test.c` executes `$85` through the actual field VM. Its 691 checks sweep all 256 values copied into `$7E:05BF`, 25 current-slot X/Y boundary pairs, every direct point operand `$E0..$FA` and a global-value indirection for each, plus all 192 synthetic actor-list IDs `$00..$BF` reached directly where encoded and indirectly through global values. Direct actor encodings cover `$20..$9F` and `$C0..$DF`; IDs `$80..$9F` require the global-value fixture because `$A0..$BF` script operands are themselves value lookups. Four composed slot-selector cases cover `$FC` local `$E5`→point `$E5`, `$FD` local `$A3`→global `$E5`→point `$E5`, `$FE` local `$BF`→global `$E8` at index `$1F`→point `$E8`, and `$FF` slot-X alias `$E8`→point `$E8`. The fake bus models the SNES `$4202/$4203` multiplier used by slot-variable resolution. Synthetic rows exercise the real list search and coordinate load. Every case checks the stair-reset write and VM return state. The new `tools/event_variable_exhaustive_test.c` independently sweeps the real `$80:E9BC` variable resolver across selectors `$FB..$FF`, all eight event slots, and all 256 loaded bytes (10,240 cases). It confirms the source mapping `$C0..$DF`→`$00..$1F` and preservation of other bytes, including the `$FF` selector's overlap with the slot-X area, while checking return PC, DBR, Y and stack. Thus the resolver's one-byte slot domain is exhaustive in isolation; combined `$85` script paths still have only four composed slot-selector fixtures, and authored scripts remain untested. The mapped uses of `$05BD/$05BE` as session/actor tile coordinates and `$05BF` as a facing/control byte are now documented below; the exact `$85` authored meaning and valid values remain unknown.

The slot-local path has a two-stage source contract. `$85` first passes its operand through `$80:E9ED` (`Lufia2EventValue`): `$FC..$FF` enter `$80:E9BC` (`Lufia2EventVariable`), and a returned `$A0..$BF` value is looked up again at `$7F:D114 + (value-$A0)`; `$BF` reaches `$7F:D133`, one byte past the declared 31-byte span. `$80:EA09` (`Lufia2EventPosition`) saves that first resolved byte, calls `$80:E9BC` again to produce the second selector, then checks the saved byte for the special `$FB` current-slot case. Otherwise, a second result `≥$E0` is converted to a point index by subtracting `$E0`; a result `<$E0` is converted to an actor-list key by subtracting `$20` with 8-bit arithmetic. `$FF`'s first variable resolution reaches the adjacent slot-X array according to the source's `$7FD15C + 8v + slot` address formula. The resolver is exhaustive in isolation across all selector/slot/value bytes; the `$85` harness composes four representative `$FC..$FF` chains, not every possible two-stage combination. Authored operand values remain uncovered.

`tools/event_value_position_slot_chain_test.c` calls the actual value and position resolver entries with synthetic memory and a child callback for `$80:E9BC`. Six checks confirm `$FC` can resolve to point operand `$E5`, `$FD` can resolve local `$A3` through global slot 3 to `$37`, `$FE` can read global index `$1F` at `$7F:D133`, and `$FF` reads the byte aliased to slot X and can resolve point `$E8`. The test separates value resolution and position resolution calls, so it does not prove every combined `$85` event-VM path or authored slot-variable state.


## Event-slot bit-byte writers and readers

A whole-source search for `EVENT_SLOT_BITS` finds three direct writer paths:

1. `$80:E722` allocates a free slot, initializes its timer/call depth/pointer, and writes the low byte of D (`TDC`) into the slot-bit byte. The main script runner's supported entry contract requires D=0, but the start wrapper itself does not independently validate D; keep the initialization expression separate from the caller-dependent value.
2. Event condition keep/branch paths write the full `EVENT_CONDITION` byte to the current slot via `StoreConditionResult`/`EventKeepResult`. This byte is not necessarily a simple 0/1: the source can use `$FF` for true, and flag-comparison keeps bit 7 while putting mismatch in bit 0.
3. `EventArguments`, called by `$A9` (call) and `$26/$27` (fork paths), copies `EVENT_CONDITION` into the selected slot's bit byte while initializing/entering its call or child context.

Readers include `$19/$1E/$2B` (slot-byte bits 7 and 0), `$26/$27` fork decision (bit 0), `$29` store-condition (bit 7), and object-bit-by-result (bit 7). `$00`/END disarms the slot by writing the DP low byte into the timer array; it does not clear the slot-bit byte. A later fresh list-entry allocation rewrites that byte; fork/call context writes it from `EVENT_CONDITION`. This establishes storage and lifecycle edges, not a universal semantic label for either bit. The search covers direct named references in the pinned source; computed or unmodeled indirect accesses remain possible.


## Exact slot-variable operand and call-frame layout

The formula in `Lufia2EventVariableBody` is `WRAM_FIELD_EVENT_SLOT_VARIABLES + 8 * (operand - $FB) + current_slot` for operands `$FB-$FF`, using current slot index from direct page `$A7`. With base `$7F:D15C` and eight slots, `$FB-$FE` address the four local rows at `$7F:D15C..D17B`; `$FF` uses row 4, whose computed base is `$7F:D17C`, the separately declared slot-X array. This is an address alias established by the source formula, not a claim that `$FF` is a normal fifth local variable. After dereference, a byte in `$C0-$DF` is reduced by `$C0`; variable-operation callers use the resulting index to address `EVENT_VARIABLES` at `$7F:D074`.

The Value-operand route is separate: `$A0-$BF` is used as an index into `WRAM_FIELD_EVENT_VALUE_VARIABLES` at `$7F:D114` (the declared count is 31), while `$FB` is deliberately left as the byte `$FB`. Thus the same raw operand byte can have different roles according to whether the caller asks for a variable operand or a value operand.

For `$A9` call, the source increments the slot's call depth, records a tagged frame with both condition bytes, and saves the four current local variables into a 10-byte frame before loading the argument list. `$AA` return finds the matching frame tag, restores both condition bytes and copies the four saved variables back to that slot. `$26/$27` fork paths also use `EventArguments`, which snapshots current locals to `$7F:D19C..D19F` so `$FB-$FE` argument references can read the original values while the destination argument list is applied. These are source-level contracts; map-specific operand values and intended script meaning remain unavailable without ROM data.


## Map-reset lifetime of the variable tables and event slots

The `$A0-$BF` Value-operand formula reaches `$7F:D114-$7F:D133` (32 byte addresses). `WRAM_FIELD_EVENT_VALUE_VARIABLES_COUNT` is declared as `31`, but `$83:B581` sets `X=31` and stores through `base+X` down to `X=0`, so the reset loop covers all 32 bytes, including `$D133`. The broader 48-byte clear `$7F:D104-$7F:D133` also covers this table, and the explicit second 32-byte clear repeats it. This confirms address coverage for the `$BF` lookup; it does not establish a player-facing meaning for every table entry or whether the `_COUNT` macro is an inclusive last index.

The reset's clear range ends at `$D133`, before these adjacent event-slot arrays:

| State | Range | `$83:B581` map reset | Other traced handling |
| --- | --- | --- | --- |
| slot script pointers | `$7F:D134-$D14B` | no direct write | event start/WAIT and resume write individual slot records |
| per-slot bit/result bytes | `$7F:D14C-$D153` | no direct write | condition/start/call paths write per slot |
| four local-variable rows | `$7F:D15C-$D17B` | no direct write | event start, arguments and call-frame paths update them |
| slot timers | `$7F:D18C-$D193` | no direct write | `PrepareMapDisplay` in session setup writes the TDC byte to all eight |

Separately, `$80:E844` clears 32 four-byte event-call records at `$7F:D466-$D4E5`; it does not clear the pointer/bit/local/timer arrays listed above. This state split is why “map event reset” must not be generalized to a full eight-slot reset. The confirmed call order and caller-dependent TDC caveat remain in [the map-reset report](map-change-field-event-reset-scope.md). No ROM or runtime state capture was used.


## Event timer tick order and re-arming behavior

The source-level timer body at `$80:CBAE` scans slot indexes in ascending order, `X=0..7`. For each byte at `$7F:D18C+X`, `EventTimerSlotDue` first tests bit 7. A clear bit leaves the byte untouched. A set bit causes an 8-bit decrement, writes the decremented byte back, masks with `$7F`, and reports due only when those low seven bits are now zero. Consequently, `$81` becomes `$80` and resumes that slot on this tick; `$82` becomes `$81` and waits; `$80` becomes `$7F`, disarms, and does not resume. This is the decrement-before-dispatch rule, not a count-up or a test of the pre-decrement value.

For each due slot, `EventResumeSlot` reloads the stored 24-bit script pointer from that slot's three-byte pointer record and enters the script VM. If it returns normally, the timer loop advances to the next slot and continues in the same tick; one tick can therefore resume multiple slots. The ascending scan also gives a source-order consequence: a script resumed at slot N can affect a not-yet-scanned higher slot in the same pass, while a lower slot already passed is not revisited until a later tick. This is a consequence of the visible loop and shared memory writes; whether authored game data relies on this ordering is not established here.

After slots 0 through 7, a second scan checks from slot 7 down to slot 0 for any timer with bit 7 set. If one exists, it sets/tests the field event armed flag through the flag helper and finishes the timer body. If none exists, the scan's X underflow terminates the search. Thus this final reverse scan is an armed-slot existence check, not another countdown pass.

The extracted body has explicit handoff boundaries: decimal mode at a due timer returns at `$80:CBCC`; a script VM boundary propagates its resume PC; and redraw work can hand off at `$80:CC0E`. These boundaries mean the C wrapper's “returned” path is not by itself evidence that a complete original frame ran. The source also requires the timer preparation to set the redraw byte and inspect the field armed flag before scanning. This report establishes source control flow and byte effects only; it does not establish real-time frame cadence, the authored meaning of timer values, or ROM-specific reachable slot combinations. No commercial ROM or runtime capture was used.

## Reproducible step-check evidence

A synthetic-bus harness exercises the extracted stepping API `Lufia2FieldEventTimerStep`. It now passes 2,060 checks: all 256 initial byte values at each of the eight timer slots, plus the two-slot continuation boundaries and reverse armed-slot scan. Source behavior is exhaustive across the byte/slot domain: a clear bit 7 leaves the byte untouched; a set bit 7 decrements it; only initial `$81` becomes `$80` and reports due; initial `$80` wraps to `$7F` and disarms without reporting due. The harness and reproduction command are in [the archive README](../README.md) and [tools/event_timer_step_test.c](../tools/event_timer_step_test.c). This does not execute a resumed script or establish ROM frame cadence; it verifies the extracted step/control contract on synthetic memory only.

## Full-tick multi-slot dispatch harness

`tools/event_timer_tick_dispatch_test.c` calls `Lufia2FieldEventTimerTick` with all eight synthetic armed slots (`$81`), each pointing to a one-byte `$00` end script in bank `$90`. The opcode table maps `$00` to the source handler `$80:CC42`. A recording memory bus verifies 16 timer writes in ascending slot order: each slot decrements to `$80`, its script runs and clears the timer, then the next slot resumes in that same tick. The timer tick returns at `$80:CC25`, all eight timers are clear, and the emulated stack is restored. Six grouped assertions pass. This demonstrates that all eight due slots can resume in one call through the current source implementation; the scripts and pointers are synthetic and do not establish authored ROM usage or frame cadence.

The same harness now executes opcode `$63` (`$80:DDE3`) inside the full timer tick. Slot 0 starts the synthetic list's script in free slot 1 and then ends; the ascending loop sees slot 1 later in the same pass, runs it, and that script arms already-scanned slot 0 before ending. Six additional grouped assertions verify the exact timer write order, slot-0's remaining `$81`, slot-1's clear timer, its retained script pointer, the normal return PC, and stack restoration. This confirms same-tick higher-slot visibility and next-tick lower-slot visibility for this synthetic path through the checked source; authored reachability and retail timing remain unknown.

A third fixture maps opcode `$11` to `$80:D319` and runs `[WAIT, 2, END]` from slot 0. The first tick consumes the wait byte and saves the cursor at the following `$00`; the timer becomes `$82`. The next tick decrements it to `$81` without resuming. The following tick decrements to `$80`, resumes from the saved 24-bit pointer, and executes END. Six grouped checks cover each timer state, the saved pointer/bank, exact five timer writes, and stack restoration. The 18 assertions across all three full-tick fixtures are synthetic source-path checks, not authored script data or retail cadence.

## Point-offset opcodes `$83/$84`

The shared handler at `$80:DAE5` reads the next script byte as a point selector, computes an 8-bit `selector - $E0` index, then reads the following byte as an offset. Opcode `$83` adds that byte to the X coordinate at `$7F:D1A3 + X` and writes the result at `$7F:D223 + X`; `$84` does the same from the Y array `$7F:D1E3` into `$7F:D263`. The handler explicitly clears carry before the 8-bit `ADC`, so the addition wraps modulo 256 and its result is written to the staging arrays; it does not write back to the source point arrays. No bounds check appears in this handler.

The point arrays are declared with 64 entries, while the contiguous selector range `$E0-$FF` maps to indices `$00-$1F` under the handler's subtraction. The source comments do not establish how or whether this pair addresses the other half of the 64-entry arrays; bytes outside `$E0-$FF` are transformed by 8-bit arithmetic and must not be assigned an authored meaning without event data evidence.

A synthetic script harness exercises both opcodes through the extracted interpreter and verifies two wrapped sums and destination arrays. See [the README instructions](../README.md) and [the harness](../tools/event_point_opcode_test.c). These results validate only the reconstructed path for supplied synthetic bytes, not any ROM-authored script or gameplay use.

## Point-X variable transfer opcodes `$9D/$9E`

The shared operand helper at `$80:CFFC` consumes three bytes after the opcode. Byte 1 is passed through `Lufia2EventVariable` and saved as the variable-table index. The routine's behavior is class-dependent: byte values below `$FB` pass through unchanged; `$FB-$FF` enter the slot-based address calculation using the current actor slot. `$FB-$FE` select the four declared local-variable rows; `$FF` computes the adjacent fifth stride position, whose broader meaning is not established by this opcode. A resolved byte in `$C0-$DF` is reduced by `$C0` to an index `0-$1F`. The resulting byte indexes the table based at `$7F:D074`; this path has no explicit bounds check.

Byte 2 is passed through `Lufia2EventValue`. Values in `$A0-$BF` read the global value table at `$7F:D114-$7F:D133`; `$FB` bypasses the child lookup and remains the literal byte `$FB`; other non-`$FB` inputs first pass through the variable resolver, so `$FC-$FE` can select current-slot locals and `$FF` uses the adjacent slot-based position. The resulting byte is transformed as 8-bit `(value - $E0) + byte3`, with carry set for the subtraction and cleared before adding byte 3. No point-index bounds check appears in this helper.

The copy operation then uses X-point table `$7F:D1A3` and variable table `$7F:D074`: opcode `$9D` reads point X at the computed point index and writes to the computed variable index; `$9E` reads the variable table and writes to point X. It does not write point Y. Both are byte copies and have no additional clamp in the handler.

A synthetic interpreter test checks both copy directions for two operand paths: a `$FB` value passthrough with byte 3 `$E5` (point index wraps to 0), and a global value operand `$A0` reading `$E2` from `$7F:D114`, then adding 3 (point index 5). The first operand `$FB` resolves a slot-local value of 2 as the variable-table index. The test now exhausts byte 3 over all values 0–255 in both `$9D/$9E` directions. With the passthrough value `$FB`, the calculated index is `($1B + byte3) mod 256`; the 512 checks cover every resulting byte index and verify the selected byte copy. The source helper has no point-array bounds check, and indices above the declared 64-entry range are only synthetic address tests; authored usage/reachability of those indexes remains unknown. Total harness count is 516 checks. See [the README instructions](../README.md) and [the harness](../tools/event_point_variable_test.c).

## Point-box setters `$55/$69`

Both handlers consume two operands after the opcode and write four bytes at target point index `(targetByte - $E0)` to `$7F:D1A3` (X), `$7F:D1E3` (Y), `$7F:D223` (copy-X), and `$7F:D263` (copy-Y). The arithmetic is 8-bit and no target-index bounds check appears. Opcode `$55` uses byte 1 directly as the target selector; `$69` first passes byte 1 through `EventValue`. Both pass byte 2 through `EventValue`, then through the shared area resolver at `$80:E92A`.

The area resolver has several source-defined branches:

- Selector `$FB` builds a one-cell box from the active event slot's X/Y and their 8-bit plus-one values.
- Selector `$E0+` uses selector-minus-`$E0` to copy all four fields from another script point.
- Selectors `$60-$DF` compute key `selector - $60` and search map-list records. The caller supplies stride 5 and starts from the offset word at `$7E:F024`; records are read relative to `$7E:F000` until the key matches or the `$FF` sentinel appears. On a match, two 16-bit fields at record offsets +1 and +3 are staged as the four-byte box.
- If the list search reaches the sentinel without a match, the resolver leaves the four direct-page scratch bytes untouched before the setter copies them, so prior scratch state determines the new point.
- The remaining selector values below `$60` use the position resolver. `$FB` was handled above; these selectors are transformed by subtracting `$20` and searched through a separate map-list path starting from the offset at `$7E:F022` with stride 3. A found actor record supplies X/Y from offsets +1/+2. The position resolver writes only scratch bytes `$9F/$A0`; `$A1/$A2` remain whatever was already in scratch.

A synthetic interpreter test covers direct/value-resolved target selection with a point box, the slot box including 8-bit plus-one wrap, a found five-byte map-list record, a missing record retaining preloaded scratch, and an actor-position lookup using the three-byte list path while preserving scratch tail. All six cases pass. This does not establish authored operand use, real map records, or every actor-position key. See [the README instructions](../README.md) and [the harness](../tools/event_set_point_test.c).

## Event value `$BF` alias and object-probe coupling

The value resolver's byte ranges join to an explicit WRAM alias:

- For operands `$A0..$BE`, the resolver indexes `$7F:D114..$7F:D132` as 31 ordinary global value bytes.
- Operand `$BF` computes index 31 from base `$7F:D114`, so it reads `$7F:D133`. The canonical WRAM header names the preceding range as 31 values and keeps `$7F:D133` separately named as unknown; the memory-map note records the alias.
- Map-event reset clears 32 bytes starting at `$7F:D114`, which includes the `$BF` byte.
- Object VM event-probe routes `$86/$87` write mode 0/1 to `$7F:D133` before starting the event-at-probe path. Separately, field event opcode `$A7` writes the probed cell value to the same byte.

This establishes that `$BF` is a shared, context-sensitive one-byte value slot, not a thirty-second ordinary persistent global. The source shows both writers and the reader, but the authored scripts that consume `$BF` and the meaning assigned by each caller remain data-dependent. Do not assign a single player-facing meaning to the alias.

## Event-word reader and bank-window rollover

`Lufia2FieldReadEventWord` (`$80:E8AD`) calls the byte reader twice at `$80:E8AD` and `$80:E8B1`, pushes the first byte, uses XBA to place the second read in the high byte, restores the first byte, and returns with A16. The shared byte reader (`$80:E8B9`) increments Y. When that increment wraps from `$FFFF` to `$0000`, its sign test triggers a script-bank increment, DBR reload, and Y reset to `$8000`; ordinary reads stay in the current bank/window.

`tools/event_reader_word_test.c` composes the actual word reader and actual byte reader. One fixture reads a little-endian word at `$82:90FE` and verifies the cursor becomes `$9100` without a bank change. A second begins at `$80:FFFF`, reads the high byte from `$81:8000`, and verifies the saved script bank and DBR become `$81`, Y becomes `$8001`, and A contains the expected little-endian word. An invalid X8 entry hands off at `$80:E8AD` without touching the stack. These are source-execution cases with synthetic bytes, not a retail script sample or table-data verification.

## Event pointer set, rewind, and publication

`Lufia2FieldSetEventPointer` uses the sign of its 16-bit A/Y operand to choose a base-bank window. A negative operand in `$8000..$FFFF` is retained and selects the stored base bank as DBR. A nonnegative operand gets `$8000` added to Y and selects `(baseBank + 1) mod 256` as DBR. Because the bank increment runs in M8, the final accumulator high byte is retained from the transformed pointer; for the synthetic input `$7000`, base `$82`, the resulting Y is `$F000`, DBR `$83`, and A `$F083`.

`Lufia2FieldRewindEventByte` decrements Y and changes bank only when the decrement crosses the window start: `$8000` becomes `$FFFF`, and the saved script bank and DBR both decrement. `$8001` becomes `$8000` without a bank update. `Lufia2FieldPublishEventPointer` copies Y to `$7F:D197` and DBR to `$7F:D199`, while restoring the input A and stack.

`tools/event_pointer_cursor_test.c` executes those three routines on synthetic memory. It checks both pointer-window branches, base-bank `$FF` wrapping to `$00`, rewind at and just above `$8000`, and the pointer/bank publication pair. Caller bit widths, decimal state, stack, and return PCs are also checked. This confirms source bookkeeping behavior; actual script targets and bank values remain data-dependent.
