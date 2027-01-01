# Feld-Szenengrafik: Ressourcenrouting

**Belegart:** statischer Trace in der gepinnten C-Rekonstruktion und den dort verwendeten WRAM-Adressen. Keine exakten Retail-ROM-Tabellenwerte oder Laufzeitgrafiken verfügbar.

## Map-ID zu Szenenrecords

`Lufia2FieldLoadSceneGraphics` (`$80:EF8E`) ruft `IndexSceneRecords` auf, bevor es Tileset, Map-Objektgrafiken, Zusatzressourcen und Palette auswählt.

- Bei normaler Map liest der Code für `map_id` ein Byte aus `$CF:FB A6`. Null bedeutet: keine Szenenrecordliste; sonst wird der Wert um eins verringert, verdoppelt und als Wortindex in `$CF:FC98` verwendet.
- Bei Cave-Map-Flag `$01` kommt der Listenpointer direkt aus `WRAM_CAVE_SCENE_RECORD_LIST` (`$7E:E6A2`). Ein Nullpointer beendet den Recordindexpfad.
- Der Listenpointer wird als Basis gespeichert; DBR wechselt für die Listeninhalte auf `$A1`. Das Byte bei `base+2` wird mit `$7F` maskiert; die Zweibyteintragsliste beginnt ab `base+3`.
- Jeder Listeneintrag ist ein 16-bit relativer Offset. Der Code berechnet `base + offset + 1` und speichert diesen adjustierten Wert in `$7F:EC00 + 2*i`; er dekrementiert A vor dem Lesen wieder, sodass die zwei Headerbytes bei `base+offset` und `base+offset+1` gelesen werden. Die Headerbytes werden nach `$7F:ED00 + 2*i` kopiert.
- Die Schleife ist ein do-while und dekrementiert den Count in 8-bit-A. Counts 1–127 laufen entsprechend viele Einträge; Count 0 läuft durch Byte-Unterlauf 256 Einträge. Dabei überschreibt der Pfad Einträge hinter den 128 Zweibyteslots in angrenzenden WRAM-Tabellenbereichen. Der C-Modell-Guard bei `$80:EFF6` liegt bei 65.536 Iterationen und wird durch diesen Zähler allein nicht erreicht. Ob Count 0 in authored Daten absichtlich als 256 oder als ungültig verwendet wird, ist unbekannt.
- Nach der Schleife schreibt `TDC` in den nächsten Pointerlistenslot. Ob dieser Terminator in allen realen Aufrufkontexten null ist, hängt vom Direct-Page-Kontext ab.

[`field_scene_graphics_index_test.c`](../tools/field_scene_graphics_index_test.c) führt `IndexSceneRecords` direkt mit synthetic records aus. Count 1 füllt einen Pointer-/Header-Slot und schreibt den Abschluss nach Slot 1. Count 0 läuft 256 Iterationen; nach den 256 Records schreibt der Abschluss bei `$7F:EE00` in den Headerbereich ab Slot 128. Beide Fälle kehren mit DBR/Stack des Aufrufers zurück. Das bestätigt den 8-bit-Unterlaufpfad im rekonstruierten Source, nicht authored Count-0-Nutzung oder ein Originalspielverhalten.

Die genaue Semantik der beiden Headerbytes bleibt ohne Bank-`$A1`-Payload offen. Das sind Szenengrafikrecords, getrennt von den Dialog-Records in Bank `$87` und den Eventscriptdaten in Bank `$8F`.

## Tileset und Palette

`SceneSelectTileset` verwendet bei normalen Maps ein Byte aus `$CF:F81E`, maskiert auf 8 Bit, und addiert Basis `$014B`. Bei Cave-Maps nimmt es die vorbereitete Ressource aus `$7E:E69D`. Null wird über das Zero-Flag an den Aufrufer zurückgegeben; andernfalls lädt der Caller Tileset und qualifizierende Objektgrafiken nach `$7E:4000` und führt den Tileset-DMA aus.

