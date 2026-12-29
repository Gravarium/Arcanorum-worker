# Items, Inventar und Ausrüstung: Record- und Transferpfad

## Quellenstand und Beleggrenze

Geprüfter Checkout: `Lufia2SNESRecomp` `8c0c315d036ce38f48c18c1c766c78c7082e180b`, Submodul `Lufia2Decomp` `91041650eadc44c80801a24eca026ecf43689590`.

Diese Notiz beschreibt Record-Lader, Inventar-Packung und Ausrüstungsübertragung aus dem C-Quellcode. In diesem Schritt wurden keine ROM-Tabellenwerte gelesen und keine Original-Laufzeitpfade ausgeführt. Feldwirkungen, Itemnamen/IDs, konkrete Equipmentboni und Regionsunterschiede bleiben offen.

## Item-ID, Name und Datensatz

`Lufia2LoadItemRecord` (`$81:F1C5`) liest eine Item-ID aus `WRAM_ITEM_RECORD_ID`. Der Loader maskiert auf `0x01FF`, multipliziert mit zwei und verwendet das Ergebnis als Index in die Bank-`$96`-Recordzeigertabelle ab `$96:CF69`. Der gelesene Tabellenwert wird zu `$CF69` addiert und dient als Recordadresse in Bank `$96`.

Der Itemname ist ein separater 12-Zeichen-Pfad: die ID wird ebenfalls auf 9 Bits begrenzt, mit 12 multipliziert und zum Namensblock in Bank `$9E` ab `$9E:C7E8` indiziert. Der Loader entfernt nachlaufende Leerzeichen. Der Recordpointer und der Name sind damit zwei getrennte Datensatzquellen.

Der Ladepfad kopiert zuerst neun aufeinanderfolgende Recordbytes in den Item-Arbeitsbereich ab `$0B84`. Danach liest er vier Maskenbytes, überspringt weitere vier Recordbytes und prüft pro Maske acht Bits einzeln. Jedes gesetzte Bit veranlasst das Kopieren eines folgenden Little-Endian-16-Bit-Werts in den entsprechenden, zweibyteweise adressierten Feldslot. Daraus ergeben sich bis zu 32 optionale Wortfelder neben den neun festen Startbytes. Die genaue Feldbedeutung folgt aus den Aufrufern und ist hier noch nicht vollständig zugeordnet.

## Inventar-Packung und Menge

Inventareinträge sind 16-Bit-Wörter unter `WRAM_INVENTORY_PACKED_ITEMS`:

- Bits `0..8`: Item-ID (`0x01FF`).
- Bits `9..15`: Mengenbereich (`0xFE00`).

`Lufia2InventoryRemoveQuantity` liest den ausgewählten Slot, extrahiert die Menge aus dem oberen Bitbereich, subtrahiert die verlangte Anzahl und erhält den Eintrag, wenn noch Menge übrig bleibt. Bei Nullmenge löscht es beide Bytes des Slots. `Lufia2InventoryConsumeRequestedItem` sucht die ID im Inventar, setzt den ausgewählten Index und ruft diesen Mengenabzug auf. Damit ist das Itemverbrauchsmodell stack-/slotbasiert, nicht ein separates Record pro Exemplar.

Die Item-ID kann allein keinen Eintrag darstellen: der Verbrauchspfad prüft zusätzlich den Mengenbereich. Ein identischer ID-Wert mit null Mengenbits wird beim Suchen übersprungen.

## Ausrüstungsplätze und Wechsel

`Lufia2PartySelectEquipmentSlot` berechnet für einen Figurenrecord den Slotpointer aus sechs 16-Bit-Slots ab Offset `$66`; der Slotindex wird auf `0..5` begrenzt durch den aufrufenden Loop. Ausgerüstete IDs werden auf `0x01FF` maskiert. Wenn ein ausgerüsteter Gegenstand ins Inventar zurückgelegt wird, schreibt der Transferpfad `0x0200`: das ist ein Exemplar in den Bits `9..15` des Mengenfelds, keine separate Equip-Markierung.

