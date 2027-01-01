# Mapobjekt-Records und Laufzeitplätze

**Arbeitsstand:** statische Quellcodeanalyse der Mapheader-/Pending-Object-Routinen  
**Beleggrenze:** Recordgrößen und Speicherflüsse stammen aus dem Source. Die Mapbytes pro Karte und ihre Bezeichnungen wurden nicht aus einer lokalen US-ROM extrahiert.

## Drei getrennte Recordkontexte

### A. Kartenheaderrecords: zehn Bytes

`Lufia2FieldLoadMapHeader` liest Headerrecords ab `Y=$F000`, bis Byte 0 `$FF` ist. Es rückt je Record um 10 Bytes vor und veröffentlicht Byte 7 und Byte 8 in zwei WRAM-Arrays mit je 224 Einträgen. Das ist ein Header-/Attributscan.

### B. Map-Objektpositionsliste: drei Bytes

`Lufia2FieldInitializePendingObjects` liest am durch `WRAM_FIELD_PENDING_OBJECT_LIST_OFFSET` angegebenen Offset aus `$7E:F000` eine Liste von Records mit 3-Byte-Schrittweite. Jeder Record:

- Byte 0: wird als Index/Slot `Y` der pending-X/Y/Flag/Record-Arrays verwendet,
- Byte 1: wird als X-Koordinate gespeichert,
- Byte 2: wird als Y-Koordinate gespeichert.

Byte 0 `$FF` beendet die Liste. Für jeden Eintrag wird der Flagbyte auf `$80` gesetzt und der Objektattribut-Probehelper bei `$83:FB51` aufgerufen. X nach dem Child wird als Mapping für diesen Pending-Slot gespeichert. Bei gesetztem `$F0`-Attributgate ist X der um `$10` gebiaste Maprecord-Key; bei gelöschtem Gate bleibt X der vom Zellwerthelper gelieferte Wert. Die Routine durchläuft die Liste und initialisiert anschließend Eventposition und Timer.

Die Pending-Arrays haben jeweils 48 Einträge; der Eventobjektpfad verwendet ebenfalls `EVENT_OBJECT_RECORD_COUNT=48`. Das ist ein struktureller Kapazitätshinweis aus der Implementierung, aber kein Beleg dafür, dass jede Karte 48 aktive Objekte enthält.

### C. Objekt-/Form-Placement-Listen

Der Eventobjekt-Helper `EventObjectCoversRow` sucht in `$7E:F000` mit Recordstride 15 in einer Liste bei Offset 2, wertet Placement-Column/-Row und Shape-ID aus und sucht anschließend in einer zweiten Liste ab Offset 4 mit Recordstride 10 nach Shapezeilen. Dieser Pfad fragt, ob ein Objekt dessen Platzierung/Shape eine Actor-Zeile abdeckt.

Das ist ein anderes Schema als die 3-Byte Pending-Positionsliste. Beide Routinen verwenden den WRAM-Bereich `$7E:F000`; das spricht für ein wiederverwendetes Mapdaten-/Arbeitsbufferfenster, dessen aktiver Inhalt und Pointerkontext je Phase wechseln. Die bloße gleiche Basisadresse macht die Schemas nicht identisch.

## Laufzeitzuordnung von Maprecord zu Zustand/Properties

Die Mapheader-Attributpublikation legt Record-Byte 7 und Byte 8 an `WRAM_FIELD_MAP_RECORD_BYTE7 + record[0]` und `WRAM_FIELD_MAP_RECORD_BYTE8 + record[0]` ab. `field_probe_records.c` definiert State/Properties-Basen jeweils als diese Arrays minus `$10`; bei gesetztem Attributgate wird mit X=Attributkey gelesen. So löst Key `record[0] + $10` genau die veröffentlichten Byte-7/Byte-8-Werte auf.

