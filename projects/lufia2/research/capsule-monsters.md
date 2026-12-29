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

## Fütterungs- und Formwechselpfad (Quellablauf)

Gelesene Funktionen im selben Checkout:

- `lib/lufia2-decomp/src/party/capsule_feed_actions.c`: Menü-/Fütterungssteuerung ab US-Adresse `$82:C683`, normale Tierwahl, Meteränderung und Formfortschritt.
- `lib/lufia2-decomp/src/party/capsule_feeding.c`: Nahrungsklassifizierung, Anzeige, Auswahl des Nahrungswerts und Sonderform-Nahrung.
- `lib/lufia2-decomp/src/party/capsule_feed_internal.h`: Arbeitsadressen und ROM-Tabellenadressen.

### Bestätigte Kontrolllogik

1. Die Fütterungsroutine setzt einen erwarteten CPU-Kontext voraus: PB `$82`, M=8, X=16, D=0, Dezimalmodus aus und Stack im angegebenen Bereich. Bei anderem Kontext übergibt sie an den Originalpfad zurück.
2. Die Nahrungsklassifizierung vergleicht den Item-Record zunächst mit der Sonderkennung `$0035`. Für andere Items wird die zum ausgewählten Capsule-Slot gehörende 16-Bit-Zeile aus dem Reversions-Nahrungsbereich gelesen. Die Klassifizierungsroutine liefert den Sonderfall über Carry/Accumulator an den Aufrufer; sie enthält keine ausgeschriebenen Itemnamen.
3. Der Sonderformpfad prüft das Formzustandsbyte des ausgewählten Slots. Er wählt abhängig vom gesetzten Sonderbit entweder den Eintrag aus der Evolutionsnahrungstabelle oder der Reversionsnahrungstabelle. Beim Evolutionszweig wird zusätzlich die aktuell ausgewählte Form mit dem zugehörigen Reversionsform-Eintrag verglichen. Nur bei passenden Tabellenwerten ändert er das Sonderbit und setzt die ausgewählte Form auf Form 5 beziehungsweise auf den gelesenen Reversionsformwert.
4. Der normale Pfad liest den Nahrungseintrag aus dem Item-Record-Puffer bei `WRAM_RECORD_BUFFER + $12`. Werte unter `$00C8` werden von der Tierwahl früh abgewiesen. Für die übrigen Werte liest der Code 16-Bit-Grenzen aus `$8E:E466` und erhöht den Tabellenindex paarweise, bis der Vergleich die passende Grenze erreicht. Der daraus berechnete Index wird als Nahrungstier in `$154D` abgelegt.
5. Danach vergleicht der Pfad die gewählte Nahrungsklasse mit dem vom Capsule-Menü gelieferten Slot-/Meterzustand. Die Partikelroutine wendet je Nahrungseinheit höchstens einen Meterpunkt an und erhöht den ausgewählten Meterwert nur, solange er unter `$20` liegt. Sobald der anschließende Metercheck genau `$20` ergibt, ruft der Pfad den Formfortschritt auf. Der Fortschritt setzt den Meter auf `$20`, erhöht die ausgewählte Form, aktualisiert den Form-/Recordzustand und setzt anschließend den zugehörigen Meterwert auf null. Diese Aussage beschreibt den Codepfad und nicht die vollständige Spielbedingung, unter der das Menü ihn aufruft.
6. Der nicht akzeptierte Tierpfad verringert einen nichtnull Meter-/Tierwert und verwendet eine form- und tierabhängige ROM-Tabelle ab `$8E:E48A` für die weitere Reaktion. Bei der animierten Nahrungsanwendung leitet die Partikelzahl sich aus dem ausgewählten Nahrungswert ab (`4 × Wert + 4`, bei `$20` gedeckelt); dadurch ist diese Animation mit der Meteranwendung gekoppelt. Die genauen Bytes und ihre sichtbare Bedeutung sind ohne ROM-Daten hier nicht belegt.

### Was dieser Befund nicht belegt

Die Quelllogik zeigt Auswahl, Vergleiche und Zustandsänderungen, aber der aktuelle Checkout enthält keine hier verfügbaren Originaltabellenbytes. Daher sind weder die konkreten Nahrungsklassen und Schwellen noch ihre Bezeichnungen, Items je Klasse, sichtbare Meterdarstellung, sämtliche Formgrenzen oder Folgen in einem Originalspielzustand verifiziert. Die Adresse `$8E:E48A` wird von mehreren lokalen Konstantennamen referenziert; ohne Abgleich mit den ROM-Bytes und dem gesamten Datenlayout wird sie hier nicht als eine eindeutig interpretierte Tabelle ausgegeben. Ein Quell- oder Synthetic-Harnesslauf beweist diese Werte nicht.

### Nächste konkrete Prüfung

- ROM-Tabelle `$8E:E466` und angrenzende Datenstruktur aus der exakt identifizierten USA-ROM lesen und Grenzen/Terminierung mit den aufrufenden Schleifen abgleichen.
- Die Nahrungstier-/Meter-Zellen des Capsule-Menüs im WRAM-Schema eindeutig zuordnen.
- Evolutions-/Reversionszeilen bei `$8E:E49A` und `$8E:E4A8` sowie Formdaten bei `$8E:E4B6` gegen die sieben Slot-IDs und zulässigen Formen tabellieren.
- Je Tabellenzeile synthetische Grenzfälle (unter Schwelle, gleich Schwelle, dazwischen, genau `$20`) gegen die emulierten 8-/16-Bit-Operationen testen; danach getrennt im Originalablauf prüfen.


