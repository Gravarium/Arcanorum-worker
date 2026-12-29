# Gruppe, Erfahrung und Levelaufstieg

## Belegstand und Referenz

Geprüfter Workspace-Quellstand: `Lufia2SNESRecomp` `8c0c315d036ce38f48c18c1c766c78c7082e180b`, eingebundenes `Lufia2Decomp` `91041650eadc44c80801a24eca026ecf43689590`. Die Funktionsmetadaten markieren die relevanten Routinen als `verified`; das ist kein neuer ROM-Differenztest. Die exakten USA-ROM-Wachstumstabellenbytes lagen im Workspace nicht vor.

## Belegte EXP-Berechnung

`Lufia2PartyExperienceForLevel` (`$81:F9E9`, `src/party/experience.c`) konstruiert den benötigten EXP-Schwellwert für die Arbeits-Levelzahl:

- Die aktuelle Charakter-/Member-ID kommt aus DP `$09FA`; die Levelzahl liegt in `$09FE`. EXP ist 24-Bit in `$0A2A–$0A2C`.
- Die Routine wählt in Bank `$97` einen Wachstumsdatensatz pro Charakter. Der im Quellcode angegebene Tabellenstart ist `$97:B633`, die Datensatzschrittweite `$70` Bytes. Der Startschritt für den Wachstumswert steht big-endian in einer Tabelle ab `$97:B99E`, indexiert mit `2 × Member-ID`.
- Die Routine summiert pro Levelschritt einen 32-Bit-Wert in fester Skalierung (die laufende Summe ist um 8 Bits skaliert). Die Step-Fortschreibung verwendet den SNES-Multiplikator und die Form `step += step × factor / 256`; ein neuer Faktor wird nach jeweils acht Levelstufen geladen.
- Nach dem Aufsummieren wird das obere 24-Bit-Ergebnis gebildet und 10 abgezogen. Diese Schwelle wird geschrieben und mit der 24-Bit-EXP des Records verglichen.
- Bei Arbeitslevel `>= $62` (98 dezimal) setzt die Routine die Schwelle auf `$98967F`, also 9.999.999. Der Levelaufstiegspfad selbst verhindert eine Inkrementierung, sobald der gespeicherte Level `$63` (99) ist.

Die Formelstruktur und Tabellenadressierung sind aus dem Quellcode belegt. Konkrete Startwerte/Faktoren je Charakter und die vollständige Levelkurve sind ohne ROM-Bytes nicht rekonstruiert.

## Levelprüfung und Aufrufreihenfolge

`Lufia2PartyLevelUpCheck` (`$81:F979`) liest die aktuelle Levelzahl aus dem ausgewählten Record, berechnet den Schwellwert neu und vergleicht 24-Bit-Records:

1. Zunächst wird der gespeicherte „nächste Level“-EXP-Wert bei Recordoffset `$62–$64` mit dem berechneten Wert verglichen. Bei Abweichung kehrt die Funktion mit A=`$02` zurück, bevor sie den aktuellen EXP-Stand als Level-Up prüft.
2. Danach wird aktuelle EXP bei Recordoffset `$5F–$61` mit dem Schwellwert verglichen. Ist der Level noch kleiner als 99 und reicht EXP aus, erhöht die Routine den Level um eins, berechnet die nächste Schwelle und schreibt sie bei `$62–$64`. Der Rückgabewert A=`$01` markiert den Aufstiegszweig; bei Level 99 wird nicht weiter erhöht.
3. `Lufia2PartyApplyLevel` (`$81:F7CA`) führt den Status-/Schwellwertcheck aus. Nur bei A=`$01` folgen die Wachstumsdaten, Statwachstum und die abgeleiteten Stat-Refresh-Aufrufe.
4. Die Battle-Results-Schleife ruft diesen Pfad wiederholt auf, solange das Aufstiegsresultat Carry gesetzt zurückgibt. Somit kann ein Kampf mehrere Level aufeinander anwenden; die Schleife beendet sich, wenn kein weiterer Levelaufstieg vorliegt.

Der Sonderrückgabewert A=`$02` ist im Aufrufer als „kein Aufstieg in diesem Durchlauf“ behandelt. Eine fachliche Erklärung, warum gespeicherte und neu berechnete Schwelle auseinanderliegen können, ist aus diesen Funktionen allein nicht belegt.