`ScenePickPalette` verwendet bei normalen Maps den Index aus `$CF:FA08`, zieht eins ab, verdoppelt ihn und liest ein Wort aus `$CF:FAFA` als Palettenquelle. Bei Cave-Maps setzt der Code den Palette-Skip auf `$30` Bytes und übernimmt `WRAM_CAVE_PALETTE_SOURCE` (`$7E:E69F`). Die nachfolgende Palette-Load-Routine konsumiert diese Quelle; konkrete Farben und Einträge sind unbekannt.

[`field_scene_graphics_selectors_test.c`](../tools/field_scene_graphics_selectors_test.c) führt die tatsächlichen Selector-Funktionen mit synthetischen Tabellenwerten aus. Sieben Fälle bestätigen normale und Cave-Tileset-/Paletteauswahl, den Cave-Auxiliary-Reset mit anschließendem Überspringen der normalen Map-Tabelle, den normalen Zusatzressourcenpfad und den normalen Map-ohne-Zusatzressourcen-Pfad. Beim geladenen Pfad ergeben die beiden oberen Nibbles IDs `$0162/$0166`, Ziele `$7E:C000/$7E:4000`, Offset `$D234`, Auxiliary-Tabellenoffset `$C002`, VRAM `$1000`, DMA-Länge `$2000` und Palette-Skip `$20`. Loader-Kinder sind synthetische Rückgaben; das belegt Source-Routing und Registerfolge, keine Retailtabellen oder sichtbare Ausgabe.

`LoadTilesetAndObjects` (`$80:F058`) lädt zuerst das Tileset nach `$7E:4000` und führt anschließend DMA nach VRAM `$4000` mit der DP-Länge aus. Die Objektrecordliste beginnt beim bank-$7E-Pointer in `WRAM_FIELD_HEADER_OBJECT_RECORDS_OFFSET`; jeder Record hat 10 Bytes und ein Slotbyte `$FF` beendet den Scan bei `$80:F1EE`. `SceneTestObjectUsesTiles` prüft zuerst Recordbyte `+$07 & $0C`, dann bei Null Recordbyte `+$08 & $08`. `AssembleReadRecord` liest Breite/Höhe, berechnet den Byteformindex `(height-1) | (2*(width-1))` mit Byte-Wrap und lädt die Sprite-Slotzahl aus `$83:ABF4` mit diesem Index. `AssembleLocateSource` wählt abhängig von Recordflag `$01` eines der beiden synthetisch untersuchten Layer-Cell-Bases (`flag clear`: X-index 2; `flag set`: X-index 0), addiert den Recordstart und berechnet `2*(section_width-object_width)` als Zeilenstride. Der Harness prüft Bases `$1000/$0800`, Offset `$40`, Breite 20, Objektbreite 3 und Stride `$22`; der Tile-Attributscratch wird auf null gesetzt. Bei Mapzellenwort `$0005` berechnet `AssembleCopyMetatiles` die Bank-$7F-Quelle `$2000 + ((5 & $03FF) << 3) = $2028`; das entspricht dem 8-Byte-Metatile-Stride, den auch `field_cell_view.c` verwendet. Wenn der Attributscratch null ist, liest es das erste Wort am Metatile-Offset und reicht es an Child `$80:F35B` weiter. Die synthetische 1×1-Prüfung sieht `$2028/$C405`; der 2×2-Fall nimmt vier IDs von den Zeilenstarts `$0200/$0224`, erzeugt Tileadressen `$3008/$3010/$3018/$3020`, behält das erste Attributwort `$A101` im Scratch und endet mit X `$0248`. `AssembleObjectGraphics` wurde außerdem als kompletter einzelner Grafikrecord mit vier simulierten Child-Rückgaben ausgeführt: `$83:AB7C`, `$83:ABE9`, `$83:F9EE`, `$80:F35B`. Der Pfad kehrt bei `$80:F1E0` zurück; Fixturewerte ergeben Slotallokation 2, VRAM `$6000`, Palette 1, Ebenenquelle `$7E:D000/$7E:D010`, Länge `$10` und zweite VRAM-Seite `$6100`. Das bestätigt die Quellmodell-Orchestrierung einschließlich Stack-/DBR-Rückkehr, nicht die Semantik der echten Allocator-Kinder, die Retailtabellen oder gerenderte Pixel. Insgesamt deckt der Harness fünf Dimensionspaare inklusive Null-Unterlauf, beide gesetzten Flagmasken, den Fall ohne gesetzte Bits, beide Layer-Cell-Bases, 1×1-/2×2-Metatilepfade, den vollständigen synthetischen Recordpfad, den direkten Sentinel und einen nichtgrafischen Record ab, den der Loop um 10 Bytes überspringt.

