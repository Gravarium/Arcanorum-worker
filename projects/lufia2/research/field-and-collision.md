# Feldbewegung und Tile-Kollision: Spieler-Schrittpfad

## Quellenstand und Beleggrenze

Geprüfter Workspace-Stand: `Lufia2SNESRecomp` `8c0c315d036ce38f48c18c1c766c78c7082e180b`, Submodul `Lufia2Decomp` `91041650eadc44c80801a24eca026ecf43689590`. Die referenzierten Funktionen sind im Decomp-Funktionsindex als `verified` markiert. Hier wird der C-Quellablauf nachvollzogen, nicht unabhängig im Original gemessen. Keine ROM-Bytes oder Karten-Attributtabellen wurden in diesem Schritt ausgewertet.

## Bestätigter Ablauf

### Eingabe und Aktionszustand

`Lufia2FieldHandlePlayerMovement` (`$83:BCC8`) prüft zuerst die Feldkontrollbits `0x1C`; wenn eines davon gesetzt ist, kehrt es ohne den normalen Bewegungsweg zurück. Danach wird die Spielerichtung gelesen. Ein gesetzter Aktionsbutton führt in den separaten Facing-/Leader-Action-Aufruf (`$83:BE64`). Andernfalls läuft die Bewegungsprobe.

Wenn das Kontrollbit `0x01` gesetzt ist, prüft der Handler vor dem normalen Schritt Höhenzustand und Schrittcode. Ein Höhenunterschied gegenüber dem zuvor gesicherten Wert oder Schrittcode 4, 2 bzw. 14 führt in den Blockpfad. Diese konkrete Bedingung ist aus dem Quellcode ablesbar; fachliche Namen für die Schrittcodes sind hier nicht belegt.

### Actor-/Tile-Kollisionsprobe

Der Aufruf `$83:D87D` bereitet die Probe aus dem Actorrecord vor: Tile-X, Tile-Y sowie ein Spanbyte aus `WRAM_UNK_7FE216`. Wenn der zugehörige Display-X-Offset ungleich null ist, setzt der Helper den Span auf 1. Anschließend wählt ein ROM-Tabellenlookup ab `$83:D8A3` einen Richtungs-Probehandler. Ohne die ROM-Tabelle sind die tatsächlichen Tabellenziele für den hier betrachteten Stand nicht belegt.

Die vier Richtungsroutinen lesen Feldattribute aus `WRAM_FIELD_MAP_ATTRIBUTES = $7E:4000`, nachdem `$83:F9AD` Probe-X/Y auf einen Attributindex abgebildet hat. Die Routinen prüfen folgende Masken und benachbarte Probeindizes:

| Routine | Quellseitig belegte Prüfung |
|---|---|
| Down, `$83:D8AB` | Y um 1 erhöhen; Maske `$9B` am Index und – falls erster Test frei und Span mindestens 2 – am Index + 1 prüfen. Bei Span unter 2 wird der Direct-Page-Wert als Ergebnis zurückgegeben. |
| Left, `$83:D8C7` | Maske `$20` am Index prüfen; falls frei, X um 1 verringern und Maske `$8B` dort prüfen. |
| Up, `$83:D8DE` | Maske `$10` am Index; bei Span mindestens 2 zusätzlich `$10` am Index + 1; danach Y um 1 verringern und Maske `$8B` am Zielindex sowie bei größerem Span auch an +1 prüfen. |
| Right, `$83:D913` | X um 2 bei gesetztem Carry aus Spanvergleich, sonst um 1 erhöhen; Maske `$AB` am resultierenden Index prüfen. |

Die Maske ist jeweils mit dem Attributbyte verundet; CPU-Zero/Carry wird an Aufrufer zurückgegeben. Die Bitnamen und semantischen Bedeutungen von `$9B/$20/$8B/$10/$AB` sind hier nicht aus den Aufrufern gesichert. Daher sind sie nicht als „Wand“, „Wasser“ oder andere konkrete Geländeklasse benannt.

### Block- und Commitpfade