Der Object-VM-Verbraucher bestätigt diesen Bias: `ObjectChooseInteractionRecord` liest die State-/Property-Arrays relativ zur Basis minus `$10` mit dem ausgewählten Key. Bei dem Headerrecordpfad zieht er `$10` vom Key ab, bevor er mit Offsetslot `$16` und Stride 10 den Mapheaderrecord erneut sucht. Der Pending-Eventpfad in `field_event_objects.c` zieht ebenso `$10` von `WRAM_FIELD_PENDING_OBJECT_RECORD` ab, bevor er `Lufia2EventMapObject` aufruft. Damit ist der Source-Vertrag `pending key = mapheader record index + $10` belegt, wenn der `$F0`-Gate-Zweig den Key aus dem Zellattribut liefert. Die konkreten Mapbytes und der tatsächlich genommene Zweig pro Platzierung sind weiterhin unbekannt.

## Pending-Listenoffset: Loader-zu-Consumer-Vertrag

`WRAM_FIELD_PENDING_OBJECT_LIST_OFFSET` ist als `$7E:F028` definiert und wird in `Lufia2FieldInitializePendingObjects` als 16-Bit-X-Offset gelesen. Die Recordsuche startet danach bei `$7E:F000 + X`; dort erwartet der Consumer 3-Byte-Einträge `slot/X/Y` und Byte-0-Terminator `$FF`. Damit ist `$F028` im lokalen Vertrag ein relativer Offset in denselben `$F000`-Mapdatenpuffer, kein eigenständiger Zeigerbankwert.

`Lufia2FieldLoadMapHeader` wählt den normalen Headerpointer aus Map-ID-Tabellen oder den Cave-Headerpointer aus Cave-WRAM, setzt X auf diesen Quellpointer, Y auf `$F000`, lädt das erste Headerwort in A und ruft `$83:057D` auf. `Lufia2RamBlockMove` kopiert `A + 1` Bytes von X nach Y. Wenn der übertragene Block bis einschließlich Quelloffset `$28` reicht (erstes Headerwort `>= $28`), ist `$7E:F028` damit das kopierte Bytepaar von `header_pointer + $28`; die Länge und der konkrete Offsetwert pro authored Map bleiben ohne Headerbytes unbekannt. Die mapheaderbezogene Attributpublikation liest danach `$F016/$F017` und 10-Byte-Records, und `Lufia2FieldInstallMap` ruft später den Pending-Initializer auf `$83:B575` auf. Eine Suche nach dem symbolischen WRAM-Feld findet außer dem Consumer keinen separat benannten Writer. Das grenzt den Source-Pfad besser ein, beweist aber nicht, dass keine generische WRAM-Operation oder Child-Routine den Bereich dazwischen überschreibt; der genaue Lifetime-Nachweis und mapkonkrete Bytes bleiben offen.

Die gepinnte USA-Programmlisting enthält einen Aufrufpfad mit direkt aufeinanderfolgenden `JSL $83:B5D3` und `JSL $83:B53B` (Headerload, dann Mapinstall). Andere Listingstellen rufen Headerload ohne unmittelbaren Install-Aufruf oder mit weiteren Aufrufen dazwischen auf. Eine Literal-/Symbolsuche findet keinen expliziten `STA`/`STZ` auf `$7E:F028` in der Listingdatei; das ersetzt keine Analyse dynamischer Blockkopien, bankgemirrter Stores oder Child-Nebenwirkungen. Es belegt nur, dass kein zusätzlicher direkter Setter in dieser textuellen Suche sichtbar ist.

`tools/field_map_header_copy_pending_offset_test.c` setzt die Quellableitung in einem synthetischen integrierten Lauf um: echter `Lufia2FieldLoadMapHeader`, echter `$83:057D`-`Lufia2RamBlockMove`, echte `Lufia2FieldInitializeMapEvents`, echter Pending-Initializer und echte `$83:FB51`-Mapzellprobe. Ein `$60`-Byte-Header aus Bank `$90` wird nach `$7E:F000` kopiert; Headeroffset `$16` zeigt auf einen `$FF`-Headerrecordterminator bei `$F030`, und Headeroffset `$28` enthält `$0050`. An `$F050` folgt eine synthetische Pendingliste mit Slot 2, Koordinate `(4,5)` und `$FF`-Terminator. Die Probe liest die gesetzte Layerzelle und Metatile-Attribut `$21`; danach enthält Pending-Slot 2 X/Y=`4/5`, Flag `$80` und Key `$21`. Header- und Pending-Childreihenfolge, beide Terminatoren, `$F028`, Stack und Bank werden geprüft. Das verifiziert die lokale Kette vom Headercopy bis zum Pending-Key unter kontrollierten Bytes, nicht authored Maplänge, Koordinaten, Recordkey oder ROMparität.