## Statwachstum

`Lufia2PartyStatGrowth` (`$81:F7ED`, `src/party/stat_growth.c`) arbeitet mit sieben 16-Bit-Stat-Caps bei `$0A1C` und sieben Gain-Bytes bei `$0A38`. Die Cap-/Basiswerte kommen über einen separaten Kindaufruf aus der Wachstumsdatenroutine; die sieben Felder sind hier noch nicht zuverlässig mit sichtbaren Statnamen verbunden.

- Die Funktion lädt den Level des Records und ruft die Cap-/Basisdatenroutine bei `$81:F87F` auf.
- Im sichtbaren C-Pfad werden sechs RNG-Aufrufe mit A=`5` ausgeführt und als Gain-Bytes in Zellen 1 bis 6 abgelegt. Danach wird Gain-Zelle 5 auf null gesetzt. Gain-Zelle 0 wird durch den vorigen Kindaufruf vorbereitet und in diesem Ausschnitt nicht hergeleitet.
- Die Zielprüfung läuft über alle sieben Felder. Ein 16-Bit-Cap von null setzt den zugehörigen Gain auf null. Bei Überlauf über die Zielgrenze begrenzt der Code den Gain anhand des Abstands zwischen aktuellem Wert und `cap + gain`; der Codepfad enthält für einen mindestens fünf Punkte großen Überstand eine instrumentierte Boundary-Rückgabe.
- Das Anwenden berechnet die Differenz zwischen `cap + begrenztem Gain` und aktuellem Statwert und addiert sie mit 16-Bit-Arithmetik. Die konkreten Cap-Werte, RNG-Ergebnisse je Level und Sonderfälle des Boundary-Pfads sind nicht aus den vorhandenen Tabellenbytes bestätigt.

Das ist eine Ablaufbeschreibung der emulierten Routinen. Sie reicht noch nicht, um eine vollständige Charakter-Statkurve ohne die Tabellen und die vorherige Cap-Datenroutine auszurechnen.

## EXP-Belohnungen im Kampf

`Lufia2BattleResults` (`$81:D9E1`, `src/battle/battle_results.c`) verarbeitet Rewards nach dem Kampf:

- Battle-EXP ist ein 24-Bit-Wert bei `WRAM_BATTLE_EXPERIENCE_REWARD`. Für bis zu vier Battle-Party-Slots iteriert der Ergebniscode über die vorhandenen Memberrecords. Für jeden vorhandenen, nicht als `DOWNED` markierten Member wird der volle Battle-EXP-Wert zum 24-Bit-EXP-Record addiert; dieser Quellpfad teilt die Belohnung nicht durch die Anzahl der aktiven Mitglieder.
- Addition und Reward-Skalierung saturieren bei 9.999.999. Wenn Battle-Flagbyte `$0B51` Bit `$08` gesetzt ist, wird sowohl EXP als auch Gold durch zwei 24-Bit-Linksverschiebungen bis maximal vierfach skaliert, sofern der Zwischenschritt nicht bereits in die Sättigung läuft.
- Nach dem Addieren werden Levelaufstiege wiederholt geprüft und abgewickelt. Der Report zieht die EXP anschließend nicht aus dem Record ab; die Subtraktionsroutine bildet den Rest bis zum nächsten Schwellwert in temporären DP-Ausgabebytes für die Ergebnisanzeige.
- Capsule-EXP läuft über einen getrennten Award-/Levelpfad in derselben Battle-Results-Routine; Details bleiben im Kapselmonster-Bericht.

Die Wirkung von Battle-Flag `$0B51/$08` hat hier keinen sicher zugeordneten sichtbaren Namen. Die konkrete Battle-Reward-Quelle je Gegner, Boss- und Sonderkampf sowie alle Active-/Downed-Sonderfälle brauchen weitere Caller- und Laufzeitprüfung.

## Offene Daten und Prüfungen