- Bei blockiertem Schritt ruft `BlockPlayerMovement` (`$83:BD...`) den Actor-Action-Kern mit der Bewegungsrichtung plus 4 auf und führt den Abschlusshelper aus. Es speichert zudem den Facing-Change-Marker.
- Bei freier Kollisionsprobe führt `CommitPlayerStep` zuerst den Schritt-/Actor-Updatepfad aus (`$83:FC69`, `$83:C0EF`, `$83:FB71`), prüft den zurückgegebenen Zell-/Schrittcode und startet den entsprechenden Actor-Action-Kern. Danach löscht bzw. aktualisiert es Eingabe-/Facingzustand und gegebenenfalls den begleitenden Actor.
- Ein anderer freier Probeausgang führt über `TryMovementRegion` in Regions-/Sonderaktionen. Das behandelt unter anderem den Fall des Push-Buttons für ein Objekt und weitere Zonenchecks, die an `$8E:B63B` und `$8E:BBAF` delegiert werden. Die komplette konkrete Semantik dieser Zonen-/Callbackroutinen ist hier noch offen.


### Kartenattribut-Aufbau aus Sectionzellen

Der Loader erzeugt drei unterscheidbare Darstellungen; sie dürfen nicht als dieselbe Attributtabelle behandelt werden:

1. **Rohe Sectionzellen:** Sectionpointer zeigen auf Records mit zwei Bytes pro Zelle. `FieldBuildAttributes` wählt den über A übergebenen Slot und verwendet Width, Height und Cellbase dieses Slots. Die Metatile-ID wird aus Zellenbyte 0 plus den unteren zwei Bits von Byte 1 gebildet: `id = byte0 | ((byte1 & 0x03) << 8)`. Der Metatile-Attributpointer liefert einen Klassifikationswert.
2. **Gepackter Zwei-Bit-Strom:** `FieldBuildPackedAttributes` nimmt aus Byte 1 jeder Zelle Bits `$30`, packt vier Zwei-Bit-Werte in ein Byte und schreibt den Strom ab `$7F:C000`. `FieldUnpackAttributes` ist ein eigener Gegenpfad: er liest diese gepackten Werte, ersetzt pro Zelle nur Bits `$30` am Zellbyte (Maske `$CF` erhält übrige Bits) und schreibt an den Cellbasepointer des gewählten Layoutslots. Die Existenz beider Routinen ist bestätigt; ihr kompletter übergeordneter Zeit-/Aufrufpfad muss weiterhin pro Caller verfolgt werden.
3. **Finale Mapprobe-Attribute:** Der Grundaufbau in `$7E:4000` nimmt pro roher Zelle die Klassifikation des Metatile-Attributbytes. Wenn dessen High-Nibble ungleich null ist, setzt der Pfad Klassenbit `$08`; andernfalls ist Wert `$08` speziell zu `$02`, Wert `$09` zu `$80`, sonst zu null abgebildet. Zusätzlich gehen `(byte1 & $0C) << 2` in das Zellattribut ein. Die Grundformel ist somit `class_bits | ((byte1 & 0x0C) << 2)`.

Nach dieser Grundschleife werden weitere Bits in `$7E:4000` gesetzt: sichtbare Actorzellen erhalten Bit `$01`; ein aus den Maprecorddaten abgearbeiteter Recordpfad setzt ebenfalls `$01`; eine terminierte Cellliste setzt `$04`; Pending-Objectrecords setzen abhängig von ihren Record-/Größenbedingungen `$08` und teils `$40`. Die semantische Zuordnung der Klassenbits und Probe-Masken bleibt offen, weil Tabellen- und Mapdatenpayload fehlt.

**Belegt:** Speicherbereiche, Slot-/Argumentauswahl, Bitmasken, Pack-/Unpack-Verhalten und direkte Overlayfolge im portablen Quellcode. **Nicht belegt:** tatsächliche Metatile-Klassenwerte, Gelände-/Kollisionsnamen und konkrete Zell-/Objektdaten je Map.

Fundstellen: `src/field/field_section_entries.c` (`BuildPackedAttributes`), `src/field/field_attributes.c` (`BuildAttributes`, `MarkVisibleActorCells`, `MarkListedCells`), `src/field/field_publish.c` (Unpack-Caller), `src/system/wram.h`.

## Sichere Aussagen, Schlussfolgerungen und offene Punkte

**Bestätigt aus Quellcode:** Eingabesperre über Kontrollflags, getrennte Action-/Bewegungspfade, H/L-/Action-abhängige Push-Verzweigung, die genannten Masken und Spanbedingungen, Rückgabe über CPU-Flags sowie Delegation an Actor-/Regionshelfer.

**Noch nicht semantisch bestätigt:** Welche Geländetypen einzelne Bits codieren, konkrete tile-to-attribute Daten, Sonderwerte der Schrittcodes, exakte ROM-Tabellenziele des Richtungsdispatchers, Kartenränder und die vollständige Koordinaten-/Animationsfolge nach einem erfolgreichen Probe.

