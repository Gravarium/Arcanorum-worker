# Menüs und Speichern: Dateiauswahl, Save-Record und SRAM

## Quellenstand und Beleggrenze

Geprüfter Workspace-Stand: Lufia2SNESRecomp 8c0c315d036ce38f48c18c1c766c78c7082e180b, Submodul Lufia2Decomp 91041650eadc44c80801a24eca026ecf43689590. Die genannten Einstiegspunkte sind im Decomp-Funktionsindex als geprüft ausgewiesen. Diese Notiz folgt den C-Rekonstruktionen. Es wurden in diesem Schritt keine ROM-Datei, SRAM-Abbilddatei oder Original-Menü-Laufzeit verwendet.

## SRAM-Dateien

### Slotlayout und Adressierung

- SRAM beginnt im hier abgebildeten Pfad bei $70:0000; die Validierungsroutine verarbeitet vier Slots.
- Jeder Slot ist 0x800 Bytes groß. Die Dateibasis entsteht aus dem Slotindex mal 0x800. Der 65816-Pfad wechselt den Index in das obere Akkumulatorbyte und verschiebt ihn um 11 Bits.
- Slotoffset 0 ist ein Headerbyte. Die oberen vier Bits werden im Validierungspfad mit $F0 geprüft; beim Löschen wird $F0 als Leer-/Invalidmarker geschrieben. Im Menü-Savepfad werden Bits 0–1 mit dem ausgewählten Slotindex beschrieben; die Bedeutung der übrigen Bits 2–3 ist hier nicht zugeordnet.
- Offset 1 enthält den RNG-Seed für die Streamcodierung. Offsets 2–3 enthalten die 16-Bit-Slotchecksumme. Der Nutzstream läuft von Offset 4 bis einschließlich 0x7FF, somit 2044 Bytes.
- Die Slotchecksumme startet bei $6502 und addiert Little-Endian-16-Bit-Wörter des gespeicherten Streams ab Offset 4 bis zum Slotende modulo 16 Bit. Header, Seed und gespeicherte Checksumme selbst gehen nicht in diese Schleife ein.

### RNG-Streamtransformation

Der Lese-/Schreibpfad verarbeitet die 2044 Nutzbytes nacheinander. Vor dem Stream wird der in Offset 1 gespeicherte Seed in den RNG-Arbeitszustand gegeben. Pro Byte liefert $80:8299 einen skalierten RNG-Wert r mit Aufruferobergrenze $FF und Resultat 0–254.

- Schreiben: SRAM-Byte = r + Klartextbyte modulo 256.
- Lesen: Klartextbyte = gespeichertes SRAM-Byte - r modulo 256. Der native Pfad bildet dies über Subtraktion von $FF, XOR mit $FF und Inkrement ab.
- Die Saved-Seed-/RNG-Abfolge ist Bestandteil des Datenformats. Ein Port muss denselben Seedzustand und genau einen Streamwert pro Nutzbyte erhalten.

### Validierung, Laden und Fehlerfall

- Beim Start werden die vier Slots absteigend geprüft. Slots mit gesetzten oberen Headerbits werden als ungültig markiert; andere Slots erhalten die Slotchecksumprüfung.
- Ein Prüfsummenfehler führt über den Invalid-/Clearpfad zum Leerheader $F0.
- Laden liest den ausgewählten Slotstream in den 2048-Byte-WRAM-Arbeitsbuffer ab $7E:3800, stellt den RNG aus Offset 1 her und dekodiert die Nutzbytes. Danach prüft der Load-Handler den Headerzustand und ruft bei gültigem Zustand den Restorepfad auf.
- Das Saveformat hat zusätzlich eine getrennte Inhaltschecksumme für den inneren Party-/Game-Record. Slotchecksumme und Recordchecksumme sind daher nicht dasselbe Prüfobjekt.

## Innerer Game-Record

