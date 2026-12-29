# Quellencheckout und Projektbasis

Dieser Bereich hält den Lufia-II-Audit, seine Quellenstände und Arbeitsergebnisse zusammen. Er dokumentiert, worauf die Analyse basiert und wie der Referenzcheckout reproduzierbar bezogen werden kann.

## Referenzquellen

| Bestandteil | Herkunft | Geprüfter Commit |
|---|---|---|
| SNES-Recompiler-Hauptprojekt | [Cellenseres/Lufia2SNESRecomp](https://github.com/Cellenseres/Lufia2SNESRecomp) | `8c0c315d036ce38f48c18c1c766c78c7082e180b` |
| Disassemblierung/rekonstruierte Routinen | [Cellenseres/Lufia2Decomp](https://github.com/Cellenseres/Lufia2Decomp) (Submodul `lib/lufia2-decomp`) | `91041650eadc44c80801a24eca026ecf43689590` |
| Recompiler-Plattform | [Cellenseres/snesrecomp-platform](https://github.com/Cellenseres/snesrecomp-platform) (Submodul `lib/snesrecomp-platform`) | `25dc98101fa9fdc1aead9c8c0c75c154cf1958b6` |

Diese Pins sind der tatsächlich geprüfte Quellstand. Ein Checkout von aktuellem `main` kann davon abweichen; für wiederholbare Befunde sind die Commit-IDs maßgeblich.

## Weitere CMake-gepullte Build-Abhängigkeiten

Der Recompiler-Checkout lädt zwei weitere Quellprojekte beim CMake-Konfigurieren in den Build-Cache. Sie sind keine Git-Submodule des Walker-Projektordners; ihre verwendeten Revisionen stehen ebenfalls fest:

| Bestandteil | Herkunft | Geprüfter Commit | Ablage im aktuellen Build |
|---|---|---|---|
| SNES-Runtime/Runner | [Cellenseres/snesrecomp](https://github.com/Cellenseres/snesrecomp) | `678b0656de909ffb9b762ff32dabc9e13425c811` | `build/linux/_deps/snesrecomp-678b0656de909ffb9b762ff32dabc9e13425c811` |
| Launcher-UI | [mstan/recomp-ui](https://github.com/mstan/recomp-ui) | `b36636d4baf3c166c89f1ce91f16f9b248ca287b` | `build/linux/_deps/recomp-ui-b36636d4baf3c166c89f1ce91f16f9b248ca287b` |

Die Pins kommen aus `CMakeLists.txt`; der Lufia-spezifische Launcher-Overlaypatch liegt in `cmake/Lufia2LauncherFeatures.cmake`. Die Build-Cache-Verzeichnisse sind reproduzierbare Configure-Artefakte, keine dauerhafte Projektablage und werden nicht als zusätzlicher Clone im Walker-Bereich ausgegeben.

## Reproduktion des Checkouts

```sh
mkdir -p projects/lufia2/reference
git clone https://github.com/Cellenseres/Lufia2SNESRecomp.git projects/lufia2/reference/Lufia2SNESRecomp
cd projects/lufia2/reference/Lufia2SNESRecomp
git checkout 8c0c315d036ce38f48c18c1c766c78c7082e180b
git submodule update --init --recursive
```

Danach die beiden Submodule auf die im obigen Tableau aufgeführten Commit-IDs prüfen. Der Superproject-Gitlink legt diese Pins bereits fest.

## Was liegt im Lufia-Projektbereich

- `README.md` ist der Audit-Einstieg und verlinkt auf Umfang und Beleggrenzen.
- `PLAN.md` führt erledigte Analyseschritte, Prüfstatus und offene Arbeit chronologisch fort.
- `research/` enthält Systemberichte, darunter Quellenkarte, Initialisierung/Reset, Events/Quest/Rätsel, Feld/Kollision, Kampf, Party/Wachstum, Zauber/Items, Kapselmonster, Menüs/Speichern, Regionsunterschiede, RNG, Ahnenhöhle und Arek.
- `tests/README.md` beschreibt die vorhandenen, tatsächlich ausgeführten Harness-Prüfungen samt Grenzen.
- `research/project-inventory.md` führt Dateien im Walker-Projekt und unterscheidet sie vom externen Referenzcheckout.

Das Hauptprojekt liegt zusätzlich als echtes, auf den oben genannten Commit gepinntes Git-Submodul unter [`reference/Lufia2SNESRecomp`](reference/Lufia2SNESRecomp) relativ zu `projects/lufia2/`. Dessen beide Submodule werden durch `git submodule update --init --recursive` nachgeladen. So ist der geklonte Arbeitsstand im Walker-Projekt direkt verknüpft, als gepinntes Submodul innerhalb des Lufia-Projektordners. Die Berichte und Werkzeuge liegen im selben Projektordner daneben. Die Forschungsberichte stehen daneben und benennen ihre Fundstellen und Beleggrenzen.

Der im Repository bestätigte `.gitmodules`-Eintrag ist `projects/lufia2/reference/Lufia2SNESRecomp`; der Clone ist damit innerhalb dieses Bereichs versioniert verknüpft. Es gibt keinen zweiten, separat abgelegten Lufia-Clone im CMS-/Walker-Wurzelbereich.

## ROM- und Laufzeitbeleg

Für diesen dokumentierten Arbeitsstand wurde keine ROM-Datei neu eingelesen. In diesem Walker-Unterordner liegt keine USA-ROM; der Git-Checkout enthält die Quellprojekte, aber keine Spiel-ROM. Frühere ROM-Uploads im Chat sind keine beständige Projektdatei und dürfen nicht als verfügbar vorausgesetzt werden. Deshalb trennen die Berichte Quellcodebefunde von ROM-bestätigten Werten und Laufzeitbeobachtungen. Neue ROM-Checksummen oder Laufzeitaussagen nur ergänzen, wenn die konkrete autorisierte Datei im Arbeitsbereich tatsächlich vorliegt und die Prüfung ausgeführt wurde.

## Umfang der lokalen Quellbasis

Der gepinnte Checkout enthält mehr als die C-Analyse, aber keine volle Original-ROM oder extrahierte `gamedata`:

- `recomp/program/usa.asm` und `japan.asm` sind gepflegte Programmlistings einschließlich benutzter Sprungtabellen. Laut `recomp/README.md` wird damit das Programm rekonstruiert; europäische Fassungen verwenden das US-Programm.
- `scripts/program_listing.py` assembliert nur Programbytes. Der Docstring sagt ausdrücklich, dass Grafik, Text, Karten und Sound im erzeugten Image Nullbytes bleiben und dieses Image das Spiel nicht ausführen kann.
- Das Top-Level-README des Quellprojekts bestätigt: Die ROM ist nicht im Repository; die Spieldaten werden beim ersten Start aus einer vom Nutzer gewählten ROM nach `gamedata` extrahiert. `gamedata` ist in `.gitignore` ausgeschlossen.
- `lib/lufia2-decomp` enthält die portable Rekonstruktion plus Quellmetadaten, keine ROM-Datenablage. Viele C-Routinen lesen originale Tabellenadressen (z. B. Eventoffset-/Mapheaderpointer); die Tabellenwerte werden durch das Programmlisting allein nicht bereitgestellt.

**Was ohne ROM weitergeht:** native 65816-Programmlogik, Register-/WRAM-Schreibpfade, Dispatcher und aus Quellcode rekonstruierbare Struktur.

**Was Quellcode-only nicht abschließt:** reale Map-/Event-/Text-/Spellrecord-/Gegner-/Grafik-/Audio-Datenwerte, konkrete Questzuordnungen und ROM-verifizierte Laufzeitpfade. Die bereits dokumentierten historischen Prüfsummen identifizieren die damals geprüften Fassungen, machen die ROMdateien in diesem aktuellen Workspace nicht verfügbar.

Diese Grenze erklärt, weshalb der aktuelle lokale Checkout echte Fortschritte bei Regeln und Callerpfaden erlaubt, während konkrete Questscript- und Reset-Spell-Zuordnungen offen bleiben.
### Datenlayout-Split ohne Payload

`src/lufia2_game_data_layout.h` codiert konsekutive Image-Runs als `Länge << 3 | Typ`; `src/lufia2_game_data.c` verwendet Typen 1–6 als sechs separate gamedata-Dateien. Die Runwerte ermöglichen eine genaue Größeninventur, aber keinen Inhalt der extrahierten Bytes.

| Typ | Laufzahl | Bytes | Laufzeitdatei |
|---:|---:|---:|---|
| 0 | 602 | 197.931 | Programmcode, nicht exportiert |
| 1 | 10 | 283.749 | `text.dat` |
| 2 | 1 | 1.680 | `font.dat` |
| 3 | 8 | 1.226.682 | `graphics.dat` |
| 4 | 3 | 126.618 | `music.dat` |
| 5 | 4 | 661.445 | `maps.dat` |
| 6 | 609 | 124.559 | `tables.dat` |
| **Gesamt** | **1.237** | **2.622.664** | vollständiges US-Image laut Layout |

Die Typ-/Längenkodierung wurde aus den Zahlen in `kGameDataRuns` mit `type = value & 7` und `length = value >> 3` aufsummiert; die Gesamtlänge stimmt mit `LUFIA2_GAME_DATA_IMAGE_SIZE = 0x2804C8` überein. Das Layout enthält außerdem CRC-32-Prüfwerte pro Datendatei. Es enthält keine Nutzdaten, Mapnamen, Scriptbytes oder Tabelleninhalte. Insbesondere die 661.445 Mapbytes und 124.559 Tabellenbytes sind weiterhin ROM-/gamedata-abhängig.
### Vorhandener Runtime-Check für Datenabdeckung

Der Recompiler hat einen eingebauten Diagnosepfad für fehlende exportierte Payload. `LoadFiles` rekonstruiert das Image mit `LUFIA2_GAME_DATA_GAP = 0x42`, kopiert die vorhandenen Text-/Font-/Grafik-/Musik-/Map-/Tabellen-Ranges hinein und markiert deren Bytes in `s_present`. `cmake/Lufia2GameData.cmake` ergänzt den generierten `RomPtr`-Zugriff so, dass ein ungedeckter gelesener Bytewert `0x42` an `Lufia2GameDataCheckRead` geht.

Der Checker protokolliert die 24-Bit-ROMadresse maximal 32 Mal pro Prozess und markiert den gemeldeten Offset danach ebenfalls als gesehen. Das ist ein praktischer Laufzeitindikator für noch nicht exportierte Datenbereiche, aber kein vollständiger Read-Trace: identische Adresse wird nur einmal gemeldet, und nach 32 Meldungen gibt es keine weiteren Logs. Ohne gültige `gamedata` plus emulierten Spielablauf kann er keine Map-/Questlücken aufdecken.

Fundstellen: `src/lufia2_game_data.c` (`LoadFiles`, `PutDataFile`, `Lufia2GameDataCheckRead`), `src/lufia2_game_data.h` (`LUFIA2_GAME_DATA_GAP`) und `cmake/Lufia2GameData.cmake`.
### SNES-Adresse zu Datenrun: kleines Analysewerkzeug

Das neue Tool `tools/map_data_runs.py` liest die `kGameDataRuns`-Metadaten im gepinnten Submodul und mappt LoROM-Adressen auf lineare Imageoffsets, Exporttyp und Runindex. Beispiel:

```sh
python3 projects/lufia2/tools/map_data_runs.py '$CF:FCBC' '$91:B8B5' '$8F:8000' '$95:FA5B'
```

Beim geprüften Layout ergab der Lauf:

| SNES-Adresse | Imageoffset | Exporttyp/Run | Quellzuordnung |
|---|---:|---|---|
| `$CF:FCBC` | `0x27FCBC` | maps, Run 1235 | Kartenheader-Pointertabelle; Tabellenrun umfasst `0x2D6` Bytes (= 242 × 3 Bytes) bis `$CF:FFF1` |
| `$91:B8B5` | `0x08B8B5` | maps, Run 1219 | Map-ID-indexierter 16-Bit-Zeiger auf Objektbedingungsliste in Bank `$91` |
| `$8F:8000` | `0x078000` | graphics, Run 1214 | Eventscriptoffsettabelle laut Feldloader |
| `$95:FA5B` | `0x0AFA5B` | tables, Run 1220 | Spellrecord-Pointertabelle |
| `$85:9EEC` | `0x029EEC` | tables, Run 986 (Typ 6) | Actionrecord-Pointertabelle; offset `0xE9` in Run 986, actual pointer bytes live in omitted `tables.dat` payload |

Die Typnamen sind Exportgruppen aus `gamedata`, nicht sichere Bedeutungen der Bytes: Eine vom Code als Eventscript-Tabelle verwendete Adresse liegt laut Split im Typ `graphics`. Das Tool identifiziert den Storage-Run, nicht die Datenstruktur. Es enthält keine Payload und ersetzt kein ROM-Dekodieren. Die genauere Quellverkettung von Mapheader, Eventscriptbasis und Objektbedingungsliste steht in [Map-/Eventindex](research/map-and-event-index.md). Mit verfügbarer Payload können die konkreten Records gezielt extrahiert und gegen Feld-/Spellcode abgeglichen werden.