## Zusatzressourcen

Für normale Maps prüft `LoadAuxiliaryGraphics` zunächst die Map-Tabelle `$CF:F90E`. Ein Nullbyte überspringt die Map-Zusatzressource. Sonst wird der Wert verdoppelt und als Byteoffset in `$CF:F9FE` verwendet. Von dort lädt der Code zwei aufeinanderfolgende Bytes (`table+offset`, `table+offset+1`) in Direct Page `$28/$29`.

- Für das erste Byte nimmt der Code das obere Nibble (`byte >> 4`). Ist es nicht null, addiert der Code `$015F`, lädt die Ressource nach `$7E:C000`, setzt den Auxiliary-Offset aus dem Wort am Stagingbereich und schreibt `$C002` als Auxiliary-Tabellenoffset.
- Für das zweite Byte nimmt der Code ebenfalls das obere Nibble. Ein nonzero Wert erhält Basis `$0164`, lädt nach `$7E:4000`, kopiert `$1000` Bytes per DMA an VRAM `$2000` und setzt den Palette-Skip auf `$20` Bytes.
- Auf Cave-Maps kehrt `LoadAuxiliaryGraphics` nach dem Reset der Hilfsfelder früh zurück; diese normale Map-Tabelle wird nicht abgefragt.

Alle oben genannten Basen, Registerwrites und Branches sind Source-Fakten. Ob die Retailtabellen tatsächlich Null-/Nonzero-Records enthalten, welche Map-IDs Ressourcen auswählen und welche Assets sichtbar daraus entstehen, bleibt offen.

## Quellen und Grenzen

- `lib/lufia2-decomp/src/field/field_scene_graphics.c`: `IndexSceneRecords`, `LoadTilesetAndObjects`, `LoadMapAuxiliaryResource`, `LoadAuxiliaryTiles`, `LoadAuxiliaryGraphics`, `SceneSelectTileset`, `ScenePickPalette`, `Lufia2FieldLoadSceneGraphics`.
- `lib/lufia2-decomp/src/system/wram.h`: WRAM-Adressen für Scene-Record-Pointer/Header, Cave-Listenpointer, Cave-Tileset/Palette und Auxiliary-Offsets.
- [`field_scene_graphics_index_test.c`](../tools/field_scene_graphics_index_test.c) and [`run_field_scene_graphics_index_test.py`](../tools/run_field_scene_graphics_index_test.py): synthetic execution of the actual static indexer.
- [`field_scene_graphics_selectors_test.c`](../tools/field_scene_graphics_selectors_test.c): seven synthetic executions of the actual normal/Cave selectors, Cave reset, and normal auxiliary load/empty routes.
- [`field_scene_graphics_object_list_test.c`](../tools/field_scene_graphics_object_list_test.c): sixteen checks for five byte-wrapped width/height shape cases, both layer starts/row stride, tile-use flags `$0C/$08`, 1×1/2×2 metatile copies, full single-record allocation/copy/upload orchestration with stubbed children, tileset load/DMA, direct `$FF` sentinel, and 10-byte skip for a non-graphics record.
- Diese Analyse belegt keine ROM-Bytes. Der Code-CFG-Manifest markiert `$80:EF8E` in einem M/X-Kontext als LLE-only wegen BRK/structural-poison; das ist eine native CFG-Einstufung und keine Bestätigung, dass das Szenengrafikladen im Spiel mit BRK endet.
