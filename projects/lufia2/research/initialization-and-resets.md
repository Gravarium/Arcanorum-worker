# Initialisierung, Reset, Heilung und Wiederherstellung

## Zweck und Beleggrenze

Diese Datei sammelt Rücksetz- und Wiederaufnahmewege quer durch das Spiel. **Reset** bedeutet hier nicht eine einzelne Funktion: Kaltstart, Standarddatensatz, Event-Neustart, Heilung, Laden und Ahnenhöhlen-Reset schreiben jeweils andere Zustandsbereiche. Der im Secret-Skills-Cave getestete Reset-Zauber ist ein eigener Rätselraum-Reset und kein Beleg für einen globalen Spiel-, Speicher- oder Konfigurationsreset.

Referenzstand für die hier ergänzten Callsite-Prüfungen: Recompiler `8c0c315d036ce38f48c18c1c766c78c7082e180b`, Decomp-Submodul `91041650eadc44c80801a24eca026ecf43689590`. Einige frühe Abschnitte wurden zunächst gegen einen älteren Pin erstellt. Die historische Revision ist im flachen lokalen Submodul nicht mehr vorhanden und kann deshalb nicht direkt per Git-Diff verglichen werden; eine gezielte Prüfung der unten aufgeführten Hauptpfade wurde am aktuellen Pin ergänzt. Die unten genannten öffentlichen Funktionen tragen im Index den Status `verified`; die private ROM-Differentialprüfung wurde in diesem Auftrag nicht wiederholt. Der Ablauf wurde aus C rekonstruiert. Für die konkreten Aufrufpfade aus Spielzuständen und für sichtbare Originalspiel-Ergebnisse bleibt die Matrix teilweise offen.

## Vorläufige Reset-Matrix

| Vorgang | Nachgewiesener Einstieg und Wirkung | Grenzen / offene Fragen |
|---|---|---|
| Hardware-/Kaltstart | `Lufia2ResetSystem` (`$80:8000`, `src/system/boot.c`) sperrt Interrupts, setzt CPU-Modus/Stack/Direct Page und schaltet Video-/DMA-Steuerung ab. `Lufia2RunBootSequence` (`$80:8035`) initialisiert danach Video, Laufzeitdefaults, Save-Prüfung, Sound und RNG und geht anschließend in die Titelauswahl bzw. Feldinitialisierung. | Exakte Varianten je Resetursache und welche SRAM-Werte unverändert bleiben, müssen noch mit vollständigem Einstiegspfad geprüft werden. |
| Start-Work-RAM leeren | `Lufia2ClearStartupWorkRam` (`$80:80D3`) schreibt Nullwörter ab Direct-Page-Adresse 0 bis zum im Code gesetzten Grenzwert `$1DFE`. Der Bootpfad ruft es im Zweig mit passendem Sound-Signaturwert auf. | Nicht mit einem Löschen von SRAM oder einem neuen Spiel verwechseln. Der andere Signaturzweig hat einen anderen Ablauf. |
| Laufzeitdefaults | `Lufia2InitializeRuntimeDefaults` (`$80:80E1`) setzt Call-Templates, Fade-/Helligkeits- und Initialanforderungszustand und einige feste Laufzeitwerte. | Kein Beleg für Story-/Party-Defaults. |
| Feldszene initialisieren/zurücksetzen | `Lufia2FieldResetScene` (`$83:ADCA`, `src/field/field_scene_reset.c`) wird vom Session-Setup aufgerufen. Es führt der Reihe nach `Lufia2StartDefaultRecords` (`$81:EC35`), `Lufia2MenuResetSessionRecords` (`$82:9AA3`), `Lufia2FieldResetSavedScene` (`$83:ADDF`) und `Lufia2ActorResetSceneSlots` (`$83:A686`) aus. | Das ist ein konkreter Mehrsystem-Resetpfad. Welche Aufrufart/Übergangsursache diese Scene-Reset-Variante auswählt, wird noch bis zu den Titelauswahl- und Fortsetzenpfaden verfolgt. |
| Standard-Spielerdaten | `Lufia2InitializeDefaultRecords` (`$81:EC56`, `src/system/default_records.c`) leert den beschriebenen WRAM-Recordpufferbereich über die Memory-Data-Port-Routine, richtet Party-/Modifier-/Item-Zeiger ein, kopiert Party-IDs und Standardinventarwerte und lädt sieben Standardcharakterdatensätze in die Arbeitsrecords. Es wird über `Lufia2StartDefaultRecords` durch den Feldszene-Reset aufgerufen. | Die konkrete Funktion ist geprüft; fachliche Zuordnung jedes Standardwerts und ihr Verhältnis zu Neu-Spiel-/Continue-Auswahl sind offen. |
| Standardparty neu anwenden | `Lufia2PartyResetDefaultRecords` (`$81:ED35`) liest sieben Standardcharakterdatensätze erneut in die Partyrecords und ruft zwei abgeleitete Party-/Stat-Serviceziele auf. | Das ist eine Standardparty-Routine, nicht automatisch die einzige Resetregel des ganzen Spiels. Der im Höhlenreset folgende Service `$82:C2FD` ist gesondert zuzuordnen. |
| Sessiondatensätze zurücksetzen | `Lufia2MenuResetSessionRecords` (`$82:9AA3`) löscht Spielzeitfelder, setzt Auswahl-/Restorezustand und ruft anschließend `Lufia2CapsuleInitializeSavedRecords` (`$82:C2AE`) auf, das Kapsel-Zwischenwerte löscht und Anfangswerte lädt. | Teil des Feldszene-Resetpfades, aber ob er auch bei jeder Rückkehr aus Continue oder Kartenübergang läuft, bleibt offen. |
| Gespeicherte Szene und Actorzustand | `Lufia2FieldResetSavedScene` (`$83:ADDF`) stellt zuerst den Feldpuffer wieder her, liest gespeicherte Actor-IDs/-zustände, leert mehrere Event-/Szenen-/Partyarbeitsfelder und setzt Optionen/Steuerungszustand. `Lufia2ActorResetSceneSlots` (`$83:A686`) setzt danach 40 Actorplätze, Runtimefelder und beanspruchte Actor-IDs zurück. | Darunter liegt der separat benannte allgemeine Eventflagbereich `$7E:077E–$7E:079D` sowie Scene-Map-Flags; diese sind von den vier Eventskriptflags `$7F:D100–$7F:D103` verschieden. Fachliche Bedeutung und wann der Savebuffer danach wieder eingespielt wird, werden anhand konkreter Abläufe weiter zugeordnet. |
| Temporäre Feldsicherung | `Lufia2CaptureFieldSaveState` (`$8E:BA0D`) kopiert Karten-ID, Layer, Feldflags, Actorrecords, Objektzustandsbits, Szenenbytes, Skriptflags, drei weitere Feldzustandsbytes und Hintergrundwert in einen Arbeitsbuffer. `Lufia2RestoreSavedFieldState` (`$8E:B993`) kopiert diese Werte zurück. | Diese Sicherung ist eine Laufzeitkopie. Sie ist nicht gleich dem Packen eines Batteriespeicherstands. Welche Menü-/Szenenaufrufe sie benutzen, muss vollständig kartiert werden. |
| Batterie-Speicherstand packen/laden | `Lufia2SavePackState` (`$85:C954`) packt Feldzustand, Partyrecords, Kapselwerte und Battle-Untermenüauswahl in den Save-Record und berechnet dessen Prüfsumme. `Lufia2SaveRestoreState` (`$85:C60E`) stellt die Daten nach Prüfsummenprüfung wieder her. `Lufia2SaveGameFile`/`Lufia2LoadGameFile` (`$80:90C9`/`$80:9099`) koordinieren die Dateioperationen; Laden ruft Field-State-Restore und Save-State-Restore auf, wenn der Recordmarker passt. | Darstellung/Fehlerdialog, genaue Slotwechsel-Folgen und alle Sonderfälle fehlerhafter/älterer Records werden im Speicherkapitel ergänzt. |
| Volle Heilung im Party-Textbefehl | Der Textbefehl `RestoreParty` (`src/text/text_party_commands.c`, `$80:A4DD`) ruft der Reihe nach `PartyClearStatuses` (`$81:F629`), `PartyRestore11` (`$81:F5ED`) und `PartyRestore13` (`$81:F60B`) auf. Die letzten beiden kopieren Max-HP nach Current-HP bzw. Max-MP nach Current-MP für aktive Partymitglieder. | Das belegt die Wirkung dieses Skriptbefehls, aber nicht, dass jede Herberge oder jeder Rastpunkt genau diesen Befehl nutzt. Die einzelnen Restore-Routinen überspringen Datensätze mit Statusbit `$04`; der zusammengefasste Textbefehl löscht die Statusbytes vor dem Wiederherstellen. |
| Feld-Recovery-Objekte | `Lufia2FieldStartHpRecovery` (`$83:813B`) und `Lufia2FieldStartMpRecovery` (`$83:816D`) starten getrennte Recovery-Animationen/Requests; ihre Tick-Routinen warten die Requests ab. Dabei werden die Party-HP- bzw. MP-Restorepfade ausgelöst. | Noch offen ist, welche Kartenobjekt-ID und welche konkreten Orte zu HP, MP oder voller Heilung führen. Die Daten müssen pro Ort aus Karten-/Szenenrecords gelesen werden. |
| Ahnenhöhle betreten | `Lufia2AncientCaveEnter` (`$84:878A`) erhöht den Eintrittszähler mit Sättigung, setzt mehrere Höhlenzustandsbytes zurück, sammelt erlaubte blaue Gegenstände aus Inventar/Ausrüstung, sichert mehrere WRAM-Ranges als Backup und geht in den Höhlenpfad. | Vollständige Bedeutung aller Backup-Ranges und Persistenz außerhalb der Höhle bleibt Teil der offenen Höhlenanalyse. |
| Ahnenhöhlenparty zurücksetzen | `Lufia2AncientCaveResetParty` (`$84:8888`) leert die über eine terminierte Range-Tabelle beschriebenen Partybereiche, setzt `$0A8D` auf `$1402`, fügt gespeicherte Startitems nur bei Inventarmodus 0 wieder hinzu, wendet Standardpartyrecords an und ruft danach einen weiteren Partyservice auf. | Exakte Feldbedeutung der Range-Tabelle und des Zusatzservice noch nicht vollständig erschlossen. |
| Ahnenhöhlen-Niederlage | `Lufia2AncientCaveDefeat` (`$84:8B9C`) setzt Inventarmodus auf `$FF`, löst Partyreset aus, zählt Niederlagen und setzt Feld-/Reloadflags für die Rückkehr. | Ob Exit, Niederlage und manuelles Verlassen dieselben gespeicherten Ausrüstungs-/Carrywerte behandeln, wird noch verglichen. |
| Rätselraum-Reset durch Zauber | Im USA-Original der Secret Skills Cave war „Reset“ im Spell-Menü mit Kosten 0 gelistet. Nach dem Einsatz kehrte Maxim an einen anderen Punkt des Höhlenabschnitts zurück; die bewegte Säule stand wieder an ihrer Ausgangsposition und die zuvor offene Tür war geschlossen. | Nur dieser Raumablauf ist beobachtet. Exakte Zielposition, Gegner-/Questflagwirkung und Verhalten in anderen Räumen sind offen. Dies ist kein Befund über Kaltstart, Spielstand, Konfiguration oder globale Initialisierung. |

