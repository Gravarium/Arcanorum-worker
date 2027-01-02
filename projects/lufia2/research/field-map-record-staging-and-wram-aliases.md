# Map-Record-Staging und WRAM-Aliasgrenzen

**Arbeitsstand:** statische Quellcodeanalyse des gepinnten Checkout  
**Prüfumfang:** kein ROM-Bytevergleich und kein Laufzeittest.

## `$7E:F000` ist eine Basisadresse, kein globaler Recordtyp

Mehrere unabhängige Module referenzieren denselben WRAM-Bereich `$7E:F000` unter unterschiedlichen lokalen Konstanten und für unterschiedliche Zwecke:

| Codepfad | Lokaler Name | Verwendung im Quellcode |
|---|---|---|
| `field_record_search.c` | `FIELD_RECORD_STORAGE` | Punkt- und Rechtecksuche; callerbestimmte Schrittweite; Punkt-X/Y an `+1/+2`, Rechteckgrenzen an `+1..+4` |
| `field_event_triggers.c` | `EVENT_RECORD_STORAGE` | Selektorbyte plus Probe-X/Y für Interaktionstrigger |
| `field_pending_initialization.c` | `MAP_OBJECT_RECORDS` | 3-Byte-Objektrecords mit `$FF`-Ende; Positionen werden in Pending-Object-State übertragen |
| `field_map_load.c` | Headerbasis über `$F000` | mapheaderabhängige 10-Byte-Recorditeration und Objektattribute |
| `field_scene_actor_records.c` | `SCENE_RECORD_STORAGE` | Szene-/Actor-Records, die über eigene Recordindizes ausgewählt werden |
| `field_object_transition.c`, `field_animation_regions.c`, weitere | jeweilige Modulkonstanten | Header-, Regions- bzw. Objektzustandsdaten |

Die belegbare Aussage lautet: `$7E:F000` ist ein kontextabhängiger Staging-/Recordbereich, dessen Records durch Aufrufer, Offset und Phase interpretiert werden. Gleiche Basisadresse bedeutet nicht gleiche Recordsemantik. Ob einzelne Pfade dieselben Bytes nacheinander überschreiben oder auf unterschiedliche, über Offsets ausgewählte Bereiche zugreifen, muss pro Loader und Aufrufpfad geprüft werden.

## Mapheaderpfad

`Lufia2FieldLoadMapHeader` wählt zunächst die Headerquelle: Bei gesetztem Cave-Map-Flag nimmt `MapHeaderSource` Pointer und Bank aus dem Cave-Header-WRAM; sonst bildet die Routine den Map-ID-Index und liest Pointer/Bank aus Tabellen ab `$CFFCBC/$CFFCBE` (im Source als Adressen `$CFFCBC` und `$CFFCBE`). Danach setzt sie Y auf `$F000`, liest das erste Headerwort in A und ruft `$83:057D` auf. Das Dispatch-Manifest bindet `$83:057D` an `Lufia2RamBlockMove`: Der Block-Move kopiert `A + 1` Bytes von X nach Y unter Nutzung der Bankoperanden im RAM-Move-Stub. Der Copy-Vertrag ist damit im gepinnten Source belegt; die Bedeutung des ersten Headerworts als Datenfeld ist nicht benannt.

Danach liest `MapHeaderPublishObjectAttributes` Daten im `$F000`-Arbeitsbereich: Headerfelder bei `$F016/$F017` dienen als Start-/Indexwerte, und der Recordlauf verwendet 10-Byte-Schritte. Aus jedem Record werden Bytes `+7` und `+8` in den veröffentlichten Map-Recordbereich kopiert. Anschließend folgen weitere map-load-Aufrufe für Event-/Object-Initialisierung.

Für die Startpositionssuche ist der Offsetslot `$F00E/$F00F` gesondert belegt: `$80:C05C` ruft `$80:BFAA` mit X=`$0E`, Schlüssel `$06` und Schrittweite `$03` auf. `$80:BFAA` liest das 16-Bit-Offsetwort aus `$7E:F00E` und scannt danach Schlüssel/X/Y-Tripletts ab `$7E:F000 + Offset`; `$FF` beendet die Liste. Der Map-2-Slotwert und die Zielrecordbytes sind nicht verfügbar. Damit ist der Slot-/Scanvertrag geklärt, nicht jedoch die konkrete Map-2-Startposition.

Weitere feste Aufrufer belegen, dass X einen 16-Bit-Offsetslot und der gepackte A-Wert Schlüssel plus Recordstride liefert. Die Tabelle zeigt ausgewählte Quellverträge, nicht alle dynamischen BFAA-Aufrufstellen:

