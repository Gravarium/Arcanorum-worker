# Feld-Eventlisten und Condition-Dispatch

**Arbeitsstand:** statische Quellcodeanalyse der Eventlistenroutinen  
**Beleggrenze:** Datensatzverhalten aus der vorhandenen Rekonstruktion abgeleitet; keine neuen ROMbytes oder konkrete Karte-/Szenenliste in dieser Einheit geprüft.

## Eventlist-Lookup

`FindEventConditionList` bei `$80:E78D` erhält den Listeneintrag in Y:

1. Das niederwertige Byte aus Y wird in ein Lookup-Key umgewandelt: Bit 0 wird als Carryzustand behalten, die übrigen Bits werden um eins nach rechts geschoben.
2. Die Routine lädt die Eventbasisbank und setzt einen Pointer auf `EVENT_SCRIPT_BASE + X`; anschließend liest sie ein Wort und setzt mit einem weiteren Offsetpointer fort. Diese ersten Pointer dienen dem Listenrahmen/Scriptkontext.
3. Die Suchschleife liest einen Byte-Key. `$FF` beendet die Liste.
4. Bei Key-Gleichheit liest sie ein 16-bit Wort, addiert die Scriptbasis und setzt die Eventscriptposition auf dieses Ziel.
5. Bei ungleichem Key überspringt sie genau zwei Bytes und prüft den nächsten Eintrag.
6. Das Schleifenbudget ist im rekonstruierten Code auf 65.536 Einträge begrenzt; bei Überschreitung wird an den Originalpfad übergeben.

Daraus ist für den durchsuchten Bereich ein Record-Schema mit einem 8-bit Key und einem 16-bit relativem Zieloffset belegt, gefolgt von einem $FF-Sentinel. Der Lookup-Key ist das niederwertige Byte von Y, geteilt durch zwei (`(uint8_t)Y >> 1`); Y's niedriges Bit und oberes Byte ändern den ausgewählten Schlüssel nicht.

### Eventstart

`EventStartBody` liest zuerst die Eventbasisbank. Bei `$FF` wird kein Eventslot belegt. Sonst ruft es den List-Lookup für Y/2 auf. Findet der Lookup den `$FF`-Sentinel vor dem Schlüssel, bleibt Carry gesetzt und der Startpfad belegt keinen Slot. Bei einem passenden Schlüssel lädt er das relative Ziel, addiert die Scriptbasis, setzt danach Carry ausdrücklich zurück und gibt damit den erfolgreichen Treffer an `EventStartBody` zurück. Der erste Timer ohne Aktivbit wird dann auf `$81` gesetzt; Scriptpointer/Bank, Call-Depth, Slotdaten und Probe-Koordinaten werden gesichert.

Der relative Zieladdierer arbeitet in 16 Bit. Ein Überlauf wird vom Pointer-Setter als Bankwechsel behandelt: ein Ziel unter `$8000` wird in das `$8000`-Fenster der Folgebank verschoben. Ein Grenzfall im `field_event_start_list_test.c` verwendet Basis `$F000` und Offset `$2000`; der Treffer startet Slot 0 mit Pointer `$91:$9000`. Damit wird das Übertragsbit der Zieladdition nicht mit dem „Schlüssel fehlt“-Ergebnis verwechselt, weil der gefundene Zweig Carry vor dem Rücksprung löscht. Der Harness sweeped alle 256 Y-Lowbytes bei drei repräsentativen Highbytes (`$00/$01/$FF`): alle 768 Läufe selektieren den Key `Y_low >> 1` und setzen denselben Slot-/Pointerzustand für gerade/ungerade Varianten. Drei weitere X-Routen (`$0000`, `$000A`, `$8000`) lesen getrennte Offseteinträge; X=`$8000` lässt die 16-Bit-Addition der Eventbasis umbrechen, worauf der Pointer-Setter das `$8000`-Fenster der Folgebank verwendet. Das belegt die C-Rekonstruktion mit synthetischen Bytes, nicht die Erreichbarkeit authored Offsets.

**Konsequenz:** ein äußerer Startwert/Listenindex und ein Eventscript-Zieloffset sind zwei verschiedene Dinge. Der Index wird gesucht; das gefundene Wort führt zum Script. Rohdaten für einzelne Karten sind erforderlich, um konkrete Adressen oder Storyereignisse zu benennen.

## Condition-List-Dispatch

`TestConditionList` verarbeitet den Condition-Listenpfad bei `$80:E566`:

- Der Condition-Operand wird relativ zu `$80` normalisiert und als Tabellenindex für einen Handler-Lookup vorbereitet.
- Die Lookup-Tabelle ab `$80:E59E` liefert die Condition-Handleradressen.
- Im sichtbaren Dispatcher sind die Zielpfade für Leader-in-Area, Cell-in-Area und Object-in-Area ausgewiesen. Andere Ziele gehen als Handoff an die aufgelöste Adresse.
- Die Conditions werden sequenziell bis zum `$FF`-Sentinel geprüft.
- Wenn ein Eintrag Carry als erfüllt zurückgibt, setzt der Code `EVENT_CONDITION` auf `$FF` und beendet die Liste; beim Abschluss werden Pointer-/Bankzustände wiederhergestellt.

Andere Eventcondition-Familien prüfen konkrete Leaderpositionen, Zellattribute/-masken oder Objektpräsenz. Für Leader-/Cell-Condition-Operanden zeigen die Routinefamilien unterschwellige Kodierungsbereiche, die zwischen Einzelposition und Box-/Listenform umschalten. Diese Werte sollten nicht als allgemein gültige, benutzerseitige IDs verstanden werden, solange Datenbytes und alle Verbraucher nicht zusammengeführt sind.

## Gesicherte und offene Aussagen

### Im Source direkt belegt

- Suchrecords in `FindEventConditionList` bestehen aus einem Byte-Key und danach einem 16-bit Zieloffset; `$FF` ist der Suchlistenabschluss.
- Der Suchschlüssel ist im rekonstruierten Code `(uint8_t)Y >> 1`; der Highbyte-Anteil und das verworfene Lowbit wurden in 768 synthetischen Startläufen variiert.
- Zieloffsets werden zur Event-Skriptbasis addiert.
- Bedingungslisten werden Byte für Byte dispatcht und mit `$FF` beendet.
- Der Startpfad und der Condition-Pfad verwenden dieselbe Suchroutine, jedoch mit unterschiedlichen Y-/X-Kontexten. Beim Eventstart bedeutet Carry gesetzt nach dem Lookup „kein Schlüssel vor dem Sentinel“; beim Treffer wird Carry nach Pointeraufbau explizit gelöscht.
- Unsupported handler branches geben an den originalen nativen Zielpfad ab.

### Noch zu verifizieren

- Ob alle Eventlist-/Conditionlist-Bereiche der exakten US-ROM dasselbe Schema nutzen.
- Die konkrete Bedeutung der Low-Bit/Carry-Variante des Y-Index in sämtlichen Aufrufern.
- Vollständige Opcode-/Condition-Handler-ID-Zuordnung und Interpretationen der Records.
- Konkrete Karte-/NPC-/Schrein-Scriptziele: hierfür die ROM-Tabellenbytes und Map-/Object-Header mit dem Lookup verknoten.
- Ob Terminator-/Boundsfälle im lokalen Source exakt jede originale Fehl-/Randbedingung abdecken.

## Quellen

- `lib/lufia2-decomp/src/field/field_event_conditions.c`: `FindEventConditionList`, `TestConditionList` und Condition-Familien
- `lib/lufia2-decomp/src/field/field_event_script.c`: `EventStartBody`, Eventlisten-Aufruf und Slotinitialisierung
- `lib/lufia2-decomp/src/field/event_script_internal.h`: `EVENT_LIST_RECORD`, Eventbasis/Pointerkonstanten und Eventslotlayout

## Nächster Schritt

Das Schema lässt sich nun für einen einzelnen Datensatzbereich prüfen, sobald die ROM lokal vorliegt: Eventbasis finden, Records bis $FF dekodieren, Zieloffsets auflösen und anschließend map-/object-trigger IDs gegen diese Listenziele abbilden. Ohne diese Bytes bleibt die Analyse eine belegte Strukturrekonstruktion, keine vollständige Storyeventliste.


## Composed source route from map ID to a point-started script slot

The map-event initialization harness now composes the map-ID table selection with point-record lookup and event-list resolution. Its synthetic map 2 produces base `$92:9234`; point selector 2 plus the matching `$92` event-list entry resolves to script `$92:9434`. See [the trigger-to-slot report](field-trigger-to-event-slot-path.md). This verifies source composition only: the row and script data are fixtures, and no authored map/list contents are present for a retail-data join. The event-start harness also exercises a matching target crossing the 16-bit pointer boundary and confirms next-bank pointer publication with slot allocation.