`tools/field_map_header_copy_length_boundary_test.c` prüft zusätzlich die Kopierkante mit dem echten Headerloader/Block-Move für erste Headerwörter `$27/$28/$29`: Bei `$27` bleibt das vorinitialisierte Zielbyte `$F028` unangetastet; `$28` kopiert Quelloffset `$28` in `$F028`; `$29` kopiert zusätzlich das High-Byte aus Quelloffset `$29`. In allen drei Fällen bleibt der außerhalb des Kopierbereichs gesetzte `$F030`-Terminator verfügbar und der Loader stellt Bank/Stack wieder her. Das bestätigt das `A+1`-Boundaryverhalten auf synthetischen Headern, nicht dass authored Header eine bestimmte Länge oder ein gültiges `$F028`-Feld besitzen.

## Object-VM-Interaktionsbranch nach Maprecord-Key

`ObjectChooseInteractionRecord` in `actor/object_vm.c` nimmt den Key in A, speichert ihn in DP `$8B` und liest State/Properties aus `$7F:D296 + key` und `$7F:D376 + key` (entspricht Byte-7/Byte-8-Arrays minus `$10`). Die Source definiert diese Bedingungen:

| Bedingung (rohe Maske) | Folgender Sourcepfad |
|---|---|
| `state OR properties == 0` | Interaction beenden, `jump=false` |
| `state & $10 != 0` | `ObjectActivateInteractionRecord` |
| `state & $08 == 0` | `properties & $02` entscheidet `jump` beim Beenden |
| `state & $08 != 0` und `properties & $02 == 0` | Interaction beenden, `jump=false` |
| `state & $08 != 0` und `properties & $02 != 0` | Headerrecord über `key-$10`, Offsetslot `$16`, Stride 10 suchen; Byte `+5` gegen 2 prüfen; bei `>=2` `ObjectPushInteractionRecord`, sonst beenden |

Die Maske `$10` führt über Apply-Object-Record, Probe-/Bewegungsaufrufe und Eventstart in den Aktivierungspfad. Die Maske `$08`, Propertymaske `$02` und Headerbyte `+5` sind hier nur belegte Branchbedingungen. Ihre vollständige spielseitige Bedeutung und konkrete Rekordbelegung bleiben offen.

Der Key-to-event-data-Join ist weiter aufgelöst: `Lufia2EventMapObject` ruft `Lufia2FieldListSearch` mit Offsetslot `$16` und Stride 10 auf derselben `$7E:F000`-Recordbasis auf. Nach Treffer kopiert es Byte `+1` in `WRAM_FIELD_OBJECT_FLAGS`, Bytes `+2..+3` in das 16-Bit-Feld `WRAM_FIELD_OBJECT_SOURCE_X` und Bytes `+4..+5` in das 16-Bit-Feld `WRAM_FIELD_OBJECT_WIDTH`. Damit ist der in `ObjectChooseInteractionRecord` geprüfte `header byte +5` das obere Byte des geladenen 16-Bit-Width-Felds; `>=2` entspricht dem rohen unsigned Schwellwert `WRAM_FIELD_OBJECT_WIDTH >= $0200`. Das benennt die Code-Verbindung, aber nicht die Einheiten oder die spielseitige Bedeutung von Source-X/Width.

### Nachgelagerte Nutzung der Eventfelder