## Kapselmonster im Battle-Turnpfad

Die Kapsel nimmt keinen der vier regulären Partyrecordplätze ein. Das Battle-Setup schreibt den Capsule-Recordpointer nach $7E:0A6C: zunächst wird $10DF als Capsule-Arbeitsrecord gesetzt; wenn $0A7F+1 auf 0 überläuft, setzt der Pfad den Pointer auf 0. Die Kapsel-Queue prüft diesen 16-Bit-Pointer separat.

Lufia2BattleQueueCapsuleTurn ($81:C294) fügt genau dann einen Zug ein, wenn der Pointer nichtnull ist und das Statusbyte am Capsule-Record mit Maske $2C keine Bits setzt. Der Pfad bildet Base-Priority plus Priority-Bonus, benutzt denselben Randomizer wie Enemyturns und setzt Actorbyte $10 (BATTLE_ACTOR_CAPSULE). Der Queueeintrag läuft durch denselben Insertor wie die übrigen Turns und ist drei Bytes breit: Actorbyte plus 16-Bit-Priorität. Beim Priority-Randomizer werden zwei RandomFraction-Aufrufe ausgeführt; der bereits dokumentierte Fraction-Helper verbraucht je drei skalierte RNG-Ziehungen, also sechs für diesen Capsule-Prioritywurf.

Beim Dispatch ist Actorbyte $10 ein eigener Nicht-Enemy-Zweig: Er lädt den Actionrecord bei $85:CDD0 und geht über $81:B1A3 in den konfigurierten Kampfscriptpfad. Wenn der Konfigurationsmarker aus ist, ist dessen Defaultpointer $85:EF20; sonst werden Pointer/Bank aus $11:24/$11:26 verwendet. Das belegt einen Scriptdispatch, aber nicht, welche Scriptbytes eine konkrete Kapsel ausführen, welche Ability gewählt wird oder ob alle gespeicherten Zustände im jeweiligen Encounter aktiv sind.

**Grenze:** Der Pointer-/Statuscheck und die Queueeinfügung sind codeverifiziert. Bedeutungen einzelner Statusbits innerhalb $2C, konkrete Kapsel-Actionrecords, konfigurierte Scriptwerte und das tatsächliche Zugverhalten benötigen weitere Record-/ROM-Payload oder Laufzeitbelege. Der Zielarray-Pfad initialisiert außerdem eine separate Capsule-Zielposition zunächst als unavailable; deren spätere Verfügbarkeit ist in diesem Abschnitt nicht aufgelöst.

Fundstellen: src/battle/battle_setup_internal.c (BattleFinalizeSetup); src/battle/battle_turn_order.c (Lufia2BattleQueueCapsuleTurn, BattleStageRandomizedTurnPriority); src/battle/battle_action_script.c (Lufia2BattleRunConfiguredScript); src/battle/battle_actions.c (Actorroute in Lufia2BattlePrepareAction); src/battle/battle_turn_priority.c; src/battle/battle_script.c (BattleRandomFraction); src/system/wram.h.

## Zielauswahl: fünfter Party-Slot ist nicht als Kapselziel belegt

Das Party-Zielarray hat fünf 4-Byte-Slots, der Cursor zählt bis fünf, aber nur die ersten vier werden aus normalen Party-Recordpointern befüllt. Der fünfte Slot wird bei vollständigem Zielrecordaufbau explizit auf unavailable ($FF an $1BC2) gesetzt. Im geprüften Ziel-/Battle-Code fand sich danach kein Writer, der den Slot freischaltet; die Cursorprüfung liest den Unavailable-Bytewert und überspringt ihn.

Daraus folgt keine bestätigte Kapsel-Zielauswahl. Der fünfte Slot hat weder einen belegten Kapselpointer noch belegte Koordinaten oder eine Freigaberoute. Das bleibt ein deaktivierter/ungeklärter Target-Slot. Die Suche deckt die lokalen dekompilierten Ziel-/Battle-C-Dateien ab; nicht rekonstruierte ROM-Pfade und Laufzeitverhalten sind nicht ausgeschlossen. Kein ROM-/Laufzeittest.

Fundstellen: `src/battle/battle_targets.c` (`TARGET_CAPSULE_UNAVAILABLE`, `TargetFinishPartyRecords`, `TargetCursorAvailable`); `src/battle/battle_target_helpers.c`; `src/system/wram.h` ($1BB0, fünf Slots).

## Battle-Target-Auswahl grenzt den reservierten Slot ein

Die Zielauswahl startet je nach Request-Bit 7 auf Party- oder Gegnerseite. Die normale Cursorlogik kennt fünf Party-Records; der Modus-3-Bestätigungspfad iteriert für die Mehrfachauswahl jedoch nur über die vier regulären Party-Selected-Bytes. Bei Maskenbildung wird ein Slot nur berücksichtigt, wenn sein Unavailable-Byte null ist. Der fünfte Slot bleibt mit $FF gesperrt und kann dadurch nicht in die publizierte Party-Zielmaske gelangen.

Das verstärkt den Befund, dass derzeit kein aktiver Capsule-Target-Pfad belegt ist. Es benennt weiterhin nicht den Zweck des reservierten Slots. Fundstellen und Modusdetails: [battle.md](battle.md#target-auswahl-modus-seitenwechsel-und-publizierte-maske), `src/battle/battle_targets.c`. Keine ROM-/Laufzeitprüfung.
