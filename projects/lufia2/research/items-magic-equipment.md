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