- `EventPlaceCopyTiles` verwendet `WRAM_FIELD_OBJECT_SOURCE_X/Y` als Quellkoordinaten für einen Tilekopierpfad.
- `Lufia2FieldMarkRegionObjects` läuft im 8-Bit-A-Modus und berechnet mit `pending_object_X + low8(WRAM_FIELD_OBJECT_WIDTH)` die rechte Grenze sowie `pending_object_Y + object_height + 1` die untere Grenze; beide Additionen speichern die 8-Bit-Ergebnisse. Es scannt die 48 Pending-Slots rückwärts; nur Slots mit gesetztem Vorzeichenbit im Flagbyte und X/Y innerhalb der danach verwendeten unsigned Grenzen (`left <= X < right`, `top <= Y < bottom`) erhalten zusätzlich Pending-Flagbit `$01`. Der Vergleichspfad hat keinen separaten Wraparound-Intervallzweig; bei überlaufenden Grenzen ist das Resultat die normale Bytevergleichsfolge, nicht eine bestätigte toroidale Regionsemantik. `tools/field_mark_region_objects_test.c` führt die Routine direkt auf synthetischem Speicher aus: Ein Fixture prüft linke/obere inklusive und rechte/untere exklusive Kanten, aktives/inaktives Flag, Slots 0 und 47 sowie das gesetzte Ergebnisbit `$81`; ein zweites prüft den 8-Bit-Überlauf der rechten Grenze und bestätigt, dass daraus keine toroidale Trefferregion entsteht. Das testet die Routine isoliert, nicht den vollständigen `$02`-Aufruferpfad oder authored Maprecords.
- `Lufia2FieldUpdateEventObjectRegion` prüft Event-Record-Flags `$02` für Mark/Remove/Restore der Regionobjekte und Maske `$22` für den Attribute-Refresh-Pfad. `Lufia2FieldCopyEventObjectRegion` nutzt ebenfalls Maske `$22` für den Refreshpfad.
- Save/Restore-Routinen kopieren Position, Source-X, Width und Flags in einen temporären Saved-Object-Region-Block und zurück; diese WRAM-Felder sind daher veränderbarer Arbeitszustand und nachgelagerte Event-Operationen können die frisch aus dem Maprecord geladenen Werte überschreiben.

Die Bitmasken sind anhand ihrer jeweiligen Aufrufstellen dokumentiert. Die geometrische Rolle von Width und die Kopiernutzung von Source-X sind im Source direkt sichtbar; konkrete Einheiten, Flagsprache und Mapbelegung bleiben offen.

## Weitere direkte Verbraucher von Byte 7/8

Der Consumer-Abgleich im Source zeigt folgende konkrete Tests. Die Bitnamen bleiben absichtlich neutral:

| Recordbyte | Maske | Caller und beobachtete Wirkung |
|---|---:|---|
| Byte 7 / `state` | `$01` | `EventOpCellType`/`BranchOnCellType`: bei gesetztem `$F0`-Attributgate wird der Statewert über den Maprecord-Key gelesen und Bit 0 für die Eventopcode-Paare `GOTO_IF_CELL_TYPE_BIT0` / `GOTO_UNLESS_CELL_TYPE_BIT0` geprüft; bei gelöschtem Gate liefert der Probehelper A=`0`. |
| Byte 7 / `state` | `$02` | `ObjectProbeDirectionJump`: bei gelöschtem Bit wird ein 3-Byte-Pointrecord gesucht und dessen Probe kann zum `DX`-Jump führen; bei gesetztem Bit wird dieser Suchpfad übersprungen. `ObjectWakeOrApplyRecord`: bei gesetztem Bit werden Pending-X/Y gesetzt und `Lufia2FieldApplyObjectRecord` mit Aktionsbyte 2 aufgerufen. |
| Byte 7 / `state` | `$20` | `ObjectApplyProbedRecord`: bei gesetztem Bit wird `Lufia2FieldApplyObjectRecord` mit Aktionsbyte 1 aufgerufen. |
| Byte 7 / `state` | `$08`, `$10` | `ObjectChooseInteractionRecord`: steuern die zuvor dokumentierten Interaktionszweige. |
| Byte 8 / `properties` | `$02` | `ObjectChooseInteractionRecord` wählt damit je nach State den Jump-Endpfad oder den Headerbyte-`+5`-Push-Test. |
| Byte 8 / `properties` | `$04` | `ObjectReactToMapRecord` ruft `ObjectTriggerLeaderReaction` nur auf, wenn dieses Bit gesetzt ist. In `ObjectReactToMovement` wird es bei gesetztem `WRAM_FIELD_CONTROL_FLAGS`-Bit `$04` zum `compare_height`-Gate. |
| Byte 8 / `properties` | `$02` | In `ObjectReactToMovement` startet das Bit bei `compare_height=false` den Eventpfad. |

