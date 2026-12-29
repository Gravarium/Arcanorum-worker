# Brettspielmodul: Einsatz, Zellen, Linien und Auszahlung

## Belegstatus

Die internen Symbole im Quellcode nennen diesen Systembereich `board_game`. Dieser Bericht beschreibt die Zustands- und Berechnungspfade, die der gepinnte Decomp-Quellstand belegt. Er weist dem Spielmodul keinen vom Source-Payload nicht bestätigten sichtbaren Namen zu. Keine ROM-Tabellen, Text-/Kartendaten oder Original-Laufzeitergebnisse wurden hier geprüft.

## Spielzustand und Rundenablauf

`Lufia2BoardGameRun` initialisiert den Boardzustand und wiederholt danach Runde, Ziehungen, Ergebnisverarbeitung und Replayabfrage. Das Zustandsmodell umfasst einen 25-Zellenbereich, Zellgruppen/-positionen, gezogene Zellen, abgeschlossene Linien, nahe Linien, Einsatz, Bonuszustand und verbleibende Ziehungen.

- `Lufia2BoardGameResetRound` löscht zwölf Linienwörter und den Completed-Lines-Counter, setzt den Draw-Counter auf 13 und initialisiert die 25 Zellwörter mit einem Statusbit. Einige Arbeitsfelder werden geleert; spezielle Startpositionen werden bei negativem Marker relativ zur aktuellen Boardposition berechnet.
- `Lufia2BoardGameContinueRound` setzt den Draw-Counter auf 14, leert/aktualisiert weitere Rundenzustände und ruft anschließend die Zell-/Linienroutinen auf. Die Abweichung 13/14 ist quellseitig belegt; aus diesem Pfad allein ist nicht sicher, warum diese beiden Einstiege verschiedene Ausgangswerte setzen.
- `Lufia2BoardGameDrawNextCell` verwendet den Counter als Index in der gespeicherten Draw-Order, übernimmt den zugehörigen Zellwert, setzt visuelle Marker-/Statusbits und verringert den Counter. Der genaue sichtbare Name der Draw-Elemente und deren ROMwerte bleiben offen.
- Ein Draw kann je nach Zell-/Gruppendaten durch einen ungruppierten oder gruppierten Auswahlpfad laufen. Gruppen können auf dem Raster ausgewählt, bewegt/rotiert und bestätigt werden; die Auswahlroutinen schreiben Zellen-/Gruppenpositionen und rekonstruieren Zellorte.

## Mischen und Zufallsaufrufe

- `Lufia2BoardGameShuffleCells` mischt den 25-Zellenbereich durch wiederholte Paarvertauschungen. Die beiden zufälligen Indizes werden jeweils über den RNG-Helper mit Eingabewert 25 bezogen.
- `Lufia2BoardGameShuffleDrawOrder` mischt einen separaten Draw-Order-Bereich durch 80 Paarvertauschungen. Derselbe Helper erhält dort den Grenzwert 25; die tatsächliche Zuordnung von Draw-Order-Bytes zu Karten-/Symbol-Payload ist ohne extrahierte Daten offen.
- Zwei weitere RNG-Aufrufe mit Grenzwerten 30 und 60 schreiben in den speziellen Draw-Zustand, jeweils nach einem anschließenden Wort-Rotate. Die fachliche UI-Bedeutung dieser zwei Felder wird nicht aus den numerischen Grenzwerten abgeleitet.

## Linienprüfung und Near-Lines

`Lufia2BoardGameCountCompletedLines` summiert Zellwerte für zwölf Linien: fünf Rasterzeilen, fünf Rasterspalten und zwei Diagonalen. Die Routine zählt eine Linie als abgeschlossen, wenn ihr aufsummierter Linienwert mindestens 100 erreicht. Zusätzlich setzt sie `BOARD_NEAR_LINES` für Linienwerte von 88 bis 99 (untere Grenze inklusive, 100 ausgeschlossen). Diese sind Codegrenzen; konkrete Zell-/Symbolwerte und ihre Spieleranzeige fehlen ohne Boardpayload.

## Einsatz und Auszahlung

- Einsatzwahl reserviert gegen das 24-Bit Exchange-Guthaben. Die ausgewählte Stake wird quellseitig auf 1 bis 99 begrenzt; Eingabepfade verändern den Wert unter anderem in Schritten von 1 oder 10.
- Nicht endgültig übernommene Einsatzwerte liegen separat als `BOARD_RESERVED_STAKE`. Der Commit-/Refundpfad korrigiert Guthaben und Reserved-Stake miteinander.
- Die Ergebnisroutine bildet aus zwölf Linienwerten einen Bonus-/Payout-Zustand; Linien ab 101 tragen zwei Zählschritte bei, Werte ab 108 noch zwei weitere. Danach werden Completed-Lines, Einsatz und Bonuszustand kombiniert und als Payout-Schritte angezeigt/gebucht. Die exakte sichtbare Paytable-/Formelbedeutung wird ohne Rekonstruktion des gesamten Zwischenwertpfads und der Daten nicht benannt.
- Der Guthabenzuschreiber verwendet 24-Bit-Addition und begrenzt das Guthaben auf 9.999.999 (`$98:967F`), wenn der obere Byte-/Wortvergleich die Grenze erreicht.
- Die Session-Abfrage kann eine weitere Runde wählen, wenn noch Guthaben vorliegt; bei null Guthaben läuft ein separater Dialog-/Endpfad.

## Reproduzierbare Fundstellen

Geprüfter Decomp-Pin: `91041650eadc44c80801a24eca026ecf43689590`; Recompiler-Hauptpin: `8c0c315d036ce38f48c18c1c766c78c7082e180b`.

- `src/menu/board_game_session.c`: Sessionstart, Runden-/Draw-Schleifen, gruppierte Auswahl, Verlust-/Replaypfad.
- `src/menu/board_game.c`: Zell-/Drawmischung, 12-Linienprüfung, Rundenreset und Tilemapsetup.
- `src/menu/board_game_selection.c`: verbleibende Ziehungen und Zellgruppen-Auswahl/Rotation.
- `src/menu/board_game_results.c`: Stakebegrenzung, Linienbonus und Guthabenbuchung.
- `src/system/wram.h`: Board-/Stake-/Guthabenfelder.

Keine ROM-Payload- oder Originalspiel-Laufzeitprüfung. Offene Arbeit: Werte-/Symbolmapping der Zellen, sichtbare Auswahlregeln, Sonderzüge, vollständige Payout-Formel, Raum-/Eventcaller und lokaler Vergleich der 13-vs-14 Drawcounts.
