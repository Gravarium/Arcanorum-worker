# Kampf: Zielaktion, Treffer und Ressourcenänderung

## Geltungsbereich und Belegstatus

Diese Notiz verfolgt den gemeinsamen Zielwirkungs-Pfad der Kampfaktionen bis zur Anwendung von HP-, MP-, Attribut- und Statusänderungen. Die Fakten unten stammen aus der portablen C-Rekonstruktion im lokalen Checkout:

- `Lufia2SNESRecomp`: `8c0c315d036ce38f48c18c1c766c78c7082e180b`
- Submodul `Lufia2Decomp`: `91041650eadc44c80801a24eca026ecf43689590`
- Verifizierter Funktionsindex: `lib/lufia2-decomp/docs/FUNCTION_INDEX.md`

„Verified“ ist der Status im Referenzprojekt. Die Abläufe wurden hier aus den C-Routinen nachvollzogen; in diesem Arbeitsschritt liefen weder Original-ROM-Maschinencode noch ein Originalspiel-Laufzeittest. Die Datei enthält keine kopierten ROM-Daten.

## Einstieg und Aktionsdispatch

`Lufia2BattleDispatchAction` bei `src/battle/battle_action_dispatch.c` (SNES-Adresse `$81:A832`) prüft zuerst den Dispatcher-Kontext, ermittelt die Zielmaske und schreibt sie in die Aktionsanforderung. Für Akteure außer dem Sonderbereich ab ID `$20` wird ein weiterer Akteursschritt ausgeführt; ein Statusbit kann die Aktion überspringen. Danach wird der Aktionsdatensatztyp auf fünf Bits begrenzt, verdoppelt und als Index in die Aktionssprungtabelle verwendet. Die Tabelle leitet unter anderem zu Angriff, Zauber, Item, Verteidigung, IP-, Kapsel- und Warteaktionen weiter. Unbekannte Handler gehen an den Originalpfad zurück.

Der Zielwirkungs-Pfad `Lufia2BattleApplyTargetAction` beginnt an `$85:D0CD`. Er setzt das Aktionsergebnis auf den Arbeitswert und ruft zunächst `$85:C168` zur Zielbehandlung auf. Je nach Aktionsflags und Akteurstatus kann er die Aktion vor jeder Wirkungsberechnung zurückweisen.

## Reihenfolge im Zielwirkungs-Pfad

Der aus `$85:D0CD` nachvollzogene Ablauf ist:

1. Zielbehandlung und frühe Abbruch-/Immunitätsprüfungen.
2. Falls der vorgegebene HP-Delta negativ ist, Vorbereitung zweier Statuswahrscheinlichkeiten abhängig von Quelle/Ziel.
3. `RunTargetScripts`: Verteidigung oder Resistenz aus zwei Akteurbytes bilden; je nach Aktionsart Ausrüstungs- oder Akteur-Skript ausführen.
4. Unterbrechung prüfen.
5. Drei Zufallsaufrufe mit Grenze 100: HP-Varianz, MP-Varianz, anschließend Trefferchance. Der dritte Wert wird mit dem Aktionsfeld `HIT_CHANCE` verglichen.
6. Bei Treffer `DAMAGE_SCALE = 16`; bei Fehlschlag Trefferzähler erhöhen und Zielverteidigung als Zielparameter setzen.
7. HP-, MP- und Attributdelta skalieren; danach zwei Statusmasken würfeln.
8. Falls durch die Statusverarbeitung der Akteur als kampfunfähig markiert wird, in den Defeat-Pfad wechseln.
9. Gegebenenfalls Statusanimation zurücksetzen; HP-Änderung anwenden. Ein neu besiegtes Ziel wechselt ebenfalls in den Defeat-Pfad.
10. MP-Änderung anwenden, Attributänderungen übertragen und `$81:F4D5` aufrufen.

Dies beschreibt nur die Reihenfolge innerhalb dieses Zielwirkungs-Pfads. Aktionsauswahl, Initiative, sämtliche Follow-ups und Ergebnis-/Belohnungslogik sind separate Pfade.

## HP-Skalierung und Anwendung

`ScaleHitPointChange` behandelt den 16-Bit-HP-Delta vorzeichenbehaftet. Der Betrag wird mit dem 8-Bit-Skalierungsfaktor multipliziert; das 24-Bit-Produkt wird vier Stellen nach rechts geschoben. Das Zwischenresultat wird mit dem 8-Bit-HP-Varianzfaktor multipliziert. Bei Schaden wird anschließend Zielverteidigung berücksichtigt, danach wird das Ergebnis mit `DAMAGE_FACTOR` skaliert und als negativer HP-Delta abgelegt. Bei Heilung wird der Varianzanteil addiert. Die Routine nutzt die 65816-Multiplikator-Hardware über die rekonstruierten Systemhelfer. Produktbreite und Schiebeoperation sind damit relevant; eine vereinfachte 16-Bit-Formel wäre nicht gleichwertig.

Der sichtbare C-Kontrollfluss erlaubt noch keine allgemeingültige Kurzformel, weil konkrete Vorwerte, Skalierungsfelder und Rundungs-/Sättigungsdetails der aufrufenden Aktionsskripte separat zuzuordnen sind. Insbesondere sind die Werte hinter `DAMAGE_SCALE`, `DAMAGE_FACTOR`, `HIT_POINT_VARIANCE` und dem initialen HP-Delta nicht hier als feste Originalwerte behauptet.

`ApplyHitPointChange` verwendet 16-Bit-Arithmetik. Heilung wird an maximalen HP begrenzt. Schaden wird an null begrenzt; bei null wird Statusbit `0x04` gesetzt und das Ziel als besiegt gemeldet. Bei Schaden von einem Party-Akteur auf ein Nicht-Party-Ziel ruft der Pfad unter zusätzlichen Bedingungen `AddDamageIp` auf.

`AddDamageIp` leitet den IP-Zuwachs aus Schaden im Verhältnis zu maximalen HP und einem prozentartigen Akteursfeld ab. Es verwendet Vektorlängen-/Divisionshelfer, skaliert mit Konstanten `0x40` und `0x80`, addiert den abgeleiteten Wert plus `12` und sättigt den IP-Zielwert bei `0xFF`. Die exakte semantische Benennung der beteiligten Record-Offsets und das Verhalten für alle Akteurklassen sind noch nicht vollständig abgesichert; daher ist dies eine Kontrollflussbeschreibung, keine fertige Spielerregel.

## MP, Attribute und Status

- `ApplyMagicPointChange` übernimmt den vorzeichenbehafteten Delta und begrenzt positives Ergebnis an maximalen MP sowie negatives Ergebnis an null.
- Attributänderungen werden in `ApplyAttributeChanges` abhängig davon übertragen, ob ein Skriptkontext aktiv ist. Skriptgesteuerte Felder werden als Aktionsänderungen weitergereicht; andernfalls werden sie zunächst mit Actor-Modifikatoren addiert. Der Loop verarbeitet die Aktionsfelder im Bereich von `$20` bis vor `$2C`, jeweils in 16-Bit-Schritten, und schreibt die daraus gebildeten Werte in Akteurfelder.
- Die Statusroutinen würfeln Masken einzeln und führen danach die im Arbeitskontext abgelegten Hinzufügen-/Entfernen-Masken aus. Ein gesetztes Statusbit `0x04` kann vor der zweiten Maske den sofortigen Niederlagenpfad auslösen.

Welche konkrete Aktion welche Status-/Attributfelder füllt, welche Resistenzen und Skripte die einzelnen Gegner besitzen und wie jede Nachricht den resultierenden Aktionsstatus abbildet, bleibt eine separate Daten-/Skriptanalyse.

## Aktionsanpassungen und Schadensfaktor

Zusätzlich zu `$85:D0CD` wurden `BuildActionAdjustments`, `AccumulateActionAdjustment` und `CalculateActionBias` geprüft. Der Aktionsarbeitsbereich ist kein einzelner einfacher Schadensdatensatz: dieselben Offsets werden über mehrere Phasen und Follow-ups verwendet.

- `BuildActionAdjustments` kopiert das gespeicherte Zielwort in den Zielmasken-Slot, leert im Arbeitsbereich die Felder von Offset 12 bis 120 in 2-Byte-Schritten, summiert anschließend elf Ergebnisrecords mit 30-Byte-Stride ein und negiert den belegten Anpassungsbereich wieder.
- `AccumulateActionAdjustment` verarbeitet einen Ergebnisrecord nur, wenn dessen Byte 0 gleich `0x80` ist. Dann addiert es elf 16-Bit-Werte aus dem Record (Offsets 4, 6, …, 24) zu den Aktionsarbeitsfeldern ab Offset 20 mit 6-Byte-Stride.
- `CalculateActionBias` setzt den Bias zunächst auf null. Bei aktivem Skriptkontext und ohne Flag `0x40` ermittelt es Akteur- und Ziel-Biasflags, addiert sie, verschiebt die Summe sechsmal links und speichert sie als Arbeits-Bias. Danach wird Zielbehandlung aufgerufen; abhängig von einem Zielbit und Flag `0x80` wird `0x60` addiert oder der Bias direkt verwendet. Das Ergebnis wird auf acht Bits begrenzt und an Arbeits-Offset +4 geschrieben, den `DAMAGE_FACTOR`-Slot der Zielauflösung.
- Diese Routinen belegen eine vorgelagerte Anpassung und Biasberechnung, aber noch keine fachlich bestätigte Gleichung für alle Aktionen. Ergebnisrecord-Semantik und alle konkreten Basiswerte bleiben offen.

## Fundstellen

- `src/battle/battle_action_dispatch.c`: `Lufia2BattleDispatchAction`, Einstieg `$81:A832`.
- `src/battle/battle_target_action.c`: `Lufia2BattleApplyTargetAction` (`$85:D0CD`), `RunTargetScripts`, `ScaleHitPointChange`, `ScaleMagicPointChange`, `ScaleAttributeChanges`, Statuswürfe, `AddDamageIp`, `ApplyHitPointChange`, `ApplyMagicPointChange`.
- `docs/FUNCTION_INDEX.md`: `$85:D0CD` ist als `Lufia2BattleApplyTargetAction`, Status `verified`, eingetragen; der Dispatcher ist in `metadata/functions.toml` verzeichnet.
- Weitere verwendete Ziele: `$85:C168` Zielbehandlung, `$85:DA11` Ausrüstungsskripte, `$81:FAC9` Skript, `$80:834C` Multiplikation, `$80:8299` Zufallsgrenze, `$85:DB6D` Vektordivision und `$81:F4D5` Abschluss-/Folgeschritt.

## Aktionsvorbereitung und Zielschleife

`Lufia2BattlePrepareAction` (`src/battle/battle_actions.c`, Einstieg `$81:A79A`) ruft zuerst `$85:CCCE` auf, richtet Arbeitszustände ein, verarbeitet für Nicht-Sonderakteure den Akteursrecord und Statusflags und geht anschließend über den Action-Route-Pfad in den Dispatcher. Das trennt die gewählte Aktion und ihre Präsentation von der späteren pro-Ziel-Wirkung.

`Lufia2BattlePrepareTargetedAction` (`src/battle/battle_followup.c`, `$85:CE6F`) liest die anfängliche Zielmaske, zählt die gesetzten Zielbits im sechsfachen Schleifenlauf und legt den Zielzähler ab. Ein Quellaktionsflag kann vor der Zielschleife eine Skalierung der Zielaktionsfelder auslösen. Für jedes gesetzte Zielbit kopiert die Routine die Zielaktion in den Arbeitsdatensatz, schreibt das aktuelle Ziel, ruft die Biasberechnung `$85:D025` und dann die Zielwirkung `$85:D0CD` auf. Danach speichert sie den Ergebnisdatensatz mit `$85:D94F`. Ein gesetztes Carry aus der ersten Zielwirkung führt zu einem zusätzlichen Folgeschritt für den Aktor; dieser Pfad wird separat fortgesetzt.

## Unterschiede in den geprüften Handlern

- **Normaler Angriff (`$81:A8A8`):** Der Parameter wird als Item-ID in den Itemrecord-Lader gegeben. Der geladene Itemeffekt und Sonderpfad für unbewaffnete Akteure beeinflussen den Aktions-/Effektzustand. Für Partyakteure außer dem Kapsel-Slot wird ein Record geladen, dessen Feld `0x006E` als Item-ID maskiert und bei Nichtnull erneut als Item geladen wird. Danach wird der Aktionslauf gestartet. Dieser Code belegt eine Verbindung der Angriffsaktion zur ausgerüsteten Itemwirkung; konkrete Waffenformeln sind hier noch nicht belegt.
- **Zauber (`$81:A968` / `$81:A977`):** Der Zauberparameter wird als ID geladen. Der Pfad setzt Arbeitsflag `0x01DC`, liest beim gewählten Akteur ein 16-Bit-Feld und zieht den aus dem Zauberrecord geladenen Wert bei ausreichendem Bestand ab. Danach setzt er den Effektindex aus der Zauber-ID plus `0x12`, lädt Record-/Nachrichtendaten und startet die Aktion. Bei blockiertem Akteur oder unzureichendem Wert folgt ein eigener Nachrichten-/Wartepfad ohne den normalen Wirkungsstart. Die konkrete Bedeutung und Maßeinheit des Kostenfelds muss über den Record-/Menüpfad weiter bestätigt werden.
- **Item (`$81:AA1B` / `$81:AA2E`):** Der Itemparameter wird geladen; der Itemeffekt wird um eins korrigiert und in den Effektzustand geschrieben. Für passende Partyakteure kommt zusätzlich `$81:F15B` zum Einsatz. Danach setzt der Handler Itemname und Aktionsnachricht und startet den Aktionslauf. Die Itemtabellen bestimmen die tatsächliche Wirkung und bleiben ROM-/Datensatzarbeit.

Diese Handlerfakten erklären den Einstieg in gemeinsame Wirkungsroutinen, aber liefern keine universelle Schadensformel. Konkrete Werte, Ziele, Statusdaten, Elementresistenzen und Aktionen kommen aus Aktions-/Item-/Zauberrecords und Skripten; diese Tabellen und deren ROM-Referenz müssen noch systematisch ausgewertet werden.

## Niederlage, Gegnerbelohnung und Ergebnisphase

### Besiegtes Ziel

`DefeatTarget` im Zielwirkungsmodul setzt den Zielstatus auf `0x04`, schreibt HP auf null, invalidiert den Zugwarteschlangeneintrag und setzt Aktionsresultat `0x80`.

- Für ein Ziel mit gesetztem Actor-High-Bit (`ACTION_TARGET & 0x80`, der Enemy-Zielpfad im umgebenden Ablauf) liest die Routine einen Recordwert an Offset `0x50`, ruft danach `$81:FBDB` auf und akkumuliert den bereitgestellten Bias-/Rewardwert in die 24-Bit-EXP-Summe. Den Levelwert des Zielrecords akkumuliert sie in die 24-Bit-Goldsumme. Wenn das Itemreward-Feld noch null ist, wird einmal `$81:FB1A` zum Gegner-Itemdrop aufgerufen.
- `$81:FB1A` sucht im Ressourcenrecord des Gegners den Itemdrop-Eintrag. Der obere Teil des Dropbytes wird als Chance verwendet und gegen einen Zufallswert mit Grenze 100 geprüft; bei Erfolg folgt ein zusätzlicher Zufallswurf mit Grenze 4. Bei dessen Ergebnis 1 wird die Item-ID aus den unteren neun Bits übernommen und das Dropkennzeichen `0x0200` gesetzt.
- Für den anderen Zieltyp löscht der Pfad IP und erhöht ein benachbartes Actorrecord-Feld. Die genaue sichtbare Bedeutung dieses Felds ist hier noch offen.

Das ist eine Quellbeschreibung der Felder und Zweige. Die Zuordnung von Actor-High-Bit, Reward-Offsets und sichtbaren Gegnerwerten sollte bei der ROM-/Datensatzanalyse noch gegengeprüft werden.

### Ergebnisphase

`Lufia2BattleResults` (`$81:D9E1`) führt nach dem Kampf die Reward- und Level-Up-Ausgabe aus. Die Rekonstruktion belegt folgende Reihenfolge:

1. Setzt den Ergebnis-/Anzeigezustand, aktualisiert Eingabe/Sprites und liest Kampfstatus.
2. Das Reward-Gate prüft, ob `$0B51 & $03` ungleich null ist. Dann ruft es für EXP und Gold jeweils `ResultScaleReward` auf: ein 24-Bit-Links-Shift; bei fehlendem Carry folgt ein zweiter Links-Shift; anschließend wird auf den implementierten 24-Bit-Maximalwert begrenzt. Der Maximalfaktor ist damit 4, sofern die Zwischenwerte keinen Carry erzeugen. Das Quelllisting enthält danach noch `BIT #$02`, aber keinen daran geknüpften Branch. Bedeutung der unteren B51-Masken bleibt offen.
3. Zeigt die Ergebnisnachrichten und prüft das Itemreward-Feld. Bei gesetztem Reward wird der Item-Lade-/Vergabepfad aufgerufen.
4. Iteriert die vier Party-IDs. Ein vorhandener Actorrecord erhält den vollen EXP-Reward, sofern sein Battle-Downed-Bit nicht gesetzt ist. Die Routine durchläuft anschließend seine Level-Up-Prüfungen und zeigt Level-Up-/Statmeldungen.
5. Prüft das aktive Kapselmonster separat: sofern sein Slot aktiv und nicht kampfunfähig ist, addiert es ebenfalls den vollen EXP-Reward und führt seine Level-Up-/Statmeldungen aus.
6. Addiert den Goldreward zum Gesamtgold und begrenzt das 24-Bit-Ergebnis auf `0x98967F` (9.999.999). Danach wird die Abschlussmeldung ausgegeben und ein kumulativer Kampfzähler aktualisiert.

Diese Reihenfolge zeigt, dass EXP nicht unter den lebenden Partymitgliedern aufgeteilt wird: jeder vorhandene und nicht kampfunfähige Partyrecord erhält die ganze im Kampf gespeicherte Summe. Die Kapselmonsterprüfung ist ein separater Empfängerpfad. Gegnerbelohnungsdaten, konkrete Dropitems und die Flagquelle für den 4x-Pfad sind noch nicht vollständig zugeordnet.

## Zugpriorität, Queue und Skriptauswahl

### Queueaufbau und Verbrauch

