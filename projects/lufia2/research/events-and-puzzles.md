# Ereignisse, Quests und Rätsel: technische Grundlagen

## Geltungsbereich

Dieses Dokument beschreibt die allgemeine Ereignis- und Skriptmaschine der US-Referenz. Es ist **noch kein vollständiger Katalog konkreter Quests oder Rätsellösungen**. Dafür müssen die zugehörigen Karten-, Szenen- und Bedingungsdaten einzeln mit den Skripten verknüpft werden. Keine hier nicht belegte Rätselregel wird ergänzt.

Referenzstand: `Lufia2Decomp` `91041650eadc44c80801a24eca026ecf43689590`. Die genannten Funktionen sind im Referenzindex als `verified` ausgewiesen. Das bedeutet, dass die Maintainer sie differenziell gegen die unterstützte US-ROM geprüft haben; dieser Auftrag hat diese Differentialprüfung nicht wiederholt. Die ROM wurde in diesem Schritt nicht gestartet.

## Ablauf vom Kartenladen zum Ereignis

### Kartenskripte initialisieren

Beim Laden des Kartenkopfs ruft der rekonstruierte Ablauf `$80:E844` `Lufia2FieldInitializeMapEvents` auf (`src/field/field_map_load.c`, über `Lufia2FieldLoadMapHeader`). Die Routine:

1. löscht 32 Ereignis-Aufzeichnungsfelder zu je vier Bytes ab `$7F:D466`;
2. liest einen Kartenparameter anhand der Karten-ID aus der Tabelle ab `$91:B8B5` und legt ihn bei `$7F:D1A0` ab;
3. liest den Skriptoffset und die Bank aus den Tabellen ab `$8F:8000` und `$8F:8002`;
4. wandelt einen normalen Eintrag in einen 24-Bit-Zeiger im LoROM-Fenster ab `$8000` um. Der Sentinel `$FFFF` setzt die Basis auf null.

Dies ist eine **Karten-Skriptinitialisierung**, keine nachgewiesene Komplettlöschung sämtlicher Ereigniszustände.

Die ROM-Tabelle wurde stichprobenartig mit der bereitgestellten USA-Fassung abgeglichen: Kartenindex 5 hat den Offset `$02D6`, Bankzusatz `$00` und wird daher als Skriptbasis `$8F:82D6` geladen. Die Tabelle bestätigt die 3-Byte-Eintragsform; Karten mit `$FFFF` haben keinen Karten-Eventblock. Der konkrete Ortsname von Kartenindex 5 ist hier absichtlich noch nicht zugeordnet.

Die Header-Zeigertabelle ab `$CF:FCBC` wurde als unabhängige Kartenindex-Grenze herangezogen: Die USA-ROM hat dort 242 zusammenhängende gültige Kartenköpfe (IDs 0–241); ID 242 ist kein gültiger Kartenkopf. Für genau diesen Indexbereich ergibt die lokale Tabellenprüfung 146 Karten mit einem Eventblock und 825 Schlüssel-/Skriptverweisen in den Ereignislisten. Die Listenenden und Zeiger waren bei dieser Prüfung strukturell gültig. Das ist ein Bestandszähler, keine Questzuordnung; die Einzellisten und Originaldaten werden nicht ins Projekt kopiert.

### Auslöser finden

- `Lufia2FieldStartEventAtProbe` (`$80:E7FA`) sucht zunächst einen Punkt-Eintrag. Für diesen Aufruf setzt es den Datensatzabstand auf 3 Bytes. `Lufia2FieldFindPointRecord` (`$83:B851`) durchläuft die Liste ab `$7E:F000` bis zum Endmarker `$FF`; X und Y müssen exakt übereinstimmen. Die Suchroutine nimmt den Abstand vom Aufrufer entgegen, daher gilt der Abstand 3 nicht automatisch für andere Suchlisten.
- Bei einem Treffer wird `Lufia2FieldStartEvent` (`$80:E722`) aufgerufen.
- Der Ereignisstart sucht einen passenden Eintrag in der Karten-Ereignisliste und verwendet einen nicht belegten Skriptplatz. Er setzt dessen Timerbyte auf `$81` (armed-Bit plus Zähler 1), speichert Skriptposition und -bank sowie weitere platzbezogene Werte. Der Code scannt Slots 0–7; findet er keinen freien Slot, setzt er X ausdrücklich zurück auf 0 und führt die Initialisierung dort fort. Damit ist der Slot-0-Ersatzpfad quellseitig belegt; ob/wo Spieldaten einen Start bei acht belegten Slots auslösen, bleibt ohne konkrete Eventdaten offen. Ohne passenden Listenschlüssel wird kein Slot initialisiert.
- Eine getrennte Suchroutine, `Lufia2FieldFindRectangleRecord` (`$83:B882`), prüft X und Y innerhalb der beiden Grenzen einschließlich Rand. Der konkrete Zusammenhang dieser Rechteckdatensätze mit einzelnen Rätselarten ist noch nicht vollständig kartiert.
- Szenen-/Dialogsteuerung ist ein eigener Pfad: `Lufia2SceneScriptFindRecord` (`$80:C12E`) sucht einen angeforderten Kennwert in einer terminatorbeendeten Liste und liest den zugehörigen relativen Skriptoffset. Dialogdatensätze und Kartenereignisse dürfen daher nicht ungeprüft als dasselbe Datenformat behandelt werden.

### Aufrufer-Kontext und Trigger-ID auseinanderhalten

Für die spätere Zuordnung von Kartenrätseln müssen zwei verschiedene Werte protokolliert werden: `X` wählt den Listenbereich im Karten-Eventblock; `Y / 2` wählt innerhalb dieser Liste den Skripteintrag. Bei Punktabfragen kommt die Trigger-ID aus Byte 0 des gefundenen Punktdatensatzes. `Lufia2FieldStartEventAtProbe` setzt für die Punktsuche vorübergehend den Datensatzabstand auf 3, stellt danach das ursprüngliche `Y` wieder her und verwendet genau dieses als Eventlisten-Kontext. Das ursprüngliche `X` ist dabei der Startbereich der Punktdatensatzsuche, nicht der Eventlisten-Kontext.

Belegte feste Startwerte aus den Aufrufern:

| Aufruferpfad | Werte vor der Eventsuche | Effektiver Listen-Kontext | Schlüssel bzw. Herkunft |
|---|---|---:|---|
| Kartenkopf laden (`field_map_load.c`, nach `$80:E844`) | `X=0`, `Y=$1E` | `$00` | `$0F` (Kartenstart-Ereignis) |
| Objekt-/Akteurereignis am Spieler (`Lufia2FieldStartObjectEvent`, `field_object_graphics.c`) | `X=0`, `Y=$1C` | `$00` | `$0E` |
| Objekt-VM-Anführerereignis (`ObjectStartLeaderEvent` → `ObjectStartHeaderEvent`, `actor/object_vm.c`) | `X=0`, `Y=$12` | `$00` | `$09` |
| Anführerinteraktion mit Akteur (`field_leader_interaction.c`) | Akteurdatensatz wird gefunden; danach `X=2`, `Y=2×Datensatzbyte0` | `$02` | Byte 0 des gefundenen Akteurdatensatzes |
| Zellaktion vor der Punktabfrage (`Lufia2FieldHandleFacingCellAction`) | zuerst `X=0`, `Y=$0E`; danach Punktabfrage mit Listenstart `$1C`, ursprünglichem `Y=4` | `$00`, danach `$04` | zuerst `$07`, danach Byte 0 des gefundenen Punktdatensatzes |
| Objektinteraktion vor dem Spieler (`Lufia2ObjectStartInteractionEvent`) | Punktabfrage ab `$2A`, ursprüngliches `Y=$0E` | `$0E` | Byte 0 des gefundenen Punktdatensatzes |
| Objekt-/Kollisionsabfrage (`ObjectWakeOrApplyRecord`, `object_vm.c`) | Punktabfrage ab `$1A`, ursprüngliches `Y=8` | `$08` | Byte 0 des gefundenen Punktdatensatzes; anschließend ein separater Header-Eintrag mit `X=0`, `Y=$10` |
| Benutzter Gegenstand (`field_selected_item_action.c`) | `X=0`, `Y=$16` | `$00` | `$0B` |
| Rückkehr aus dem Kampf (`field_battle_transition.c`) | `X=0`, `Y=$0C` | `$00` | `$06` |
| Aktions-/Schrittprobe (`field_probe_dispatchers.c`) | `X=0`, `Y=2` | `$00` | `$01` |
| Ausstehendes Feldereignis (`field_triggers.c`) | `X=0`, `Y=0` | `$00` | `$00` |

Diese Tabelle beschreibt Aufrufverträge, noch keine Spielbedeutung der jeweiligen IDs. Für variable Skript- und Szenenaufrufe müssen die übergebenen Registerwerte weiter bis zu ihrem Ursprung verfolgt werden.

### VM, Ausführung und Warten

- Der Opcode-Index adressiert eine Dispatch-Tabelle ab `$80:E5A4`. Der Event-Interpreter läuft über `Lufia2FieldRunEventScript` (`$80:CC35`).
- Ein unbedingter Sprung addiert einen 16-Bit-Operand zur Skriptbasis. `Lufia2EventNextByte` (`$80:E8B9`) bewegt den Zeiger über LoROM-Bankfenster weiter; `Lufia2EventNextWord` liest Operanden Little-Endian.
- `Lufia2EventFindList` (`$80:E78D`) zeigt die Verweisform der Kartenevents: Für den vom Aufrufer gelieferten Kontext `X` wird ab `Skriptbasis + X` ein relativer 16-Bit-Zeiger zur Liste gelesen. Die Liste besteht aus Einträgen `{Schlüsselbyte, relativer 16-Bit-Skriptzeiger}` und endet mit Schlüssel `$FF`. Der Vergleichsschlüssel kommt aus `Y / 2`; beim Treffer wird der relative Zeiger zur Skriptbasis addiert und als Start des Eventskripts gespeichert.
- Damit sind Kontext und Schlüssel getrennte Größen. Der Aufrufpfad der Objektinteraktion übergibt beispielsweise den Kontext über `$83:EC4F` und die gefundene Trigger-ID als Schlüssel; Positionsereignisse und andere Startpfade verwenden eigene Kontext-/Schlüsselwerte. Eine Questkarte muss beide Werte aus ihrem konkreten Aufrufer und ihrem ROM-Datensatz zusammenführen.
- Es gibt acht Timer-/Skriptplätze bei `$7F:D18C`. Bit 7 kennzeichnet einen aktiven Timer, die unteren sieben Bits zählen Frames. Beim Timerlauf wird ein aktiver Zähler dekrementiert; erreicht er 0, wird der gespeicherte Skriptzeiger wieder aufgenommen. Ein aktives `$80` wird zu `$7F` und dadurch entwaffnet.
- Der Interpreter hat eine Arbeitsgrenze von 4096 Zähleinheiten pro Lauf. Schwerere Bild-/Objekt-/Scrolloperationen belasten dieses Budget mit zusätzlichen 63 oder 255 Einheiten. Das ist keine allgemeine Zusage, dass 4096 gleichartige Befehle in jedem Tick ausgeführt werden.
- Aufrufe und Rückgaben speichern den Zustand der lokalen Variablen und Bedingungen in Ereignis-Aufzeichnungsfeldern. Die genaue Interaktion mit verschachtelten Slots und Grenzfällen wird separat weiter geprüft.

## Zustand, mit dem Quests und Rätsel gebaut werden

| Zustandsart | Belegter Mechanismus | Bedeutung für die weitere Analyse |
|---|---|---|
| Skriptflags | `$7F:D100`, bitweise adressiert; Befehle zum Setzen/Löschen und Verzweigen bei Flag/kein Flag | Kandidat für Story-Fortschritt, dauerhafte Schalter und einmalige Questabschnitte. Welche Nummer wofür steht, muss pro Skript ermittelt werden. |
| Globale Ereignisvariablen | `$7F:D074`; Operanden `$A0–$BF` greifen auf Ereignisvariablen zu | Zähler und temporärer Questzustand sind möglich; Zuordnung und Lebensdauer sind offen. |
| Slotvariablen | `$7F:D15C`, vier Variablen pro Slot, Speicherstride 8 zwischen Variablen | Argumente und lokale Skriptwerte. Operanden `$FB–$FF` besitzen kontextabhängige Sonderbehandlung. |
| Ergebnis einer Bedingung | `$7F:D19A`; Bit 7 wird als wahr/falsch gespeichert, zusätzlich ist ein Operandbyte vorhanden | Bedingungen können ein Ergebnis merken, verzweigen oder es mit einem Flag vergleichen. |
| Skriptplätze und Zeiger | Timer `$7F:D18C`, Zeiger `$7F:D134`, Bits `$7F:D14C`, Slotpositionen `$7F:D17C/$7F:D184` | Mehrere Ereignisse können zeitlich überlappend laufen; Folgen und Konkurrenz müssen je Karte geprüft werden. |
| Räumpunkte/Koordinaten | 64 X-/Y-Punkte und Kopien bei `$7F:D1A3`, `$7F:D1E3`, `$7F:D223`, `$7F:D263` | Rätsel können mit benannten Punkten statt fest kodierter einzelner Koordinate arbeiten. Der konkrete Operandvertrag ist noch nicht vollständig beschrieben. |
| Kartenobjekte und Zellen | Befehle prüfen/verändern Objektbits, Kartenobjekte, Zellwerte, Zellenmasken und Positionen | Deckt technische Bausteine für Schalter, verschiebbare Blöcke, Türen und Bodenbedingungen ab; konkrete Rätsel müssen über die jeweiligen Kartendaten zugeordnet werden. |

