# Feldtrigger zu Eventslot: Kontakt- und Startpfad

**Arbeitsstand:** statische Analyse der lokalen Quellbasis  
**Beleggrenze:** keine neuen ROM-Bytes, kein Durchspielen und kein neuer Runtime-Lauf in dieser Einheit.

## Ablauf im Feldupdate

Der in `field_triggers.c` modellierte Updatepfad verbindet laufende Eventtimer, Interaktionskontakt, pending event und Regions-/Positionstrigger:

1. `PrepareFieldTriggerChecks` sichert den Status und stellt A8/X16 für den Pfad her.
2. `ContinueFieldTriggerChecks` ruft zuerst den Eventtimer-Update bei `$80:CBAE` auf.
3. Der Kontaktpfad wird nur nach Prüfungen von `WRAM_WINDOW_MODE` und `WRAM_FIELD_CONTROL_FLAGS` ausgeführt. Er liest die Leader-Tileposition, setzt DB auf $7E und ruft den Touchscan bei `$83:B8BF` auf.
4. Der Touchscan untersucht Actors 8 bis 39 auf Überlappung mit dem Spieler. Bei Überlappung prüft er relative Seite und die zugehörige Kartenkante; ein echter Kontakt wird an den Idle-/Kontaktpfad zurückgegeben. Dies ist ein Actor-Touch-Pfad, nicht der komplette Satz aller Triggerarten.
5. Danach prüft `SelectPendingFieldEvent` Actor-State-Bits, Field-Control-Flags, einen Triggerzustand, Field-Flags und das Pending-Eventbyte `$7F:D0A3`. Nur wenn die Schranken passieren und das Pending-Byte nicht null ist, wird der pending event gestartet.
6. Ein gestartetes Event setzt die Eventposition über `$80:E722` zurück und der Updatepfad kehrt nochmals zum Eventtimer-Update zurück.
7. Zusätzlich führt `RunFieldTriggers` Regionsproben aus. `SelectFieldRegionProbe` und die nachfolgenden Helfer bestimmen, ob eine Kartenregion und ein Skript für die Region relevant sind. Die genauen Rechteck- und Datensatzformate sind in den angrenzenden Trigger-/Rectangle-Routinen definiert.

Das ist eine Reihenfolge im rekonstruierten Quellpfad. Konkrete Szenen- oder Kartenereignisse lassen sich ohne die zugehörigen ROM-Datensätze nicht vollständig auf konkrete Scriptbytes zurückführen.

## Start eines Events und Slotbelegung

`Lufia2FieldStartEvent` führt `EventStartBody` aus. Der Body sucht eine passende Eventliste und, wenn kein vorhandener Eventzustand die Auswahl blockiert, sucht er den ersten Slot dessen Timer kein aktives Bit-7 aufweist. Er schreibt:

- aktiven Timerwert `$81` in den Slot,
- Call-Depth und interne Slot-/Eventinformationen,
- den aktuellen Eventscript-Pointer und die Scriptbank,
- Startkoordinaten des Triggers in die Slot-X-/Slot-Y-Felder.

Die analysierten Konstanten legen acht Slots fest. Die Slot-Pointer beginnen bei `$7F:D134`, Timer bei `$7F:D18C`, X bei `$7F:D17C`, Y bei `$7F:D184`; Scriptpointer der gerade laufenden Ausführung werden getrennt bei `$7F:D197` plus Bankbyte `$7F:D199` veröffentlicht.

Der getrennte Positionsstart `Lufia2FieldStartPositionEvent` startet über den gemeinsamen Starthelfer und kopiert anschließend die Probe-X-/Probe-Y-Koordinaten in die Felder des ausgewählten Slots. `Lufia2FieldStartEventAtProbe` sucht zuvor einen Event-Punktdatensatz; nur wenn die Suchroutine Carry setzt, wird der Eventstart ausgeführt.

`Lufia2FieldPreparePendingEvent` (`$83:8225`) ist ein weiterer Startpfad mit eigenen Gates. Die Quelle verlangt Actor-State `$40` gesetzt und `$80` gelöscht. Wenn Control-Flag `$04` nicht gesetzt ist, sperren Control-Maske `$38` oder Trigger-State-Bit `$08` den Start zusätzlich. In allen Fällen sperrt Field-Flags-Bit `$02` oder ein nulles Pending-Eventbyte. Beim akzeptierten Pfad wird Actor-State-Bit `$40` gelöscht und die Fortsetzung geht zu `$83:822A`, wo der pending event gestartet werden soll.