Der Savepacker schreibt seinen Record in den SRAM-Arbeitsbuffer:

- Start: $7E:3BC8 (relativ zum Bufferanfang $7E:3800: Offset $3C8).
- Nutzlänge: $0435 Bytes.
- Recordchecksumme: 16 Bit bei $7E:3FFD, nach der Record-Nutzlänge.
- Der Packpfad serialisiert zunächst fünf Bytes aus dem Partyrecordkopf und fünf Bytes aus dem Feldheader, danach einen Feldzustandsbereich von 0xEA Bytes, 256 gepackte Itemcount-Bytes, sieben Partyrecords sowie Kapselmonsterdaten und Battle-Untermenüwahl. Das ist der aktuell im Ablauf sichtbare Aufbau; Fachbedeutungen einzelner Felder und die vollständige Partitionierung aller 0x435 Bytes sind noch nicht erschlossen.
- Restore liest dieselben Bereiche zurück, stellt Party- und Feldstatus wieder her und durchläuft danach Partywert-/Recordprüfpfade. Der Bereich der gespeicherten Weltkarte/Position und alle nachgelagerten Recovery-Effekte müssen noch mit dem Session-/Mapsetup verbunden werden.

## Menüpfad

- $82:F20A baut vier Dateislot-Vorschauen. Für jeden Slot wird der Header geprüft; bei gültigen Slots wird der Save in den Arbeitsbuffer dekodiert. Vorschaubytes werden aus Recordoffsets $03C7, $03CD, $03F4, $03F7 und $03F8 gelesen und Party-Record-IDs über eine Recordtabelle in Vorschauwerte umgesetzt. Die sichtbare Bedeutung der unbekannten Felder wird hier bewusst nicht geraten.
- $82:EAF4 führt die Saveauswahl aus: Auswahlreturn 2 nimmt den Slotindex, ruft $80:90C9 (Savegame schreiben) auf und aktualisiert im Headerbyte das niedrige Slotnibble. Return 3 verlässt den Auswahlpfad. Weitere Returnwerte gehen in Cursor-/Anzeigezweige.
- $82:EE28 ist der Erase-Auswahlpfad. Beim dortigen Bestätigungszweig, in dem der Listenindex null und die Cursorwahl den entsprechenden zweiten Eintrag erreicht, schreibt die Routine Null über den gesamten SRAM-Bereich $70:0000–$70:1FFF (8 KiB), revalidiert die Slots und aktualisiert die Saveanzeige. Das ist ein beobachteter Quellzweig für Gesamtspeicher löschen. Andere sichtbare Eraseoptionen und ihre genaue Slotzuordnung sind nicht vollständig aufgelöst.
- Menücursor wird separat über gespeicherte Zeile/Spalte/Cursorwerte gesichert und wiederhergestellt; das ist Menü-UI-Zustand, nicht Teil der SRAM-Datei.

## Bestätigte Fakten, Hypothesen und unbekannte Laufzeitpfade

**Bestätigt aus Quellcode:** Slotzahl/-größe, Header-/Seed-/Checksummeoffsets, 2044-Byte-Stream, RNG-Schritt pro Byte und Add-/Subtraktionsoperation, innerer Recordbereich/Länge, Vorschauaufrufe und der beschriebene 8-KiB-Löschzweig.

**Hypothesen:** Keine visuellen Vorschaufelder werden fachlich benannt. Der Zusammenhang des Gesamtlöschzweigs mit der konkreten Bildschirmbeschriftung ist ohne ROM-Text-/Laufzeitprüfung nicht bestätigt.

**Offen:** sichtbare Slotsymbole, Namen/Spielzeit/Partypreview-Feldbedeutungen, bestätigte Erase-Dialogreihenfolge, Verhalten bei jedem Header-/Prüffehler, Savepunktsperren und Menü-Exit, vollständige Restore- und Recoveryfolge nach Laden sowie Regionunterschiede.

## Fundstellen