`Lufia2FieldProbeObjectAttributes` liefert die zusammengeführten Byte-8-/Byte-7-Werte für den Movement-Caller; die separate `Lufia2FieldProbeObjectProperties`-Routine hat im geprüften Source keinen direkten Aufruf. Der Event-Cell-Type-Opcode liest den Statebyte-1-Fall über denselben Key-/Gate-Vertrag. Diese Callsite-Inventur ordnet nur Branchwirkungen zu. Sie beweist weder gegenseitig ausschließende Bitfelder noch vollständige Gameplay-Namen, alle möglichen Callpfade oder konkrete Datenbelegung.

## WRAM-Alias mit World-Scene-Streams

`WRAM_FIELD_MAP_RECORD_BYTE8` beginnt bei `$7F:D386` und hat 224 Byte; sein letzter Slot liegt bei `$7F:D465`. `world_scene_layout.c` definiert `SCENE_WINDOW_STREAMS` ab `$7F:D400` mit deklariertem Bereich `$800` Byte. Damit überlappt der deklarierte Streambereich physisch die ersten `$66` Bytes des Properties-Arrays (Maprecord-Indizes `$7A..$DF`, biasierte Keys `$8A..$EF`). Die sichtbaren Resetstores schreiben unter anderem `$7F:D400`; diese Adresse ist Properties-Slot 122.

Das belegt eine WRAM-Aliasbeziehung, aber keinen gleichzeitigen Datenkonflikt. Der World-Scene-Code läuft nur bei seinem `WorldSceneResourceEntry`-Gate; die Source-Auszüge belegen hier nicht, ob die Byte-8-Werte zu diesem Zeitpunkt noch live gebraucht werden oder vorher ersetzt/nicht geladen wurden. Weitere Ziele innerhalb des deklarierten Streambereichs können außerhalb des Properties-Arrays liegen. Die Phasen-/Lebensdauerfrage bleibt offen und ist für vollständige WRAM- und Szenen-Rekonstruktion relevant.

### Push-Zweig: Pending-Slot, Zielprüfung und Actor-Aktualisierung

Wenn `byte[header+5] >= 2`, ruft der Object-VM-Pfad `Lufia2FieldFindPendingObject` mit den bereits in DP `$9F/$A0` bereitliegenden Probe-Koordinaten auf. Der Finder scannt die 48 Pending-Slots (`0..47`, `WRAM_FIELD_PENDING_RECORD_X_COUNT`) und vergleicht X und Y byteweise; Treffer gibt Slotindex X mit Carry clear zurück, kein Treffer setzt Carry und gibt die Anzahl zurück. Die Object-VM legt den Suchwert in `$7F:D0BE` ab und ruft danach `Lufia2FieldPushPendingObject`.

Der Push-Handler liest aus dem gewählten Pending-Slot X/Y und den gespeicherten Key, schreibt `key-$10` als Event-Object-ID und prüft das Ziel über `EventCanPushObjectBody`. Diese Prüfung sichert Ausgangsprobe/Tilehöhe, führt eine Schrittprobe aus und ruft die sekundäre Probe auf. Bei gesetztem Carry wird `allowed=false`; sonst prüft sie Map-Attributbit `$80`. Ist das Bit aus, testet der Ground-Pfad `Lufia2ActorStepBlockedBody`, den Zellwert (Werte `$01` und `$09` passieren diese Wertvergleiche) und die Gleichheit der Tilehöhen. Rohwertnamen und Zweck bleiben unbekannt.

Nur bei `allowed=true` claimt der Handler den Actor, trägt seinen Slot in `EVENT_LISTED_ACTOR_SLOTS` ein, setzt Tileposition, aktualisiert Attribute und stößt Actor-Aktionen an. Bei `allowed=false` wird dieser Aktualisierungsblock übersprungen; der Handler kehrt dennoch normal zurück. Der aufrufende Object-VM-Pfad prüft nach Rückkehr kein separates Push-Ergebnis, läuft über `ObjectFollowerOffsets` weiter und beendet die Interaktion mit `jump=true`. Ob und wie ein späterer Actor-/Scriptpfad den abgelehnten Push sichtbar behandelt, ist damit nicht beantwortet.