`tools/field_pending_event_gate_test.c` führt den echten Selector-/Preparation-Helper in 1.287 Fällen aus: die sieben ursprünglichen Kombinationen plus vollständige 0..255-Sweeps für Actor-State, Control-Flags, Field-Flags, Trigger-State und Pending-ID. Die erwarteten Gates sind `$40` gesetzt und `$80` gelöscht; Control-Bit `$04` hebt Control-Maske `$38` und Trigger-Bit `$08` auf; Field-Flags-Bit `$02` und Pending-ID null sperren unabhängig. Der akzeptierte Pfad löscht `$40` vor dem Handoff. Diese Sweeps prüfen den rekonstruierten Sourcepfad, nicht Flagbedeutungen in allen Spielzuständen oder authored Pending-IDs. Das nachfolgende Start-Child bleibt am Handoff unaufgerufen.

`tools/field_pending_event_continue_test.c` setzt am realen Continuation-Einstieg `$83:822A` fort. Die Quelle ruft pending-event start `$83:C0EF`, setzt danach X/Y auf null und ruft `$80:E722` zur Eventpositionsinitialisierung, anschließend `$80:CBAE` zum Timerupdate. Ein einzelner synthetischer Lauf prüft diese Child-Reihenfolge, X/Y beim Positionschild sowie PB/DB/Stack-Rückkehr. Alle drei Kinder sind an ihrer Grenze gestubbt; das testet keinen ausgeführten Eventbody.

## Regionprobe und Szenenauswahl

`Lufia2FieldPrepareRegionProbe` setzt den Pfad nur fort, wenn Field-Flags-Bit `$10` gesetzt, Actor-State-Bit `$80` gelöscht und Control-Flag `$08` gelöscht sind. Im freigegebenen Pfad löscht `PrepareFieldRegionProbe` das Field-Flags-Bit `$10`, kopiert Leader-Tile X/Y nach DP `$8F/$91`, sichert die Datenbank und wechselt DB auf `$7E`; Rücksprung ist der Continuation-Einstieg `$83:8265`.

`Lufia2FieldSelectRegionScript` lässt die Regionscript-Auswahl nur zu, wenn Actor-State-Bit `$01` und Control-Flag `$04` beide gelöscht sind; sonst springt der Ablauf am Scriptteil vorbei. Anschließend wählt `Lufia2FieldSelectRegionScene` anhand des Szenebytes `$0B`, `$0C` oder `$0D` drei unterschiedliche Callerpfade aus; andere Werte gehen zum Ende dieses Region-Probeabschnitts `$83:829E`. Das benennt Dispatchwerte und PCs, aber nicht die Bedeutung der Szenen oder ihre Originaldaten.

`tools/field_region_probe_gate_test.c` führt diese drei echten Selektor-/Prepare-Routinen in elf synthetischen Fällen aus. Es prüft die drei Prepare-Gates, Probe-Koordinatentransfer und Löschen von Bit `$10`, Script-Gates und die vier Scene-Dispatch-Ausgänge. Der Test endet am Handoff und führt keinen Regionrecord- oder Scene-Child aus.

## Was diese Belege aussagen

### Direkt im Source belegt

- Der Eventtimer wird im Feldtriggerpfad vor Kontakt- und Pending-Event-Prüfungen aufgerufen.
- Kontaktprüfung ist an Status-/Feldflags gebunden und verwendet Leader-Position sowie Actor-Touchscan.
- Pending-Event-Start ist durch mehrere unabhängige Zustandsprüfungen gegated.
- Eventstart speichert Fortsetzungspointer, Bank und Triggerposition slotbezogen.
- Die Slotanzahl beträgt acht; der Startpfad sucht einen nicht aktiven Timerplatz.

### Noch nicht belegt

- Die konkrete Bedeutung jedes State-/Control-Flags in allen Spielzuständen.
- Die vollständigen Conditions, Eventlisten und Scriptinhalte je Karte.
- Welcher konkrete Slot oder Kontaktpfad in einer bestimmten Szene, inklusive Arek-Daos-Schrein, tatsächlich aufgerufen wird.
- Ob alle beobachteten Sourcepfade und benannten Konstanten für die exakte US-ROM bytegenau bestätigt sind. Im aktuellen Checkout liegt die kommerzielle ROM nicht lokal vor.

## Quellen

- `lib/lufia2-decomp/src/field/field_triggers.c`: Feldupdate-Reihenfolge, Touchscan, Pending-Event-Gates und Regionsproben
- `lib/lufia2-decomp/src/field/field_event_script.c`: `EventStartBody`, Eventlisten-/Slot-Auswahl und Eventslot-Initialisierung
- `lib/lufia2-decomp/src/field/field_event_triggers.c`: Probe- und Positionsstart-Helfer
- `lib/lufia2-decomp/src/field/field_event_pointer.c`: Veröffentlichung des laufenden Skriptpointers
- `lib/lufia2-decomp/src/system/wram.h`: Eventpointer-, Slot- und Koordinatenadressen
- `lib/lufia2-decomp/src/field/event_script_internal.h`: interne Slotanzahl und Tabellenkonstanten