| Caller / Funktion | Offsetslot | Stride | Nachgeschalteter Gebrauch |
|---|---:|---:|---|
| `$80:C067` / `Lufia2SceneReadActorCell` | `$0E` | 3 | Record `+1/+2` → Actor-Zelle X/Y |
| `$80:C024` / `Lufia2SceneReadActorAttributes` | `$10` | 8 | Position, zwei 16-Bit-Attributfelder und Präsentationsbyte |
| `$80:C09A` / `Lufia2SceneReadActorPair` | `$14` | 5 | Record `+1` → Positionsfeld, `+3` → Auxiliary-Feld |
| `$80:E919` / `Lufia2FieldLookupEventActor` | `$22` | 3 | Event-Actor-Key-Lookup in der mapbezogenen Actorliste |
| `$80:E51D` / Event-Area-Transition | `$06` | 9 | Gefundenen Area-Record an den Area-Übergang übergeben |
| `$83:8B47` / `Lufia2FieldLoadObjectRecord` | `$16` | 10 | Objektrecord-Flags, Source-X und Breite |
| `$83:87B2` / `Lufia2FieldLoadObjectActionHeader` | `$26` | 4 | Pending X/Y und Regionsrecord-ID |
| `$83:8852` / `Lufia2FieldLoadObjectControlHeader` | `$02` | 15 | Pending X/Y, Regionsrecord-ID und Control-Kind |
| `$83:8881` / `Lufia2FieldLoadObjectRegionHeader` | `$04` | 10 | Objektflags |

Die verschiedenen Slots/Strides sind callerbelegt. Die Tabellenwerte an diesen Slots und die konkreten Recordinhalte pro Map bleiben Datenfragen.

## Mapheader-Offset `$F028` und Pending-Object-Aufbau

`Lufia2FieldInitializePendingObjects` liest `WRAM_FIELD_PENDING_OBJECT_LIST_OFFSET` direkt aus `$7E:F028` und verwendet den Wert als Startoffset in den Headerbereich `$7E:F000`. Das ist ein eigener direkter Offsetslot, kein BFAA-Aufruf. Die Routine läuft mit 3-Byte-Schritten bis ein führendes `$FF` erscheint. Pro Record benutzt sie Byte 0 als Y-Index in den Pending-Object-Arrays und kopiert Bytes `+1/+2` als X/Y-Koordinaten in die Pending-Positionstabellen. Sie setzt dabei das Pending-Flag `$80`, stellt die Quellkoordinaten in DP `$8F/$91` bereit und ruft `$83:FB51` (`Lufia2FieldProbeObjectState`) auf. Dieses Child liest den Metatile-Attributwert an der Probe-Zelle und prüft per `BIT #$F0` dessen oberes Nibble. Bei gesetztem Gate kopiert es den Attributwert nach X und lädt A aus `OBJECT_RECORD_STATE + X`; da `OBJECT_RECORD_STATE` gleich `WRAM_FIELD_MAP_RECORD_BYTE7 - 16` ist, wird das State-Array mit dem Index `Attributwert - $10` adressiert. Bei gelöschtem Gate liefert es A=`0` und lässt X aus der Zellwertsuche bestehen. Der Pending-Initializer speichert anschließend X in `WRAM_FIELD_PENDING_OBJECT_RECORD`, nicht den A-State. Damit ist X branchabhängig: Bei gesetztem Gate ist es der Attribut-/Recordkey, andernfalls bleibt es der vom Zellwerthelper gelieferte X-Wert. Welche dieser Fälle die authored Map-Records tatsächlich liefern, ist ohne Mapdaten offen.

Der Pending-Key ist durch weitere Verbraucher eingegrenzt. `MapHeaderPublishObjectAttributes` legt Byte 7/8 aus jedem 10-Byte-Headerrecord am Arrayindex `record[0]` ab. Bei gesetztem `$F0`-Gate liefert `$83:FB51` als X den Zellattributkey. Der Object-VM-Pfad adressiert State/Properties bei `Arraybasis - $10 + X` und zieht `$10` ab, bevor er den 10-Byte-Headerrecord über Offsetslot `$16` nachschlägt; der Event-Pending-Pfad zieht denselben Bias vor `Lufia2EventMapObject` ab. Das belegt die erwartete Zuordnung `Pending-Key = Headerrecord-Index + $10` für den Gate-Zweig. Ob alle authored Pending-Positionen diese Gate-Form nutzen, bleibt ohne konkrete Mapbytes offen.