### Apply-Record-Übergang und Tile-Refresh

Der `$10`-Statepfad ruft `Lufia2FieldApplyObjectRecord` mit Aktionsbyte `3` auf. Die Funktion sucht den Headerrecord über `key-$10`, Offsetslot `$16`, Stride 10. Headerbyte `+6 == $FF` überspringt Actor-Spawn; andernfalls wird diese Byte-ID an `Lufia2ActorSpawnFromId` übergeben, und anschließend werden Aktionsbyte sowie Probe-X/Y in den neuen Actor-Slot geschrieben und dessen Fine-Position skaliert.

Danach prüft `ObjectTransitionUpdatePending` Headerbyte `+9`. Bei `$FF` endet dieser Update-Teil. Sonst wird das Byte als Update-Record-ID gespeichert und ein Pending-Slot über Probe-X/Y gesucht. Nur wenn der Slot gefunden wurde, schreibt `ObjectTransitionPreparePending` `ID+$10` in dessen Pending-Key und sucht den Headerrecord erneut. Falls Byte `+7 OR +8 == 0`, setzt es die Pending-X/Y des gefundenen Slots auf `$FF` und dessen Flags auf `0`; bei nichtnulligem OR lässt es diese Felder stehen. Unabhängig davon, ob ein Slot gefunden wurde, folgt danach `Lufia2FieldUpdatePlacedObject` und `Lufia2FieldClearPendingOccupancy` für die Update-ID.

Der Updatepfad lädt den platzierten Objectrecord, verschiebt den Pending-Y-Wert anhand der aktuellen Object-Höhe, kopiert Tiles, rendert Objekt-Layer, löscht ein Tilebit, erhöht die Object-Höhe und aktualisiert Attribute. `ClearPendingOccupancy` berechnet eine Mapzelle aus Pending-X/Y und Höhe und löscht dort Attributbit `$08`. Das sind Source-Schreibpfade; welche realen Maprecords und IDs diesen Übergang auslösen, bleibt ohne passende ROM-Daten offen.

Damit ist im Source ein Runtimepfad belegt:

`Mapheaderrecords → Attribute-Arrays → Objekt-/Pending-Probe → Record-State/Properties`

Ein konkreter Verbraucher ist inzwischen bestätigt: `actor/object_vm.c` prüft bei der Reaktion des Object-Actors auf ein Maprecord Bit 4 von `WRAM_FIELD_MAP_RECORD_BYTE8`; ist das Bit aus, springt der Ablauf über die Reaktionslogik hinweg, sonst folgt `ObjectTriggerLeaderReaction`. Das belegt Bit 4 als Gate dieser Reaktion, nicht die Bedeutung der übrigen Bits.

Die Script-Opcode-Bitmap `WRAM_FIELD_OBJECT_STATE_BITS` ist ein separater Zustandspool. Ihre IDs werden in Byteindex `id >> 3` und eine Bitmaske aus `$80:BE45[id & 7]` zerlegt; Test/Set/Clear greifen auf diesen Pool zu. Nicht mit dem Mapheader-Byte-7 State-Array verwechseln.

Im geprüften Source werden die Maprecord-Byte-7/Byte-8-Arrays explizit nur von `MapHeaderPublishObjectAttributes` beschrieben; dort werden die Headerbytes 7 und 8 an Recordindex `+ record[0]` kopiert. Die Event-Opcode-Routinen lesen diese veröffentlichten Bytes, ändern aber stattdessen den separaten `WRAM_FIELD_OBJECT_STATE_BITS`-Pool. Dieser Pool umfasst neun Bytes im Save-State-Transfer. Die Bitroutine berechnet den Byteindex als `id >> 3` und prüft ihn nicht gegen neun; innerhalb des gespeicherten Pools liegen damit IDs `0..71`. Ob höhere IDs in authored Eventdaten vorkommen, ist ohne ROM-/Tabellenwerte offen.

