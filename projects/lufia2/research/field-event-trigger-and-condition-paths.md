# Feldtrigger und Event-Bedingungen

**Stand:** statische Quellcodeanalyse des gepinnten lokalen Checkout  
**Beleggrenze:** konkrete Tabellen- und ROM-Datenwerte wurden in diesem Pass nicht aus der exakten US-ROM gelesen.

## Punktbasierter Interaktionstrigger

```text
Lufia2FieldStartEventAtProbe
  -> Lufia2FieldFindPointRecord (Bank $83, X record cursor, Y stride = 3)
  -> if matching point record: leading byte * 2 -> Y event selector
  -> Lufia2FieldStartEvent
```

`Lufia2FieldFindPointRecord` durchsucht den bei `$7E:F000` bereitgestellten Recordbereich. Ein Record beginnt mit einem Selektorbyte, danach liegen Probe-X und Probe-Y bei Offsets `+1` und `+2`. Der Caller setzt `Y=3` als Schrittweite. Ein führendes `$FF` beendet die Suche. Bei Treffer nimmt `Lufia2FieldStartEventAtProbe` das Selektorbyte, multipliziert es mit zwei und verwendet das Resultat als Y-Index beim Starten eines Event-Listeneintrags. Das ist eine Selektorabbildung, kein belegter Personen- oder NPC-Name.

Nach einem gestarteten Ereignis prüft der Caller ein Redraw-Request-Bit. Event-Slotstart speichert laut VM-Bericht außerdem Scriptbank/-pointer und Probe-Koordinaten. Die Quellstruktur belegt die Verkettung, aber ohne Original-Records sind konkrete Map-/NPC-/Scriptziele offen.

## Positionsereignisse

`Lufia2FieldStartPositionEvent` ruft denselben Eventstartpfad mit X-Selektor `0` und Y-Selektor `6` auf und schreibt anschließend Probe-X/Y in die ausgewählte Event-Slot-Ablage. Damit teilen Positionsereignisse den Slot-/Timermechanismus mit Interaktionstriggern, beginnen aber mit einem anderen Listenindexpfad. Die Quellfunktion allein legt nicht fest, welche Map-Positionen oder konkreten Skripte diese Liste enthält.

## Recordfamilien und Suchgrenzen

`field_record_search.c` enthält neben der Punkt-Suche eine Rechtecksuche mit eigenem Record-Schritt `$54` und Grenzwerten an Recordbytes `+1..+4`. Sie verwendet ebenfalls `$7E:F000` und beendet am führenden `$FF`. Das ist ein weiterer Suchhelper im selben Modul; aus dem bloßen Vorhandensein folgt nicht, dass er exakt dieselbe Eventliste wie Punktinteraktionen speist.

## Bedingungen in Event-Skripten

Die Condition-Dispatcherfamilie in `field_event_conditions.c` zeigt mehrere konkrete Prädikatklassen:

- Leader-Positionsabfragen können den Leader an einer dekodierten Skriptposition prüfen und entweder ein Flag-Ergebnis setzen oder abhängig vom Treffer relativ verzweigen.
- Kartenkachel-Bedingungen wählen anhand ihres Operanden zwischen Einzelzelle, Box oder Zellenliste: der Quellpfad testet zuerst auf `>= $80` für Liste und danach `>= $60` für Box, sonst Einzelzelle. Die Handlerfamilien verwenden Masken `$09`, `$08` oder `$01`; einige Varianten invertieren das Resultat.
- Objektbedingungen rufen `EventObjectCondition` auf und teilen danach in Flag-Ergebnis, GOTO-bei-Treffer oder GOTO-bei-Nichttreffer auf.
- Weitere belegte Familien halten oder verzweigen auf Same-Tiles-, Block-Match-, Feldsteuerungs- und Actor-Bit-5-Ergebnissen.

Diese Operationen verarbeiten relative Event-GOTOs bzw. Resultatbits über gemeinsame Hilfsfunktionen. Ihre internen Handlernamen beschreiben die Source-Implementierung, ersetzen aber kein ROM-basiertes Opcode-/Operandledger.

## Gesicherte Fakten / offene Verknüpfungen

**Aus gepinntem Quellcode bestätigt:** Punkt-Recordlayout und 3-Byte-Schrittweite des Interaktionssuchlaufs; `$FF`-Sentinel; Selektorbyte mal zwei als Start-Y-Index; Positionsereignis mit Startselektor `(X=0,Y=6)`; separate Rechtecksuche mit `$54` Schrittweite; die genannten Condition-Familien und Zellmasken/-operandklassen.

**Weiter offen:** tatsächliche Bytes im `$7E:F000`-Staging pro Map; Herkunft und Laden der Records; alle Event-Listeneinträge und deren Ziele; konkrete NPC-/Map-/Dialogjoins; Original-ROM-Opcodewerte und vollständige Operandlängen; Laufzeit-Reichweite der einzelnen Condition-Familien.

**Prüfumfang:** Nur statische Lesung des gepinnten Sourcecodes. Kein ROM-Bytevergleich, kein Emulatorlauf, kein Build und keine Tests in dieser Arbeitseinheit.