- **Ausrüsten:** `Lufia2InventoryEquipItem` entnimmt die gewählte ID aus dem Inventar. Wenn im Zielslot bereits ein Gegenstand liegt, prüft es die Aufnahme-/Kapazitätspfade, legt den alten Gegenstand zurück und trägt den neuen ein. Fehler-/Kapazitätszweige setzen Carry und verlassen ohne regulären Abschluss.
- **Ablegen:** `Lufia2InventoryUnequipItem` lädt wahlweise den Slotgegenstand oder einen markierten Gegenstand, prüft vorhandene Inventarplätze/Kapazität, fügt den Gegenstand mit Menge eins hinzu und leert den Slot.
- **Slotscan:** `Lufia2InventoryRemoveFlaggedEquipment` scannt sechs Slots und ruft bei gesetztem Carry des Slothelpers den jeweiligen Transferhelper auf. Die genaue Fachbedeutung dieser Condition bleibt offen.
- **Slottausch:** `Lufia2InventorySwapEquipmentSlot` tauscht die 9-Bit-ID zwischen Inventar- und Ausrüstungsslot und setzt beim Inventarwort das Mengen-/Ausrüstungsbit `0x0200`.

Die Transferroutinen belegen mehrere Rückgabepfade, aber nicht die für Spieler sichtbaren Meldungen oder ob jeder Pfad auf Menü-, Shop- und Battle-Return-Aufrufern gleich behandelt wird.

## Ausrüstungsmodifikatoren

`Lufia2PartyRebuildEquipmentModifiers` durchläuft die sechs Ausrüstungsslots eines Figurenrecords. Für jeden nichtleeren Slot lädt es den Itemrecord und addiert sieben 16-Bit-Modifikatorfelder aus dem Item-Arbeitsrecord ab `WRAM_RECORD_BUFFER + 0x1E` zu den Modifikatorfeldern des Figurenrecords ab Offset `$86`.

`Lufia2PartyRebuildAllEquipmentStats` wiederholt den Rebuild für sieben Figurenrecords (Start `$0BAD`, Stride `0xBE`) und ruft danach `$81:F4D5` zur Figurenwert-Neuberechnung auf. Die sieben Modifikatoren sind quellseitig als Felder belegt; Namen, Vorzeichenregeln, Caps, Ableitungen und die tatsächliche ROM-Belegung dieser Felder sind noch nicht vollständig bestimmt.

## Fundstellen

- `src/item/item_records.c`: `Lufia2LoadItemRecord` (`$81:F1C5`), Recordpointer `$81:F291`, Itemname `$81:F2A9`.
- `src/item/inventory_consume.c`: `Lufia2InventoryRemoveQuantity`, `Lufia2InventoryConsumeRequestedItem`.
- `src/item/inventory_equipment_transfer.c`: Remove/Unequip/Equip/Replace/Swap.
- `src/item/packed_item_counts.c`: packed count selection/increment/decrement.
- `src/party/party_equipment.c`: sechs Slots, Recordpointer-/Statrebuild, sieben Modifier.
- `src/system/wram.h`: Item-/Inventar-WRAM-Bereiche.
- `docs/FUNCTION_INDEX.md`: jeweilige Adressen/Verified-Status.

## Offen

1. Die 32 optionalen Itemrecord-Wörter auf Kaufpreis, Stats, Element/Status, Nutzbarkeit, Skripte und Text verbinden.
2. Die sieben Ausrüstungsmodifikatoren mit Charakterbasiswerten, Caps, signed arithmetic und Kampfrecord-Feldern abgleichen.
3. Itemverbrauch in Feld, Kampf, Capsule-Feeding und Shops inklusive Mengen-/Fehler-/Bestandsgrenzen zusammenführen.
4. Ausrüstbarkeit, Figurenbeschränkungen, verfluchte/markierte Ausrüstung, Händigkeit, Shop-Kauf/Verkauf und Menümeldungen je Aufrufer analysieren.
5. Die USA-ROM-Tabellen gegen das identifizierte Recordlayout lesen und Werte mit exakter Prüfsumme belegen; Japan/Deutschland getrennt vergleichen.


## Zauberrecord und Kostenpfad

### Bestätigte Quellbefunde