`Lufia2FieldResetObjectAnimation` schreibt in seinem Bitpool-Loop die Bytes 0 bis 7 (jeweils über ein 8-Bit-Store), nicht Byte 8; sein Wert kommt aus `cpu->direct_page`. Ob/wo Byte 8 vor oder nach diesem Helper anderweitig initialisiert wird, bleibt offen. Der Text-Party-Dispatcher routet außerdem den Helper `$83:8AC9` (Bit-Test) durch seine Child-Service-Tabelle.

### Event-/Textoperand für Object-Bit-IDs

Der Eventoperandhelper `$83:E9B0` dekodiert ein Byte so: `$00..$BF` bleibt unverändert; `$C0..$FA` wird durch Subtraktion von `$C0` zu `$00..$3A`; `$FB..$FF` wechselt in den Eventvariablenpfad. Dieser lädt einen variablen Bytewert; danach wird `$C0..$DF` auf `$00..$1F` abgebildet, während `$E0..$FF` unverändert bleibt. Der statische Ergebnisbereich des Pfads ist daher weiterhin `$00..$FF`; konkrete gespeicherte Variablenwerte fehlen. Damit können Eventoperanden außerhalb der Pool-ID-Spanne `$00..$47` entstehen. Der Text-Party-Befehl `TEST_OBJECT_BIT` liest ein folgendes Byte direkt und ruft denselben Bit-Testhelper auf; ein data-seitiges Limit ist nicht sichtbar.

Das ist eine Quellcode-Reichweitenwarnung, keine bestätigte Beschädigung: Ohne ROM-Event-/Textdaten ist nicht belegt, ob tatsächlich IDs über `$47` aufgerufen werden, ob ein überlappender Bereich absichtlich genutzt wird oder ob eine zusätzliche Laufzeitkonvention die Werte begrenzt. Für Tests wäre ein synthetischer ID-Sweep nützlich, aber er könnte authored Datenreichweite nicht ersetzen.

Die tatsächliche semantische Bedeutung aller übrigen Bits und Headerbytes erfordert weiteren Konsumentenabgleich und konkrete ROM-Datensätze. Die neutralen Namen „state“ und „properties“ sind Arbeitsnamen aus den WRAM-Feldern und kein vollständiges Designschema.

## Abgegrenzte Fakten

- Headerattribute: 10-Byte-Records, Terminator in Byte 0, Bytes 7 und 8 werden veröffentlicht.
- Pending-Positionsliste: 3-Byte-Records (Slotindex, X, Y), Terminator im ersten Byte.
- Pending-Runtimeplätze: 48 Einträge.
- Objekt-Shape-Abfrage: zwei weitere Listen mit Strides 15 und 10.
- Objekt-State/Properties werden über Maprecordindizes und Pending-Recordindizes adressiert.
- `$7E:F000` wird von mehreren Map-/Eventroutinen als Record-/Arbeitsbereich verwendet; aktive Recordform ist vom aktuellen Loader-/Scriptkontext abhängig.

## Offene Verknüpfungen

1. Für jede Map konkrete Headerpointer und Recordbytes mit ROM belegen.
2. Den pro Map kopierten Wert bei `$F028`, die Länge dieses Kopierblocks und mögliche Überschreibungen bis zur Pending-Initialisierung belegen.
3. 10-Byte-Headerrecord, 3-Byte Positionsrecord und Shape-/Placement-Listenindex auf ein gemeinsames Objekt-ID-System abbilden.
4. Record-State/Properties-Bits nur anhand aller Leser/Schreiber benennen.
5. Die 48er Laufzeitkapazität gegen reale Kartenlisten und Overflowfälle prüfen.

## Quellen

- `lib/lufia2-decomp/src/field/field_map_load.c`
- `lib/lufia2-decomp/src/field/field_pending_initialization.c`
- `lib/lufia2-decomp/src/field/field_probe_records.c`
- `lib/lufia2-decomp/src/field/field_event_objects.c`
- `lib/lufia2-decomp/src/field/field_internal.h`
- `lib/lufia2-decomp/src/system/wram.h`

`tools/field_pending_object_search_test.c` führt den tatsächlichen 48-Slot-Finder auf einem synthetischen Bus aus. Die 48 Trefferpositionen werden einzeln geprüft; bei doppelten Koordinaten gewinnt der früheste Slot 3 vor Slot 47. Ein vollständiger Fehlschlag kehrt mit X=48 und Carry gesetzt zurück. Alle 50 Prüfungen kontrollieren zusätzlich Rückkehradresse und CPU-/Stackzustand. Die Koordinaten sind Fixtures und belegen keine konkreten Kartenbelegungen.