- Tabellen `$97:B633–` und `$97:B99E` aus der exakten USA-ROM auslesen, Grenzen/Datensatzlayout prüfen und die sieben Charakterkurven mit Testfällen tabellieren.
- Die Cap-/Basisdatenroutine `$81:F87F` vom Aufrufer bis zu ihren ROM-Tabellen verfolgen; sieben Slots sichtbaren Statnamen zuordnen.
- Level-up-Growth mit kontrollierten Seeds und 16-Bit-Grenzfällen gegen die C-Routine und anschließend gegen das Original prüfen.
- Battle-Flag `$0B51` Herkunft/Setzer und die EXP-/Gold-Reward-Aggregation vor BattleResults verfolgen.
- Partywechsel, kampfunfähige Figuren, Level 99, EXP-Cap und mehrere Level-Ups in einem Kampf separat testen und mit sichtbaren Ergebnistexten abgleichen.
- Japan-/Deutschland-Regionsvergleich nicht begonnen.

## Quellfundstellen

- `lib/lufia2-decomp/src/party/experience.c`: 24-Bit-Levelkurve, Tabellenadressierung und 98/99-Cap.
- `lib/lufia2-decomp/src/party/level_up.c`: Schwellwertvergleich und Level-Inkrement.
- `lib/lufia2-decomp/src/party/stat_growth.c`: sieben Gains/Caps, RNG-Aufrufe und Anwendung.
- `lib/lufia2-decomp/src/battle/battle_results.c`: EXP-Reward, Scaling, aktive Party und Level-Up-Schleife.
- `lib/lufia2-decomp/src/system/wram.h`: Battle-Reward-WRAM.
- `lib/lufia2-decomp/docs/FUNCTION_INDEX.md`: Adress- und `verified`-Einträge für die obigen Funktionen.


## Party-, Feldactor- und Kampfslot-Kapazitäten

Die feste Gruppengröße ist nicht in allen Systemen gleich. Die folgenden Grenzen sind Array-/Kontrollflussbefunde aus dem gepinnten C-Quellstand, keine Aussage über gleichzeitig sichtbare Figuren in jeder Szene:

| Kontext | Kapazität | Belegter Aufbau |
|---|---:|---|
| Menü-/aktive Charaktergruppe | 4 Charaktere | `Lufia2PartyAddMenuMember` scannt vier `WRAM_MENU_PARTY_FIRST_ID`-Slots; bei keinem freien Slot wird A=1 mit Carry gesetzt, bei doppelter ID A=2 mit Carry. `WRAM_MENU_PARTY_CHARACTER_OFFSET` enthält vier Recordpointer-Offsets. |
| Feldszene | 5 Scene-Party-IDs | `WRAM_SCENE_PARTY_IDS_COUNT=5`; Reset setzt Slot 0 auf ID 0 und die Slots 1–4 auf `$FF`. `Lufia2FieldRebuildPartyActors` läuft über bis zu fünf IDs, bricht aber bei Single-Actor-/Hidden-Sprite-Bedingungen vorzeitig ab. Das belegt fünf Scene-Actor-Einträge, nicht fünf Battle-Party-Mitglieder. |
| Kampf, normale Party | 4 Records | `BattleCopyPartyFormation` übernimmt den Menücount und kopiert vier Party-IDs sowie die vier zugehörigen Character-Recordpointer. Die Turnqueue durchläuft nur den dynamischen Menücount. |
| Kampf, Kapsel | 1 eigener Record | `WRAM_BATTLE_CAPSULE_RECORD` liegt direkt hinter den vier 2-Byte-Party-Recordpointern. `BattleFinalizeSetup` setzt den Kapselpointer separat und nullt ihn, wenn keine Kapsel aktiv ist. `BattleQueueCapsuleTurn` prüft diesen Pointer separat von der Partyqueue. |
| Kampf, Gegner | 6 Records | `WRAM_BATTLE_ENEMY_RECORDS_COUNT=6`; Gegnerqueue und Ziel-/Spritepfade laufen über sechs Slots. |

Der Party-seitige Battle-Active-Mask-Helper scannt Pointeroffsets 0, 2, 4, 6 und 8. Die ersten vier sind die normalen Party-Records; Offset 8 ist der separate Kapselpointer. Ein gesetztes Statusbit `$04` macht einen vorhandenen Record für diese Maske inaktiv. Enemy-Active-Mask scannt sechs Pointer und setzt das Side-Bit `$80`. Damit sind auf der Spielerseite höchstens vier normale Battler plus eine Kapsel als fünf Maskenpositionen adressierbar; die Kapsel ist kein fünfter Menü-Partyplatz.

