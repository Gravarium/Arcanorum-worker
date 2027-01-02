# Map-ID zu Feld-Eventblock und Objektheader

**Arbeitsstand:** statische Quellcodeanalyse  
**Beleggrenze:** Tabellenadressierung und Loaderlogik sind aus dem Checkout nachvollziehbar. Die US-ROM-Tabellenwerte selbst wurden hier nicht aus einer ROM gelesen und konkrete Map-Scriptpointer bleiben offen.

## Getrennter Map-Kontext

Beim Laden/Initialisieren einer Field-Map bestehen mindestens zwei unabhängige Verknüpfungen:

### 1. Map-ID → Event-Scriptbasis

`Lufia2FieldInitializeMapEvents` bei `$80:E844`:

- löscht die Event-Call-Records,
- liest die Map-ID aus WRAM,
- liest einen 16-bit Map-Parameter aus Tabelle `$91:B8B5 + map_id * 2`,
- berechnet einen Eintrag bei `$8F:8000 + map_id * 3`,
- liest dort einen 16-bit Offset und ein Bankbyte.

Wenn der Offset `$FFFF` ist, schreibt der Code `$FFFF` und `$FF` als „keine Eventbasis“. Sonst wird `$8000` zum Offset addiert und `$8F` zum Tabellenbankbyte; Ergebnis wird als Scriptbasisadresse und Bank in WRAM abgelegt. Das Event-List-Lookup verwendet diese Basis für relative 16-bit Ziele.

Damit ist der statische Pointerpfad (Map-ID → Tabellenindex → Scriptbasis → relative Listenziele) aus dem Source nachvollziehbar. Ohne Rohwerte ist daraus kein konkreter Script- oder Storyinhalt ableitbar.

### 2. Map-ID → Kartenheader und Objektattribute

`Lufia2FieldLoadMapHeader` wählt bei normaler Field-Map ebenfalls anhand der Map-ID einen Eintrag aus einer separaten Headerpointertabelle bei `$CF:FCBC` (Pointer) und `$CF:FCBE` (Bank), jeweils mit Index `map_id * 3`. Für Cave-Maps kommt der Headerpointer stattdessen aus einem WRAM-Feld.

Im geladenen Header wird ein Records-Bereich ab Y=`$F000` untersucht. Die Routine liest den Bytewert an Offset 0 jedes Records, stoppt bei `$FF`, kopiert Bytes 7 und 8 unter dem aus Byte 0 gewonnenen Index in WRAM und rückt Y um `$0A` vor. Das belegt im betreffenden Pfad eine Record-Schrittweite von 10 Bytes, einen Terminator und zwei veröffentlichte Attribute. Es belegt keine vollständige semantische Benennung jedes Recordbytes.

Nach dem Headerdurchlauf ruft der Loader die Map-Eventinitialisierung bei `$80:E844` und startet Eventposition/Timerupdate. So treffen Mapheader und Eventbasis in einem Ladeablauf zusammen, bleiben aber getrennte Tabellen und Datenstrukturen.

## Zusammenhang mit Eventlisten

Die bereits dokumentierte Eventlist-Routine erhält ihren Basiszeiger aus der Map-Initialisierung. Suchrecords im analysierten Bereich werden als Key plus relatives Wort gelesen; der Offset wird zur Eventbasis addiert. Das ergibt diese Source-Kette:

`Map-ID → $8F:8000 index → Scriptbasis/Bank → Eventlist-Record → relatives Ziel → Feld-VM`

Parallel existiert die Headerkette:

`Map-ID → $CF:FCBC/$CF:FCBE → Kartenheader → 10-Byte-Records → Bytes 7/8 in WRAM`

Objekt-/Regionroutinen verwenden weitere Recordbereiche und WRAM-Listen. Die genaue Zuordnung zwischen einem Headerobjekt, einem Eventlisten-Key und einem Scriptziel ist ohne konkrete ROMbytes/Map-Record-Daten noch nicht vollständig aufgelöst.

## Belegte Konstanten und Kontrollfluss

- Map-Script-Offset-Tabelle: `$8F:8000`, stride 3, 16-bit Offset plus Bankbyte.
- Headerpointertabelle normaler Maps: `$CF:FCBC` plus Pointerbank bei `$CF:FCBE`, stride 3.
- Mapparameter: `$91:B8B5`, stride 2.
- Fehlende Eventbasis: Offset `$FFFF` → Base `$FFFF/$FF`.
- Header-Records: 10-byte stride im Attributpublish-Pfad, stop at byte `$FF`; Bytes 7 and 8 are copied by record key.
- Map header initialization calls event initialization and then event timer/update entry points.

## Offen

1. Rohwerte pro Map-ID aus der exakten US-ROM extrahieren und verifizieren.
2. Tabellenzeiger und Header-/Eventdaten für einzelne Maps auf konkrete Scriptlisten und Ziele auflösen.
3. Eventlisten-Key gegen Kartenobjekt-/Trigger-/Actor-Records verknüpfen.
4. Byte-7/Byte-8-Attribute semantisch nur anhand ihrer Konsumenten und konkreten Datensätze benennen.
5. Dasselbe Mapping für Cave-Map-Header und Ancient Cave gesondert nachvollziehen.

## Quellen

- `lib/lufia2-decomp/src/field/field_map_load.c`
- `lib/lufia2-decomp/src/field/field_map_install.c`
- `lib/lufia2-decomp/src/field/field_event_conditions.c`
- `lib/lufia2-decomp/src/field/event_script_internal.h`
- `lib/lufia2-decomp/src/system/wram.h`


## USA code-listing cross-check and data boundary

The checked-in `recomp/program/usa.asm` independently shows the `$80:E844` table-consumer sequence: `LDA $8F8000,X`, compare against `$FFFF`, then either publish the absent-base sentinel or add `$8000` and read the bank byte at `$8F8002,X` before adding `$8F`. This cross-check confirms the indexed address/branch/rebase instructions. The listing contains no `org $8F` segment, so it does not supply the table rows or per-map event pointers. It is a code-only listing and cannot be used to fill the missing table values. This supports the stated blocker without claiming an exact-ROM table extraction.


## Map-header startup event composed with actual event start

`tools/field_map_header_copy_pending_offset_test.c` now runs the map header loader's `$80:E722` startup child as actual `Lufia2FieldStartEvent`, rather than treating that child as a controlled return. Under synthetic map ID 1, the event-base table row at `$8F:8003` resolves to `$92:9234`; the header caller supplies X=0/Y=`$001E`, so the event-list key is `$0F`. A synthetic list target `$0200` installs `$92:9434` in slot 0 with active timer `$81`. The same harness seeds event opcodes `$11` (`WAIT`, `$80:D319`) and `$00` (`END`, `$80:CC42`) and calls the actual `$80:CBAE` timer body. First tick consumes `[WAIT,2]`, stores the continuation at `$92:9436`, and sets timer `$82`; the second tick decrements to `$81` without resuming; the third resumes at END and disarms the slot. The harness then continues through the pending-object map-cell probe path. This composes source routing only; no retail map header, event table row, event text, or script body is provided by the fixtures.
