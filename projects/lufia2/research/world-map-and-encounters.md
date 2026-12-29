# Weltkarte und Zufallsbegegnungen

## Umfang und Beleggrenze

Dieser Bericht verfolgt den Weltkarten-Begegnungscheck im gepinnten Decomp-Quellstand `91041650eadc44c80801a24eca026ecf43689590` und dem Recompiler-Pin `8c0c315d036ce38f48c18c1c766c78c7082e180b`. Er beschreibt den nativen Ablauf, nicht die tatsächlichen Encountergruppen aus der USA-ROM. Der lokale Checkout enthält Programmcode, aber keine `gamedata`-Payload. Es wurden keine ROM-Laufzeitbeobachtungen für die hier beschriebenen Pfade gemacht.

## Aufruf und Sperrbedingungen

`RunWorldMapFrames` ruft beim Spieler im Zellzentrum nach `$86:9E4F` (`Lufia2WorldMapApplyRegionRecord`) den Check `$86:9C71` (`Lufia2WorldMapCheckEncounter`) auf. Im Encounter-Check gilt:

1. Ein nichtnulles `$09EA` (Encounter disabled) oder ein nichtnuller Weltkartenmodus überspringt den Check.
2. Ein nichtnulles `$123F` (Encounter lock) überspringt ihn ebenfalls.
3. Sonst wird `$11E4` als vorheriger Wert des Bewegungszählers geprüft. Wenn `$11E4+1` in 8 Bit zu 0 wird, gilt der Encounter-Check unmittelbar als erfolgreich.
4. Andernfalls muss `$11E3 >= 6` sein. Ist `$11E3 == $11E4`, wird kein neuer Versuch gemacht.
5. Der Zufallsbereich wird als `min($11E3 + $D6, $FF)` gebildet. `$80:8299` skaliert einen RNG-Bytewert auf `0..A-1`; der resultierende Wert wird mit `$DC` verglichen. Erst bei `random_scaled >= $DC` ist der gewöhnliche Check erfolgreich.

Der Quellcode für Weltkarten-Streaming erhöht `$11E3` bei einer Änderung der Kamera-Zelle und sättigt bei `$FF`. Im Encounterpfad wird derselbe Speicherwert als Schrittzähler gelesen. `$11E4` wird hier als vorheriger Schrittwert beschrieben, ist im selben Weltkartenmodul aber auch `WORLD_VIEW_REQUEST`; die Rolle ist kontextabhängig und sollte nicht als unabhängige dauerhafte Variable modelliert werden.

### Bytegenaue Wahrscheinlichkeit des gewöhnlichen Checks

Für einen 8-Bit-RNG-Bytewert `r` und den skalierten Bereich `A` lautet die geprüfte Vergleichsgröße `floor(r*A/256)`. Bei `A <= 220` kann sie `$DC` nicht erreichen. Die Schwelle wird daher bei Zähler 6 noch nie, ab Zähler 7 mit wachsender Anzahl von Rohbytewerten und ab Zähler 41 mit dem gesättigten Bereich 255 geprüft:

| `$11E3` | `A` nach Addition/Sättigung | Rohwerte `r`, die den Vergleich bestehen |
|---:|---:|---:|
| 6 | 220 | 0 von 256 |
| 7 | 221 | 1 von 256 |
| 8 | 222 | 2 von 256 |
| 39 | 253 | 33 von 256 |
| 40 | 254 | 34 von 256 |
| 41+ | 255 | 35 von 256 |

Das sind exakte Resultate des 8-Bit-Produkthochbytes, nicht eine angenommene lineare Prozentzahl. Die Zählerstände selbst hängen davon ab, wann die Weltkartenroutine eine Kamera-Zelle als geändert markiert und wann der Check läuft.

## Auswahl einer Sonderbegegnung

Wenn `$09E1` (Special Encounters) null ist, folgt die normale Regionsauswahl. Ist es nicht null:

- Ein gesetzter `$09E0`-Lock unterbindet die Sonderauswahl.
- Wenn der vorige Schrittwert nicht `$FF` ist, wird `$11E3` auf 0 gesetzt und `RandomScale(100)` gezogen. Ergebnisse ab 40 beenden diesen Versuch ohne Encounter. Die unverzerrte Anzahl zugrunde liegender RNG-Bytes für Werte kleiner 40 beträgt 103/256; das skalierte 0–99-Ergebnis ist wegen ganzzahliger Abbildung nicht exakt gleichverteilt.
- Bei vorherigem Schrittwert `$FF` wird dieser 100er-Gate übersprungen.
- Danach wird `RandomScale(6)` gezogen (Buckethäufigkeiten je 256 Rohbytes: 43, 43, 42, 43, 43, 42). Ein aus `$0BBB` abgeleiteter Levelanteil ist `floor(min(max(Level-30,0),18)/2)`. Die Summe ist Tabellenindex 0–14 in `$86:9DC7`; das gelesene Gruppenbyte wird als Encountergruppe gesetzt. Encounterart wird auf 3 gesetzt.

Belegt ist damit die Auswahlrechnung und die Tabellenadresse. Welche konkrete Gruppe hinter einem Tabellenindex liegt und welche Story-/Regionsbedingung `$09E1` oder `$09E0` setzt, ist ohne ROM-/WRAM-Payload und vollständigen Writer-Pfad offen.

## Normale Regionsauswahl

Die Position wird auf einen 4×4-Tile-Block abgebildet. Der genaue Indexausdruck des Byte-/Wortpfads ist:

`region_cell = (tile_y >> 2) * 64 + (tile_x >> 2)`

Das Byte aus `$7F:E000 + region_cell` wählt einen Encounterrecordblock. Die Recordbasis wird durch `region_id * 10` bestimmt. Die parallelen Codebasen `$97:C493` (Gruppenbytes) und `$97:C494` (Gewichte) werden mit Zweierschritten gelesen: fünf Paare aus Gruppen-ID und Gewicht. Das Programm summiert die fünf Gewichte; bei Summe 0 endet die Regionsauswahl ohne Gruppe. Andernfalls ruft es `$86:9E3B` auf, das zwei RNG-Bytes holt und einen skalierten Wortwert bereitstellt. Ein kumulativer Lauf über die fünf Gewichte wählt die Gruppe. Damit ist die gewichtete Auswahltechnik belegt, nicht der Inhalt der Tabellen.

Nach Auswahl wird der Spieler-Tilepunkt über `$86:9A71` verarbeitet. Die Encounterart wird anhand eines zurückgegebenen Zustandswerts auf 0 oder 4 gesetzt. Deren Spielbedeutung und die Event-/Battle-Datensätze der Gruppe sind ohne Payload nicht ableitbar.

## Übergabe und Rückkehr

`RunWorldEncounter` setzt `$7F:F8A3=1`, schreibt `$FF` nach `$7F:F8A1`, startet Übergangs-/Battlepfade und ruft `$81:8821` auf. Ergebnis 1 setzt den Stack auf `$1FFF` und übergibt an Feld-Session-Setup `$83:ACEF`. Bei anderem Ergebnis restauriert der Code die zuvor gesicherten Spielerkoordinaten und Pose, aktualisiert den Weltkartenzustand und setzt `$11E3=0`.

Der separate Feld-Encounter-Handoff liegt bei `$83:83E6`; seine Quellen-/Typ-/Wert-/Flagbytes (`$7F:F8A3–A5`) verzweigen bei der Rückkehr in unterschiedliche Actor-/Event-/Map-Resume-Pfade. Diese Feldwerte dürfen nicht mit der Weltkarten-Gruppenauswahl verwechselt werden.

## Reproduzierbare Prüfung und offene Lücken

Ein Python-Grenzcheck enumerierte für die Bereiche `A=220..255` alle 256 RNG-Bytes und bestätigte die Tabellenwerte oben. Die Levelindexformel wurde an Grenzen 0, 29–31, 48–50 und 255 geprüft. Das ist eine Kontrolle der aus dem Decomp abgeleiteten Arithmetik, kein ROM- oder Emulatorlauf.

**Bestätigt am Quelltext:** Aufrufpunkt im Zellzentrum, Sperrbytes, 8-Bit-Zählerpfad, RandomScale-Schwelle, Gruppen-/Gewichtstabellenbasen, fünf Einträge, 4×4-Zellenindex, Special-Group-Levelindex und Battle-Handoff.

**Offen:** USA-ROM-Payload dieser Tabellen; tatsächliche Gewichte und Gruppen je Region; Writer und Story-Bedingungen für Special-Encounter-Flags/Locks; genaue Weltkarten-Bewegungsfälle, die den Zähler erhöhen; Semantik der Encounterarten 0/3/4; konkrete Kampf-/Beutefolgen je Gruppe; Japan-/Deutschland-Abweichungen.