`tools/field_pending_object_state_test.c` setzt den Finder mit `Lufia2FieldPendingObjectState` zusammen. 48 Fixtures ordnen jeden Koordinatenslot einem eigenen pending-record-byte und einem synthetischen State-Byte zu; ein 49. Fall prüft den Suchfehler. Die tatsächliche Routine liefert in allen Fällen den erwarteten Slot/State beziehungsweise den Miss-Carry zurück und stellt Stack, PB/DB und Breiten wieder her. Die gesetzten Record- und Statewerte sind keine Originaltabellen.

`tools/field_pending_initializer_clear_test.c` führt die tatsächliche Initialisierung mit einer leeren Liste aus und prüft 241 Bytes plus Kind-/Rückkehrzustand. Die Tile-Payload (48×4 Bytes) wird nullgesetzt. Koordinaten werden auf `$FF`, Pending-Flags auf `$00` gesetzt; die 16-Bit-A-Breite aus `ClearPendingObjectTiles` wirkt in die anschließende Koordinatenroutine hinein. Das erklärt deren Y-Schritte in Vierergruppen und löscht alle 48 Slots, nicht nur die Offsets gleicher Parität. Die separate Pending-Record-ID-Tabelle wird von dieser Routine nicht gelöscht; gelistete Einträge werden beim Recordscan geschrieben. Eine map-übergreifende Aussage über spätere Child- oder Resetpfade folgt daraus nicht.

`tools/field_pending_initializer_records_test.c` führt den tatsächlichen Initializer mit einer Liste an Offset `$0100` aus: drei 3-Byte-Records (Slots 2, 47 und 23) plus ein Randfallrecord mit Slot-ID 48, gefolgt von `$FF`. Für jeden Eintrag läuft im Child die echte `$83:FB51`-State-Probe zusammen mit `Lufia2ActorReadMapCellValue`, Layer-Offset- und Zellindexpfad. Der synthetische Bus bildet die 65816-Multiplikatorregister für `Y * section_width` ab. Bei Attributwerten `$21/$2E` ist das `$F0`-Gate gesetzt; die Probe überträgt den jeweiligen Attributwert in X und der Initializer speichert diesen Key. Bei `$0A` ist das Gate nicht gesetzt; die Probe lässt X am Metatile-Attributtabellenindex und der Parent speichert dessen Low-Byte `$22` via 8-Bit-`TXA`. Der Slot-48-Fall wird nicht abgewiesen: X[48] schreibt auf Y[0], Y[48] auf Pending-Object-Record[0], der Key auf Pending-Object-Record+48 und Flags[48] auf `WRAM_FIELD_OBJECT_SPRITE_ALLOCATION[0]`. Das belegt den synthetischen WRAM-Schreibfluss über die 48er-Kapazität, nicht einen authored Listenfehler. Alle 56 Prüfungen passieren. Multiplikatorverhalten im Test ist ein kontrolliertes Registermodell, kein Hardware-/ROM-Lauf. Unbelegte reguläre Slots behalten nach dem Clear X/Y=`$FF`, Flags=0 und ihre alten Record-ID-Bytes. Danach laufen Eventstart `$80:E722` und Timer-Child `$80:CBAE` in dieser Reihenfolge.

`tools/field_pending_slot_id_sweep_test.c` setzt den tatsächlichen Initializer mit kontrollierten Probe-/Event-/Timer-Children separat für jede nichtterminierende Byte-ID `$00..$FE` auf. Alle 255 Fälle kehren normal zurück und schreiben X/Y/Flag/Key an den Adressen `array_base + slot` (CPU-Index bleibt 16-bit). Der Sweep belegt damit die gesamte synthetische Eingabedomäne und lineare WRAM-Adressierung; er zeigt keine authored Mapliste oder echten Laufzeitwerte. Zusammen mit obigem Slot-48-Aliasfall bleibt die Daten-seitige Einhaltung der 48er Kapazität offen.
