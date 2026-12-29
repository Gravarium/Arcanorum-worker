# Poker-Subsystem: Runden, Handwertung und Guthaben

## Belegstatus und Umfang

Der Bericht fasst nur die im gepinnten portablen Quellcode sichtbaren Abläufe zusammen. Dateinamen und Funktionssymbole nennen den Bereich Poker; sie belegen keine konkrete Beschriftung im Spielmenü. Die ROM-/Kartendatenpayload und ein Original-Laufzeittest lagen für diesen Schritt nicht vor.

## Spielablauf

`Lufia2PokerRun` initialisiert den Tischzustand, setzt Carryover auf 0 und initialisiert drei Gegnerindexwerte (`0, 1, 2`) sowie drei zugehörige Rohwerte (`50, 40, 30`). Ihre genaue Bedeutung und ihr Bezug zu Gegnerverhalten sind aus dieser Initialisierung allein offen.

Vor dem Einstieg in eine Runde prüft `ChargePokerEntry` das 24-Bit-Guthaben (`WRAM_MENU_EXCHANGE_BALANCE`) und zieht 10 ab; wenn die 24-Bit-Subtraktion nicht möglich ist, wird der Leerguthabenpfad genommen. Danach werden Hände ausgeteilt und die Rundenroutine läuft über vier Sitzindexe: die Spieler-/Gegnerstake-Summe addiert Sitz 0 bis 3; die Ergebnisroutine wertet Handindexe 0 bis 3 aus.

Die Rundenroutine setzt Aktionszustand und Rundenstake zurück, lässt die vier Sitzaktionen ausführen und summiert den Rundenbetrag zum Gesamtpot. Bei Statuswert 3 verlässt sie den normalen Rundenloop. Nach der Rangwertung verzweigt der Hauptablauf in Gleichstand oder Potvergabe. Der Gleichstandspfad addiert den Pot zum Carryover und begrenzt diesen Feldwert auf 60.000. Nach einem nicht gebundenen Ergebnis läuft die Auszahlung und anschließend die Replayauswahl.

## Handwertung

`Lufia2PokerMeasureHand` bereitet zunächst Kartenbytes für die Wertung vor. Die folgenden Helfer:
- maskieren Rang-/Suitanteile in den 16-Bit-Arbeitskarten;
- zählen wiederholte Rangwerte;
- untersuchen aufeinanderfolgende Rangwerte;
- prüfen, ob alle sichtbaren Karten dieselbe Suitmaske tragen;
- schreiben Rang-/Zeilen-/Wertfelder für den Sitz.

`Lufia2PokerClassifyHand` setzt aus diesen Messwerten eine kompakte Klassen-/Gewichtsdarstellung zusammen. `Lufia2PokerRankHands` verarbeitet vier Sitzindexe und sortiert Rang- und Tie-break-Werte mit der zugehörigen Sitzreihenfolge. Die Programmstruktur belegt diese Prüfschritte, aber nicht die in der UI verwendeten Handnamen oder die vollständige Wertungstabelle; dafür müssen Kartenpayload, Text-/Symbolreferenzen und die Vergleichszweige gemeinsam rekonstruiert werden.

## Stake- und Guthabenpfade

- Der Haupteinstieg zieht eine feste Eintrittssumme von 10 aus dem dreibyteigen Exchange-Guthaben ab.
- Die Stake-/Pot-Daten werden pro Sitz als Wörter geführt; `Lufia2PokerSumStakes` addiert die drei Gegnersitze zur Spielerposition.
- Bei Gleichstand wird der Pot in ein Carryover-Feld übertragen und dort mit dem Grenzwert 60.000 verglichen.
- Die Auszahlroutine führt Pot und Carryover zusammen und übergibt das Ergebnis über Menü-/Guthabenhelper. Eine vollständige Obergrenzen- und Overflowmatrix für alle Werte ist hier noch nicht belegt; der konkrete UI- und Menüpfad wird separat geprüft.

## Offene Fragen

- Originalbezeichnungen der Wertungskategorien und verwendete Text-/Grafikressourcen.
- Karten-/Deckbytes, Verteilung, Joker-/Sonderregeln und genaue Draw-/Discard-Entscheidungen.
- Bedeutung der drei initiierten Gegnerwerte und vollständiger AI-/RNG-Aufrufpfad.
- Sichere Auszahlungssättigung und alle 16-/24-Bit-Overflowfälle.
- Konkrete Tisch-/Eventaufrufer, Replay-/Abbruchbedingungen und Verhalten im Original.

## Fundstellen

Geprüfter Decomp-Pin: `91041650eadc44c80801a24eca026ecf43689590`; Recompiler-Hauptpin: `8c0c315d036ce38f48c18c1c766c78c7082e180b`.

- `src/menu/poker.c`: Eintritt, vier Sitzwerte, Rundenloop, Tie-/Pot-/Replayablauf.
- `src/menu/poker_results.c`: Kartenmasken, Paare/Rangfolgen/Suits, Rangklassifizierung und Sitzsortierung.
- `src/menu/card_game_stakes.c`: Stake abbuchen/erstatten und Präsentation.
- `src/system/wram.h`: Stake-/Hand-/Seat-/Carryover-/Balancefelder.

Keine ROM-Payload- oder Laufzeitprüfung.