- `Lufia2LoadSpellRecord` (`$81:F414`) liest die Spell-ID aus dem Spell-WRAM-Feld, begrenzt sie auf 8 Bit und verwendet sie als Index in eine 16-Bit-Zeigertabelle in Bank `$95` ab `$95:FA5B`. Der Tabellenwert wird zu `$FA5B` addiert und als Spell-Recordpointer abgelegt.
- Der Lader kopiert acht Bytes ab dem Recordpointer in den Namens-/Arbeitsbuffer, schreibt an Bufferoffset 8 ein Nullbyte (TDC in 8-Bit-A-Modus) und kopiert anschließend elf weitere Bytes nach Offsets 9 bis 19. Das belegt das Verhalten dieses Loaders; es belegt für sich allein keine fachliche Feldaufteilung des Records.
- `$81:F3F4` (`Lufia2SpellRecordByteC`) liest Recordbyte `$0C`. `$81:F3E4` liest Byte `$0A`, `$81:F404` Byte `$08`. Die semantischen Namen dieser Felder außer der Kostenverwendung unten sind nicht aus diesen Helfern ableitbar.
- Im normalen Kampfzauberhandler wird Byte `$0C` als 16-Bit-Subtrahend auf den MP-Wert des Akteurs angewendet. Bei ausreichenden MP wird der neue MP-Wert gespeichert, der Effektindex aus Spell-ID + `$12` gebildet, der Spellrecord geladen und die Aktionswirkung gestartet. Bei zu wenig MP folgt der Fehler-/Wartepfad; bei gesetztem Blockstatus ein eigener Fehlerpfad. Die Quellroutine belegt also Byte `$0C` als MP-Kostenwert für diesen Kampfpfad.
- Der Menüpfad lädt ebenfalls den Spellrecord und kopiert Byte `$0C` in das 16-Bit-Menüfeld für MP-Kosten (oberes Byte wird auf null gesetzt). Eine anschließende Routine prüft verfügbare Charakter-MP gegen diese Kosten, bevor Ziel-/Effektvorbereitung weiterläuft. Die vollständige Menü-Verbrauchskette und ihr sichtbares Verhalten sind noch nicht vollständig verfolgt.
- Ein separater Battle-Followup-Pfad `RunUncostedSpell` lädt den Spellrecord und führt Effektindex `Spell-ID + $12` aus, ohne an dieser Stelle MP zu lesen oder abzuziehen. Das ist ein belegter ungekosteter Aktionspfad; welche konkreten Spielaktionen ihn aufrufen, bleibt offen.

### Beleggrenze

Dies sind Quellcodeabläufe aus dem festgehaltenen Checkout, keine unabhängig im Originalspiel beobachteten Kostenwerte. Die USA-ROM-Bytes waren in diesem Schritt nicht verfügbar. Spellnamen, konkrete IDs/Kosten/Wirkungen, Scriptlayout, Zielregeln, Menü-MP-Abzug, alle Aufrufer des ungekosteten Pfads und Regionsunterschiede bleiben offen.

### Fundstellen

- `src/item/item_records.c`: `SpellRecordAddress`, `Lufia2LoadSpellRecord` (`$81:F414`), `Lufia2SpellRecordByteA/C/8` (`$81:F3E4/F3F4/F404`).
- `src/battle/battle_action_handlers.c`: `RunSpellAction`, normale Spell-Aktion und MP-Prüfung/-Abzug.
- `src/battle/battle_action_followups.c`: `RunUncostedSpell`, separater ungekosteter Spellpfad.
- `src/item/menu_application.c`: Menü-Kostenfeld, MP-Prüfung und Effektvorbereitung.
- `src/system/wram.h`: Spell-ID, Recordpointer und Menü-/Aktions-WRAM-Felder.

### Offen

1. Die Felder `$08`, `$0A` und weitere Recordbytes zu Script-, Ziel-, Nachrichten- und Wirkungsdaten zuordnen.
2. Menü-MP-Abzug und Aufrufer der normalen sowie ungekosteten Spellhandler bis zum Auslöser zurückverfolgen.
3. Spell-IDs und konkrete Records erst mit der exakten USA-ROM gegenprüfen; Namen, Kosten, Ziele und Wirkungen nicht aus dem Quellcode allein erfinden.
4. Spell-Aktion bis zur Zielwirkung und Status-/HP-/MP-/Attributänderung durchverfolgen.

### Spellrecord-Auflösung und Feldgrenze der Reset-Zuordnung

