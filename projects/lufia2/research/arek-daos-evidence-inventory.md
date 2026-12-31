# Arek/Daos: vorhandene Projektbelege und offene Fragen

**Scope:** gezielte Textsuche und Prüfung der vorhandenen Shrine-/Portnotizen; keine ROM-Byteanalyse in diesem Arbeitsschritt.

## Ergebnis

Im aktuellen Checkout gibt es konkrete Belege für eine Karten-/Assetgruppe „Arek Daos Shrine“ bzw. „Daos Shrine“. Ich fand in den durchsuchten Projekttexten aber keinen zweiten Beleg für Arek als eigenständige Figur, einen zusätzlichen Storyauftritt, einen versteckten Trigger oder ungenutzte Arek-Dialoge.

Das ist ein begrenztes Suchergebnis, kein Beweis, dass solche Inhalte im Original-ROM fehlen: komprimierter Text und Scriptdaten erscheinen nicht zwingend als lesbare Namen in Quelltext oder Metadaten.

## Direkt belegte Projektstellen

- `ENHANCEMENTS.md` führt „Arek Daos Shrine“ als eine der authored Widescreen-Mapgruppen. Das belegt, dass der Port Karten-/Sichtbarkeitsdaten für den Ort enthält; es belegt keinen zusätzlichen Storyauftritt Areks.
- `patches/SHRINE_GRAPHICS.md` sagt, dass fünf Daos-Shrine-Maps Layout, Definitionen, Properties und Pixel der Originalkarten behalten. Die beschriebenen Grafikreparaturen betreffen dagegen Submarine Shrine und Ancient Cave Final Floor.
- `scripts/frue_import.py` führt eine Gruppe von Shrine-Ressourcenindizes zum Import aus Frue Lufia auf. Der Kommentar „Foomy takes the place of Daos“ beschreibt eine Änderung in diesem Fremdpatch-/Importkontext, nicht eine verborgene Funktion in Lufia II USA.
- `scripts/european_import.py` sagt, die Daos-Shrine-Ressourcen seien in der Europa-Version intakt und müssten aus derselben Spielversion übernommen werden. Das ist Asset-/Versionslogik, kein Hinweis auf zusätzliche USA-Storyskripte.

Eine gezielte Suche nach „Arek“, „Arec“ und „Daos“ im lesbaren Workspace fand außer diesen Projekt-/Import-/Patchreferenzen keine Dialog- oder Eventtextpassage. Die Suche erfasst nicht alle möglichen Kodierungen in ROM-Daten.

## Genauere Ressourcenzuordnung

Die Quelltexte erlauben eine präzisere Einordnung der IDs, ohne damit die ursprünglichen Eventinhalte zu belegen:

| US-Ressourcen-ID | Beleg im Projekt | Aussagegrenze |
| --- | --- | --- |
| `0x126–0x12A` (294–298) | `patches/SHRINE_GRAPHICS.md` nennt fünf Daos-Shrine-Maps; dieselben IDs stehen in der `SHRINE`-Menge in `scripts/frue_import.py` und in `SHARED_PICTURES` in `scripts/european_import.py`. | Die Port-/Importpfade behandeln vorhandene Kartenressourcen; daraus folgt keine zusätzliche Szene oder Figur. |
| `0x10E`, `0x130` | `SHRINE_GRAPHICS.md` ordnet diese zwei Ressourcen den Kartenlayer-Reparaturen für Submarine Shrine und Ancient Cave Final Floor zu. | Sie sind keine Arek-Dialog- oder Triggerbelege. |
| `0x147`, `0x15C` | Die Patchnotiz nennt Resource `0x147` für Blockdefinitionen/-eigenschaften und `0x15C` für Tiles. | Grafik-/Tileset-Daten allein belegen keine Storyverwendung. |

`scripts/frue_import.py` überspringt alle neun IDs aus der SHRINE-Menge beim generischen Resource-Import. Sein Kommentar sagt, Frue repariere Bilder und Maps wie der Port. Die Foomy/Daos-Kommentare beziehen sich auf die importierte Frue-Änderung; der Code markiert Foomy als Ersatz für Daos im Fremdpatch-Kontext. `scripts/european_import.py` behandelt die Daos-Ressourcen als in der Europa-Version intakt und übernimmt passende Bild-/Mapressourcen. Keiner dieser Pfade importiert oder ändert dadurch ein USA-Eventskript.

Der BPS-Umfang in `patches/SHRINE_GRAPHICS.md` ist explizit: vier dekodierte Grafikressourcen werden repariert; Scriptdaten, Actorrecords, Paletten, Code und sonstige Nicht-Ressourcendaten bleiben unverändert. Damit kann dieser Portpatch keine zusätzlichen Arek-Trigger in den USA-Eventdaten einführen. Das sagt nichts darüber aus, ob solche Daten im unmodifizierten Original existieren.