### Reihenfolge im Feldszene-Reset

Der Session-Setup-Code ruft `$83:ADCA` in mehr als einem Setupzweig auf. Der Reset selbst ist ein Orchestrator mit vier aufeinanderfolgenden Schritten:

1. `$81:EC35` (`Lufia2StartDefaultRecords`) initialisiert Standarddatensätze und Partyrecords.
2. `$82:9AA3` (`Lufia2MenuResetSessionRecords`) setzt unter anderem Spielzeit und Session-/Auswahlzustand zurück und initialisiert gespeicherte Kapsel-Zwischenrecords neu.
3. `$83:ADDF` (`Lufia2FieldResetSavedScene`) ruft zuerst `$83:B062` zum Wiederherstellen der Feldpuffer auf, liest danach eine Tabelle gespeicherter Actordaten aus Bank `$87`, leert die in `SceneClearActorState` aufgeführten Ereignis-/Szenen-/Partyarbeitsbereiche (einschließlich `$7E:077E–$7E:079D` und Scene-Map-Flags) und setzt Optionen-/Steuerungsbytes.
4. `$83:A686` (`Lufia2ActorResetSceneSlots`) durchläuft 40 Actorplätze, setzt Status- und Laufzeitfelder zurück und löscht beanspruchte Actor-IDs.

Damit sind die direkten Arbeitsschritte bekannt, aber die fachliche Bedeutung ist noch nicht gleichbedeutend mit „neues Spiel“ oder „Storyfortschritt löschen“. Der tatsächliche Menü-/Titeldispatch muss bestätigen, wann `$83:ADCA` erreicht wird und ob andere Eintrittsarten eine kürzere Wiederaufnahme statt dieses Resets verwenden.

## Save-Daten, die für Questfortschritt wichtig sind

Die Feldsicherung packt nicht bloß Position und Karten-ID. Sie übernimmt auch:

- einen allgemeinen Event-/Fortschrittsflagblock;
- neun Bytes Kartenobjektzustand;
- neun Bytes Szenenzustand;
- vier Bytes Skriptflags aus `$7F:D100`;
- Partyrecords und weitere Speicherdaten werden im übergeordneten Recordpacker behandelt.

Das ist ein direkter Beleg dafür, dass Flag- und Objektzustand Speicherrelevanz haben. Es sagt für sich allein noch nicht, welche konkrete Questflagnummer erhalten bleibt oder wann ein neues Spiel diese Bereiche initialisiert.

## Wichtige Trennung der Lebensdauern

1. **Hardware-/Laufzeitstart:** CPU, RAM-Workbereich, Videoregister, Sound/RNG und initiale Laufzeitfelder.
2. **Standarddatensatz/Neues Spiel:** Partei-, Item- und Golddefaults in Spielrecords.
3. **Karten-/Szenenreset:** einzelne map-/eventbezogene Arrays, Slotpointer, Objekt- und Skriptflags mit unterschiedlichen Lebensdauern.
4. **Erholung:** aktuelle HP/MP und Statuswerte; nicht gleichbedeutend mit Questreset.
5. **Speicherstand:** ausgewählte, gepackte Fortschritts- und Feldzustände, die nach Prüfung geladen werden.
6. **Ahnenhöhlenreset:** getrennte Backup-, Carry- und Partylogik mit Rückkehrpfad.
7. **Rätselraum-Reset-Zauber:** setzt in der beobachteten Höhlenprobe bewegliche Rätselobjekte und Türzustand zurück und versetzt die Figur; eine globale oder questweite Wirkung ist nicht belegt.

Diese Einteilung ist ein Recherchemodell. Die exakten Übergänge zwischen den Ebenen werden erst dann als vollständig markiert, wenn ihre Aufrufer im Titel-, Menü-, Feld- und Kampfablauf verknüpft sind.

## Noch zu schließen