**Laufzeitpfade unbekannt:** tatsächliche USA-ROM-Werte für Kartenattribute und Tabellen, Regionabweichungen, blockierte/erlaubte Proben an echten Szenen, Übergänge in Karten-/Eventtrigger und Input-Timing in der Originalhardware.

## Fundstellen

- `src/field/field_player_actions.c`: `Lufia2FieldHandlePlayerMovement` (`$83:BCC8`), `BlockPlayerMovement`, `CommitPlayerStep`, `TryMovementRegion`.
- `src/field/field_probe_dispatchers.c`: `Lufia2ActorPrepareCollisionProbe`, `Lufia2FieldProbeActorStepCollision` (`$83:D87D`), Tabellenzugriff `$83:D8A3`.
- `src/field/field_indexed_probes.c`: vier Richtungsproben (`$83:D8AB/$D8C7/$D8DE/$D913`).
- `src/field/field_coordinate_math.c` und angrenzende Map-Attribute-Aufrufer: Probekoordinate/-index; semantische ROM-Werte separat offen.
- `src/system/wram.h`: `WRAM_FIELD_MAP_ATTRIBUTES`.
- `docs/FUNCTION_INDEX.md`: geprüfte Funktionsadressen und Zuordnung.

## Nächste Schritte

1. Probe-X/Y-zu-Mapindex sowie Tilebreite und WRAM-Attributlayout bis zum Kartenladepfad verbinden.
2. Die Tabelle `$83:D8A3` und Kartenattributdaten mit der exakten USA-ROM auslesen, ohne Bedeutungen aus Maskenkonstanten zu erraten.
3. Zellcode `$83:FB71`, Regionscallbacks und Pushpfad bis zu den Event-/Objektfolgen verfolgen.
4. Erfolgreichen Schritt bis Positionscommit, Animation und Event-/Encounterprüfungen durchverfolgen.
5. Richtungs-, Span- und Kontrollflag-Ausnahmen separat als Reproduzierbarkeitsfälle dokumentieren.


## Aufrufreihenfolge: Packen, Entpacken und finaler Attributaufbau

Diese Reihenfolge ist aus dem gepinnten C-Quellstand abgeleitet. Sie belegt Kontrollfluss und Speichertransformationen, aber keine tatsächliche Aufrufhäufigkeit oder Kartenwerte im Originalspiel.

### Karteninstallation und Session-Fortsetzung

- Der normale Mapresource-Lader führt beim Installieren die Section-Records und optionalen Sections ein, dekomprimiert die Kartenzellen, publiziert die Section-Größe und baut danach den gepackten Attributstrom ab `$7F:C000` auf (`field_map_install.c`, Resourcepfad `$80:EAE7`).
- In einem Resume-Setup folgt auf die Installation `FieldTraceCellEdges` am Callsite `$83:AD5E` (`$80:F821`). Der Tracer ruft intern `FieldUnpackAttributes` (`$80:ED0E`) auf, bevor er seine Kantenmarkierungen verarbeitet.
- Später ruft `FieldReloadMap` `FieldBuildAttributes` (`$80:ED9C`) auf; davor lädt dieser Pfad den aktuellen Slotoffset aus `$05AA`. Das ist ein belegter Pfad von installiertem/komprimiertem Attributzustand über Entpacken zu einem späteren Neuaufbau des finalen Grids `$7E:4000`.
- Diese Sequenz gilt für den untersuchten Resume-Callsite. Sie ist kein Beleg dafür, dass jeder Kartenwechsel dieselbe Folge ausführt.

### Weitere unabhängige Aufrufer

Die zusätzlichen Callsite-Kontexte sind im selben Modul eingeordnet: `$83:B41C` liegt in `StartSessionMap` beim Start-/Installationsaufbau; `$83:8592` liegt in `Lufia2FieldRunMapTransition` nach Actor-Flag-Bereinigung; `$8E:B299` liegt in `Lufia2FieldSwitchDisplayScene` vor Scene-/Display-Setup. Alle führen in denselben Tracer, dessen Quellkörper vor dem Walk entpackt. Das belegt unterschiedliche Setup-/Übergangskontexte, aber nicht, dass die Callsites in jeder Spielsitzung ausgeführt werden.

Der separate Helper `FieldClearCellFlagsAndPublish` (`$80:FBCE`) ruft über den Child-Dispatcher `$80:ED0E` zum Entpacken auf, löscht danach Feldzellflags und publiziert einen Frame. Er baut an dieser Stelle nicht selbst `$7E:4000` neu auf. Der aktuelle Caller im geprüften Quellstand ist ein Diagnostik-/Kontrollpfad bei `field_diagnostics_control.c` um Zeile 570; daraus folgt keine Aussage über reguläres Spielverhalten.