## Bereits nachgewiesene Bedingungs- und Aktionsfamilien

Der Opcode-Index und die Handler in `field_event_conditions.c`, `field_event_objects.c`, `field_event_actors.c` und `field_event_script.c` belegen folgende Familien:

- Sprünge nach Skriptflag sowie Setzen und Löschen von Skriptflags.
- Vergleiche von Variablen mit anderen Variablen oder Konstanten: gleich, ungleich, größer, kleiner, mindestens und höchstens.
- Tests auf Spielerposition und Zellen-/Tilebits, unter anderem Masken `$09`, `$08` und `$01`; außerdem Vergleich von Positionen und Tilegleichheit.
- Bedingungen über Objekte bzw. Objektzustände in einem Bereich und über den Spieler in einem Bereich.
- Reaktion auf Spieleraktionen/Richtung und auf beanspruchte Interaktionsobjekte.
- Objektzustand setzen/löschen, Objekt an einer Position platzieren und Kartenobjekte in vier Richtungen verschieben.
- Figuren setzen, bewegen, verstecken/anzeigen und auf deren Bewegung warten.
- Warten, parallele Skripte starten, Skriptunterprogramme aufrufen/zurückkehren, Kamera/Layer bewegen und Kartenübergänge auslösen.

Das Vorhandensein eines Opcodes beweist noch nicht, dass ein bestimmter Ort ihn verwendet. Ebenso ist die vollständige Kombinationslogik jeder Bedingungsliste noch offen. Die konkrete Rätselregel entsteht erst aus Auslöser + Bedingung + Folge im jeweiligen Kartenskript.


### Zwei Eventscript-Dispatchtabellen und Storyfigurenkommando `$35`

Die Zahl eines Opcodes ist nur innerhalb ihrer jeweiligen Dispatchmaschine eindeutig:

- **Text-/Storyscript:** Der lokale Textloop verwendet Scriptpointer `$7E:09B7`, Scriptbank `$7E:09B9` und die Dispatch-Tabelle ab `$80:CA14` (`text/text_internal.h`, `text/text_engine.c`). Der externe Lufia-Forge-Symbolindex ordnet diesem Dispatcher Kommando `$35` bei `$80:B2B1` zu. Im lokalen Quellcode ist `$80:B2B1` als `SET_OBJECT_LOCATION` implementiert (`text/text_party_commands.c`).
- **Feld-Eventslot-VM:** Die separat rekonstruierte Slotmaschine liest ihre Zeiger aus `$7F:D197` und dispatcht über `$80:E5A4` (`field/event_script_internal.h`, `field/field_event_script.c`). In dieser Tabelle ist Opcode `$35` der Vergleich einer Variablen mit einer anderen Variablen und ein bedingter Sprung.

Das sind zwei unterschiedliche Scriptpointer- und Dispatchpfade; deshalb widersprechen sich ihre gleich nummerierten Opcodes nicht.

Der lokal belegte Text-/Storyscript-Handler `SetObjectLocation` liest drei Bytes: Storyactor-ID, Ziel-Map und Ziel-Start. Er berechnet den Index als `ID - $10`, vergleicht den gespeicherten Mapwert bei `$085E + Index` mit der aktuellen Map und setzt bei Übereinstimmung Bitmaske `$04` im Actorzustand sowie ruft `ActorClearMapOccupancy` auf. Danach schreibt er Ziel-Map nach `$085E + Index` und Startnummer nach `$089E + Index`. Direkt belegt sind damit Zustandsänderung und sofortiges Entfernen aus der aktuellen Map, wenn der Actor dort steht. Das Map-Setup verbindet den Rückweg: In `field_session_setup.c` durchläuft `InstallSessionActors` die 64 gespeicherten Storyactor-Slots, verwirft `$FF`-Einträge, vergleicht `$085E + Index` mit der aktuellen Map und richtet Treffer als Actors ein. Dabei werden Identität/Sprite wiederhergestellt und der gespeicherte Start bei `$089E + Index` verwendet. Der Eventhandler schreibt genau Map und Start, die dieser spätere Mapsetup liest. Damit ist der allgemeine Versetz-/Wiedererscheinenspfad quellseitig geschlossen; die konkrete Existenz/ID von Arek bleibt ROMdatenfrage.


### Dialog-/Textskripte als zweite Questebene

Questfortschritt läuft nicht nur über die Feld-Event-VM. Die Textmaschine hat eigene bedingte Befehle und Partyaktionen:

- Textopcode `$15` springt, wenn ein Eventflag gesetzt ist; `$1A/$1B` setzen bzw. löschen Eventflags. `Lufia2TextTestFlag` (`src/text/text_engine.c`, `$80:BE1E`) liest dafür den allgemeinen Eventflagbereich ab `$7E:077E`.
- Das ist ein anderer Speicherbereich als die vier Eventskriptflags bei `$7F:D100–$7F:D103`, die im Feldskript-VM-Dokument beschrieben werden. Beim Questmapping müssen beide Nummernräume getrennt erfasst und ihre Übertragungen verfolgt werden.
- Textbedingungen und Partybefehle können Itembesitz/-anzahl, Gold und Kartenobjektbits prüfen. Befehle können Gegenstände entfernen, Zauber lernen, Gruppenmitglieder hinzufügen/entfernen, Werte verändern, Figuren sichtbar machen oder die Party heilen.
- Beispielquellen: `src/text/text_conditions.c` (`$80:A074`-Bedingungsauswertung), `src/text/text_party_commands.c` (`$80:A29C` Flagbranch, `$80:AC28` Itemanzahl, `$80:AE03` Gold, `$80:AE24` Objektbit, `$80:A4DD` Partyrestore) und der Text-Opcode-Dispatcher in `src/text/text_engine.c`.

Diese Ebene ist für Quests besonders wichtig: Eine Dialogauswahl oder ein Textkommando kann eine Questflag setzen, eine Waren-/Gegenstandsbedingung testen oder die Gruppe ändern, ohne dass derselbe Vorgang als Feld-Eventopcode erscheint. Konkrete Questketten benötigen deshalb die Verknüpfung von Kartenrecord, Szenenrecord, Textscript, beiden Flagbereichen und Spielbeobachtung.

## Was die bisher untersuchten Reset-Routinen wirklich tun