**Quellfundstellen:** `src/world/world_scene.c` (`RunWorldMapFrames`, `CheckWorldEncounterChance`, `ChooseSpecialEncounter`, `ChooseRegionEncounter`, `RunWorldEncounter`), `src/world/world_map.c` (saturierender Kamera-Zellenzähler), `src/world/world_random_word.c`, `src/system/random.c`, `src/field/encounter.c`, `docs/FUNCTION_INDEX.md` (`$86:9C71`, `$86:9E3B`, `$86:9E4F`).


## Weltkarten-Gruppen-ID im Battle-Loader

Der Weltkartenpfad übergibt keine fertige sechsstellige Monsterliste: Er schreibt Stil nach $7F:F8A0, Gruppen-/Ressourcen-ID nach $7F:F8A4 und setzt vor dem Battle-Aufruf die Quelle $7F:F8A3 auf 1. Lufia2BattleLoadEncounter ($81:81E6) leitet Quellenwerte 1–254 an den Generator $81:839F weiter; dieser erstellt Encounterrecord 0 in $7F:F756. Dort liegen anschließend sechs Gruppenbytes, ein Flagbyte und drei weitere Recordbytes. Die Generatorroutine liest ihre Kandidaten ab $97:BE93 + 8×Gruppen-ID und passt Gruppenzahl, Spritebreiten und Slotflags über separate RNG- und Helperpfade an. Die exakten Kandidaten-/Monsterdaten und die Semantik nicht benannter Recordbytes bleiben ROM-/Payload-abhängig.

Detaillierte Quellkette und Schleifenlogik: [Battle-Encounter-Generator](battle.md). Das ergänzt die vorherigen Auswahlformeln; es füllt die fehlenden Tabelleninhalte nicht auf.


## Encounterrecord-Rundreise und Source-Gates

Die Feld-/Battle-Pfade teilen die Recordtabelle bei $7FF756 mit einem 10-Byte-Stride. FieldGenerateEncounter wählt für einen Slot 0–31 einen Ressourcenindex aus der Map-Tabelle, beziehungsweise aus der Ancient-Cave-Tabelle, und schreibt per Generator einen Record an diesen Slot. Der Loader verwendet Source 0, um $7FF8A4 direkt als Slotindex zu lesen; Source 1–254 generiert dagegen einen temporären Record in Slot 0 und lädt diesen. Source $FF nimmt einen getrennten Special-Encounter-Zweig.

Nach dem Battle schreibt $85:EEA1 sechs verbleibende Gruppenbytes plus Flagbyte in den durch $7FF8A4 gewählten 10-Byte-Slot, außer bei Source 1 und $FF. Der Weltkarten-Caller setzt Source 1, daher speichert dieser Post-Loop-Pfad für Weltkartenkämpfe keine Restgruppen in der Recordtabelle. Für andere Nichtnull-Sources ist nicht belegt, dass ein späterer Loader die geschriebene Resource-Slotnummer direkt liest: derselbe Sourcebereich generiert im Loader zunächst wieder in Slot 0. Die genaue Zuordnung zwischen Feldactor-Lebenszyklus, Sourcewert und späterem Source-0-Lesen bleibt offen.

Byteoffsets, Branchmatrix und Grenzen stehen im [Battle-Bericht](battle.md). Dies belegt die kontrollflussseitige Verbindung, aber keine sichtbare Respawnregel oder konkrete Encounterpayload.


## Feld-Actor-Roundtrip bis zum Restgruppen-Writeback

Der Source-0-Reader hat einen passenden Feld-Actor-Producer: Reveal rechnet Actor-ID−$50 als Slot 0–31 an FieldGenerateEncounter weiter; der Generator schreibt in diesen 10-Byte-Slot. Der Feld-Contact-Writer speichert Direct Page als Source und Actor-ID−$50 als Resource. Der belegte Triggercaller verwendet Direct Page 0, sodass BattleLoadEncounter den Resource-Slot direkt lädt. Nach dem Kampf lässt Source 0 den $85:EEA1-Writer passieren, der verbleibende Gruppen/Flags in denselben Slot zurückschreibt.

Das schließt den Quellpfad für Feld-Actor-Encounter, ohne zu behaupten, dass jedes Actor-/Map-/Eventresultat dieselbe Wiederverwendung ausführt. Weltkarte (Source 1) und Scriptbattle (Source $FF) haben getrennte Zweige. Die bytegenaue Kette und offenen Laufzeitbedingungen stehen im [Battle-Bericht](battle.md).