- Die Spell-ID wird aus einem 8-Bit-WRAM-Feld gelesen, mit **2** multipliziert und als Index in die 16-Bit-Zeigertabelle ab **$95:FA5B** verwendet. Der gelesene Tabellenzeiger wird zu **$95:FA5B** addiert; so entsteht der Recordpointer im Bank-$95-Datenbereich.
- Der generische Loader kopiert aus dem Record die Bytes **$00–$07** in den Namens-/Ausgabepuffer, schreibt Byte **$08** des Ausgabepuffers als Null und kopiert anschließend elf Quellbytes ab Recordoffset **$09**. Die Helper bei **$81:F3E4**, **$81:F3F4** und **$81:F404** lesen gezielt Recordoffsets **$0A**, **$0C** und **$08**. Im Menü-Usepfad wird der Scriptpointer aus Recordoffset **$12** geladen; Byte **$0C** wird dort als MP-Kostenbyte benutzt.
- `Lufia2ApplyMenuSpell` kombiniert die Spellrecord-ID, Spelllisten-ID und Zielmaske, liest das Record, bereitet Scriptpointer/Name/Kosten vor und ruft gemeinsame Spell-/Actionpfade auf. Aus diesem generischen Ablauf ist keine spezielle Reset-Spell-ID oder deren konkrete Feldwirkung ableitbar.

**Folgerung für Reset:** Der Code liefert eine eindeutige Stelle für den nächsten Abgleich: zuerst die echte Spell-ID und deren Recordpointer aus der USA-ROM-Tabelle bestätigen, danach Recordoffset `$12` bis zum Effekt-/Feldscript verfolgen. Ohne ROM-Recordbytes darf die im Tutorial beobachtete Rücksetzung nicht mit Map-Eventreset, Saved-Scene-Reset oder einem konkreten nativen Ziel gleichgesetzt werden.

Fundstellen: `src/item/item_records.c` (`SpellRecordAddress`, `$81:F414`, `$81:F3E4/F3F4/F404`), `src/item/menu_application.c` (`$81:F2E7`) und `src/system/wram.h`.

### Menüspell: Special-Effekt-Dispatcher bis zur Feldmenü-Rückkehr

- `Lufia2MenuUseSelectedSpell` liest den Spellrecord und prüft u. a. MP-Kosten, Spellflags und das Effektdatenbyte. Wenn das Record-Effektbyte **0** ist, ruft der Pfad `Lufia2MenuHandleSpecialSpellEffect` bei **$82:AF00**; sonst geht er in den normalen Zielauswahl-/Effektpfad.
- Der Special-Spell-Handler prüft sein Laufzeitfeld `WRAM_MENU_EFFECT_KIND`. Bei Wert **2** setzt er in einem Branch, den die portable Funktion lokal als `escape` bezeichnet, `$7E:09C9` auf **2**, richtet Cursorzustand ein und verlässt das Feldmenü. Bei Wert **$24** nimmt er den anderen Sonderzweig, setzt `$7E:09C9` auf **3** und bereitet ebenfalls den Menüaustritt vor. Andere nicht-1-Werte werden als nicht unterstützte Special-Effekte abgelehnt; Wert 1 nutzt einen separaten Effekt-/Fenstermoduspfad.
- Der nachfolgende Feldmenüpfad liest `$7E:09C9` nach der Menüverarbeitung und unterscheidet Rückgabewerte 1, 2 und 3. Im sichtbaren Zweig für 2 kehrt er ohne die Zielkarten-/Koordinateninstallation des 1-Zweigs zurück. Das belegt einen separaten Special-Spell-Menürückgabepfad, aber noch nicht die konkrete Teleport-/Reset-Nebenwirkung. `Lufia2FieldRunMenu` kehrt für Ergebnis 2 früh zurück, ohne in diesem Zweig Zielkarte/-koordinate zu schreiben. Der Field-Frame-Loop nimmt den Menüreturn auf und fährt seine normalen Dienste fort; seine Kartenwechselentscheidung prüft Field-/Reloadflags. Im analysierten Wert-2-Menübranch sind keine direkten Writes auf Zielkarte, Zielkoordinate oder diese Transitionflags belegt. Damit erklärt dieser Branch die beobachtete Rücksetzung/Teleportation allein nicht.

**Belegstatus:** Special-Handlerzweige und Menü-/Feldmenü-Kontrollfluss sind Quellbefunde. `escape` ist der lokale Quellname für den Wert-2-Zweig und keine Bezeichnung eines konkreten Spellrecords. Es ist eine Spur zum Verhalten beim Verlassen des Menüs, erklärt aber ohne weitere Callerwirkung nicht den im Tutorial beobachteten Positionswechsel. Ohne Spell-ID und USA-Recordbytes bleibt die Identifikation unbestätigt.

Fundstellen: `src/menu/menu_list_actions.c` (`Lufia2MenuUseSelectedSpell`, `$82:B45B`), `src/menu/menu_special_effects.c` (`$82:AF00`), `src/field/field_menu.c` (`$8E:B000`), `src/menu/menu_selection_save.c` (`$8E:E710`).