### Reset der Karten-Ereignisdaten

`Lufia2FieldResetMapEventState` (`$83:B581`, `src/field/field_event_reset.c`) bewirkt direkt:

- Nullen von 48 Bytes ab `$7F:D104`;
- Nullen aller 64 Einträge in den vier X-/Y-Punktarrays;
- zusätzliches Nullen von 32 Bytes ab `$7F:D114`, einem Bereich, der bereits in `$D104–$D133` liegt.

In dieser Routine wird `$7F:D100` (der Skriptflagbereich), der Timerbereich und das Skriptbasisfeld nicht direkt genullt. Der Aufrufer ist `Lufia2FieldInstallMap` (`$83:B53B`, `src/field/field_map_install.c`): Im Zweig, in dem Bit 0 von `WRAM_FIELD_MAP_FLAGS` gelöscht ist, wird `$83:B581` nach dem Laden/Installieren der Kartenattribute aufgerufen. Die genaue Bedeutung dieses Map-Flags und ob alle Arten von Szenen-/Kartenwechsel denselben Zweig durchlaufen, bleibt offen. Aus diesem selektiven Reset darf nicht gefolgert werden, dass ein Kartenwechsel alle Eventflags, Timer oder Objektzustände löscht.

### Andere Resets, noch offen

Für eine vollständige Rücksetzmatrix müssen Start eines neuen Spiels, Fortsetzen/Laden, Karten-/Szenenwechsel, Rast und Heilung, Kampfstart/-ende, Niederlage, Speicherpunkt, Ahnenhöhlen-Eintritt, Höhlen-Niederlage und Höhlen-Verlassen jeweils verfolgt werden. Die Ahnenhöhle besitzt bereits dokumentierte eigene Reset-/Eintrittsroutinen; sie sind kein Beleg für das Verhalten der restlichen Spielwelt.

## Nächste Arbeit an konkreten Quests und Rätseln

Für jede Karte und Questkette wird ein eigenes Ablaufblatt erstellt mit:

1. Ort, Kartennummer und auslösender Datensatz;
2. benötigten Questflags, Gegenständen, Gruppenmitgliedern oder vorherigen Ereignissen;
3. exakten Koordinaten-/Objekt-/Zellenbedingungen und ihrer Verknüpfung;
4. Branches für Erfolg, Fehlschlag, Wiederholung und bereits erledigten Zustand;
5. Änderungen an Flags, Variablen, Objekten, Gruppe, Inventar, Karte oder Folgeereignis;
6. Spielbeobachtung und Regionsvergleich, soweit verfügbar.

Die konkrete US-ROM wurde zuvor identifiziert und der Ressourcen-Decoder bestand den Vollständigkeitscheck. Kartenkopf- und Eventzeigertabellen wurden direkt gelesen; außerdem wurde ein kurzer Originalspielstart beobachtet. Dadurch sind Start und Texteingabe als Laufzeitpfad belegt, nicht aber Questlösungen oder Rätselmechaniken. Japan- und Deutschlandabweichungen bleiben offen.

### Laufzeitbeobachtung der USA-Fassung

- Umgebung: RetroArch 1.20.0 mit BSNES Mercury v0.94 Performance. Die offiziellen Debian-Pakete wurden nur nach `/tmp` entpackt; es gab keine Systeminstallation. Der Emulator lud die bereitgestellte USA-ROM direkt. Alle Save-/State-Pfade lagen unter `/tmp/lufia-runtime/`.
- Ablauf: Der Startbildschirm zeigte vier freie Speicherplätze. Die Auswahl von „Start“ begann einen frischen Durchlauf. Die erste Dialogszene zeigte Maxim und Tia in einem Innenraum; Tia begrüßte Maxim nach der Arbeit. Die Taste `x` (RetroArch-Tastaturbelegung für A) schaltete den Dialog weiter. `Return` wurde als Start verwendet.
- Reichweite: Bestätigt sind ROM-Laden, Speicherplatzauswahl, Start eines neuen Durchlaufs und Dialogfortschritt. Keine Questflagänderung, Rätsellösung, Resetfolge oder Speicherwiederherstellung wurde in diesem kurzen Lauf geprüft.
- Die CUA-Bridge meldet weiterhin `the gaas-browser node_repl sandbox cannot be disabled`. Die bestehende X11-Sitzung ließ sich als Ausweichweg aufnehmen und per XTest-Tastatureingabe steuern. Es wurden weder Emulator, ROM, Saves noch Screenshots in das Repository gelegt.

### Weiterer Originalspielablauf: Secret Skills Cave (USA, 2026-11-21)

#### Direkt beobachtet

- Der südliche Ausgang Elcids löst einen Dialog mit dem alten Mann aus: Er spricht den Spieler als „Od“ an und verspricht, die geheimen Kampftechniken für Dungeons zu zeigen. „Od“ ist der Name im isolierten Testspielstand, kein hier abgeleiteter Standardname.
- In der Secret Skills Cave beginnt der Unterricht. Der Alte erklärt, dass Gegner nur bei Spielerbewegung ziehen; manche Gegner seien doppelt so schnell und machten zwei Schritte pro Spielerschritt, und mehrere Gegner könnten den Spieler einkreisen. Der Hinweis, vor jeder Bewegung innezuhalten und zu planen, ist ausdrücklich Teil des Dialogs.
- Ein Red Jelly wurde im Feld angesprochen. Im Kampf zeigte die Befehlsauswahl Maxim/Od auf Level 1 mit HP 20 und MP 0. Ein normaler Angriff besiegte das Jelly in einem Treffer; die Ergebnisanzeige gab 2 EXP.
- In Raum 2 erklärt der Alte: Select zeigt Skills, Arrow wird ausgewählt und mit Y eingesetzt. Der Text sagt, ein Treffer lähme Gegner vorübergehend, Zusammenstoß mit einem gelähmten Gegner starte keinen Kampf und Skills würden nicht verbraucht. Der Lauf demonstrierte diese drei Arrow-Effekte an einem Gegner noch nicht; durch die Navigation begann stattdessen ein weiterer Red-Jelly-Kampf, der ebenfalls 2 EXP gab.
- Im Hubraum sagte der Alte, die eingestürzte Brücke könne über einen Schalter im hinteren Bereich wiederhergestellt werden. Der Schalter sei außer Reichweite; Skills könnten auch Umgebungsobjekte treffen. Nach Auswahl von Arrow und Einsatz mit Y wechselten der Schalterarm/die rote Markierung sichtbar die Seite und die Brücke fuhr aus. Damit sind Fernaktivierung und das unmittelbare Brückenergebnis am USA-Original beobachtet.
- Eine Bodenplatte vor der verschlossenen Nordtür wurde betreten; die Tür wechselte sichtbar von geschlossen zu offen. In einem ersten Screenshot nach dem Verlassen sah sie noch offen aus. Bei einem kontrollierten erneuten Versuch öffnete sie sich auf der Platte und war nach dem Schritt weg von der Platte im nächsten Screenshot wieder geschlossen. Damit ist der Schalter hier als kurzzeitig wirkend beobachtet; die genaue Verzögerung in Frames ist nicht gemessen.
- Im Raum mit der verschlossenen Nordtür wies der Alte auf eine verschiebbare Säule als Lösung hin. Laufen gegen die Säule allein bewegte sie nicht; sie ließ sich mit gleichzeitigem Aktionsknopf und Richtung schieben. Von der Südseite nach Norden auf die Bodenplatte geschoben, hielt die Säule den Durchgang offen, auch als der Spieler die Platte verließ. Der Spieler ging anschließend durch die Tür.
- Nach Abschluss dieser Vorführung gab der Alte den Reset-Zauber. Im Hauptmenü unter „Spell“ war „Reset“ mit Kosten 0 gelistet; die Select-Schnellwahl zeigte dagegen weiterhin „Arrow“. Nach Auswahl von „Reset“ und „Use“ wurde der Zauber ausgeführt: Maxim erschien an einem anderen Punkt desselben Höhlenabschnitts, die Säule stand wieder an der Ausgangsposition und die zuvor offene Tür war geschlossen. Die MP-Anzeige war vor und nach dem Einsatz 0/0. Die genaue Rückkehrkoordinate ist nicht bestimmt. In diesem Raum waren keine Gegner, daher ist ein Gegner-Reset nicht belegt.
- Nach dem Einsatz von Reset und erneutem Ansprechen zeigte der Alte die Dialogzeile „Good. Go upstairs now.“ Der genaue Auslöser dieser Zeile ist nicht isoliert. Im danach sichtbaren größeren Raum sind Nordtor, Ostausgang, Bodenmarkierungen und Säule noch nicht vollständig kartiert; die Säule wurde in diesem erneuten Durchlauf noch nicht auf eine Platte gesetzt.