### Belegstatus und offene Punkte

**Bestätigt im Source:** die oben genannten Callsites, lokale Reihenfolge innerhalb der Funktionen, Aufruf des Unpack-Helfers im Kanten-Tracer, sowie der spätere Aufruf von `FieldBuildAttributes` im Mapreload-Pfad.

**Nicht belegt:** ob gepackte Daten für jeden Aufrufer frisch aus der ROM oder aus einem bereits veränderten WRAM-Zustand stammen; ob und wann jeder Callsite in normalen Spielsitzungen erreicht wird; konkrete Layer-/Mappayloadwerte; und die Laufzeitwirkung der Kantenmarkierungen auf echte Karten. Dafür fehlen ROM-/gamedata-Payload und Original-Laufzeitbeobachtung in diesem Workspace.

**Fundstellen:** `src/field/field_map_install.c`, `field_session_setup.c` (Callsites `$83:AD5E/$83:B41C/$83:8592/$8E:B299`), `field_cell_edges.c` (`$80:F821` → `$80:ED0E`), `field_reload.c` (`$80:ED9C`), `field_publish.c` (`$80:FBCE`) und `field_diagnostics_control.c`.


## Bewegungsprobe bis Metatile-Attributbyte

Der Bewegungs-Handler (`Lufia2FieldHandlePlayerMovement`, `$83:BCC8`) hat zwei getrennte Prüfungen, die nicht als ein „Triggercheck“ zusammengefasst werden sollten:

1. Bei gesetztem Feldkontrollbit `$01` liest er zunächst einen Feldschrittwert an der gespeicherten Step-Position (`$83:FB71`) und vergleicht den Schrittwert nach einem weiteren Hilfsaufruf. Ein Höhen-/Wertunterschied blockiert. Danach werden die Werte 4, 2 und 14 als Blockierfälle behandelt. Die Quelle sichert die Zahlen und Reihenfolge, nicht deren fachliche Namen.
2. Danach ruft er den richtungsabhängigen Kollisionsdispatcher `$83:D87D`. Bei gesetztem Zero-Result geht es direkt in `CommitPlayerStep`; andernfalls folgen je nach Control-Bit weitere Zellwert-/Regionprüfungen.

`$83:FB71` löst die Probe-Koordinate über `$83:F9D4` in einen Celloffset auf. Der Offset wird aus dem aktiven Slot-Tabellenoffset `$05AA`, der Cellbasis und der linearen Koordinate berechnet. Aus der 16-Bit-Zelle wird der Tile-/Metatileindex mit `CELL_TILE_MASK` gewonnen; dieser Index plus `WRAM_FIELD_METATILE_ATTRIBUTE_BASE` adressiert die Attributtabelle. Zurückgegeben wird deren **Bytewert**.

Im freien Schrittpfad ruft `CommitPlayerStep` zuerst `$83:FC69`, `$83:C0EF` und dann `$83:FB71` auf. Der Wert wird mit 5 verglichen; der zusätzliche Richtungsvergleich auf 1 bestimmt, ob der anschließende Actor-Action-Aufruf den Wert 8 oder die Richtung erhält. Danach folgen Facingmarker-/Actorzustandsupdates und `FinishPlayerMovement`. Diese Folge beschreibt die dekompilierte Quelllogik, nicht den noch unbestätigten semantischen Namen für Wert 5.

**Abgrenzung:** In diesem Pfad löst `$83:FB71` selbst keinen Eventscript- oder NPC-Dialogdispatch aus. Event-/Objektproben verwenden denselben Zellwert-Helper an anderen Callsites, etwa in `field_probe_records.c`; das ist ein separater Verbraucher. Die Zuordnung konkreter Attributwerte zu Gelände, Schritten, Begegnungen oder Triggern benötigt ROM-/gamedata-Werte und weitere Caller-Verfolgung.

**Fundstellen:** `src/actor/actor_movement.c` (`$83:F9D4/$83:FB71`), `src/field/field_player_actions.c` (`$83:BCC8/$83:BD9C/$83:BDA2`), `src/field/field_probe_dispatchers.c` (`$83:D87D`), `src/field/field_probe_records.c`.


## Framebasierte Event- und Regionsprüfungen