- src/system/save.c: Slotbasis, Streamtransformation, Slotchecksumme, Laden/Schreiben/Löschen und Vier-Slot-Validierung.
- src/system/save_state_pack.c, save_state_restore.c, save_buffers_internal.h: Record-Pack-/Restorefolge.
- src/system/save_record_checksum.c: innere Recordchecksumme.
- src/system/save_file_flags.c, save_file_check.c: Header-/Validzustand.
- src/menu/save_menu_build.c: vier Slotvorschauen und Recordfelder.
- src/menu/menu_save_erase.c: Auswahlloop, Saveaufruf und Erasezweig.
- src/menu/save_menu_selection.c: Member-/Dateiauswahl.
- src/system/random.c: skaliertes RNG-Byte.
- docs/FUNCTION_INDEX.md: geprüfte Einstiegspunkte, insbesondere $80:9037, $80:9099, $80:90C9, $80:90FC, $82:EAF4, $82:EE28, $82:F20A.

## Nächste Schritte

1. Feld-/Partyrecord-Längen und -Offsets über Pack- und Restorepfad vollständig auf 0x435 Bytes schließen.
2. Savepreview-Felder über Character-/Textloader bis zu sichtbaren Anzeigen und konkreten Feldern zuordnen.
3. Save-, Load-, Erase- und Fehlerdialoge in der USA-ROM mit echten Headern und UI-Aufrufen zuordnen.
4. Save-Rückkehr mit Spielstart, Karteninstallierung, Partyrestore und RNG-Sequenz verknüpfen.
5. Japan-/Deutschland-Formate separat prüfen.


## Load-/Save-Reihenfolge und persistierter Feldzustand

### Äußerer Dateipfad

`Lufia2SaveGameFile` (`$80:90C9`) ruft zuerst `$8E:BA0D` auf, danach `$85:C954` zum Packen und anschließend `$80:9184` zum Schreiben des ausgewählten SRAM-Slots. `Lufia2LoadGameFile` (`$80:9099`) liest den Slot und prüft das obere Nibble des Headerbytes. Bei gültigem Marker ruft es in dieser Reihenfolge `$8E:B993` (Feldzustand restaurieren) und `$85:C60E` (Save-Record restaurieren) auf. Bei ungültigem Marker wird der Erfolgsstatus im Rückgabeframe nicht gesetzt.

Der SRAM-Pfad umfasst vier Slots à `0x800` Bytes. Die äußere Prüfsumme über gespeicherte Stream-Wörter und die innere Recordchecksumme sind getrennte Prüfungen: Die innere Routine summiert ab Bufferoffset `0x3BC8` `0x0435` Bytes und vergleicht ihr Ergebnis mit dem Wort bei `0x3FFD`. Bei Abweichung kehrt der Record-Restore vor dem Unpacken der Party- und Feldrecords zurück.

### Feldsnapshot

`$8E:BA0D` und sein Restore-Gegenstück `$8E:B993` bewegen folgende Blöcke zwischen laufendem WRAM und dem Save-Buffer:

| Umfang | Inhalt laut Quellbezeichner/Adresse |
|---:|---|
| `0x22C` Bytes | Eventflags |
| `0x164` Bytes | Actor-/Recordbereich ab `$7E:05D2` (interne Bezeichnung bleibt unaufgelöst) |
| 9 Bytes | Objektzustandsbits |
| 9 Bytes | Szenenbytes ab `$7E:09DF` |
| 4 Bytes | Feldscriptflags ab `$7F:D100` |

Zusätzlich werden Map-ID, Layeroffset, Hintergrundbyte und drei WRAM-Bytes mit noch nicht bestätigter Fachbedeutung einzeln kopiert. Der Restore setzt das jeweils folgende Byte von Map-ID und Layeroffset auf null. Die Quellroutine belegt also konkrete Snapshotfelder; sie belegt keine globale Konfigurationsdatei oder pauschale Rücksetzung aller Spielzustände.