- Kaltstart/Softreset bis zur Titelauswahl und der exakte neue-Spiel-vs.-Fortsetzen-Branch.
- Menüpfad, der `InitializeDefaultRecords` und `PartyResetDefaultRecords` auslöst.
- Save-Slot-Prüfsummen-/Leerpfad und RNG-Byte-Stream quellseitig nachverfolgt; fehlende Fehlerzustände und SRAM-Laufzeitbeobachtung bleiben offen.
- Kartenwechsel: welche Bereiche in jedem Übergangszweig neu geladen, gesichert, wiederhergestellt oder gelöscht werden; Bedeutung von Map-Flagbit 0.
- Rast/Herberge: Kartenobjekt-/Szenenrecord und verwendeter Recoverybefehl pro Ort.
- Kampfende, Niederlage/Game Over und Wiederbelebung außerhalb der Ahnenhöhle.
- Alle Quest-/Scriptflags: welche beim Neuanfang genullt, beim Laden wiederhergestellt oder beim Kartenwechsel erhalten werden.
- Reset-Zauber: Rückkehrkoordinate, betroffene Gegner/Objekte/Questflags und Verhalten in weiteren Räumen mit Originalabläufen und USA-Skript verknüpfen.
- Japanische und deutsche Varianten, danach beobachtete Spielzustände für die USA-Fassung.

## Quellen und Status

Referenzfunktionen in `metadata/functions.toml` sind für diese Einträge mit `verified` ausgewiesen: `Lufia2ResetSystem`, `Lufia2RunBootSequence`, `Lufia2ClearStartupWorkRam`, `Lufia2InitializeRuntimeDefaults`, `Lufia2InitializeDefaultRecords`, `Lufia2StartDefaultRecords`, `Lufia2PartyResetDefaultRecords`, `Lufia2FieldResetScene`, `Lufia2FieldResetSavedScene`, `Lufia2MenuResetSessionRecords`, `Lufia2ActorResetSceneSlots`, `Lufia2FieldInstallMap`, `Lufia2FieldResetMapEventState`, `Lufia2CaptureFieldSaveState`, `Lufia2RestoreSavedFieldState`, `Lufia2SavePackState`, `Lufia2SaveRestoreState`, `Lufia2LoadGameFile`, `Lufia2SaveGameFile`, `Lufia2FieldStartHpRecovery`, `Lufia2FieldStartMpRecovery`, `Lufia2PartyRestoreVitals`, `Lufia2PartyRestore11`, `Lufia2PartyRestore13`, `Lufia2AncientCaveEnter`, `Lufia2AncientCaveResetParty` und `Lufia2AncientCaveDefeat`.

Die Statusangabe zu den oben genannten C-Routinen ist keine neue ROM-Ausführung; diese Routinen wurden in diesem Arbeitsschritt nicht separat ausgeführt. Der davon getrennte Reset-Zauber wurde im USA-Original direkt benutzt und sein sichtbarer Raum-/Objekteffekt ist in `events-and-puzzles.md` protokolliert.


## Ergänzende Quellprüfung: Karten-Eventzustand

Geprüft im aktuellen Workspace-Checkout `Lufia2SNESRecomp` `8c0c315d036ce38f48c18c1c766c78c7082e180b`, eingebundenes `Lufia2Decomp` `91041650eadc44c80801a24eca026ecf43689590`. Gelesen wurden `src/field/field_event_reset.c`, die aufrufende Map-Installation in `src/field/field_map_install.c` und die zugehörigen Felder in `src/system/wram.h`.

Die Map-Installation ruft `$83:B581` auf, nachdem Map-Ressourcen und das Attributraster geladen wurden. Die Resetfunktion schreibt in dieser Reihenfolge:

1. 48 Bytes ab `$7F:D104` rückwärts durch den Indexbereich. Dieser Bereich reicht einschließlich bis `$7F:D133`.
2. je 64 Bytes in die vier Eventpunkt-Arrays: X `$7F:D1A3–$7F:D1E2`, Y `$7F:D1E3–$7F:D222`, X-Kopie `$7F:D223–$7F:D262` und Y-Kopie `$7F:D263–$7F:D2A2`.
3. 32 Bytes der Eventwertvariablen ab `$7F:D114`, also `$7F:D114–$7F:D133`. Dieser Block überlappt den ersten 48-Byte-Bereich; die Quellroutine schreibt ihn deshalb erneut.

**Bitbreiten-/Initialwertvorbehalt:** Die Funktion verlangt M=8 und X=16, prüft aber D nicht. Vor den Store-Schleifen führt sie `TDA` aus und lädt nirgends explizit `A=0`. Daher ist „die Routine schreibt Nullen“ nur dann belegt, wenn der Aufrufkontext D=0 garantiert. Der geprüfte Map-Installationsaufruf hat in dieser Routine selbst keinen expliziten D-Reset direkt vor dem Call. Der Recompiler-Bridge-Einstieg in `src/decomp_bridge/actor_bridge.c` (`Lufia2DecompBridge_83B581`) prüft `PB=$83`, M=8, X=16, `D=0` und einen gültigen Stack. Nur bei diesem Kontext wird die C-Rekonstruktion ausgeführt; sonst springt der Bridgecode in die Originalroutine zurück. Damit ist für den unterstützten C-/Recompilerpfad der von `TDA` gelieferte Wert null. Die C-Funktion allein garantiert das nicht; außerhalb des Bridgevertrags bleibt der Wert von D abhängig. Die vorige Tabelle beschreibt die Bereiche als zurückgesetzt, aber nicht diese Registerbedingung; dieses Detail verengt die Aussage.

Das ist eine Quellcodeableitung, keine Original-ROM-Ausführung. Es wurden für diese Ergänzung keine neuen Tests ausgeführt.



### Nachtrag zur Bridge-Invariante

Die direkte Map-Installationsroutine setzt D nicht selbst unmittelbar vor `$83:B581`. Der Recompiler-Bridgewrapper validiert jedoch für genau diesen Zielpfad ausdrücklich D=0 und lässt sonst die Originalroutine laufen. Das belegt den Nullschreibwert des dekompilierten Pfads, aber keine unabhängige Messung sämtlicher Originalaufrufer. Geprüft: `src/decomp_bridge/actor_bridge.c`, Funktion `Lufia2DecompBridge_83B581`; kein Laufzeittest.


## Save-SRAM-Layout und Prüffehlerpfad (Quellablauf)

Geprüft im aktuellen Checkout: `Lufia2SNESRecomp` `8c0c315d036ce38f48c18c1c766c78c7082e180b`, Submodul `Lufia2Decomp` `91041650eadc44c80801a24eca026ecf43689590`. Gelesen: `src/system/save.c`, `save_file_check.c`, `save_state_pack.c`, `save_state_restore.c`, `save_record_checksum.c`, `system/wram.h`.

### Vier SRAM-Slots

- `WRAM_SAVE_FILE_BUFFER` ist 2048 Bytes (`$7E:3800–$7E:3FFF`). Die Slotadressroutine `$80:91D3` bildet den Slotindex auf einen Offset in 0x800-Byte-Schritten ab; die Save-Routinen arbeiten mit dem SRAM-Fenster ab `$70:0000`. Damit liegen vier 2-KiB-Slots in den 8 KiB SRAM.
- Slotbyte 0 ist Header/Status; Slotbyte 1 ist der Seed für die folgende RNG-Sequenz; Slotbytes 2–3 halten eine 16-Bit-Prüfsumme. Die transformierte Nutzdatenregion beginnt ab Slotoffset 4 und reicht in den Routinen bis Offset `$7FF`.
- Schreiben: ein Seedbyte wird an Slotoffset 1 gespeichert und in den RNG-Seed-Arbeitszustand kopiert. Für jedes Nutzdatenbyte wird ein RNG-Byte `r` addiert: gespeichertes Byte = `(Datenbyte + r) mod 256`.
- Lesen: derselbe Seed initialisiert den RNG erneut. Pro Byte wird die Umkehrung ausgeführt: Datenbyte = `(gespeichertes Byte - r) mod 256`. Dies ist ein reproduzierbarer RNG-basierter Byte-Stream, keine aus diesen Routinen ableitbare kryptographische Verschlüsselung.
- Die Dateiprüfsumme startet bei `$6502` und addiert als 16-Bit-Akkumulator die little-endian Wörter ab Slotoffset 4 bis einschließlich `$7FE`; gespeichert wird das Ergebnis in Slotbytes 2–3. Die Schleife umfasst 0x7FC Nutzdatenbytes. Die ersten vier Slotbytes sind davon ausgenommen.