### Menüspell: MP-Prüfung, Abzug und Effekt-Reihenfolge

Am gepinnten Decomp-Pin wurden `menu_list_actions.c`, `menu_special_effects.c` und `item/menu_application.c` als zusammenhängende Callerfolge geprüft:

1. `Lufia2MenuUseSelectedSpell` lädt zunächst Spellrecord/Kosten und vergleicht den 8-Bit-Kostenwert (als Wort erweitert) mit dem aktuellen 16-Bit-MP-Feld des ausgewählten Mitglieds. Ein Wert oberhalb der MP verwirft den Versuch.
2. Beim normalen Spellpfad baut die Routine die Zielwahl auf und ruft `Lufia2CheckMenuSpellTargets` auf. Dieser lädt den Spellrecord erneut, setzt Kostenbyte `$0C` in ein Wort mit Null im hohen Byte und prüft `MP - Kosten` über Carry. Das ist eine weitere Prüfung, noch kein Abzug.
3. Nach bestätigter Zielwahl ruft die Menüaktion `Lufia2ConsumeMenuSpellMp` (`$81:F3BC`) **vor** `Lufia2ApplyMenuSpell` (`$81:F2E7`) auf. Der Verbrauchspfad ruft zunächst `$81:FAF5` (`Lufia2MenuResolveActionActor`) auf. Dieser bildet die Spell-List-ID auf einen Actor-/Recordslot ab und gibt den Recordoffset in X zurück; der weitere Pfad liest das Kostenfeld und subtrahiert es in 16-Bit-Arithmetik vom MP-Wort bei Recordoffset `$13`. Danach wird der Spellscript-/Effektpfad ausgeführt.
4. Spellrecords mit Effektbyte 0 gehen durch den Special-Spellhandler. Dessen bestätigte Leave-Field-Menu-Folge ruft ebenfalls `Lufia2ConsumeMenuSpellMp` auf, bevor sie das Menü verlässt. Das Kostenfeld wird auch für diese Sonderaktion übernommen.

Damit ist die Menü-MP-Kette aus Quelltext geschlossen: Kosten laden → prüfen → bei bestätigter Aktion abziehen → Effekt-/Sonderübergang ausführen. Die Abzugsroutine selbst macht keine zweite Unterlaufprüfung; ihre dokumentierten Aufrufer liegen hinter der vorherigen Kosten-/MP-Prüfung. Bei Effektabbrüchen oder ungewöhnlichen Zuständen nach dem Abzug hängt das Resultat von nachfolgenden Script-/Callerpfaden ab.

**Belegt:** Kostenbyte, 16-Bit-Erweiterung, MP-Recordoffset, Prüfreihenfolge und Caller-Reihenfolge. **Offen:** konkrete USA-Spellrecords, sichtbare Meldungen, welche Spell-IDs den normalen oder Special-Pfad nehmen, und ob alle Callsite-Kontexte dieselbe Recordauswahl erhalten. Keine ROM- oder In-Game-Prüfung.

**Arithmetikprüfung:** Ein Python-Grenzcheck über alle 65.536 MP-Werte und 256 Kostenbytes (16.777.216 Kombinationen) bestätigte, dass der anfängliche unsigned Vergleich und der spätere 16-Bit-SBC-Carry dieselbe Zulässigkeitsgrenze `cost <= MP` abbilden. Das prüft nur die aus dem Quelltext abgeleitete Rechnung.

**Fundstellen:** `src/item/menu_action_actor.c` (`Lufia2MenuResolveActionActor`, `$81:FAF5`), `src/menu/menu_list_actions.c` (`Lufia2MenuUseSelectedSpell`, `$82:B45B`), `src/menu/menu_special_effects.c` (`Lufia2MenuConfirmSpecialSpellUse`, `$82:AF78`, `ReturnAfterCommit`), `src/item/menu_application.c` (`Lufia2CheckMenuSpellTargets`, `Lufia2ConsumeMenuSpellMp`, `Lufia2ApplyMenuSpell`, `$81:F34D/F3BC/F2E7`).

### Menü-Item: Effekt, Verbrauch und gepackter Inventarslot

Am gepinnten Decomp-Pin wurden `menu_list_actions.c`, `menu_special_effects.c`, `item/menu_application.c`, `item/inventory_menu_consume.c` und `item/inventory_consume.c` als Callerpfad verbunden.

#### Normaler nutzbarer Itemeffekt

