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