### Validierung, Leerslot und Fehlerbehandlung

- Beim Start besucht `Lufia2ValidateSaveFiles` vier Slots in absteigender Indexfolge 3, 2, 1, 0. Es ruft für jeden Slot die Dateiprüfsummenprüfung auf. Bei Prüfsummenabweichung wird `Lufia2ClearGameFile` aufgerufen.
- Der Clearpfad leert zunächst den 2048-Byte-Arbeitsbuffer, schreibt diesen als Slotinhalt und setzt anschließend das Slotheaderbyte auf `$F0`. Das ist der im Quellcode erkennbare Leerslotmarker.
- Beim Laden setzt `Lufia2LoadGameFile` nach dem Einlesen den Field-Savebuffer und den gepackten Save-Record wieder ein, wenn die oberen vier Headerbits null sind; sonst wird ein Statusbit im Rückgabestatus gesetzt und der Restorepfad übersprungen.
- Der interne Save-Recordpacker schreibt 0x435 Bytes Recorddaten ab `$7E:3BC8` und legt seinen Recordchecksumwert getrennt bei `$7E:3FFD` ab. Beim Entpacken wird diese interne Recordchecksum zuerst verglichen; Abweichung führt vor dem Einspielen des Records zurück. Die Slot-Stream-Prüfsumme und der interne Save-Recordchecksum sind getrennte Prüfschichten.
- `Lufia2SaveCheckGameFile` setzt im Stackstatus ein Bit, wenn der gelesene Header keine der oberen `$F0`-Flags enthält. Das ist eine eigene Slot-/Menüstatusabfrage und nicht identisch mit der internen Recordchecksum.

### Grenzen dieses Befunds

Das beschreibt die C-Rekonstruktion und den Recompilerpfad, nicht eine neue SRAM-Aufzeichnung des Originals. Die Werte nach den vier Slotbytes enthalten den kompletten 2044-Byte-Stream; die Quelle dieser gesamten Nutzdatenregion und die Bedeutung aller Reserve-/Zwischenbytes außerhalb des 0x435-Byte-Records sind noch nicht vollständig tabelliert. Ebenso wurden beschädigte SRAM-Patterns hier nicht in Laufzeit getestet. Die lokalen Routinen wurden gelesen, aber in diesem Schritt nicht ausgeführt.



## Karteninstallierung: selektiver Reset des Eventzustands

Dieser Zusatz basiert auf dem gepinnten portablen Quellstand `Lufia2SNESRecomp` **8c0c315d036ce38f48c18c1c766c78c7082e180b** / `Lufia2Decomp` **91041650eadc44c80801a24eca026ecf43689590**. Er beschreibt einen Karteninstallierpfad, nicht den gesamten Reset beim Spielstart, Speichern/Laden oder Szenenwechsel.

### Belegte Reihenfolge und Speicherwirkung

1. `Lufia2FieldInstallMap` liest das Map-Flagbyte bei **$7E:05B6**. Der untersuchte Zweig führt die Karteninstallation aus, wenn **Bit 0 gelöscht** ist. Wenn das Bit gesetzt ist, wird dieser Installationszweig übersprungen; die Bedeutung des Bits in allen übrigen Aufrufern wird hier nicht verallgemeinert.
2. Im Installationszweig ruft der portable Pfad zuerst **$80:EAE7** zum Laden der Map-Ressourcen auf. Danach ruft er bei **$83:B572** die Routine **$83:B581** (`Lufia2FieldResetMapEventState`) auf. Weitere Map-Installationsaufrufe folgen danach.
3. Der Eventreset benötigt laut Entry-Guard 8-Bit-Akkumulator und 16-Bit-Index. Bei nicht passendem CPU-Kontext wird an **$83:B581** an den nativen Pfad übergeben.
4. Bei passendem Kontext schreibt der Reset mit einem 8-Bit-A-Wert Null:
   - **48 zusammenhängende Bytes** ab **$7F:D104** bis einschließlich **$7F:D133**;
   - je **64 Bytes** in vier getrennten Punktarrays ab den Basen `WRAM_FIELD_EVENT_POINT_X`, `Y`, `COPY_X`, `COPY_Y` (X-Schleifenindex läuft 63 bis 0);
   - **32 zusammenhängende Bytes** ab **$7F:D114** bis **$7F:D133** als Event-Value-Variable-Bereich.
5. Der letzte 32-Byte-Write liegt vollständig innerhalb des zuerst gelöschten 48-Byte-Bereichs. Er wiederholt dort Nullschreibungen; das ist der beobachtete Quellablauf, keine angenommene Optimierung. Das WRAM-Headerlabel nennt für den Value-Variablebereich 31, während die Reset-Schleife durch Startwert 31 plus inklusive Nullindex 32 Bytes schreibt. Die Zählkonvention ist daher im Bericht als tatsächliche Schleifenlänge und nicht als Header-COUNT wiedergegeben.

### Was dieser Reset nicht belegt

Die Funktion löscht nach dem hier analysierten Code weder pauschal den gesamten WRAM noch alle Eventslots, alle allgemeinen Storyflags, Inventar, Partywerte oder Save-Daten. Der separate Slotreset, globale Flags, Objektpositionen und weitere Szeneninitialisierung müssen je nach Aufrufer separat verfolgt werden. Der Reset beweist auch nicht, dass die vom Nutzer beobachtete Reset-Zauberwirkung denselben Pfad benutzt; dafür braucht es eine konkrete Aufruf-/Scriptzuordnung.

**Belegstatus:** Kontrollfluss, Flagbit-Test, Reihenfolge der beiden Map-Ressourcen-/Eventreset-Aufrufe und Byteanzahlen sind Quellbefunde. Eine ROM-basierte Adress-/Datenbestätigung oder Laufzeitbeobachtung wurde in diesem Schritt nicht gemacht. In der aktuellen lokalen Umgebung liegt keine `.sfc`/`.smc`-Datei im Workspace.

### Quellstellen

`lib/lufia2-decomp/src/field/field_map_install.c`, `field_event_reset.c` und `system/wram.h`. Bezugspunkte: Installer **$83:B53B–$83:B580**, Reset **$83:B581–$83:B5AC**, Map-Flag **$05B6**, Eventreset-Basen **$7F:D104**, **$7F:D114**, **$7F:D1A3** (Punkt-X-Basis) und zugehörige Y-/Copy-Arrays.


## Drei getrennte Feldzustands-Pfade

Der Quellvergleich zeigt, dass „Reset“ in diesem Bereich mindestens drei verschiedene Routinen meint. Ihre Wirkungen dürfen nicht zusammengezogen werden:

| Pfad | Einstieg | Sichtbarer Quellablauf | Was offen bleibt |
|---|---|---|---|
| Map-Event-Reset | `$83:B581` | Im vorigen Abschnitt belegte, selektive Nullsetzung der Event- und Punktarbeitsbereiche; ausgelöst vom Mapinstaller im Flagbit-0-gelöscht-Zweig. | Semantik der unbekannten Felder, konkrete Map/Quest-Verwendung. |
| Saved-Scene-Reset | `$83:ADDF` | Ruft `$83:B062`, liest Actorrecords aus Bank `$87`, löscht verschiedene Actor-/Event-/Map-Arbeitsbereiche, setzt Szenenparty und Options-/Fieldzustände zurück. | Welche Recordtabelle für welche Szene gewählt wird und die Bedeutung der unbenannten Bytes. |
| Session Map Display Setup | `$83:B1A4` (interner Ablauf) | Nach Map-Child setzt es Field- und Map-Flags auf 0, setzt mehrere Display-/Steuerzustände und löscht acht Timerbytes ab `$7F:D18C`; ruft danach weitere Map-/Setuproutinen. | Ob dieser Pfad bei jedem Raumwechsel läuft oder nur für bestimmte Sessionstarts; genaue Bedeutung der DP-/unknown state bytes. |