- `Lufia2MenuUseSelectedItem` liest den ausgewählten Itemrecord und prüft dessen Nutzungsflags für den aktuellen Kontext. Bei nicht unterstützter Nutzung wird vor dem Verbrauch abgebrochen.
- Für einen normalen Effekt (Record-Effektbyte ungleich 0) läuft die Auswahl über Zielprüfung (`$81:EFDF`). Ein ungültiges Ziel führt zurück in Auswahl-/Abbruchpfade.
- Nach bestätigtem Ziel ruft der Menüpfad zunächst `Lufia2ApplyMenuItem` (`$81:EF93`) und direkt danach `Lufia2InventoryConsumeMenuItem` (`$81:F034`) auf. Damit liegt der Bestandsabzug nach dem Effektaufruf. Der Verbrauch ist ein Item pro bestätigter Anwendung.

#### Special-Item-Zweige

Bei Effektbyte 0 läuft der Special-Item-Handler und prüft zunächst Ziele. Sonderzweige, die das Feldmenü verlassen und bestätigt werden, rufen `Lufia2MenuConfirmSpecialItemUse` (`$82:AEF3`) auf; diese Routine ruft denselben Verbrauchspfad auf. Der Special-Handlerwert `$26` geht dagegen über `PlayObjectConditionSounds` zurück zu `FinishEffectUse` und enthält in dieser Callerfolge keinen Verbrauchsaufruf. Für Werte 1 und 2 gibt es eigene Navigations-/Leave-Menu-Pfade. Die Werte sind Codezweige, keine aus dem Listing abgeleiteten Itemnamen.

#### Speicherformat und Mengenabzug

- `WRAM_INVENTORY_PACKED_ITEMS` beginnt bei `$7E:0A8D` und hat 96 16-Bit-Einträge (192 Bytes). Der Slot-Count-Helper scannt alle 96 Wörter.
- Das Wort verwendet Maske `$01FF` für die Item-ID und `$FE00` für die Mengenbits. Beim Schreiben/Verringern wird die Menge in diesen oberen Bits verschoben; der Selektionspfad klemmt sie auf 99.
- Der Menüverbraucher behält die 9-Bit-ID, setzt Bit 9 (`$0200`) als Verbrauchsanforderung und ruft `$81:F15B` auf. Dieser scannt die gepackten Slots rückwärts, sucht die gleiche ID mit nichtnullen Mengenbits und fordert Menge 1 an.
- Ist nach der Subtraktion noch Menge übrig, schreibt der Helfer die neue Menge und ID zurück. Bei Menge 1 wird das Slotwort genullt; es wird in diesem Pfad nicht kompakt nachgerückt.

**Grenze:** Der Verbrauchshelper findet nur Einträge, deren Mengenbits gesetzt sind. Was passiert, falls ein Call ihn mit nicht gestapeltem/unerwartetem Eintrag erreicht oder kein passender Slot gefunden wird, wird vom normalen Callerpfad nicht sichtbar behandelt. Konkrete Itemrecordflags, Effektbytes, Itemnamen und die USA-Inventarpayload sind offen. Keine ROM- oder In-Game-Prüfung.

**Fundstellen:** `src/menu/menu_list_actions.c` (`Lufia2MenuUseSelectedItem`, `$82:ABB1`), `src/menu/menu_special_effects.c` (`Lufia2MenuHandleSpecialItemEffect`, `Lufia2MenuConfirmSpecialItemUse`), `src/item/menu_application.c` (`Lufia2ApplyMenuItem`, `Lufia2CheckMenuItemTargets`), `src/item/inventory_menu_consume.c`, `src/item/inventory_consume.c`, `src/item/inventory_selection.c`, `src/system/wram.h`.

## Shop: Kauf- und Verkaufstransaktionen

Die Shop-Callerfolge ist am gepinnten Decomp-Quellcode über Auswahl, Mengenlimit, Preis, Bestandsänderung und Zahlungs-/Goldpfad verbunden. Sie dokumentiert Codeabläufe; die ROM-Itempayload und konkrete Shoplisten sind in dieser Auswertung nicht eingelesen.

### Preis und Mengenlimit