`WRAM_BATTLE_TURN_QUEUE` beginnt bei `$7E:1B8C`. `wram.h` reserviert 12 Einträge; ein Eintrag umfasst drei Bytes: Actor-ID plus 16-Bit-Priorität. Ein leerer Actorbyte `0` beendet die Liste. Actorbyte `0xFF` kennzeichnet einen ungültig gemachten Zug und wird beim Ausführen übersprungen.

Die Quellaufrufreihenfolge im Kampfrundenpfad ist Partyaktionen (`$85:9275`), Kapselmonster (`$81:C294`) und Gegner (`$81:C254`). Party-Slots werden nur für den Auswahlstatus `BATTLE_STATUS_TURN_SELECTED` veröffentlicht. Ein vorhandener und turnfähiger Kapselrecord kann einen Zug eintragen. Der Gegnerloop scannt die Enemy-Recordpointer und trägt jeden vorhandenen Gegner ein, bei dem `BATTLE_STATUS_NO_TURN_MASK` nicht gesetzt ist.

`BattleInsertTurnBody` (`$85:9337`) sucht die Einfügestelle nach 16-Bit-Priorität. Der Vergleich läuft durch Einträge mit Priorität größer oder gleich der neuen und hält vor einem kleineren Eintrag an. Die Queue ist damit absteigend sortiert; gleich priorisierte spätere Einträge werden hinter schon vorhandenen Gleichständen eingefügt. Die Routine schiebt Einträge nach hinten und schreibt dann Actor und Priorität. Queue-Invaliderung ersetzt passende Actorbytes durch `0xFF`; tatsächliche Entfernung kopiert nachfolgende 3-Byte-Einträge nach vorn.

`Lufia2BattleExecuteTurns` (`$81:890A`) läuft die Einträge von vorn durch. Für jeden nichtleeren, nicht-`0xFF`-Eintrag wird der aktuelle Actor geladen, `Lufia2BattlePrepareAction` gestartet und die Queue verarbeitet. Bei leerem Queueeintrag endet die Schleife und der nächste Ergebnis-/Statuspfad wird angestoßen.

### Prioritätsstreuung

Vor dem Einfügen wird eine Basispriorität plus Prioritätsbonus gebildet. `Lufia2BattleRandomizeTurnPriority` (`$85:DD19`) verwendet Streufaktor `13`: sie multipliziert die 16-Bit-Basispriorität mit 13, leitet aus dem hohen Produktteil einen Randombereich ab, zieht zweimal einen Zufallswert mit dieser Grenze und summiert beide. Danach wird der Randomsummand mit einer Bereichssubtraktion zur Basis verknüpft; Unterlauf/Überlauf wird am 16-Bit-Ergebnis auf `0` oder `0xFFFF` begrenzt. Das genaue Verhalten ergibt sich aus den Carry-Operationen und ist nicht einfach „Basis plus ein einzelner Zufallswurf“.

Für Party, Kapselmonster und jeden lebenden Gegner wird diese Routine vor dem Queueeintrag aufgerufen. Die konkrete Basispriorität und ihr Bonus werden aus Akteurrecords übernommen. Datenwerte und Zufallsverbrauch im Originalspiel sind in diesem Schritt nicht ROM-/Laufzeit-verifiziert.

### Scriptresolver und KI-Grenze

`Lufia2BattleRunBattlerScript` (`$81:B1C9`) liest den aktuellen Battler, ermittelt über `$81:C5CF` den Sprite-/Actorbezug und prüft das zugehörige Scriptfeld. Ist ein Script vorhanden, wird über `$81:FCE2` der Scriptpointer geladen, im Kontext mit Bank `$96` abgelegt und an den gemeinsamen Scriptstart `$81:FAC9` übergeben. Fehlt das Script, wird Pointer `$EF20` in Bank `$85` als Default gewählt. Damit ist der Resolver samt Fallback belegt, aber noch nicht, welche Scriptdaten pro Gegner welche konkrete Aktion wählen, wie Bedingungen/Targets funktionieren oder ob der Scriptcaller in allen Gegnerzügen gleich ist. Diese KI-Regeln bleiben offen.

### Gegner-Battlerskript und VM-Kontext

Der Scriptresolver verzweigt nach Actorklasse. `Lufia2BattleRunBattlerScript` bei `$81:B1C9` liest den aktuellen Actor aus `$7F:FF44E`, löst ihn mit `$81:C5CF` auf und prüft das zugehörige Scriptfeld am Actorrecord. Bei vorhandenem Script lädt `$81:FCE2` den Pointer; der Resolver setzt Scriptbasis `$0A42` und Bank `$96`. Ist das Feld null, verwendet er Basispointer `$EF20` und Bank `$85`. Beide Pfade starten den gemeinsamen Runner `$81:FAC9`.

Der Config-Scriptpfad für den Capsule-Akteur ist getrennt: `$81:B1A3` nimmt bei aktivem Gatefeld `$1129` Pointer `$1124` und Bank `$1126`; sonst ebenfalls Default `$85:EF20`. Das ist eine Resolverbeschreibung; Feldnamen und Werte sind nicht aus konkreten USA-ROM-Records bestätigt.

Der VM-Einstieg `$85:B452` nutzt einen 24-Bit-Ausführungspointer in Direct Page `$BB-$BD`, Scriptbasis `$0A42` und Basisbank `$0A44`. Der ausgewählte Actorkontext hält lokale Basen in `$BE-$C0` bzw. `$C1-$C3`. Actorauflösung verzweigt anhand der Seite/Slotkennung zwischen Partyrecordbereich ab `$0A64` und Gegnerpointertabelle `$85:9EC8`. Der Kontextstack bei `$7F:F986` sichert beim Wechsel die lokalen Basen sowie Pointer, Basis und Banken und stellt sie beim Rücksprung wieder her. Globale VM-Zustände umfassen unter anderem `$7F:F40E` (Scriptvariablen), `$7F:F42E` (Bedingung) und `$7F:F454` (aktuelle Aktion).

Damit ist die Ausführungs- und Kontextmechanik eingegrenzt. Noch offen bleiben der Opcode-/Operandkatalog dieses VM-Zweigs, die Bedeutung sämtlicher Recordfelder, konkrete Gegner-Scripte und die Verknüpfung einzelner Opcodes mit gewählten Aktionen. Ohne USA-ROM-Daten oder Laufzeitbelege lassen sich daraus keine konkreten KI-Regeln ableiten.

### Opcode-Dispatch und Operandform

Der VM-Einstieg `$85:B452` liest an jedem Schleifendurchlauf ein Byte über den 24-Bit-Cursor `$BB-$BD`, verdoppelt den Opcode und holt die Handleradresse aus der Dispatch-Tabelle ab `$85:B483`. Danach steht der Cursor hinter dem Opcodebyte. Der C-Port führt die dort explizit behandelten Handler aus; für andere Handler übergibt er die CPU bei `$85:B470` an den nativen Recompilerpfad. „Nicht in diesem C-switch“ bedeutet daher nicht „im Spiel nicht vorhanden“.

Der C-switch begrenzt seine eigene Schleife auf 4096 Dispatches. Opcode `$00` beendet den VM-Aufruf mit Ergebnisbyte 0; `$4F` beendet ihn mit `$FF`. Die Schleifenbegrenzung ist eine Portschutzbedingung und keine belegte Original-Spielregel.

Die erfassten Handler decken diese bytecodierten Gruppen ab:

| Opcode(s) | Im Quelltext geführte Funktion |
|---|---|
| `$01` | Aktionsdispatch |
| `$03-$0B` | Sprung, Bedingung, Zufallssprung und Vergleiche |
| `$0C-$12`, `$55`, `$57` | Setzen, Arithmetik/Division, Zufallsskalierung und Aktionsskalierung |
| `$13-$15`, `$4E` | Akteur-/Ziel-/lokale Statusgruppen lesen oder schreiben bzw. mitteln |
| `$16-$1B` | bitweise AND/OR/XOR sowie Betrag, Negation, Vorzeichen |
| `$1C-$1D`, `$1F-$27` | Leader-ID, Kampfparameter und Recordbyte-/Wortoperationen |
| `$28-$2B`, `$2E`, `$3E`, `$41`, `$53-$54` | verschiedene Aktionsparameter und Aktionsstart-/Queueoperationen |
| `$2F-$30`, `$32`, `$35-$37`, `$3C`, `$3F-$40` | Partyflag-/Leader-, Actor-Auswahl, Sprungzustände und Capsule-Ability-Zweige |
| `$42-$46` | Scriptaufruf/-rückkehr und Partybyte schreiben/lesen/testen |
| `$48-$4D`, `$50-$52`, `$56`, `$58-$5C` | Nachrichten-/Warte-/Popup-/Maske-/Ergebnis-/Timer-/Cleanup-/Fadeoperationen |

Bei Immediate-Werten holt `BattleScriptValue` ein 16-Bit-Wort; Bit 15 kennzeichnet in diesem Pfad eine Variable-Referenz statt eines Literalwerts. Variable-Reads und -Writes gehen entweder an globale 16-Bit-Werte ab `$7F:F40E` oder an die vom ausgewählten Battler abgeleitete lokale Basis. Im lokalen Selektor markiert Bit 7 den lokalen Bereich; der jeweilige Battlerkontext bestimmt die Basis. Branch-Offsets werden als 16-Bit-Wert zur Scriptbasis `$0A42` addiert. Das sind Operand- und Adressierungsmechaniken, keine Benennung der fachlichen Variablen.

Opcode-Zuordnung und Namen stammen aus dem C-Dispatch in `battle_script.c`; sie sind keine Auswertung konkreter Scriptbytes der USA-ROM. Insbesondere fehlen weiterhin genaue Script-Daten, menschenlesbare Bedingungs-/Aktionssemantik je Record und die ROM-Zuordnung realer Gegnerentscheidungen. Die nicht im C-switch aufgeführten Handler werden hier nicht semantisch beschrieben.

### Brücke vom Script zum Aktionsdispatcher

Opcode `$01` ruft aus der Battle-Script-VM den gemeinsamen Dispatcher `$81:A832` auf. Vor dem Childcall werden Actor-Lokalbasen, Scriptpointer, Scriptbasis und Banken im VM-Kontextstack gesichert. Nach der Rückkehr wird der Aktionsarbeitsbereich gelöscht und der gesicherte Scriptkontext wiederhergestellt. Das belegt, dass ein Script eine reguläre Battleaktion auslösen und danach weiterlaufen kann; das konkrete Aktionsverhalten bleibt beim gemeinsamen Dispatcher und seinen Handlern.

Die expliziten Setup-Handler schreiben Aktionscode und teilweise Argument in `$7F:F454` und `$7F:F456`:

| Scriptopcode | Geschriebener Aktionscode | Argument |
|---|---:|---|
| `$28` | 1 | 0 |
| `$29` | 4 | unverändert |
| `$2A` | 6 | unverändert |
| `$2B` | 3 | folgendes 16-Bit-Wort |
| `$2E` | 13 | unverändert |
| `$3E` | 11 | folgendes Byte |
| `$41` | 12 | unverändert |
| `$53` / `$54` | 9 / 25 | folgendes Byte; zusätzlich wird der aktuelle Direct-Page-Wert ins Bedingungsfeld geschrieben |

Diese Tabelle beschreibt nur den vom VM-Handler gesetzten Dispatcherzustand. Sie ordnet Aktionscodes nicht allgemein sichtbaren Spielaktionen zu und sagt nichts darüber aus, ob ein Scriptopcode in einer konkreten Gegner-ROM-Tabelle vorkommt. Die bereits dokumentierten gemeinsamen Aktionshandler bleiben die Quelle für Wirkungsdetails.

### Zielmaske: aktive Slots und Fallback

Der gemeinsame Dispatcher ruft vor dem Aktionshandler `$81:B228` auf, um die Zielanforderung zu bereinigen. Der Helper `$81:B264` erzeugt die aktive Maske aus den Battlerrecord-Pointern: fünf Party-/Capsule-Slots und sechs Enemy-Slots werden gescannt; ein vorhandener Record gilt für diese Maske als aktiv, wenn Statusbit `0x04` nicht gesetzt ist. Die Maske legt die Enemy-Seite in Bit `0x80`; die unteren Bits markieren Slotpositionen.

`Lufia2BattleResolveTargetMask` schreibt die angeforderte Maske in Direct Page `$24`, holt die aktive Maske und schneidet beide auf der angeforderten Seite zusammen. Gibt es mindestens ein angefordertes aktives Ziel, kommt genau diese Schnittmenge zurück. Gibt es keines, liest die Routine die aktive Maske der ausgewählten Seite erneut und wählt per RNG einen Slotindex von 0 bis 5, bis dessen Bit in der aktiven Maske liegt. Die Ein-Bit-Werte kommen aus ROM-Adresse `$96:FFEC`. Bei leerer aktiver Seite geht der Pfad an den nativen Ausführungspfad zurück; der C-Port begrenzt die Kandidatensuche auf 65.536 Versuche.

Die spätere Zielrecord-Auflösung nimmt das niedrigste gesetzte Slotbit; für Enemy-Slots wird zum Tabellenindex fünf addiert. Das beschreibt die technische Maske/Pointerauflösung. Es belegt nicht, welche Zieltoleranz oder Autoauswahl eine konkrete Aktion auslösen soll, da Aktions-/Scriptflags und ROM-Daten die Anfrage bilden.

## Status-Ticks und Rundengrenze

`Lufia2BattleExecuteTurns` erreicht beim ersten Queueeintrag mit Actorbyte `0` die Rundengrenze und ruft in dieser Reihenfolge auf: `$81:C600` Status-Tick, `$85:9099` Ablaufprüfung zeitlich begrenzter Statuszustände und `$85:8F67` Erholungsprüfung. Damit sind diese Schritte im Quellpfad an die leere Turnqueue gebunden.

### Statusbit 1: HP-Tick

`$81:C600` scannt zuerst fünf Party-Slots (Actor-Masken ab `0x10`) und danach sechs Gegner-Slots (ab `0x80`). `$81:C652` bildet je Ziel einen Effektrecord und führt die HP-Tickroutine nur aus, wenn Statusbit `0x01` im Battlerstatus gesetzt ist.

Die Tickroutine liest den 16-Bit-HP-Wert bei Actorrecord-Offset `0x11`, teilt ihn über den SNES-Divider durch `20`, kombiniert das Ergebnis mit einem Zufallsfraction-Aufruf und zieht den berechneten Wert vom HP-Feld ab. Die genaue Festkomma-/Carry-Formel ist in der C-Sequenz dokumentiert; sie sollte nicht ohne Nachbildung der Hardwareoperationen durch eine vereinfachte Prozentrechnung ersetzt werden.

Wenn HP dadurch null wird, setzt der Pfad Status `0x04`, schreibt HP null und erhöht das benachbarte Feld `0xBA`. Für Gegner-Actoren lädt er über `$81:FBDB` die Rewardbytes aus deren Record und addiert sie zu den vorhandenen 24-Bit-EXP-/Goldsummen. Bei Party-Actoren wird das Feld bei Offset `0xBC` gelöscht. Der Tick erzeugt anschließend einen Ergebnis-/Effektdatensatz; eine konkrete Statusbezeichnung für Bit `0x01` oder die genaue sichtbare Rundung ist hier nicht behauptet.

### Ablauf und mögliche Erholung

`$85:9099` scannt dieselben fünf Party- und sechs Gegnerpositionen. Für jedes Ziel baut es den Statusrecord. Wenn dort das timed-Flag `0x80` gesetzt ist, wird der Timer an Recordoffset `6` um eins verringert. Bei null wird das hohe Statusbit des Actorstatus mit `& 0x7F` entfernt und die Ablaufphrase `6` für die Statusmeldung angehängt. Dieser Pfad zählt also Timer herunter; nicht jeder Status wird dadurch entfernt.

Anschließend `$85:8F67` prüft für ein gewähltes, nicht kampfunfähiges Ziel die Statusbits `0x20`, `0x10` und `0x08` einzeln. Für jedes gesetzte dieser Bits ruft es den Zufallshelfer mit Grenze `7` auf; nur Ergebnis `4` entfernt das jeweilige Bit und zeigt die zugehörige Statusmeldung. Der Beleg beschreibt die exakte Bedingung, nicht die Namen dieser drei Statusbits.

Statusbezeichnungen, tatsächliche Timer-Initialisierung pro Effekt, weitere Statusaktionen (z. B. Sperren/Verwirrung) und ihre Beziehungen zum Turnskip-Pfad bleiben noch mit Records und Scriptdaten zu verknüpfen.

## Ergebnisprüfung, Kampfende und Feldrückkehr

### Prüfung des Kampfausgangs

`Lufia2BattleCheckOutcome` (`$85:93B7`) wird zu Loopbeginn und nach einer ausgeführten Aktion aufgerufen. Es sichert zunächst Statusdaten, scannt vier Partyrecords und sechs Gegnerrecords und prüft das Downed-Bit `0x04`.

- Gibt es mindestens einen nicht kampfunfähigen Partyakteur und einen nicht kampfunfähigen Gegner, bleibt der Kampf offen.
- Sind keine nicht kampfunfähigen Gegner mehr vorhanden, setzt der Pfad das Battle-Control-Finished-Bit und `WRAM_FIELD_BATTLE_RESULT = 0`.
- Sind noch Gegner vorhanden, aber alle Partyrecords kampfunfähig, setzt er Finished, schreibt Ergebniswert `1` und leert die Statusdaten der vier Partyrecords.
- Wenn beide Gruppen gleichzeitig keinen aktiven Record mehr besitzen, führt die Prüfreihenfolge zuerst den „keine Gegner aktiv“-Zweig aus; das Ergebnis wird `0`.

Die Zuordnung von Ergebniswert `0` zu einem klassischen „Sieg“ ist im üblichen Gegner-Defeat-Pfad plausibel; der Code zeigt außerdem einen Menü-Leave-Pfad, der ebenfalls `0` setzt. Deshalb wird der Wert hier als Ergebniscode `0` bezeichnet, nicht als eindeutiges Sieglabel.

### Kampfentry, Exit und Display-Cleanup

`Lufia2BattleEntry` orchestriert Sessionstart, Setup, Main Loop und Finish. Der Sessionstart löscht den Battle-Arbeitsbereich `$7E:11D8-$1C0B`, setzt den Scriptkontext auf `0xFF` und merkt den Stack. Nach dem Loop folgen Post-Loop-Routinen, Exit und Wiederherstellung der gespeicherten CPU-/Stackregister.