### Saved-Scene-Reset Details

`Lufia2FieldResetSavedScene` verlangt Bank **$83**, 8-Bit-A und 16-Bit-X. Bei passendem Zustand ruft es erst **$83:B062**. Danach kopiert `SceneReadSavedActors` bis zu 64 Einträge aus Bank **$87** in Saved-Actor-Arbeitsfelder. Anschließend `SceneClearActorState` leert, in absteigender X-Schleife, 16-bit-schrittweise Arbeitsfelder beginnend bei Eventflags **$7E:077E** und weiteren Actor-/Map-Bereichen bis zum Bereich **$7E:097C**; es setzt außerdem Party-ID-Slots, Hilfsarrays und weitere Scenebytes. `SceneResetOptions` setzt ausgewählte Default-/Sentinelwerte und nullt `WRAM_FIELD_FLAGS` sowie `WRAM_FIELD_MAP_FLAGS`. Die Feldnamen mehrerer Arrays sind im WRAM-Header unbekannt; ihre Bedeutung ist deshalb nicht über den Resetcode hinaus benannt.

`Lufia2FieldResetScene` ist wiederum ein äußerer Caller. Im rekonstruierten Pfad ruft er **$81:EC35**, **$82:9AA3**, **$83:ADDF** und **$83:A686** in dieser Reihenfolge auf. Das zeigt, dass der Saved-Scene-Reset eingebettet ist; die vier Ziele sind keine vier gleichartigen „alles löschen“-Routinen.

### Session-Setup Details

Im Map-Display-Setup setzt der Quellpfad nach erfolgreichem Childcall an **$83:900C** unter anderem `WRAM_FIELD_FLAGS` und `WRAM_FIELD_MAP_FLAGS` auf Null. Danach schreibt er Null in acht zusammenhängende Timerbytes ab **$7F:D18C**, wartet/ruft den Setup-Child **$84:8328** und setzt einen Session-Zähler auf 8, bevor er den Mapsetup-Caller **$83:B503** aufruft. Die acht Timerbytes sind dieselben Adressen, die der Event-VM-Header als Eventslot-Timerbereich ausweist. Das ist eine direkte Adressüberlappung; der Zweck des Sessionablaufs ergibt sich aus den Aufrufen, nicht allein aus der Adresse.

**Belegstatus:** Kontrollfluss, Schreibadressen und Schleifenlängen sind portable Quellbefunde. Für diese drei Pfade wurden keine neuen ROMbytes oder Emulatorframes geprüft. Aussagen zu Questflags, „INI“-Persistenz oder Reset-Zauberwirkung folgen daraus nicht, solange kein konkreter Caller-/Scriptpfad sie verbindet.


## Save-/Restorepfad gegenüber Szenenreset

Im selben Quellstand ist eine getrennte Kette belegt:

- **Speichern:** `Lufia2SaveGameFile` ruft den Field-State-Capture bei **$8E:BA0D**, danach Recordpackung bei **$85:C954** und den Slot-Schreibpfad bei **$80:9184**. Die gespeicherten Bereiche schließen Eventflags, Actor-/Map-Arbeitsdaten, Objektzustandsbits, Szenenbytes und Scriptflags ein.
- **Laden:** `Lufia2LoadGameFile` ruft den Slotleser bei **$80:914B**. Bei gültigem oberen Header-Nibble folgen Childcalls zu **$8E:B993** (`Lufia2RestoreSavedFieldState`) und danach zum Record-Restore **$85:C60E** (`Lufia2SaveRestoreState`). Der erste Schritt stellt die gespeicherten Field-/Map-/Layer-Blöcke zurück; der zweite prüft den internen Recordchecksum und stellt Party-/Capsule-Records sowie weitere Recorddaten wieder her. Der Record-Restore prüft den internen 0x435-Byte-Recordchecksum, überträgt den Field-State-Block, restauriert sieben Partyrecords und das Capsule-Record und ruft danach fünf Vorbereitungsschritte auf. Bei ungültigem Header wird ein Statusbit gesetzt und der Record-Restore übersprungen.
- **Field-State-Helper:** `Lufia2RestoreSavedFieldState` kopiert die gespeicherten Blöcke zurück in Eventflags, Actor-/Objektzustand, Szenen-/Scriptbytes sowie Map-ID und Layerindex. `Lufia2LoadGameFile` ruft diesen Helper im gültigen Headerzweig direkt vor dem Record-Restore auf.
- **Field-Display-Wiederherstellung:** `Lufia2FieldRestore` stellt PPU-/Displayarbeitszustände wieder her, installiert NMI und ruft am Ende **$83:B007**. Das ist ein Präsentations-/Field-Restore-Pfad und kein Beleg für den inhaltlichen Save-Restore oder den Saved-Scene-Reset.

Der portable Body von **$85:C60E** enthält an seiner untersuchten Stelle keinen direkten Childcall auf **$83:ADDF** (Saved-Scene-Reset) oder **$83:B581** (Map-Event-Reset). Die fünf Prepare-Targets laufen nach Recordrestore, sind hier aber nicht transitiv als Resetpfad aufgelöst. Daher lässt sich aus dieser Analyse nicht behaupten, ob über einen späteren Caller einer der Resets indirekt folgt.

### Reset-Zauber

