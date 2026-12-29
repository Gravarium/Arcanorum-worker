# Card-Table-/Spaltenpfad: Session, Auswahl und Auswertung

## Belegstatus

Analysiert wurde der gepinnte portable C-Quellstand:

- Recompiler `8c0c315d036ce38f48c18c1c766c78c7082e180b`
- Decomp `91041650eadc44c80801a24eca026ecf43689590`
- Funktionsindex: `lib/lufia2-decomp/docs/FUNCTION_INDEX.md`

Der Index führt die unten genannten Einstiegspunkte als `verified`; dieser Audit-Schritt hat keine ROM-Differentialprüfung oder Original-Laufzeitsitzung wiederholt. Im lokalen Workspace lag keine ROM-/Spieldaten-Payload vor. Die internen Namen `card_table`, Spalten-/Symbolvariablen und die Quelllogik belegen einen walzen-/spaltenähnlichen Ablauf. Sie bestätigen nicht die sichtbare Originalbezeichnung im Menü. Die konkrete Symboltabelle und die Odds-Payloads wurden nicht gelesen.

## Zwei Session-Varianten

`Lufia2CardTableRunSession` bei `$84:DA9B` ist der öffentliche Session-Einstieg. Die Initialisierung unterscheidet reguläre und alternative Variante: Palette-/Grafikressourcen, Textmodus und nachfolgende Calls variieren. Die Session setzt Phasen-/Displayzustand und räumt ihn beim Schließen wieder auf.

In der regulären Session wird eine Runde angeboten, solange der Rundenzähler noch nicht null ist. Nach dessen Ende wird das 24-Bit Exchange-Guthaben geprüft; bei Null wird der Guthabenpfad beendet, andernfalls wird für die Fortsetzung mindestens 10 Guthaben verlangt. Die alternative Session vergleicht das Guthaben mit dem jeweiligen Einsatz. Nach der Nutzereingabe werden Spalten gestartet, eine Runde abgewickelt und gegebenenfalls ausgezahlt.

Die Implementierung nutzt viele weitere Routinen über Child-Calls. Wenn Ausführungskontext, CPU-Breiten oder Rückkehradresse nicht passen, geben die Routinen an die jeweilige ursprüngliche Continuation ab. Das ist ein Port-/Recompiler-Vertrag, keine Spielregel.

## Spalten und Treffer

- `Lufia2CardTableStartColumns` (`$84:E92A`) startet die Spaltenbewegung.
- `Lufia2CardTableStopColumn` (`$84:E5B5`) stoppt eine Spalte; die alternative Outcome-Routine stoppt drei Spaltenindizes sequenziell und führt dafür Verzögerungen aus.
- `Lufia2CardTableBuildColumnMatches` (`$84:E829`) setzt Matchtypen zurück, liest bis zu drei Spaltenpuffer und vergleicht Symbolpositionen in wiederholten Dreiergruppen sowie zwei zusätzlichen Dreiergruppen. Trefferzähler und Symbolwerte landen in getrennten Tabellen.
- Der Trefferaufbau verarbeitet je Spalte 58 Bytes als Quellschritt; die Bedeutung der vollständigen Tile-/Symbolcodierung ist ohne Ressourcenpayload offen.

Das spricht für ein Spalten-/Walzenspiel. Ob UI und Originalregeln es ausdrücklich „Slot“ nennen, ist nicht belegt.

## Einsatz und Linien

`Lufia2CardTableChooseLines` (`$84:E194`) verarbeitet die Eingabe, hebt gewählte Linien visuell hervor und kann in manchen Varianten zusätzliche Linien anbieten. `Lufia2CardTableSpendCredit` (`$84:E2A8`) verbraucht erst einen vorhandenen Rundenguthaben-Zähler. Wenn keiner vorhanden ist, versucht die Routine 10 Einheiten vom 24-Bit Exchange-Guthaben abzuziehen. Die Subtraktion prüft dabei auch das obere Wort; wenn das Guthaben nicht reicht, wird der Mangelpfad zurückgegeben. Daher ist „10“ als Einsatz-/Kreditbetrag dieser konkreten Routine belegt, nicht als universeller Preis jeder Variante.

Die Speicherfelder für Auswahl, Layout und Linien werden getrennt geführt. Ein genauer sichtbarer Linienplan kann aus diesen Codepfaden allein nicht sicher rekonstruiert werden.

## Moduswahl und Ergebnis

`Lufia2CardTableChooseRoundMode` (`$84:DEDC`) wählt bzw. löst Rundenzustände mit Zufallsservice-Aufrufen auf. Der Ablauf unterscheidet einen Jackpot-Modus, einen Bonus-Modus, allgemeine Moduswahl und einen Countdown-/Counter-Modus. Er verwendet Tabellenbereiche bei `$84:F2F0` und `$84:F2FC` für Odds; ohne ROM-Payload lassen sich weder Einträge noch konkrete Chancen verifizieren. Es wäre nicht belastbar, daraus Prozentwerte zu berechnen.

`Lufia2CardTableEvaluateMatches` (`$84:E489`) wertet reguläre Treffer aus. Der Quellpfad behandelt Symbol 7 gesondert und addiert dort in bestimmten Fällen 2 zum temporären Betrag. Symbolwerte 1 und 2 leiten in gesonderte Jackpot- bzw. Bonusrunden. Ein weiterer Trefferpfad addiert 8. Das sind Rohwerte in der C-Rekonstruktion; ihre sichtbare Bezeichnung oder Umrechnung in Münzen ist aus diesen Routinen allein nicht bewiesen.

Der Jackpot-Unterpfad setzt u. a. einen temporären Betrag auf 15 und konfiguriert Countdown-/Sonderzustand; der Bonus-Unterpfad setzt ebenfalls temporäre Werte und eine Rundenzahl. Die eigentliche Auszahlung ist animiert und wird über Guthaben-/Anzeigeroutinen verteilt. Für die alternative Variante verwendet `AddAlternateLinePayout` eine 1000er-Erhöhung im Jackpotfall und 300 im Symbol-2-Fall; die Zahlen sind aus Quelloperationen belegt, aber ohne UI-/Datenpayload nicht als vollständiger Auszahlungsschlüssel zu verstehen.

## Persistenz- und Datenfragen

Der Pfad verwendet `WRAM_MENU_EXCHANGE_BALANCE` (24 Bit) und modulare Card-Table-Felder für Variante, Auswahl, vorherige Hand/Symbole, Rundenzähler und Auszahlung. Damit ist eine Guthabenabhängigkeit belegt. Ob dieses Guthaben über Speichern/Laden oder über eine Sitzung hinaus erhalten bleibt, ist aus den hier geprüften Routinen nicht vollständig verfolgt.

Offen bleiben insbesondere:

- sichtbarer Menüname und genaue Spielregeln der beiden Varianten
- Symbol- und Linien-Payload sowie UI-Textzuordnung
- Odds-Werte an den genannten ROM-Adressen
- vollständige Semantik der numerischen Beträge und deren Darstellung
- Guthaben-Persistenz über Speicher-/Ladepfade
- Laufzeitverhalten der Child-Call-Abhängigkeiten im Original