#### Belegstatus und offene Fragen

- Status: **Im USA-Original beobachtet** für Tutorialdialoge, den einfachen Kampfablauf, den unmittelbaren Schalter-/Brückeneffekt, die bewegte Säule, das Halten einer Bodenplatte durch die Säule, das Passieren der Tür, das Schließen des Nordtors nach Verlassen der unbesetzten Platte und die Rücksetzung durch Reset. **Nur im Dialog beschrieben** für das Lähmen durch Arrow und das Vermeiden eines Kampfes durch Zusammenstoß mit einem gelähmten Gegner.
- Der erste Eintrittsversuch durch die geöffnete Tür führte zu einer Raum-/Kameraansicht, in der die Spielfigur zunächst nicht klar erkennbar war. Beim späteren Durchlauf mit der auf der Platte abgestellten Säule passierte Maxim die Tür sichtbar; Zielkarte und Skriptzuordnung bleiben offen.
- Beim weiteren Navigieren war die Brücke wieder geschlossen. Ob das durch einen Timer, ein erneutes Umschalten, Raumzustandsreset oder eine andere Eingabe verursacht wurde, ist offen.
- Für Reset sind in diesem Rätselraum Rückkehr an einen früheren Punkt, Rückstellung der Säule und Schließen der zuvor offenen Tür direkt beobachtet. Nicht geprüft sind Gegnerzustände, andere Raumobjekte, Questflags, Verhalten in anderen Räumen und ob immer derselbe Rückkehrpunkt gilt.
- Dieser Höhlenabschnitt belegt keine allgemeine Regel für Questflags, andere Rätsel oder Spielzustands-Resets. Er muss mit dem konkreten Karten-/Textskript und den Flagänderungen in der USA-ROM verknüpft werden.

## Quellen im Referenzcheckout

| Adresse | Funktion/Datei | Belegstatus und verwendeter Befund |
|---|---|---|
| `$80:E844` | `Lufia2FieldInitializeMapEvents`, `src/field/field_map_load.c` | Metadaten `verified`; Kartenparameter, Skriptbasis und Aufzeichnungsfelder. |
| `$CF:FCBC` | Kartenkopf-Zeigertabelle, `src/field/field_map_load.c` (`MapHeaderSource`) | USA-ROM-Indexbereich 0–241 gegen bereitgestellte ROM geprüft; ID 242 ist kein gültiger Header. |
| `$80:E722` | `Lufia2FieldStartEvent`, `src/field/field_event_script.c` | Metadaten `verified`; Slotbelegung und Zeigerspeicherung. |
| `$80:E7FA` | `Lufia2FieldStartEventAtProbe`, `src/field/field_event_triggers.c` | Metadaten `verified`; Punktabfrage und Ereignisstart. |
| `$83:B851`, `$83:B882` | `field_record_search.c` | Metadaten `verified`; Punkt- und Rechtecksuche. |
| `$80:CC35`, `$80:CBAE`, `$80:E78D` | Event-VM, Timertick und Ereignislistenauflösung, `src/field/field_event_script.c`, `field_event_conditions.c` | VM-Aufbau, 4096er Budget mit Kostenaufschlägen, Timerverhalten und Kontext-/Schlüssel-/Zeigerform nachvollzogen. |
| `$80:C12E` | `Lufia2SceneScriptFindRecord`, `src/field/field_scene_records.c` | Metadaten `verified`; Szenenrecord-Auswahl. |
| `$80:E3D9–$80:E400`, `$80:E132`, `$80:CD81` u. a. | Bedingungen, `src/field/field_event_conditions.c` | Bedingungsfamilien aus Handlern und gemeinsamen Ergebnisroutinen abgeleitet. |
| `$80:BE1E`, `$80:A074`, `$80:A29C`, `$80:AC28`, `$80:AE03`, `$80:AE24` | Text-/Partybedingungen, `src/text/text_engine.c`, `text_conditions.c`, `text_party_commands.c` | Allgemeine Eventflags, item-/gold-/objektbasierte Checks und Party-/Questaktionen. |
| `$83:B53B` → `$83:B581` | `Lufia2FieldInstallMap` → `Lufia2FieldResetMapEventState`, `src/field/field_map_install.c` / `field_event_reset.c` | Metadaten `verified`; Karteninstallierer ruft den selektiven Event-Reset im Zweig mit gelöschtem Map-Flagbit 0 auf. |


## Feld-Event-VM: Bytecode, Slots und Operandpfad