Der portable Menü-Spellpfad liest Spellrecord, Kosten und Scriptpointer aus dem Spellrecord und führt danach einen gemeinsamen Script-/Effect-Dispatcher aus. In der Quellrekonstruktion gibt es keine belegte Spell-ID „Reset“. Es gibt aber einen Special-Spell-Menüzweig, dessen Laufzeit-Effektwert 2 intern als `escape` behandelt wird und `$7E:09C9` auf 2 setzt. Das ist eine Spur zum Verlassen des Menüs, erklärt den im Tutorial beobachteten Positionswechsel aber nicht: Ergebnis 2 kehrt aus `Lufia2FieldRunMenu` zurück, ohne in diesem Zweig Map-ID/Koordinate zu setzen. Der Field-Frame-Loop nimmt den Return auf und fährt seine normalen Dienste fort; der untersuchte Escape-Branch schreibt keine direkten Map-Transitionflags. USA-ROM-Spellrecord/ID und nachgelagerte native/Scriptwirkung bleiben offen. Details stehen in [Spellrecord-Auflösung und Special-Spell-Zweig](items-magic-equipment.md#menuspell-special-effekt-dispatcher-bis-zur-feldmenu-ruckkehr). Die frühere Beobachtung aus dem Tutorialraum belegt das sichtbare Zurücksetzen dort, aber nicht die technische Caller-Verbindung zu den obigen generischen Resetpfaden.

**Quellstellen:** `system/save.c`, `system/save_state_restore.c`, `system/field_save_state.c`, `field/field_restore.c`, `field/field_scene_reset.c`, `item/menu_application.c`. Keine neue ROM- oder Emulatorprüfung in diesem Abschnitt.


### Field-Snapshot-Layout im 2-KiB-Savebuffer

Die Field-Capture-/Restore-Routine verwendet den Savebuffer ab **$7E:3800**. Die relativen Ziele sind in der Quelle fest verdrahtet; die Blöcke liegen direkt nacheinander:

| Savebuffer-Offset | Größe | Gespeicherter Inhalt im Quellcode |
|---:|---:|---|
| `+$10` | 1 | Map-ID |
| `+$11` | 1 | Layer-Tabellenoffset |
| `+$12` | `0x22C` | Eventflags / Field-Flagsblock |
| `+$23E` | `0x164` | Actor-/Field-Arbeitsbereich ab `$7E:05D2` |
| `+$3A2` | 9 | Objektzustandsbits |
| `+$3AA` | 9 | Szenenbytes ab `$7E:09DF` |
| `+$3B3` | 4 | Scriptflags ab `$7F:D100` |
| `+$3B7` | 3 | drei weitere Feldzustandsbytes |
| `+$3BA` | 1 | Hintergrundwert |

Das sind insgesamt mindestens **`0x3BB` Bytes** ab Bufferbeginn, inklusive der vorangehenden Header-/Zwischenbytes. Der Capturepfad kopiert die Livebereiche in diese Offsets; der Restorepfad kopiert sie zurück und schreibt Map-ID sowie Layerindex jeweils mit auf 16 Bit verbreitertem Null-Highbyte in ihre Livefelder. Diese Bytezuordnung ist quellbelegt. Die semantische Bedeutung aller 9 Actor-/Scene-Sonderbytes und der drei zusätzlichen Zustandsbytes ist nicht vollständig geklärt.


### Session-Setup-Reset: konkrete Caller und Branch-Gates

Im gepinnten Quellstand sind zwei direkte Caller von `$83:ADCA` belegt:

- **Boot-/Begin-Session:** `Lufia2FieldBeginSessionSetup` (`$83:ACB7`) ruft `FieldResetScene` am Site `$83:ACC3` auf. Danach prüft es Direct-Page-Byte `$47.bit7`: bei Bit 7 = 0 setzt es Map-ID und Zielmap auf 2, Zielparameter 0, Destination-X 6 und Reload-Flag 1 und geht direkt in `PrepareSessionMap`; bei Bit 7 = 1 läuft es in `RunSessionSelection`.
- **Sessionauswahl/Fortsetzen:** `RunSessionSelection` ruft `FieldResetScene` am Site `$83:ACF5`, danach den Präsentations-/Field-Restore `$83:B062` am Site `$83:ACF9`. Im Fortgang entscheidet `WRAM $7E:0B51 & $80`: clear führt in `SelectSessionDestination`; set führt in `Lufia2FieldResumeSessionSetup`.

Damit ist der Scene-Reset als gemeinsamer Teil der Begin-/Selection-Session-Sequenzen belegt; Reset und Restore sind unmittelbar nacheinander, bevor die jeweilige Destination-/Resume-Verzweigung ausgeführt wird. `$83:B062` setzt PPU-/Field-Displayzustände zurück und baut Anzeigezustand wieder auf; der Inhaltssnapshot-Restore bleibt ein eigener Pfad aus Save-Record-Wiederherstellung.

**Nicht belegt:** fachliche Namen für DP `$47.bit7` und `$7E:0B51 & $80`, der vollständige externe Caller-/Title-Menüpfad für jede Kombination, sowie ob jede Sessionaufnahme „Continue“ oder ein anderer Übergang ist. Die Bits werden deshalb als Branch-Gates dokumentiert und nicht als benannte Spieloptionen interpretiert.

**Fundstellen:** `src/field/field_session_setup.c` (`$83:ACB7/$83:ACEF/$83:ACF5/$83:ACC3/$83:ACF9`), `field_scene_reset.c` (`$83:ADCA/$83:ADDF`), `field_restore.c` (`$83:B062`), `docs/FUNCTION_INDEX.md`. Diese Prüfung ist source-only und keine ROM-/Runtime-Validierung.


Der Boot-Handoff ist zusätzlich bis zum Sessioneinstieg verbunden: `Lufia2StartFieldSystem` (`$80:8281`) wechselt nach Bank `$83` und übergibt an `Lufia2FieldBeginSessionSetup` (`$83:ACB7`). Damit ist der Codepfad Boot-Handoff → Begin-Session → Scene-Reset quellbelegt. Die konkrete Auswahl zwischen neuem Start, geladenem Spiel und anderen Aufrufarten vor diesem Handoff bleibt anhand dieses Helpers allein offen.


## Aktueller-Pin-Abgleich der zentralen Resetpfade (2026-12-29)

Gezielt am verfügbaren Submodul `91041650eadc44c80801a24eca026ecf43689590` gegen `src/system/boot.c`, `src/field/field_scene_reset.c` und `src/system/save.c` geprüft:

- `$80:8000` setzt IRQ-/CPU-Zustand, Stack und Direct Page und übergibt an den Bootcontroller. Der Bootcontroller ruft Video-Setup, Runtime-Defaults, Saveprüfung und Sound-Signaturprüfung auf. Im passenden Signaturzweig folgen Startup-WRAM-Clear, erneute Runtime-Defaults, Startupbild, Soundinitialisierung und RNG-Seedroutine. Die konkrete Save-/Continue-Auswahl bleibt ein späterer Pfad.
- `$83:ADCA` ruft weiterhin in dieser Reihenfolge `$81:EC35`, `$82:9AA3`, `$83:ADDF` und `$83:A686` auf. `$83:ADDF` ruft vor dem Actor-/Szenenreset `$83:B062` auf. Die zentrale Reset-Orchestrierung aus dem frühen Bericht stimmt damit im aktuellen Quellstand überein.
- `Lufia2LoadGameFile` ruft nach erfolgreichem Headercheck zunächst `$8E:B993` und anschließend `$85:C60E` auf; `Lufia2SaveGameFile` ruft `$8E:BA0D`, `$85:C954` und danach den SRAM-Schreibpfad auf. Die Trennung von Field-Snapshot und gepacktem Save-State bleibt aktuell.
- Die benannten Reset-, Save-/Load-, Recovery- und Ancient-Cave-Funktionen existieren im aktuellen Submodul weiterhin. Diese Existenzprüfung bestätigt nicht jede frühere Detailaussage bytegenau; dafür bleiben die direkt beschriebenen aktuellen Quellpfade maßgeblich.

**Beleggrenze:** Das ist eine gezielte Gegenprüfung am aktuellen Pin, kein Vergleich mit der nicht mehr lokal verfügbaren alten Quellrevision und keine erneute ROM-Differential- oder Laufzeitprüfung. Der lokale Checkout enthält keine USA-ROM/gamedata-Payload.

## Niederlage außerhalb der Ahnenhöhle: Kampfresultat bis Session-Setup

Am aktuellen Decomp-Pin 91041650eadc44c80801a24eca026ecf43689590 wurden src/battle/battle_outcome.c, src/field/field_battle_transition.c und src/field/field_session_setup.c bis zum Sessioneinstieg verbunden:

1. $85:93B7 (Lufia2BattleCheckOutcome) prüft vier Party- und sechs Enemyrecord-Slots. Bei nichtnullen Records entscheidet in diesem Zweig das Statusbit $04. Die Routine schreibt Ergebnis 0, wenn kein Enemyrecord mehr als aktiv erkannt wird, oder Ergebnis 1, wenn Enemy noch vorhanden sind und kein Partyrecord ohne das Bit gefunden wurde. Beim Party-Niederlagezweig werden danach Statusbytes der vier Partyrecordslots gelöscht.
2. $83:83EB prüft das Ergebnisbyte. Ergebnis 1 auf Map $F0 oder $F1 führt zu $84:8B9C (Lufia2AncientCaveDefeat). Ergebnis 1 auf anderen Maps setzt Stack $1FFF und übergibt an $83:ACEF (Lufia2FieldSelectSessionSetup).
3. Ergebnis ungleich 1 folgt dem normalen visuellen Feldrückkehrpfad; bei Battle-Source ungleich $FF ruft er zusätzlich den Feld-Transition-Helper auf, danach den Punkt-Eventstart $80:E722.

Grenze: Der statische Pfad benennt weder den UI-Text noch eine vollständige Game-Over-, Continue-, Wiederbelebungs- oder HP-/MP-Wiederherstellungsregel. $83:ACEF ist nur als Session-Setup-Einstieg bestätigt. Keine Original-ROM-Laufzeitbeobachtung dieses Niederlagepfads.


## Session-Steuerbyte $7E:0B51: bekannte Caller und Mehrfachnutzung

Prüfung der direkten Referenzen am Decomp-Pin 91041650eadc44c80801a24eca026ecf43689590 zeigt, dass $7E:0B51 nicht allein aus dem Kampfresultat interpretiert werden darf:

- Lufia2FieldSelectSessionSetup testet in RunSessionSelection Maske $80 (Bit 7): klar führt zur Destination-Auswahl, gesetzt zu ResumeSessionSetup. SelectSessionDestination testet zusätzlich Maske $02 (Bit 1) und wählt abhängig davon Map 0x68 oder Map 0x03.
- Lufia2SaveRunMenuActions ($82:E9D5) schreibt nach erfolgreicher Slotbestätigung den aktuellen WRAM_MENU_LIST_INDEX nach $7E:0B51 ($82:EA11).
- Lufia2SaveRunSlotActions ($82:EA3B) löscht $7E:0B51 in einem eigenen Slotpfad ($82:EA8D). Ein anderer Save-Action-Zweig testet Maske $80 und verändert danach SRAM-Flags; der Wert wird dabei nicht als dauerhafte Storybedeutung benannt.
- BattleResults ($81:D9E1) gate't die Belohnungsskalierung mit A & $03 != 0 und liest dazwischen Maske $02 ohne nachfolgenden Branch; AlternateDisplay testet Maske $02 zur Aktualisierung von SRAM-Flags. BattleCheckOutcome und FieldBattleTransition schreiben dieses Byte nicht direkt.

Damit sind konkrete Nutzer und Schreibstellen belegt, aber keine globale Bedeutung der Bits. Insbesondere belegt das Ergebnis-1-Handoff an $83:ACEF nicht, dass der Kampf selbst Bit 7 setzt oder dass der Sessionzweig sicher Game Over darstellt. Ob ein übergeordneter Caller das Byte vor diesem Handoff setzt, bleibt offen.


### Direkte Session-Handoffs ohne B51-Store

Der aktuelle Callerabgleich umfasst die unmittelbaren Handoffs an $83:ACEF aus dem Textkommando RESTART_FIELD ($80), dem World-Encounter-Ergebnis 1 ($86), dem Feld-Menü-Rückkehrpfad ($83) und dem normalen Kampf-Niederlagezweig ($83). Diese Handoff-Blöcke setzen den Stack/Bankzustand, schreiben aber selbst kein $7E:0B51. Daraus folgt nur, dass die unmittelbaren Übergabeblöcke das Byte nicht direkt setzen; frühere Kindaufrufe bzw. der Zustand vor dem Handoff und die Laufzeitwerte bleiben gesondert offen.

## Story-Actor-Persistenz, Map-Restore und Kapazitäten

Am Decomp-Pin `91041650eadc44c80801a24eca026ecf43689590` wurden `field_scene_reset.c`, `field_session_setup.c`, `text_party_commands.c` und `system/wram.h` gezielt verbunden:

- `SceneReadSavedActors` liest aus Bank `$87:$8000` 64 Datensätze zu je vier Bytes in getrennte WRAM-Arrays: Actor-ID, Zustand, Map-ID und Record-Byte. `$FF` kennzeichnet einen leeren ID-Eintrag; für diesen Eintrag werden die drei übrigen Felder beim Lesen nicht überschrieben.
- `InstallSessionActors` läuft die gewöhnlichen gespeicherten Indizes 62 bis 0 rückwärts durch. Für belegte Records prüft es die gespeicherte Map-ID gegen die aktuelle Map; bei Gleichheit stellt es Actor-Identität und Recorddaten wieder her. Index 63 wird über einen gesonderten Reserved-Actor-Pfad behandelt: dessen Map-ID liegt bei `$7E:089D`, die Wiederherstellung erfolgt über `$8E:BC99` und `Lufia2FieldRestoreReservedActor`.
- Der Story-Textbefehl `SET_OBJECT_LOCATION` (`$80:B2B1`) liest eine Actor-ID, adressiert den zugehörigen Saved-Actor-Eintrag, und prüft, ob der Actor auf der aktuellen Map steht. In diesem Fall findet er die Live-Actor-Instanz, setzt Bit `$04` im Actor-State und ruft `Lufia2ActorClearMapOccupancy` auf. Danach schreibt der Befehl die neue gespeicherte Map-ID und das Record-Byte. Die genaue Semantik von State-Bit `$04` und des Record-Bytes ist aus diesem Pfad allein nicht bestimmt.
- WRAM reserviert 40 Live-Actor-Slots (`WRAM_ACTOR_ID_COUNT`), fünf Scene-Party-IDs/Follow-Slots und getrennte Saved-Actor-Arrays. Das sind unterschiedliche Pools: 40 ist die Runtime-Poolgröße, keine belegte Maximalzahl sichtbarer NPCs pro Map; 64 ist die Anzahl eingelesener Saved-Actor-Einträge einschließlich des separat behandelten Reserved-Slots.
- Die fünf Scene-Party-Slots sind ebenfalls kein NPC-Kapazitätsmaß: Menü- und Battle-Party besitzen vier normale Mitglieder; der Battle-Capsule-Pointer ist separat. Diese Grenzen stammen aus separaten Quellpfaden.

**Belegt:** Tabellenbreiten/Indizes, Mapvergleich und Restore-/Schreibreihenfolge im Decomp-Quelltext sowie WRAM-Kapazitätskonstanten. **Offen:** Nutzdaten der Saved-Actor-Tabelle in der exakten USA-ROM, die Bedeutung aller State-/Record-Bytes, genaue Slot-Allocator-Semantik und tatsächlich gleichzeitig sichtbare Actorzahl pro Map. Keine Laufzeitbeobachtung.

### Korrektur: `$80:BEAF` ist der Map-Text-Runner

Die vorher offene Zuordnung des Session-Aufrufs ist jetzt anhand von `FUNCTION_INDEX.md` und `field/scene_bootstrap.c` geklärt: `$80:BEAF` ist `Lufia2SceneRunMapText`, kein Actor-Slot-Allocator. Er berechnet für die aktuelle Map den 8-Byte-Eintrag in der Tabelle ab `$87:8010`, liest daraus einen relativen Scriptpointer (Offset +3) und die Scriptbank (Offset +5), richtet die Scene-Record-Basis ein und ruft anschließend den Text-/Event-Enginepfad `$80:9CB8` auf. Die Routine setzt davor den Zählerwert 8 in den Scene-Text-Kontext und löscht danach Textzustand/-kontrolle. Die Bedeutung der einzelnen Recordbytes und der bedingten Scriptinhalte ist ohne ROM-Payload nicht bestimmt.

Damit lautet die Sessionreihenfolge in `InstallSessionActors`: mapbezogener Text-/Eventpfad `$80:BEAF`, danach `$83:B5AD`, dann gespeicherte Actorrecords 62 bis 0; der Reserved Actor läuft separat. Map-Text kann also vor dem Restore der Saved-Actor-Einträge ausgeführt werden. Welche konkreten Maps dort Actors bewegen/platzieren oder Storyzustand ändern, bleibt ohne die tatsächlichen Tabellen-/Scriptdaten offen.

Zusätzlicher Slotbefund: `Lufia2TextFindFreeActorSlot` (`$80:C1C3`) sucht den ersten Sprite-Slot mit ID `$FF` in einem 40-Einträge-Array, schreibt seinen Index nach DP `$A7` und ruft danach Party-Offset-Vorbereitung auf. Bei vollem Array kehrt der Helper mit Carry gesetzt zurück. Das belegt einen 40-Slot-Suchpfad, aber nicht, dass alle 40 Plätze normale sichtbare NPCs sind oder gleichzeitig genutzt werden.

**Prüfung:** Quellpfade `scene_bootstrap.c`, `text_scene_setup.c`, `field_session_setup.c`, WRAM-Konstanten und Funktionsindex am Decomp-Pin. Keine ROM- oder Laufzeitprüfung.


### Party- und NPC-Slots: belegte Grenzen, keine NPC-Höchstzahl

Der Actor-/Partycode enthält mehrere unterschiedliche Slotbereiche. Sie dürfen nicht zu einer einzigen Kapazitätszahl zusammengezogen werden:

- `WRAM_ACTOR_ID`, `WRAM_ACTOR_STATE`, Sprite-/Positions- und weitere Szenenfelder sind als Arrays mit je 40 Einträgen definiert. `Lufia2ActorResetSceneSlots` initialisiert sie mit Index 39 abwärts; `Lufia2ActorRebuildSceneState` durchläuft ebenfalls 39 bis 0 und bearbeitet Slots mit zugewiesenem Sprite (Spritewerte `$FE` und `$FF` gelten in diesem Pfad als nicht belegt).
- `Lufia2FieldRebuildPartyActors` prüft zunächst die Party-Spritefelder 5 bis 0 und läuft anschließend über Party-ID-Positionen 0 bis 5. Die Routine kann also bis zu sechs Feldparty-Positionen abarbeiten; sie beendet die Schleife bei einem inaktiven/negativen ID-Wert sowie bei gesetztem Single-Actor-Modus oder versteckter Party-Spritebedingung. Das ist eine Feld-Actor-Implementierung, kein Beleg für sechs gleichzeitig aktive Kampfmitglieder.
- `Lufia2ActorSpawn` sucht freie Einträge im 32-Byte-`WRAM_OBJECT_STATE`-Array (Index 0 bis 31; freier Zustand anhand Bit `$80`) und initialisiert dort einen sekundären Actor-/Objekt-Scriptpfad. Diese Spawn-Grenze ist separat von den 40er Szenenarrays definiert; sie kann ohne vollständige Slot-/Calleranalyse nicht als zusätzliche Kapazität zu den 40 addiert werden.

**Gesichert:** 40 Einträge in den zentralen Szenen-/Actorarrays, eine Party-Szenenschleife für Positionen 0–5 und ein Objekt-Spawnscan über 32 Zustandsbytes.

**Weiter offen:** höchste Zahl gleichzeitig sichtbarer, nicht zur Party gehörender NPCs, weil verfügbare Plätze von Party-Actors, Sonder-/Reserved-Actors, Objektspawn, Spriteverfügbarkeit und konkreten Kartenrecords abhängen. Die Zahlen oben beschreiben Array-/Loopgrenzen, nicht die tatsächliche Belegung einer Karte. Für den sichtbaren NPC-Maximalwert braucht es konkrete Map-/Objektpayload und eine belegte Laufzeitszene.

**Fundstellen am Decomp-Pin** `91041650eadc44c80801a24eca026ecf43689590`: `src/actor/actor_scene_rebuild.c` (40er Reset-/Rebuildschleife), `src/actor/party_scene.c` (Partypositionen 5..0 und 0..5), `src/actor/actor_slots.c` (32er `WRAM_OBJECT_STATE` Spawnscan), `src/system/wram.h` (Arraygrößen).

### Flag-Aufrufer: Sessionstart, Laden und Kartenreload

Die aufrufenden Codepfade schärfen die Resetgrenzen weiter:

- `$83:ACB7` (`Lufia2FieldBeginSessionSetup`) ruft `$83:ADCA` (`Lufia2FieldResetScene`) auf. `$83:ACF5` (`RunSessionSelection`) ruft denselben Reset ebenfalls auf. Damit ist der Szenenreset in zwei Session-Setup-Zweigen belegt; aus diesen Subroutinen allein folgt noch nicht, dass jeder normale Kartenübergang ihn nimmt.
- `$83:ADCA` ruft `$83:ADDF` als dritten Resetbaustein; `$83:ADDF` ruft `$83:B062` zur Feldpuffer-Wiederherstellung und führt anschließend die selektive Nullung von `SceneClearActorState` aus.
- `$83:AD23` (`Lufia2FieldResumeSessionSetup`) ruft `$80:E844` zur Map-Eventinitialisierung auf. Der Mapheaderpfad `$83:B659` ruft denselben `$80:E844`-Einstieg auf. `Lufia2FieldInitializeMapEvents` löscht dabei seine 32 Eventrecord-Slots ab `$7F:D466` und lädt die Skriptbasis; das ist ein mapbezogener Reset und nicht die Nullung des allgemeinen Textflagbereichs `$7E:077E`.
- Save: `$80:90C9` (`Lufia2SaveGameFile`) ruft `$8E:BA0D` (`Lufia2CaptureFieldSaveState`) auf und danach `$85:C954` für den Save-State-Packer. Load: `$80:9099` prüft den geladenen Buffermarker; im gültigen Zweig ruft es `$8E:B993` (`Lufia2RestoreSavedFieldState`) und `$85:C60E` (`Lufia2SaveRestoreState`) auf. Der Laufzeit-Feldsnapshot wird damit im Datei-Save-/Load-Pfad vor bzw. nach dem Save-Recordpacken übertragen.
- Der Textopcode `$AA` ist als Löschroutine belegt, aber seine konkreten Textscript-Aufrufer bleiben datenabhängig und sind ohne lokales Textpayload offen.

**Präzise Restlücke:** Aufrufstellen von Szenenreset und Field-Snapshot sind jetzt im Quellcode verbunden. Noch offen bleiben die tatsächliche Titelauswahl-/Continue-Verzweigung bis zu diesen Funktionen, die Datenoperanden hinter `$AA` sowie der vollständige Vergleich aller Kartenübergangsvarianten.

Fundstellen: `src/field/field_session_setup.c` (`Lufia2FieldBeginSessionSetup`, `Lufia2FieldResumeSessionSetup`, `RunSessionSelection`); `src/field/field_scene_reset.c`; `src/field/field_map_load.c`; `src/field/field_event_script.c` (`Lufia2FieldInitializeMapEvents`); `src/system/save.c` (`Lufia2SaveGameFile`, `Lufia2LoadGameFile`); `src/system/field_save_state.c`.


## RNG-Seeding im Boot-/Resetpfad

Lufia2RunBootSequence ($80:8035) ruft $80:82E7 nur im Zweig mit passender Sound-Signatur auf. In diesem Zweig setzt er direkt zuvor $7E:0558 auf den festen Bytewert $96. Der andere Zweig führt Sound-Reset-Aufrufe aus, seeding aber in dieser Routine nicht erneut aus. $80:8000 setzt CPU-/Hardwarezustand und übergibt an den Bootcontroller; es setzt selbst keinen Seed. Damit ist $96 als initialer Codewert belegt, nicht eine zeitbasierte Entropiequelle. Reset-/Warmstart-RAM-Erhalt und welcher Signature-Zweig im jeweiligen echten Startfall aktiv ist, bleiben ohne Laufzeitbeleg offen.

Spielstand-Codec ist ein eigener Seedpfad: Schreiben erzeugt einen Slotseed über RandomScale($70); Lesen nimmt Slotoffset 1. Beide seeden vor 2044 Nutzdatenziehungen neu. Das belegt keine Wiederherstellung des Zufallszustands von vor dem Speichern. Details und Byteformeln stehen in rng.md und menus-and-save.md.