Der Feldloop ruft im normalen Updatepfad am Site `$83:808C` den Trigger-Update-Einstieg `$83:81C6` auf. Dieser Pfad ist vom Schrittcommit getrennt: er läuft im Frame-Update-Service und verarbeitet Timer, Kontakt-/Pending-Eventzustand sowie danach Regionsrechtecke.

### Reihenfolge im Trigger-Update

1. **Eventtimer:** `$83:81CB` ruft zuerst `$80:CBAE` auf.
2. **Kontaktprüfung:** Nur wenn `WRAM_WINDOW_MODE.bit1` gesetzt ist, wird der Contact-Pfad vorbereitet. Er liest Leader-Tile-X/Y, scannt Actor-Slots 8 bis 39 auf Überlappung und prüft je nach Seite die Feldattribute mit Edge-Masken. Die Positionsprobe kann damit Kontaktzustand erkennen, startet selbst aber nicht automatisch ein Dialogscript.
3. **Pending Event:** Bedingungen aus Actor-State, Field-Control, `$7E:09A8`, Field-Flags und dem Byte `$7F:D0A3` entscheiden, ob ein Eventstartpfad läuft. Bei Auswahl werden Leaderposition und Eventlisten-Einstieg vorbereitet; `$80:E722` startet einen Eventlisten-Slot. Danach werden Eventtimer erneut aufgerufen.
4. **Regionsprobe:** Wenn `FieldFlags.bit4=1`, `ActorState.bit7=0` und `FieldControl.bit3=1`, werden Leaderposition und Data-Bank für Regionsdaten vorbereitet. Danach kommen die Rechteckprüfungen `$83:B66E` (Stair/Slope), `$83:B747` (Area) und, abhängig von ActorState.bit0 und FieldControl.bit2, `$83:B711` (Eventrechtecke). Ihre Records liegen in der quellseitig adressierten Region ab `$7E:F000`.
5. **Region-Szenenauswahl:** Bei den durch die Rechteckpfade gelieferten Scene-Selektoren wird die Zellattributtabelle über `$83:FB71` geprüft. Bytewert `$0B` leitet zu `$83:816D` (MP-Recovery), `$0C` zu `$83:813B` (HP-Recovery), `$0D` zum Save-Menüpfad `$83:8386`. Das belegt konkrete Verzweigungen im Source. Es belegt nicht, welche Karten diese Werte enthalten oder wie oft die Pfade im Original erreicht werden.

Der regionspezifische Pfad kann zusätzlich `$83:B711` zur Eventrechteck-Auswertung aufrufen, wenn ActorState.bit0 aus ist und FieldControl.bit2 aus ist. Damit ist eine bedingte Eventrechteck-Auswertung belegt. Die konkreten Event-IDs und Rectangle-Recordwerte sind ohne Payload nicht bestimmbar.

**Abgrenzung:** Diese framebasierte Kontakt-/Pending-Event-/Regionslogik erklärt, wo reguläre Eventstarts und Regionseffekte in den Feldloop eingebunden sind. Sie darf nicht mit dem Bewegungsprobe-Helper `$83:FB71` gleichgesetzt werden: derselbe Zellattributleser wird von mehreren voneinander unabhängigen Verbrauchern verwendet.

**Fundstellen:** `src/field/field_session_setup.c` (FrameLoop-Service Site `$83:808C`), `src/field/field_triggers.c` (`$83:81C6/$B66E/$B711/$B747`), `src/actor/actor_movement.c` (`$83:FB71`), `src/field/field_event_script.c` (`$80:E722`), `docs/FUNCTION_INDEX.md`.


## Rechtecklisten im Feld-WRAM

Die Scanner lesen Listen über eine map-/scene-relative Pointertabelle ab `$7E:F000`. `FieldRectSearch` bekommt den Tabellenoffset in X und einen Record-Schritt in Y: es lädt den 16-Bit-Listenpointer aus `$7E:F000+X`, prüft Records und erhöht den Listenindex jeweils um den übergebenen Schritt. Das erste Recordbyte `$FF` beendet die Liste. Ohne Sentinel läuft der Originalpfad weiter; die C-Rekonstruktion gibt nach 65.536 Iterationen einen Handoff aus.

Ein geprüfter Recordvergleich liest die vier Koordinaten bei Offsets `+1,+3,+2,+4`. Der Kontrollfluss entspricht den Randbedingungen `x_min <= x < x_max` und `y_min <= y < y_max` (obere Grenzen exklusiv). Das ist aus CMP-/Carry-Reihenfolge ableitbar.

Aufruferparameter im Regionspfad:

| Callsite/Funktion | Pointertabellenoffset X | Record-Schritt Y |
|---|---:|---:|
| `$83:B66E`, erster Stair/Slope-Scan | `$02` | `$0F` |
| `$83:B679`, zweiter Stair/Slope-Scan | `$0A` | `$05` |
| `$83:B711`, Eventrechtecke | `$0C` | `$05` |
| `$83:B747`, Area-Rechtecke | `$06` | `$09` |

Ein weiterer Verbraucher (`field_item_regions.c`) liest den Listenpointer aus `$7E:F002`, iteriert in Schritten von 15 Bytes, testet Rechtecke bei Recordoffsets `+5` und `+9` und liest bei `+13` den zugehörigen Itemwert. Das belegt ein 15-Byte-Layout für diesen Verbraucher und eine gemeinsam adressierte Pointertabelle. Es beweist nicht, dass alle Listen am selben Pointerziel dasselbe Recordlayout verwenden: die Aufrufer übergeben explizit unterschiedliche Schritte (5, 9 oder 15).

**Belegt:** Tabellenoffsets, Listenschritte, Sentineltest, vier gelesene Bound-Felder und Vergleichsrichtung; die Item-Regionsfunktion verwendet zusätzlich zwei Rechteckpositionen und ein Itembyte pro 15-Byte-Record.

**Offen:** tatsächliche Pointerwerte und Recorddaten, Bedeutung aller Recordbytes, Kartenzuordnung, Listengrößen sowie Overlap-Priorität in realen Maps. Diese benötigen die ROM-/gamedata-Payload; fachliche Namen aus den Feldoffsets abzuleiten wäre unbelegt.

**Fundstellen:** `src/field/field_triggers.c` (`FieldRectSearch`, `$83:B66E/$B711/$B747`), `src/field/field_item_regions.c` (`REGION_LIST=$F000`, Record-Schritt 15), `src/field/field_record_search.c`.


## Verbindung der Rechtecklisten mit dem Map-Header

Der Map-Header-Lader erklärt, warum mehrere Feldsubsysteme dieselbe WRAM-Region `$7E:F000` lesen:

- Für normale Karten wählt `FieldLoadMapHeader` den Headerpointer aus der 3-Byte-Tabelle ab `$CF:FCBC` anhand von `MapID*3`; bei Cave-Map-Flag bit 0 nimmt er den Cave-Headerpointer aus WRAM.
- Er setzt als Ziel-/Indexwert `Y=$F000` und übergibt den ausgewählten Pointer dem Helper `$83:057D`. Danach lesen Map-Header- und Record-Consumer Daten aus `$7E:F000`.
- Direkt nach dem Laden liest `MapHeaderPublishObjectAttributes` den Startoffset aus `$7E:F016/F017`. Ab diesem Offset verarbeitet es 10-Byte-Records bis Sentinel `$FF`, kopiert Recordbytes `+7/+8` in die globalen Maprecord-Arrays und verwendet damit denselben F000-Bereich als Header-/Datensatzquelle.
- Die Rechteckscanner lesen Pointerfelder innerhalb dieser geladenen F000-Struktur (u. a. Offsets `$02/$06/$0A/$0C`). Die Item-Regionsfunktion verwendet den Pointer bei `$02`.

Damit ist der **Quell-/Ladezusammenhang** belegt: Die F000-Records sind pro ausgewähltem Mapheader verfügbar und werden danach von Objektattribut-, Rechteck- und Itemregionspfaden konsumiert. Der Helper `$83:057D` ist in diesem Quellmodul nicht rekonstruiert; genaue Headerlänge, Pointerwerte und konkrete Recordbytes bleiben ohne ROM-/gamedata-Payload offen. Auch die unterschiedlichen Listenschritte beweisen für sich kein gemeinsames Recordformat.

**Fundstellen:** `src/field/field_map_load.c` (`MapHeaderSource`, `$83:B5D3`, `$83:057D`, `$83:B635`), `field_triggers.c` (`$7E:F000`-Pointerlisten), `field_item_regions.c`, `docs/FUNCTION_INDEX.md` (Mapheaderpointer bei `$CF:FCBC`).


## F000-Pointerfelder und getrennte Recordfamilien

Die Verbraucher lesen aus demselben geladenen Mapblock, wählen aber verschiedene Pointerfelder und Recordformen:

| Verbraucher | Pointerquelle | Datensatzform aus dem Code | Nachweisbare Nutzung |
|---|---|---|---|
| Maprecord-Attribute im Headerloader | Startoffset aus `F016/F017` | 10 Byte; Sentinel im Byte 0; Felder +7/+8 | kopiert zwei Bytes in globale Maprecord-Arrays |
| Pending-Object-Setup | Pointeroffset aus `F028` | 3 Byte; Sentinel im Byte 0; Felder +1/+2 | Slotziel und X/Y für Pending-Object-Records |
| Punkt-Eventstart | Pointerfeldoffset aus X; Caller übergibt Suchschritt 3 | Sentinel im Byte 0; X/Y bei +1/+2 | Treffer an Probe-Koordinate liefert Recordbyte 0 als Eventlistenindex |
| Attributoverlay bit `$01` | Pointerfeld `F026` | Sentinel; Schritt 4; Werte +1/+2 | berechnet Zellindex und setzt Attributbit `$01` |
| Attributoverlay bit `$04` | Pointerfeld `F01E` | Sentinel; Schritt 3; Werte +1/+2 | berechnet Zellindex und setzt Attributbit `$04` |
| Stair-/Slope-Rechteck + Itemregion | Pointerfeld `F002` | Schritt 15; Rectangle-Suchfelder +1…+4; Itemregion prüft weitere Rectangles +5…+8 und +9…+12, Itembyte +13 | derselbe Pointer und Recordschritt, unterschiedliche Feldnutzung |
| Weitere Rechtecklisten | Pointerfelder `F006/F00A/F00C` | Schritt 9 bzw. 5 je Caller | Area-/Stair-Slope-/Eventrechteckprüfungen |

Damit ist für `F002` eine gemeinsame 15-Byte-Recordfamilie belegt: Die erste Rectangleprüfung nutzt +1…+4, während der Itemregion-Consumer zwei weitere mögliche Rechtecke und das Itembyte liest. Die Inhalte anderer F000-Pointerlisten sind eigenständige Recordfamilien und dürfen nicht mit dieser Struktur gleichgesetzt werden.

**Beleggrenze:** Die Werte der Pointerfelder und Records sind nicht ausgelesen. Für den Punkt-Eventstart wurde der von einem konkreten Caller gewählte Pointerfeldoffset noch nicht mapübergreifend inventarisiert. Die Recordform beschreibt ausschließlich die Quellzugriffe; sie benennt keine Questbedeutungen oder tatsächlichen Kartentrigger.

**Fundstellen:** `field_map_load.c`, `field_pending_initialization.c`, `field_event_triggers.c`, `field_attributes.c`, `field_triggers.c`, `field_item_regions.c`.


### Punkt-Eventpointerfelder im Mapheader

Die Punkt-Eventroutine vergleicht Probe-X/Y mit 3-Byte-Records (byte 0 = Eventlistenindex, +1 = X, +2 = Y). Caller setzen vor `$80:E7FA` den X-Offset des Pointerfelds; die Routine speichert Y, sucht mit Schritt 3 und stellt Y anschließend wieder her.

| Pointerfeldoffset X | belegter Caller |
|---:|---|
| `$1A` | `ObjectWakeOrApplyRecord` (`object_vm.c`) |
| `$1C` | Leader-Facing-Cell-Action (`field_leader_interaction.c`) |
| `$1E` | Object-Event-Probe-Jump (`object_vm.c`) |
| `$2A` | Object-Start-Interaction-Event (`field_object_motion_resources.c`) |

Bei Treffer wird Recordbyte 0 verdoppelt und als Y-Index an `FieldStartEvent` übergeben. So ist die Zuordnung vom Probe-Punkt zum Eventlistenindex im Source belegt; welcher konkrete Mapheader jeweils welche Einträge enthält, bleibt payloadabhängig.

Besonderheit: `$1E` ist auch das Pointerfeld, das `FieldBuildAttributes` für die 3-Byte-Attributliste mit Bit-`$04` verwendet. Beide Verbraucher lesen dieselbe Pointerquelle und denselben Recordschritt; das stützt ein gemeinsames Koordinatenlistenlayout. Dass jeder Eintrag in einer Karte gleichzeitig als Eventpunkt und Attributoverlay wirksam ist, folgt daraus ohne Mappayload nicht.

**Fundstellen:** `field_event_triggers.c`, `field_event_script.c`, `field_leader_interaction.c`, `field_object_motion_resources.c`, `actor/object_vm.c`, `field_attributes.c`.

### Spielerbewegung → Sonder-Schritt-Ereignis

Der gewöhnliche Bewegungsdispatch und der Eventstart sind nur in einem engen Zweig gekoppelt:

1. `Lufia2FieldHandlePlayerMovement` (`$83:BCC8`) prüft zuerst Feld-Control-Flags `$1C`; bei gesetztem Sperrbit-Set beendet es den Ablauf ohne Bewegungs-/Eventpfad.
2. Nach Schritt-/Zell-/Kollisionsprüfungen gelangt der interne `TryMovementRegion`-Pfad zur Richtungsprüfung. Wenn die aktuelle Eingaberichtung dem gespeicherten `WRAM_FIELD_FACING_CHANGE_MARKER` entspricht, wird `$83:BDFC` (`Lufia2FieldTryLeaderLowerStep`) aufgerufen. Dieser Sonderpfad wird also nicht als allgemeiner Eventcheck bei jedem Schritt aufgerufen.
3. `$83:BDFC` verlangt zunächst einen nichtnull `DP_REQUESTED_ACTION`, prüft über `$83:C0EF` und `$83:FB71` den aktuellen Schrittzustand und setzt nur bei internem Aktionswert `1` fort. Danach wird über die Richtungsindex-Tabelle ab `$83:BE33` ein Richtungsziel gewählt; bei Carry-clear endet der Sonderpfad ohne Eventstart.
4. Bei erfolgreicher Richtungsprüfung startet er `$80:E722` (`Lufia2FieldStartEvent`) mit `X=0`, `Y=2`. Damit wird Kartenlisten-Kontext `$00`, Schlüssel `$01` (`Y/2`) gesucht. Nach dem Start folgen Aktionswert `+8`, `$83:D350` und `$83:C7C7`; der Helper liefert Carry-set an die Bewegungsroutine zurück.
5. Die Bewegungsroutine wertet dieses Carry aus und beendet bei Carry-set mit `FinishPlayerMovement`; sonst fällt sie auf den normalen Blockierpfad zurück.

Das belegt die Kopplung eines speziellen Lower-Step-Requests an Listen-Schlüssel `$01` sowie den Kontrollfluss bis zur Bewegungsentscheidung. Der fachliche Name des Actionbytes `1`, die Einträge der Richtungs-/Maptabellen und das konkrete Kartenereignis bleiben ohne Payload offen. Es ist daher kein Beleg dafür, dass jeder blockierte Schritt ein Script startet.

Fundstellen: `src/field/field_player_actions.c` (`Lufia2FieldHandlePlayerMovement`, `TryMovementRegion`, `$83:BD74`-Zweig); `src/field/field_probe_dispatchers.c` (`Lufia2FieldTryLeaderLowerStep`); `src/field/field_event_script.c` (`Lufia2FieldStartEvent`); `docs/FUNCTION_INDEX.md` (`$83:BCC8`, `$83:BDFC`, `$80:E722`).


## Encounter-Actor nach Battle-Rückkehr

Für einen Feldkontakt wird der Contact-Class-Byte zusammen mit Actor-ID−$50 gesichert. Nach Battle-Rückkehr folgt bei Type 1 zuerst der Songcall mit dem Songwert aus $099D; danach wird die Actor-ID aus Resource+$50 erneut im Actorarray gesucht. Type 2 setzt Actor-Primary-Timer auf 2 und Flagbit $10. Andere Types setzen ActorState-Bit $04 und ActorFlags-Bit $20 und löschen die Map-Occupancy.

Die Hidebits passen zum Revealpfad: Reveal löscht ActorState-Bit $04 und bei Flagbit $20 auch dieses Flag, dann übergibt es Actor-ID−$50 an die Encountergenerierung. Das zeigt, wie ein Actor bei späterem Reveal wieder einen Encounterrecord erhält. Wann ein konkreter Actor erneut revealed wird und welche sichtbare Bedeutung die Contact-Class-Codes haben, bleibt ohne Map-/Eventpayload und Laufzeitprüfung offen. Details: [battle.md](battle.md).


### Type-2-Sperre gegen sofortigen Folgekontakt

Das von $8E:BAE7 gesetzte ActorFlagbit $10 blockiert die Touch-Prüfung: Lufia2FieldActorOverlapsPlayer verwirft Actor, wenn Maske $14 nicht null ist. Lufia2ActorPrimaryActionCore löscht das Bit $10 beim Start seines nächsten Primary-Action-Laufs. Damit ist eine Contact-Sperre bis zu diesem nächsten Lauf belegt. Der zusätzlich gesetzte Primary-Timerwert 2 ist sichtbar, seine konkrete Tickdauer/Timingbedeutung bleibt offen.