### Innerer Record und Rebuild

Der Record-Packpfad kopiert außerdem fünf Header-/Partybytes, einen `0xEA`-Byte-Bereich, `0x100` Bytes gepackte Itemcounts, sieben Partyrecords, einen Capsule-Record und gespeicherte Battle-Submenu-Werte. Die Partyrecords werden bitgepackt; der Unpackpfad rekonstruiert daraus Level, Vitals, EXP, Equipment-/Modifierbytes und weitere Felder. Für Capsule-Form- und Wortfelder existiert ein separater Pack-/Unpackpfad.

Nach erfolgreichem Record-Unpack folgen mehrere Vorbereitungs-/Rebuild-Calls. Der Restore zählt die gespeicherten Party-IDs, verarbeitet aktive Einträge, und führt danach Partychecks aus. Damit ist belegt, dass Laden nicht nur Bytes kopiert. Die genaue Fachbedeutung aller undekodierten Felder sowie die Wirkung jedes Rebuild-Calls bleiben einzeln nachzuweisen.

### Abgrenzung zu „INI“ und offenen Persistenzpfaden

Im untersuchten Original-Spielpfad wird SRAM mit vier binären Save-Slots geschrieben; eine INI-Datei ist darin nicht vorhanden. Recompiler-/Launcher-Einstellungen sind eine andere Host-Anwendungsebene und dürfen nicht mit dem ursprünglichen Spielsave gleichgesetzt werden. Sie wurden hier nicht als Teil des SNES-Saveformats untersucht.

Offen bleiben insbesondere die genaue Record-Unterfeldkarte über alle `0x435` Bytes, die vollständigen Bedeutungen der drei zusätzlichen Feldbytes und der fünf Restore-Vorbereitungshandoffs sowie Savepunkt-/Menübedingungen und Regionsabweichungen. Der Ablauf oben ist quellseitig nachverfolgt; in diesem Arbeitsschritt wurde kein Originalspiel geladen.


### Cursorrechnung für den gepackten Inner-Record

Aus den expliziten `X`-Schreibschritten von `Lufia2SavePackState`, `Lufia2SavePackPartyRecord` und den Tail-Copy-Routinen ergibt sich folgende überprüfbare Cursorrechnung. Adressen sind relativ zum 16-Bit-WRAM-Offset; Enden sind inklusiv.

| Bereich | Länge | belegter Cursorbereich |
|---|---:|---|
| kopierte fünf Bytes vom Party-/DP-Record | 5 | `$7E:3BC8–3BCC` |
| fünf Bytes aus `$0A7B–$0A7F` | 5 | `$7E:3BCD–3BD1` |
| Statebuffer-Copy, Y=`$E9..$00` | 234 (`0xEA`) | `$7E:3BD2–3CBB` |
| gepackte Itemcounts, Y=`$FF..$00` | 256 (`0x100`) | `$7E:3CBC–3DBB` |
| sieben gepackte Partyrecords | 7 × 61 | `$7E:3DBC–3F66` |
| gepackter Capsule-Record | 23 | `$7E:3F67–3F7D` |
| Capsule-Tailcopy | 63 (`$3F`) | `$7E:3F7E–3FBC` |
| Battle-Submenu-Tailcopy | 28 (`$1C`) | `$7E:3FBD–3FD8` |

Die 61 Bytes pro Partyrecord setzen sich aus den Quellschreibschritten zusammen: 23 direkte HP-/MP-/EXP-/Equipment-/saved bytes, 30 Bytes für neun Dreiergruppen plus drei Tailbytes aus dem 6-Bit-Abschnitt, ein Levelbyte, drei Stat-Plane-Bytes, ein gepacktes Equipment-Highbitbyte sowie drei gepackte High-/Statusbytes. Das Levelbyte ist separat von den 23 direkten Bytes gezählt.