Damit ist der Quellpfad vom Mapheader-Offset `$F028` über Pending-Key bis zu den Headerrecord-/Eventverbrauchern belegt. Konkrete Koordinaten, Recordkeys und der genommene Probe-Zweig pro Map bleiben offen.

Das unterscheidet den mapheaderbezogenen 10-Byte-Lauf von dem punktbasierten 3-Byte-Suchvertrag aus dem [Triggerbericht](field-event-trigger-and-condition-paths.md). Der Quellcode belegt die verschiedenen Interpretationen, aber ohne konkrete ROM-Records ist nicht geklärt, welche Tabellenabschnitte im selben Mapheader auf welche Aufrufer zeigen.

## Konsequenz für Rekonstruktion

- Kein globales C-Struct für `$7E:F000` aus einem einzelnen Caller ableiten.
- Jeden Recordvertrag an Loader, Offset, Schrittweite, Sentinel und konsumierenden Caller binden.
- Den 3-Byte-Interaktionsrecord, 10-Byte-Mapheaderrecord und Scene-/Object-Recordfamilien getrennt dokumentieren.
- Vor einer Aussage zu Überschreiben/Lebensdauer die vollständige Map-Load-Aufrufreihenfolge und konkrete Datenpointer aus ROM oder einem geprüften Extrakt nachweisen.

## Bestätigt vs. offen

**Bestätigt aus Source:** verschiedene lokale Recordfamilien teilen die Basis `$7E:F000`; `Lufia2FieldLoadMapHeader` wählt normale oder Cave-Headerquelle, setzt den Zielbereich auf `$F000`, ruft `$83:057D` auf und iteriert anschließend mapheaderbezogene Records in 10-Byte-Schritten; Pending-Object-Initialisierung liest eine Recordliste in 3-Byte-Schritten; der Interaktionstrigger nutzt einen 3-Byte-Punktrecordvertrag.

**Offen:** konkrete Headerbytes und Offsetfelder für jeden Maptyp, die semantische Benennung der internen Headerfelder, genaue Überlagerungs-/Lebensdauerreihenfolge und ursprüngliche Map-/Event-/Scene-Verknüpfungen.


## Scene-Grafik-Records sind ein eigener Recordpfad

`IndexSceneRecords` in `field_scene_graphics.c` liest für normale Maps zunächst ein Byte aus `$CFFBA6 + mapID`. Null bedeutet in diesem Codepfad „keine Scene-Resource-Liste“; sonst wird der Wert um eins verringert und mal zwei als Index in `$CFFC98` verwendet. Bei Cave-Maps kommt der Listenpointer stattdessen aus `WRAM_CAVE_SCENE_RECORD_LIST`. Beide Pfade setzen anschließend DB `$A1` für den Ressourceninhalt.

Am Ressourcenpointer liest der Code bei Offset `+2` ein Byte und maskiert es mit `$7F` als Schleifenzähler. Ab Resource-Offset `+3` folgen 16-Bit-Offsets; für jeden Eintrag wird der Resourcepointer zum Offset addiert. Die Routine speichert den daraus gebildeten Datensatzpointer in `WRAM_FIELD_SCENE_RECORD_OFFSETS` und kopiert zwei Headerbytes aus dem Recordanfang in `WRAM_FIELD_SCENE_RECORD_HEADER_WORDS`. Nach den Einträgen schreibt sie einen Nullterminator in die Offsetliste. Der Zweck des unmaskierten Count-Bits und die konkreten Headerfeld-Semantiken sind nicht aus diesen wenigen Zeilen allein ableitbar.

Dieser `$A1`-Scene-Grafikpfad unterscheidet sich von den mapabhängigen Dialog-Szenenrecords, deren Basis/Bank in `field_bootstrap.c` aus `$87:8010/$87:8012` berechnet wird. Er unterscheidet sich ebenso von Feld-Eventscript-Offsets ab `$8F:8000` und Object-Condition-Listen ab `$91:B8B5`. „Scene“ bezeichnet hier mehrere Quellsubsysteme; die Datenblöcke sind nicht als ein gemeinsames ROM-Recordformat zu behandeln.

**Gesichert:** Map-ID-/Cave-Verzweigung, Tabellenbasen `$CFFBA6/$CFFC98`, Bank `$A1`, maskierter Count und Offset-/Header-Staging. **Offen:** Tabelleninhalte, der Sinn des Count-MSBs, alle Headerfelder, payload-Größen und konkrete mapbezogene Grafikressourcen.