- Die Shopvorbereitung lädt das Itemrecord und nimmt dessen 16-Bit-Wort an Recordoffset $12 als Ausgangswert für den angezeigten Stückpreis. Der Preishelfer halbiert den Wert nur, wenn PRICE_ADJUST_MODE nicht null ist, die Partyliste einen Actor mit ID 1 enthält und die auf neun Bit maskierte Discount-Item-ID $167 ist. Halbierung wird aufgerundet: ceil(price/2). Die konkrete Bedeutung des Modus/Discount-Items wird nicht aus diesen Literalen geraten.
- Ein Kaufpreis für mehrere Einheiten entsteht als 16-Bit-Stückpreis × 8-Bit-Menge über die gemeinsame Multiplikationsroutine; das 24-Bit-Produkt wird in WRAM_MENU_PURCHASE_PRICE geschrieben.
- Zusätzlich speichert die Kaufvorbereitung die Zahl belegter Inventarslots. Wenn kein passender Gegenstandsslot vorhanden ist und der Inventarcount 96 ($60) erreicht hat, verwirft der Kaufhandler die Transaktion vor Itemaufnahme/Zahlungsdispatcher. Eine bereits vorhandene Item-ID kann dagegen die Mengenobergrenze dieses Stacks erreichen, bevor ein neuer Slot benötigt wird.
- Die Item-Kaufvorbereitung bildet das Mengenlimit aus 99 minus zwei ein Byte breite Zustandszähler (besessene Menge und gezählte ausgerüstete Menge). Bei PRICE_ADJUST_MODE 3 wird zusätzlich ein stock-limit-Helper aufgerufen und die Menge auf den Shopbestand begrenzt. Die ausgewählte Menge wird separat im Shop-WRAM geführt.
- Die Zählroutine traversiert die aktive Partyliste und vergleicht den gewählten Gegenstand mit den sechs Ausrüstungsslots jedes aktiven Memberrecords. Die Zähler werden nicht als sichtbare Regel für alle Shoptypen verallgemeinert; die Callsite und der Mode bestimmen den Kontext.

### Kaufablauf

- Beim Kauf prüft MODE 0 den verfügbaren 24-Bit-Goldstand mit WRAM_MENU_PURCHASE_PRICE; jeder andere Modus prüft den separaten 24-Bit-Exchange-Balance-Record. Die Check-Helfer führen die Subtraktion ohne Speichern aus; Carry zeigt, ob der Betrag gedeckt ist. Bei nicht ausreichendem Bestand verlässt der Kaufpfad mit seinem Fehler-/Nachrichtenstatus.
- Nach der Bestandsprüfung ruft der Pfad die Itemaufnahme auf. Der Besitz-/Inventarhelper sucht dieselbe ID in den 96 Slots: bei vorhandenem Slot wird die gepackte Menge erhöht; sonst wird ein leerer Slot gesucht und ID plus Menge als gepackter 16-Bit-Eintrag geschrieben. Die Mengenlogik begrenzt einen Slot auf 99.
- Danach dispatcht der Kaufpfad über den Shopzahlungs-Dispatcher auf Gold- oder Exchange-Abzug und schließt die Transaktion. Das gezeigte Ordering ist also: Deckungsprüfung → Itemaufnahme → Zahlung → Menüabschluss. Weitere Rückabwicklungs-/Fehlerzustände nach einer erfolgreichen Prüfung sind separat callerabhängig.

### Verkauf

- Der Verkauf lädt den ausgewählten gepackten Inventory-Slot, setzt die Item-ID für den Recordreader und lehnt den Verkauf ab, wenn der gelesene Recordbyte das Bit $20 trägt. Das ist eine exakte Sperrbedingung; die fachliche Flagbezeichnung wird ohne Itemrecordbelege nicht ergänzt.
- Die Verkaufsvorbereitung nimmt die vorhandene Slotmenge als Obergrenze und lädt/adjustiert den Stückpreis. Nach Mengenbestätigung wird der 24-Bit-Gesamtpreis berechnet.
- Bei Bestätigung wird der gewählte Slot mit $82:FAD0 um die verkaufte Menge reduziert, danach ruft der Verkauf $82:9808 zum Gutschreiben des Kaufpreises auf und baut anschließend die Owned-Itemliste neu auf.
- Die Goldgutschrift addiert 24-Bit und klemmt den Goldstand bei $98:967F (9.999.999) fest. Der Goldspendepfad zieht ebenfalls 24-Bit vom gespeicherten Stand ab, nachdem der vorherige Check erfolgreich war.

**Beleggrenze:** Preisfeldoffset, Rabattbedingung, Multiplikation, Mengenlimit, Sale-Flagtest, Inventory-Receive/Slot-Decrement, Check-/Spend-/Credit-Caller und Goldcap sind Quellbefunde. Konkrete Itempreise/-namen, Shoplisten, Stockdaten, Bedeutung der $167-Discount-ID, Modezuordnung zu sichtbaren Shoptypen und Original-Laufzeitbeobachtung bleiben offen. Keine ROM- oder In-Game-Prüfung.