Der Exitpfad `$81:876B` führt Exit-Vorbereitung (`$85:EE3E`, danach `$85:EDDB`), Fade und Displayabbau aus. Der reguläre Fade wird benutzt, außer bei Ergebniscode `1` in bestimmten Battle-Source-/Encounterfällen; der Sonderpfad zeigt eine spezielle Nachricht und fadet Battlerpaletten/Bildschirm separat. Danach werden Fenster-/Tilemaps geleert, die Szene-NMI abgeschaltet, HDMA deaktiviert und Forced Blank gesetzt.

### Feldübergang

`Lufia2FieldBattleTransition` (`src/field/field_battle_transition.c`, Bank `$83`) wartet auf das Ende ausstehender Feldspaltenuploads und stellt zuerst Hilfs-/Szenenzustände wieder her. Bei Ergebniscode `1` prüft es die Feldkarten-ID: auf `0xF0` oder `0xF1` wird ein besonderer Call ausgeführt und der Pfad kehrt zurück; auf anderen Karten setzt es den Stack auf `$1FFF` und handoff't an `$83:ACEF` (Session-Selection-/Map-Setup-Pfad über $83:ACEF; seine Beziehung zur Niederlage ist nicht als Game-Over-Semantik bewiesen).

Bei anderen Ergebniswerten setzt der Feldübergang Mosaic-/Fade-Steuerung zurück und kehrt über einen Battle-Source-Callback zurück, wenn ein Sourcebyte gesetzt ist; anschließend läuft die Feldzustands-/Szenenroutine. Daraus folgt kein allgemeiner Save-/Load- oder Resetpfad.

### Korrektur des Ergebnis-1-Handoffs

Der Zielcode `$83:ACEF` ist in `docs/FUNCTION_INDEX.md` als `Lufia2FieldSelectSessionSetup` verzeichnet und delegiert an `RunSessionSelection` in `field_session_setup.c`. Dort entscheidet `WRAM $7E:0B51 & 0x80` zwischen Session-Resume und Zielauswahl. Der Zielauswahlpfad setzt entweder Map-ID `0x68` oder `0x03` (abhängig von Maske `0x02`, also Bit 1, desselben Zustandsbytes), Destination-Parameter `2`, X-Position `3` und startet Map-Setup. Das belegt einen Session-/Destination-Setup-Einstieg; es belegt nicht, dass `$83:ACEF` selbst „Game Over“ bedeutet. Die Verknüpfung dieses Pfads mit Ergebniscode `1` ist eine beobachtete Call-Kante aus dem Feld-Battle-Transition-Code, während die UI- und Recovery-Bedeutung dieses Zustandsbytes offen bleibt.

### Leave-Menüpfad

Im Battle-Command-Menü werden Auswahlwerte nach den Party-/Swapfällen in den Leave-Zweig geführt. Dieser markiert mehrere Battle-Slotbytes mit `0xFF`, schreibt Ergebniscode `0` und handoff't aus dem Command-Pfad. Ob die UI-Optionen in jeder Region/Fassung als Flucht, Verlassen oder Formationseffekt beschriftet sind und wie Quell-/Encounterbedingungen die Erfolgsrate beeinflussen, ist aus dem hier geprüften Pfad allein nicht geklärt.

## Offen

1. Aktionsskript und Datenpfad bis zu HP-/MP-/Attributdelta, Faktor, Varianz und Trefferchance pro Aktionsklasse zurückverfolgen.
2. Akteur- und Gegnerrecord-Felder zu tatsächlichen Werten/Tabellen und semantischen Namen zuordnen.
3. Resistenzen, Statuswahrscheinlichkeiten, Immunitäts- und Niederlagenfolgen pro Gegner-/Aktionsgruppe erfassen.
4. Turnqueue, Gegner-KI, Aktionsvorbereitung, Follow-ups, Belohnung und Rückkehr in Feld/Ancient Cave in eine durchgängige Kampfablaufkarte einordnen.
5. Tabellen-/ROM-Daten und Laufzeitpfade gegen die konkrete US-ROM prüfen, sobald deren Bytes im Analyseworkspace verfügbar sind.


## Outcome-Erkennung und Feldrückkehr (Pin 2026-12-29)

Lufia2BattleCheckOutcome ($85:93B7, battle_outcome.c) nimmt einen Statussnapshot und prüft je Slot vier Partyrecord-Pointer sowie sechs Enemyrecord-Pointer. Für jeden nichtnullen Record gilt Statusbit $04 als der hier geprüfte Ausfalltest: wird bei keinem Record der jeweiligen Gruppe ein gelöschtes Bit gefunden, gilt die Gruppe im lokalen Zweig als ausgeschaltet.

- Solange auf beiden Seiten mindestens ein nichtnuller Record ohne Statusbit $04 gefunden wird, kehrt die Routine ohne Battle-Ende zurück.
- Wenn auf der Enemy-Seite keiner gefunden wird, schreibt der Outcome-Handler WRAM $7F:F8A2 = 0.
- Wenn noch Enemy vorhanden sind, aber auf der Partyseite keiner, schreibt er 1 und löscht anschließend Statusbytes der vier Partyrecord-Slots.
- Der Feldtransition-Code $83:83EB verzweigt bei Ergebnis 1: auf Map-ID $F0 oder $F1 ruft er $84:8B9C (Lufia2AncientCaveDefeat) auf. Auf anderen Map-IDs setzt er Stack $1FFF und übergibt an $83:ACEF (Sessionauswahl).
- Bei Ergebnis ungleich 1 läuft der allgemeine Rückkehrpfad mit Feldblend-/Transitionzustand weiter; sofern WRAM_FIELD_BATTLE_SOURCE != $FF, wird der Feld-Transition-Helper aufgerufen, danach der Feld-Eventstart $80:E722.

Das belegt den Codepfad und den Ergebniswert, nicht den sichtbaren Game-Over-/Weiter-Spiel-Dialog oder eine Wiederbelebungsregel. Der Session-Setup-Zweig $83:ACEF selbst darf deshalb ohne UI-/Recordbelege nicht als Game Over bezeichnet werden. Ebenfalls nicht belegt sind alle möglichen Sonderpfade, die Ergebnisbytes außerhalb dieses Outcome-Handlers schreiben.

Quellen: src/battle/battle_outcome.c, src/field/field_battle_transition.c, src/field/field_session_setup.c, src/system/wram.h. Quellcode-only; keine ROM-Payload oder Original-Laufzeitbeobachtung.


### 16-Bit-HP-Delta: Anwendung und Grenzen (Pin 2026-12-29)

Am Einstieg Lufia2BattleApplyTargetAction ($85:D0CD) folgt ApplyHitPointChange nach der HP-Skalierung. Der Helper arbeitet im 16-Bit-Akkumulator und liest HP bei Actor-Recordoffset $11 sowie Max-HP bei $25 als 16-Bit-Werte.

1. Ein Null-Delta beendet die Anwendung ohne HP-Schreibzugriff.
2. Jeder Nichtnull-Delta wird zunächst unverändert in WRAM_BATTLE_APPLIED_HP_CHANGE ($7E:0A2E) geschrieben.
3. Ein Delta mit N=0 wird als positive Änderung behandelt. Delta + CurrentHP wird mit 16-Bit-ADC gebildet; danach vergleicht CMP das resultierende 16-Bit-A gegen MaxHP. Wenn dieses CMP Carry setzt (A >= MaxHP unsigned), ersetzt der Code die Änderung durch MaxHP - CurrentHP; anschließend wird CurrentHP + Änderung gespeichert. Wichtig: das Addition-Carry wird vor dem Zweig durch CMP überschrieben. Ein möglicher 16-Bit-Wrap vor dem Vergleich ist damit nicht eigens abgefangen. Dass legitime Datensätze diesen Randfall ausschließen, ist mit der fehlenden Tabellenpayload hier nicht belegt.
4. Ein Delta mit N=1 wird als negative Änderung behandelt. Die Addition mit CurrentHP nutzt 16-Bit-Carry als Unterlaufprüfung. Bei negativem Ergebnis ersetzt der Code den Wert durch -CurrentHP und addiert CurrentHP erneut, sodass 0 gespeichert wird. Sonst speichert er Delta + CurrentHP.
5. Ist das gespeicherte HP null, setzt der Helper Statusmaske $04 und meldet das Ziel als besiegt. Ein separater Party-zu-Nichtparty-Zweig kann anschließend AddDamageIp aufrufen.

Wichtig für Nachbau und UI: WRAM_BATTLE_APPLIED_HP_CHANGE wird vor der Begrenzung beschrieben und innerhalb dieses Helpers nicht auf den tatsächlich gekappten HP-Unterschied aktualisiert. Die Variable allein belegt daher keinen finalen HP-Delta für Meldungen. Dies ist eine Quellableitung, keine erneute ROM-Differential- oder Laufzeitprüfung. Quelle: lib/lufia2-decomp/src/battle/battle_target_action.c und system/wram.h.


### Skalierungs- und Varianzpfad: exakte Wort-/Produktfolge

Der statisch belegte Safe-Path in ScaleHitPointChange ($85:D0CD, battle_target_action.c) kann als Operationen mit den tatsächlich verwendeten Breiten festgehalten werden. Das gemeinsame Child $80:834C berechnet ein 16×8-Produkt in drei Bytes (DP $51–$53; multiply_16_by_8.c). ShiftDamageProduct verschiebt alle drei Bytes viermal logisch nach rechts.

Mit B als erstem 16-Bit-Ergebnis gilt:

- x = signed 16-bit HIT_POINT_CHANGE; für Schaden wird x vor der Multiplikation in seinen 16-Bit-Betrag umgewandelt.
- P = uint24(x_abs × DAMAGE_SCALE); B = P >> 4. Wenn das oberste Byte von B ungleich null bleibt, handoff't der port zum nativen Fortsetzungspunkt $85:D243 (Schaden) bzw. $85:D2AB (Heilung). Diese Fälle sind im folgenden C-Safe-Path nicht weiter berechnet.
- Bei B <= $FFFF wird B in SCALED_PRODUCT und MULTIPLICAND kopiert. Ein neuer 16×8-Call multipliziert B mit dem zuvor aus dem Aktionsbereich gesampelten HIT_POINT_VARIANCE. Der Code liest danach PRODUCT+1 als 16-Bit-Wort, also die Bytes 1–2 des 24-Bit-Produkts (floor(B × variance / 256)).
- Heilung: HIT_POINT_CHANGE = (B + floor(B × variance / 256)) mod 65536. Es folgt kein DAMAGE_FACTOR- oder Verteidigungszweig.
- Schaden: B + floor(B × variance / 256) wird als 16-Bit-Addition gebildet; davon wird floor(TARGET_DEFENSE / 2) unsigned abgezogen. Bei Borrow setzt TDC den Zwischenwert auf 0. Sonst bleibt der 16-Bit-Rest. Danach wird logisch ein Bit nach rechts geschoben: M = floor(rest / 2). Ein 16×8-Produkt mit DAMAGE_FACTOR folgt. Der Code bildet H = floor(M × DAMAGE_FACTOR / 256) und speichert HIT_POINT_CHANGE = -(M - H) als 16-Bit-Zweierkomplement.

Die Summen B + Variance-Anteil selbst werden nicht auf Addition-Carry geprüft; ein 16-Bit-Wrap ist im Quellablauf möglich. Ebenso sind Varianzbereiche, DAMAGE_FACTOR-Werte und die Häufigkeit des nativen Overflow-Handoffs ohne Aktions-/ROM-Payload nicht bestimmt. Die Darstellung oben beschreibt Operationsfolge und Trunkierung, keine ausgedachte Spielerformel. Quelle: battle_target_action.c, system/multiply_16_by_8.c und system/random.c.


## Native Listing: Overflow-Zweig der HP-Skalierung

Der zugehörige USA-Listing-Ausschnitt wurde gegen den lokal gepinnten Recompiler-Quellstand assembliert und byteweise an $85:D243 und $85:D2AB geprüft. An beiden Stellen stehen die Bytes 00 A6; als 65816-Instruktion ist das BRK #$A6. Die umgebende Folge ist:

- $85:D23F: BIT #$FF; $85:D241: BEQ $D244.
- $85:D243: BRK #$A6; ab $85:D244 beginnt mit Byte A6 51 die Instruktion LDX $51.
- Der analoge Heilungszweig liegt bei $85:D2A7 (BIT #$FF), $85:D2A9 (BEQ $D2AC) und $85:D2AB (BRK #$A6); ab $85:D2AC folgt ebenfalls LDX $51.

Damit überspringt der normale BEQ-Pfad das BRK-Opcodebyte und setzt bei $A6 fort. Nur der nicht genommene Zweig führt die BRK-Instruktion aus. Im Recompiler-Bridgecode (src/decomp_bridge/native_continuation.c, RunRomBreak) liest BRK im Native-Mode den Vektor bei $FFE6; die USA-Listingbytes dort ergeben Ziel $FFAA. Der Boundary-Code behandelt $80:FFAA als speziellen Reset-Sprung und setzt den PC auf $80:8000 (RunResetJump). Das dokumentiert den technischen Kontrollfluss dieser beiden Bytes im betrachteten Build.

**Belegt:** Listingbytes, Branchziele, Vektorwert und Verhalten der genannten Recompiler-Bridgefunktionen.

**Nicht belegt:** Ob valide Originalspiel-Eingaben oder Aktionsdaten den Zweig überhaupt erreichen; ob ein Reset hier als beabsichtigte Overflow-Behandlung des Originalspiels gelten soll; und welche zulässigen Tabellenwerte den Test beeinflussen. Daher wird der BRK-Zweig nicht als saturierende Schadensformel beschrieben. Die bisherige Skalierungsbeschreibung gilt für den normalen Pfad nach dem BEQ; Overflow-Erreichbarkeit bleibt offen.

Fundstellen: recomp/program/usa.asm bei den beiden Adressen; src/decomp_bridge/native_continuation.c (RunRomBreak, RunRomBoundary, RunResetJump); src/battle/battle_target_action.c (ScaleHitPointChange).


### Overflow-Schwelle aus der Bitbreite

ShiftDamageProduct führt vier logische Rechtsshifts über das 24-Bit-Produkt aus und prüft danach, ob das verbliebene obere Byte null ist. Für das unsigned Produkt P = Betrag(16-Bit-Delta) × 8-Bit-Skala gilt deshalb exakt:

- normaler Skalierungspfad, wenn P < 0x100000;
- BRK-Zweig, wenn P >= 0x100000, da floor(P / 16) dann mindestens 0x10000 ist und dessen oberes Byte nicht null ist.

Für einen vorzeichenbehafteten 16-Bit-Delta ist der größte negative Betrag 32768. Bei Betrag 32768 und Skala 31 bleibt der normale Pfad; mit Skala 32 erreicht P genau 0x100000 und der BRK-Zweig wird genommen. Für positiven Delta 32767 liegt die entsprechende erste ganzzahlige Skala bei 33. Das ist eine mathematische Bedingung des sichtbaren Codes, kein Nachweis, dass diese Eingabepaare in Original-Aktionsdaten auftreten.

Prüfung: ein Python-Grenzcheck über 32.769 mögliche Delta-Beträge (0 bis 32768) und alle 256 Skalen, insgesamt 8.421.376 Paare, verglich das 65816-Prädikat ((P >> 4) >> 16) != 0 mit P >= 0x100000; alle Paare stimmten überein. Das prüft nur diese arithmetische Äquivalenz, keine ROM-Daten und keinen Laufzeitpfad.


### Erreichbarkeit in Carry- und Gegenpfad

Der direkte Caller `$85:D0CD` grenzt die Schwelle weiter ein. Nach dem 100er-Zufallswurf wird das Ergebnis mit `HIT_CHANCE` verglichen. Im Carry-Zweig speichert der Code bei `$85:D1F5` den Wert 16 in `DAMAGE_SCALE`, bevor `ScaleHitPointChange` aufgerufen wird. Für jeden darstellbaren signed 16-Bit-HP-Delta beträgt der Betrag höchstens 32768; mit Skala 16 ist P höchstens 0x080000, also kleiner als 0x100000. **Der Overflow-/BRK-Zweig ist auf diesem Carry-/Skala-16-Zweig mathematisch unerreichbar.** Ob der Carry-Zweig in allen Aktionskontexten exakt als erfolgreicher Treffer zu benennen ist, hängt von der fachlichen Bedeutung und Ablage von `HIT_CHANCE` ab; hier ist nur der Maschinenkontrollfluss behauptet.

Im Nicht-Carry-Zweig wird das Aktionszählerfeld erhöht und Zielverteidigung gesetzt; dieser Block schreibt DAMAGE_SCALE nicht. `$85:CE6F` kopiert zuvor den 136-Byte-Source-Action-Datensatz nach WORKING_ACTION. Damit stammt die dortige Skala im Verfehlungszweig aus dem Source-Action-Feld, nicht aus dem Trefferwert 16. Der Mehrziel-Vorskalierer verarbeitet Quelloffsets ab 20 und lässt Offset 18 (DAMAGE_SCALE) aus. Ohne Herkunft und Grenzen des Source-Action-Feldes ist die Erreichbarkeit des BRK-Zweigs im Nicht-Carry- bzw. weiteren Callerpfad offen.

Fundstellen: `battle_target_action.c`, Vergleich und Skala-16-Zweig vor `ScaleHitPointChange`: CMP `$85:D1EA`, BCC `$85:D1EE`, LDA #$0010 `$85:D1F2`, STA `$85:D1F5`; `battle_followup.c`, `CopyTargetAction` und `ScaleTargetFields` im `$85:CE6F`-Pfad.


### Source-Action-Pointer: statische Setupstellen

Die Disassemblierung enthält wiederholte Setupstellen für die 16-Bit-Teile der Direct-Page-Pointer, die der Zielvorbereitung als SOURCE_ACTION ($B5) und WORKING_ACTION ($B8) verwendet:

- `$81:EC5E` und `$81:ED3D`: `STX $B8` unmittelbar nach `LDX #$F44E`.
- `$81:EC67` und `$81:ED46`: `STX $B5` unmittelbar nach `LDX #$F4D6`.
- `$85:D743`: `STY $B5` unmittelbar nach `LDY #$F4D6`; `$85:D748`: `STY $B8` unmittelbar nach `LDY #$F44E`.

Diese Stores belegen die Low-Word-Werte an den genannten Stellen. Sie belegen für sich allein weder den jeweiligen High-Byte-Inhalt der 24-Bit-Indirect-Pointer noch, dass genau dieser Setupblock der direkte Caller von `$85:CE6F` in jedem Actionpfad ist. Die Action-Work-Layouts verorten `$F44E` als Working-Action und `$F4D6` als gespeicherte Kopie; der vollständige Pfad vom einzelnen Action-Handler bis zum Scale-Feld `$F4E8` bleibt noch zu schließen.

Fundstellen: `recomp/program/usa.asm` an den sechs Storeadressen; `battle_followup.c`, `SOURCE_ACTION`, `WORKING_ACTION` und `CopyTargetAction`; `system/wram.h`, `WRAM_BATTLE_ACTION_WORK`/SavedTargetWord.


### Caller-Kette über Action-Presentation

Der C-Caller `$81:B057` (`Lufia2BattleRunActorAction`) zeigt eine konkrete Reihenfolge: Nach Disabled-/Actor-Statusprüfungen ruft er `$85:CD8C` auf, danach `$85:CE21`, dann `$85:CD9B`; anschließend folgen Message-Aufruf und `$81:B08A`. Die ersten und dritten Calls sind in `battle_action_work.c` als Save/Restore des 136-Byte-Action-Work-Blocks implementiert: `$7F:F44E` wird vor der Alternate-Action-Vorbereitung nach `$7F:F4D6` kopiert und danach zurückgespielt.

`$85:CE21` (`Lufia2BattlePrepareAlternateAction`) leert die 11 Ergebnisrecords, setzt den Action-Work-Status und ruft bei `$85:CE40` `$85:CE6F` auf. `$85:CE6F` ist die Zielvorbereitung, die den 136-Byte-Source-Action-Record durch die Pointer `$B5` und `$B8` überträgt. Damit ist die Save → Target-Preparation → Restore-Reihenfolge des üblichen Action-Presentation-Pfads belegt.

Zusammen mit den Listing-Setupstellen ist `$F4D6` die plausible Low-Word-Quelle für `$B5` in diesem Pfad. Der vollständige 24-Bit-Pointerzustand bei jedem Eintritt in `$85:CE6F` ist aus den bisher verfolgten Setups nicht vollständig belegt; insbesondere wird hier kein Bankbyte ergänzt. Die Quelle und konkrete Werte von DAMAGE_SCALE im gespeicherten Action-Work-Feld bleiben offen.

Fundstellen: `battle_action_presentation.c`, `Lufia2BattleRunActorAction` (`$81:B057`); `battle_action_work.c`, Save/Restore (`$85:CD8C`/`$85:CD9B`); `battle_action_prepare.c`, `Lufia2BattlePrepareAlternateAction` (`$85:CE21`); `battle_followup.c`, `Lufia2BattlePrepareTargetedAction` (`$85:CE6F`).

## Encounter-Loader: Felddatensatz, Sonderrecord und Gegnerformation

Am gepinnten Decomp-Quellstand wurden `battle_encounter_loader.c`, `battle_setup_internal.c` und die Feld-/Weltkarten-Übergabefelder verbunden. Dies ist eine Quellpfadrekonstruktion; konkrete ROM-Records fehlen.

### Eingangsauswahl

`Lufia2BattleLoadEncounter` (`$81:81E6`) liest Kampfstil aus `$7F:F8A0`, Quelle aus `$7F:F8A3` und Ressource aus `$7F:F8A4`.

- Quelle 0 übergibt das Ressourcenbyte `$7F:F8A4` direkt als normalen Recordindex.
- Quelle 1–254 übergibt zunächst die Ressource und `X=0` an `$81:839F` (`Lufia2BattleGenerateEncounterRecord`); danach lädt der Caller den normalen Record mit Index 0. Der Generator schreibt den sechs Einträge langen Gruppenvektor in den dynamischen Puffer ab `$7F:F756`, der anschließend als Record 0 eingelesen wird.
- Quelle `$FF` nimmt den Sonderrecordpfad. Die Ressource wird als 16-Bit-Pointertabellenindex (×2) an `$97:C53D` verwendet.

Der Generator indiziert vier 16-Bit-Tabellenzeiger ab `$97:BE93 + 8×Ressource`, erzeugt eine Gegnerliste anhand der aktiven Partyzahl und mischt die ausgewählten Einträge. Er hält die addierten Spritebreiten unter dem Quelllimit 25, füllt unbenutzte der sechs Plätze mit `$FF` und erzeugt Slotflags über einen weiteren Random-/Enemy-Helper. Die konkreten Kandidaten, Gewichte und Partyzahlgrenzen bleiben vom nicht vorhandenen ROM-Payload abhängig. Die Werte beschreiben nur den Dispatch im Loader; ihre fachliche Herkunft/Bedeutung für jeden einzelnen Caller ist nicht aus diesem Zweig allein abgeleitet. Der Weltkartenpfad schreibt Gruppe in `$7F:F8A4` und Quelle 1 in `$7F:F8A3`; der allgemeine Feldhandoff kann Quelle `$FF` setzen.

### Normaler Encounterrecord

Der normale Recordindex wird mit Hardware-Multiplikation mal 10 skaliert und an `WRAM_FIELD_ENCOUNTER_RECORDS = $7F:F756` angelegt. Dieser Loader liest davon sechs Gegnergruppenbytes (Offsets 0–5) und ein Encounterflagsbyte (Offset 6). Drei weitere Bytes innerhalb des 10-Byte-Schritts werden in diesem Ladepfad nicht benutzt.

- Ein Gruppenbyte ungleich `$FF` erhöht den Gegnerzähler. Der Code lädt für jeden der sechs Einträge Spritebreite und -höhe aus den gruppenabhängigen Ressourcen.
- Die sechs niedrigen Encounterflagsbits werden über Carry auf die sechs Enemy-Flagbytes verteilt; die obersten zwei Bits werden in diesem Pfad nicht verwendet.
- Gegnerzähler wird in Initial- und Restzahl geschrieben. Der Formationsteil summiert Breiten der aktiven Slots und berechnet daraus zentrierte X-Positionen; Pixel-X wird aus Slotposition ×8 gebildet. Y wird aus `12 - Höhe` plus Slotflag berechnet und ebenfalls ×8 skaliert.
- Das sind Sprite-/Formationseingaben. Sie belegen weder konkrete sichtbare Formationen noch die semantische Wirkung der sechs Flagbits ohne Record- und Grafikpayload.

WRAM reserviert sechs Einträge pro Gruppe, Breite, Höhe, X, Y und Spritegruppen-Key. Das deckt sich mit dem Loaderloop `Y=0..5`.

### Sonderrecordlayout aus den Lesezugriffen

Der Sonderpfad folgt einem Pointer aus `$97:C53D + 2×Ressource` und liest mindestens 25 Bytes:

| Relative Bytes | Nutzung im Loader |
|---|---|
| 0–5 | sechs Gegnergruppen; `$FF` markiert leeren Slot |
| 6–11 | sechs X-Werte |
| 12–17 | sechs Y-Werte |
| 18–19 | 16-Bit-EXP-Belohnung |
| 20–21 | 16-Bit-Goldbelohnung |
| 22 | Special-Party-Feld |
| 23 | Special-Encounter-Flags |
| 24 | Battle-Control-Flags |

Für belegte Gruppenplätze werden Breite/Höhe nachgeschlagen. Die sechs Koordinaten und Flags werden unabhängig vom normalen Zentrierungsalgorithmus übernommen. Die drei abschließenden Steuerbytes gehen an getrennte WRAM-Ziele. Die genaue Fachsemantik dieser Felder, Tabelleninhalte und eine mögliche Recordverlängerung sind ohne USA-Payload offen.

### Reichweite und offene Punkte

**Belegt:** Dispatcherquelle, Resource-Pointerindexierung, normale 10-Byte-Schrittweite, sechs Gruppenplätze plus gelesene Flags, Sonderrecord-Lesereihenfolge, Rewardbreiten und sechs Formation-Slots.

**Offen:** Bytewerte je Encounter, Bedeutung der drei ungelesenen normalen Recordbytes, Semantik der sechs Enemy-Flags und Sondersteuerbytes, Inhalt des vorgeschalteten Call `$81:839F`, Gegnerrecord-/KI-Zuordnung, konkrete Grafikmaße und Regionsabweichungen. Der Codepfad wurde nicht in der Original-ROM ausgeführt.

**Fundstellen:** `src/battle/battle_encounter_loader.c` (`Lufia2BattleLoadEncounter`, `LoadFieldEncounter`, `LoadSpecialEncounter`), `src/battle/battle_setup_internal.c`, `src/field/encounter.c`, `src/world/world_scene.c`, `src/system/wram.h`, `docs/FUNCTION_INDEX.md` (`$81:81E6`).


### Statusablauf: Zielauflösung und genaue Prüfbedingungen

Der vorherige Abschnitt fasst die Rundengrenzen bereits zusammen. Der aktuelle Pinvergleich ergänzt den internen Zielpfad und grenzt die Bedingungen präziser ab:

- Der Ablauf- und Recovery-Scan initialisiert den Kandidatenlauf und prüft auf der ersten Seite fünf Partypositionen mit Masken ab `$10`, danach sechs Gegnerpositionen ab `$80`. Die Schleife übergibt je gesetzter Positionsmaske einen Zielkandidaten an die gemeinsame Statusroutine. Das ist die Reihenfolge der statischen Callerfolge; es benennt keine Figuren oder Gegner aus konkreten Records.
- `BattlePrepareStatusTarget` kombiniert die zwei Status-Eingabebytes als Zielmaske, ruft zunächst den Zielselektor `$85:D9C9` auf, löscht anschließend sieben Bytes im Statusarbeitsbereich und ruft `$81:B2B5` zur Actor-/Recordauflösung auf. Ein aufgelöster Index 0 wird übersprungen; ebenso ein Actor, dessen Statusbit `$04` gesetzt ist. Ein nicht kampfunfähiges, aufgelöstes Ziel ist für die nachfolgende Ablauf-/Recoveryprüfung bereit.
- Beim Ablaufschritt prüft der Code das hohe Statusbit `$80`. Ohne dieses Bit wird kein Timer verändert. Mit gesetztem Bit wird das Byte am Statusrecordoffset `6` als 8-Bit-Wert um eins dekrementiert und zurückgeschrieben. Nur wenn das Ergebnis genau null ist, wird das hohe Statusbit aus dem Actorstatus mit `AND $7F` entfernt und die Ablaufphrase `6` angezeigt. Andere Statusbits bleiben in diesem Schritt unverändert.
- Beim Recovery-Schritt werden für ein bereites Ziel die Statusmasken `$20`, `$10` und `$08` nacheinander einzeln geprüft. Für jedes gesetzte Bit erfolgt ein separater Aufruf des RNG-Helfers mit Grenze `7`; nur der exakte Rückgabewert `4` entfernt dieses Bit und löst den jeweiligen Meldungspfad aus. Ein Fehlschlag für ein Bit verhindert die späteren unabhängigen Checks nicht.
- Die Statusablauf-/Recoveryroutinen beschreiben WRAM-Statusbytes und Hilfsrecordfelder. Ohne ROM-Recordpayload sind weder die konkreten Effekt-IDs, welche Statusbytes die timed-Markierung initialisieren, noch die Statusnamen aus diesen Masken belegt. Aus der Quellbedingung allein wird keine klinische Prozentchance abgeleitet.

**Fundstellen:** `src/battle/battle_status_recovery.c` (`StatusScan`, `StatusCureRolls`, `$85:8F67/$85:9099`), `src/battle/battle_status_support.c` (`BattlePrepareStatusTarget`, `Lufia2BattleTickStatusMessage`), `src/battle/battle_internal.h` (Downed-Maske), `src/system/wram.h`.

**Prüfgrenze:** statischer Quellpfad am Decomp-Pin `91041650eadc44c80801a24eca026ecf43689590`; kein ROM-Recordvergleich und kein Original-Laufzeittest.

### Kampfzielauswahl: Records, Modi und veröffentlichte Zielmaske

Der UI-Zielwähler bei $81:D4E0 baut zuerst einen eigenen Satz von 4-Byte-Zielrecords und gibt nach Auswahl eine Bitmaske zurück. Diese Ebene ist von der späteren Aktionszielwirkung getrennt.

- Der WRAM-Satz enthält fünf Party-Zielrecords und sechs Gegner-Zielrecords. Für die vier Partypositionen kopiert der Builder je ein 16-Bit-Wort aus einer ROM-Tabelle ab $97:B5C9 in den UI-Record; der parallele Battlepointer wird nur auf null geprüft, um den Slot als nicht verfügbar zu markieren. Der zusätzliche Capsule-Zielplatz wird in diesem Builder ausdrücklich auf nicht verfügbar gesetzt. Die sechs Gegnerrecords werden einzeln über $81:B8B1 vorbereitet; die Routine übernimmt die zurückgegebenen Verfügbarkeits-/Koordinatenbytes in den UI-Record.
- Pro Record belegt der Code einen 4-Byte-Stride. Offset +2 ist das Verfügbarkeitsbyte, Offset +3 das Selected-Byte. Null bedeutet im UI-Record verfügbar beziehungsweise nicht ausgewählt; ein gesetztes Byte bedeutet nicht verfügbar beziehungsweise ausgewählt. Die ersten beiden Bytes werden aus einem ROM-Tabellenpfad oder dem Gegner-Helper übernommen und hier nicht fachlich weiter gedeutet.
- Das Low-Bitpaar der Auswahlanforderung wählt den Bestätigungsmodus: Wert 2 bestätigt direkt den aktuellen einzelnen Cursor; Wert 3 markiert Partyziele und beendet die Auswahl, sobald die Summe der Selected-Bytes $FE erreicht. Andere Werte verwenden Markieren/Bestätigen: ein Druck markiert das aktuelle Ziel, ein weiterer Druck bei markiertem Ziel veröffentlicht die Auswahl. Abbrechen entfernt erst eine Markierung; ohne Markierung beendet es die Auswahl.
- „Alle“ invertiert die Selected-Bytes auf der aktuell gewählten Seite. Die veröffentlichte Maske wird danach nur aus Records gebildet, die verfügbar und markiert sind. Partyziele bilden die niedrigen Positionsbits; die Gegnerseite ergänzt das Seitenbit $80. Diese Maske geht in den Action-Request und wird später vom Zielresolver über das niedrigste gesetzte Bit in einen Actorrecordindex umgewandelt; für Gegner kommt dort der Indexoffset 5 hinzu.
- Die Cursorbewegung unterscheidet Seiten: links/rechts läuft über Slots und wechselt am Rand zwischen Party und Gegnern. Hoch/runter verwendet für die Party Nachbartabellen; ein Ende führt zur jeweils anderen Seite. Ein inaktiver/ausgefallener Record wird beim Setzen des Cursors übersprungen.

**Beleggrenze:** Die Recordkonstruktion, Modi, Markierungsbytes, Maskenbildung und anschließende Indexauflösung stammen aus dem Quellcode. Die ROM-Tabellenbytes an $97:B5C9, konkrete Gegnerkoordinaten-/Verfügbarkeitswerte, UI-Szenenbeschriftungen und Aktionsbedeutung jedes Modus sind ohne Payload nicht identifiziert. Kein ROM- oder In-Game-Test.

**Fundstellen:** src/battle/battle_targets.c (Lufia2BattleChooseTargets, TargetBuildPartyRecords, TargetBuildEnemyRecords, TargetPublishSelectionMask, TargetAccept, TargetCancel), src/battle/battle_util.c ($81:B264, $81:B2B5, lowest-bit target resolver), src/system/wram.h (target-record blocks).
### Gegnerreihenfolge nach Positionsänderung und Zielmasken-Remap

$85:E174 prüft, ob die sechs Enemy-Slots bereits nach ihrer horizontalen Spaltenposition geordnet sind. Bei geordneter Folge kehrt der Pfad früh zurück. Ist ein aktiver Slot kleiner als sein Vorgänger, wird eine neue Slotreihenfolge erzeugt und die zugehörigen Kampfzustände werden gemeinsam verschoben.

- Für jeden der sechs Slots wird als Sortierschlüssel die X-Position gelesen, sofern das Sprite-Record-Feld nicht $FF ist; für den sonstigen Slot steht $FF. Eine Bubble-Sort-Schleife erzeugt die geordnete Slotliste. Bei gleichen Keys wird im Vergleichspfad ebenfalls getauscht; Stabilität der Gleichstandsreihenfolge ist daher nicht belegt.
- Aus der Slotreihenfolge wird in WRAM $1275 eine Zuordnung von alter Slotposition zu neuem Zielbit aufgebaut. Danach werden Enemy-Spritefelder, 7-Byte-Hilfsrecords, 190-Byte-Battlerrecords, 12-Byte-Aktionsrecords sowie Enemy-Pointer entsprechend der Sortierung neu angeordnet.
- Anschließend wird die Seitenbitmaske jeder Enemy-Zielreferenz remappt: nur Werte mit gesetztem Bit $80 gehen durch die Enemy-Zuordnung; die sechs niedrigen Bits werden auf die neuen Slots abgebildet. Der Pfad bearbeitet dafür die Zielbytes in den Enemy-Aktionsrecords, weiteren sechs Action-Work-Feldern und dem gemeinsamen Action-Work-Ziel. Er läuft außerdem die Turnqueue in 3-Byte-Schritten bis zum Actor-Endmarker 0 durch; der Wert $FF wird beim Remap übersprungen.
- Das ist ein Identitäts-Preserve-Pfad: die Darstellung/Slotreihenfolge ändert sich, während referenzierende Enemy-Zielmasken auf die neue Ordnung übertragen werden. Ob und wann Spieler ein sichtbares Reorder-Event erleben, ist aus dieser Funktion allein nicht feststellbar.

**Beleggrenze:** Sortier- und Kopieroperationen sind im gepinnten Quellcode nachvollzogen. Eine vollständige externe Caller-/Runtimesequenz, konkrete X-Positionen aus Encounterdaten und die Semantik aller mitkopierten Aktions-/Hilfsbytes bleiben offen. Die fehlenden Enemy-AI-Scriptpayloads werden durch diesen Befund nicht rekonstruiert. Kein ROM- oder In-Game-Test.

**Fundstellen:** src/battle/battle_followup.c (Lufia2BattleReorderEnemies, $85:E174, BuildEnemyColumnOrder, ReorderEnemyActions, RemapEnemyActions), src/system/wram.h (Enemy sprite/action arrays), src/battle/battle_action_dispatch.c (Enemy target-mask consumer).
### Laufzeit-Gegner einfügen: Slotallokation, Bilddaten und Rebuild

$85:E412 (Lufia2BattleInsertEnemy) bildet zusammen mit $85:E4E5 (Lufia2BattlePrepareEnemyInsertion) den Quellpfad zum Einfügen eines weiteren Gegners in den laufenden Battlezustand. Die Einfügefunktion nimmt eine Gegnerkennung als Byte entgegen; die konkreten Aufrufer und Encounter-/Scriptdaten, die sie auslösen, sind in diesem Audit noch offen.

- Zunächst wird die vorhandene Battle-/Spriteansicht vorbereitet: drei Queue- und Frame-Handoffs werden ausgeführt; der Pfad löscht einen Tilemap-Bereich und kann bestehende Enemy-Sprite-Tiles anhand sechs Slotrecords wiederherstellen. Danach folgen weitere Sprite-/Effect- und Display-Handoffs. Die Quellroutine legt hier keine lesbaren Fachdaten zur Bedeutung der drei Queues offen.
- Für den neuen Gegner wird zuerst mit $85:E02D eine Grafikspalte gesucht. Der Allokator läuft anschließend die sechs Enemy-Pointer-Slots ab und nimmt den ersten Nullpointer. Über die Tabelle ab $85:9EC8 wird der Statrecordpointer geladen; Slot, Gegnerkennung und Spaltenposition werden in getrennte WRAM-Felder geschrieben.
- $81:FC0B und $81:FB79 liefern anschließende Gegner-/Ressourcenwerte. Danach wird RandomScale(100) ausgeführt und mit dem gelieferten Byte verglichen. Durch SBC-Carry, ROL und XOR 1 entsteht das gesetzte/nicht gesetzte Displayflag nach dem Vergleich; die fachliche Bedeutung des Chancebytes/Flags bleibt ohne Recordpayload offen.
- $81:FBC6 und $81:FB8E liefern die Breite und Höhe. Das Ergebnis wird in getrennte WRAM-Felder für Breite, Höhe und Zeilenposition geschrieben. Danach ruft der Pfad unter anderem $85:E174 (Enemy-Reorder), $85:DF44, $85:EB91, $85:DE9D, $85:9D33, $85:EC81, $85:9D4A, $85:8AF4, $81:B9AF und $85:8A2F auf, setzt SpriteBuildMode auf 2 und markiert den temporären Displayzustand bei $12F3 als $FF.
- Der gezeigte First-Free-Slot-Loop hat innerhalb des Inserters keinen eigenen Sechs-Slot-Abbruchzweig; ebenso kein eigener Branch auf $FF direkt nach dem Platzierungsaufruf. Der nun identifizierte direkte Action07-Caller prüft Actorplatz, Grafikbudget und dieselbe Platzierungsroutine vorher via $85:E0E4 und verzweigt bei gesetztem Carry ohne Insert. Das belegt einen Guard für diesen Callpfad, aber nicht für weitere mögliche indirekte Caller oder abweichende Zustände.

**Beleggrenze:** Die feste Slotzahl sechs, der First-Free-Pointerpfad, Rückrufreihenfolge und WRAM-Writes sind am gepinnten Quellcode belegt. Konkrete Gegnerkennung, Variante, Chancebedeutung, Scripttrigger, Verhalten bei voller Belegung/fehlender Grafikspalte und Original-Laufzeitpfade benötigen Payload beziehungsweise Caller-/Runtimebelege. Kein ROM- oder In-Game-Test.

**Fundstellen:** src/battle/battle_followup.c (Lufia2BattleInsertEnemy $85:E412, Lufia2BattlePrepareEnemyInsertion $85:E4E5, AllocateInsertedEnemy), src/system/wram.h (Enemy pointer/sprite state), docs/FUNCTION_INDEX.md.
### Direkte Triggerkette für Gegnerinsert gefunden

Der direkte native Aufrufer von $85:E412 ist jetzt in der USA-Programmlistung identifiziert. Das schließt die Call-Kante auf Handler-Ebene, aber nicht die konkrete Quelle der Actionparameter.

- $81:A832 liest den Actiontyp aus WRAM_BATTLE_ACTION_WORK + 6, maskiert ihn mit $1F und indiziert die 32-Wort-Tabelle bei $81:A867. Die Einträge für Typen $08 und $18 verweisen beide auf $81:AC72 (Lufia2BattleAction07). Der danebenliegende Parameter liegt bei Action-Work + 8.
- $81:AC72 lädt diesen Parameter und ruft $85:E0E4 als Vorprüfung auf. Bei gesetztem Carry läuft der F245/F26A-Meldungs-/Wartezweig und die Routine kehrt ohne $85:E412-Aufruf zurück.
- Bei gelöschtem Carry läuft der F245-Meldungs-/Wartezweig weiter; der Parameter aus Action-Work + 8 wird erneut geladen und als A an $85:E412 übergeben. Damit ist der Einfügeaufruf konkret an den Actionhandler und dessen Carry-Zweig gebunden.
- Der übergebene Bytewert wird am Anfang von $85:E412 gesichert und später in den neuen Display-/Recordpfad übernommen. Der Quellpfad belegt den Werttransport, aber nicht ohne Encounter-/Action-Payload, welche Gegner-ID oder Story-/Kampfsituation welchen Wert erzeugt.

**Belegstatus:** Actiontypdispatch, Tabellenindexe $08/$18, Vorprüfung und bedingter Call sind im assemblierten USA-Programmlisting sowie am gepinnten Decomp-Quellcode abgeglichen. Der konkrete Actionrecord-Writer, Wertebereich und Original-Laufzeitfall bleiben offen.

**Fundstellen:** recomp/program/usa.asm (Dispatcher um $81:A832 und Tabelle $81:A867; JSL $85:E412 bei $81:ACED), src/battle/battle_action_dispatch.c, src/battle/battle_collective_actions.c (Lufia2BattleAction07), src/battle/battle_followup.c (Lufia2BattleInsertEnemy).
### Kapazitäts-Gate vor dem Gegnerinsert

Die zuvor dokumentierte $81:AC72-Carry-Verzweigung wurde bis in $85:E0E4 (Lufia2BattleCheckEnemyGraphicsCapacity) verfolgt. Carry clear bedeutet verfügbar; gesetztes Carry bedeutet, dass mindestens eine Insert-Voraussetzung nicht erfüllt ist.

- Die Routine speichert die angefragte Grafik-/Gegnerkennung und ruft $85:DFB9 zur Auflösung auf. Sie prüft rückwärts alle sechs Enemy-Pointerplätze und verlangt mindestens einen Nullpointer als freien Actorplatz.
- Danach sucht sie die angefragte Grafikgruppe in drei residenten Enemy-Graphics-Slots. Wenn sie bereits resident ist, entfällt die neue Gruppenbudgetprüfung. Sonst muss es einen freien $FF-Gruppenslot geben.
- Für eine neue Gruppe ruft sie $81:FBC6 und $81:FB8E zur Dimensionsermittlung auf, bildet daraus einen gepackten skalierten Wert, kombiniert die Belegung der bestehenden Gruppen mit drei WRAM-Weightbytes und nutzt die SNES-Multipliziererregister. Der Vergleich gegen GRAPHICS_LIMIT 65 entscheidet, ob die neue Gruppe noch in das Grafikbudget passt. Die exakte fachliche Einheit der gepackten Breiten-/Höhen-/Gewichtsformel ist aus diesem Helfer allein nicht benannt.
- Wenn Actorplatz und Grafikgruppe akzeptiert sind, ruft die Routine $85:E02D für die konkrete Spaltenplatzierung auf. Nur ein Resultat ungleich $FF liefert Carry clear. Der Endwert setzt so das kombinierte Gate aus Actor-Slot, residenter/freier Grafikgruppe, Budget und konkreter Spaltenplatzierung.
- Der einzige direkte Caller von $85:E412, $81:AC72, verzweigt auf dieses Carry: bei gesetztem Carry läuft der Fehler-/Nachrichtenpfad ohne Enemy-Insert; bei gelöschtem Carry übergibt er den Parameter an den Insert. Der Insert selbst hat weiterhin keinen eigenen bounded Full-Slot-Fallback; für den bekannten direkten Caller ist die Kapazitätsprüfung davor belegt. Weitere mögliche indirekte/alternative Caller und abweichende Runtimezustände bleiben offen.

**Fundstellen:** src/battle/battle_followup.c (Lufia2BattleCheckEnemyGraphicsCapacity $85:E0E4, Lufia2BattleFindEnemyGraphicsPlacement $85:E02D, Lufia2BattleInsertEnemy $85:E412), src/battle/battle_collective_actions.c (Lufia2BattleAction07), src/battle/battle_followup.c (graphics groups/weights/budget).

### Kampfgruppen-Slots: reguläre Party, Kapselmonster und Zielauswahl

Die festen WRAM-Recordgrenzen und die Feldparty-Schleife bezeichnen unterschiedliche Dinge:

- `WRAM_BATTLE_PARTY_RECORDS_COUNT = 4`. Der Kampf setzt `BATTLE_PARTY_SIZE` darauf. `BattleCopyPartyFormation` schreibt den getrennten Party-Membercount nach `WRAM_BATTLE_PARTY_COUNT`, kopiert aber die Party-ID-/Recordpointerplätze 3, 2, 1, 0 in die vier Battle-Recordslots. Die Kampf-Befehls-/Prioritätsschleifen laufen ebenfalls über diese vier Slots.
- Das Kapselmonster hat einen eigenen Pointer bei `WRAM_BATTLE_CAPSULE_RECORD`; der Setupcode setzt diesen gesondert, und der Turnqueuepfad prüft/queued den Capsule-Record getrennt. Es zählt daher nicht zu den vier regulären Party-Recordplätzen.
- Die Zielauswahldaten reservieren fünf party-seitige Zielpositionen. Die ersten vier werden aus den vier regulären Battle-Records gebaut. Die fünfte Position liegt am Beginn des separat berechneten Capsule-Statusbytes; der Zielrecordbuilder setzt sie zunächst auf nicht verfügbar. Ob/wo ein späterer Pfad sie freischaltet, muss mit der vollständigen Capsule-Zielcallerfolge weiter geprüft werden.
- Die Gegnerseite reserviert sechs Zielrecords und der Gegnerrecordbuilder füllt sie bis zum Sechs-Slot-Limit. Diese Grenze stimmt mit den sechs Battle-Enemy-Record-/Pointerplätzen überein.

**Gesichert:** vier reguläre Party-Recordpointerplätze, ein separater Kapselrecord, fünf party-seitige Zielauswahlplätze (davon zunächst vier reguläre Partyrecords plus ein Capsule-Sonderplatz) und sechs Gegnerplätze. **Nicht daraus ableitbar:** die dynamische Anzahl tatsächlich aktiver Party-Mitglieder in jeder Kampfart oder eine Feld-/Weltkarten-Partygröße. Feldpartypositionen und Battle-Recordgrenzen sind getrennt zu behandeln.

**Fundstellen am Decomp-Pin** `91041650eadc44c80801a24eca026ecf43689590`: `src/battle/battle_internal.h`, `battle_setup_internal.c` (`BattleCopyPartyFormation`), `battle_targets.c` (vier reguläre Zielrecords plus separat initialisierte Capsuleposition), `battle_turn_order.c` (Capsuleturn), `src/system/wram.h` (Record-/Targetarraygrößen). Keine ROM-/Laufzeitprüfung.


### Encountergröße nach aktiven Party-IDs

Der zuvor als „Partygrößen-Generator für sechs Slots“ zusammengefasste Pfad ist präziser zu benennen: `Lufia2BattleBuildEncounter` zählt aktive IDs in den vier Quellpositionen 0–3. Dieser Count indiziert die Tabelle ab `$85:9EA1`; aus Tabellenbyte und RNG-Helpern entsteht die Zahl weiterer Gegner, bevor Encountergruppen expandiert werden. Der Enemy-Record-/Pointerpuffer ist auf sechs Positionen begrenzt. Die „sechs Slots“ gehören damit zur Gegnerkapazität/Encounterausgabe, nicht zu sechs regulären Partyrecords.

**Offen:** Tabellenpayload bei `$85:9EA1`, tatsächliche Countwerte je Partyzustand, sowie vollständige RNG-Sequenz und konkrete Begegnungsergebnisse sind ohne ROM-/gamedata nicht verifiziert.

**Fundstellen:** `src/battle/battle_encounter_generation.c` (`CountEncounterEnemies`, `ENEMY_COUNT = 6`), `src/system/wram.h` (vier reguläre Battle-Partyrecords, sechs Enemyrecords).


### Battler-script-VM bis zur konkreten Aktionsdispatch

Der statische Pfad zeigt, wie ein für einen Battler gewähltes Script eine Kampfaktion ausführt. Das klärt den Übergang von Scriptbytecode zum bestehenden Actionhandler; es verrät für sich allein noch nicht, welche Scriptbytes oder AI-Entscheidungen ein konkreter Gegnerdatensatz enthält.

- **Scriptauflösung:** `$81:B1A3` nimmt bei gesetztem Konfigurationskennzeichen (`$11:29`) den Pointer und Bank aus `$11:24/$11:26`; andernfalls setzt es den Standardpointer `$85:EF20`. Danach ruft es den Scriptrunner `$81:FAC9` auf.
- **Battlerauflösung:** `$81:B1C9` beginnt mit dem Battlerwert in `$7F:F44E` und ruft `$81:C5CF` zum Auflösen des Actorrecords. Ist der Wert am Actorrecordoffset `$4A` ungleich null, wird er als relativer Scriptoffset in Y behalten. Der Wert am Recordoffset `$50` wird separat als Charakter-/Actor-ID an `$81:FCE2` übergeben; dieser Helper löst damit die Basisadresse eines `$96`-Charakterspritesatzes auf. Danach addiert `$81:FAC9` den Offset aus Y zu dieser Basis, setzt den Scriptcursor samt Bank `$96` und startet `$85:B452`. Wenn Offset `$4A` null ist, setzt der Aufrufer Basis 0 und Y auf `$EF20`; derselbe relative Runner ergibt dann den Default `$85:EF20` in Bank `$85`. Dieser Resolver ist ein allgemeiner Battler-Script-Einstieg; die konkrete Recordpayload der Gegner liegt dem öffentlichen Decomp-Checkout nicht bei.
- **VM-Leseschritt:** `$85:B452` liest Opcodebytes über den 24-Bit-Cursor im Direct Page bei `$BB` plus Bank `$BD`. Der Opcode wird verdoppelt und als Index in die Handlerpointertabelle ab `$85:B483` verwendet. Opcode `$00` beendet mit Resultat 0; Opcode `$4F` beendet mit Resultat `$FF`. Der VM-Lauf hat in dieser C-Ausführung ein internes Budget von 4096 Iterationen; bei Überschreitung wird der Pfad als Ausführungs-Handoff gemeldet. Das ist eine Sicherheits-/Modellgrenze der rekonstruierten Routine und keine belegte Spielgrenze für Gegneraktionen.
- **Script zu Actiondispatcher:** Opcode `$01` (`DISPATCH_ACTION`) speichert den Scriptkontext, ruft `$81:A832` auf und löscht nach erfolgreicher Rückkehr den Action-Work-Bereich, bevor der gespeicherte Scriptkontext wiederhergestellt wird. Unteroperationen können wegen noch nicht modellierter Child-Routinen an einen Handoff zurückgeben.
- **Action-Auswahl:** `$81:A832` ermittelt die Zielmaske, schreibt sie in die Actionanforderung und liest anschließend den Actiontyp aus `WRAM_BATTLE_ACTION_WORK + 6`. Es maskiert den Typ mit `$1F`, verdoppelt ihn und indiziert die 32-Wort-Tabelle bei `$81:A867`. Im rekonstruierten Handlerdispatch verweisen Typen `$08` und `$18` auf `$81:AC72` (Action07); weitere Tabellenziele umfassen Angriff, Spell, Item, Defense, IP, Capsule und Wait. Ein Statusbit kann den Actioncall vorher überspringen.
- **Scriptaktionen sind nicht gleich Gegner-KI:** Der VM stellt zusätzlich Kontrollfluss, Zufallsbranch, Werte-/Statoperationen, Recordbytes, Partyflags, Spellaktionen, Nachrichten, Effekte und Summon-Enemy bereit. Damit lassen sich Bedingungen und Scriptwirkungen aus dem Interpreter beschreiben. Ohne die tatsächlichen ROM-/gamedata-Scriptbytes lässt sich aber nicht belegen, welche Sequenz ein bestimmter Gegner benutzt oder wie oft ein Gegner eine Aktion auswählt.

**Sicher bestätigt aus gepinntem Quelltext:** Scriptpointerfallback, Battler-Recordauflösung, Opcodefetch-/Tablelookup, `DISPATCH_ACTION`-Callkette und Actiontypmaskierung/Tabellenindex.  
**Nicht bestätigt:** konkrete Enemy-Action-Scripts, ihre ROM-Operandbytes, Gegnerwahlgewichte/Verzweigungen, der vollständige Callpfad bis zum Spielzustand und Verhalten im Original zur Laufzeit.

**Fundstellen am Decomp-Pin `91041650eadc44c80801a24eca026ecf43689590`:** `src/battle/battle_action_script.c` (`$81:B1A3`, `$81:B1C9`); `src/battle/battle_script.c` (`$85:B452`, Opcodehandler, `$01` bei `$85:B53D`); `src/battle/battle_action_dispatch.c` (`$81:A832`, `$81:A867`).


**Feldtrennung am Battlerrecord (präzisiert):** Offset $4A ist nicht der Spriteindex und Offset $50 nicht unmittelbar der Scriptpointer. Der Ablauf lautet: battler index → $81:C5CF resolved WRAM variable base → Feld $4A als relativer Scriptoffset → Feld $50 als Actor-/Charakter-ID → $81:FCE2 löst die $96-Recordbasis → $81:FAC9 bildet Basis + Scriptoffset und startet die VM. Nulloffset wechselt auf $85:EF20. Welche Actor-ID/Scriptoffsetkombination jeder Gegnerdatensatz enthält, bleibt ROM-/gamedata-abhängig.

**Fundstellen:** battle_action_script.c ($81:B1C9), battle_character.c ($81:FCE2), battle_relative_script.c ($81:FAC9), battle_script.c ($85:B452).

### Zugqueue bis zum Enemy-Battler-Script

Der Aufruferpfad verbindet Gegnerturns mit dem zuvor dokumentierten Battler-Scriptresolver:

1. `$81:C254` (`Lufia2BattleQueueEnemyTurns`) scannt die sechs Enemy-Recordpointerplätze. Ein vorhandener Enemyrecord ohne No-Turn-Status bekommt einen Turnqueue-Eintrag.
2. Der Actorbyte wird als `$80 | (1 << slot)` gebildet: Bit 7 markiert die Gegnerseite, die übrigen Bits wählen den Slot. Die Turnpriorität wird aus Base-Priority und Bonus zusammengesetzt, danach über den Kampf-RNG variiert. Der Eintrag ist drei Bytes breit: Actorbyte plus 16-Bit-Priorität; Insert sortiert nach diesem Prioritywert in die Queue.
3. `$81:890A` (`Lufia2BattleExecuteTurns`) liest diese Einträge bis zum Nullterminator. Ein `$FF`-Actorbyte wird übersprungen; sonst wird der Turnrecord geladen und `$81:A79A` (`Lufia2BattlePrepareAction`) aufgerufen.
4. `$81:A79A` setzt den aktuellen Actor in `$7F:F44E`. Bei gesetztem Vorzeichenbit führt der Enemy-Arm über `$85:CDD0` (`Lufia2BattleLoadActionRecord`) und danach `$81:B1C9` in den Battler-Scriptresolver. Der Nicht-Enemy-Fall für Partyturns und der Sonderpfad für Actorbyte `$10` gehen getrennt weiter.
5. `$81:B1C9` löst daraus Recordfeld `$4A` und Actor-ID `$50` auf, wie oben beschrieben. Damit ist der Ablauf **Enemy-Slot → Turnqueue → Actorbyte → Battle action record → Battler Script** quellseitig verbunden.

**Abgrenzung:** Queue-Reihenfolge und Dispatch erklären, wann der Enemy-Scriptpfad aufgerufen wird, aber nicht die Enemy-AI-Wahl. Gewichtungen, konkrete Actionrecords, Scriptoffsets und Aktionssequenzen liegen als ROM-/gamedata-Payload außerhalb dieses Checkout-Belegs. Die Schwellenbedeutung und Bindung der 16-Bit-Priority für Gleichstände ist aus den hier verfolgten Helfern allein nicht weiter interpretiert.

**Fundstellen am Decomp-Pin:** `battle_turn_order.c` (`$81:C254`, Queue-Insertion), `battle_turn_queue.c` (3-Byte-Einfügen), `battle_actions.c` (`$81:890A`, `$81:A79A`, Enemy-/Party-/Capsule-Actionroute), `battle_action_work.c` (`$85:CDD0`, `$85:CDFA`), `battle_action_script.c` (`$81:B1C9`).
### Actorbyte zum Actionrecord: Pointerauflösung

Der Enemy-Arm von `Lufia2BattlePrepareAction` ruft `$85:CDD0` auf, bevor er `$81:B1C9` startet. Der Actionrecordloader ruft `$85:CCCE` zum Leeren des Actionwork auf und danach `$85:CDFA` mit dem Actorbyte.

- `$85:CDFA` speichert das Actorbyte in Scratch und testet Bit 7. Ist Bit 7 gesetzt, wird der Seitenoffset auf 6 gesetzt; sonst bleibt er 0.
- Eine Schleife schiebt den Actorbyte nach rechts, bis das erste gesetzte Bit in Carry erscheint; der Schleifenzähler zählt dessen Position. Diese Position plus Seitenoffset ergibt den Index.
- Der Index wird verdoppelt und liest einen 16-Bit-Pointer aus der Tabelle bei `$85:9EEC`. `$85:CDD0` kopiert anschließend 12 Bytes von `$7F:0000 + X` in den Zielrecord, dessen 24-Bit-Adresse im Direct-Page-Pointer `$B8` steht.
- Damit ist der geometrische Auswahlalgorithmus codeverifiziert: Actorbit → Seitenoffset → Index → Pointertabelle → 12-Byte-Recordtransfer. Die Werte der Pointertabelle und die semantischen Namen der zwölf Recordquellen sind aus diesem Quellstand nicht sicher ableitbar.

**Grenze:** Der Pointerindex wird aus der Actorbitmaske bestimmt; daraus folgt nicht, dass die daraus gelesenen 12 Bytes den vollständigen Gegner-AI-Zustand enthalten. Sie sind der Actionrecord, den dieser Dispatcher lädt, bevor er den Battler-Scriptresolver aufruft. Die Beziehungen zu Scriptoffset, Gegnerverhalten und Actionparametern bleiben payloadabhängig.

**Fundstellen:** `battle_actions.c` (`$81:A79A` Enemy-Arm), `battle_action_work.c` (`$85:CDD0`, `$85:CDFA`), `battle_action_script.c` (`$81:B1C9`), `battle_turn_order.c` (`$81:C254`); Decomp-Pin `91041650eadc44c80801a24eca026ecf43689590`.
### Datenherkunft der Pointertabelle `$85:9EEC`

Die Pointertabelle selbst ist nicht im gepflegten USA-Programmlisting enthalten. Das lässt sich von der Datenlayoutmetadatei des gepinnten Recompilers unterscheiden:

- LoROM-Abbildung `$85:9EEC` → Imageoffset `0x029EEC`.
- Im `kGameDataRuns`-Layout liegt dieser Offset in Run 986 (Typ 6, `tables.dat`), Runstart `0x029E03`, relative Position `0xE9`, Runlänge 2302 Bytes.
- `kGameDataRuns` trägt nur Runlängen und Datentypen; es enthält die Pointerbytes nicht. Der öffentliche Checkout hat kein vollständiges `tables.dat` und im aktuellen Workspace liegt keine ROMdatei.

**Folge:** Die Auswahlroutine und der Ablageort ihrer Mappingtabelle sind bestätigt. Konkrete 12 Pointerwerte und die pro Slot ausgewählten 12-Byte-Records können hier nicht ausgelesen werden. Das ist eine Datenpayload-Lücke, keine offene C-Dispatchroutine.

**Fundstellen:** gepinnter Recompiler `src/lufia2_game_data_layout.h` (`kGameDataRuns`); [Datenrun- und Adressmapping](../SOURCE-CHECKOUT.md); Decomp `src/battle/battle_action_work.c` (`$85:CDFA`).
### Turnpriorität: Spread, Randomisierung und Queueordnung

Die vorigen Hinweise lassen sich für den gepinnten C-Code genauer ausdrücken:

- Ausgangswert `P` ist die 16-Bit-Summe aus Battler-Base-Priority und Priority-Bonus. Der Turnorder-Caller setzt Spread `S = 13`.
- `$85:DD19` berechnet den 24-Bit-Wert `P × 13`. Aus dessen höchstem Byte `H` erzeugt der Code den Bytebereich `R`: `R = 1`, wenn `H = 0`, sonst `R = H + 2` (weil auf `H + 1` ein Carry-abhängiges Eins addiert wird). Bei 16-Bit-P liegt H im Bereich 0–12, R also 1–14.
- `$85:DCEA` bildet eine 16-Bit-Zufallsfraktion aus drei skalierten RNG-Bytes (7 + 7 + 2 Bits) und liefert für den Bereich R den Wert `floor(R × fraction / 65536)`. `$85:DD19` ruft diesen Helper zweimal auf und summiert die Werte `U + V`; damit werden pro Enemyturn sechs Randomtable-Bytes verbraucht.
- Finalpriorität ist `P - R + U + V`, mit saturierender Begrenzung auf 0 bis `0xFFFF`. Bei Unterlauf wird 0 gesetzt, sofern der anschließende Summand den Unterlauf nicht aufhebt; bei Überlauf wird `0xFFFF` gesetzt.
- `$85:937D` vergleicht beim Einfügen die vorhandene 16-Bit-Priorität gegen die neue. Ist vorhandene Priorität `>=` neue Priorität, läuft der Scan weiter. Daraus folgt: Queue liest absteigend (größere Werte zuerst); bei Gleichstand kommt der neue Eintrag hinter bereits vorhandene gleiche Werte.

**Was das genau liefert:** eine deterministische Arithmetik auf der jeweils aktuellen RNG-Bytefolge. Es beweist weder, dass ein bestimmter Gegner zuerst handelt, noch die Häufigkeit konkreter Turnorders ohne Anfangsqueue, RNG-Zustand und Actordaten.

**Fundstellen:** `battle_turn_order.c` (`BattleStageRandomizedTurnPriority`, `$81:C254`), `battle_turn_priority.c` (`$85:DD19`), `battle_script.c` (`$85:DCEA`), `system/random.c` (`$80:8299`), `battle_turn_queue.c` (`$85:9337` insertion). Decomp-Pin `91041650eadc44c80801a24eca026ecf43689590`.
### Battle-Script-Operanddecoder: Immediate und Variablen

Der VM-Reader verwendet einen separaten 24-Bit-Scriptcursor: Low-Word in Direct Page `$BB`, Bankbyte in `$BD`. Byte-Reads holen genau ein Byte und inkrementieren das 16-Bit-Low-Word; Word-Reads sind little-endian und erhöhen es zweimal. Der Bankbyte wird dabei nicht als dritter Cursorbyte erhöht.

- `BattleScriptValue` liest ein little-endian 16-Bit-Wort. Bit 15 aus = der ganze 16-Bit-Wert wird als Literal zurückgegeben. Bit 15 an = der Wortwert wird als Variablendeskriptor an `BattleScriptRead` übergeben. Danach wird der Scriptcursor um zwei Bytes vorgezogen.
- Im Variablendeskriptor trennt Bit 7 global von lokal; die unteren sieben Bits liefern den Variablenslot. Bits 8–14 haben in den beobachteten Readerpfaden keine Adresswirkung.
- **Global:** Der Slot wird verdoppelt und adressiert einen 16-Bit-Wert ab `$7F:F40E + slot*2`.
- **Lokal:** Der Slot wird auf dieselbe Weise verdoppelt. Der gespeicherte Basepointer ist `$BE` für Battler A oder `$C1` für Battler B; Auswahl aus dem Arbeitszustand `$0A52` (null → A, nichtnull → B). Das resultierende Direct-Page-Offset liegt relativ zu `$0015`. Lesen und Schreiben greifen auf zwei Bytes zu, also 16-Bit-Werte.
- `BattleScriptBases` aktualisiert die beiden Basepointer vor dem Opcodefetch aus den battler ids in `$7F:F44E` und `$7F:F450`. Damit hängt die Bedeutung eines lokalen Slots vom aktuellen Scriptkontextpaar ab.
- Einige Opcodes rufen `BattleScriptRead` direkt mit einem Byteoperand auf. Für diese direkte Form dient Bit 7 als global/lokal-Selektor ohne das vorgeschaltete 16-Bit-Literal/Variablen-Markerformat aus `BattleScriptValue`.

**Belegstatus:** Codepfade, Bitprüfungen, Adressrechnung, Zugriffbreite und Cursorverbrauch sind aus dem gepinnten Interpreter nachvollzogen. Konkrete Variablenslotnamen, Nutzungswerte und Gegner-Scriptoperanden bleiben mangels tables.dat-/Scriptpayload unbekannt.

**Fundstellen:** `battle_script.c` (`BattleScriptByte`, `BattleScriptWord`, `BattleScriptValue`, `BattleScriptRead`, `BattleScriptWrite`, `BattleScriptLocal`, `BattleScriptBases`); Decomp-Pin `91041650eadc44c80801a24eca026ecf43689590`.

## Weltkarten-Gruppen-ID bis zum generierten Gegnervektor

Der gemeinsame Übergang lässt die Eingabegrenze der Weltkarte und den Battle-Generator getrennt nachvollziehen:

1. Die Weltkarte schreibt den ausgewählten Stil nach $7F:F8A0 und die Gruppen-/Ressourcen-ID nach $7F:F8A4. RunWorldEncounter setzt die Quelle $7F:F8A3 auf 1. Bei normaler Regionsauswahl und Sonderbegegnung geht die so gewählte Gruppen-ID an denselben Feld-Battle-Loader.
2. Lufia2BattleLoadEncounter ($81:81E6) sieht Quelle 1–254, ruft $81:839F mit A=Resource und X=0 auf und liest danach den normalen Encounterrecord mit Index 0 aus $7F:F756. Quelle $FF wäre stattdessen der getrennte Sonderrecordpfad.
3. Lufia2BattleGenerateEncounterRecord berechnet aus dem Gruppenindex den Tabellenoffset 8×Index und liest acht Bytes als vier 16-Bit-Werte aus dem Codebereich ab $97:BE93. Diese acht Bytes bilden die Eingabe für den Kandidatenpfad; ihre konkreten Recordbedeutungen sind ohne Payload nicht benannt.
4. Der Kandidatenpfad mischt die acht Bytes durch 36 benachbarte Bytepaar-Swaps. Danach übernimmt er bis zu drei nicht-$FF-Werte in die Arbeitsliste; eine Deduplizierung ist in dieser Schleife nicht sichtbar. Ein Sonderzweig prüft die ersten Bytes und kann die übliche Zusammensetzung überspringen; sein fachlicher Zweck bleibt ohne Datensatzdaten offen.
5. Der Generator zählt aktive IDs in den vier Menü-Partypositionen und verwendet diesen Count als Index in die Tabelle ab $85:9EA1. Aus deren Byte T zieht er RandomScale(T) und RandomScale(T-1), addiert die Byteergebnisse und nutzt die Summe als angeforderte Gegneranzahl. Die Tabellenwerte und damit konkrete Anzahlen pro Gruppengröße bleiben unbekannt.
6. Eine initiale Gruppenauswahl und anschließend zufällige Kandidatenindizes erhöhen Gruppenmultiplikatoren. Jedes Addieren lädt Spritebreite über $81:FBC6/$81:FB8E und akzeptiert den Schritt nur, wenn die kumulierte Breite strikt kleiner als 25 bleibt. Abgewiesene Breiten erhöhen weder Gegnerzähler noch Multiplikator; der Schleifenzähler für verbleibende Versuche wird trotzdem reduziert.
7. Gruppenmultiplikatoren werden in die Enemy-ID-Arbeitsliste expanded. Wenn weniger als sechs IDs entstehen, füllt der Code die verbleibenden sechs Ausgabeplätze mit $FF. Die Expansion selbst hat keinen sichtbaren Stopp bei sechs; ob Tabellenwerte und Breitenlimit eine größere Anzahl ausschließen, ist ohne Payload offen. Bei mehr als einem Enemy führt ShuffleEncounterEnemies 25 benachbarte Swaps aus, mit Indexbereich 0 bis EnemyCount-2. Danach erzeugt der Flagpfad für die sechs Ausgabeslots einen RandomScale(100)-Vergleich gegen den Wert des Enemy-Helpers $81:FB79 für belegte IDs; leere Slots liefern Carry aus CMP #$FF. Das Byte wird später vom Encounter-Loader über sechs Slots verteilt.
8. StoreGeneratedEncounter serialisiert genau sechs Enemy-Gruppenbytes nach $7F:F756–$7F:F75B und das Slotflagbyte nach $7F:F75C; drei weitere Bytes folgen auf $F75D–$F75F. Der Loader zählt die belegten Gruppenbytes selbst und nutzt das Flagbyte für sechs Slotflags. Die Sechs ist damit eine sichere Loader-/Recordbreite, aber aus der Expansion allein keine bewiesene harte Gegneranzahlgrenze.

**Belegstatus:** Übergabequelle, Recordschrittweite, Arraygrößen, Schleifen-/RNG-Aufrufzahlen, Breitenlimit, Ausgabeadressen und Loaderkette sind am gepinnten Quelltext verfolgt. Es sind keine konkreten Monster-IDs, Encountergruppen, Spawngewichte oder Helper-Bedeutungen daraus abgeleitet. Die tatsächliche USA-Tabellenpayload fehlt; keine ROM- oder Emulatorausführung in diesem Schritt.

**Fundstellen:** src/world/world_scene.c (ChooseSpecialEncounter, ChooseRegionEncounter, RunWorldEncounter); src/battle/battle_encounter_loader.c (Lufia2BattleLoadEncounter, LoadFieldEncounter); src/battle/battle_encounter_generation.c (Lufia2BattleGenerateEncounterRecord, SelectEncounterGroups, CountEncounterEnemies, Lufia2BattleAddEncounterEnemy, ExpandEncounterGroups, ShuffleEncounterEnemies, SelectEncounterFlags, StoreGeneratedEncounter); src/system/random.c; src/system/wram.h.


## Kapselturn: Pointer-, Status- und Scriptroute

Die Capsule-Queue ist getrennt von Party- und Enemy-Scans. BattleFinalizeSetup stellt $7E:0A6C auf den Capsule-Arbeitsrecord $10DF und löscht den Pointer, wenn $0A7F+1 auf 0 überläuft. Lufia2BattleQueueCapsuleTurn ($81:C294) queued nur bei nichtnull Pointer und wenn Statusbyte am Record mit $2C maskiert null ist. Ein aktiver Zug erhält Actorbyte $10 und wird als 3-Byte-Entry über denselben Queueinsert wie Enemyturns eingefügt. Priorität ist Base+Bonus mit derselben Spread-/Randomfraction-Berechnung; zwei Fraction-Aufrufe verbrauchen sechs skalierte RNG-Bytes.

In Lufia2BattlePrepareAction routet Actorbyte $10 in den Capsulearm: Actionrecord laden über $85:CDD0, danach konfigurierten Scriptpfad $81:B1A3. Der Scriptresolver verwendet bei gesetztem Marker Pointer/Bank aus $11:24/$11:26, sonst Default $85:EF20. Das verbindet Kapselturn und Interpreterstart, aber nicht die konkrete per-Kapsel Actionauswahl oder Scriptpayload. Die Semantik der drei Statusbits in Maske $2C bleibt hier unbenannt. Eine separate party-seitige Capsule-Zielposition wird beim Zielrecordbau zunächst als unavailable geschrieben; ein freischaltender späterer Writer muss noch verfolgt werden.

Fundstellen: battle_setup_internal.c (BattleFinalizeSetup); battle_turn_order.c (QueueCapsuleTurn); battle_actions.c (PrepareAction); battle_action_script.c (RunConfiguredScript); battle_turn_priority.c; battle_script.c; battle_targets.c. Quellpfad, kein ROM-/Laufzeittest.

## Party-Zielarray: fünfter Slot bleibt gesperrt

Der Zielrecordbau behandelt fünf Party-Zielrecords ($1BB0, je 4 Byte), obwohl nur vier normale Party-Records befüllt werden. Die fünf Cursorindizes sind im Zielmodus erreichbar; für Index 4 liegt das Unavailable-Byte bei $1BC2. `TargetFinishPartyRecords` schreibt dort $FF nach jedem vollen Aufbau. Die im geprüften `battle_targets.c`-/Target-Cursorpfad auffindbaren Writes setzen diesen Bytewert beim Aufbau (bzw. setzen ihn bei partiellen Rebuilds zunächst auf 0, bevor der Finish-Schritt ihn erneut auf $FF setzt); kein späterer Freischalt-Write auf diese Adresse wurde gefunden. Cursorverfügbarkeit liest genau dieses Byte und überspringt damit den fünften Eintrag.

Das ist kein Beleg, dass der fünfte Eintrag ein Kapselziel ist: Es fehlen ein nachgewiesener Recordpointer/Koordinatenpfad und eine Aktivierung. Bisher belegt ist nur ein fünfter, deaktivierter Slot im Party-Zielarray. Scope der Negativsuche: lokale dekompilierte C-Dateien im Ziel-/Battle-System; indirekte Writes durch nicht erschlossene native Pfade oder ROM-Payload sind damit nicht ausgeschlossen. Kein Laufzeittest.

Fundstellen: `src/system/wram.h` (Party-Zielbasis $1BB0, count 5; Enemy-Zielbasis $1BC8); `src/battle/battle_targets.c` (`TARGET_CAPSULE_UNAVAILABLE`, `TargetBuildPartyRecords`, `TargetFinishPartyRecords`, `TargetCursorAvailable`, `TargetStepCursor`); `src/battle/battle_target_helpers.c` (Party-Cursor).

## Target-Auswahl: Modus, Seitenwechsel und publizierte Maske

Der Eingabeparameter wird in `TARGET_DP_MODE` gesichert. Bit 7 setzt beim Start die Zielseite (Party=0, Gegner=$80); andernfalls beginnt der Cursor bei Party-Slot 0. Für Gegnerseite sucht `TargetFindFirstEnemy` den ersten verfügbaren Eintrag im Suchbereich, dessen fünfter Slot als ursprünglicher Fallback behandelt wird. Horizontale Bewegung läuft auf der aktiven Seite zyklisch bis zu einem verfügbaren Record; vertikale Bewegung nutzt für Party die ROM-Nachbartabellen und wechselt am Rand zwischen Party und Gegner.

Die unteren zwei Modusbits steuern die Bestätigung: Wert 2 wählt nur den Cursorrecord und publiziert die Seite; Wert 3 markiert Partyrecords und beendet, wenn die Summe der vier Selected-Bytes bei Offsets 0,4,8,12 den Prüfwert $FE erreicht; andere Werte nutzen Markieren/erneutes Bestätigen, um eine Auswahl abzuschließen. Select-all invertiert den Selected-Wert aller Records auf der Cursorseite. Beim Publizieren wird je Slot nur ein verfügbarer und markierter Record in die Maske übernommen; Party läuft über fünf Slots, Gegner über sechs. Der fünfte Party-Slot bleibt wegen seines $FF-Unavailable-Bytes ausgeschlossen. Die fünf Partybits werden über die Recordreihenfolge aufgebaut; die speziellen Modus-3-Schleife umfasst dagegen nur vier reguläre Parteislots.

Belegt ist damit die Auswahl-VM samt Seiten-/Moduslogik und Slotmaskenbildung. Daraus allein folgen weder die semantischen Namen aller Moduswerte noch die Bedeutung des deaktivierten fünften Slots. Es wurden keine ROM-Payloads oder Laufzeitbeobachtungen hinzugezogen.

Fundstellen: `src/battle/battle_targets.c` (`TargetSelectInputAction`, `TargetAcceptLone`, `TargetAcceptParty`, `TargetAcceptMarked`, `TargetPublishSelectionMask`, `TargetSwitchToEnemies`, `TargetSwitchToParty`); `src/system/wram.h` (Party count 5, enemy target base).

## Targetmasken-Resolver nach der UI-Auswahl

`Lufia2BattleResolveTargetMask` bildet zuerst eine Active-Maske aus Battlerrecords, die einen Recordpointer besitzen und deren Statusbit 2 nicht gesetzt ist. PartyActiveMask verarbeitet vier reguläre Partyrecords; EnemyActiveMask verarbeitet sechs Enemyrecords und kennzeichnet die Gegnerseite im Bit 7. Liegt in der angeforderten Maske mindestens ein aktives Zielbit vor, wird die Request-Maske mit ActiveMask geschnitten und direkt zurückgegeben.

Wenn kein angefordertes Low-7-Bit aktiv ist, übernimmt der Resolver die Side-Kennung aus Request-Bit 7, erzeugt erneut die Active-Maske für genau diese Seite und wählt daraus zufällig ein aktives Ziel: `RandomScale(6)` liefert den Index für die ROM-Bit-Tabelle ab $96:FFEC; solange das gezogene Bit nicht in ActiveMask vorkommt, wird erneut gezogen. Der Rückgabewert verbindet das gewählte Slotbit mit der Side-Kennung. Ist für die Seite kein aktives Low-7-Bit vorhanden oder wird die 65.536er Schleifengrenze erreicht, wird an den nativen Restpfad übergeben.

Das erklärt den Fallback bei ungültiger/leer gewordener Zielmaske, nicht die Herkunft aller ursprünglichen Requestmasken oder die konkreten Tabellenbytes. Der Resolver ist aus dem gepinnten C-Code verfolgt; die ROM-Tabelle wurde in diesem Schritt nicht gelesen und kein Laufzeittest ausgeführt.

Fundstellen: `src/battle/battle_target_resolution.c` (`Lufia2BattleResolveTargetMask`, ROM_TARGET_BITS); `src/battle/battle_util.c` (`Lufia2BattleActiveMask`, `TargetIndex`); `src/battle/battle_script.c` (`BattleActiveMaskBody`); `src/system/wram.h` (Party-/Enemyrecord arrays).

## Actorcode und 12-Byte-Turnrecord: Auswahl und Grenzen

Party-/Enemy-Turn-Actorcodes sind keine direkten Recordpointer. `Lufia2BattleActionRecordPointer` sichert den Code, verwendet Bit 7 als Enemy-Side-Kennung und sucht das niedrigste gesetzte Bit in den unteren sechs Bits. Der Capsule-Actor $10 läuft in `ActionRoute` durch einen eigenen Zweig zu `$81:B1A3` und wird nicht mit diesem Side-/Slotmaskenpfad gleichgesetzt. Das ergibt den Slotindex 0–5; für Enemycodes wird ein Side-Offset von 6 hinzuaddiert. Der daraus berechnete Index liest einen 16-Bit-Eintrag aus der Pointertabelle ab $85:9EEC. Ein Nullmaskenpfad ist im Quellcode nicht durch einen expliziten Fehlerwert ersetzt; seine Schleife bleibt an den folgenden Kontrollfluss gebunden.

`Lufia2BattleLoadActionRecord` ruft vor der Kopie $85:CCCE und danach den Pointerresolver auf. Anschließend kopiert es genau 12 Bytes aus $7F:0000+X an die durch Direct-Page-$B8 bezeichnete Zieladresse. Der separate Enemy-action-work-Bereich bei $7F:F5A6 umfasst 72 Bytes, also sechs 12-Byte-Slots. Wenn Battle-Enemies räumlich neu geordnet werden, permutiert der Code diese sechs Records synchron zu den Battlerrecords und remappt target-coded bytes in den sechs Actionslots sowie in zugehörigen Party-/Queue-Arbeitsfeldern.

Damit sind Actorcode-Indexierung, Pointertabellenzugriff, Kopierlänge und enemy reorder/remap belegt. Die konkreten $85:9EEC-Pointerwerte, der vollständige 12-Byte-Feldvertrag und die Bedeutungen der sechs Actionrecord-Payloads wurden ohne ROM-/gamedata-Bytes nicht identifiziert. Ein erfolgreicher Quellpfad belegt nicht, welche spezifische Aktion ein konkreter Gegner im Spiel ausführt.

Fundstellen: `src/battle/battle_action_work.c` (`Lufia2BattleActionRecordPointer`, `Lufia2BattleLoadActionRecord`, 12-Byte-Copy); `src/battle/battle_followup.c` (`ENEMY_ACTIONS`, `ReorderEnemyActions`, `RemapEnemyActions`); `src/battle/battle_actions.c` (`ActionRoute`); `src/system/wram.h` (Enemy action area $7F:F5A6, 72 bytes).

## Prüfbasis für die Enemy-Pointertabelle

Die Quellauflistung `recomp/program/usa.asm` enthält den Zugriff auf $85:9EEC, aber sie ist keine vollständige ROM-Dump-/Datenrepräsentation. Der lokale Listingbereich bei `org $859E37` enthält nur 10 Bytes bis $85:9E40; der nächste Bereich beginnt erst bei `org $859F03`. Damit liegt $85:9EEC im nicht gelisteten Zwischenraum. `scripts/program_listing.py` beschreibt und implementiert, dass nur Programmcode in das Bild geschrieben und Grafik, Text, Karten und Audio auf null gesetzt werden; der erzeugte Datenbestand ist ausdrücklich nicht spielfähig. Im aktuellen Workspace wurde keine .sfc/.smc-Datei gefunden. Damit sind die Adresse und der Zugriffspfad auf die Pointertabelle belegt, ihre tatsächlichen Tabellenbytes und die konkrete Payload nicht.

Fundstellen: `recomp/program/usa.asm` (Tabellenzugriffe an den Listing-Zeilen 24309 und 74097); `scripts/program_listing.py` (Modulbeschreibung und Zero-Fill-Verhalten); Workspace-Suche nach .sfc/.smc am 2026-12-29.


## Übergabe zwischen Feldkontakt, Feldkampf und Weltkartenkampf

### Gemeinsame Übergabebytes und Grenzen der Benennung

Der rekonstruierte Übergabeblock liegt bei Long-WRAM $7F:F8A0–$7F:F8A5 (in den Quelldateien als $7FF8A0–$7FF8A5 adressiert). Die Bezeichner sind kontextabhängig: $A2 und $A3 werden nicht durchgehend als derselbe Zustand benutzt. Die sicheren Aussagen sind Schreib-/Lesepfade, nicht eine spielweite Bedeutung pro Byte.

- Beim Feldactor-Kontakt schreibt field_actor_contact.c die berechnete Kontaktklasse nach $7FF8A2, den Direct-Page-Actorindex nach $7FF8A3 und Actor-ID - $50 nach $7FF8A4; danach ruft der Pfad $83:83EB auf.
- Beim Spieler-Native-Service $83:83E0 setzt Lufia2FieldEncounterHandoff $7FF8A3 ausdrücklich auf $FF und ruft anschließend $83:83EB.
- Der Encounter-Loader liest $7FF8A0 als Battle-Style/Background-ID, $7FF8A3 als Battle-Source und $7FF8A4 als Battle-Resource. Das zeigt, dass derselbe Übergabeblock nach einem anderen Setup als Kampfparameter gelesen wird.
- Im Weltkartenpfad sind $7FF8A0, $7FF8A2 und $7FF8A3 als Encounter-Kind, Ergebnis und Aktivierungsbyte verwendet. Diese Weltkartenbezeichner dürfen nicht ohne weiteren Beleg auf den Feldkampf-Loader übertragen werden.

### Feldkampf-Sequenz

$83:83EB (Lufia2FieldBattleTransition) wartet zunächst, bis der Field-Column-Upload-Zähler null ist. Dann ruft sie $80:93FE, $83:8E66 (FieldRedrawAllLayers) und $83:845B in dieser Reihenfolge auf. $83:845B sichert CPU-Zustand, ruft die visuelle Übergangsroutine $84:8BC7, prüft ein Bit in $7E:09A9, setzt Direct-Page $6A auf null und ruft den Battle-Kern $81:8821. Danach wird der Feldzustand abhängig von den Übergabebytes und Postbattle-Flags wieder aufgenommen.

Nach dem Battle-Kern prüft $83:83EB das Ergebnis. Bei Ergebnis 1 und Feldmap-ID $F0 oder $F1 geht der Pfad nach $84:8B9C; bei Ergebnis 1 auf anderen Maps übergibt er an $83:ACEF. Im übrigen Rückkehrpfad setzt er Mosaic-/Fade-Zustand, wartet auf Fade-Abschluss, ruft $83:B8BF nur bei Battle-Source ungleich $FF auf und kehrt schließlich über $80:E722 zurück. Das belegt konkrete Abzweige, aber nicht die fachliche Bedeutung aller Ergebniswerte oder Postbattle-Bits.

ResumeFieldAfterBattle unterscheidet in $83:845B Battle-Source $FF von Nicht-$FF. Beim Nicht-$FF-Pfad werden Type/Value weiter ausgewertet; Type 1 löst $80:93FE aus, danach folgen $80:BF92 und abhängig von Type $8E:BAE7 oder $8E:BB17. Beim $FF-Pfad werden mehrere Bits in $7E:079D abhängig von Type/Flags getestet. Beide Varianten löschen anschließend den Reload-Request $05B3 und rufen $83:85DC.

### Encounter-Loader: drei Source-Klassen

Lufia2BattleLoadEncounter ($81:81E6) löscht zuerst Enemy-Spriteslots über $85:DE8E, kopiert $7FF8A0 in den Battle-Background-Slot und klassifiziert $7FF8A3:

1. Source 0: lädt $7FF8A4 als Ressource und führt den Feld-Encounter-Lader aus.
2. Source ungleich 0: erhöht den 8-Bit-Wert. Bei Source $FF läuft das Byte auf 0 über und verzweigt zum Special-Encounter-Lader. Bei anderen Nichtnullwerten lädt der Pfad die Ressource, ruft $81:839F auf, setzt A auf null und führt anschließend ebenfalls den Feld-Encounter-Lader aus.

Damit ist $FF in dieser Routine ein eigener Sentinelpfad, nicht bloß ein weiterer regulärer Sourcewert. Die Routine legt noch nicht fest, welche konkreten Gegner oder Actor-Records zu einem Resourcewert gehören; dafür fehlen je nach Bereich die Datensatzpayloads.

### Weltkarten-Encounter als eigener Caller

Lufia2WorldMapCheckEncounter ($86:9C71) prüft zunächst die Begegnungschance, wählt bei gesetztem Special-Encounter-Zustand eine Spezialgruppe, sonst eine Regionsgruppe, und ruft danach RunWorldEncounter. Dieser Caller setzt das Weltkarten-Aktivierungsbyte $7FF8A3 auf 1, setzt $7FF8A1 auf $FF, animiert den Übergang ab $86:9DD6 und ruft anschließend direkt den Battle-Kern $81:8821 auf. Ergebnis 1 übergibt an den gemeinsamen Field-Session-Einstieg $83:ACEF; bei anderem Ergebnis stellt der Caller die gespeicherte Spielerpose und Weltkartenposition wieder her.

Der direkte Weltkarten-Caller belegt, dass nicht jeder Kampf über $83:83EB laufen muss. Beide Wege verwenden den Battle-Kern, haben aber unterschiedliche Vorbereitungs- und Rückkehrketten. Die vollständige Encounter-/Gruppenwahl steht in research/world-map-and-encounters.md; hier werden keine nicht gelesenen Tabellenwerte behauptet.

### Belegstatus und offene Pfade

Diese Zuordnung wurde statisch aus den gepinnten C-Rekonstruktionen verfolgt: field/encounter.c, field/field_battle_transition.c, field/field_actor_contact.c, battle/battle_encounter_loader.c, actor/player_controller.c und world/world_scene.c. Sie nutzt die Pins in SOURCE-CHECKOUT.md; keine ROM-Binärdatei wurde für diesen Schritt ausgeführt und es gab keinen Originalspiel-Laufzeittest. Noch offen sind die vollständige Semantik der Battle-Resultwerte, alle Schreiber für $7FF8A1–$7FF8A5, die Ressourcentabellen und die indirekten Event-Caller.


## Battle-Resultatbyte: Schreiber, Leser und Exitfolgen

Das Byte WRAM_FIELD_BATTLE_RESULT liegt bei $7FF8A2 und wird im Kampf nicht nur für eine Feldrückkehrbezeichnung verwendet. Die Callers setzen und lesen es als Kontrollzustand für den Hauptloop und den Exit. Die Quellpfade tragen sicher folgende Werte ein:

- Lufia2BattleCheckOutcome bei $85:93B7 startet zwei Gruppenmarker im Direct Page mit $FF. Es scannt vier Partyrecordpointer und sechs Enemyrecordpointer; ein vorhandener Record ohne Down-Bit $04 setzt den Marker seiner Gruppe auf null. Sind beide Marker null, bleiben auf beiden Seiten noch lebende Records und die Routine kehrt ohne beendeten Kampf zurück. Wenn ein Marker gesetzt bleibt, hat die entsprechende Seite keinen solchen lebenden Record. Der Zweig prüft zuerst den Enemy-Marker: ist er gesetzt, schreibt er Resultat 0. Andernfalls schreibt ein gesetzter Party-Marker Resultat 1 und löscht danach Party-Status. Bei gleichzeitig gesetzten Markern fällt der Code wegen dieser Reihenfolge in den Resultat-0-Zweig. Ob dieser Gleichzeitigkeitspfad im Spiel erreichbar ist, bleibt ungeprüft.
- Lufia2BattleRunActionPresentation ($81:B08A) und Lufia2BattleCollectiveAction ($81:AB94) schreiben jeweils den Wert 2 vor einer Resultnachricht und einer Warte-/Präsentationsfolge. Das ist ein weiterer Grund, das Byte nicht als boolesches Feld zu lesen.
- Ein Setupzweig in battle_frame_setup.c und BattleLeave in battle_commands.c schreiben 0. Die ersten beiden Bytes setzen/initialisieren die Schleifensteuerung; BattleLeave setzt nach dem Leeren von Actor-Slots das Resultat zurück.
- Lufia2BattleFinishMainLoop prüft nur, ob das Byte null ist. Bei null ruft es Ergebnisaufbereitung und anschließend $81:D9E1 (BattleResults) auf. Bei einem Nichtnullwert überspringt es diesen Ergebnisfensterpfad.
- Battle-Fade-Auswahl behandelt Resultat 1 besonders: bei Source mit gesetztem Vorzeichen folgt der Spezialfade, außer Resourcewert ist 11 oder 37. Andere Werte führen zum regulären Fade.
- Der Feldübergang prüft ebenfalls explizit nur auf Resultat 1, und nur dort werden Map-ID $F0/$F1 und der Session-Neustartpfad ausgewertet. Das Weltkarten-Encounter kehrt bei Resultat ungleich 1 zur gespeicherten Pose/Position zurück, während Resultat 1 in den Sessionpfad $83:ACEF übergeht.

Daraus sind Kontrollflussbeobachtungen, keine vollständigen Spielsemantiken. Besonders Wert 2 ist als Resultnachrichten-/Loop-Exit-Zustand belegt, aber seine sichtbare Spielerbedeutung und alle erreichbaren Erzeuger müssen aus Daten und weiteren Callers bestimmt werden. Auch der genaue Zusammenhang zwischen Carry-Rückgaben von $85:93B7, Battle-Control-Flags und Resultatbyte braucht noch eine vollständige Caller-/Laufzeitprüfung.

Fundstellen: battle/battle_outcome.c, battle/battle_action_presentation.c, battle/battle_collective_actions.c, battle/battle_loop_internal.c, battle/battle_lifecycle_internal.c, battle/battle_commands.c, field/field_battle_transition.c und world/world_scene.c. Keine ROM-Payload oder Originalspiel-Laufzeit wurde in diesem Schritt verwendet.


## Vollständige Post-Loop-Reihenfolge bis zur Feldrückkehr

Der Battle-Entry bei $81:8821 folgt im Quellcode dieser Kette: BattleBeginSession → Setup $81:8000 → Mainloop $81:886F → BattleFinishSession. Der Mainloop läuft Frame-Upkeep, gegebenenfalls Party-/Capsule-/Enemyaktionen, Tilemap-Cleanup und prüft dann den Ergebnisbyte.

1. Wenn BattleFinishMainLoop Resultatbyte 0 liest, ruft es $85:E7BC, setzt A auf 29 und ruft $81:D9E1 (BattleResults). Dort werden abhängig von $0B51&$03 optionale 24-Bit-EXP-/Goldskalierungen angewendet, Meldungen und ein möglicher Itemreward verarbeitet, vorhandene nicht kampfunfähige Partyrecords erhalten jeweils den gespeicherten EXP-Wert, das Capsule-Record wird separat behandelt und Gold wird addiert. Danach wird der kumulative Kampfzähler aus $7FF8A5 hinzugefügt, sofern die 8-Bit-Addition keinen Carry erzeugt. Diese Resultatfolge ist im Detail auch im Abschnitt Ergebnisphase dieses Berichts beschrieben.
2. Bei jedem Nichtnullresultatbyte überspringt BattleFinishMainLoop diesen Resultat-/Rewardcall. Daraus allein folgt nicht, ob der betreffende Ausgang Flucht, Niederlage, Skriptereignis oder ein anderer Sonderfall ist.
3. Beide Pfade kehren aus dem Mainloop zurück in BattleFinishSession. Diese Routine stellt den gespeicherten Stack wieder her, ruft $85:EDBB und $85:EEA1 als Post-Loop-Schritte auf, führt $81:876B (BattleExit) aus und beendet danach den Battle-Sessionkontext: Scriptkontext nullen und gesicherte Register/Status/DB wiederherstellen.
4. Der äußere Feld-Caller $83:845B nimmt anschließend den Feldpfad wieder auf. Er verzweigt anhand Battle-Source und Type/Value/Flags, löscht den Reload-Request $05B3 und ruft $83:85DC. Der Weltkarten-Caller besitzt eigene Pose-/Positionswiederherstellung und nutzt den Resultatwert 1 für den Übergang nach $83:ACEF.

Damit sind die Call-Reihenfolge und die am Code sichtbaren Gates bestimmt. Nicht geklärt sind noch die vollständige Semantik von Resultat 2 und weiteren nicht-null Werten, alle Zugangswege zu ihnen, sowie ob Sonder-/Scriptkämpfe in allen Maps exakt denselben Reward- und Post-Loop-Pfad erreichen. Die Quelle zeigt keine ROM-Payload; keine Laufzeitprüfung erfolgte.


## Zwei Post-Loop-Routinen: Statusbereinigung und Restbegegnung

Die beiden nach dem Mainloop aufgerufenen Helfer $85:EDBB und $85:EEA1 verändern unterschiedliche Arten von persistentem Zustand.

### $85:EDBB — Statusbits bereinigen

Lufia2BattleRetainPersistentStatuses setzt den Akkumulator auf 16 Bit und lädt $FFFA. Für sieben Charakterplätze führt der Code OpTestBits mit set=0 auf dem Statuswort an $0BBC + $BE × member aus. Der CPU-Helfer implementiert diesen Aufruf als 16-Bit-TRB: er schreibt Statuswort AND NOT $FFFA. Damit bleiben in jedem bearbeiteten Statuswort nur die Maskenbits $0001 und $0004 erhalten; die genaue Spielfunktion dieser beiden Bits ist durch diesen Pfad allein nicht benannt. Danach wird das Byte $10EE vollständig auf null gesetzt. Der Codebeleg beschreibt somit eine selektive Bereinigung der sieben Charakterstatuswörter und eine vollständige Nullung dieses Capsule-Statusbytes. Ob beide übrig gelassenen Charakterbits im Spielzustand persistenten Status oder etwas anderes codieren, bleibt eine separate Record-/ROM-Datenfrage.

### $85:EEA1 — lebende Encountergruppen zurückschreiben

Lufia2BattleStoreRemainingEncounter prüft zuerst den Battle-Source bei $7FF8A3. Bei Source 1 oder $FF wird der Speichervorgang übersprungen; für andere Werte:

1. werden die sechs Enemy-Pointer gescannt;
2. für jeden nichtnullen Enemy-Record ohne Statusbit $04 werden Gruppen-ID und Gruppenflag in Arbeitsbytes gesammelt;
3. nicht belegte Gruppenslots werden auf $FF gesetzt und die Encounterflags in das abschließende Flagbyte geformt;
4. der Resourcewert aus $7FF8A4 wird in den SNES-Multiplikator $4202 geschrieben, $4203 erhält Recordstride 10, und der 16-Bit-Produktwert aus $4216 dient als Offset;
5. sieben Bytes (sechs Gruppenbytes plus Flagbyte) werden an $7FF756 + Resource×10 geschrieben.

Das ist ein konkreter Persistenzpfad für verbleibende Gegnergruppen, aber seine fachliche Reichweite wird durch den Source-Gate eingeschränkt. Die zehn Byte des ganzen Encounterrecords sind hier nicht vollständig erklärt; nur der sieben Byte Schreibbereich dieser Routine ist belegt. Es ist nicht belegt, welche sichtbaren Encountertypen jeweils Source 1/$FF oder die übrigen Werte nutzen.

### Bedeutung für Feld- und Weltkartenrückkehr

Da $85:EEA1 vor BattleExit aufgerufen wird, ist das Encounterrecord-Update Teil der inneren Battle-Session-Abwicklung. Der Feld- oder Weltkarten-Caller führt erst nach Rückkehr aus dem Battle-Entry seine eigene Positions-, Map- und Sessionlogik aus. Somit kann die Begegnungsfortsetzung in Battle-WRAM persistiert werden, während die sichtbare Feldrückkehr separat abläuft. Die Zuordnung zu konkreten Regionen, Maps oder Spielregeln bleibt ohne passende Datensatzpayload offen.

Belege: battle_encounter_state.c (beide Routinen), core/cpu_ops.h (TRB-Implementierung), system/wram.h (Encounterrecord- und Sourceadressen), battle_lifecycle_internal.c ($85:EDBB/$85:EEA1-Aufrufreihenfolge). Statische Quellprüfung auf den dokumentierten Pins; kein ROM- oder Originalspiel-Laufzeittest.


## Battle-Record-Cleanup und gespeicherte Submenu-Auswahl

Der Exit bearbeitet zusätzlich zur Encounterpersistenz noch temporäre Partyrecordbytes und kompakte Submenu-Daten.

- Setup ruft $85:EDF1 (Lufia2BattleLoadSavedSubmenuChoices) auf; Exit ruft $85:EE3E (Lufia2BattleStoreSavedSubmenuChoices) vor $85:EDDB auf. Der persistente Puffer hat 28 Bytes, also vier Bytes pro sieben Charakterpositionen. Die zugehörigen temporären Slots liegen als sieben Byte breite Records mit Stride 7 bei $1363.
- Der Store bildet aus den Differenzen der temporären Bytes bei Offsets 0/1 und 2/3 zwei Nibbles, packt sie in ein Byte und speichert zusätzlich die temporären Bytes bei Offset 0, 2 und 5 in den drei weiteren Bytes des Vierbyte-Records. Damit wird ein 7-Byte-Arbeitsrecord in vier gespeicherte Bytes codiert. Die Quellroutine allein benennt nicht, welche sichtbaren Kommandomenüfelder die einzelnen Offsets darstellen.
- Der Load kopiert die drei gespeicherten Einzelbytes zurück auf temporäre Offsets 0, 2 und 5, addiert die beiden Nibbles aus dem Packbyte zu den jeweiligen Basisbytes und schreibt den daraus gebildeten Wert an Offset 1 und 3. Es schreibt zusätzlich den aktuellen Direct-Page-Wert in 16 Bit nach temporären Offsets 4 und 6. Die Codecoperationen sind damit nicht bloß ein Byte-für-Byte-Kopie.
- $85:EDDB läuft beim Battle-Setup und beim Battle-Exit. Für jeden der vier Battle-Partyrecordpointer, falls nicht null, nullt die Routine 16 Bytes ab Recordoffset $15. Die 16-Byte-Range wird exakt belegt; welche Battle-Recordfelder sie enthält, ist durch diese Routine allein nicht zugeordnet.

Ablauf im regulären Battle: gespeicherte Submenu-Bytes laden → Battleaufbau → bei Exit temporäre Auswahl zurückschreiben → 16 temporäre Bytes je vorhandenem Partyrecord löschen → danach Fade, Anzeige-Cleanup und Sessionende. Das belegt Zustandserhaltung plus temporäre Battle-Recordbereinigung; es identifiziert nicht die UI-Semantik. Quellbelege: battle_encounter_state.c, battle_party_clear.c, battle_setup_internal.c, battle_lifecycle_internal.c und system/wram.h. Keine ROM-/Laufzeitprüfung in diesem Schritt.


## Encounterrecord: Generator, Loader und Restgruppen-Speicher bilden eine bedingte Rundreise

Die Quellpfade verwenden die 10-Byte-Recordtabelle ab $7FF756. Für einen Slotindex i ist der Recordoffset i×10, berechnet über SNES-Multiplikatorregister $4202/$4203/$4216.

- FieldGenerateEncounter ($81:8351) nimmt einen Encounter-Slot 0–31, wählt für normale Maps den Ressourcenindex aus der Map-Encountertabelle oder für Ancient Cave aus der Cave-Tabelle und ruft danach BattleGenerateEncounterRecord ($81:839F) auf. X enthält dabei den zuvor berechneten Slotoffset. Der Generator schreibt den erzeugten Datensatz an diesem Slot: sechs Gruppenbytes (in Schleifenrichtung rückwärts), danach Count/Flagsbyte und drei weitere Recordbytes.
- Im Battle-Loader ($81:81E6) bedeutet Source 0: Resource aus $7FF8A4 wird als 10-Byte-Slotoffset verwendet; die Routine liest sechs Gruppenbytes und danach Byte 6 aus diesem Record. Source 1–254 ruft zuerst den Generator mit X=0 auf und liest anschließend den so erzeugten temporären Slot 0. Source $FF nutzt einen separaten Special-Encounter-Payloadpfad.
- Beim Post-Loop schreibt $85:EEA1 für Sourcewerte außer 1/$FF genau sechs verbleibende Gruppenslots plus das Flagbyte zurück nach $7FF756 + Resource×10. Bytes 7–9 werden von diesem Writer nicht angefasst.

Damit ist ein Slot-Read/Write für Source 0 und die Record-0-Zwischenstufe bei Source 1–254 im Quellcode belegt. Source 1 selbst überspringt den Restgruppen-Writer; das trifft auf den Weltkarten-Caller zu, der Source 1 setzt. Für Source 2–254 schreibt der Post-Loop an den Resource-Slot, während der nächste Source-2–254-Loaderpfad zunächst neu generiert und Slot 0 liest. Eine direkte Wiederverwendung desselben gespeicherten Resource-Slots ist für diese Sourceklasse nicht belegt; die Aufrufer-/Actor-Lebenszyklen, die den geschriebenen Slot später als Source 0 einlesen könnten, bleiben zu verfolgen.

Die Recordbytes 7–9 sind nicht durchgängig semantisch aufgelöst. Die Aussagen beschreiben Adressierung und Copy-Schleifen, keine sichtbare Regel für Map-Encounter respawn oder Monstergruppen. Fundstellen: battle/field_encounter_selection.c, battle/battle_encounter_generation.c, battle/battle_encounter_loader.c, battle/battle_encounter_state.c und field/field_actor_contact.c. Kein ROM-/Originalspiel-Laufzeittest.


## Geschlossener Feld-Actor-Pfad für Source 0

Für den üblichen Feld-Actor-Encounter lässt sich jetzt ein konkreter Source-0-Producer mit dem Read-/Write-Pfad verbinden:

1. Beim Reveal prüft FieldRevealActorState das Actorflag $20, löscht es und übergibt Actor-ID minus $50 an FieldGenerateEncounter. Der Generator akzeptiert Slots 0–31, wählt aus Map-/Cave-Recordtabelle den Encounter-Ressourcenindex und schreibt den Encounterrecord in den durch Actor-ID−$50 bestimmten 10-Byte-Slot.
2. Der Feld-Triggerpfad scannt Actor-Slots 8–39 nach Kontakt. Beim Kontakt speichert PublishActorContact den Direct-Page-Wert als Battle-Source und Actor-ID−$50 als Resource. FieldTriggerChild fordert nach dem $83:B8BF-Call Direct Page 0; im belegten Callerpfad ist Source somit 0.
3. BattleLoadEncounter nimmt bei Source 0 die Resource als Slotindex und liest die sechs Gruppenbytes plus Flagbyte aus genau diesem 10-Byte-Slot.
4. BattleStoreRemainingEncounter ($85:EEA1) überspringt Sources 1/$FF, nicht aber 0. Es schreibt die verbleibenden sechs Gruppenbytes plus Flagbyte in denselben Resource-Slot.

Damit ist der statische Feld-Actor-Roundtrip: Reveal/Encountergenerierung → Kontakt → Source-0-Recordload → Battle → Restgruppen-Writeback auf denselben Slot. Das belegt keine Laufzeitgarantie, dass Actor und Slot nach jedem Ergebnis erneut aktiv werden, und sagt noch nichts über konkrete Monsterpayloads. Die getrennten Weltkarten- und Scriptbattlepfade bleiben bei Source 1 beziehungsweise $FF und benutzen andere Gates. Fundstellen: field/field_actor_visibility.c, field/field_triggers.c, field/field_actor_contact.c, battle/field_encounter_selection.c, battle/battle_encounter_generation.c, battle/battle_encounter_loader.c und battle/battle_encounter_state.c. Kein ROM-/Originalspiel-Laufzeittest.


## Feld-Actor nach dem Kampf: Musikzweig, Markierung oder Hide/Reveal

Der Source-0-Encounter schreibt beim Kontakt den Contact-Class-Byte nach $7FF8A2 und Actor-ID−$50 nach $7FF8A4. Bei Battle-Rückkehr liest ResumeFieldAfterBattle diese Werte weiter:

1. Type 1 lädt den Wert $099D und ruft $80:93FE (Lufia2PlaySong) auf.
2. Danach wird aus Resource+$50 die Actor-ID rekonstruiert und $80:BF92 sucht den Actor-Slot in den Actor-IDs.
3. Type 2 ruft $8E:BAE7: setzt den Actor-Primary-Timer auf 2 und setzt Flagbit $10.
4. Jeder andere Type ruft $8E:BB17: ActorState erhält Bit $04, ActorFlags erhält Bit $20 und der Actor wird aus der Map-Occupancy gelöscht.
5. Danach löscht der Feldpfad den Reload-Request $05B3 und ruft $83:85DC.

Der Hide-Zweig hat einen passenden Reveal-Pfad: Lufia2FieldRevealActorState löscht ActorState-Bit $04; wenn ActorFlag $20 gesetzt ist, löscht es dieses Flag und gibt Actor-ID−$50 an FieldGenerateEncounter weiter. Damit ist statisch belegt, dass ein zuvor versteckter encounter-markierter Actor über den Reveal-Code erneut einen Encounter-Slot generieren kann. Wann der Reveal-Pfad für einen konkreten Actor wieder läuft, hängt von Map-/Camera-/Event-Aufrufen ab und ist hier nicht bestimmt. Ebenso bleiben die sichtbaren Bedeutungen der Contact-Class-Werte 1 und 2 ohne ROM-/Actorpayload und Laufzeitbeobachtung offen.

Fundstellen: field/encounter.c (ResumeFieldAfterBattle), field/field_actor_contact.c (Contact-Class und Resource), field/field_actor_visibility.c (Hide/Reveal), field/field_camera_services.c (MarkEncounterActor), field/field_actor_select.c (ID→Slot) und system/music.c. Statische Quellprüfung, kein Originalspiel-Laufzeittest.


### Type-2-Markierung blockiert Actor-Kontakt bis zur nächsten Primary-Action

Zusätzlicher Quercheck der Actor-Flag-Leser: Lufia2FieldActorOverlapsPlayer prüft ActorFlags mit Maske $14 und lehnt den Kontakt ab, wenn irgendeines dieser Bits gesetzt ist. Das von MarkEncounterActor gesetzte Bit $10 verhindert damit direkt einen erneuten Touch-Encounter. Lufia2ActorPrimaryActionCore löscht Bit $10 zu Beginn des nächsten Primary-Action-Laufs ($83:D35B). Der Type-2-Pfad erzeugt somit eine statisch belegte Kontaktsperre bis ein Actor-Primary-Action-Lauf das Flag entfernt.

Der Markierungshelfer setzt außerdem WRAM_ACTOR_PRIMARY_TIMER auf 2. Die Suche hat nur das Setzen und einen Sprite-Reload-Preserve-Pfad für dieses Feld eindeutig verknüpft; die Zeit-/Ticksemantik dieses Werts ist noch offen. Aussagen wie „zwei Frames Wartezeit“ wären daher nicht belegt.