Dieser Abschnitt dokumentiert die portable Quellrekonstruktion im Checkout `Lufia2SNESRecomp` **8c0c315d036ce38f48c18c1c766c78c7082e180b** mit `Lufia2Decomp` **91041650eadc44c80801a24eca026ecf43689590**. Er ergänzt die älteren, an einem anderen Quellstand erstellten Abschnitte; er datiert oder ersetzt deren Befunde nicht. Die Funktionszuordnungen sind Quellbefunde. Ohne zugeordnete Original-Scriptbytes sind sie noch kein Beleg dafür, welche konkrete Quest sie verwendet.

### Dispatch und Ausführungsrahmen

- Der Interpreter liest ein Bytecode-Opcode und verdoppelt es als Offset in die Handler-Tabelle ab **$80:E5A4**. Die portable Rekonstruktion führt 4096 Opcode-Schritte als Budget; einzelne Handler erhöhen die aufgelaufenen Kosten zusätzlich (unter anderem um 63 oder 255). Beim Erreichen des Limits wird an **$80:CC3F** übergeben. Das ist eine Schutz-/Fortsetzungsgrenze im rekonstruierten Dispatch, keine ausgelesene Quest-Schrittlänge.
- Handler liefern die Kontrollresultate NEXT, YIELD, HANDOFF oder END. NEXT setzt im aktuellen Script fort, YIELD parkt den Slot für spätere Verarbeitung, HANDOFF verlässt diesen portablen Handlerpfad in Richtung nativer Routine, END beendet den Slot. Nicht jeder Tabellenplatz ist als eigenständiger portabler Handler rekonstruiert.
- Der Byte-Leser bei **$80:E8B9** liest ein Scriptbyte. Läuft der 16-Bit-Index Y über, wird die Scriptbank weitergeschaltet und Y auf **$8000** gesetzt. Der Wortleser bei **$80:E8AD** kombiniert Low- und High-Byte little-endian. Diese Regeln sind für Scriptoperanden relevant; sie beschreiben nicht automatisch jedes Datenformat im Spiel.
- Der GOTO-Pfad bei **$80:D2A2** bildet Zieladresse aus der Scriptbasis bei **$0A42** plus gelesenem 16-Bit-Wort. Ein nicht genommenes GOTO überspringt den zweibyteigen Zieloperand. Daraus folgt eine Basis-relative Adresse im untersuchten Pfad, nicht eine allgemeine 24-Bit-Sprungweite.

### Slotzustand, Warten und Aufrufrahmen

- Der interne Rahmen sieht **acht Eventslots** vor. Pro Slot sind ein Timerbyte, ein 3-Byte-Scriptzeiger (16-Bit-Offset plus Bank) und Slotbits vorhanden. Die im Header benannten WRAM-Adressen sind Timer **$7FD18C**, Zeiger **$7FD134**, Slotbits **$7FD14C**.
- Beim WAIT-Opcode **$11** wird ein Frameoperand gelesen, das Timerbyte mit gesetztem Bit 7 und den unteren sieben Bit als Zähler abgelegt sowie die aktuelle Fortsetzungsposition gesichert. Der Timerpfad prüft/aktualisiert diese Slotzustände. Die konkreten Zeitwerte hängen vom Scriptbyte ab; eine Zuordnung zu Questdialogen oder sichtbaren Echtzeitframes ist hier nicht vorgenommen.
- CALL **$A9** und RETURN **$AA** sichern beziehungsweise restaurieren Scriptbank/-zeiger, Slotvariablen und Bedingungszustand. Die Quellstruktur beschreibt 13 Callframes mit je 10 Bytes. Das ist die Kapazität des rekonstruierten Speichermodells, kein Beleg, dass reale Spielskripte 13 Ebenen ausnutzen.
- Die Slotvariablen liegen in einem stride-basierten Bereich; der interne Header legt vier Slotvariablen pro Slot aus. Separate globale Scriptvariablen und allgemeine Eventflags haben eigene WRAM-Bereiche.

### Steuer- und Variablenfamilien

- **$00** sowie die im Handlerindex als End-/Aliasfälle markierten **$07, $2C–$2E, $56, $62, $93, $9B, $AC, $AD** beenden den aktuellen portablen Slotpfad. Diese Aufzählung sagt nicht aus, dass alle Aliase in Originaldaten gleich häufig vorkommen.
- **$01/$0C** prüfen ein Eventflag und verzweigen; **$08/$09** setzen/löschen Flagzustände. **$0D/$71** vergleichen den allgemeinen Wert an **$0692**. Die Handler unterscheiden sich in Operand- und Branchpfad; eine Questbedeutung eines einzelnen Flagbits folgt daraus nicht.
- **$2F–$34** umfassen Schreiben, Addieren, Subtrahieren, Inkrementieren und Dekrementieren von Scriptvariablen. **$35–$40** decken Vergleichs-/Branchvarianten ab, einschließlich Vergleich gegen Wertoperand und Bedingungen wie gleich, größer/kleiner oder mindestens/höchstens. Vorzeichen- und Breitenfragen sind je Handler zu prüfen; der Gruppenname allein belegt keine signed-Semantik.
- Der Value-Resolver unterscheidet in seinem jeweiligen Operandpfad Byte-Literale, globale Variablenreferenzen und spezielle Slot-/Indirektfälle. Der sichtbare Bereich **$A0–$BF** adressiert globale Variablen; Werte **unter $A0** sind in diesem Pfad unmittelbar. Die Resolver-Funktion für Variablenreferenzen kennt außerdem lokale Referenzen **$C0–$DF**. Diese Aussagen betreffen unterschiedliche Resolverpfade; **$FB–$FF** sind hier nicht als benannte Originalvariablen interpretiert.

### Handlerinventar und Grenzen der Rekonstruktion

Die Handlerenum gruppiert neben Kontrollfluss, Flag-/Variablenoperationen auch Objektbit- und Objekt-/Zell-/Punktbedingungen, Actor-Aktionen und Platzierung, Bewegung/Warten, Verbergen/Anzeigen/Schieben, Kamera-/Layer-/PPU-/Redraw-/Scroll-/Shake-Operationen sowie Audio. Damit ist eine breite Opcodefamilie im Quellcode erschlossen. Ein Opcodegruppenname belegt weder seinen Operandplan vollständig noch eine konkrete räumliche oder narrative Wirkung. Handler, die an Actor-Opcode-Module oder native Pfade übergeben, müssen mit deren Implementierung und konkreten Scriptrecords verbunden werden.

**Bestätigt durch Quellcode:** Slotanzahl und WRAM-Struktur, Dispatchadresse, Byte-/Wortleser, Bankwechsel am Wrap, Basis+Wort-GOTO, WAIT-Speicherung, CALL/RETURN-Rahmen sowie die genannten Handlerfamilien und Kontrollresultate.