**Fundstellen:** src/menu/menu_shop_preparation.c (purchase/sale preparation, equipped count), src/menu/menu_shop_transactions.c (buy/sell/quantity), src/menu/menu_shop_equipment.c (item receive), src/menu/menu_shop_dispatch.c (pay selection), src/menu/menu_shop_exchange.c, src/menu/menu_spell_shop.c (price adjustment), src/menu/menu_context_services.c (gold credit), src/menu/menu_price_followup.c (gold check/spend), src/item/inventory_selection.c (packed receive), src/item/item_commands.c (slot decrement), src/system/wram.h.
## Zauberladen: Lernprüfung, Speicherliste und Zahlung

Der Spell-Shop hat einen eigenen Kaufpfad. Er verwendet Spellrecord-Preisoffset $10, pro Memberrecord einen Spelllistenbereich ab Offset $96 und die 16-Bit-Goldcheck-/Spendroutinen. Keine konkreten Spellrecords oder Listenpayload wurden hier aus der ROM gelesen.

### Lernbarkeit und bekannte Zauber

- Die Spell-Shop-Vorbereitung lädt die gewählte Spell-ID und den Spellrecord, stellt die aktive Partyzahl bereit und läuft über jedes aktive Partylistenmitglied.
- Die Memberstatusroutine fragt zuerst die Member-/Recordkennung ab und AND-verknüpft sie mit dem Spellrecordbyte bei Offset $0B. Ein Nullresultat setzt UI-Statuswert 2; ein Nichtnullresultat geht in die Spelllistenprüfung. Diese Rohbitprüfung ist belegt; aus den Records allein wird keine Klassen-/Jobbezeichnung erfunden.
- Für die Listenprüfung wird der Memberrecordpointer plus Offset $96 verwendet. Es werden höchstens 36 Bytes gelesen; jeder Eintrag wird mit $7F maskiert und mit der ausgewählten Spell-ID verglichen. Ein Treffer setzt UI-Statuswert 3; kein Treffer nach 36 Einträgen setzt UI-Statuswert 0.
- Bei Kauf bestätigt die Memberauswahl den Status: Wert 2 zeigt eine Ablehnungs-/Hinweismeldung, Wert 3 eine bereits-bekannt-Meldung; nur der andere Status geht zum Goldcheck. Diese Werte werden hier als Codezustände benannt, nicht als wörtliche Dialogtexte.

### Preis, Abbuchung und Speicherung

- Das Spell-Shop-Setup lädt den Spellrecord und übernimmt das Wort an Recordoffset $10 als Preisbasis. Es läuft durch denselben Purchase-Price-Adjustment-Helper wie der Item-Shop; die konkrete Recordpreiszahl bleibt ohne Payload offen.
- Die Lernaktion prüft den 24-Bit-Goldbestand gegen WRAM_MENU_PURCHASE_PRICE. Bei ausreichendem Gold wird die Auswahl belastet und danach der Memberrecordpointer ermittelt.
- Der Store-Helper addiert $96 zum Memberrecordpointer und sucht die ersten 36 Spellbytes. Beim ersten Wert $FF schreibt er WRAM_MENU_SELECTED_SPELL hinein und aktualisiert die Figurendarstellung. Er beendet nach Einfügen; Speicherreihenfolge ist daher erstes freies Byte in diesem Bereich.
- Im sichtbaren Lernhandler folgt nach erfolgreichem Goldcheck die Abbuchung, der Store-Aufruf und der Shopabschluss. Ein voller Spelllistenbereich wird vom Store-Helper nicht explizit als Fehler zurückgemeldet; die Lernbarkeitsroutine prüft nur auf schon bekannte ID, nicht auf freien Slot. Ob übergeordnete Daten-/Regeln diesen Zustand ausschließen, bleibt offen.

**Fundstellen:** src/menu/menu_shop_spell.c (Lufia2MenuShopLearnSpell, Lufia2MenuShopStoreLearnedSpell), src/menu/menu_shop_member_spells.c (member status/list scan), src/menu/menu_spell_shop.c (spell price setup/rows), src/menu/menu_shop_dispatch.c (Goldausgabe), src/menu/menu_price_followup.c (Goldcheck/spend), src/system/wram.h.