## Weiterarbeit

Als nächster präziser Schritt ist die Form der Eventpunkt- und Eventlisten-Datensätze mit den Regionen-/Condition-Record-Routinen zu verknüpfen. Erst danach kann man einzelne Karten-/Schreinevents belastbar von Triggerfläche bis Scriptpointer verfolgen.

## Point-record bis Eventslot unter synthetischer Ausführung

`tools/field_point_event_trigger_start_test.c` komponiert die echten `Lufia2FieldStartEventAtProbe`, `Lufia2FieldFindPointRecord` und `Lufia2FieldStartEvent`-Routinen. Im Trefferfall hat der staged Recordbereich einen abweichenden ersten 3-Byte-Record, einen Treffer mit selector 2 und Probe `(5,6)` im zweiten Record sowie danach `$FF`. Der Treffer wird zu Listenindex `Y=4`; ein synthetischer Listeneintrag löst daraus Scriptoffset `$0200` gegen Base `$9234`/Bank `$92` auf. Slot 0 wird mit `$9434:$92`, Timer `$81` und Probe `(5,6)` gestartet. Der Missfall endet am `$FF`-Record und lässt alle Timer unangetastet. Ein dritter Fixturefall führt den getrennten Positionsstart mit Listenindex `Y=6` aus, löst denselben Scriptoffset auf und speichert Probe `(9,11)` in Slot 0. Alle Tabellen-/Recordwerte sind Fixtures; NPC-, Karten- oder Originalscript-Bedeutungen sind daraus nicht ableitbar.


## Map-specific event-control to scene-text source join

Extended this trigger-path report with the downstream source chain: map ID selects Scene record base/bank from `$87:8010/$87:8012` at 8-byte stride; the event-control opcode passes a byte key into `$83:BeginEventControl`; the scene-record search uses the keyed record block and installs its resulting Y as the text script pointer. This closes the source-level pointer chain, but actual map/event/NPC keys and target bytes remain unverified without ROM data.

Actor-keyed Scene lookup: `ObjectReactToMapRecord` supplies the selected actor ID to `Lufia2SceneScriptSelectRecord`, which uses the shared Scene finder with X=`6`. A `$FFFF` result causes that caller to set actor flag `$04` and timer `$09`. This is a separate observed caller from field event-control, which invokes the finder with X=`4` and a script-provided request byte. The meaning of the two X selectors and visible actor behavior remain unconfirmed without Scene record bytes.

Scene finder details: after the keyed caller starts at `SCENE_RECORD_BASE + X`, the code reads a word to reach the search list. Each search item consumes a byte key and a 16-bit target offset; `$FF` terminates, and miss returns `$FFFF`. Operand reads advance Y and cross `$FFFF->$0000` by incrementing the Scene bank and resetting Y to `$8000`. The finder has no explicit per-loop budget in this source body; concrete lists and terminator presence remain unverified.


## Composed map-ID → point-record → event-slot route

`tools/field_map_event_initialization_test.c` now composes `Lufia2FieldInitializeMapEvents` with `Lufia2FieldStartEventAtProbe`. A synthetic map ID 2 selects the 3-byte event-base entry at `$8F:8006`, which resolves to `$92:9234`. A point-record hit at probe `(5,6)` yields selector 2; the event-list entry for selector 2 resolves relative target `$0200`, and slot 0 receives script pointer `$92:9434`, timer `$81`, and probe coordinates `(5,6)`. The test also checks the event base/bank and caller CPU/stack state. This confirms the composition of the source routines using synthetic map-table, record, and script bytes; it does not identify a real map's authored records or execute the script body.


## Map startup event through first timer and VM END

The map-header integration now runs the `$80:CBAE` event timer as an actual source routine after `$80:E722` starts the synthetic map event. The fixture supplies dispatch entries `$11 → $80:D319` (WAIT) and `$00 → $80:CC42` (END), and event bytes `[WAIT,2,END]` at `$92:9434`. The first `$81` timer tick saves continuation `$92:9436` and writes `$82`; the next tick changes it to `$81` without script execution; the following tick resumes at END and disarms slot 0. The rest of the map-header test continues into pending-object initialization and map-cell probing. This verifies one synthetic start/timer/wait-resume/VM route, not authored map-script contents or cadence.