**Noch offen:** konkrete ROM-Scriptbytes je Karte/Quest, Flag-IDs und ihre Storybedeutungen, exakte Operand-/Vorzeichenregeln jedes einzelnen Handlers, vollständige Zieladressen aller HANDOFFs, Actor-/native Unterpfade, Laufzeitreihenfolge bei konkurrierenden Slots und Verknüpfung mit beobachteten Rätseln. Der hier verfügbare Nachweis ordnet daher keine konkreten Eventflags Arek, Kapselmonstern oder einzelnen Questketten zu.

### Geprüfte Quellstellen

`lib/lufia2-decomp/src/field/event_script_internal.h`, `field_event_script.c`, `field_event_value.c`. Bezugspunkte: Dispatchtabelle **$80:E5A4**, Byte/Wortleser **$80:E8B9/$80:E8AD**, GOTO **$80:D2A2**, Opcode-Limit-Handoff **$80:CC3F**. Für ROM-Daten-Zuordnung bleiben die Karten-/Listenquellen aus der obigen Quellenkarte maßgeblich; in diesem Arbeitsschritt wurden keine neuen ROMbytes dekodiert und kein Emulatorlauf ausgeführt.

## Bedingungs-Opcodefamilien und Branchwirkung

Im Feldscript-Dispatch sind folgende Condition-Familien direkt an Handleradressen gebunden. Die Liste beschreibt den Codepfad, nicht die konkrete Verwendung in einer Karte; dazu fehlen die zugehörigen Eventbytes.

| Opcode | Codepfad / Test | Ergebnisbehandlung |
|---|---|---|
| `$12`, `$6D` | Leaderposition, Box oder Condition-Liste; Operandpräfix steuert Form | `$12` springt bei wahr; `$6D` negiert und springt bei wahr (= ursprünglicher Test falsch). |
| `$13` | dieselbe Leaderprüfung | vergleicht das Ergebnis mit dem Scriptflag im Operand und speichert Vergleichsbit plus Wahrbit im Slot. |
| `$15/$16/$6E`, `$17/$18/$6F`, `$72/$73/$74` | Mapzellenattribute gegen Maske `$09`, `$08` bzw. `$01`; Operand wählt Position, Box oder Liste | Je Familie: Ergebnis merken/mit Flag vergleichen, bei wahr springen, bei falsch springen. Die `$09`-Familie (`$15/$16/$6E`) und `$08`-Familie (`$17/$18/$6F`) verwenden je eigene Tail-Routen; `$6E/$6F/$74` negieren den Test vor dem Branch. |
| `$04/$05/$70` | platzierte Objekte passenden Typs an Position, in Box oder Condition-Liste | `$05` speichert/vergleich Flag; `$04` springt bei wahr, `$70` bei falsch. Operandtyp wird intern um `$10` versetzt. |
| `$14` | Sonderpfad: prüft zuerst Scriptflag; bei gesetzt sofort Sprung, sonst Zellenbedingung mit Maske `$09` | Der konkrete Code verzweigt nach der Zellenprüfung über den False-Tail. Nicht als generische OR-Bedingung vereinfachen, bis reale Operanden und ROM-Daten dazu geprüft sind. |
| `$75/$76/$77` | Vergleich über `$7F:D0F4`: Control-Flagbit 0 plus Gleichheit des beanspruchten Objekt-Records mit Operand | `$75` hält Ergebnis; `$76` springt bei wahr, `$77` negiert und springt bei wahr. Trefferwert ist `$81`, Ausgangswert `$01`. |
| `$87/$88/$89` | zwei Positionen auf derselben Mapzelle / demselben Tileindex vergleichen | Ergebnis halten, bei gleich springen, bei ungleich springen. Der Tileindex wird im Vergleich auf `$03FF` maskiert. |
| `$94/$95/$96` | zwei Mapblöcke vergleichen | Ergebnis halten, bei Match springen, bei Nichtmatch springen. Der Vergleich liest Blockdaten aus den Layerdaten; genaue Puzzlebedeutung benötigt konkrete Operanden. |
| `$20` | Liste von Actor-IDs bis `$FF`; prüft Actor-Flagbit 5 je gelisteten Actor | springt nur dann nicht, wenn alle gelisteten Actor das Bit gesetzt haben; nach 64 Einträgen ohne Terminator wird an `$80:E0A6` übergeben. |

**Gemeinsamer Branchpfad:** Die `goto-if-true`-/`goto-if-false`-Tails speichern zuerst das Operandenbyte in der ersten Slotvariable und das Condition-Byte in den Slotbits. Bit 7 des Condition-Bytes steuert die Wahr/Falsch-Verzweigung. Ein genommener Branch addiert den gelesenen 16-Bit-Offset zur aktuellen 24-Bit-Skriptbasis; der nicht genommene Branch überspringt genau die zwei Offsetbytes. `Keep`-Tails speichern dieselben Resultatbytes ohne Branch. `$13` und bestimmte `$15/$17/$72`-Tails verwenden stattdessen den Vergleich des Condition-Bits mit einem Scriptflag.

Hier sind zwei Datenebenen getrennt: Die Suche nach dem Condition-List-Zeiger verwendet den Schlüssel `Y >> 1` und durchläuft ab dem aus der Skriptbasis geholten Tabellenzeiger Dreibyte-Records (Schlüsselbyte plus 16-Bit-relativer Zeiger) bis zum `$FF`-Sentinel. Der gefundene Zeiger führt zur eigentlichen Condition-Liste; deren Einträge sind Opcodebytes und die Liste endet ebenfalls mit `$FF`. Beim Testen wird jedes Opcodebyte über die Tabelle ab `$80:E59E` in einen Handler aufgelöst. Die im C-Pfad benannten Ziele `$80:E15A`, `$80:E458` und `$80:CD88` decken Leader-in-Box, Zellen-in-Box und Objekte-in-Box ab; ein nicht unterstützter Tabellenwert wird als Handoff zurückgegeben. Die 65.536er Schleifengrenze ist eine Sicherheits-/Handoff-Grenze des rekonstruierten Ausführers, keine belegte normale Spieldatenlänge.

Fundstellen: `src/field/event_script_internal.h` (Opcode-/Handleradressen), `src/field/field_event_conditions.c` (`EventConditionOpcode`, `EventOpLeader`, `EventOpCells`, `EventOpObjects`, `EventOpGotoOnFlagOrCell`, `EventOpD0F4`, `EventOpSameTiles`, `EventOpBlockMatches`, `TestConditionList`, `FindEventConditionList`).

### Condition-Listen: Early-out bei Treffer

