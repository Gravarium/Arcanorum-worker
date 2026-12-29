# Kapselmonster: belegter Quellstand

## Referenz und Grenzen

Dieser Bericht beschreibt nur Verhalten, das im aktuell wiederhergestellten C-Quellstand verfolgt wurde. Referenzcheckout: `Cellenseres/Lufia2SNESRecomp` commit `8c0c315`; eingebundenes `Lufia2Decomp`-Submodul `91041650eadc44c80801a24eca026ecf43689590`. Die relevante Funktionsinventur markiert die ausgewählten Funktionen als `verified`; das belegt weder vollständige Spielabdeckung noch eine neue Original-ROM-Differenzprüfung. Die getrennten ROM-Dateien waren in diesem Workspace nicht verfügbar.

## Bestätigte Daten- und Ablaufbefunde

- Die Quellkonstanten reservieren sieben gespeicherte Capsule-Levelbytes, sieben 3-Byte-Erfahrungswerte und sieben Stat-Sätze mit je fünf Bytes: Levelbasis `$7F:F1A3`, EXP-Basis `$7F:F1AA`, Statbasis `$7F:F180`. Die Offsets werden aus der ausgewählten ID mit `3 × ID` für EXP und `5 × ID` für Stats berechnet. Diese Adressen und Feldnamen allein beweisen nicht, wie die Werte in den dauerhaften Spielstand geschrieben werden.
- Auswahlzustand liegt getrennt davon: Capsule-ID `$7E:11A3`, Form `$7E:11A4`, Recordpointer `$7E:09C4`, gespeicherter Index `$7E:09D9`, EXP-Offset `$7E:09DB`, Stat-Offset `$7E:09DD`. Der Arbeitsbereich enthält Level bei `$7E:10ED`, zehn temporäre Statbytes ab `$7E:10DF`, Levelstart-EXP ab `$7E:113E` und den separat geführten Level-EXP-Wert ab `$7E:1141` (jeweils drei Bytes).
- Der Recordresolver akzeptiert den 65816-Kontext PB `$82`, M=8, X=16, D=0. Er bildet aus Capsule-ID und Form einen Tabellenindex, liest einen 16-Bit-Eintrag aus der Tabelle ab `$97:DCB8`, addiert die Basis `$DCB8` und speichert den resultierenden Recordoffset. Die konkreten Form-/Recordwerte hängen von den noch nicht ausgeschriebenen Tabelleneinträgen ab.
- Das Level-EXP wird dreibyteweise verarbeitet. Bei Arbeitslevel `>= 98` setzt die Routine den Wert auf `9.999.999` (`$98967F`). Unterhalb der Grenze startet der EXP-Schritt bei 20; weitere Schritte verwenden einen ROM-Wachstumsfaktor ab `$8E:E4CB` und die emulierten SNES-Multiplikatorregister. Die vollständige Levelkurve ist aus diesem Befund noch nicht tabelliert.
- Die Statwachstumsroutine verarbeitet sechs Recordwerte. Je Levelschritt liest sie einen Ratebyte aus `$A6:F420`; die Form beeinflusst das Halbieren der Rate, die Summe wird am Ende vier Bits nach rechts geschoben und zum Basiswert addiert. Die konkreten Rates, Rundungsfälle über alle Formen und endgültigen Statnamen müssen mit Tabellendaten und Aufrufern abgeglichen werden.
- Fähigkeitsauswahl verwendet die als A übergebene Ability-ID zur Auswahl des 16-Bit-Maskeneintrags aus `$8E:D8C3 + 2 × Ability-ID` und verschiebt ihn pro zusätzlicher Form jeweils drei Bits nach links. Ein Fähigkeitsbit wird gegen die 16-Bit-Flagzelle des ausgewählten Capsule-Slots geprüft. Der Unlock-Pfad setzt das Bit nur, wenn der ausgewählte Capsule-Record am Offset `18 + Ability-ID` einen nichtnull Eintrag besitzt; bei fehlendem Eintrag oder bereits gesetztem Bit kehrt der Pfad mit Carry gesetzt zurück. Die sichtbaren Fähigkeitsnamen und der spielweite Lernzeitpunkt sind noch nicht zugeordnet.
- Die Formroutine `$82:C515` liest Formdaten aus `$8E:E485` für sieben Slots und aktualisiert Slots, die als vorhanden markiert sind. Der Feeding-Pfad prüft Itemfelder, klassifiziert Nahrung, wählt eine Nahrungstier und aktualisiert Meter-/Menüzustand. Die exakten Nahrungsklassen und Formschwellen sind hier noch nicht vollständig rekonstruiert.
- Der Resetpfad `$82:C2FD` läuft nur, wenn der aktive Recordindex `$0A7F` gleich 7 ist. Er setzt sieben gespeicherte Capsule-Level auf 1, nullt 21 gespeicherte EXP-Bytes und löscht das gemeinsame Flagbyte plus 20 Flagbytes. Im selben Pfad folgen Record-/Stat-Neuberechnungsschritte. Daraus allein folgt nicht, dass die fünf gespeicherten Statbytes gelöscht oder ein Batteriestand geschrieben wird.