Getrennt davon besitzt die Feldszene fünf Party-ID-/Follow-Slots. Das kann für sichtbar folgende Scene-Actors relevant sein, erweitert aber nicht die durch Menü- und Battle-Datensätze belegte Vierergruppe. Diese Layouts zeigen technische Erweiterungspunkte für ein eigenes Spiel, aber keine unveränderte Originalregel für beliebig viele NPCs.

Fundstellen: `system/wram.h` (`WRAM_SCENE_PARTY_IDS_COUNT`, `WRAM_FOLLOW_SLOTS_COUNT`, Party-/Capsule-/Enemy-Pointerbereiche); `party/party_records.c` (`Lufia2PartyAddMenuMember`, `$81:F723`); `actor/party_scene.c` (`Lufia2FieldRebuildPartyActors`, `$84:8204`); `battle_setup_internal.c` (`BattleCopyPartyFormation`, `BattleFinalizeSetup`); `battle_util.c` (`Lufia2BattleActiveMask`, `$81:B264`); `battle_turn_order.c` (`Lufia2BattleQueueCapsuleTurn`, `$81:C294`).


## Feld-Party-Skriptbefehle und Eintragsgrenze

Die fünf Slots der Feldszene sind ein eigener Laufzeitbereich und werden durch Textbefehle verändert. Das Add-Kommando bei $80:A5C8 liest eine Byte-ID, prüft sie auf Duplikate über alle fünf Scene-Slots und fügt sie am ersten Slot mit gesetztem Bit 7 ein (im regulären Sentinelfall ist das $FF). Bei einem Duplikat kehrt der Befehl ohne Listenänderung und ohne Actor-Neuaufbau zurück. Das Remove-Kommando bei $80:A5FF sucht die ID, verschiebt danach folgende Slots nach links und schreibt $FF in Slot 4. Bei erfolgreicher Änderung ruft beides den Feld-Party-Rebuilder $84:8204 auf. Es gibt in dieser Liste keinen separaten Membercount; der Rebuilder prüft die fünf Slot-IDs und initialisiert jeden Slot, dessen ID-Bit 7 nicht gesetzt ist, sofern Single-Actor-/Hidden-Sprite-Abbruchbedingungen nicht greifen.

**Grenzfall im statischen Kontrollfluss:** Wenn Add in allen fünf Slots kein gesetztes Bit 7 findet, setzt der Code X wieder auf 0 und schreibt die neue ID dort. Das ist ein belegter Überschreibpfad, kein sicher erreichbarer Spielzustand. Ob Skriptdaten oder andere Invarianten eine volle Liste verhindern, ist ohne ROM-/Eventdaten nicht geklärt. Der Bericht behandelt fünf Slots daher als Feldlisten-Kapazität, nicht als Beweis, dass das Original fünf beliebige Gruppenmitglieder regulär zulässt.

Die Menü-/Battle-Gruppe bleibt getrennt: Menü und Kampf besitzen vier Charakterplätze; der Kampf führt zusätzlich genau einen Kapselrecord in einem eigenen Pointerfeld. Ein mögliches Feld-Actor-Layout darf deshalb nicht als Zahl der gleichzeitig aktiven regulären Kampffiguren gelesen werden.

Fundstellen: src/text/text_party_commands.c (ADD_PARTY_MEMBER $A5C8, REMOVE_PARTY_MEMBER $A5FF, ChangePartyMembership); src/field/field_scene_reset.c (Initialisierung der Scene-Party-Slots); src/actor/party_scene.c (Lufia2FieldRebuildPartyActors, $84:8204); src/system/wram.h (WRAM_SCENE_PARTY_IDS_COUNT=5, WRAM_MENU_PARTY_CHARACTER_OFFSET_COUNT=4, WRAM_BATTLE_PARTY_RECORDS_COUNT=4). Keine ROM-Skriptzuordnung und kein Laufzeitversuch in dieser Analyse.