## Abgrenzung „Intro“

Die dekompilierte Funktion `Lufia2IntroNmi` bei `$80:92A4` in `lib/lufia2-decomp/src/title/title.c` ist ein enger Logo-/Titelablauf: Scrollzeilen, erstes Logo, Fade-in, Hold, Fade-out, zweites Logo und Abschluss. Dieser Funktionsname ist deshalb kein Beleg für die narrative Eröffnungsszene, in der der Nutzer Arek erinnert. Ein Fehlen von Arek in dieser Logo-State-Machine kann nicht als Beweis gegen einen späteren Erzählauftritt verwendet werden.

## Folgerung

Sicher ist nur: Der Ort ist in Widescreen-/Map- und Assetdaten vertreten. Aus den vorhandenen Textnotizen lässt sich weder ein weiterer Auftritt Areks noch ein geheimer Trigger ableiten. Die Aussage „Arek erscheint nur im Intro“ kann anhand dieser Quellen weder bestätigt noch widerlegt werden.

## Wie sich die Frage belastbar prüfen lässt

1. Die exakte US-ROM lokal verfügbar machen und Prüfsumme dokumentieren.
2. Shrine-Map-IDs und Ressourcenpointer aus Map-/Eventheadern auslesen.
3. Eventlisten sowie Actor-/Object-Scriptreferenzen dieser Maps bis zum terminierenden Datensatz verfolgen.
4. Text-/Eventressourcen durchsuchen, auch wenn Namen nur über komprimierte Texttabellen decodierbar sind.
5. Intro- und Shrine-Scriptreferenzen getrennt vergleichen; unreferenzierte Bytes nur als Kandidaten für Reste markieren, nicht als geplante/geschnittene Szenen ausgeben.

## Quellen

- `ENHANCEMENTS.md`
- `patches/SHRINE_GRAPHICS.md`
- `scripts/frue_import.py`
- `scripts/european_import.py`

Diese vier Dateien beschreiben Port-/Assetarbeit. Keine davon enthält selbst einen vollständigen US-ROM-Eventkatalog.

## Follow-up: exact-name scan of the pinned checkout

I reran the search against the whole materialized checkout at root commit `8c0c315d036ce38f48c18c1c766c78c7082e180b`, using case-insensitive whole-word alternatives for `Arek`, `Arec`, and `Daos` (`rg -ni '\b(arek|arec|daos)\b'`, excluding Git metadata and image/audio/binary payloads). The complete readable-text result is four files: `ENHANCEMENTS.md`, `scripts/frue_import.py`, `scripts/european_import.py`, and `patches/SHRINE_GRAPHICS.md`. The contexts are the authored shrine-area label, a Foomy/Daos comment in the Frue import, a European shrine asset note, and the five-map graphics note. No matching name occurs in the readable decomp source or its metadata.

This confirms the previous bounded project-text result and improves the search scope; it does not search strings encoded inside the US ROM or prove that no script refers to Arek under numeric IDs. `Lufia2IntroNmi` at `$80:92A4` still only establishes the known title-logo state handlers in its reconstructed C path. Unknown state-table targets hand off to the original execution path, so this function cannot rule out narrative content elsewhere.

**Evidence class:** confirmed lexical results in the pinned checkout; original-ROM scene/trigger conclusion remains unknown. **Validation:** source inspection and exact whole-word text search only; no ROM/runtime check.

## Follow-up: raw ASCII scan of opaque project assets

Added `tools/scan_arek_binary_assets.py` to make the binary-side lexical check repeatable. It scans selected opaque asset formats under the pinned upstream checkout (`.bps`, `.ips`, `.bin`, `.png`, `.bmp`, `.raw`, `.dat`, `.sfc`, `.smc`, `.spc`) for raw case-insensitive ASCII fragments `arek`, `arec`, and `daos`, skipping `.git` and `build` directories. The current checkout contains 22 such files (3,506,133 bytes); the scan found zero raw-term-hit files.

This is only a byte-string inventory. It does not decode BPS source/target ROMs, compressions, encoded Japanese text, or pixels, and cannot identify unnamed character artwork. It adds no evidence for or against numeric trigger IDs or a hidden narrative scene. No original ROM is present in the scanned upstream subtree.

Reproduce from the archive root:

```sh
python3 projects/lufia2/tools/scan_arek_binary_assets.py
```

**Evidence class:** confirmed raw ASCII absence in the selected checked-in opaque files only. **Validation:** tool run against the pinned checkout; no ROM/runtime check.

## Map-ID versus resource-ID boundary

The five `0x126–0x12A` values listed by the shrine graphics/import notes are **resource IDs**, not direct map IDs. The source has independent index calculations for those domains:

- `Lufia2FieldInitializeMapEvents` indexes the map event-base table at `$8F:8000` with `map_id * 3` (two-byte offset plus bank byte).
- `Lufia2FieldLoadMapResources` calculates the primary map resource ID as `map_id + $3F`; a separate doubled map-ID table offset selects section flags, and an optional second section has a distinct resource path beginning at `$0162`.

For example, map ID `$4D` selects primary resource `$08C`, while IDs `$E7..$EB` select resources `$126..$12A` respectively. The latter are the five resource IDs named in the shrine graphics notes, so `$E7..$EB` are source-derived candidate runtime map IDs for that five-resource group. This is not a ROM-verified authored assignment or proof those map IDs are reached in play. The event-base table still uses a different `map_id * 3` index; shrine resource IDs must not be substituted directly for event-table indices. A reliable shrine script search still needs exact map-ID event rows and the loaded header/object records and event-list keys. The checked-in `lufia2.l2rooms` asset is host widescreen metadata, has not been validated against the original ROM, and contains no rows for runtime map IDs `$E7..$EB` (its queried keys would be `$E6..$EA`). This metadata gap does not establish that those original maps are missing. The corrected arithmetic narrows candidate map IDs but does not establish a per-map event or Arek appearance.

**Evidence class:** the three index formulas and their distinct consumer tables are source-confirmed; the join from the five shrine resources to runtime map IDs `$E7..$EB` is arithmetic plus port asset evidence, not an extracted original-ROM table. Per-map event pointers and reachability remain data-dependent. **Validation:** static source/assembly-listing inspection only; no hash-matching ROM or runtime comparison.

## Follow-up: candidate map IDs versus checked-in L2RD rows

**Correction to this earlier follow-up:** `Lufia2FieldLoadMapResources` computes primary resource ID `map_id + $3F`, not `map_id * 2 + $3F`. Its code loads the map ID into A, stores a copy at DP `$22`, doubles the DP memory value with `ASL $22` to form the section-flags table offset, then adds `$3F` to the unchanged A. Therefore the five shrine resource IDs `$126..$12A` correspond arithmetically to candidate runtime map IDs `$E7..$EB`.

The host L2RD renderer looks up `runtime_map_id - 1`, so these candidates query keys `$E6..$EA` (230–234). None of those keys appears in the checked-in v6 CSV. L2RD is host widescreen metadata rather than an original-game map catalog; these absent host rows do not show that the original maps are missing, nor establish script contents or Arek appearances. The five-resource to five-map arithmetic remains a candidate relationship from port shrine-resource notes plus the reconstructed loader formula, not an original-ROM table extraction.

To establish the shrine event route, the next required evidence remains the exact US event-base table rows for `$E7..$EB`, then each original map header, loaded actor/object records, and their event-list keys. The workspace's generated program image is code-only and fails the embedded L2RD reference checksum, so this crosswalk stops at source-derived candidates; see the [ROM image check](rom-image-availability-and-checksum.md).

**Evidence class:** confirmed source arithmetic; `$E7..$EB` are candidate map IDs by joining that arithmetic to the five resource IDs in the shrine graphics notes. The missing L2RD keys are confirmed host-asset facts, not evidence of original map absence. Event pointers, authored reachability, and story meaning remain unknown. **Validation:** source/assembly-listing inspection, deterministic CSV lookup, and synthetic extractor tests; no hash-matching ROM/runtime comparison.

## Follow-up: public disassembly data availability

I checked the public `verdite-project/lufia-2-disasm` reference through its tracked recursive Git tree and map-format docs. The docs say the game has maps `$02..$F1`, keep map records in per-map blocks, and store map-logic programs in separate per-map files. The published `db/assets/maps.txt` manifest references build outputs such as `assets/maps/Record_E7.bin` through `Record_EB.bin`, but those extracted map assets are not present in the tracked tree; the manifest is generated when the formats tool runs against a ROM. The public map-logic docs likewise describe `assets/logic/maps/XX.txt` as extracted program files, which are not present in the tracked tree.

Therefore, that public reference can corroborate the formats and address model but cannot supply the `$E7..$EB` record contents or event programs in this workspace. A fresh local search also finds no `.sfc` or `.smc` file under `/workspace`. The exact shrine event-base rows, map header records, actor/object lists, and any script/text references to Arek remain data-blocked; the `$E7..$EB` candidates must not be treated as confirmed shrine scene IDs or evidence of an Arek appearance.

**Evidence class:** confirmed repository-tree and workspace-file availability facts; original map/event contents remain unknown. **Validation:** GitHub recursive tree and public `docs/map.md` / `docs/map-logic.md` inspection, plus local extension search; no ROM or extracted script data was fetched.