## Quellfundstellen

- `lib/lufia2-decomp/src/system/wram.h`: Capsule-WRAM-/Savebereich-Konstanten und Feldgrößen.
- `lib/lufia2-decomp/src/party/capsule_records.c`: Recordauflösung, Formindex, gespeicherte Offsets, Laden gespeicherter Werte und Flagclear.
- `lib/lufia2-decomp/src/party/capsule_abilities.c`: Ability-Masken, ausgewählte Flagzelle, Fähigkeitszugriff und Unlock.
- `lib/lufia2-decomp/src/party/capsule_experience.c`: 24-Bit-EXP, Levelgrenze und Wachstumsfaktorberechnung.
- `lib/lufia2-decomp/src/party/capsule_stat_growth.c`: form-/levelabhängige Raten und abgeleitete Statwerte.
- `lib/lufia2-decomp/src/party/capsule.c` und `capsule_feed_actions.c`: Formrefresh, Reset, Nahrung und Formwechsel.
- `src/decomp_bridge/capsule_experience.c` und `capsule_growth.c` im PC-Recompiler: zeitbegrenzte Native-Spans für die US-Adressen `$82:CE52` ff. und `$82:D31C` ff.; die Guards verlangen konkrete Registerbreiten, Bank-/DP-/Stackbedingungen und begrenzen einzelne Schritte. Sie ersetzen keinen Original-ROM-Laufzeitnachweis.

## Noch offen

- Die sieben Capsule-IDs/Formen mit konkreten Record-/Fähigkeits-/Wachstumstabellenwerten verbinden.
- Nahrungsklassen, Nahrungstierwahl, Metergrenzen, Formwechsel und deren Folgen samt Sonderfällen pro Form verfolgen.
- Ability-Namen, Bitzuordnung, Lernschwellen und Aufrufreihenfolge aus ROM-Tabellen, Dialogen und Laufzeitpfaden bestimmen.
- Level-up- und Statwachstumsformeln für alle Level/Formen einschließlich Überläufen gegen belastbare Testfälle prüfen.
- Speichern, Laden und Reset über alle Aufrufer hinweg verfolgen; `$7F`-Arbeits-/Speicherbereiche nicht ohne Beleg als dauerhafte Datei-Persistenz einstufen.
- Den vorherigen lokalen Capsule-Teststand wiederherstellen und gegen diesen Checkout erneut ausführen. Die früher notierten 31/31 CTests wurden hier nicht reproduziert; der aktuelle CTest-Aufruf fand keine registrierten Tests.

## Status

Belegstatus: **Quellablauf teilweise nachvollzogen; Original-ROM-Laufzeit und vollständige Tabellen-/Questzuordnung offen.** Der synthetische Harness unter `tests/capsule_resume_test.c` besteht mit 178 Checks, einschließlich dreier Unlock-Fälle; Details und Wiederholungsbefehl stehen in `tests/README.md`. Keine ROM-Datei, kein Originalcode und keine extrahierten Originalressourcen werden in diesem öffentlichen Bereich abgelegt.