Die Capsule-Recordlänge 23 folgt aus zwei Headerbytes, sieben Formbytes und sieben 16-Bit-Feldern, die zu 14 Streambytes codiert werden. Die Capsule-Tailcopy startet mit X=`$3E` und schreibt Indizes 62 bis 0 (63 Bytes); die Submenu-Tailcopy startet mit X=`$1B` und schreibt 27 bis 0 (28 Bytes).

Der Packcursor endet exklusiv bei `$3FD9` (letzter belegter Byteoffset `$3FD8`). Die innere Prüfsumme umfasst laut `Lufia2SaveRestoreState` aber `0x435` Bytes von `$3BC8` bis `$3FFC`. Damit bleiben `$3FD9–$3FFC` (36 Bytes) im expliziten Recordpackpfad ohne zugeordneten Writer. Die Routine zählt diese Bytes in der Prüfsumme mit. **Nicht belegt** ist, ob andere Writer sie vor dem Packen setzen, ob sie reserviert sind oder ob ihr Inhalt aus vorherigem Bufferzustand stammt.


### Shared Buffer vor dem Speichern: Save-Menü-Prüfung

Der Save-Menü-Caller `$82:EAF4` ruft zu Beginn `$82:F20A` auf. `Lufia2SaveBuildMenuSlots` iteriert danach die vier Slotindizes 0 bis 3. Für einen Slot mit leerem Header kehrt `Lufia2SaveBuildMenuSlot` nach dem Markercheck zurück; bei belegtem Slot ruft es `$80:914B` auf, dessen `Lufia2ReadGameFile` den dekodierten Slotinhalt in den gemeinsamen `WRAM_SAVE_FILE_BUFFER` schreibt. Nach der Nutzereingabe führt der Speichern-Zweig `$82:EB50` → `$82:EB55` → `$80:90C9` aus. Der letzte Schritt packt Feld- und Recorddaten und schreibt den Slot.

**Quellseitig belegter Vererbungsweg:** `Lufia2ReadGameFile` schreibt die decodierten Nutzbytes in Bufferoffsets 4 bis einschließlich `0x7FF`. Die offene Recordspanne `$7E:3FD9–$7E:3FFC` entspricht Bufferoffsets `0x7D9–0x7FC` und liegt damit vollständig in diesem Schreibbereich. Der Preview-Loop liest Slots 0 bis 3 der Reihe nach; für jeden belegten Slot wird `$80:914B` aufgerufen. Danach ist die Lücke im Buffer mit Daten aus dem zuletzt dekodierten belegten Slot gefüllt.

Der Speichervorgang ruft nach dem Previewaufbau den Packpfad auf. Dieser endet bei `$7E:3FD8`; `Lufia2WriteGameFile` verschlüsselt anschließend den vollständigen Nutzbereich bis Offset `0x7FF`. Damit werden die aktuellen Bytes der 36-Byte-Lücke in den Zielslot geschrieben, falls kein Zwischenwriter sie verändert.

**Hypothese:** Im normalen Save-Menüpfad stammen die 36 nicht explizit vom Packcursor beschriebenen Bytes wahrscheinlich aus dem zuletzt dekodierten belegten Preview-Slot. Wenn kein belegter Slot existiert, ist die Quelle aus diesem Pfad allein nicht bestimmt.  
**Offen:** Ob andere Child-/Runtimewriter zwischen Preview und Speichern eingreifen und ob diese Bytes bei Laden fachlich ausgewertet werden. Für beides gibt es hier keinen vollständigen Laufzeittrace.


### Referenzsuche nach weiteren WRAM-Savebuffer-Zugriffen

Eine Quellreferenzsuche über alle direkten `WRAM_SAVE_FILE_BUFFER`-Verwendungen im Decomp-Tree zeigt zusätzlich:

- `save.c`: voller Slotdecoder schreibt Bufferoffsets 4..`0x7FF`; der Slotwriter liest diesen ganzen Nutzbereich.
- `field_save_state.c`: snapshot-Schreibbereiche liegen bis zu den einzeln kopierten Bytes bei Bufferoffset `0x3BA`, also vor der offenen Tailspanne.
- `battle_commands.c`: setzt beim Battle-Command-Setup nur die ersten `0xC0` Bufferbytes auf `$FF`.
- `save_menu_build.c`, Tileeffect-Routinen und `menu_record_services.c`: die erfassten Zugriffe sind Lesen/Preview bzw. Tile-Quellzugriff.
- Der direkte Save-Record-Schreiber `save_state_pack.c` endet beim dokumentierten Cursor `$7E:3FD8`.
- Das USA-Programmlisting enthält in der Weltkartenroutine auch `STA $3FCE,Y`. Der Decomp-Einstieg verlangt DB=`$86`; dies ist `$86:3FCE,Y`, kein Zugriff auf den Savebuffer in Bank `$7E`.

In den direkten symbolischen Bufferreferenzen wurde kein weiterer ausdrücklicher Writer für `$7E:3FD9–$7E:3FFC` gefunden. Das ist eine statische Quelltextsuche, kein vollständiger Alias-/Pointer-/Laufzeitbeweis: Child-Routinen mit indirekten WRAM-Pointern müssen separat ausgeschlossen werden. Das stützt die „letztes Preview“-Hypothese, beweist sie aber nicht.


## Seedquelle und Generatorzustand nach Save/Load

Der Seed in Slotoffset 1 wird beim **Schreiben** nicht aus Uhrzeit oder einem getrennten Hardwarewert gelesen: $80:9184 zieht ihn über $80:8299 mit Eingabegrenze $70, daher ist der Codepfadwert 0–111, speichert ihn in Slotbyte 1 und kopiert ihn nach $7E:0558. Danach initialisiert $80:82E7 den RNG und der Encoder verbraucht 2044 weitere skalierte Ziehungen.

Beim **Lesen** kopiert $80:914B den gespeicherten Slotseed aus Offset 1 nach $7E:0558, seeding den RNG erneut und verbraucht beim Dekodieren genau einen skalierten Wert pro Nutzbyte. Die untersuchten Save-Pack-/Restore-Übertragungen kopieren Feld-/Itemzustand, sieben Charakterrecords, Kapseldaten und weitere definierte Felder; sie listen weder die 55 RNG-Tabellenbytes noch den RNG-Cursor als Savebereich. Deshalb ist kein Erhalt des RNG-Zustands vom Moment vor dem Save belegt. Save und Load haben einen reproduzierbaren Codec-RNG-Pfad, der durch den Slotseed bestimmt wird.

Fundstellen: src/system/save.c, src/system/random.c, src/system/save_state_pack.c, src/system/save_state_restore.c, include/lufia2/save_buffers.h, src/system/wram.h. Kein neuer Spielstand und keine ROM-Datei zur Laufzeit verwendet.

## Restore-Reihenfolge des 0x435-Byte-Records

Der Restore-Entry bei $85:C60E ruft zunächst $81:EC56 (`Lufia2InitializeDefaultRecords`) auf. Diese Routine initialisiert Default-Recorddaten, bevor über $85:DE6C die Prüfsumme über $7E:3BC8–$3FFC (Länge $0435) berechnet und mit dem gespeicherten Wort ab $7E:3FFD verglichen wird. Bei ungleicher Prüfsumme wird vor den Saved-State-Unpack-Schritten zurückgegeben; die zuvor initialisierten Defaultdaten bleiben als Ausgangszustand stehen.

Bei gültiger Prüfsumme folgt diese quellseitig belegte Reihenfolge:

1. Fünf Bytes ab Recordcursor $3BC8 werden nach $0BAD–$0BB1 (erste fünf Bytes des ersten Arbeitsrecords; Einzelfeldsemantik nicht benannt) geschrieben; fünf weitere Bytes gehen nach $0A7B–$0A7F. Danach werden $EA Bytes in den Field-State-Bereich ab $0A8A und $100 Bytes der gepackten Itemcounts in $7F:F080 geschrieben. Der nächste Cursor ergibt sich aus diesen Längen: $3DBC.
2. Sieben Partyrecords werden der Reihe nach an den festen Arbeitsrecordbasen $0BAD, $0C6B, $0D29, $0DE7, $0EA5, $0F63 und $1021 entpackt.
3. Der Capsule-Record bei $119D wird entpackt. Danach werden die separaten Capsule-Stats und Battle-Submenu-Choices aus dem Recordtail in ihre jeweiligen WRAM-Arbeitsbereiche kopiert.
4. Fünf Service-Calls laufen in Reihenfolge: $85:CBDC, $81:F789, $82:994E, $82:C515, $82:C261. Der Quellpfad belegt die Reihenfolge, die Semantik der nicht separat rekonstruierten Childs bleibt an deren eigenen Berichten gebunden.
5. Für die aktiven Partyplätze werden die vier gespeicherten Pointerpositionen $0A80/$0A82/$0A84/$0A86 durchlaufen; jeder nichtnull Pointer führt zu $81:F4E9. Danach prüfen sieben Calls bei $85:C932 je Partyrecord die 3-Byte-Erfahrung ab Recordoffset $5F gegen den 3-Byte-Nächste-Level-Schwellwert ab $62 (Vergleich höchstwertiges Byte zuerst). Liegt die Erfahrung mindestens auf dem Schwellwert und ist das Levelbyte bei $0E ungleich 99, wird der Mismatchzähler bei Direct-Page $22 erhöht. Ist der Zähler nach allen Records nicht null, wird $81:EC56 erneut aufgerufen.

`Lufia2InitializeDefaultRecords` richtet den WRAM-Port auf Adresse $09F0 ein und löscht dort $07E8 Bytes über `$2180`, bevor Default-Party- und Inventardaten sowie sieben Partyrecords initialisiert werden. Dieser dokumentierte Löschbereich liegt getrennt vom Savebuffer ab `$7E:3800`; er ist kein direkter Writer der offenen Save-Tailbytes `$7E:3FD9–$7E:3FFC`. Bei Prüfsummenfehlern schreibt der Restorepfad zusätzlich die 16-Bit-Differenz an `$09F0` (`WRAM_SAVE_RECORD_CHECKSUM_DIFFERENCE`), also über die ersten beiden Bytes dieses Clearbereichs. Daher gilt präzise: die Defaultrecords bleiben der Basiszustand, während dieser Diagnosewert anschließend gesetzt wird. Nach erfolgreichem Unpack laufen die vier aktiven Party-Pointerpositionen `$0A80/$0A82/$0A84/$0A86` (nichtnull → `$81:F4E9`), gefolgt von sieben Level-Mismatch-Checks bei `$85:C932`; ein nichtnulles Mismatch ruft `$81:EC56` erneut auf.

Der Startcursor $3DBC nach den ersten vier Transfergruppen ist rechnerisch aus dem Code belegt; er ist keine vollständige Bedeutungszuordnung des Records. Die nachfolgenden Party-/Capsule-Serializer und Tailcopies sind als getrennte Codepfade nachgewiesen. Die bereits dokumentierte explizite Cursor-/Restlücke wird damit nicht geschlossen: Bytebedeutung und Alias-/Childwriter der offenen Bereiche bleiben einzeln offen. Kein Original-ROM-/Laufzeittest.

Fundstellen: src/system/save_state_restore.c (Entry, Prüfsummenbranch, Copy-/Unpackreihenfolge und Service-Calls); src/system/save_state_pack.c (Spiegelreihenfolge); src/system/save_party_unpack.c; src/system/save_capsule_record.c; src/system/save_buffers_internal.h; src/system/wram.h.