`TestConditionList` arbeitet die Opcodebytes der aufgelösten Condition-Liste nacheinander ab. Der Opcode wird über `$80:E59E` aufgelöst; für die dort explizit behandelten Ziele testet es Leader-in-Box, Zellen-in-Box oder Objekte-in-Box. Nach einem erfolgreich ausgeführten Test prüft es Carry: Ist Carry gesetzt, schreibt es `$FF` nach `$7F:D19A` und beendet die Liste sofort. Bei Carry-clear setzt es mit dem nächsten Listeneintrag fort; `$FF` beendet die Schleife ebenfalls. Damit ist der **Trefferpfad disjunktiv und kurzschließend** (ein passender Eintrag genügt; spätere Einträge werden dann nicht ausgewertet).

Grenze: Wenn alle Einträge Carry-clear liefern, schreibt dieser Loop nicht selbst `$00` nach `$7F:D19A`. Der endgültige No-hit-Resultbyte hängt daher vom vom aufrufenden Conditionpfad gesetzten Ausgangszustand ab. Nicht pauschal behaupten, dass jede Listenauswertung im No-hit-Fall denselben gespeicherten Falsewert hinterlässt.

Fundstelle: `src/field/field_event_conditions.c`, `TestConditionList` und die Handleraufrufe für `$80:E15A`, `$80:E458`, `$80:CD88`.


## Textskript-Bedingungs-VM (Opcode $14)

Der Textopcode $14 ruft $80:A074 auf. Die Auswertung startet mit Ergebnisbyte $1267 = 0, liest Bedingungsbytes ab dem Textskriptzeiger und endet bei Byte $FF. $80:A3C6 ist der Rücksprung zum bedingten Goto; $80:9D00 setzt die Textausführung nach dem Ausdruck fort. Der Dispatcher in src/text/text_engine.c führt den Goto nur im ersten Fall aus. Damit ist dieser Ausdrucksparser vom Karten-Event-Condition-List-Parser getrennt.

### Dekodierung belegter Bedingungsbytes

- Ohne Spezialpräfix bestimmt byte & $30 die Form. Bei $00 werden Eventflags geprüft: Bit 0 invertiert den Flagtest, Bit 7 verknüpft den vorherigen Ergebnisbyte per AND, Bit 6 per OR; ohne diese Verknüpfungsbits ersetzt der neue Test das Ergebnis.
- Bei $10 wird ein Byteindex gelesen und als Index in WRAM $079E + index verwendet. Darauf folgt ein Byteoperand; beide werden durch den allgemeinen Vergleichspfad ausgewertet.
- Bei $20 und $30 prüft der Parser das bisherige Ergebnis. Wenn es $20 bei ungleich null oder $30 bei null ist, endet die Auswertung unmittelbar mit dem Goto-Rücksprung. Andernfalls überspringt der Parser zwei Skriptbytes und setzt fort. Die genaue ursprüngliche Bezeichnung dieser beiden Tokens ist aus dem Kontrollfluss allein nicht belegt.
- Mit Präfix byte & $C0 == $C0 wird der Spezialpfad verwendet. byte & $F8 wählt den Subtyp; mehrere Subtypen lesen unterschiedliche Operandbreiten bzw. Recordfelder.

### Vergleichs- und Spezialpfade

Vergleichsselector sind die unteren drei Bits des Bedingungsbytes. Der Quellpfad belegt: 0 equality, 1 inequality, 2 unsigned A >= C, 3 unsigned C >= A, 4 (A - 1) >= C mit 16-Bit-Überlauf, und 5–7 A < C. Die Operanden liegen in temporären DP-Scratchpaaren $54–$55 und $56–$57; die Vergleichsroutine schaltet A auf 16 Bit. Byteoperanden werden mit oberem Byte null abgelegt, Wortoperanden bleiben 16 Bit.

Der Spezialdispatch verarbeitet nachweisbar diese Varianten:

| Subtyp | Quellseitig belegter Ablauf | Grenze |
|---|---|---|
| $C0 | Liest Wort-Item-ID, ruft den Besitzmengenzähler auf und vergleicht den resultierenden Bytewert. | Welche konkreten Dialoge den Test verwenden, hängt von den Textdaten ab. |
| $C8 / $D0 | Bildet einen Recordpointer über Basis $0BAD plus Index mal $BE, liest ein Wortfeld an Recordoffset $11 bzw. $13, danach Wortvergleich. | Feldbedeutung und verwendete Records ohne Tabellenpayload nicht zugeordnet. |
| $D8 | Liest ein Byte, setzt DP-Scratchbyte $54 auf $FF, setzt $57 auf $FF und geht in den gemeinsamen Wortvergleich. $55 bleibt ausdrücklich unverändert. | Hohe Bytehälfte des ersten Vergleichswerts ist damit vom vorherigen DP-Zustand abhängig; Zweck offen. |
| $E0 | Liest einen Record/Bytewert und führt bis zu 36 Vergleiche mit Reads über AbsoluteIndexed-Basis $0096 und hochgezähltem X aus; bei Treffer wird $1267 = $FF gesetzt. | Die tatsächlich adressierte Lookup-Tabelle, ihre Bedeutung und Recordzuordnung sind ohne weitere Datenauswertung offen. |
| $E8 | Liest Recordfeld $0E als Byte und vergleicht es mit einem folgenden Byteoperand. | Feldbedeutung ohne Datensatzmapping offen. |
| $F0 | Liest einen Byteoperand. Erster Vergleichswert ist $FF, wenn Zielmap-ID < 2; andernfalls sind es die Zielparameter rechtsverschoben um vier Bit. | Zielmap-/Parameterfälle sind Codepfadfakten; konkrete Übergangsdaten offen. |
| $F8 | Sucht einen Actor anhand Skriptoperand und testet Flagbit $20 in dessen Actorflagslot. Bei gesetztem Bit wird $1267 = $FF; der Nichttrefferpfad lässt das vorherige Ergebnis stehen. | Actor-ID- und Szenenzuordnung erfordern Skript-/Kartendaten. |

**Belegstatus:** Kontrollfluss, Masken, Operandbreiten und genannte Adressen sind aus der portierten Quellrekonstruktion nachvollzogen. Dies ist kein ROM-Byte-Dump und kein Laufzeitbeleg. Keine Bedeutung eines nicht benannten Tokens, Recordfeldes oder Dialogs wird aus dem Selector allein abgeleitet.

**Fundstellen:** src/text/text_conditions.c (Lufia2TextEvaluateCondition, TextConditionFlag, TextConditionCompare, TextConditionSpecial); src/text/text_engine.c (TEXT_OP_CONDITION Dispatcher und Lufia2TextTestFlag); src/system/dp_scratch.h; src/system/wram.h. Gepinnter Stand: Recompiler 8c0c315d036ce38f48c18c1c766c78c7082e180b, Decomp 91041650eadc44c80801a24eca026ecf43689590.
