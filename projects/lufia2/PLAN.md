# Lufia II – laufender Codex-Auftrag

## Ziel

Rekonstruiere die Spielregeln und Abläufe so gründlich, dass daraus später ein eigenständig programmiertes 2D-Rollenspiel entstehen kann. Gesucht ist eine technische Implementierungsgrundlage, kein Spielerhandbuch. Eine 3D-Umsetzung gehört nicht zum Umfang.

Dieser Plan ist die Arbeitsanweisung für die Fortsetzung des Projekts im Codex-Chat. Er wird mit jedem belegten Fortschritt aktualisiert.

## Arbeitsregeln

- Die USA-Fassung ist die erste Referenz. Japan und Deutschland werden getrennt geprüft.
- Jede Regel braucht konkrete Fundstellen im Referenzcode und einen klaren Belegstatus.
- **Codeverifiziert** bedeutet, dass die relevante Routine im Referenzprojekt als geprüft ausgewiesen ist; die Regel muss trotzdem verständlich nachvollzogen werden.
- **Ablauf nachvollzogen** bedeutet, dass Auslöser, Berechnung und Zustandsänderungen Schritt für Schritt beschrieben sind.
- **Im Original beobachtet** bedeutet, dass das Verhalten an einem konkreten Spielzustand geprüft wurde.
- **Offen** bedeutet, dass die Belege nicht ausreichen.
- Fakten, Schlussfolgerungen und offene Fragen werden sichtbar getrennt. Unbekannte Regeln werden nicht ergänzt oder geraten.
- Für jede fertige Mechanik werden Auslöser, Voraussetzungen, Eingaben und Werte, Berechnung/Ablauf, Ergebnis, Nebenwirkungen, Sonderfälle, Regionen, Quellfundstellen und Belegstatus dokumentiert.
- Referenzquellen dienen dem Verständnis. Kein fremder Quellcode, keine ROM-Dateien und keine extrahierten Originalressourcen werden in dieses öffentliche Repository kopiert. Dokumentiert werden funktionale Regeln und eigener Pseudocode.
- Änderungen bleiben unter `projects/lufia2/`, auf einem Aufgabenbranch und in einem Pull Request. Nicht mergen oder deployen.

## Vollständigkeits-Checkliste

| Bereich | Implementierungsziel | Status |
|---|---|---|
| Quellen- und Versionskarte | Quellstand, ROM-Kennungen, Modulzuordnung und Grenzen der Belege | USA-ROM erkannt und Ressourcencheck bestanden; Japan-ROM erkannt, Regionsanalyse offen; übrige Systeme offen |
| Zufallssystem | Zustand/Seed, Zufallsbereich, Tabellen, Aufrufreihenfolge und Verbrauch | Kernfunktionen in einem temporären C-Harness geprüft; Seedquelle und vollständiger spielweiter Verbrauch offen ([research/rng.md](research/rng.md)) |
| Ahnenhöhle / Ancient Cave | Eintritt, Reset, Stockwerksgenerator, Räume, Verbindungen, Treppen, Objekte, Truhen, Beute, Tod und Verlassen | Phasenfolge, Zähler, Itemfilter, USA-Beutetabellen und Loot-Schwellen geprüft; Graph, Objekttabellen, vollständiger RNG-Trace und Persistenz offen ([research/ancient-cave.md](research/ancient-cave.md)) |
| Quests und Story-Fortschritt | Haupt- und Nebenquests, Questflags, Voraussetzungen, Reihenfolge, Wiederholungen, Belohnungen und Folgen | allgemeine Event-/Textflagpfade und Condition-Branches dokumentiert; konkrete IDs, Ortszuordnungen und vollständige Ketten offen ([research/quests-and-story.md](research/quests-and-story.md)) |
| Ereignisse und Rätsel | Auslöser, Bedingungen, Schalter/Flags, Objekte, Rätselzustand, Lösung, Fehlschläge und Folgen je Ort | VM/Caller-Kontexte und USA-ROM-Index geprüft; in der Secret Skills Cave Arrow-Schalter, Säule/Bodenplatte/Tür und RESET im Original beobachtet; übrige Quest-/Rätselzuordnung offen ([research/events-and-puzzles.md](research/events-and-puzzles.md)) |
| Initialisierung, Reset und Wiederherstellung | Spielstart, neues Spiel, Laden, Kartenwechsel, Ereigniszustand, Rast/Heilung, Niederlage, Ahnenhöhle und Wiederaufnahme | Boot-, Feldszene-, Save-/Load-, Recovery-, Karten-Event- und Höhlenroutinen erfasst; komplette Aufrufer-/Lebenszyklusmatrix offen ([research/initialization-and-resets.md](research/initialization-and-resets.md)) |
| Feldbewegung und Kollision | Eingaben, Tile-Prüfung, Bewegung, Übergänge und Sonderfälle | Spieler-Schritt/Probe, Spanbedingungen, Masken und Block-/Commit-Zweige quellseitig verfolgt; echte Attributdaten, Maskensemantik, Triggerfolge und Laufzeitpfade offen ([research/field-and-collision.md](research/field-and-collision.md)) |
| Kampf | Zugreihenfolge, Aktionen, Treffer, Schaden, Status, Gegner-KI und Ergebnis | Zielwirkungs-Reihenfolge, HP-/MP-Clamps, Skalierung, Battler-Scriptresolver, VM-Opcodefetch und Script→Actiondispatch bis zum Actiontyp/Handler quellseitig nachvollzogen; konkrete Enemy-Scriptbytes, Tabellen und Laufzeitpfade offen ([research/battle.md](research/battle.md)) |
| Gruppe und Wachstum | Erfahrung, Levelgrenzen, Werte, Zufalls-/Tabellenwachstum und Grenzen | 24-Bit-EXP-Kurvenformel, Level-Up-Schleife und Stat-Growth-Ablauf quellseitig nachvollzogen; Charaktertabellen und genaue Statkurven offen ([research/party-and-progression.md](research/party-and-progression.md)) |
| Ausrüstung, Gegenstände und Zauber | Nutzung, Ziele, Kosten, Wirkungen, Status und Ausrüstungswechsel | Itemrecordlayout, Inventarmenge, sechs Ausrüstungsslots und Modifier-Rebuild quellseitig verfolgt; Wirkwerte, Restriktionen, Shops, Zauber und ROM-Tabellen offen ([research/items-magic-equipment.md](research/items-magic-equipment.md)) |
| Kapselmonster | Werte, Formen, Entwicklung, Erfahrung, Fähigkeiten und Kampfeinbindung | Record-/EXP-/Fähigkeits-/Wachstumsroutinen sowie Feeding-/Formwechsel-Kontrolllogik quellseitig nachverfolgt; ROM-Tabellenwerte und Laufzeit offen ([research/capsule-monsters.md](research/capsule-monsters.md)) |
| Menüs und Speichern | Bedienabläufe, Zustände, Speicherformat und Laden | vier 0x800-Byte-Slots, Header/Seed/Checksumme, RNG-Stream, innerer Record, Vorschau und Gesamtlöschpfad quellseitig verfolgt; sichtbare Feldbedeutungen und Restore-Laufzeit offen ([research/menus-and-save.md](research/menus-and-save.md)) |
| Regionsvergleich | Abweichungen und Gemeinsamkeiten USA/Japan/Deutschland | Japan-Programmpfad, 112 Adressmappings und fünf RAMverschiebungsbereiche sowie europäischer US-Codepfad festgehalten; ROM-Daten-/Gameplayvergleich offen ([research/region-differences.md](research/region-differences.md)) |

Ein Bereich gilt erst als implementierungsbereit, wenn die Regeln mit Quellen belegt, die Zustandsänderungen beschrieben und die noch offenen Ausnahmen ausdrücklich markiert sind. Ein bloßer Dateiname oder eine als geprüft markierte Quellfunktion reicht dafür nicht.

## Reihenfolge der Analyse

1. Die vorhandenen Aussagen in `README.md` gegen den konkreten Stand der Referenzquellen prüfen und eine Quellenkarte erstellen.
2. Zufallssystem und Ahnenhöhle vom RNG-Einstieg bis zu den wesentlichen Ergebnissen verfolgen. Generatorphasen und Reihenfolge der Zufallsaufrufe festhalten.
3. Ereignis-VM, Skriptauslöser und Bedingungsarten rekonstruieren; danach Questketten und Rätsel je Karte mit Voraussetzungen, Zustandsänderungen und Folgen katalogisieren.
4. Initialisierungs- und Resetpfade quer durch Spielstart, Laden, Kartenwechsel, Rast/Heilung, Kampf/Niederlage, Ahnenhöhle und Speicherstände verfolgen.
5. Kampf, Feld und Kollision, Gruppe/Wachstum, Ausrüstung, Gegenstände, Zauber, Kapselmonster, Menüs und Speichern in derselben Belegform rekonstruieren.
6. Japanische und deutsche Fassung gezielt mit der USA-Referenz vergleichen; ungeprüfte Bereiche offen lassen.

## Vorgesehene Forschungsdateien

- `research/source-map.md`
- `research/rng.md`
- `research/ancient-cave.md`
- `research/events-and-puzzles.md`
- `research/quests-and-story.md`
- `research/initialization-and-resets.md`
- `research/field-and-collision.md`
- `research/battle.md`
- `research/party-and-progression.md`
- `research/items-magic-equipment.md`
- `research/capsule-monsters.md`
- `research/arek-and-arek-daos-shrine.md`
- `research/party-and-progression.md`
- `research/menus-and-save.md`
- `research/region-differences.md`

Dateien werden ergänzt, sobald belastbare Befunde vorliegen; leere Platzhalter gelten nicht als Fortschritt.

## Arbeitsprotokoll

Für jeden abgeschlossenen Schritt werden Datum, betroffene Systeme, geänderte Dateien, geprüfter Quellstand, Belegstatus und offene Punkte festgehalten. Prüfergebnisse werden nur genannt, wenn die Prüfung für den konkreten Stand tatsächlich ausgeführt wurde.

### Arbeitsprotokoll am 2026-11-20

- Systeme: Quellenstand, RNG und Ahnenhöhle.
- Geänderte Dateien: `README.md`, `PLAN.md`, `research/source-map.md`, `research/rng.md`, `research/ancient-cave.md`.
- Geprüfter Quellstand: `Lufia2Decomp` `cc7e14744606e2e3b642101e8d440d8cc0e1f98f`; dieser Commit stimmte mit `main` auf GitHub überein. Der Aufgabenbranch stand vor den Änderungen auf `78fcea6ccbf828aa09f04b14949ffbeefe5de0da`.
- Belegstatus: RNG- und Höhleneinstiege sind im Referenz-Metadatenindex `verified`; Kernabläufe sind aus den Fundstellen nachvollzogen. Keine Original-ROM-Beobachtung.
- Tatsächlich ausgeführte Prüfungen: Python `tomllib` zählte 2.305 Funktionsdatensätze mit Status `verified`. Quellaufrufe und Generatorphasen wurden per Textsuche und Quelltextlektüre verfolgt. Keine Laufzeittests oder ROM-Differenztests ausgeführt.
- Offen: Seedherkunft und Aufrufer, ROM-Tabellenwerte, vollständiger bedingter RNG-Trace, Raumgraph-/Formregeln, Exit-/Niederlagen-Persistenz, Japan-/Deutschlandvergleich.

### Ergänzende ROM- und Laufzeitprüfungen am 2026-11-20

- Eingaben: USA-ROM, 2.621.440 Byte, SHA-256 `7c34ecb16c10f551120ed7b86cfbc947042f479b52ee74bb3c40e92fdd192b3a`; Japan-ROM, 2.621.440 Byte, SHA-256 `f62df5ffda3042b7d7717cb49be1029defa0de28191a8c66e380d1c9adbebc6f`. Die dritte Datei wurde als DEGAS-Bitmap erkannt.
- ROM-Prüfung: Das US-spezifische Werkzeug dekodierte 680 von 680 Ressourcen der USA-ROM. Es weist die Japan-ROM wegen des Regionslimits zurück.
- C-Laufzeitfälle: `RandomScale` 65.536, `CaveRandomBelow` 65.536, `CaveRandomIndex` 32.768 und `CaveRandomMean` 458.752 Fälle. Zusätzlich stimmten Seedroutine und erster anschließender Rohbyte für alle 256 Seedbytes bei D=0 mit einer unabhängigen Referenzberechnung überein.
- Grenzen: Der temporäre Harness testete rekonstruierten C-Code gegen Formeln. Er führte keine Original-ROM-Maschinencodepfade aus. `ctest` fand im öffentlichen Referenzcheckout keine Tests. Der strenge GCC-14-Build scheiterte an zwei `-Wimplicit-fallthrough`-Warnungen in `src/battle/battle_targets.c` bei den Zeilen 160 und 170. Der vollständige Release-Build gelang mit `LUFIA2_WARNINGS_AS_ERRORS=OFF`. `python3 scripts/metadata_index.py --check` bestand.
- Offen: ROM-Differenztests, Spielbeobachtungen, Japan-/Deutschlandvergleich, Seed-Aufrufpfad, vollständiger RNG-Verbrauch und Raumgraph.

### Gesamtumfang präzisiert am 2026-11-20

- Auftrag: vollständige technische Analyse des Spiels, einschließlich Quests und Story-Fortschritt, Rätseln und Karteninteraktionen sowie aller Initialisierungs-, Reset-, Heilungs-/Rast-, Lade- und Wiederherstellungspfade.
- Geänderte Dateien: `PLAN.md`, `README.md`, `research/events-and-puzzles.md`, `research/initialization-and-resets.md`.
- Geprüfter Quellstand: Lufia2Decomp `cc7e14744606e2e3b642101e8d440d8cc0e1f98f`.
- Belegstatus: Ereignis-VM-Grundstruktur sowie Reset-/Wiederherstellungsroutinen für Boot, Feldszene, Standarddatensätze, Save/Load, HP/MP-Recovery, Karten-Events und Ahnenhöhle aus den US-Quellen nachvollzogen. Konkrete Questketten, Rätsellösungen, weitere Funktionsaufrufer und die spielweite Lebenszyklusmatrix bleiben offen.
- Prüfungen: gezielte Quelltextlektüre und Abgleich ausgewählter Funktionen mit `metadata/functions.toml`; `git diff --check` ausgeführt. Keine neuen ROM- oder Laufzeitprüfungen in diesem Schritt.

### Ereignis- und Rätselindex am 2026-11-20

- Systeme: Kartenkopf-/Eventtabellen, Feldtrigger, Kartenereignis-VM-Aufrufverträge.
- Geänderte Dateien: `README.md`, `PLAN.md`, `research/events-and-puzzles.md`.
- Geprüfter Quellstand: Lufia2Decomp `cc7e14744606e2e3b642101e8d440d8cc0e1f98f`; bereitgestellte USA-ROM SHA-256 `7c34ecb16c10f551120ed7b86cfbc947042f479b52ee74bb3c40e92fdd192b3a`.
- Belegstatus: Map-Header-Tabelle `$CF:FCBC` lieferte 242 zusammenhängende gültige IDs (0–241), ID 242 war ungültig. Der 3-Byte-Eventzeigerindex ab `$8F:8000` enthielt in diesem Bereich 146 nichtleere Eventblöcke; in den Listen wurden 825 Schlüssel-/Skriptverweise gezählt. Map 5 bestätigt als Probe die Basis `$8F:82D6`. Aufruferregister für Kartenstart, Objekt-/Akteurinteraktion, Zellaktion, Gegenstand, Kampf-Rückkehr, Schrittprobe und ausstehende Trigger wurden verfolgt. Der Bestand sagt noch nicht, welche Orte, Quests oder Lösungen die Skripte darstellen.
- Tatsächlich ausgeführte Prüfungen in diesem damaligen Teilschritt: Quelltextlektüre und direkter, nicht schreibender ROM-Tabellenparser; alle untersuchten Listen endeten mit dem erwarteten Terminator. Kein ROM-Code ausgeführt und noch kein Originalspielablauf beobachtet. Der anschließende Laufzeiteinstieg ist im folgenden Arbeitsprotokoll festgehalten.
- Offen: Karten-IDs Orts-/Szenenbezeichnungen zuordnen, Ereignisskripte und Textskripte in eigene Ablaufbeschreibungen übersetzen, Questflags und konkrete Rätselbedingungen pro Ort zusammenführen, weitere Spielabläufe beobachten und anschließend Japan/Deutschland vergleichen.

### Original-ROM-Laufzeit gestartet am 2026-11-20

- Systeme: Emulatorstart, Speicherplatzauswahl, neuer Spielstart und Dialogeingabe der USA-Fassung.
- Geänderte Dateien: `README.md`, `PLAN.md`, `research/events-and-puzzles.md`.
- Laufzeit: RetroArch 1.20.0 mit BSNES Mercury v0.94 Performance; offizielle Debian-Pakete nur nach `/tmp/lufia-runtime/` entpackt. USA-ROM SHA-256 `7c34ecb16c10f551120ed7b86cfbc947042f479b52ee74bb3c40e92fdd192b3a` direkt geladen; Save-/State-Verzeichnisse lagen ausschließlich unter `/tmp`.
- Beobachtet: vier freie Speicherplätze; „Start“ führte in die erste Dialogszene mit Maxim und Tia. `Return` wählte den Start, `x` (A-Taste laut RetroArch-Belegung) führte den Dialog weiter. Damit sind Spielstart und Tastatureingabe als Laufzeitpfad bestätigt.
- Prüfgrenzen: Nur der Einstieg wurde beobachtet. Keine Questflags, Rätsel, Save/Load-, Reset-, Heilungs- oder Niederlagepfade geprüft. Audio nicht geprüft. Keine ROM-Datei, Emulatorbinary, Save-Datei oder Bildschirmaufnahme im Repository.
- Umgebungsweg: Die CUA-Bridge scheitert weiterhin mit `the gaas-browser node_repl sandbox cannot be disabled`; der bereits laufende X11-Desktop war direkt erreichbar und ließ sich über XTest bedienen. Das löst den Runtime-Blocker für weitere interaktive Beobachtungen.
- Offen: echte Quest-/Rätselabläufe, Reset-/Wiederherstellungsmatrix, tiefergehende Spieltests, Regionsvergleich und weitere Gameplay-Systeme.

### Originalspiel: Secret Skills Cave am 2026-11-21

- Systeme: Feldbewegung und Raumwechsel, Kampf-Grundablauf, Skill-Auswahl und Pfeil, Fernschalter/Brücke, Bodenplatte/Tür sowie Höhlentutorial.
- Laufzeit: USA-ROM mit derselben isolierten RetroArch-/BSNES-Umgebung wie oben. Die 2×-Schnellvorlauftaste wurde beim Navigieren verwendet. Spielstände und Screenshots blieben unter `/tmp/lufia-runtime/`; ein Zwischenstand vor dem offenen Höhlentor liegt dort als `checkpoints/room3-door-open.state`.
- Beobachtet: Der alte Mann schickt den Spieler südlich aus Elcid zur Höhle. In der Secret Skills Cave sagt er, Gegner bewegten sich nur bei Bewegung des Spielers, einzelne Gegner könnten zwei Schritte pro Spielerschritt machen und mehrere Gegner könnten den Spieler einkreisen. Ein Red Jelly wurde mit einem normalen Angriff in einem Treffer besiegt und gab 2 EXP.
- Beobachtet: Im zweiten Raum erklärt der Alte Select zur Skill-Auswahl und Y zum Einsatz von Arrow; der Text sagt, Arrow lähme Gegner vorübergehend, ein Zusammenstoß mit einem gelähmten Gegner starte keinen Kampf und Skills gingen nicht aus. Die Lähmung wurde in diesem Lauf nicht selbst vorgeführt; stattdessen kam es zu einem zweiten Red-Jelly-Kampf.
- Beobachtet: Im Hubraum veränderte ein mit ausgewähltem Arrow getroffener Schalter sichtbar seine Ausrichtung und fuhr eine unterbrochene Brücke aus. Beim späteren Navigieren war die Brücke wieder geschlossen; Auslöser und Dauer dieses Zustandswechsels sind nicht isoliert.
- Beobachtet: Eine Bodenplatte öffnet die zuvor geschlossene Nordtür. Im kontrollierten erneuten Versuch schloss die Tür im nächsten Screenshot nach Verlassen der Platte wieder; ein früherer Screenshot hatte sie unmittelbar nach dem Schritt noch offen gezeigt. Die genaue Schließverzögerung ist nicht in Frames gemessen. Der erste Eintrittsversuch ergab eine schwer erkennbare Raum-/Kameraansicht; beim späteren Durchlauf mit der auf der Platte abgestellten Säule passierte Maxim die Tür sichtbar. Die genaue Zielkarte ist noch nicht mit Karten-ID und Ereignisskript verknüpft.
- Beobachtet: Der Spieler konnte eine Säule nur mit gleichzeitigem Aktionsknopf und Richtung bewegen. Von der Südseite nach Norden auf die Bodenplatte geschoben, hielt sie den Durchgang offen, auch nachdem der Spieler die Platte verließ. Der offene Durchgang ließ sich passieren.
- Beobachtet: Der Alte vergab danach den Reset-Zauber. Im Hauptmenü unter „Spell“ stand „Reset“ mit Kosten 0; der Zauber ließ sich ausführen. Danach stand Maxim an einem anderen Punkt desselben Höhlenabschnitts, die Säule war an ihrer Ausgangsposition und der zuvor offene Durchgang war geschlossen. Die MP-Anzeige blieb bei 0/0. Die genaue Rückkehrkoordinate und Gegnerwirkungen sind noch nicht geprüft.
- Neu im erneuten Durchlauf nach Reset: Der Alte sagte beim Ansprechen „Good. Go upstairs now.“ Danach war ein größerer Raum mit Nordtor, Ostausgang, Bodenmarkierungen und Säule sichtbar. Die Bodenplatte öffnete das Nordtor nur während Maxim darauf stand; die Säule im zurückgesetzten Raum ist noch nicht neu auf die Platte geschoben.
- Bedienungsbefund: Die Select-Schnellwahl zeigt „Arrow“ als Feldwerkzeug; „Reset“ steht in der Spell-Liste des Hauptmenüs. Diese zwei Auswahlwege sind getrennt.
- Grenzen: Die Lähmung durch Arrow, Reset-Verhalten bei Gegnern, sämtliche Raumobjekte und Questflags sowie exakte Koordinaten/Scriptbedingungen sind nicht vollständig geprüft. Die Laufzeitbeobachtung deckt nur den Secret-Skills-Cave-Abschnitt ab und ist kein vollständiger Spieldurchlauf.
- Offen: Höhlenabschnitt nach dem Reset erneut lösen und beenden; insbesondere Säulenweg und Nordtor im größeren Raum kartieren; weitere Rätsel und Story-Questketten im Original verfolgen; Zustandsänderungen mit USA-ROM-Skripten und Referenzcode verknüpfen.

### Wiederhergestellter Checkout und Buildprüfung am 2026-12-28

- Ablage: `Gravarium/Arcanorum-worker` auf Branch `codex/lufia2-project-area-20261120`, ausschließlich unter `projects/lufia2/`. Keine Änderung an Arcanorum-CMS-Dateien, kein Merge nach `main`.
- Lokale Referenzquelle wiederhergestellt: öffentliches `Cellenseres/Lufia2SNESRecomp`, Branch `main`, Checkout-Commit `8c0c315`. Eingebundene Submodule: `Lufia2Decomp` bei `91041650eadc44c80801a24eca026ecf43689590` und `snesrecomp-platform` bei `25dc98101fa9fdc1aead9c8c0c75c154cf1958b6`. Diese Revisionen bezeichnen den in diesem Workspace wiederhergestellten öffentlichen Checkout, nicht die ältere, in den vorherigen Forschungseinträgen festgehaltene Referenzrevision.
- Die generierte Decomp-Abdeckungsinventur zählte 2.307 Funktionen, alle als `verified` und `selected`, ohne nicht zugeordnete Bindings. Der native CFG-Lauf meldete 34 Wurzeln, 1.552 exakte Varianten und 100.980 Kanten; 1.521 Varianten waren AOT-fähig, 31 LLE-only. Der Emitter meldete 1.543 exakte AOT- und 9 LLE-Varianten. Das sind Inventar-/Generierungsbefunde, kein Nachweis vollständiger Spielabdeckung oder Verhaltensgleichheit.
- Buildumgebung: CMake/Ninja und minimale Rust/Cargo-Toolchain wurden benutzerlokal installiert. Der native Analyzer und die Codegenerierung liefen erfolgreich. Die erste Linux-Konfiguration scheiterte ohne X11/Wayland-Entwicklungsbibliotheken. Danach wurde der dokumentierte SDL-Konsolenmodus (`SDL_UNIX_CONSOLE_BUILD=ON`) verwendet; fehlende OpenGL-Entwicklungsdateien samt Laufzeitbibliotheken wurden ohne Systeminstallation nach `build/local-deps/root/` entpackt und CMake auf diese lokalen Pfade verwiesen. `cmake --build build/linux --parallel 4` bestand vollständig und linkte `Lufia2Recomp` (Ninja-Ausgabe: 1.494/1.495, Exitcode 0). `ctest --test-dir build/linux --output-on-failure` lief mit Exitcode 0, meldete aber `No tests were found!!!`; dieser Checkout registriert keine CTests. Der Build ist ein Konsolen-/Dummy-/Offscreen-Build und beweist keine Desktopdarstellung oder Laufzeitgleichheit. Die lokal entpackten Pakete und Builddateien sind nicht im Walker gespeichert.
- Voriger, nicht im Git gesicherter Capsule-Teilschritt (aus der letzten Sitzungsnotiz, hier nicht reproduziert): `party_menu_test.c` prüfte Status/Form/Item-Adressberechnung für IDs 0–6, EXP-Grenze bei Level 98/255 (`$98967F`), Save-Offets und Flag-Clear, synthetische Datensatzzeiger sowie Live-/Save-Roundtrip für Level, EXP und fünf Stats; dazu kam ein Ability-Mask-Shift-Fixture. `save_slot_checksum_test.c` prüfte 16 synthetische Pack/Unpack-Roundtrips für 23-Byte-Kapselmonstersätze. Der damalige Linux-Build meldete 31/31 CTests und `git diff --check` sauber. Diese Testdateien und der damalige uncommittete Checkout sind nicht in GitHub enthalten; die 31/31-Angabe ist für den jetzigen Commit nicht reproduziert. Der Workspacewechsel hat nicht commitete lokale Dateien nicht mitgenommen.
- Aktueller Capsule-Harness: `projects/lufia2/tests/capsule_resume_test.c` wurde mit `cc -std=c11 -Wall -Wextra -Werror` gegen das aktuelle `liblufia2_decomp.a` kompiliert und lief mit **178 Checks bestanden**. Geprüft wurden sieben IDs für Offsets, Load-/Store-Roundtrip mit Level, 24-Bit-EXP und fünf Stats, Arbeits-Statclear, EXP-Cap bei Level 98/255, Formindex/Recordpointer für IDs 0–6 und Formen 1–4, Ability-Masken für Formen 1–4 sowie drei synthetische Unlock-Fälle (freigeschalteter Recordeintrag, fehlender Eintrag, Bit bereits gesetzt). Der synthetische Harness ist in GitHub gesichert; Wiederholungsbefehl und Grenzen stehen in `projects/lufia2/tests/README.md`. Er ist nicht CTest-registriert und nutzt keine echten ROM-Tabellen. Ein anfänglicher Harness-Fehler verwechselte Levelstart-EXP `$7E:113E` mit Level-EXP `$7E:1141`; `wram.h` bestätigte die getrennten Felder, danach bestanden die korrigierten Checks.
- Die separat hochgeladene USA-ROM lag in diesem Workspace nicht als Eingabedatei vor. Die Generierung verwendete das im Projekt vorhandene Programmquellmaterial; daraus folgt kein neuer ROM-Prüfsummen-, Originalcode-Laufzeit- oder ROM-Differenznachweis. Keine ROM-Datei, kein Originalcode und keine extrahierten Originalressourcen wurden in den Walker kopiert.
- Nächste Schritte: den fehlenden 23-Byte-Speicherslot-Pack/Unpack-Test wiederherstellen und beurteilen, ob der Standalone-Harness in einem geeigneten Testziel registriert werden kann; die Ability-IDs zu echten Namen/Schwellen zuordnen und Feeding-/Formtabellen weiter auswerten; eine interaktive Desktop-Konfiguration mit X11/Wayland-Entwicklungsbibliotheken versuchen, damit der Konsolenbuild nicht als GUI-Laufzeitnachweis stehen bleibt. Danach weitere offene Spielsysteme systematisch dokumentieren und alle Laufzeitbehauptungen von synthetischen Quelltests getrennt halten.


### Capsule-Fütterungspfad am 2026-12-29

- Geprüfter Quellstand: `Lufia2SNESRecomp` `8c0c315`; Submodul `Lufia2Decomp` `91041650eadc44c80801a24eca026ecf43689590`.
- Geänderte Datei: `research/capsule-monsters.md`; Statuszeilen in `README.md` und `PLAN.md` aktualisiert.
- Ablauf nachvollzogen: Sondernahrungs-Klassifizierung, Form-5-Sonderzweig, normale Nahrungstierwahl anhand 16-Bit-Schwellen, Meter-/Tierpfad und Formfortschritt bei Vergleich mit `$20`. Die ROM-Bytes der Tabellen waren nicht verfügbar; konkrete Schwellen, Itemzuordnung und sichtbare Bedeutung bleiben offen.
- Keine neue ROM-Prüfung, keine Laufzeitbeobachtung und keine neuen Harness-Tests in diesem Teilschritt. Die zuvor dokumentierten 178 synthetischen Prüfungen ändern diesen Belegstatus nicht.
- Nächste Schritte: Tabellen mit der exakten USA-ROM abgleichen, WRAM-Meterzellen zuordnen und Grenzfälle gezielt testen; danach den Save-Slot-Pack/Unpack-Harness erneut aufbauen.


### Arek-/Schrein-Spur am 2026-12-29

- Geprüft: `ENHANCEMENTS.md`, `src/lufia2_map_names.c`, `lib/lufia2-decomp/src/text/scene_text_resources.c` sowie verfügbare ROM-Dateien im Workspace.
- Befund: Neben der Widescreen-Kartenabdeckung wurde der externe Lufia-Forge-Index (Commit `d3bbf3194b3e642b5c487ac645711fa9eed39d10`) geprüft: Introflag `0x7B` ist Map `0x02`/Schrein Szene 01 zugeordnet; Flag `0x59` ist als „Met Arek“ für Tower of Truth 6F, Map `0xBD`, Talk `0x12` indexiert. Das spricht für ein späteres Arek-bezogenes Storyereignis. Sprecher-/Sprite-Rolle und ROM-Daten sind noch nicht lokal geprüft; dies ist keine Bestätigung eines geheimen oder ungenutzten Triggers. Im Workspace lag keine `.sfc`-/`.smc`-Datei vor.
- Geänderte Walker-Datei: `research/arek-and-arek-daos-shrine.md`; nächste Prüfung ist der direkte ROM-Abgleich von Map `0xBD`/Talk `0x12`/Flag `0x59` samt Actor-/Sprecherrolle sowie der Introsequenz Map `0x02`/Flag `0x7B`.
- Grenzen: keine ROM-Bytes analysiert, kein Eventpfad ausgeführt, keine Originalspielbeobachtung. Areks späterer Auftritt bleibt offen.


### Karten-Event-Reset: Direct-Page-Bedingung am 2026-12-29

- Geprüfter Quellstand: `Lufia2SNESRecomp` `8c0c315d036ce38f48c18c1c766c78c7082e180b`; Submodul `Lufia2Decomp` `91041650eadc44c80801a24eca026ecf43689590`.
- Geprüft: `src/field/field_event_reset.c`, `src/field/field_map_install.c` und `src/system/wram.h`.
- Befund: `$83:B581` schreibt in 48 Bytes ab `$7F:D104`, vier 64-Byte-Eventpunktarrays ab `$7F:D1A3` bis `$7F:D2A2` und erneut 32 Eventwertbytes ab `$7F:D114`. Die Store-Werte werden durch `TDA` gebildet; D wird in der Funktion nicht geprüft oder gesetzt. Die Behauptung, alle Arrays seien mit Null initialisiert, benötigt daher einen belegten D=0-Callerpfad.
- Doku erweitert: `research/initialization-and-resets.md`. Keine Tests ausgeführt; Quelllektüre allein.
- Offen: vollständige CPU-/Direct-Page-Invariante durch sämtliche Map-Installationscaller verfolgen und gegebenenfalls das Audit-Pseudocode entsprechend einschränken.


### Bridge-Invariante für Karten-Event-Reset am 2026-12-29

- Nachprüfung von `src/decomp_bridge/actor_bridge.c`: `Lufia2DecompBridge_83B581` führt die C-Rekonstruktion nur bei PB=$83, M=8, X=16, D=0 und gültigem Stack aus; sonst läuft der Originalpfad weiter.
- Präzisierung: Die C-Funktion überträgt D nach A, doch der akzeptierte Recompilerpfad garantiert D=0. Die Nullsetzung ist damit für diesen Bridgepfad belegt. Für beliebige native Originalpfade ist das keine separate Laufzeitmessung.
- Geänderte Datei: `research/initialization-and-resets.md`. Keine Tests ausgeführt.


### Save-SRAM-Stream und Fehlerpfad am 2026-12-29

- Geprüfter Quellstand: `Lufia2SNESRecomp` `8c0c315d036ce38f48c18c1c766c78c7082e180b`; Submodul `Lufia2Decomp` `91041650eadc44c80801a24eca026ecf43689590`.
- Geprüft: `src/system/save.c`, `save_file_check.c`, `save_state_pack.c`, `save_state_restore.c`, `save_record_checksum.c`, `system/wram.h`.
- Befund: vier Slots zu je 0x800 Bytes, Header/Seed/16-Bit-Prüfsumme in den ersten vier Bytes, RNG-additive Bytekodierung der Nutzdaten und umgekehrte Subtraktion beim Lesen. Bootvalidierung prüft alle vier Slots; Prüfsummenfehler führt zum Löschen/Leermarker `$F0`. Recordchecksum und Slotchecksum sind getrennte Pfade.
- Doku erweitert: `research/initialization-and-resets.md`. Keine Tests oder ROM-Ausführung in diesem Schritt.
- Offen: alle Bytes im 2044-Byte-Stream fachlich zuordnen, SRAM-Fehlerfälle im Original beobachten und Slot-/Menüstatus vollständig mit den sichtbaren Fehlermeldungen verknüpfen.


### EXP- und Statwachstum am 2026-12-29

- Geprüfter Quellstand: `Lufia2SNESRecomp` `8c0c315d036ce38f48c18c1c766c78c7082e180b`, Submodul `Lufia2Decomp` `91041650eadc44c80801a24eca026ecf43689590`.
- Quellroutinen: `experience.c`, `level_up.c`, `stat_growth.c`, `battle_results.c`; relevante Funktionen stehen im Decomp-Funktionsindex als `verified`.
- Befund: 24-Bit-Levelkurvenkonstruktion mit Bank-$97-Daten, Levelgrenze 99 und EXP-Cap 9.999.999; BattleResults verteilt das volle EXP auf jeden vorhandenen, nicht kampfunfähigen Member und iteriert Level-Ups. Statwachstum nutzt sieben Cap-/Gain-Felder, sechs sichtbare RNG-Aufrufe, einen Gain-Override und eine Cap-/Boundary-Prüfung.
- Geänderte Walker-Datei: `research/party-and-progression.md`; Statuszeilen in README und PLAN aktualisiert.
- Keine Tests oder ROM-Ausführung in diesem Schritt. Exakte Character-Tables, Growth-Seeds, sichtbare Statnamen und Party-/Battle-Ausnahmen offen.


### Kampf-Zielwirkung am 2026-12-29

- Geprüfter Quellstand: `Lufia2SNESRecomp` `8c0c315d036ce38f48c18c1c766c78c7082e180b`, Submodul `Lufia2Decomp` `91041650eadc44c80801a24eca026ecf43689590`.
- Geprüft: `battle_action_dispatch.c`, `battle_target_action.c`, `FUNCTION_INDEX.md`; Zielwirkungsroutine `$85:D0CD` ist im Referenzindex `verified`.
- Befund: Dispatcher-Auswahl bis zu Aktionshandlern erfasst; Reihenfolge innerhalb der Zielauflösung von Zielskripten über Treffer-/Varianzaufrufe und Statuswürfe bis HP-/MP-/Attributanwendung verfolgt. HP-Heilung wird an MaxHP und Schaden an null begrenzt; besiegter Status wird gesetzt. Multiplikation/Schiebung verwendet breite Zwischenwerte.
- Geänderte Walker-Datei: `research/battle.md`; README- und PLAN-Statuszeilen aktualisiert.
- Keine Tests, kein Build und keine ROM-Laufzeitprüfung in diesem Schritt. Die Zahlen- und Skriptdaten der konkreten Aktionen sowie Gegner-KI/Turnqueue bleiben offen.
- Nächste Schritte: Aktionsdaten bis zu den Eingabefeldern von `$85:D0CD` zurückverfolgen und Gegner-/Akteurwerte zuordnen; danach Turnqueue, KI und Ergebnisfolgen ergänzen.


### Kampf-Aktionsvorbereitung am 2026-12-29

- Geprüfter Quellstand: `Lufia2SNESRecomp` `8c0c315d036ce38f48c18c1c766c78c7082e180b`, Submodul `Lufia2Decomp` `91041650eadc44c80801a24eca026ecf43689590`.
- Geprüft: `battle_actions.c`, `battle_action_handlers.c`, `battle_followup.c`, `battle_action_prepare.c`.
- Befund: Zielmasken-Schleife ruft pro selektiertem Ziel Biasberechnung, Zielauflösung und Ergebnisablage auf. Angriffs-, Zauber- und Itemhandler haben getrennte Record-/Nachrichten-Vorbereitung; konkrete Wirkwerte bleiben in Datensätzen und Skripten.
- Geänderte Walker-Datei: `research/battle.md`.
- Keine Tests, kein Build und keine ROM-Laufzeitprüfung in diesem Schritt.
- Offen: Datenrecords und Aktionsskripte von Eingabefeldern bis zu HP-/MP-/Statuswirkung nachverfolgen; danach Turnqueue/Gegner-KI und die vollständige Ergebnis-/Rückkehrkette.


### Kampf-Niederlage und Ergebnisphase am 2026-12-29

- Geprüfter Quellstand: `Lufia2SNESRecomp` `8c0c315d036ce38f48c18c1c766c78c7082e180b`, Submodul `Lufia2Decomp` `91041650eadc44c80801a24eca026ecf43689590`.
- Geprüft: `battle_target_action.c`, `battle_action_support.c`, `battle_results.c`; `$81:D9E1` Ergebnisroutine und `$81:FB1A` Itemdrop sind im Funktionsindex als verifiziert geführt.
- Befund: Zielstatus/HP und Zugqueue werden im Niederlagenpfad angepasst; Gegnerrewardpfad addiert EXP-/Goldwerte und versucht gegebenenfalls einen Drop. Ergebnisphase skaliert Reward bei gesetztem Kampfbit bis 4x mit 24-Bit-Cap, vergibt volle EXP an vorhandene nicht kampfunfähige Partyrecords sowie separat an ein aktives kampffähiges Kapselmonster und addiert Gold mit Cap 9.999.999.
- Geänderte Walker-Dateien: `research/battle.md`, `README.md`, `PLAN.md`.
- Keine Tests, kein Build und keine ROM-Laufzeitprüfung in diesem Schritt.
- Offen: Ursprung des 4x-Kampfstatusbits, genaue Bedeutungen der Reward-Recordfelder, Gegner-/Dropdaten, Turnqueue/Initiative, Gegner-KI und der vollständige Rückkehrpfad.


### Kampfinitiative, Queue und Battler-Scriptresolver am 2026-12-29

- Geprüfter Quellstand: `Lufia2SNESRecomp` `8c0c315d036ce38f48c18c1c766c78c7082e180b`, Submodul `Lufia2Decomp` `91041650eadc44c80801a24eca026ecf43689590`.
- Geprüft: `battle_turn_order.c`, `battle_turn_queue.c`, `battle_turn_priority.c`, `battle_actions.c`, `battle_loop_internal.c`, `battle_action_script.c`, `system/wram.h`, `FUNCTION_INDEX.md`.
- Befund: 12 Queueplätze mit 3-Byte-Einträgen, Party/Kapsel/Gegner-Aufrufreihenfolge, lebende Gegner-/turnfähige Capsulefilter, selektierte Partyaktionen, absteigende Prioritätssortierung, Zweiwürfe-Streuung mit Faktor 13 und 16-Bit-Clamps sowie Queue-Verbrauch und `0xFF`-Invalidierung nachvollzogen. Der Battler-Scriptresolver lädt ein konfiguriertes Script aus Bank `$96` oder nutzt Default `$85:EF20`.
- Geänderte Walker-Dateien: `research/battle.md`, `README.md`, `PLAN.md`.
- Keine Tests, kein Build und keine ROM-Laufzeitprüfung in diesem Schritt.
- Offen: tatsächliche Gegner-Script-/KI-Daten, Prioritätswerte und Scriptbedingungen aus den ROM-Records zuordnen; vollständigen Battle-Lifecycle samt Status-Ticks, Escape/Defeat/Victory und Feldrückkehr zusammenführen.


### Kampf-Rundengrenze und Statuspfade am 2026-12-29

- Geprüfter Quellstand: `Lufia2SNESRecomp` `8c0c315d036ce38f48c18c1c766c78c7082e180b`, Submodul `Lufia2Decomp` `91041650eadc44c80801a24eca026ecf43689590`.
- Geprüft: `battle_actions.c`, `battle_status_tick.c`, `battle_status_recovery.c`, `battle_status_support.c`, `battle_followup.c`, `FUNCTION_INDEX.md`.
- Befund: Leere Turnqueue löst Status-Tick, Timerablauf und Erholungsprüfung aus. Bit `0x01` im Actorstatus löst je betroffenem Ziel einen HP-Tick aus, dessen Berechnung den HP-Wert, Division durch 20 und RNG-Fraction kombiniert. Bei Tod werden Status/HP gesetzt und Rewards je nach Actorpfad weitergeführt. Timed-Statusflag `0x80` zählt den Timer an Effektrecordoffset 6 herunter und entfernt bei Ablauf das zugehörige hohe Statusbit. Drei weitere Statusbits werden einzeln mit Randomlimit 7 und Trefferwert 4 zur Entfernung geprüft.
- Geänderte Walker-Dateien: `research/battle.md`, `README.md`, `PLAN.md`.
- Keine Tests, kein Build und keine ROM-Laufzeitprüfung in diesem Schritt.
- Offen: alle Statusbits semantisch auf Records/Spielnamen abbilden, genaue HP-Tick-Rundung verifizieren, Timer-Initialisierung und weitere Turnskip-/Statuswirkungspfadketten verfolgen.


### Kampfausgang und Feldrückkehr am 2026-12-29

- Geprüfter Quellstand: `Lufia2SNESRecomp` `8c0c315d036ce38f48c18c1c766c78c7082e180b`, Submodul `Lufia2Decomp` `91041650eadc44c80801a24eca026ecf43689590`.
- Geprüft: `battle_outcome.c`, `battle_entry.c`, `battle_loop.c`, `battle_loop_internal.c`, `battle_exit.c`, `battle_lifecycle_internal.c`, `battle_commands.c`, `field_battle_transition.c`, `FUNCTION_INDEX.md`.
- Befund: Outcome-Check scannt 4 Party-/6 Gegnerrecords und setzt Finished/Ergebniscode `0` bei keinen aktiven Gegnern oder `1` bei besiegter Party, wenn Gegner leben. BattleEntry löscht den Battleworkbereich und führt Session/Setup/Loop/Postloop/Exit aus. Exit hat regulären und speziellen Fadepfad, räumt Tilemaps/HDMA/NMI ab. Feldübergang behandelt Ergebnis `1` für Maps `$F0/$F1` gesondert und handoff't sonst an `$83:ACEF`; andere Ergebnisse laufen durch den normalen Fade/Callbackpfad. Menü-Leave markiert Battle-Slots `$FF` und setzt ebenfalls Ergebnis `0`.
- Geänderte Walker-Dateien: `research/battle.md`, `README.md`, `PLAN.md`.
- Keine Tests, kein Build und keine ROM-Laufzeitprüfung in diesem Schritt.
- Offen: Textlabel/Region für Leave, genaue Recovery-/Sessionbedeutung hinter Ergebnis 1 und `$83:ACEF`, spezielle Battle-Source-Fälle, vollständige Feldrückkehr und Unterschiede bei Ancient-Cave-/Storykämpfen.


### Korrektur des Ergebnis-1-Handoffs am 2026-12-29

- Nachgeprüft: `$83:ACEF` im Funktionsindex und `field_session_setup.c`.
- Korrektur: `$83:ACEF` ist `Lufia2FieldSelectSessionSetup`, kein belegter Game-Over-Einstieg. Es wählt zwischen Session-Resume und Zielauswahl; der Zielpfad setzt Map `0x68` oder `0x03` abhängig von `$7E:0B51 & 0x02` und beginnt Map-Setup.
- Geänderte Walker-Datei: `research/battle.md`. Frühere Formulierung, die den Handoff als Game-Over-/Recovery-Kette bezeichnete, wurde präzisiert. Der tatsächliche Niederlagenpfad und die Semantik der Zustandsbits bleiben offen.
- Keine Tests oder ROM-Laufzeitprüfung in diesem Schritt.


### Item- und Ausrüstungsrecord am 2026-12-29

- Geprüfter Quellstand: `Lufia2SNESRecomp` `8c0c315d036ce38f48c18c1c766c78c7082e180b`, Submodul `Lufia2Decomp` `91041650eadc44c80801a24eca026ecf43689590`.
- Geprüft: `item_records.c`, `inventory_consume.c`, `inventory_equipment_transfer.c`, `packed_item_counts.c`, `party_equipment.c`, `system/wram.h`.
- Befund: Item-ID auf neun Bits begrenzt, Zeigerzugriff über Tabelle `$96:CF69`, separater 12-Zeichen-Namenspfad, neun feste Recordbytes plus vier Masken und vier übersprungene Bytes vor optionalen 16-Bit-Feldern. Inventareinträge packen ID in Bits 0–8 und Menge in 9–15. Figurenrecords haben sechs Ausrüstungsslots; sieben 16-Bit-Modifier werden aus Itemrecords aggregiert und über `$81:F4D5` in Werte eingerechnet.
- Geänderte Walker-Dateien: `research/items-magic-equipment.md`, `README.md`, `PLAN.md`.
- Keine Tests, kein Build und keine ROM-Laufzeitprüfung in diesem Schritt.
- Offen: Semantik der Itemfelder, konkrete USA-Tabellenwerte, Restriktionen, Shop-/Verbrauchsaufrufer, Modifier-Signs/Caps sowie Zauberrecords und Kosten-/Effektregeln.


### Spell-Record und MP-Kostenpfad am 2026-12-29

- Geprüfter Quellstand: `Lufia2SNESRecomp` `8c0c315d036ce38f48c18c1c766c78c7082e180b`, Submodul `Lufia2Decomp` `91041650eadc44c80801a24eca026ecf43689590`.
- Geprüft: `item_records.c`, `menu_application.c`, `battle_action_handlers.c`, `battle_action_followups.c`, `system/wram.h`.
- Befund: Spell-ID indiziert die Zeigertabelle `$95:FA5B`; `$81:F414` kopiert acht Recordbytes, fügt im Arbeitsbuffer ein Nullbyte an Offset 8 ein und kopiert elf weitere Bytes. Recordbyte `$0C` wird im normalen Kampfzauberpfad als MP-Kostenwert abgezogen, im Menüpfad in das Kostenfeld geladen und geprüft. Ein separates Battle-Followup führt Spell-ID + `$12` aus, ohne in dieser Routine MP abzuziehen.
- Geänderte Walker-Dateien: `research/items-magic-equipment.md`, `README.md`, `PLAN.md`.
- Keine Tests, kein Build und keine ROM-Laufzeitprüfung in diesem Schritt. Kostenbyte-Semantik ist nur für den verfolgten Kampfhandler belegt; Menüabzug und konkrete Werte/Spell-IDs bleiben offen.
- Nächste Schritte: Menü-Abzug-/Aufruferkette vollständig verfolgen und Spell-IDs vom Record über Script, Zielauswahl und Zielwirkung bis zur HP-/MP-/Statusänderung verbinden.


### Projektinventar und Quellstand am 2026-12-29

- Walker-Zweig `Gravarium/Arcanorum-worker` / `codex/lufia2-project-area-20261120` wurde mit dem aktuellen Workspace abgeglichen.
- Im Workspace liegen `Lufia2SNESRecomp` `8c0c315d036ce38f48c18c1c766c78c7082e180b`, `Lufia2Decomp` `91041650eadc44c80801a24eca026ecf43689590` und `snesrecomp-platform` `25dc98101fa9fdc1aead9c8c0c75c154cf1958b6`.
- Im Walker-Bereich wurden siebzehn vorhandene Forschungs-/Projektdateien verifiziert. Vier vorgesehene Dateien sind dort noch nicht vorhanden: Quest-/Story, Feld/Kollision, Menüs/Speichern und Regionsvergleich.
- Geänderte Walker-Dateien: `research/project-inventory.md`, `README.md`, `PLAN.md`.
- Die Quellrepos, Submodule und ROM-Dateien sind nicht in den Walker-Unterordner kopiert. Das Inventar markiert diesen Unterschied ausdrücklich; es behauptet keine vollständige Spieleabdeckung.
- Keine Tests, kein Build und keine ROM-Laufzeitprüfung in diesem Dokumentationsschritt.
- Nächste Arbeit: mit konkreten Quellbefunden fehlende Systemdokumente befüllen und den Auditbereich weiter vervollständigen; Quellrevisionen und ROM-Beleggrenzen pro Schritt beibehalten.


### Feldbewegung und Kollision: Spieler-Schrittpfad am 2026-12-29

- Geprüfter Quellstand: `Lufia2SNESRecomp` `8c0c315d036ce38f48c18c1c766c78c7082e180b`, Submodul `Lufia2Decomp` `91041650eadc44c80801a24eca026ecf43689590`.
- Geprüft: `field_player_actions.c`, `field_probe_dispatchers.c`, `field_indexed_probes.c`, `field_coordinate_math.c`, `field/field.h`, `system/wram.h`, Funktionsindex.
- Befund: Spielerhandler trennt Control-Lock, Facing-Aktion und Schritt; Dispatcher setzt Probe-X/Y und Span aus Actorzustand, dann wählt ROM-Tabelle `$83:D8A3` einen Richtungsprobehandler. Vier Routines testen Attributmasken `$9B/$20/$8B/$10/$AB` samt benachbarten Probeindizes und Spanbedingungen. Blockiert- und freie Commit-/Regionspfade sind nachverfolgt; Maskenbedeutung und Mapwerte bleiben unzugeordnet.
- Geänderte Walker-Dateien: `research/field-and-collision.md`, `research/project-inventory.md`, `README.md`, `PLAN.md`.
- Keine Tests, kein Build und keine ROM-Laufzeitprüfung in diesem Schritt. Kein Karten-Attributdump ausgewertet.
- Nächste Schritte: Attributindex/Maplayout mit Kartenlader verbinden; Richtungsdispatchertabelle und echte USA-Attributdaten abgleichen; erfolgreichen Schritt bis Event-/Encounterprüfung verfolgen.


### Quest-/Storyflagpfade am 2026-12-29

- Geprüfter Quellstand: `Lufia2SNESRecomp` `8c0c315d036ce38f48c18c1c766c78c7082e180b`, Submodul `Lufia2Decomp` `91041650eadc44c80801a24eca026ecf43689590`.
- Geprüft: `event_script_internal.h`, `field_event_script.c`, `field_event_conditions.c`, `field_event_triggers.c`, `system_flag_read.c`, `text_engine.c`, Textbedingungen/Partykommandos und Funktionsindex.
- Befund: allgemeine Text-/Eventflags bei `$7E:077E` (Text-VM `$15/$1A/$1B`) sind von Feldskriptflags ab `$7F:D100` getrennt. Feld-VM-Goto nutzt 16-Bit-relativen Operand plus 24-Bit-Skriptbasis. Positions-, Zellen-, Objekt-, Listen- und Flagbedingungen speichern Resultat im Eventslot; Dialogtexte können zusätzlich Item-/Gold-/Objekt-/Partyzustand prüfen und verändern.
- Geänderte Walker-Dateien: `research/quests-and-story.md`, `research/project-inventory.md`, `README.md`, `PLAN.md`.
- Keine Tests, kein Build und keine ROM-Laufzeitprüfung in diesem Schritt. Keine konkrete Questflagnummer oder Storykette aus ROM-Daten zugeordnet.
- Nächste Schritte: Karten- und Szenenrecords mit Ortsnamen verbinden, Event-/Textoperanden aus USA-ROM auslesen und pro Quest den gesamten Trigger → Bedingung → Dialog → Zustandsänderung → Folgepfad nachweisen.


### Save-/Menüpfad am 2026-12-29

- Geprüfter Quellstand: `Lufia2SNESRecomp` `8c0c315d036ce38f48c18c1c766c78c7082e180b`, Submodul `Lufia2Decomp` `91041650eadc44c80801a24eca026ecf43689590`.
- Geprüft: `save.c`, `save_state_pack.c`, `save_state_restore.c`, `save_record_checksum.c`, `save_file_flags.c`, `save_menu_build.c`, `menu_save_erase.c`, `save_menu_selection.c`, `random.c`.
- Befund: vier 0x800-Byte-Slots; Streambyte 4 bis 0x7FF wird mit einem per Seed gestarteten skalierten RNG-Wert additiv geschrieben bzw. subtraktiv gelesen. Slotchecksumme startet bei 0x6502 und summiert gespeicherte 16-Bit-Wörter; innerer 0x435-Byte-Record besitzt getrennte 16-Bit-Checksumme. Slotmenü baut vier Previews; Erase-Zweig für entsprechende zweite Cursorwahl schreibt Null über $70:0000–$70:1FFF und revalidiert.
- Geänderte Walker-Dateien: `research/menus-and-save.md`, `research/project-inventory.md`, `README.md`, `PLAN.md`.
- Keine Tests, kein Build und keine ROM-Laufzeitprüfung in diesem Schritt. Vorschauoffsets sind nicht fachlich benannt; sichtbare Erase-Dialogbelegung und vollständige Restorefolge offen.
- Nächste Schritte: den 0x435-Byte-Record feldweise schließen, Previewfelder über UI-Text/Character-Lader zuordnen und Save-Load-Rückkehr mit Session-/Mapsetup verfolgen.


### Regions-/Programmvergleich am 2026-12-29

- Geprüfter Quellstand: `Lufia2SNESRecomp` `8c0c315d036ce38f48c18c1c766c78c7082e180b`, Submodul `Lufia2Decomp` `91041650eadc44c80801a24eca026ecf43689590`.
- Geprüft: `README.md`, `recomp/README.md`, `recomp/program/usa.asm`, `recomp/program/japan.asm`, `scripts/japanese_program.py`, `scripts/japanese_import.py`, `scripts/TRANSLATIONS.md`.
- Befund aus Repositorycode/-konfiguration: Japan eigener Programmpfad mit 248 Seeds, 112 Hook-/Call-Adressen (32 unverändert, 80 verschoben, 11 bankübergreifend), fünf RAM-Verschiebungsintervallen. Europäische Veröffentlichungen nutzen das US-Programm. Importer führt CRC32-Erwartungen für USA/Japan und übernimmt den US-Soundprogrammbereich in den Japan-Datenpatch.
- Geänderte Walker-Dateien: `research/region-differences.md`, `research/project-inventory.md`, `README.md`, `PLAN.md`.
- Keine ROM-Dateien eingelesen, keine Tests und kein Build. Mappingzählung stammt aus Generator-Konstanten und ist keine vollständige ROM-Differenzkarte.
- Offen: tatsächliche ROM-Prüfung, Datensatz-/Text-/Event-/Mapabweichungen, Gameplayunterschiede sowie deutsche/spanische/niederländische Datenvergleich.


### Gegner-Battlerskript und VM-Kontext am 2026-12-29

- Geprüfter Quellstand: `Lufia2SNESRecomp` `8c0c315d036ce38f48c18c1c766c78c7082e180b`, Submodul `Lufia2Decomp` `91041650eadc44c80801a24eca026ecf43689590`; Plattformsubmodul `25dc98101fa9fdc1aead9c8c0c75c154cf1958b6`.
- Geprüft: `battle_actions.c`, `battle_action_script.c`, Battler-Adressauflösung und Script-VM-/Kontextpfade.
- Befund: Gegnerresolver wählt geladenes Script in Bank `$96` oder Fallback `$85:$EF20`; Capsule-Configpfad liest Gate/Pointer/Bank aus `$1129/$1124/$1126`. VM führt mit 24-Bit-Pointer, getrennten Actor-Lokalbasen und Stack-Sicherung der Script-/Actor-Kontexte aus.
- Geänderte Walker-Dateien: `research/battle.md`, `README.md`, `PLAN.md`.
- Keine ROM-Daten ausgewertet, keine Tests und kein Build; kein neuer Laufzeittest. Die Felder/Opcodes und konkrete Scriptentscheidungen sind deshalb keine bestätigte Gegner-KI.
- Nächste Schritte: VM-Opcodezweige zurückverfolgen und Script-/Actor-Records aus einer verfügbaren, autorisierten USA-ROM-Datenbasis zuordnen; Repro-/Quellcheckout steht in `SOURCE-CHECKOUT.md`.


### Battlerskript-Opcodepfad am 2026-12-29

- Geprüfter Quellstand: `Lufia2SNESRecomp` `8c0c315d036ce38f48c18c1c766c78c7082e180b`, Submodul `Lufia2Decomp` `91041650eadc44c80801a24eca026ecf43689590`.
- Geprüft: `battle_script.c`, `battle_action_script.c` und `FUNCTION_INDEX.md`; VM-Einstieg `$85:B452` ist im Referenzindex `verified`.
- Befund: Opcodebyte wird verdoppelt und über Dispatch-Tabelle `$85:B483` geroutet. Die im C-switch behandelten Gruppen und Operandmechanik (16-Bit-Literal/Variablenreferenz, globaler/lokaler Kontext, Basis-relative Sprünge) sind dokumentiert. Nicht-C-Handler gehen im Recompiler an den nativen Pfad bei `$85:B470`.
- Geänderte Walker-Dateien: `research/battle.md`, `README.md`, `PLAN.md`.
- Keine ROM-Scriptbytes ausgewertet und keine Tests/Builds ausgeführt. Die Kategorien sind aus der portablen Quellrekonstruktion; konkrete Gegner-Scripte und menschenlesbare Aktion-/Bedingungsregeln bleiben offen.
- Nächste Schritte: den Dispatcher für einzelne Aktionsopcodes mit Ergebnis- und Effektpfaden verbinden; verfügbare ROM-/Recorddaten müssen für konkrete Gegner-KI-Zuordnungen erneut in den Workspace eingebracht werden.


### Script→Aktionsdispatcher am 2026-12-29

- Geprüft: Aktionssetup-Handler und Opcode-`$01` in `battle_script.c`; gemeinsamer Einstieg `$81:A832` in `battle_action_dispatch.c`.
- Befund: Scriptopcode `$01` sichert VM-Kontext, ruft regulären Battle-Aktionsdispatcher auf und löscht nach Rückkehr den Aktionsarbeitsbereich, bevor der Scriptkontext restauriert wird. Weitere Scriptopcodes setzen Aktionscodes `1,3,4,6,9,11,12,13,25` in der Dispatcher-Arbeitsstruktur, mit unterschiedlich breiten Argumenten.
- Geänderte Walker-Dateien: `research/battle.md`, `README.md`, `PLAN.md`.
- Keine ROM-Scriptdaten, Tests oder Builds in diesem Schritt. Die Aktionscodes sind nicht als sichtbare Gegnerentscheidungen interpretiert.
- Nächste Schritte: prüfen, welche Aktionscodes in konkreten Scriptrecords bzw. weiteren Datenquellen belegt sind und den ausgewählten Code zu Handler, Zielwirkung und Cleanup weiterverfolgen.


### Battle-Zielmaske und aktive Slots am 2026-12-29

- Geprüft: `battle_target_resolution.c`, `battle_util.c`, `battle_action_dispatch.c`, `battle_target_action.c`.
- Befund: Dispatcher bereinigt angeforderte Zielmaske gegen aktive Records (fünf Party-/Capsulepositionen, sechs Gegnerpositionen; Downed-Bit `0x04`). Wenn kein angefordertes Ziel aktiv ist, wählt der Resolver innerhalb der angefragten Seite per RNG ein aktives Slotbit; Zielrecordauflösung nimmt das niedrigste gesetzte Bit und verschiebt Enemy-Indizes um fünf.
- Geänderte Walker-Dateien: `research/battle.md`, `README.md`, `PLAN.md`.
- Keine konkreten ROM-Aktionsmasken/Scripte, Tests oder Builds in diesem Schritt. Auswahlverhalten ist aus portablem Quellpfad; Datenanfragen realer Aktionen bleiben offen.
- Nächste Schritte: Zielmaske und Action-Work-Offsets mit einzelnen Handlern und Scriptresultaten verbinden; konkrete Aktions-/Gegnerdaten erst nach verfügbarer ROM-/Datengrundlage zuordnen.


### Sauberer Linux-Release-Build am 2026-12-29

- Geprüfter Quellstand: `Lufia2SNESRecomp` `8c0c315d036ce38f48c18c1c766c78c7082e180b`, Decomp-Submodul `91041650eadc44c80801a24eca026ecf43689590`, Plattformsubmodul `25dc98101fa9fdc1aead9c8c0c75c154cf1958b6`.
- CMake-Konfiguration: vorhandenes `build/linux`, `CMAKE_BUILD_TYPE=Release`, CMake 4.5.2.
- Ausgeführt: `cmake --build build/linux --clean-first --parallel 2` — Exitcode 0; sauberer Neuaufbau des Targets `Lufia2Recomp` nach 1.495 Buildschritten erfolgreich. Compiler meldete wiederholt, dass `-Wno-implicit-function-declaration` für C++ ungültig ist; daraus entstand kein Buildfehler.
- Ausgeführt: `ctest --test-dir build/linux --output-on-failure` — Exitcode 0, aber Ausgabe `No tests were found!!!`. Für diese Konfiguration sind keine CTest-Tests registriert; daraus folgt kein Testpass.
- Keine ROM-/Spiel-Laufzeitprüfung in diesem Schritt. Git-Arbeitsbaum des Quellprojekts blieb unverändert.
- Walker-Änderung: `PLAN.md`. Nächster Schritt: Testregistrierung und Harnessgrenzen im Referenzrepo untersuchen; vorhandene externe/private Testergebnisse nicht als lokal ausgeführt ausgeben.


### Build- und Plattform-Smokeprüfung am 2026-12-29

- Checkout: `Lufia2SNESRecomp` `8c0c315d036ce38f48c18c1c766c78c7082e180b`, `Lufia2Decomp` `91041650eadc44c80801a24eca026ecf43689590`, Plattformsubmodul `25dc98101fa9fdc1aead9c8c0c75c154cf1958b6`.
- Hauptprogramm: `cmake --build build/linux --clean-first --parallel 2` auf Release-Konfiguration — **PASS**, Exitcode 0, Target `Lufia2Recomp` nach 1.495 Schritten gelinkt. Es gab wiederholte C++-Warnungen, dass `-Wno-implicit-function-declaration` nur für C/ObjC gilt; keine Warnung brach den Build.
- Hauptprojekt-CTest: `ctest --test-dir build/linux --output-on-failure` — Exitcode 0, **keine Tests registriert**.
- Das Plattform-Submodul deaktiviert seine Smoke-Tests im Hauptbuild explizit. Ein separater Configure-Versuch mit `SNESRECOMP_PLATFORM_BUILD_TESTS=ON` scheitert, weil im gepinnten Submodul fünf referenzierte Dateien fehlen: `margin_pack_smoke.c`, `presenter_bench.c`, `present_timeline_smoke.c`, `snes_obj_continuity_smoke.c`, `snes_bg_continuity_smoke.c`.
- Für die fünf vorhandenen Smokequellen wurde nur in `/tmp` ein minimales CMake-Testprojekt aufgebaut. Runtime-policy, ROM-verify, Presenter und beide VSync-Modi bestanden. Das vorhandene Mode-7-Smoke-Fixture scheiterte zunächst an drei Setupfehlern: OBJ-Frame `capacity` blieb 0 trotz gesetztem `count`; OBJ war im TM aktiviert, aber die Referenzrenderfunktion erhielt `NULL` statt eines leeren OBJ-Frames; Fensterfälle lasen noch auf einer 342er-Canvas mit Extra-43, prüften ihre erwarteten Pixel aber wie bei 256er-Canvas. Eine ausschließlich temporär korrigierte Testkopie bestand ebenfalls. Dadurch ist kein Produktionscode geändert und kein Fehler im Mode-7-Renderpfad belegt.
- Keine ROM-/Laufzeitprüfung. Die temporären CMake-/Fixturedateien wurden nicht ins Repository übernommen.
- Offene Arbeit: fehlende Plattformtestquellen bzw. Test-CMake im gepinnten Submodul klären; kanonische Fixtures und Parent-CTest-Registrierung herstellen; danach Lufia-spezifische ROM-/Laufzeitchecks separat durchführen.


### Feld-Event-VM Bytecode und Slotpfad am 2026-12-29

- Geprüfter Quellstand: `Lufia2SNESRecomp` `8c0c315d036ce38f48c18c1c766c78c7082e180b`, Decomp-Submodul `91041650eadc44c80801a24eca026ecf43689590`.
- Geprüft: `field/event_script_internal.h`, `field_event_script.c`, `field_event_value.c`. Dispatch ab `$80:E5A4`; 8 Eventslots mit Timer/24-Bit-Fortsetzungszeiger/Slotbits; Byte- und little-endian-Wortoperandleser mit Bankwechsel beim Y-Wrap; basisrelativer GOTO, WAIT, CALL/RETURN-Rahmen und 4096er Dispatchbudget dokumentiert.
- Opcodefamilien für Flags/Variablen, Objekt-/Punktbedingungen, Actor-Bewegung/Platzierung, Kamera/Layer/PPU/Audio und native/Actor-Handoffs beschrieben. Quellpfadbefund ist von realen ROMscript- und Questzuordnungen getrennt.
- Walker-Dateien aktualisiert: `research/events-and-puzzles.md`, `README.md`, `PLAN.md`.
- Keine ROMbytes dekodiert, keine Tests/Builds und kein Emulatorlauf in diesem Arbeitsschritt. Konkrete Flagbedeutungen, einzelne Operand-/signed-Regeln, HANDOFF-Ziele, Slotwettlaufreihenfolge und Quest-/Rätselzuordnungen bleiben offen.
- Nächste Arbeit: konkrete Karten-/Eventlisten und Scriptbytes mit den Handlern verbinden; pro Quest die Startbedingung, Flagänderungen, Karten-/Actor-Records und beobachtbaren Folgen belegen.


### Selektiver Karten-Event-Reset am 2026-12-29

- Geprüft: `field_map_install.c`, `field_event_reset.c`, WRAM-Definitionen in `system/wram.h`; Quellstand `8c0c315d...` / Decomp `91041650...`.
- Befund: Bei gelöschtem Map-Flagbit 0 lädt der Installer Kartenressourcen und ruft vor den weiteren Installationsroutinen den Eventreset bei `$83:B581` auf. Dieser löscht 48 Bytes ab `$7F:D104`, vier Punktarrays à 64 Bytes und 32 Bytes ab `$7F:D114`; letzterer Bereich überlappt den 48-Byte-Block. Header-COUNT 31 versus inklusive Reset-Schleife 32 Bytes wurde als Zählgrenzenfrage festgehalten.
- Walker-Dateien: `research/initialization-and-resets.md`, `README.md`, `PLAN.md`.
- Keine ROM-/Laufzeitprüfung und keine Tests/Builds in diesem Arbeitsschritt. Kein Beleg, dass dieser Pfad den Reset-Zauber oder einen globalen Questreset implementiert.
- Nächste Schritte: Callerketten von Mapinstall, Szenenwechsel, Spielstart, Save-Restore und Reset-Zauber getrennt vergleichen; die jeweiligen WRAM-/Flag-Schreibmengen nebeneinander dokumentieren.


### Vergleich der Feld-Resetpfade am 2026-12-29

- Geprüft: `field_scene_reset.c` und der Map-Display-Setupabschnitt in `field_session_setup.c`, zusätzlich zu Installer/Eventreset und WRAM-Header.
- Befund: Map-Event-Reset (`$83:B581`), Saved-Scene-Reset (`$83:ADDF`, eingebettet durch `$83:ADCA`) und Session-Map-Setup (`$83:B1A4`-Pfad) löschen unterschiedliche Bereiche. Das Saved-Scene-Reset lädt Actorrecords aus Bank `$87`, leert u. a. Event-/Actor-/Scenezustände und setzt Field-/Mapflags zurück; das Session-Setup setzt zusätzlich acht Eventtimerbytes zurück. Der Bericht hält unbekannte Felder unbekannt.
- Eine bei der Gegenprüfung bemerkte Flagadresse wurde mit `wram.h` verifiziert und auf `$7E:077E` korrigiert.
- Walker-Dateien: `research/initialization-and-resets.md`, `README.md`, `PLAN.md`.
- Keine ROMdaten, Tests oder Emulatorlauf in diesem Schritt.
- Nächste Arbeit: Callers der Reset-Zauber- und Load/Restore-Pfade verbinden; erst dann feststellen, ob sie diese Routinen teilen oder getrennte Persistenzpfade verwenden.


### Save-Load-Caller und Resetzauber-Abgrenzung am 2026-12-29

- Geprüft: `system/save.c`, `save_state_restore.c`, `field_save_state.c`, `field/field_restore.c`, `item/menu_application.c` und `docs/FUNCTION_INDEX.md`.
- Befund: Bei gültigem Saveheader ruft `Lufia2LoadGameFile` nach Slotlesen zuerst **$8E:B993** (`Lufia2RestoreSavedFieldState`) und danach **$85:C60E** (`Lufia2SaveRestoreState`) auf. Damit ist der Field-State-Helper direkter Teil des Loadpfads. Der Recordrestore prüft den internen 0x435-Byte-Checksum und restauriert Party-/Capsule- und weitere Recorddaten.
- Spellmenücode lädt Scriptpointer/Kosten aus Spellrecords und nutzt gemeinsame Dispatchpfade; keine portable Zuordnung der Reset-Spell-ID zu einer konkreten Teleportfunktion gefunden. Keine Behauptung über deren native/ROM-Effekt.
- Bericht und Übersichten aktualisiert: `research/initialization-and-resets.md`, `README.md`, `PLAN.md`.
- Keine ROMdaten, Tests oder Emulatorlauf in diesem Arbeitsschritt.
- Nächste Arbeit: $8E:B993 Feldsnapshot-Schreibmengen mit Capture-Pfad und Savebuffer-Offsets durchrechnen; anschließend Spell-ID/Scriptrecord mit der autorisierten USA-ROM zuordnen.


### Field-Snapshot-Layout am 2026-12-29

- Geprüft: `system/field_save_state.c` und `WRAM_SAVE_FILE_BUFFER` in `system/wram.h`.
- Befund: Capture und Restore benutzen den Puffer ab `$7E:3800`; belegte Offsets reichen von `+$10` (Map-ID) bis `+$3BA` (Hintergrundbyte). Enthalten sind u. a. `0x22C` Eventflag-/Fieldbytes, `0x164` Actorbytes, 9 Objektzustandsbytes, 9 Szenenbytes und 4 Scriptflagbytes. Restore schreibt Map-/Layer-IDs mit Null-Highbyte zurück.
- Walker-Dateien: `research/initialization-and-resets.md`, `README.md`, `PLAN.md`.
- Exakte Quelllayoutdaten; die Bedeutung einiger unbenannter Bytes ist offen. Keine ROMprüfung oder Tests in diesem Schritt.

### Spellrecord-Auflösung am 2026-12-29

- Geprüft: `item/item_records.c`, `item/menu_application.c`, `system/wram.h`, `docs/FUNCTION_INDEX.md`.
- Befund: 8-Bit-Spell-ID wird mit ×2 in die 16-Bit-Zeigertabelle `$95:FA5B` umgesetzt. Der Menüpfad nutzt Recordoffset `$0C` als Kostenbyte und `$12` als Scriptpointer; Loader kopiert Namens-/Recordbereiche. Daraus allein folgt keine konkrete Reset-ID oder Feldwirkung.
- Walker-Dateien: `research/items-magic-equipment.md`, `README.md`, `PLAN.md`.
- Keine ROMbytes, Tests oder Emulatorlauf. Nächste Arbeit: verfügbare ROM-Recordbytes mit Spell-ID/Pointertabelle abgleichen und `$12`-Script zum Effektpfad verfolgen.

### Menüspell-Specialzweig und Escape-Kandidat am 2026-12-29

- Geprüft: `menu_list_actions.c`, `menu_special_effects.c`, `field_menu.c`, `menu_selection_save.c`.
- Befund: `Lufia2MenuUseSelectedSpell` routet Record-Effektbyte 0 zu `$82:AF00`. Dessen Runtime-Effektwert 2 folgt einem lokal `escape` genannten Zweig, schreibt `$7E:09C9 = 2` und verlässt das Feldmenü; Wert `$24` nimmt einen anderen Rückgabezweig mit `$7E:09C9 = 3`. Die Feldmenülogik unterscheidet diese Rückgaben. Das belegt den Rückgabepfad bei Wert 2, aber nicht die Reset-Spell-ID: `Lufia2FieldRunMenu` kehrt ohne Zielkarte/-koordinate zurück und der untersuchte Branch schreibt keine direkten Map-Transitionflags. Er erklärt die beobachtete Positionsänderung allein nicht.
- Walker-Dateien: `research/items-magic-equipment.md`, `research/initialization-and-resets.md`, `README.md`, `PLAN.md`.
- Ohne ROM-Scriptbytes kein ID-Abgleich; kein Build/Test/Emulatorlauf in diesem Arbeitsschritt.
- Nächste Arbeit: verfolgen, wie `$7E:09C9=2` nach Verlassen des Menüs in Scene-/Field-Transition umgesetzt wird; danach mit der echten Spellrecord-ID verknüpfen.

### Quellcheckout: Programmcode gegen Spieldaten abgegrenzt am 2026-12-29

- Geprüft: Hauptprojekt-README, `recomp/README.md`, `scripts/program_listing.py`, `recomp/program/usa.asm`, `.gitignore` und Verzeichnisbestand von `lib/lufia2-decomp`.
- Befund: `usa.asm` enthält Programmlisting/Sprungtabellen; der Assembler baut nur Programbytes. Graphics/Text/Maps/Sound bleiben laut Scriptkommentar im erzeugten Image Nullbytes. Das Repo lädt Spielressourcen beim Nutzer aus ROM nach nicht versioniertem `gamedata`; diese Ordner und ROM fehlen im aktuellen Workspace. Native Logik kann weiter analysiert werden, konkrete Tabellenrecords/Questzuordnungen nicht aus dem Listing allein.
- Walker-Dateien: `SOURCE-CHECKOUT.md`, `README.md`, `PLAN.md`.
- Keine ROMprüfung, Tests oder Build in diesem Schritt.
- Nächste Schritte: verfügbare portable Datenextraktoren/Map-Header- und Eventpointerpfade auswerten; konkrete Questdaten erst wieder mit zugänglicher autorisierter USA-ROM prüfen.

### Datenlayout-Run-Inventur am 2026-12-29

- Geprüft: `src/lufia2_game_data_layout.h`, `src/lufia2_game_data.c`; einmalig mit kleinem Python-Parser über `kGameDataRuns` summiert (`type=value & 7`, `length=value >> 3`).
- Ergebnis: 1.237 Runs, 2.622.664 Bytes gesamt (= `0x2804C8`): 602 Code-Runs/197.931 B; 10 Text-Runs/283.749 B; 1 Font-Run/1.680 B; 8 Grafik-Runs/1.226.682 B; 3 Musik-Runs/126.618 B; 4 Map-Runs/661.445 B; 609 Tabellen-Runs/124.559 B. Summe exakt am Imageformat.
- Das sind Metadaten über Rangegrößen und CRCs; Map-/Tabellen-Payload und konkrete Questdaten sind nicht im Layout enthalten.
- Walker-Dateien: `SOURCE-CHECKOUT.md`, `README.md`, `PLAN.md`. Kein ROM-, Build- oder Laufzeittest.
- Nächste Arbeit: Typ-5/6 ROM-Abbildungen und Map/Eventpointertabellen gegen historische Befunde verknüpfen; konkrete Werte benötigen wieder verfügbare ROM-/gamedata-Payload.

### Runtime-Datenabdeckungscheck identifiziert am 2026-12-29

- Geprüft: `lufia2_game_data.c`, `.h`, `cmake/Lufia2GameData.cmake`.
- Befund: Fehlende Datenranges werden bei Gamedata-Load mit Sentinel `0x42` gefüllt; vorhandene Bytes werden in `s_present` markiert. Gepatchter `RomPtr` ruft beim gelesenen, ungelabelten Gap `Lufia2GameDataCheckRead` auf. Dieser loggt 24-Bit-ROMadressen höchstens 32 Mal und markiert die Bytes danach als gemeldet.
- Nutzung: kann bei verfügbarer `gamedata` plus Laufzeit helfen, unbekannte Tabellen-/Assetreads aufzuspüren; kein vollständiger Readtrace, keine Datenextraktion und aktuell nicht anwendbar, weil der Workspace keine ROM/gamedata enthält.
- Walker-Dateien: `SOURCE-CHECKOUT.md`, `README.md`, `PLAN.md`. Kein Build oder Laufzeittest.
- Nächste Arbeit: konkrete Nutzung erst mit vorhandenem autorisiertem Datenstand; die `maps.dat`/`tables.dat`-Rangeabdeckung und Meldungen dann mit Map-/Eventindex verknüpfen.


### LoROM-Adresse zu Datenrun am 2026-12-29

- Ergänzt reproduzierbares Mappingwerkzeug `tools/map_data_runs.py`; es prüft die Runlängensumme gegen Imagegröße und mappt LoROM-Adressen auf Offset, Exporttyp und Runindex.
- Quelllayout-Smoke-Lauf erfolgreich für `$CF:FCBC`, `$CF:FCBE`, `$91:B8B5`, `$8F:8000` und `$95:FA5B`.
- Befund: Mapheader-Pointertabelle bei `$CF:FCBC` liegt in Map-Run 1235 und hat rechnerisch 242 × 3 Byte. Eventparameter liegen in Map-Run 1219, Eventscript-Offsets bei `$8F:8000` in Exportgruppe `graphics`/Run 1214 und Spellpointertabelle in Tabellen-Run 1220.
- Diese sind Adress-/Layoutzuordnungen anhand des gepinnten Metadatenheaders, keine Dekodierung der Payload. Keine ROM oder `gamedata` gelesen und kein Spiel-Laufzeittest.
- Walker-Dateien: `tools/map_data_runs.py`, `SOURCE-CHECKOUT.md`, `README.md`, `PLAN.md`.
- Nächste Arbeit: Datenpayload-basierten Parser/Export erst aufsetzen, wenn die referenzierte ROM samt erzeugbarer `gamedata` im Workspace verfügbar ist; unabhängig davon die Quellpfade der Map-/Eventindexierung weiter nachverfolgen.


### Map-/Eventindex und Objektbedingungslisten am 2026-12-29

- Im Quellpfad Mapheaderloader → Eventinitialisierung → Object-Initialisierung die Tabellenstrides und Pointerverwendung verfolgt.
- Korrektur des vorherigen Layoutkurzbefunds: `$91:B8B5 + 2*MapID` liefert den 16-Bit-Offset auf eine map-spezifische Objektbedingungsliste in Bank `$91`, nicht ein direktes Eventparameterwort. Liste wird von Kartenobjektinitialisierung, bedingtem Eventobjekt, Rewardabgleich und Gruppenobjektzählung verwendet.
- Bestätigt: regulärer Mapheaderindex `$CF:FCBC` nutzt drei Byte pro Map-ID; Flagbit 0 routet den Headerloader stattdessen zum WRAM-Caveheaderpointer. Eventbasisindex `$8F:8000` nutzt 16-Bit-Offset plus Bankbyte mit drei Byte pro Map-ID. Mapheaderrecords werden in 10-Byte-Schritten gelesen; Objektbedingungslisten in 3-Byte-Schritten bis `$FF`, erstes Byte maskiert mit `$1F`.
- Bericht: `research/map-and-event-index.md`; Quellstellen und offene Datenfragen sind dort einzeln angegeben. `SOURCE-CHECKOUT.md` und `README.md` berichtigt.
- Keine ROM-/gamedata-Payload gelesen, kein Build und kein Laufzeittest. Konkrete Werte und Bedingungsbyte-Semantik bleiben offen.
- Nächste Arbeit: Verzweigungen der Objektbedingungsresolver `$8E:C338/$8E:C34F` bis zu den Datenbytes zurückverfolgen; danach map-spezifische Einträge nur mit verfügbarer Payload enumerieren.


### Objektbedingungs-Bitlayout am 2026-12-29

- Verfolgt: field_object_conditions.c Resolver `$8E:C338/$8E:C34F`, gemeinsamen Flagbit-Helfer, Eventobjektcaller, Reward- und Gruppenpfade.
- Befund: Conditionbyte 0 liefert Objekt-ID in Bits 0–4 und Erweiterungsschalter in Bit 7. Conditionbyte 1 wird als Bitnummer zerlegt: Maske `1 << (n & 7)`, Byteindex `n >> 3`; Erweiterungsschalter addiert 32. Der Caller testet die Maske gegen den 64-Byte-Bereich `$7E:093B + Byteindex`.
- Dieser WRAM-Bereich wird beim Scene-Reset genullt und vom Rewardcode als CHOICE_FLAGS getestet, gesetzt und gelöscht. Er ist gemeinsame Laufzeitablage. Die fachliche Zuordnung/Erzeugung jedes Bits bleibt offen; Eventflagwort und Conditionbitarray dürfen nicht gleichgesetzt werden.
- Conditionbyte 2 wurde in den verfolgten Pfaden nicht gelesen. Seine Semantik bleibt offen. Der konkrete Drei-Byte-Listeneintrag kann daher nicht vollständig erklärt werden.
- Bericht `research/map-and-event-index.md` präzisiert. Keine ROM-/gamedata-Payload, Tests, Build oder Laufzeitprüfung.
- Nächste Arbeit: Schreib- und Leserpfade für CHOICE_FLAGS im Reward-/Event-/Menüablauf verbinden und abgrenzen, danach erneut prüfen, ob Conditionbyte 2 an anderen Callern verwendet wird.


### Rewardauswahl und CHOICE_FLAGS am 2026-12-29

- Verfolgt: GatherCollectedChoices, ApplyConditionReward und ChooseCollectedObjects in field_object_rewards.c plus Conditionresolver.
- Befund: Reward-Sammelpfad überspringt Mapcondition-Records, wenn Byte 0 Bit 5 gesetzt ist. Für andere Records ruft er den Resolver auf; bei gesetztem Bit in CHOICE_FLAGS übernimmt er Byte 1 als Kandidatenwert. Der Auswahlpfad markiert den gewählten Kandidatenwert mit Bit 15 und löscht danach das zugehörige CHOICE_FLAGS-Bit. Der Bedingungsresolver benutzt Byte 0 Bit 7 als Erweiterung um 32 Bytes und Byte 1 als Bitnummer in dem 64-Byte-Bitarray.
- Direkt bestätigt sind die Bitoperationen und Reihenfolge, nicht die fachliche Bedeutung jedes Kandidatenwerts oder der zugrunde liegenden Mapcondition.
- Noch offen: Bit 6 und Byte 2 des 3-Byte-Records, sonstige CHOICE_FLAGS-Produzenten sowie die konkreten Karten-/Rewardrecords. Bericht in research/map-and-event-index.md aktualisiert.
- Keine ROM-/gamedata-Payload, Tests, Build oder Laufzeitprüfung.
- Nächste Arbeit: Feld-/Menücaller der Kandidaten- und Belohnungspfade über Texte, Itemrecord und Rückgabestatus verbinden; Byte-2-Nutzung weiter repositoryweit suchen.


### Mapcondition-Record: Rewardwertfeld am 2026-12-29

- Repositoryweite Suche nach B8B5/B8B7 fand zusätzliche Nutzung in field_camera_services.c und field_object_rewards.c.
- Byte 0 Bit 6 und Byte 2 werden von Lufia2FieldReadMapResourceFlags zu einem 16-Bit-Wert kombiniert: Byte 2 als Lowbyte, Bit 6 als High-Bit bei $0100. ApplyConditionReward schreibt diesen Wert als 16-Bit-REWARD_VALUE weiter.
- Damit lautet der quellbelegte Feldüberblick: Byte 0 Bits 0-4 Objekt-ID; Bit 5 filtert den Record im Reward-Sammelpfad aus; Bit 6 markiert das High-Bit des Rewardwerts; Bit 7 erweitert den Choice-Flag-Byteindex um 32. Byte 1 wählt Bitmaske und Byteindex im 64-Byte-CHOICE_FLAGS-Bereich; Byte 2 liefert das Lowbyte des Rewardwerts.
- Nicht belegt ist, ob der Rewardwert direkt Item-ID, Menge oder einen Zwischencode bezeichnet. Der Ablauf führt ihn durch weitere Rewardroutinen und hat Sonderbehandlungen; Bedeutung nicht raten.
- Bericht research/map-and-event-index.md erweitert. Keine ROM-/gamedata-Payload, Tests, Build oder Laufzeitprüfung.
- Nächste Arbeit: 9-Bit-REWARD_VALUE in die nachfolgenden Rewarddispatcher und Menü-/Inventareinträge verfolgen, um Code, Zielrecord und Menge zu trennen.


### Rewardwert bis ins Inventar am 2026-12-29

- Verfolgt: Conditionreward → DescribeObjectReward → InventoryReceive → InventoryAdd.
- Für den aus Byte 2/Bit 6 aufgebauten Wert gilt: nichtnegatives Highbyte führt in den Itempfad; Byte 2 wird als Lowbyte der Itemrecord-ID gesetzt und Highbyte&1 als Bit 8. Das Inventar matcht Items mit Maske $01FF; damit sind Byte 2 + Bit 6 die 9-Bit-Item-ID, kein Countmarker.
- InventoryReceive/InventoryAdd verarbeiten danach das separate Itemrecord-Countfeld. Der in vorheriger Notiz genannte Countmarker war eine Fehlinterpretation und ist durch den 9-Bit-ID-Beleg ersetzt.
- Bericht research/map-and-event-index.md aktualisiert. Keine ROM-/gamedata-Payload, Tests, Build oder Laufzeitprüfung.
- Nächste Arbeit: den low-bit Countmarker im vollständigen Packed-Count-Format mit den Add-/Receive-Helfern und Reward-UI abgleichen; außerdem prüfen, ob der Bitwert bei condition reward immer 0/1 bleibt (Quellpfad ja, Datenwerte ohne Payload offen).


### Korrektur: Conditionwert ist 9-Bit-Item-ID

- Gegen den Itemrecord-/Inventarcode geprüft: Inventarsuche maskiert Itemrecords mit $01FF; ApplyConditionReward setzt Byte 2 sowie Bit 6 in genau diese neun ID-Bits.
- Frühere Arbeitsnotiz, die Bit 6 als Countmarker bezeichnete, ist korrigiert. Der Ertragpfad erhält damit einen Itemrecord-Schlüssel; Menge/Inventar-Count folgt den separaten Itemrecordfeldern.
- Bericht research/map-and-event-index.md enthält die Korrektur samt Quellstellen. Keine ROM-/gamedata-Payload oder Laufzeitprüfung.


### Reward-/Objekt-/Eventverkettung am 2026-12-29

- GatherCollectedChoices durchläuft eine Wortzeigerfolge an $91:B8B5 + X ab X=2 bis $FFFF bzw. Grenze $1E2; jeder Offset führt in eine 3-Byte-Mapconditionliste. Einträge mit Byte0-Bit5 werden im Choice-Sammelpfad ausgelassen; gesetztes CHOICE_FLAGS-Bit führt zum Kandidaten Byte1.
- Der Auswahlpfad markiert den gewählten Kandidatenwert mit $8000 und löscht das passende CHOICE_FLAGS-Bit. Rewardclaim sucht zuvor die Objekt-ID (Byte0&$1F) im aktuellen Kartenrecordset. ApplyConditionReward prüft dasselbe Bit und übergibt anschließend die 9-Bit-Item-ID aus Byte2/Bit6 in den Item-/Inventarpfad.
- Bedingte Objektregion opcode $D5 liest eine Objekt-ID aus dem Script, sucht denselben Mapconditionrecord und benutzt sein Conditionbit zur Auswahl zwischen Eventrecord-Koordinaten bei +2/+6. Fehlende ID führt zum Missing-Object-Pfad. Eventopcodes $05/$04/$70 prüfen dagegen platzierte Objekttypen n+$10 über Position/Box/Boxliste; sie sind ein separater Decoderpfad.
- Dokumentiert in research/map-and-event-index.md. Keine ROM-/gamedata-Payload; konkrete Records, Scripts, Map-ID-Zuordnung und tatsächliche Laufzeitreihenfolge offen. Keine Tests, kein Build.
- Nächste Arbeit: den direkten Eventobjekt-Handler mit Field-Object-Recordlayout und Mapinstallation verbinden und prüfen, wann der Reset/Restore der Conditionbits relativ zu Kandidaten-/Rewardpfaden läuft.


### Conditionbit-Resetreihenfolge am 2026-12-29

- FieldInstallMap ruft im geladenen Mapzweig nach Mapressourcen-/Attributarbeit den selektiven FieldResetMapEventState auf, danach $80:EA5B, FieldApplyObjectConditions ($83:86EA) und SavedObjectControls ($83:8728).
- FieldResetMapEventState löscht den Event-WRAMblock, Pointarrays und Scriptvariablen, greift aber nicht auf CHOICE_FLAGS bei $7E:093B zu.
- FieldResetSavedScene ruft SceneClearActorState auf; diese Routine leert $7E:093B-$7E:097A (64 Bytes). Das ist ein separater Clearpfad.
- Belegstatus: genaue Schreibmengen der beiden Routinen sind bestätigt; daraus allein folgt keine allgemeine Persistenz zwischen Mapwechseln oder Save-Restore.
- Bericht research/map-and-event-index.md erweitert. Kein Build/Test/ROMlauf.
- Nächste Arbeit: Callers von FieldResetScene, FieldResetSavedScene und FieldInstallMap gegeneinanderstellen, um zu klären, welche Transitionpfade den 64-Byte-Bereich tatsächlich neu initialisieren.


### Session-/Reload-Caller für Conditionbits am 2026-12-29

- Session-/Reload-Caller direkt verglichen. SessionSelection ruft $83:ADCA ResetScene; Destinationauswahl kann $83:ADDF ResetSavedScene direkt aufrufen. Beide enthalten den Clear von $7E:093B via SceneClearActorState.
- FieldReloadMap führt BeginFieldReload, FieldRestore, FieldLoadMapHeader und weitere Reloadhelpers aus, ruft auf dieser direkten Liste aber nicht den ResetScene-Wrapper. BeginFieldReload selbst greift nicht auf $7E:093B zu.
- Das belegt unterschiedliche direkte Callsequenzen, aber Childhelpers könnten weitere Writes enthalten. Kein universeller Claim über Persistenz/Save-Restore abgeleitet.
- Bericht research/map-and-event-index.md erweitert; geprüft in field_session_setup.c, field_reload.c, field_scene_reset.c. Keine ROM-/gamedata-Payload; kein Build/Test.
- Nächste Arbeit: FieldRestore- und Savebuffer-Capture/Restore-Schreibmengen speziell gegen $7E:093B abgleichen; danach den Zustandslebenszyklus als sichere Matrix schließen.


### CHOICE_FLAGS im Savebuffer am 2026-12-29

- Geprüft: `system/field_save_state.c`, `system/save.c` und `WRAM_SAVE_FILE_BUFFER` in `system/wram.h`.
- Capture und Restore kopieren denselben 0x22C-Byte-Block von `$7E:077E-$7E:09A9` zum Savebufferbereich `$7E:3812-$7E:3A3D` und zurück. CHOICE_FLAGS bei `$7E:093B-$7E:097A` liegt darin bei Offset `$01BD-$01FA`, also im Savebuffer `$7E:39CF-$7E:3A0E`.
- Der Savecaller ruft Field-Capture vor dem Schreiben auf; der Loadcaller liest den Slot und ruft Field-Restore auf. Damit ist die Mitnahme der 64 Conditionbytes durch diesen Save-/Loadpfad quellseitig bestätigt. Andere Session-/Scene-Resets können sie separat löschen; deren zeitliche Interaktion mit dem konkreten Speichern ist nicht verallgemeinert.
- Walker-Datei: `research/map-and-event-index.md`. Keine ROMpayload, Tests, Build oder Laufzeitbeobachtung in diesem Schritt.
- Nächste Arbeit: verbleibende Conditionbit-Produzenten und die Reihenfolge der konkreten Session-/Load-/Map-Transitions weiter verfolgen.


### Save-/Load-Aufrufreihenfolge am 2026-12-29

- Geprüft: `system/save.c`, `system/field_save_state.c`, `system/save_state_restore.c`, `field/field_reload.c`, `field/field_scene_reset.c`.
- Speichern ruft Field-Capture (`$8E:BA0D`) vor Save-Record-Vorbereitung (`$85:C954`) und Slotwrite (`$80:9184`) auf. Laden liest den Slot (`$80:914B`), stellt bei erfolgreicher äußerer Headerbedingung zuerst den Field-Snapshot (`$8E:B993`) und danach den inneren Save-Record (`$85:C60E`) wieder her.
- Der innere Recordpfad prüft zuerst seine 0x435-Byte-Prüfsumme und übernimmt danach Party-/Field-Recorddaten. Damit sind direkte Callerreihenfolge und Snapshotbereiche belegt; Endzustände nach allen Kindroutinen und die sichtbaren Folgen einer fehlerhaften inneren Prüfsumme sind hier nicht abgeleitet.
- Walker-Datei: `research/map-and-event-index.md`. Keine ROMpayload, kein Build/Test oder Emulatorlauf in diesem Arbeitsschritt.
- Nächste Arbeit: Übergänge nach dem Field-/Recordrestore und die Map-Reload-Kinder weiter auf Conditionbit-Schreibzugriffe prüfen; danach diese Lebenszyklusmatrix mit weiteren Systemzuständen abgleichen.


### Reloadkind für Präsentationszustand abgegrenzt am 2026-12-29

- Geprüft: Adressmapping in `docs/FUNCTION_INDEX.md`, `field/field_reload.c` und `field/field_presentation_reset.c`.
- Reloadkind `$8E:BA81` ist `Lufia2FieldResetPresentationState`. Seine expliziten Stores betreffen Kamera-/Animationsslots, Textzustand, Layeroffset, Requests und Animationsmasken; kein Store liegt im CHOICE_FLAGS-Bereich `$7E:093B-$7E:097A`.
- Der Befund gilt nur für diesen Helper. Andere Reloadkinder und das abschließende Kind bei `$83:B154` werden dadurch nicht pauschal als frei von indirekten Zustandsänderungen bewertet.
- Walker-Datei: `research/map-and-event-index.md`. Keine ROMpayload, kein Build/Test oder Emulatorlauf.
- Nächste Arbeit: übrige Reloadkinder anhand ihrer Funktionszuordnung abgleichen und anschließend die gesamte Conditionbit-Lebenszyklusmatrix aktualisieren.


### Weitere direkte Reload-Helper geprüft am 2026-12-29

- Geprüft: Adressen in `docs/FUNCTION_INDEX.md` plus `field_scene_graphics.c`, `field_scene_actors.c` und `actor/sprite_reset.c`.
- Die direkten Implementierungen bei `$80:EF8E` (Scene Graphics), `$83:A76D` (Scene Actors rebuild) und `$83:AB61` (Sprite Allocation Reset) schreiben das CHOICE_FLAGS-Aliasfeld `$7E:093B-$7E:097A` nicht direkt. Sprite-Reset schreibt seine Allocation-Flags.
- Das ist keine transitive Garantie für verschachtelte Kindaufrufe oder breite Transfers. Die offene Aussage bleibt auf die direkten Helper begrenzt.
- Walker-Datei: `research/map-and-event-index.md`. Keine ROMpayload, kein Build/Test oder Emulatorlauf.
- Nächste Arbeit: Reload-Subcalls weiter verfolgen, besonders Actor-Rebuild und Abschluss bei `$83:B154`; Änderungen nur nach klaren Speicherbelegen festhalten.


### Eventflag-Adressen vom Conditionarray abgegrenzt am 2026-12-29

- Geprüft: `system/system_flag_read.c`, `text/text_engine.c`, `field/field_diagnostics.c`, `cave/cave_exit.c`, `field/field_scene_reset.c`.
- Die regulären Eventflagpfade berechnen aus einer 8-Bit-Flagnummer den Byteindex `flag >> 3`; damit sind nur die 32 Bytes `$7E:077E-$7E:079D` erreichbar. Der Ancient-Cave-Carrypfad erzeugt Flagnummern im begrenzten Bereich `$C8-$D0`. Diese Zugriffe reichen nicht bis zum CHOICE_FLAGS-Bereich `$7E:093B-$7E:097A`.
- Damit ist der Namensbereich `WRAM_EVENT_FLAGS` nicht als Alias für das gesamte 0x22C-Byte-Snapshotsegment zu verstehen; das Snapshotsegment fasst mehrere getrennte Felder zusammen.
- Walker-Datei: `research/map-and-event-index.md`. Keine ROMpayload, kein Build/Test oder Emulatorlauf.
- Nächste Arbeit: verbleibende Übergangs- und Eventscriptpfade nach anderen Schreibwegen in den Conditionbereich durchsuchen; die konkrete Datenbelegung bleibt payloadabhängig.


### Direkte CHOICE_FLAGS-Referenzen inventarisiert am 2026-12-29

- Repositoryweite gezielte Suche nach Aliasname und Adresse in `lib/lufia2-decomp/src`.
- Direkte Leser: Mapobjektinitialisierung, bedingtes Eventobjekt D5, Gruppenobjektzählung und Rewardkandidaten-/Rewardpfade. Direkte Schreiber: Rewardclaim/Choice-Verbrauch und Saved-Scene-Reset. Capture/Restore erfolgt zusätzlich über den belegten 0x22C-Byte-Feldsnapshottransfer.
- Reguläre Eventflags adressieren mit 8-Bit-Flagindex nur `$077E-$079D` und nicht CHOICE_FLAGS. Die Inventur erfasst symbolische Direktreferenzen; indirekte Transfers müssen weiter separat anhand ihrer Bereichsgrenzen geprüft werden.
- Walker-Datei: `research/map-and-event-index.md`. Keine ROMpayload, kein Build/Test oder Emulatorlauf.
- Nächste Arbeit: Übergangspfade mit breiten Kopien prüfen und dann zum nächsten offenen Systembereich übergehen.


### Arek-Auftritt: Sekundärreferenzen erweitert am 2026-12-29

- Geprüfter externer Stand: `TequilaJosh/Lufia-Forge` `d3bbf3194b3e642b5c487ac645711fa9eed39d10`.
- JSON-Suche findet genau zwei Arek-Strings in Storyflaglabels/-notizen: `0x7B` (Arek-Daos-Schrein, Map `02`, Szene 01) und `0x59` (Tower of Truth 6F, Map `BD`, Talk 12; Iris nennt „Sir Arek“).
- Ergänzende Toolreferenzen: Sprecherdatei labelt Sprite `0x4C` als Arek; Persistent-Actor-Code beschreibt Actorrecords `10-4F` und Eventkommando `35`; Cutscene-/Map-Dokumentation erklärt die Stage für Storyactors. Spritecode, Persistent-Actor-ID und konkreter ROM-Event sind getrennte Belegarten und wurden nicht gleichgesetzt.
- Fazit: ein späteres Arek-bezogenes Event ist durch den Sekundärindex belegt; ob Arek in der unveränderten US-ROM sichtbar ist oder selbst spricht, bleibt ohne ROMpayload/Eventrecord offen. Kein Hinweis auf geheimen oder ungenutzten Trigger.
- Walker-Datei: `research/arek-and-arek-daos-shrine.md`. Keine lokale ROMpayload und keine Original-Laufzeitbeobachtung.
- Nächste Arbeit: konkrete externe Event-/Actorzuordnung weiter auflösen, ohne sie als US-ROM-Fakt auszugeben; Originalverifikation bleibt ROM-/gamedata-abhängig.


### Storyactor-Versetzkommando mit lokalem Handler verknüpft am 2026-12-29

- Geprüft: lokales `text/text_engine.c`, `text/text_internal.h`, `text/text_party_commands.c`, `field/field_event_script.c`, `field/event_script_internal.h`; externe Lufia-Forge-Symbole/Events-Dokumentation am Commit `d3bbf3194b3e642b5c487ac645711fa9eed39d10`.
- Die Text-/Storyscript-Dispatchtabelle `$80:CA14` und der Slot-Feld-Eventdispatcher `$80:E5A4` sind unterschiedliche Maschinen. Daher bedeutet `$35` im ersten Pfad Storyactor versetzen (`$80:B2B1`), im zweiten Pfad Variable vergleichen/verzweigen.
- Lokal rekonstruiertes `SetObjectLocation` liest Storyactor-ID, Ziel-Map und Start; wenn der Actor auf der aktuellen Map steht, setzt es Zustandbit `$04` und räumt Mapbelegung, danach aktualisiert es gespeicherte Map/Startdaten. Der konkrete Arek-Actorrecord und dessen Aufruf aus Map `BD` / Talk `12` bleiben unbestätigt.
- Walker-Dateien: `research/events-and-puzzles.md`, `research/arek-and-arek-daos-shrine.md`. Keine ROMpayload oder Original-Laufzeitbeobachtung.
- Nächste Arbeit: Mapwechsel-Setup lokal bis zum Erzeugen persistenter Storyactor-Actors verfolgen und mit dem Versetzhandler verbinden; konkrete Arek-Daten erst bei zugänglicher ROM-/gamedata-Payload verifizieren.


### Storyactor-Versetzen bis Mapload verfolgt am 2026-12-29

- Geprüft: `text/text_party_commands.c` (`SetObjectLocation`) und `field/field_session_setup.c` (`InstallSessionActors`).
- Der Versetzhandler aktualisiert gespeicherte Ziel-Map `$085E + Index` und Startnummer `$089E + Index`; steht der Actor auf der aktuellen Map, setzt er Actorzustandsbit `$04` und räumt seine Mapbelegung.
- Beim Mapsetup durchläuft der Actorinstaller 64 gespeicherte Storyactor-Slots, ignoriert `$FF`, vergleicht den gespeicherten Mapwert mit der aktuellen Map und stellt passende Actoridentität/Sprite sowie den gespeicherten Start wieder her. Damit ist der allgemeine Versetz-/Wiedererscheinenspfad quellseitig nachverfolgt.
- Das belegt weiterhin nicht, dass die Storyactor-ID, die im Tower-of-Truth-Talk erwähnt wird, Arek ist oder dort sichtbar ist.
- Walker-Dateien: `research/events-and-puzzles.md`, `research/arek-and-arek-daos-shrine.md`. Keine ROMpayload und keine Original-Laufzeitbeobachtung.
- Nächste Arbeit: konkrete Storyactor-ID-/Sprite-Zuordnung für Tower Map `BD`, Talk `12` nur mit ROM-/gamedata-Payload verifizieren; unabhängig davon weitere offene Quest-/Rätselketten aus vorhandenen strukturellen Quellen erschließen.


### Walker-Projektbereich und Linux-Build am 2026-12-29

- Der Projektbereich in `Gravarium/Arcanorum-worker/projects/lufia2/` enthält die Analyseberichte und einen gepinnten Submodul-Link auf den Recompiler-Checkout. Die konkreten Projekt-/Submodul-Commits, Clone-Anleitung, Grenzen beim ROM-/Payload-Transfer und Inventar sind in `SOURCE-CHECKOUT.md` und `research/project-inventory.md` verzeichnet.
- Der lokale Checkout `/workspace/Lufia2SNESRecomp` stand auf `8c0c315d036ce38f48c18c1c766c78c7082e180b`; Submodule: `lib/lufia2-decomp` `91041650eadc44c80801a24eca026ecf43689590`, `lib/snesrecomp-platform` `25dc98101fa9fdc1aead9c8c0c75c154cf1958b6`.
- Ausgeführt: `cmake --build build/linux --parallel 2` erfolgreich. `ctest --test-dir build/linux -N` und `ctest --test-dir build/platform-tests -N` registrieren jeweils 0 Tests; daher wird kein CTest-Erfolg behauptet.
- Ausgeführt: `./build/capsule_resume_test` erfolgreich, Ausgabe `capsule resume harness: 178 checks passed`. Die Harness-Quelldatei wurde nun unter `projects/lufia2/tests/capsule_resume_test.c` im Walker-Bereich gespeichert; das Ergebnis prüft synthetische Quellcodefälle, keine ROM-Daten oder Originalspiel-Laufzeit.
- Grenze: In diesem Schritt lag keine ROM-/`gamedata`-Payload im Workspace. Der Build und Harnesslauf belegen weder ein spielbares Originalverhalten noch vollständige Quest-/Map-/Eventdaten.
- Nächste Arbeit: weiter die offenen Caller- und Zustandsübergänge aus den Forschungsberichten nachverfolgen und jeden neuen reproduzierbaren Befund im selben Walker-Bereich protokollieren.


### Scene-Reset-Caller abgegrenzt am 2026-12-29

- Geprüft: `field_scene_reset.c`, `field_reload.c`, `field_restore.c`, `field_session_setup.c` sowie `docs/FUNCTION_INDEX.md` im gepinnten Lufia2Decomp-Submodul.
- `$83:ADDF` ist `Lufia2FieldResetSavedScene`, `$83:ADCA` dessen übergeordneter ResetScene-Pfad. Session-/Destinationsetup ruft `$83:ADDF` explizit auf. `$83:B062` ist dagegen `Lufia2FieldRestore`, ein Display-/Arbeitsbufferpfad, der u. a. vom Map-Reload aufgerufen wird.
- Direkter FieldRestore setzt Display-/PPU-Zustand zurück und überträgt seine Working Buffers nach Bank `$A6`; dieser Helper schreibt CHOICE_FLAGS `$7E:093B-$7E:097A` nicht direkt. Der Map-Reload-Childlist ruft `$83:B062`, nicht `$83:ADDF`, auf. Damit ist die frühere Resetabgrenzung präzisiert, ohne Childroutinen des gesamten Callgraphen pauschal auszuschließen.
- Walker-Datei: `research/map-and-event-index.md`. Keine ROMpayload, kein Build oder Laufzeittest in diesem Schritt.
- Nächste Arbeit: konkrete übergeordnete Eintrittsbedingungen der Scene-/Destinationpfade weiter verfolgen und Zustandsänderungen nur dort verallgemeinern, wo Caller und Kindpfade belegt sind.


### Sessionstart-Resetkaskade am 2026-12-29

- Geprüft: `Lufia2FieldBeginSessionSetup`, `RunSessionSelection`, `SelectSessionDestination` und die Scene-Reset-Wrapper im gepinnten Submodul.
- Der Sessionstart ruft `$83:ADCA` zunächst immer auf. Direct-Page-Byte `$47`, Bit 7, wählt danach entweder den direkten Map-2-Vorbereitungspfad oder Sessionauswahl. Der Auswahlpfad ruft `$83:ADCA` ein zweites Mal auf, verwendet anschließend `$83:B062` als `FieldRestore` und verzweigt über `$7E:0B51 & $80`. Bei gelöschter Maske $80 ruft `SelectSessionDestination` nochmals `$83:ADDF` direkt auf.
- Damit sind in diesem Branch zwei Scene-Clear-Wrapper-Aufrufe und im Zielwahlzweig ein zusätzlicher direkter Scene-Clear belegt. Fachliche Bedeutung der Bits ist im geprüften Ausschnitt nicht benannt und bleibt offen.
- Walker-Datei: `research/map-and-event-index.md`. Keine ROMpayload, kein Build oder Laufzeittest.
- Nächste Arbeit: Callers oberhalb des Sessionstart-Einstiegs untersuchen, um die DP-/WRAM-Branchbits nur mit belegten Quellen einem Spielzustand zuzuordnen.


### Session-Setup-Eingänge abgegrenzt am 2026-12-29

- `$83:ACEF` ist der direkte Einstieg `Lufia2FieldSelectSessionSetup`; im Quellcode wird er u. a. vom Textkommando `RESTART_FIELD`, der FieldMenuRequest-Rückkehr, bestimmten BattleReturn-Ergebnissen und dem World-Encounter-Ergebnis 1 erreicht.
- Diese Callers führen in `RunSessionSelection` und umgehen den DP-`$47`-Test von `Lufia2FieldBeginSessionSetup`. DP-Adresse `$47` ist modulübergreifend ein wiederverwendeter Eingabe-/Scratchslot und wird deshalb nicht als globales Flag interpretiert.
- Walker-Datei: `research/map-and-event-index.md`. Nur Quelltext-/Callsiteprüfung, keine ROMpayload und keine Laufzeitbeobachtung.
- Nächste Arbeit: Aufrufersemantik der vier Übergänge einzeln mit deren Zustandsvorbereitung abgleichen; die gemeinsame Adresse allein beweist keine identische Ursache.


### Rückkehr-Caller mit Übergabedaten geprüft am 2026-12-29

- Geprüft: Text-RESTART_FIELD, FieldMenuRequest, BattleReturn und WorldEncounter-Aufrufer von `$83:ACEF`.
- BattleReturn erreicht den Sessioneinstieg nur bei Resultatbyte `1` und Map-ID außerhalb `$F0/$F1`; auf den beiden ausgeschlossenen IDs ruft es `$84:8B9C`. Der WorldEncounterpfad vergleicht sein Ergebnis ebenfalls mit `1` und setzt vor `$83:ACEF` Programmbank `$83` plus Stack `$1FFF`. Menü-/Textpfade bereiten den Stack für denselben Einstieg vor.
- Resultatwert `1` ist in den beiden Feldern getrennt belegt; eine gemeinsame fachliche Deutung bleibt offen.
- Walker-Datei: `research/map-and-event-index.md`. Keine ROMpayload oder Laufzeitbeobachtung.
- Nächste Arbeit: Callerspezifische Branches nach `$83:ACEF` über `RunSessionSelection` hinaus bis zum ausgewählten Map-/Transitionziel verbinden, ohne die unbekannten Resultatlabels zu ergänzen.


### ResumeSessionSetup-Mapreentry am 2026-12-29

- Geprüft: `field_session_setup.c`, `field_map_load.c`, `field_map_install.c`, `field_reload.c`, `scene_bootstrap.c`, `field_cell_edges.c`, Actor-Rebuild und Sprite-Reset; Adressen gegen den gepinnten Funktionsindex abgeglichen.
- Im Resumezweig folgt auf Map-Eventinitialisierung, Scene-Recordbasis und Mapheader das Reset-/Rebuild von Sprite- und Actorzustand. Zwei `A=$10`-/Reloadbyte-Tests stehen vor Maptext- und Mapinstall-Child. Danach folgen Cell-Edge-Trace, Songpfad, Scrollspeed-Reset, `FieldReloadMap`, Fade-in und Übergabe an `$83:8000`.
- Reloadbit `$10` bleibt semantisch unbenannt. Die direkte Resume-/Map-Reloadsequenz ruft `$83:ADDF` nicht auf; keine pauschale Aussage über indirekte Kinderwirkungen.
- Walker-Datei: `research/map-and-event-index.md`. Keine ROMpayload, kein Build oder Laufzeittest.
- Nächste Arbeit: Übergabe der Mapdestination- und Reloadfelder in `FieldLoadMapHeader`/`FieldInstallMap` bis zur ersten Event-/Objectinitialisierung weiter verbinden.


### Map-ID bis Event-/Objektinitialisierung verbunden am 2026-12-29

- Geprüft: `SessionDestination`, Mapheaderwahl, Mapinstaller, Event-Start und Pending-Object-Initialisierung.
- `$05AC` (current Map ID) und `$05AE` (destination Map) sind verschiedene Felder. Headerpointertabellen und `SessionDestination` verwenden `$05AC`; Reloadbyte `$05B3` wird beim `SessionDestination`-Helper auf 1 gesetzt.
- `WRAM_FIELD_MAP_FLAGS.bit0` wählt Cave-Headerpointer/`CaveBuildMapHeader` und überspringt den normalen Mapinstall-Block, wenn gesetzt; bei klarem Bit laufen reguläre Ressourcen-/Attributinstallation, Map-Eventreset, Pending Objects, Object Conditions und Saved Object Controls.
- Nach Headerrecords folgen Map-Eventinitialisierung, `FieldStartEvent` mit X=0/Y=`$001E` und EventTimerTick. Die Funktionsfolge ist belegt; Scriptbytes und sichtbares Verhalten bleiben ROM-/gamedata-abhängig.
- Walker-Datei: `research/map-and-event-index.md`. Keine ROMpayload, kein Build oder Laufzeittest.
- Nächste Arbeit: `FieldInstallMap`-Attributgridquelle, Mapresource-ID und Position/Actorinstall noch genauer mit Loader- und Destinationpfad verknüpfen.


### Mapresource-/Sectionlayout verfolgt am 2026-12-29

- Geprüft: `field_map_install.c`, `field_section_entries.c`, `field_sections.c`, `field_attributes.c` und Wram constants.
- Im normalen Mapresource-Loader wird der erste Resource-Selector als 16-Bit `2*MapID + $003F` gebildet. Ein optionaler zusätzlicher Selector hängt von `$CF:F90E + MapID` und dem unteren Nibble des Worts `$CF:F9FE + 2*MapID` ab; es folgt der Wortwert plus `$0162`. Ein abschließender DecompressMapData-Selector ist Byte `$CF:F72E + MapID` plus `$0130`.
- Sectionlayout im Stream: Countbyte, sechsbyteiges Listenpräfix, je Section 4-byte Recordprefix plus zwei Bytes pro Width×Height-Zelle. Width/Height sind Bytewerte. Der Packed-Attribute-Builder nimmt Bits `$30` aus Zellenbyte 1 und packt vier Zwei-Bit-Attribute pro Zielbyte ab `$7F:C000`.
- Selector- und Tabellenpayloadwerte bleiben ohne ROM/gamedata offen. Keine Tests oder Laufzeitbeobachtung in diesem Schritt.
- Walker-Datei: `research/map-and-event-index.md`.
- Nächste Arbeit: Resource selector/Section branch conditions mit den tatsächlichen Layer-Slots und Map-Headerwerten verbinden; danach Grenzen und unbekannte Attribute-Codierung als getrennte Punkte aktualisieren.


### Section-Slots und aktive Layerauswahl am 2026-12-29

- Geprüft: Sectionrecordparser, Layerbreiten/-höhen, Cellbasepointer, PresentationReset und Attribute-Builder.
- Records/Cellbase/Width/Height/Sectionwort werden in parallelen bank-$7F-Arrays mit je zwei Byte Slotabstand gespeichert; `$7F:D038` zählt belegte Slots in Byteeinheiten. `$05AA` wird als Byteoffset in diesen Arrays verwendet.
- `FieldResetPresentationState` setzt `$05AA=2`, also numerisch Slotindex 1. Packed builder und SectionSize publisher lesen `$05AA` direkt; der finale Attribute builder erhält den Slotoffset als A-Argument, das `FieldReloadMap` vorher aus `$05AA` lädt. Keine fachliche Layerbezeichnung oder garantierte Belegung dieses Slots ohne Mapresourcepayload.
- Walker-Datei: `research/map-and-event-index.md`. Keine Tests oder ROM-/Laufzeitprüfung.
- Nächste Arbeit: prüfen, wann der erste Attributaufbau stattfindet und welche Quellbytes dabei die finalen `$7E:4000`-Zellattribute bilden; die ungelabelten Bits bleiben getrennt von belegten Transformationsregeln.


### Mapattribut-Repräsentationen abgegrenzt am 2026-12-29

- Geprüft: `field_attributes.c`, `field_section_entries.c`, `field_publish.c` und deren direkte Caller/WRAM-Basen.
- Rohe Zellen nutzen 2 Byte; Metatile-ID ist `byte0 | ((byte1 & 3) << 8)`. Der gepackte Attr-Strom ab `$7F:C000` enthält vier Zwei-Bitwerte pro Byte aus Rohzellbyte1-Bits `$30`; der Unpackpfad ersetzt nur diese Bits in den Cellbytes.
- `$7E:4000` wird in einem getrennten Pass mit `class_bits | ((byte1 & 0x0C) << 2)` aufgebaut; der Klassifikationswert kommt aus der Metatile-Attributtabelle. Danach folgen Overlaypasses für sichtbare Actorzellen, Maprecordzellen, Celllisten und Pending Objects.
- Masken/Transformationsfakten sind quellverifiziert; semantische Gelände-/Kollisionslabels und reale Datenwerte bleiben ohne ROM-/gamedata-Payload offen.
- Walker-Datei: `research/field-and-collision.md`. Keine Tests oder Laufzeitbeobachtung.
- Nächste Arbeit: konkrete übergeordnete Reihenfolge der Pack-/Unpack-/Probeaufbaupfade verfolgen und verbleibende Index-/Zellenrandbedingungen prüfen.


### Attribut-Aufrufreihenfolge ergänzt am 2026-12-29

- Der Karteninstallationspfad baut gepackte Cellattribute ab `$7F:C000`; im untersuchten Resume-Pfad folgt danach `FieldTraceCellEdges` (`$80:F821`), das zunächst `FieldUnpackAttributes` (`$80:ED0E`) ausführt.
- Ein späterer `FieldReloadMap`-Pfad ruft `FieldBuildAttributes` (`$80:ED9C`) auf und erzeugt das finale Grid ab `$7E:4000`. Das ist für diesen Resume-Pfad belegt, nicht als universeller Ablauf für alle Mapwechsel.
- Weitere Tracer-Callsites (`$83:B41C/$83:8592/$8E:B299`) und `FieldClearCellFlagsAndPublish` (`$80:FBCE`) sind getrennte Aufrufer. Letzterer entpackt, löscht Flags und publiziert, baut aber nicht unmittelbar das finale Attributgrid.
- Bericht: `research/field-and-collision.md`. Keine ROM-/gamedata-Payload oder Original-Laufzeitbeobachtung verfügbar; echte Layerwerte und tatsächliche Aufrufhäufigkeit bleiben offen.
- Die weiteren Tracer-Callsites sind eingeordnet: `$83:B41C` in `StartSessionMap`, `$83:8592` in `Lufia2FieldRunMapTransition`, `$8E:B299` in `Lufia2FieldSwitchDisplayScene`. Das sind getrennte Start-/Übergangspfade; keine Laufzeithäufigkeiten daraus abgeleitet.
- Nächste Arbeit: die drei zusätzlichen Tracer-Callsites jeweils bis zu ihrem übergeordneten Setup-/Redraw-Grund verfolgen; anschließend Bewegungsprobe → Zellcode → Region/Event-Callbacks verbinden.


### Feldloop- und Regions-Eventpfad ergänzt am 2026-12-29

- Der normale Frame-Updatepfad erreicht den Triggerdienst `$83:81C6` über den Callsite `$83:808C`. Quellreihenfolge: Timerupdate, bedingte Actorkontaktprüfung, Pending-Event-Auswahl/Eventstart, danach bedingte Regionsrechtecke.
- Die Regionsprüfung ruft Stair/Slope-, Area- und abhängig vom Zustand Eventrechteck-Scans auf. Danach kann `$83:FB71` Scene-Werte `$0B/$0C/$0D` an MP-Recovery, HP-Recovery oder Save-Menü weiterleiten. Das sind belegte Codezweige; konkrete Maprecords und tatsächliche Laufzeitbelegung fehlen.
- Bericht: `research/field-and-collision.md`. Nächste Arbeit: Rechteckrecord-Layout ab `$7E:F000` und Eventstartparameter mit den vorhandenen Map-/Eventtabellen verbinden; keine fachlichen Bezeichnungen ohne konkrete Payload ergänzen.


### Feld-Rechtecklisten vermessen am 2026-12-29

- `$7E:F000` enthält die vom Triggercode verwendeten Pointerfelder. `FieldRectSearch` lädt den Listenpointer, iteriert mit Caller-Schrittmaß und stoppt auf Recordbyte `$FF`. Bound-Checks sind `x_min <= x < x_max` sowie `y_min <= y < y_max`.
- Die Callers verwenden Pointeroffsets/Schrittmaße `02/15`, `0A/5`, `0C/5` und `06/9`. Der Item-Regions-Caller nutzt `F002` mit 15-Byte-Records, Rechteckfeldern bei `+5/+9` und Itembyte `+13`.
- Bericht: `research/field-and-collision.md`. Tatsächliche Pointerziele und ROM-Recordinhalte bleiben ohne Payload offen; nächste Arbeit verbindet diese Recordfamilien mit dem Map-Header-/Section-Ladepfad.


### Map-Header-Verbindung für Regionsrecords ergänzt am 2026-12-29

- `FieldLoadMapHeader` wählt den Normalheader über `$CF:FCBC`/MapID oder den Caveheaderpointer aus WRAM und übergibt den Pointer an `$83:057D` mit Ziel `$7E:F000`.
- Danach liest derselbe F000-Bereich sowohl Maprecord-Records (Startoffset bei `F016/F017`, Schritt 10, Bytefelder `+7/+8`) als auch Rechtecklisten-Pointer. Das belegt einen gemeinsamen Loader-/WRAM-Pfad, nicht gleiche Recordlayouts oder konkrete Werte.
- Bericht: `research/field-and-collision.md`. Offen bleiben `$83:057D`-Details und die ROM-Payloadwerte; nächste Arbeit trennt die F000-Recordfamilien nach Verbraucher und prüft Headerparameter/Pointerformate.


### F000-Verbraucher getrennt am 2026-12-29

- Der Bericht ordnet Pointerfelder und Recordformen nach Verbraucher: Maprecord-Records (10 Byte ab Offset F016), Pending-Object-Liste (3 Byte ab F028), Punkt-Eventliste (3-Byte-Suchschritt), Attributlisten (F026/4 und F01E/3) sowie Rectanglelisten.
- `F002` ist die belegte gemeinsame 15-Byte-Recordfamilie: Trigger-Rectanglefelder +1…+4; Itemregions-Rectangles +5…+8 und +9…+12; Itembyte +13.
- Bericht: `research/field-and-collision.md`. Noch offen: tatsächliche Pointer-/Recordpayloads und mapübergreifende Zuordnung der Punkt-Event-Pointerfelder.


### Punkt-Eventpointer-Caller zugeordnet am 2026-12-29

- `$80:E7FA` sucht 3-Byte-Punktrecords hinter dem Pointerfeld in X: Sentinel, Eventlistenindex, X und Y. Caller setzen Pointeroffsets `$1A/$1C/$1E/$2A` (Object wake/apply, Leader-facing action, Object event probe, interaction event).
- Bei Treffer wird das erste Recordbyte als verdoppelter Y-Index an `$80:E722` übergeben. Pointerfeld `$1E` wird zusätzlich als 3-Byte-Attributoverlayliste genutzt.
- Bericht: `research/field-and-collision.md`. Konkrete pro-Map-Records bleiben ohne Payload unbekannt.


### Punkt-Eventstart bis Timer ergänzt am 2026-12-29

- Ein getroffener Punktrecord liefert über `$80:E7FA` den Eventlistenindex an `$80:E722`; der Eventresolver prüft den Eintrag und legt bei Scriptbasis ungleich `$FF` einen Slot an.
- Acht Slots: der erste nicht-armed Timer wird gewählt; Startwert `$81`, Scriptpointer/Bank und Probe-X/Y werden gesichert. Bei voller Belegung fällt die Quelle auf Slot 0 zurück. `$80:CBAE` zählt armed Timer herunter und setzt fällige Scripts im Framepfad fort.
- Bericht: `research/map-and-event-index.md`. Per-Map-Pointer-/Scriptwerte und Laufzeitverhalten bei voller Slotbelegung bleiben payload-/runtime-offen.


### Event-Wait/Resume-Pfad ergänzt am 2026-12-29

- Wait-Opcode `$11` speichert Timerwert mit Armed-Bit sowie Fortsetzungs-Y und Scriptbank je Slot. `$80:CBAE` stellt den 24-Bit-Scriptzeiger wieder her und führt den Event-VM-Dispatcher fort.
- End disarmt den Slot; Yield pausiert ihn. Der Quellstand begrenzt einen VM-Lauf auf 4096 Opcodes und Fork-/Call-Nesting auf 8.
- Bericht: `research/map-and-event-index.md`. Sourcearithmetik ergänzt: Operand 0 speichert `$80`, wird beim nächsten Timeraufruf zu `$7F` und disarmt ohne Resume; Operand 1–127 resumed nach dieser Anzahl an Timeraufrufen. `$80`–`$FF` wiederholt über die unteren 7 Bits. Das ist statisch aus dem Quellcode hergeleitet, nicht im Original-Laufzeittest bestätigt.


### Workspace-Build geprüft am 2026-12-29

- Gepinnter Recompiler `8c0c315d036ce38f48c18c1c766c78c7082e180b` und Decomp-Submodul `91041650eadc44c80801a24eca026ecf43689590`.
- `cmake --build build/linux --parallel 2` erfolgreich.
- `ctest --test-dir build/linux --output-on-failure` beendet erfolgreich, meldet aber `No tests were found!!!`. Im lokalen Decomp-Checkout fehlt `tests/`; deshalb gibt es hier keine ausführbare Testsuite. Der Build ist belegt, ein Testpass nicht.
- Keine ROM-/gamedata-Payload im Workspace; keine originale Laufzeitprüfung.


### Session-Setup-Reset-Caller verfolgt am 2026-12-29

- `$83:ADCA` wird direkt aus `Lufia2FieldBeginSessionSetup` (`$83:ACC3`) und `RunSessionSelection` (`$83:ACF5`) aufgerufen. Der zweite Pfad ruft danach `$83:B062` für Field-Display-Restore auf.
- Der Boot-Handoff `$80:8281` wechselt nach Bank `$83` und übergibt an den Begin-Session-Einstieg `$83:ACB7`, der den Scene-Reset aufruft.
- Im Begin-Pfad führt `DP:$47.bit7=0` direkt in Map-ID/Zielmap 2 und Session-Mapvorbereitung; gesetztes Bit verzweigt in Sessionauswahl.
- Nach Reset+Displayrestore wählt `$7E:0B51 & $80 (Maske; Bit 7)` zwischen Destination-Auswahl (clear) und Resume-Session-Setup (set). Die fachliche Bedeutung beider Bits bleibt unbenannt.
- Bericht: `research/initialization-and-resets.md`; aktuelle Pins dort ergänzt, frühere Passagen wurden anschließend gezielt gegen den aktuellen Checkout geprüft; der historische Commit ist im flachen lokalen Submodul nicht mehr verfügbar, daher ist kein direkter Git-Diff möglich.


### Walker-Bereich und Resetbericht aktualisiert am 2026-12-29

- Bestätigt: `projects/lufia2/` ist der getrennte Projektbereich in `Gravarium/Arcanorum-worker` auf `codex/lufia2-project-area-20261120`. `.gitmodules` bindet `projects/lufia2/reference/Lufia2SNESRecomp` an `Cellenseres/Lufia2SNESRecomp`; der Projektbericht dokumentiert Recompiler- und Submodul-Pins. Forschungsberichte, Arbeitsprotokoll, Inventar und reproduzierbare Prüfharness-Quelle liegen daneben im selben Projektordner.
- `research/initialization-and-resets.md` ergänzt den aktuellen-Pin-Abgleich von Boot-Orchestrierung, Feldszene-Reset und Save-/Load-Aufrufen. Die alte Referenzrevision ist im flachen lokalen Decomp-Submodul nicht vorhanden; daher wird kein historischer Diff behauptet.
- Buildstatus bleibt: `cmake --build build/linux --parallel 2` erfolgreich; CTest registriert keine Tests; separater Capsule-Harness hat laut vorherigem Protokoll 178 synthetische Checks bestanden. Keine ROM-/gamedata-Payload im aktuellen Workspace.
- Nächste Arbeit: Reset-/Restorematrix weiter bis Title/Continue, Kampfende und konkrete Map-/Questrecords verbinden; zusätzlich fehlende `gamedata`-abhängige Belege offen halten.


### Battle-Niederlage bis Feld-Session verbunden am 2026-12-29

- Geprüft: src/battle/battle_outcome.c, src/field/field_battle_transition.c, src/field/field_session_setup.c und src/system/wram.h am Decomp-Pin 91041650eadc44c80801a24eca026ecf43689590.
- Ergebnisroutine: Gruppenstatus über nichtnullen Recordpointer und Statusbit $04; Enemyende schreibt Ergebnis 0, Partyende bei weiter vorhandenem Gegner Ergebnis 1 und leert anschließend Party-Statusbytes.
- Feldrückkehr: Resultat 1 auf Map $F0/$F1 ruft Ancient-Cave-Defeat $84:8B9C; auf anderen Maps geht es nach $83:ACEF (Sessionauswahl). Der normale Ausgang geht über Feldtransition und Eventstart $80:E722.
- Dateien: research/battle.md und research/initialization-and-resets.md. UI-/Game-Over-/Continue-Bedeutung, Heilung und ROM-Laufzeit bleiben offen; dies ist ein Quellpfadbefund.


### $7E:0B51-Caller eingegrenzt am 2026-12-29

- Geprüft: field_session_setup.c, save_menu_dispatch.c, battle_results.c und alternate_display.c am gepinnten Decomp-Submodul.
- Session-Setup liest Bit 7 für Resume/Destination und Bit 2 für die Zielauswahl. Das Save-Menü schreibt dort auch WRAM_MENU_LIST_INDEX und löscht das Byte in einem eigenen Slotpfad; BattleResults und AlternateDisplay lesen andere Bits desselben Bytes.
- BattleCheckOutcome und FieldBattleTransition schreiben $7E:0B51 nicht direkt. Keine globale Bitbedeutung und keine Game-Over-Deutung daraus abgeleitet.
- Bericht: research/initialization-and-resets.md. Offen: übergeordnete Caller-Initialisierung vor $83:ACEF sowie Laufzeitwert im normalen Kampf-Niederlagepfad.


### Direkte Session-Handoff-Blöcke geprüft am 2026-12-29

- Unmittelbare Übergaben an $83:ACEF aus RESTART_FIELD, World-Encounter-Ergebnis 1, Feld-Menü-Rückkehr und Battle-Niederlage geprüft.
- Diese Handoff-Blöcke schreiben $7E:0B51 nicht direkt. Das entscheidet weder über frühere Kindaufrufe noch den Wert im Laufzeitpfad.
- Bericht: research/initialization-and-resets.md.


### B51-Bitmasken mit 65816-BIT gegengeprüft am 2026-12-29

- Korrektur: OpBitValue erhält eine Bitmaske, keinen nullbasierten Bitindex. Die Sessionzielauswahl testet Maske $02 (Bit 1), die Resume-/Destinationwahl Maske $80 (Bit 7). Eine frühere Notiz mit Maske $04 war falsch.
- Korrektur im Kampfbericht: das Reward-Gate prüft A & $03 != 0, nicht Statusbit $08. Bei Treffer läuft ResultScaleReward für EXP und Gold, das jeweils einmal 24-Bit nach links schiebt, bei fehlendem Carry ein zweites Mal und danach begrenzt. Die semantische Bedeutung der unteren B51-Bits bleibt offen.
- Quellstellen: core/cpu_ops.h, field_session_setup.c, battle_results.c und metadata/memory_map.toml. Berichte: research/battle.md, research/initialization-and-resets.md, research/map-and-event-index.md.


### HP-Delta-Anwendung quellseitig präzisiert am 2026-12-29

- Geprüft: Lufia2BattleApplyTargetAction ($85:D0CD), ApplyHitPointChange und WRAM_BATTLE_APPLIED_HP_CHANGE im aktuellen Decomp-Pin.
- 16-Bit-Semantik: positive Änderung führt erst 16-Bit-ADC, danach unsigned CMP gegen MaxHP; das Compare-Carry löst die Kappung aus, ein mögliches ADC-Wrap-Carry wird nicht separat geprüft. Negative Änderung wird per ADC-Carry-Unterlauf an null begrenzt; HP=0 setzt Statusmaske $04 und meldet Defeat. Ob legitime Tabellenwerte den positiven Wrap-Randfall ausschließen, ist ohne Payload offen.
- Das incoming Delta wird vor dem Clamp in WRAM_BATTLE_APPLIED_HP_CHANGE ($7E:0A2E) kopiert und dort im Helper nicht überschrieben; UI-Verwendung dieses Slots bleibt separat zu prüfen.
- Bericht: research/battle.md. Tabellenwerte, Vorberechnung der Deltaquellen und Original-Laufzeitpfade bleiben offen.


### HP-Skalierung und Varianzpfad erweitert am 2026-12-29

- Geprüft: ScaleHitPointChange, ShiftDamageProduct und das gemeinsame 16×8-Multiply $80:834C. 24-Bit-Produkt, vier logische Rechtsshifts, High-Byte-Overflow-Handoff an $85:D243/$85:D2AB, anschließende Varianz- und Verteidigungsreihenfolge dokumentiert.
- Der Safe-Path verwendet 16-Bit-Summen ohne Carry-Sättigung beim Addieren des Varianzanteils; kein Spieler-Kurzformel-Claim, weil Aktionsbereiche und Tabellenpayload fehlen.
- Bericht: research/battle.md. Native Overflow-Fortsetzung und konkrete Data-/RNG-Eingaben bleiben offen.

### Native-Overflow-Zweig des Kampfpfads am 2026-12-29

- Systeme: HP-/Heilungsskalierung, native 65816-Fortsetzung und Resetvektor.
- Geänderte Datei: projects/lufia2/research/battle.md.
- Geprüfter Quellstand: Lufia2SNESRecomp 8c0c315d036ce38f48c18c1c766c78c7082e180b; Lufia2Decomp 91041650eadc44c80801a24eca026ecf43689590.
- Belegstatus: USA-Listing für $85:D243/$85:D2AB assembliert und Bytes/Branchziele geprüft. BRK-Vektor $FFE6 zeigt auf $FFAA; Recompiler-Bridge behandelt $80:FFAA als Reset-Sprung zu $80:8000. Diese Aussagen betreffen den statischen Listing-/Bridgepfad.
- Tatsächlich ausgeführte Prüfung: Listing in Python assembliert; Bytes an beiden Overflowadressen und Vektorbytes gelesen. Bridgefunktionen RunRomBreak/RunRomBoundary/RunResetJump gezielt gelesen. Ein Python-Grenzcheck testete alle 8.421.376 Kombinationen aus Delta-Beträgen 0–32768 und Skalen 0–255 gegen die abgeleitete Schwelle P >= $100000; alle bestanden. Kein ROM-Laufzeittest.
- Zusatzbefund: Der Carry-Zweig des HIT_CHANCE-Vergleichs setzt DAMAGE_SCALE auf 16; bei allen signed 16-Bit-Deltas bleibt das Produkt unter der Overflow-Schwelle. Der Verfehlungs-/Carry-Gegenpfad schreibt die Skala nicht, sondern erhält das kopierte Source-Action-Feld (Offset +18); dessen Werte und Semantik sind offen.
- Offen: Ob legitime Originaldaten diesen übrigen Pfad bis zum BRK bringen und welche Reset-Semantik das Original beabsichtigt. Kein Sättigungswert behauptet.

### Battle-Source-Action-Pointer weiter zurückverfolgt am 2026-12-29

- Geänderte Datei: research/battle.md.
- USA-Listing-Store geprüft: `$81:EC5E`/`$81:ED3D` setzen den Low-Word-Teil von `$B8` aus `$F44E`; `$81:EC67`/`$81:ED46` setzen `$B5` aus `$F4D6`; `$85:D743`/`$85:D748` wiederholen die Paare.
- Die WRAM-Header benennen `$7F:F44E` als Action Work und `$7F:F4D6` als Saved Target Word. Die Stores belegen nicht für sich den High-Byte-Wert der 24-Bit-Indirect-Pointer und schließen den konkreten Caller zu `$85:CE6F` nicht. Dieser Zusammenhang bleibt offen.
- Prüfung: gezielte Suche in gesamtem USA-Listing plus Quelllektüre der Pointerverwendung in `battle_followup.c` und der WRAM-Definitionen. Kein ROM-/Laufzeittest.

### Battle-Action-Presentation-Aufrufkette ergänzt am 2026-12-29

- Geänderte Datei: research/battle.md.
- `$81:B057` ruft nach seinen Vorprüfungen in Reihenfolge `$85:CD8C` (Save Action Work), `$85:CE21` (Alternate-Action-Vorbereitung), `$85:CD9B` (Restore Action Work), Messagepfad und `$81:B08A` auf.
- `$85:CE21` ruft `$85:CE6F` zur Zielvorbereitung. Der gespeicherte Work-Block ist 136 Byte; der Save/Restore-Code kopiert zwischen `$7F:F44E` und `$7F:F4D6`.
- Grenze: Die genaue 24-Bit-Pointerbank bei jedem Eintritt in `$85:CE6F` und konkrete Quellwerte des Skalenfelds sind weiter offen. Keine ROM- oder Laufzeitprüfung.

### Recompiler-Build und Harness erneut geprüft am 2026-12-29

- Geänderte Datei: tests/README.md.
- Geprüfter Quellstand: Recompiler `8c0c315d036ce38f48c18c1c766c78c7082e180b`; Decomp `91041650eadc44c80801a24eca026ecf43689590`.
- `cmake --build build/linux --parallel 2` erfolgreich; `ctest --test-dir build/linux --output-on-failure` erfolgreich, aber keine CTest-Tests registriert.
- Standalone Capsule-Harness mit `-std=c11 -Wall -Wextra -Werror` frisch kompiliert und ausgeführt: 178 Checks bestanden.
- Prüfumfang und Grenzen in tests/README.md. Keine ROM- oder In-Game-Prüfung.

### Arek-Literalsuche im lokalen Quellencheckout wiederholt am 2026-12-29

- Geänderte Datei: research/arek-and-arek-daos-shrine.md.
- Exakte Wortsuche nach Arek/Daos über USA-/Japan-Programmlistings, Decomp-Source, Metadaten, ENHANCEMENTS.md und docs: einziger Treffer `ENHANCEMENTS.md:19` (Arek Daos Shrine in Widescreen-Abdeckung).
- Lokale Dateisuche fand keine gamedata, maps.dat, text.dat oder Lufia2_StoryFlags.json. Deshalb kein zusätzlicher direkter Event-/Textbeleg.
- Das Ergebnis gilt nur für den verfügbaren Checkout; es ist kein Negativbeweis gegen einen späteren Arek-Auftritt. Externe Storyflag-Zuordnungen bleiben ungeprüft gegen die exakte USA-ROM.

### Party-/Feld-/Battle-Slotgrenzen nachvollzogen am 2026-12-29

- Geänderte Datei: research/party-and-progression.md.
- Menügruppe: vier IDs/Recordpointer; PartyAdd sucht 4 Slots und unterscheidet voll (A=1, Carry) von Duplikat (A=2, Carry).
- Feldszene: fünf Scene-Party-IDs/Follow-Slots; Slot 0 wird beim Reset mit ID 0, Slots 1–4 mit `$FF` initialisiert. Rebuild kann wegen Single-Actor-/Hidden-Sprite-Bedingung vorher abbrechen.
- Battle: vier normale Party-Records plus separater Kapselpointer im benachbarten fünften Pointer-Slot und sechs Gegnerpointer. CapsuleTurn wird getrennt von der dynamischen Partycount-Queue verarbeitet.
- Belegstatus: Quell- und WRAM-Layout nachverfolgt; keine ROM-Payload- oder In-Game-Prüfung. Das beschreibt technische Kapazitäten, nicht beliebige NPC-Erweiterbarkeit.

### Story-Actor-Persistenz und NPC-Map-Restore am 2026-12-29

- Geänderte Datei: `research/initialization-and-resets.md`.
- Quellbasis: Recompiler `8c0c315d036ce38f48c18c1c766c78c7082e180b`, Decomp `91041650eadc44c80801a24eca026ecf43689590`; beide Pins und der Plattform-Submodule-Pin stehen im Projektindex.
- Belegt: 64 Saved-Actor-Einträge zu je 4 Bytes werden in WRAM gelesen. Die Indizes 62 bis 0 werden als gewöhnliche Actors rückwärts verarbeitet; Index 63 wird als Reserved Actor getrennt wiederhergestellt. Map-Matching entscheidet, ob ein gespeicherter Actor in die laufende Szene übernommen wird.
- Belegt: Story-Befehl `$80:B2B1` ändert die gespeicherte Map-ID und das Record-Byte. Bei einem Actor auf der aktuellen Map setzt er vorher State-Bit `$04` und leert dessen Map-Belegung.
- Kapazitäten bleiben getrennt: 40 Live-Actor-Slots, fünf Scene-Party-Slots, vier Menü-/Battle-Mitglieder plus separater Capsule-Pointer. Daraus folgt keine bestätigte sichtbare NPC-Obergrenze pro Map.
- Offene Belege: USA-ROM-Tabelle/Datensätze, Semantik der State- und Record-Bytes sowie tatsächliche Runtime-Sichtbarkeit und Slot-Allocator-Verhalten. Keine ROM- oder In-Game-Prüfung.

### Map-Text-Runner und Actor-Slot-Suche nachverfolgt

- Geänderte Datei: `research/initialization-and-resets.md`.
- Korrektur der vorher offenen Aufrufzuordnung: `$80:BEAF` ist `Lufia2SceneRunMapText`. Der Aufruf wählt Mapindex × 8 in der Tabelle ab `$87:8010`, liest Scriptpointer/Bank und führt den Scene-Text-/Eventpfad `$80:9CB8` vor dem Saved-Actor-Restore aus.
- `$80:C1C3` sucht den ersten freien `$FF`-Eintrag in einem 40-Slot-Spritearray und setzt DP `$A7`; bei vollem Array signalisiert Carry. Das belegt einen Slot-Allocator-Pfad, nicht 40 gleichzeitig sichtbare NPCs.
- Offen: konkrete Map-Scriptinhalte, Wirkung der Tabellenbytes und tatsächliche Sichtbarkeit/Platzierung pro Map. Keine ROM- oder Laufzeitprüfung.

### Weltkarten-Encounterpfad und RNG-Grenzwerte am 2026-12-29

- Neuer Bericht: `research/world-map-and-encounters.md`; im README-Systemindex verlinkt.
- Quellpfad: `RunWorldMapFrames` → Zellzentrum → `$86:9E4F` Regionrecord → `$86:9C71` Encountercheck → Battle-Handoff. Sperren, Schrittzähler und Region-/Sondergruppenpfade wurden im gepinnten Decomp verfolgt.
- Belegt: `$11E3` wird beim Ändern der Kamera-Zelle bis `$FF` erhöht. Der Encounterpfad nutzt denselben Bytewert als Schrittzähler und `$11E4` als Vorwert; letzterer ist an anderer Stelle auch ein View-Request-Alias.
- Rechnerisch exhaustiv geprüft: für alle 256 RNG-Bytes ergeben Bounds 220/221/222/253/254/255 genau 0/1/2/33/34/35 Werte mit `RandomScale(A) >= 220`. `RandomScale(100)<40` ergibt 103 von 256 Rohbytes; `RandomScale(6)`-Buckethäufigkeiten sind 43,43,42,43,43,42.
- Offen: konkrete USA-Regions-/Sondergruppen, Gewichte, Trigger-Writer und Semantik der Encounterarten. Keine ROM- oder Emulatorlaufzeitprüfung.

### Menüspell-MP-Kette geschlossen am 2026-12-29

- Geänderte Dateien: `research/items-magic-equipment.md`, `README.md`.
- Callerfolge nachvollzogen: Spellrecord/Kosten laden und gegen 16-Bit-MP prüfen → Zielprüfung → nach Zielbestätigung MP abziehen → Spellscript ausführen. Der Special-Spell-Leave-Menu-Pfad ruft denselben MP-Verbraucher auf.
- `$81:F3BC` löst den gewählten Partyrecord auf und subtrahiert das Kostenbyte als 16-Bit-Wert vom MP-Wort bei Recordoffset `$13`; die Routine selbst prüft Unterlauf nicht erneut. Die normalen Caller liegen hinter dem MP-Check.
- Offen bleiben USA-Recordpayload, konkrete Spell-IDs/Wirkungen und ungewöhnliche Abbruchzustände nach dem Abzug. Quellpfad dokumentiert; kein ROM-/In-Game-Test.

### Menüspell-Recordauflösung und MP-Grenze ergänzt

- Quellbefund präzisiert: `$81:FAF5` (`Lufia2MenuResolveActionActor`) mappt die Spell-List-ID auf einen Actor-/Recordslot; `$81:F3BC` führt danach die 16-Bit-MP-Subtraktion am Recordoffset `$13` aus.
- Reproduzierbare Arithmetikprüfung über 65.536 MP-Werte × 256 Spellkostenbytes: 16.777.216 Kombinationen bestätigten die gleiche unsigned Grenze `cost <= MP` für Vorprüfung und Subtraktions-Carry.
- Menü- und Special-Spell-Aufruferkette im Bericht ergänzt; konkrete Records/Wirkungen bleiben mangels ROM-Payload offen. Keine Spiel-Laufzeitbeobachtung.

### Battle-Encounter-Loader mit Datensatzformaten nachvollzogen

- Geänderte Dateien: `research/battle.md`, `README.md`.
- `$81:81E6` Dispatch nach Quelle: 0 direkt normaler Encounterrecord, 1–254 mit vorgeschaltetem `$81:839F`, `$FF` special record via Pointertabelle `$97:C53D`.
- Normaler Record: 10-Byte-Schritt ab `$7F:F756`; sechs Gruppenbytes, ein Flagbyte werden gelesen. Drei Schrittbytes bleiben in diesem Loader unzugeordnet. Die sechs low-order Flagbits gehen auf sechs Enemy-Flagbytes.
- Special-Record: belegte Lesezugriffe ergeben mindestens 25 Bytes: 6 Gruppen, 6 X, 6 Y, 16-Bit EXP, 16-Bit Gold, drei Steuerbytes. Sechs WRAM-Gegnerslots und der Formation-/Spritepositionspfad sind verbunden.
- Keine konkreten USA-Records, Gegnersemantik oder Runtimebeobachtung; Datenpayload fehlt weiterhin.

### Encountergenerator mit Battle-Loader verbunden

- `$81:839F` ist `Lufia2BattleGenerateEncounterRecord`; Quelle 1–254 ruft ihn mit Ressource und `X=0` auf, danach wird Recordindex 0 geladen.
- Generator liest vier Tabellenzeiger ab `$97:BE93 + 8×Ressource`, baut die Gegnerliste abhängig von aktiver Partyzahl auf, berücksichtigt Spritebreite mit Quelllimit 25, mischt Slots und schreibt den dynamischen Gruppenvektor in den Puffer ab `$7F:F756`; der Folgepfad liest ihn als Record 0.
- Bericht `research/battle.md` korrigiert die vorher offene Bufferzuordnung und kennzeichnet Tabellenwerte/Partygrenzen weiter als payloadabhängig.


### Menü-Item-Verbrauch und Inventarformat ergänzt am 2026-12-29

- Geänderte Dateien: `research/items-magic-equipment.md`, `README.md`.
- Normaler nutzbarer Menügegenstand: Kontext-/Zielprüfung, Effektaufruf und danach Verbrauch von einem Exemplar sind als Callerfolge nachvollzogen.
- Special-Item-Zweige: bestätigte Menüausstiege rufen den gemeinsamen Verbraucher auf; Zweigwert `$26` kehrt in dieser Callerfolge ohne Verbrauchsaufruf zurück. Die numerischen Zweige sind nicht als konkrete Itemnamen interpretiert.
- Inventar: 96 gepackte 16-Bit-Slots ab `$7E:0A8D`; ID-Maske `$01FF`, Mengenbits `$FE00`, Maximalmenge 99. Der Verbraucher scannt rückwärts, zieht eins ab und kompaktiert geleerte Slots hier nicht.
- Quellbefund am Decomp-Pin `91041650eadc44c80801a24eca026ecf43689590`; keine USA-Payload-/Laufzeitprüfung. Itemrecords, konkrete Effekte, Verhalten bei fehlendem Slot und Callers außerhalb dieses Menüpfads bleiben offen.
- Bericht: `research/items-magic-equipment.md`.


### Kampfstatus: Timerablauf und Recovery-Zielpfad präzisiert am 2026-12-29

- Geänderte Dateien: `research/battle.md`, `README.md`.
- Status-Scanfolge: fünf Partypositionen ab Maske `$10`, danach sechs Gegnerpositionen ab `$80`; gemeinsame Auflösung prüft Selektor, Actorrecord und Downed-Bit `$04`.
- Timed Status: nur bei gesetztem `$80`-Bit wird Recordtimeroffset 6 als Byte dekrementiert. Exakt bei Ergebnis 0 wird nur das hohe Statusbit gelöscht und die Ablaufphrase 6 ausgegeben.
- Recovery: Masken `$20`, `$10`, `$08` einzeln; jedes gesetzte Bit erhält einen eigenen RNG-Aufruf mit Grenze 7; genau Rückgabewert 4 löscht das jeweilige Bit. Die Quellbedingung wurde nicht als konkrete Prozentchance ausgegeben.
- Quellbefund am Decomp-Pin `91041650eadc44c80801a24eca026ecf43689590`; keine ROM-Payload- oder In-Game-Prüfung. Konkrete Statusnamen, Record-Initialisierung und konkrete Zielzuordnung bleiben offen.
- Bericht: `research/battle.md`.

### Kampfzielauswahl von UI bis Actor-Maske nachvollzogen am 2026-12-29

- Geänderte Dateien: research/battle.md, README.md.
- $81:D4E0 baut UI-Zielrecords mit 4-Byte-Stride: fünf Partyplätze (inklusive eines hier nicht verfügbaren Capsule-Platzes) und sechs Gegnerplätze. Für vier Partyplätze wird ein ROM-Tabellenwort ab $97:B5C9 kopiert; ihr Battlepointer bestimmt nur die Verfügbarkeit. Verfügbarkeitsbyte und Selected-Byte liegen jeweils bei Recordoffset +2/+3.
- Modus $02: aktuelle Einzelwahl direkt bestätigen. Modus $03: Partyziele markieren und bei Selected-Byte-Summe $FE abschließen. Übrige Modi markieren/entmarkieren und bestätigen; Cancel entmarkiert zunächst, sonst verlässt die Auswahl.
- Auswahl wird aus verfügbaren markierten Slots als Maske veröffentlicht. Gegnerseite ergänzt $80; die spätere Indexauflösung nimmt das niedrigste gesetzte Bit und addiert für Gegner 5.
- Geprüfte Quellstellen: battle_targets.c, battle_util.c, system/wram.h, am Decomp-Pin 91041650eadc44c80801a24eca026ecf43689590. ROM-Tabellenbytes, konkrete Gegnerrecorddaten und Original-UI-Laufzeit bleiben offen.
- Bericht: research/battle.md.
### Gegnerreorder mit Zielmasken- und Queue-Remap ergänzt am 2026-12-29

- Geänderte Dateien: research/battle.md, README.md.
- $85:E174 lässt bereits nach horizontaler X-Position geordnete Enemy-Slots unverändert. Sonst sortiert der Pfad sechs Slots und richtet Spritefelder, 7-Byte-Hilfsrecords, 190-Byte-Battlerrecords, 12-Byte-Aktionen und Pointer neu aus.
- Eine WRAM-Zuordnung remappt anschließend Enemy-Zielmasken (High-Bit $80) in Actionfeldern und Turnqueue. Queueiteration endet beim Actorbyte 0; $FF wird als Sonderwert nicht remappt.
- Quellbefund am Decomp-Pin 91041650eadc44c80801a24eca026ecf43689590. Externe Caller-/Laufzeitbedingungen, konkrete Encounterpositionen und Actor-/Action-Recordsemantik bleiben offen; keine AI-Tabellenpayload und kein ROM-/In-Game-Test.
- Bericht: research/battle.md.
### Laufzeit-Gegnerinsert und Slotgrenze analysiert am 2026-12-29

- Geänderte Dateien: research/battle.md, README.md.
- $85:E412 ($85:E4E5 Vorbereitung) sucht eine Spalte, allokiert den ersten Nullpointer von sechs Enemy-Slots und lädt den zugehörigen Pointer aus der Tabelle ab $85:9EC8. Danach folgen Werte-/Breiten-/Höhenabrufe und mehrere Sprite-/Battle-Rebuild-Handoffs.
- RandomScale(100) wird mit dem gelieferten Chancebyte verglichen; SBC-Carry → ROL → XOR 1 setzt ein Displayflag. Chance-/Flagsemantik bleibt payloadabhängig.
- Kein expliziter Full-Slot-Abbruch im First-Free-Loop und kein sichtbarer Branch auf den Platzierungsrückgabewert $FF in der Einfügeroutine. Verhalten bei Kapazitätsgrenze/fehlendem Platz deshalb offen, nicht erfunden.
- Quellbefund am Decomp-Pin 91041650eadc44c80801a24eca026ecf43689590; keine ROM- oder In-Game-Prüfung. Triggercaller und konkrete Gegner-/Variantendaten offen.
- Bericht: research/battle.md.
### Insert-Caller bis Action-Dispatcher verbunden am 2026-12-29

- Geänderte Dateien: research/battle.md, README.md.
- $81:A832 liest Actiontyp bei Action-Work +6, maskiert mit $1F und verwendet die 32-Wort-Tabelle $81:A867. Typen $08 und $18 dispatchen beide nach $81:AC72 (Lufia2BattleAction07). Parameter liegt bei Action-Work +8.
- $81:AC72 ruft $85:E0E4 als Gate auf. Carry gesetzt: Meldungs-/Wartezweig ohne Insert. Carry gelöscht: F245-Meldungs-/Wartezweig, Parameter neu laden und JSL $85:E412 bei $81:ACED.
- USA-Listing und gepinnter Decomp-Caller abgeglichen. Damit ist die direkte Funktions-Call-Kette belegt; konkrete Actionrecord-Writer, Parameterwerte und realer Trigger im Spiel bleiben payload-/runtime-offen.
- Bericht: research/battle.md.
### Enemy-Insert-Kapazitätsgate bis Rückgabecarry verfolgt am 2026-12-29

- Geänderte Dateien: research/battle.md, README.md.
- $85:E0E4 verlangt einen freien der sechs Enemy-Pointerplätze. Außerdem muss die Grafikgruppe resident oder ein leerer Slot unter drei Gruppen verfügbar sein; neue Gruppen prüfen ein aus Dimensionen und WRAM-Weights berechnetes Grafikbudget gegen Limit 65.
- Bei ausreichend freier Gruppe und Platzierung ruft die Routine $85:E02D; Rückgabewert $FF bedeutet nicht verfügbar. Carry clear = Insert zulässig, gesetztes Carry = Caller verzweigt in den F245/F26A-Ausweichpfad ohne $85:E412.
- Damit ist der direkte Action07-Caller geschützt, während Lufia2BattleInsertEnemy selbst keinen eigenen bounded Slot-Exit hat. Weitere Caller und Runtimezustände bleiben offen.
- Quellen: battle_followup.c ($85:E0E4/$85:E02D/$85:E412), battle_collective_actions.c ($81:AC72), Decomp-Pin 91041650eadc44c80801a24eca026ecf43689590. Keine ROM-/In-Game-Prüfung.
### Shop-Kauf/Verkauf bis Bestand und Goldpfad verfolgt am 2026-12-29

- Geänderte Dateien: research/items-magic-equipment.md, README.md.
- Unit price: Itemrecord-Wortoffset $12; Rabatt nur bei nichtnull PRICE_ADJUST_MODE, aktivem Partyactor ID 1 und Discount-Item-ID $167; Rundung ceil(price/2). Quantity price ist ein 16×8-Bit-Produkt mit 24-Bit-Ausgabe.
- Purchase cap: 99 minus Owned-/Equipped-Zähler; Mode 3 clamp zusätzlich auf Shopstock. Der Kauf prüft je nach MODE 0 Gold, sonst Exchange-Balance, nimmt das Item in einen existierenden oder freien gepackten Slot auf, dispatcht Zahlung und beendet die Transaktion.
- Sale: Recordbyte-Bit $20 sperrt; bestätigte Menge wird aus dem Slot entfernt, Gesamtpreis dem 24-Bit-Gold gutgeschrieben und die Owned-Liste aktualisiert. Goldcredit cap: $98:967F (9.999.999).
- Quellbefund am Decomp-Pin 91041650eadc44c80801a24eca026ecf43689590; keine ROM-/Runtimeprüfung. Konkrete Shopdaten, Itemnamen/Preise und sichtbare Modezuordnung offen.
- Bericht: research/items-magic-equipment.md.
### Vollinventar-Grenze im Shopkauf gegengeprüft

- Der Shopkauf speichert den Belegungscount der 96 Inventoryslots. Falls kein passender Itemstack existiert und alle 96 Slots belegt sind, blockt ein $60-Vergleich im Buy-Handler vor Receive/Payment.
- Das ergänzt die Stackgrenze 99: vorhandener Stack → Mengenlimit; neue ID → leerer Inventarslot nötig. Quellpfad dokumentiert; keine ROM-/Runtimeprüfung.
- Bericht: research/items-magic-equipment.md.
### Spell-Shop-Lernpfad bis Memberrecord verfolgt am 2026-12-29

- Geänderte Dateien: research/items-magic-equipment.md, README.md.
- Spell-Shop lädt Recordpreis aus Offset $10 und prüft je aktives Partylistenmember ein Bitmuster gegen Spellrecordbyte $0B. Danach werden bis zu 36 Spellbytes ab Memberrecord+$96 nach der 7-Bit-ID durchsucht.
- Memberzustand 2 geht in Hinweis/Ablehnung, Zustand 3 in bereits-bekannt-Zweig, Zustand 0 zum Goldcheck. Bei genügender 24-Bit-Goldmenge wird der Preis abgezogen und die Spell-ID in das erste $FF-Byte des 36-Byte-Bereichs geschrieben.
- Der Store hat keinen sichtbaren Fehlerstatus für 36 belegte Bytes und der Eligibility-Scan prüft nur auf Duplikat. Regeln/Payload, die diesen Zustand ausschließen könnten, bleiben zu prüfen; keine ROM-/Runtimeprüfung.
- Bericht: research/items-magic-equipment.md.
### Audio-Transfer- und Queuepfad quellseitig nachverfolgt am 2026-12-29

- Neuer Bericht: `research/audio-system.md`; README-Systemübersicht aktualisiert.
- Bootsound-Setup, Transferblöcke mit Acknowledge, Soundcommands/Moduswrites, vier Resource-Queue-Slots, 16-Bit-Quelllänge und Bankfortschritt sowie Reset der Soundresource-WRAmfelder nachvollzogen.
- Konkrete Music-/SFX-IDs, Payload, APU-Interna und hörbare Laufzeit bleiben ohne ROM/gamedata offen. Quellstand: Decomp `91041650eadc44c80801a24eca026ecf43689590`, Recompiler `8c0c315d036ce38f48c18c1c766c78c7082e180b`.

### Party-/NPC-Slotgrenzen getrennt dokumentiert am 2026-12-29

- `research/initialization-and-resets.md` ergänzt: 40er Szenen-/Actorarrays, Feldparty-Positionen 0–5 und eigener 32er Objektzustands-Spawnscan sind als getrennte Belege erfasst.
- Daraus folgt keine NPC-Höchstzahl: Party-/Sonderactorbelegung, Spriteverfügbarkeit und Kartenpayload bestimmen die tatsächliche Zahl.
- README-Übersicht aktualisiert. Quellstand Decomp `91041650eadc44c80801a24eca026ecf43689590`; keine ROM-/Runtimeprüfung.

### Kampfparty- und Kapsel-Slots getrennt dokumentiert am 2026-12-29

- Battle-WRAM hat vier reguläre Party-Recordpointerplätze, einen eigenen Capsule-Record und sechs Gegnerplätze. Die UI reserviert fünf Party-seitige Zielpositionen; die fünfte Capsule-Position wird im Zielrecordbuilder zunächst als nicht verfügbar markiert.
- Feldpartypositionen 0–5 sind ein anderer Laufzeitpfad und dürfen nicht als Kampfgruppengröße gelesen werden. Der dynamische aktive Battle-Membercount wird separat mitgeführt; konkrete Sonderfälle bleiben offen.
- `research/battle.md` und README aktualisiert. Quellen: `battle_setup_internal.c`, `battle_targets.c`, `battle_turn_order.c`, `system/wram.h`, Decomp-Pin `91041650eadc44c80801a24eca026ecf43689590`. Keine ROM-/Runtimeprüfung.

### Encounter-Partycount und Gegnerkapazität getrennt am 2026-12-29

- Der Encountergenerator zählt aktive Party-IDs in vier Quellpositionen, indiziert damit die Tabelle bei `$85:9EA1` und verwendet RNG-Helper für die Encounteranzahl. Sechs Slots bezeichnen den Enemy-Ausgabepuffer, nicht sechs Partyrecords.
- README-Formulierung präzisiert; Tabellenpayload und reale Encounterwerte bleiben offen. Quelle `battle_encounter_generation.c`, Decomp-Pin `91041650eadc44c80801a24eca026ecf43689590`.


### Poker-Tischspiel im Quellcode abgegrenzt am 2026-12-29

- Neuer Bericht `research/poker.md`; Einstieg/Eintritt, vier Sitzindexe, Stake-/Pot-/Tie-/Replaypfad und Handwertungshelpers dokumentiert.
- Belegt: Eintrittsabzug 10 aus Exchange-Guthaben; dreibyteiger Balancepfad; Carryover-Grenze 60.000; Handwertung untersucht Rangmatches, Rangfolgen und Suitmasken. Gegnerrohwerte und UI-Kategorien werden nicht geraten.
- Offen: Deck-/Kartentabellen, Spieltexte, AI-/RNG-Aufrufreihenfolge und vollständige Auszahlungsgrenzen. Quellstand Decomp `91041650eadc44c80801a24eca026ecf43689590`; keine ROM-/Runtimeprüfung.


### Brettspielmodul: Raster-, Draw- und Auszahlungspfade dokumentiert am 2026-12-29

- Neuer Bericht `research/board-game.md`; 25 Zellen, 12 Linienprüfungen, 13/14 Drawcount-Initialisierungen, Ziehungs-/Gruppenauswahl, Stakebegrenzung und Pay-/Balancepfad dokumentiert.
- Belegte Regeln: Erfolgsgrenze für Linienwert mindestens 100; Near-Lines 88–99; Linienbonuszählung ab 101 und weiterer Schritt ab 108; Stake 1–99; Exchange-Balance-Cap 9.999.999. Keine konkreten Symbolnamen oder Tabellenwerte erfunden.
- README-Systemübersicht aktualisiert. Quellstand Decomp `91041650eadc44c80801a24eca026ecf43689590`; keine ROM-/Runtimeprüfung.

### Arbeitsbereich, Quellenbasis und Card-Table-Pfad ergänzt

- Neuer zentraler Einstieg: `PROJECT_STATE.md` mit Ziel, Quellenherkunft und drei geprüften Revisionen, ROM-/Workspace-Grenzen, vorhandenen Systemberichten und offener Gesamtabdeckung.
- Im Walker-Arbeitsbereich dokumentiert: Referenz ist der Recompiler-Clone `Cellenseres/Lufia2SNESRecomp`, mit `Cellenseres/Lufia2Decomp` und `mstan/snesrecomp` als Submodule. Der Walker-Ordner selbst enthält Berichte, keinen ROM- oder Ressourcen-Dump.
- Neuer Bericht `research/card-table.md`: beide Sessionvarianten, Exchange-Einsatz, Linienwahl, Zufallsmoduswahl, Matchauswertung und Auszahlungszweige aus dem gepinnten C-Quellstand verfolgt.
- Bestätigte Grenzen: Funktionsindexstatus `verified` wurde nicht als neuer Laufzeittest ausgegeben. Tabellenpayload/Odds, sichtbarer Minispielname, symbolische Bedeutungen und Guthaben-Persistenz bleiben offen.
- README-Index und zentraler Projektstand verlinken auf die neuen Seiten. Keine ROM- oder Originalressourcen in den Walker-Bereich kopiert.

### Save-/Load-Persistenzpfad von Caller bis Feldsnapshot verbunden

- Neuer Abschnitt in `research/menus-and-save.md`: `SaveGameFile → Feldsnapshot erfassen → Record packen → Slot schreiben`; Load prüft den Dateimarker und ruft Feld-Restore vor dem gepackten Record-Restore auf.
- Feldsnapshot-Blöcke: 0x22C Eventflags, 0x164 Actor-/Recordbereich, 9 Objektzustandsbytes, 9 Szenenbytes und 4 Scriptflags; Map, Layer, Hintergrund plus drei unbenannte Bytes zusätzlich kopiert.
- Innerer Prüfsummenpfad prüft 0x435 Bytes ab Bufferoffset 0x3BC8 gegen das Wort bei 0x3FFD. Nach erfolgreichem Unpack folgen Partyzählung/-verarbeitung und mehrere Rebuild-Handoffs.
- Die SNES-Savepfade schreiben SRAM-Slots; eine INI-Datei gehört nicht zum hier untersuchten Original-Spielpfad. Host-Konfiguration des PC-Recompilers bleibt eine separate Analyse.
- Belegstatus: Quellablauf aus gepinntem C nachvollzogen; keine Original-Laufzeit in diesem Arbeitsschritt. Vollständige Unterfeldkarte und Rebuild-Semantik bleiben offen.

### PC-Port config.ini und Ctrl+R-Resetpfad getrennt vom Spielsave verfolgt

- Neuer Bericht `research/pc-config-and-reset.md` verfolgt Host-Start, `EnsureDefaultConfig`, `platform.ini`, Launcher-Persistenz sowie Reset-Keydispatch in `src/main.c`.
- Bestehende `config.ini` wird beim Start nicht durch Defaults ersetzt; bei fehlender Datei wird die eingebaute Vorlage geschrieben. Controllerbelegung wird laut Vorlage separat in `keybinds.ini` gehalten.
- `Ctrl+R` lädt den nach dem ersten Frame erstellten Power-On-Snapshot. SRAM wird davor temporär gesichert und danach restauriert; die INI-Dateien bleiben außerhalb dieses Resetpfads.
- Ergänzung aus dem gepinnten Runtime-Backend `678b0656de909ffb9b762ff32dabc9e13425c811`: Start kopiert `saves/lufia2.srm` nach `saves/save.srm`, wenn das generische Ziel fehlt; Quelle wird nicht entfernt. Japanisch nutzt später separat `saves/japan/save.srm`; Shutdown ruft `RtlWriteSram` auf. Kein echter Datei-/Migrationslauf.
- SNES-Spielstände bleiben davon getrennt: vier SRAM-Dateien/Slots im Originalspielpfad. „INI zurücksetzen“ ist daher eine Host-Einstellungssache, kein SNES-Spielreset.
- Quellbefund am Recompiler-Pin `8c0c315d036ce38f48c18c1c766c78c7082e180b` plus CMake-gepinntes `recomp-ui` `b36636d4baf3c166c89f1ce91f16f9b248ca287b`; kein GUI-Laufzeittest und kein Dateilöschtest durchgeführt.
- Das allgemeine UI enthält ein bestätigtes Restore-Defaults-Modal, und `Lufia2LauncherFeatures.cmake` ergänzt den Lufia-spezifischen Defaultzustand. Beim aktuellen Lufia-Host ist die Settings-Schaltfläche aber statisch verborgen: das nullinitialisierte `RecompLauncherCGameInfo` bekommt kein `default_settings`, und `launcher_model_can_restore_defaults` verlangt diesen Pointer als Gate. Details: `research/pc-config-and-reset.md`. Keine Hostmechanik geändert.

### Save-Record-Cursor bis zur Prüfsumme bilanziert

- Neue Cursorrechnung in `research/menus-and-save.md`: Header/Fieldbuffer/Itemcounts belegen `$7E:3BC8–$7E:3DBB`; sieben gepackte Partyrecords zu je 61 Bytes belegen `$7E:3DBC–$7E:3F66`; der gepackte Capsule-Record und die beiden Tails enden bei `$7E:3FD8`.
- Die innere Prüfsumme deckt dagegen `$7E:3BC8–$7E:3FFC` ab. Der offene 36-Byte-Bereich `$7E:3FD9–$7E:3FFC` hat im expliziten Packcursor keinen zugeordneten Writer. Der Submenu-Tail belegt `$3FBD–$3FD8`; Bytes `$3FC9–$3FD8` lagen innerhalb des zuvor fälschlich als Lücke bezeichneten 52-Byte-Bereichs. Unbekannt, ob andere Writer den verbleibenden Bereich vorher setzen, er reserviert ist oder vorherigen Bufferinhalt enthält.
- Die 61 Bytes pro Partyrecord bestehen aus 23 HP/MP/EXP/Equipment/saved Bytes, 30 sechs-bit-gepackten Bytes, einem Levelbyte, drei Stat-Plane-Bytes sowie vier High-/Statusbytes; statische Quellrechnung, kein ROM-/Laufzeitvergleich.
- README und Projektstand kennzeichnen diese 36 Bytes jetzt ausdrücklich als offene Lücke, nicht als Padding.

### Save-Menü-Preview als möglicher Writerkontext für Recordlücke verfolgt

- `$82:EAF4 → $82:F20A` baut vier Slotvorschauen vor der Save-Eingabe. Für belegte Header ruft der Preview-Builder `$80:914B` auf; der Decoder schreibt den Slotstream in denselben 2-KiB-WRAM-Buffer.
- Save-Eingabe läuft anschließend über `$82:EB50 → $82:EB55 → $80:90C9`. Der Packcursor überschreibt nur die dokumentierten Bereiche bis `$7E:3FD8`.
- Quellbefund präzisiert: `Lufia2ReadGameFile` schreibt Bufferoffsets 4 bis 0x7FF, also einschließlich der offenen Tail bei 0x7D9–0x7FC. Der Packcursor endet vor ihm; `Lufia2WriteGameFile` verschlüsselt den vollständigen Nutzbereich einschließlich dieser Bytes.
- **Hypothese:** Im normalen Save-Menü bleiben die Bytes aus dem zuletzt dekodierten belegten Preview bis zum Zielslot erhalten. Mögliche Zwischenwriter und fachliche Auswertung bleiben mangels Laufzeittrace offen.
- `research/menus-and-save.md` ergänzt; README/Projektstand zeigen Hypothese und Beleggrenze getrennt.

- Ein Rohlisting-Treffer `STA $3FCE,Y` wurde über den Weltkarten-DB-Kontext `$86` als Bank-`$86`-Zugriff ausgeschlossen; er ist kein Savebuffer-Writer in Bank `$7E`.
- Referenznotiz dazu: `research/menus-and-save.md`. Kein vollständiger dynamischer Alias- oder Original-Laufzeitbeweis.


### Battler-Script- und Aktionsdispatch (2026-12-29)

- Systeme: Auflösung von Battler-Scriptpointer/Default, Battle-Script-VM und Übergang in Actiontypdispatch.
- Geänderte Dateien: `research/battle.md`, `README.md`, `PLAN.md`.
- Geprüfter Quellstand: Lufia2SNESRecomp `8c0c315d036ce38f48c18c1c766c78c7082e180b`, Decomp `91041650eadc44c80801a24eca026ecf43689590`, Plattform `25dc98101fa9fdc1aead9c8c0c75c154cf1958b6`.
- Belegstatus: `$81:B1A3` / `$81:B1C9` Scriptwahl, `$85:B452` Opcodefetch-/Pointertabelle, Opcode `$01` als Call `$81:A832`, und Actiontyp `$1F`-Maske plus Lookup `$81:A867` aus gepinntem C nachvollzogen. Der allgemeine Battler-Resolver belegt keine konkrete Gegner-AI.
- Grenzen: keine ROM-/gamedata-Scriptbytes im Workspace; keine neue Laufzeitausführung und kein Emulatortrace in diesem Schritt. Konkrete Gegnerauswahl, Gewichte/Branches und Scriptoperanden bleiben offen.


### Battlerrecord-Felder präzisiert (2026-12-29)

- `$81:B1C9` liest den Wert an resolved WRAM-Base + `$4A` als relativen Scriptoffset in Y. Wenn er null ist, setzt der Aufrufer Y auf `$EF20` und startet über die relative Routine den Default `$85:EF20`.
- Bei nichtnull Offset liest `$81:B1C9` separat Recordfeld `$50` als Actor-/Charakter-ID. `$81:FCE2` löst die `$96`-Recordbasis; `$81:FAC9` addiert den relativen Offset und ruft danach `$85:B452`.
- Damit sind Offset `$4A` und Actor-ID `$50` funktional getrennt. Die Payloadwerte pro Gegner bleiben mangels ROM-/gamedata offen.
- Fundstellen: `battle_action_script.c`, `battle_character.c`, `battle_relative_script.c`, `battle_script.c`; Decomp-Pin `91041650eadc44c80801a24eca026ecf43689590`.
- Nur Quelltextanalyse; keine neue ROM-/Laufzeitprüfung.

### Enemy-Turnqueue an Scriptresolver angeschlossen (2026-12-29)

- `$81:C254` scannt sechs Enemyrecords und queued aktive/tourfähige Slots als Actorbyte `$80 | (1 << slot)` plus 16-Bit-Priorität; Einträge sind drei Bytes und werden prioritätsgeordnet eingefügt.
- `$81:890A` konsumiert die Queue, lädt den Turnrecord und ruft `$81:A79A` auf. Dessen Enemy-Arm lädt den Actionrecord bei `$85:CDD0` und ruft danach `$81:B1C9` auf.
- Damit ist der Slot-/Turnqueue-/Actionrecord-/Battler-Script-Aufrufpfad aus Quellcode verbunden; konkrete Scriptpayload und AI-Wahl bleiben offen.
- Geändert: `research/battle.md`, `README.md`, `HANDOVER.md`, `PLAN.md`. Kein ROM-/gamedata- oder Emulatorlauf in diesem Schritt.
- Quellen: `battle_turn_order.c`, `battle_turn_queue.c`, `battle_actions.c`, `battle_action_work.c`, `battle_action_script.c`; Decomp-Pin `91041650eadc44c80801a24eca026ecf43689590`.
### Actorbyte → Actionrecord-Pointer (2026-12-29)

- `$85:CDD0` leert Actionwork, ruft `$85:CDFA` mit dem Actorbyte und kopiert danach zwölf Bytes ab `$7F:0000 + X` zum im Direct Page angegebenen Zielrecord.
- `$85:CDFA` zählt das erste gesetzte Actorbit; Bit 7 setzt zusätzlich den Seitenoffset 6. Der daraus berechnete Index wählt einen 16-Bit-Pointer in `$85:9EEC`.
- Der Algorithmus ist aus dem gepinnten C-Code nachvollzogen. Pointertabellenwerte und Bedeutungen der kopierten Records bleiben ohne Payload offen; daraus wird keine vollständige Gegner-AI abgeleitet.
- Dokumentiert in `research/battle.md`, `README.md` und `HANDOVER.md`. Keine ROM-/Laufzeitprüfung in diesem Schritt.
### Payload-Lücke der Actionrecord-Pointertabelle lokalisiert (2026-12-29)

- LoROM `$85:9EEC` mappt zu Imageoffset `0x029EEC` und liegt in `kGameDataRuns`-Run 986, Typ 6 (`tables.dat`), relativem Offset `0xE9`.
- Der öffentliche Clone enthält die Runmetadaten, aber keine Pointerpayload. Damit ist der fehlende Teil konkret als ausgelagertes Datenfile benannt, nicht als unanalysierte Dispatcherlogik.
- Geändert: `research/battle.md`, `SOURCE-CHECKOUT.md`, `HANDOVER.md`, `PLAN.md`. Kein ROM-/gamedata- oder Laufzeittest.
### Turnpriorität und Reihenfolge präzisiert (2026-12-29)

- Base-Priority + Bonus wird 16-bit addiert, Spread ist 13; Produkt-Highbyte bestimmt R (1 bei H=0, sonst H+2; R 1–14).
- Zweimal `$85:DCEA` bildet je einen mit R skalierten Wert aus einer 16-Bit-RNG-Fraktion; insgesamt sechs RNG-Table-Bytes pro Enemyturn. Finalpriority = P − R + U + V, saturierend zu 0…65535.
- Queueinsert scannt, solange vorhandene Priority >= neue ist: höhere Werte kommen zuerst, Gleichstände bleiben stabil und neue gleiche Einträge gehen dahinter.
- Ergänzt in `research/battle.md`. Nur quellseitige Rechenableitung, kein Laufzeit-/ROM-Trace.
### Battle-VM-Operanddecoder nachvollzogen (2026-12-29)

- Cursor: `$BB`-Low-Word plus `$BD`-Bank. Byte- und little-endian Wordfetches erhöhen nur das 16-Bit-Low-Word.
- `BattleScriptValue`: 16-Bit-Literal bei Bit15=0; bei Bit15=1 Variablendeskriptor. Descriptor-Bit7 trennt global/lokal; low7 wählt Slot; Werte sind 16-bit. Globaler Bereich `$7F:F40E + slot*2`; lokal über A-/B-Basis in `$BE/$C1` und DP offset `$0015`.
- Direct-read-Opcodeoperanden können den Bit7-Selektor ohne `BattleScriptValue`-Marker nutzen. Konkrete Slottitel und Tabellen-/Scriptpayload fehlen.
- Ergänzt in `research/battle.md`, `README.md`, `HANDOVER.md`. Statische Quellverfolgung; keine ROM-/Runtimeprüfung.

### Feld-Condition-VM und Flag-Branches kartiert (2026-12-29)

- Condition-Opcodefamilien `$04/$05/$70`, `$12/$13/$6D`, `$14-$18`, `$20`, `$6E/$6F`, `$72-$77`, `$87-$89` und `$94-$96` den Handlerpfaden zugeordnet.
- Operandformen für Leader-, Zellen- und Objektprüfungen, Condition-Listen bis `$FF`, Resultbytes, Scriptflagvergleich und Branch-Tails dokumentiert; `$14` explizit als Sonderpfad statt vereinfachter generischer OR-Regel festgehalten.
- Ergänzt: `research/events-and-puzzles.md`. Ausschließlich quellseitige Verfolgung; Karten-/Questoperanden und Original-Laufzeitpfade bleiben ohne Datenpayload offen.

### Questflag-Lebenszyklen getrennt (2026-12-29)

- Szenen-Reset löscht `$7E:077E–$7E:079D` (32 allgemeine Text-/Eventflagbytes) im belegten `SceneClearActorState`-Pfad; keine Aussage über jeden Kartenwechsel.
- Feld-Snapshot kopiert den `$7E:077E`-Block mit Länge `$022C` und separat `$7F:D100–$7F:D103` (vier Feldskript-Flagbytes); Textopcode `$AA` löscht diese vier Scriptbytes. `$7F:D104–$7F:D133` ist der getrennte 48-Byte-Map-Eventreset.
- Belegt in `research/quests-and-story.md`; konkreter Story-Caller und SRAM-Timing bleiben offen.

### Reset-/Save-Caller bis zu den Einstiegspunkten verknüpft (2026-12-29)

- `$83:ACB7` und `$83:ACF5` rufen `$83:ADCA` als Session-Setup-Zweige auf; `$83:ADCA` ruft `$83:ADDF` als Resetbaustein auf.
- Sessionresume und Mapheader rufen `$80:E844` zur Map-Eventinitialisierung auf; diese Routine leert Map-Eventrecord-Slots ab `$7F:D466`, nicht den allgemeinen Eventflagblock `$7E:077E`.
- Save `$80:90C9` ruft Feldsnapshot `$8E:BA0D`, dann Packer `$85:C954`; Load `$80:9099` ruft beim gültigen Buffermarker `$8E:B993` und anschließend `$85:C60E`.
- Konkrete `$AA`-Textcaller sowie vollständige Auswahl-/Übergangszuordnung bleiben daten-/dispatcherabhängig. Details in `research/initialization-and-resets.md`.

### Eventslot-Sättigung präzisiert (2026-12-29)

- `$80:E722` löst nur bei gefundenem Kartenlisten-Schlüssel einen Slot aus; Timer wird auf `$81` gesetzt und Skriptpointer/-bank werden gespeichert.
- Der Allocator scannt 0–7; wenn alle Timer armed sind, setzt er den Slotindex explizit auf 0 und initialisiert dort weiter. Die mögliche Überschreibung ist Codeverhalten; ein konkreter Spielzustand mit acht gleichzeitig belegten Slots ist ohne Eventpayload nicht belegt.
- Referenzkopf von `research/events-and-puzzles.md` auf den tatsächlich geprüften Decomp-Pin `91041650...` korrigiert.

### Condition-Listen kurzschließend nachgewiesen (2026-12-29)

- `TestConditionList` setzt bei erstem Carry-set-Treffer `$7F:D19A=$FF` und wertet spätere Einträge nicht aus (Trefferpfad OR/short-circuit).
- Im No-hit-Fall schreibt dieser Loop nicht selbst `$00` ins Conditionbyte; Ausgangswert bleibt callerseitig zu klären. Ergänzt in `research/events-and-puzzles.md`.

### Spieler-Sonderbewegung bis zum Eventlisten-Schlüssel verfolgt (2026-12-29)

- `$83:BCC8` ruft `$83:BDFC` nur im Richtungsmarkerzweig auf; `$83:BDFC` hat einen nichtnull Actionrequest, einen internen Wert-/Richtungscheck und startet bei Carry-set `$80:E722` mit `X=0,Y=2` (Maplisten-Kontext 0, Schlüssel 1).
- Der Rückgabecarry steuert den anschließenden Bewegungsabschluss bzw. Blockierpfad. Konkrete Richtungs-/Maptabellenpayload und semantischer Actionbyte-Name bleiben offen.
- Ergänzt: `research/field-and-collision.md`. Quellcodeableitung, keine Original-ROM-Laufzeitprüfung.


### Sauberer Release-Build am 2026-12-29

- Im gepinnten Checkout `reference/Lufia2SNESRecomp` wurde ein sauberer Release-Build bis zum Linken von `build/linux/Lufia2Recomp` fortgesetzt; der vollständige Build und der anschließende inkrementelle Build endeten mit Exitcode 0.
- `ctest --test-dir build/linux -N` ergab 0 registrierte Tests. Das bestätigt keine Laufzeitabdeckung.
- Keine Quelländerung im Referenzcheckout, keine ROM und keine vollständige `gamedata` im Buildlauf verwendet. Details und Grenzen: [tests/README.md](tests/README.md).


### Textskript-Bedingungs-VM verfolgt (2026-12-29)

- Opcode $14 ($80:A074) liest Bedingungsbytes bis $FF; Dispatcher springt nur beim Rücksprung $80:A3C6, während $80:9D00 Textausführung fortsetzt.
- Flag-Verknüpfungsbits, Bytevariablenvergleich, Kurzschlusszweige $20/$30, Comparatoren und acht Spezialpfade $C0–$F8 quellseitig protokolliert. Record- und Ortsbedeutungen bleiben ohne Skript-/Tabellenpayload offen.
- Ergänzt: research/events-and-puzzles.md. Source-only-Ableitung, keine neue ROM- oder Laufzeitprüfung.


### Feld-Party-Skriptbefehle bis zum Rebuilder verfolgt (2026-12-29)

- Add/Remove bei $80:A5C8/$80:A5FF bearbeiten die fünf Scene-Party-ID-Slots in $7E:0926–$7E:092A; erfolgreiche Änderungen rufen $84:8204 zum Actor-Rebuild auf.
- Duplikatpfad, Remove-Komprimierung/Sentinel und statischer Full-list-Overwritepfad sind beschrieben. Feldliste, Menü-Vierergruppe und Battle-Vierer plus separater Capsule-Record bleiben unterschiedliche Kapazitäten.
- Ergänzt: research/party-and-progression.md. Codepfade nachverfolgt; keine ROM-Skriptzuordnung oder Laufzeitbeobachtung.


### Seed-Aufrufer bis Boot und Save-Codec verfolgt (2026-12-29)

- Boot $80:8035 setzt $7E:0558=$96 und seeding $80:82E7 nur im passenden Sound-Signaturzweig; der alternative Zweig reseedet hier nicht.
- Save schreibt als Slotseed RandomScale($70) (0–111); Load verwendet Slotoffset 1. Beide Codecpfade initialisieren den RNG neu und verbrauchen 2044 skalierte Werte für Slotoffsets 4–$7FF.
- In den geprüften Pack-/Restore-Feldern ist kein expliziter RNG-Tabellen-/Cursortransfer vorhanden. Warmstartpfad und RNG-RAM-Erhalt bleiben Laufzeitfragen.
- Ergänzt: research/rng.md, research/menus-and-save.md, research/initialization-and-resets.md. Keine neue ROM-/Laufzeitprüfung.


### Weltkarten-Gruppe bis zum Enemy-Vektor verfolgt (2026-12-29)

- Weltkarte übergibt Stil, Quelle 1 und Gruppen-ID; Battle-Loader schaltet auf $81:839F und erzeugt Record 0 an $7F:F756.
- Generator liest 8 Kandidatenbytes pro Gruppenindex, mischt die Candidate-Paare, begrenzt Gruppenauswahl nach Gesamtbreite <25, expandiert auf sechs Enemy-Slots und erzeugt ein Slotflagbyte. Die Count-Tabelle $85:9EA1 und Kandidatendaten bleiben payloadabhängig.
- Details ergänzt in research/battle.md und research/world-map-and-encounters.md. Keine ROM-/Laufzeitprüfung in diesem Schritt.


Korrektur zur Gegnerzahlgrenze: Die Battle-Recordbreite ist sechs Slots, aber die Gruppe-zu-Enemy-Expansion besitzt keinen sichtbaren Abbruch bei sechs. Dass die konkrete USA-Payload innerhalb dieser Arbeits-/Recordbreite bleibt, ist weiterhin offen.


### Capsuleturn bis zum konfigurierten Script verfolgt (2026-12-29)

- Setup-Pointer $7E:0A6C (Arbeitsrecord $10DF, oder null im Sentinelfall), Statusmaske $2C, Actorbyte $10 und 3-Byte-Turnqueueeintrag verbunden.
- Der Capsuleturn nutzt dieselbe randomisierte Priorität wie Gegnerturns: zwei Fraction-Helper, sechs skalierte RNG-Ziehungen. Actorbyte $10 geht nach Actionrecordload $85:CDD0 in den Scriptresolver $81:B1A3.
- Capsule-/Battleberichte ergänzt. Konkrete Capsule-Scriptbytes, Statusbedeutungen und Zielposition-Freigabe offen; kein ROM-/Laufzeittest.

### Party-Zielarray: fünfter Slot ohne Freischalt-Writer (2026-12-29)

- Zielarray-Basis $1BB0, fünf Slots à 4 Byte; vier werden mit normalen Party-Recordpointern befüllt. Der fünfte Slot wird beim Abschluss des Aufbaus auf unavailable ($FF bei $1BC2) gesetzt.
- Im geprüften Ziel-/Battle-Code kein späterer Writer gefunden; Cursoravailability prüft dieses Byte und überspringt den Slot.
- Kein Beleg, dass der fünfte Slot für ein Kapselziel gedacht ist. Kapselpointer, Koordinaten, Freischaltpfad und mögliche native Laufzeitwritable bleiben unbekannt.
- Details in research/battle.md und research/capsule-monsters.md. Keine ROM-/Laufzeitprüfung.

### Battle-Target-Auswahlmodus rekonstruiert (2026-12-29)

- Request-Bit 7 wählt die Startseite; Partycursor kennt fünf Records, Gegnersuche und Gegnercursor nutzen sechs Slots. Vertikaler Partywechsel folgt Nachbartabellen; seitliche Bewegung überspringt unavailable Records.
- Low-2-Modus 2 akzeptiert den Cursorrecord direkt; Modus 3 summiert Selected-Bytes der vier regulären Parteislots bis $FE; andere Werte nutzen Markierung und erneute Bestätigung. Maskenbildung schließt unavailable Records aus.
- Damit bleibt der fünfte Party-Slot bei $FF gesperrt und kommt nicht in die Zielmaske. Sein Zweck ist weiterhin nicht belegt.
- Ablaufdetails in research/battle.md und research/capsule-monsters.md. Keine ROM-/Laufzeitprüfung.

### Battle-Targetmasken-Resolver nachvollzogen (2026-12-29)

- ActiveMask filtert battler mit Recordpointer und Statusbit 2 aus; Party scannt 4 reguläre Slots, Enemy scannt 6 und markiert Side in Bit 7.
- Gewünschte und aktive Zielbits werden geschnitten. Ist die Schnittmenge leer, wählt der Resolver per RandomScale(6) wiederholt aus der Bit-Tabelle ab $96:FFEC, bis ein aktiver Slot getroffen wird.
- Tabellendaten und konkrete Request-Ursprünge bleiben payload-/callerabhängig; kein ROM-/Laufzeittest.
- Details: research/battle.md.

### Enemy-Turnrecord-Callerpfad abgegrenzt (2026-12-29)

- Actorcode wird über Sidebit $80 und das niedrigste gesetzte Slotbit in einen Index 0–11 übersetzt; der 16-Bit-Pointer kommt aus $85:9EEC.
- Der Actionrecordloader ruft $85:CCCE auf und kopiert 12 Bytes über den Direct-Page-Pointer $B8. Enemy-Actions bei $7F:F5A6 sind sechs 12-Byte-Slots; Reorder permutiert sie mit den Enemy-Battlerrecords und remappt Targetbytes.
- Tabellenpointer, Recordfeldnamen/-payload und konkrete gegnerindividuelle Scripts bleiben offen, weil ROM-/gamedata-Payload nicht vorlag. Fundstellen in research/battle.md.

### Grenze der ROM-Listing-Daten festgehalten (2026-12-29)

- `recomp/program/usa.asm` belegt Codezugriffe, enthält aber nicht die vollständigen ROM-Daten. `scripts/program_listing.py` setzt nicht gelistete Datenbereiche auf null; das erzeugte Bild ist laut Scriptdoc nicht spielfähig.
- Im aktuellen Workspace keine .sfc/.smc-Datei gefunden. Die Pointer-/Scriptdaten bei $85:9EEC sind daher adressiert, aber ihre Payloadwerte nicht auslesbar.
- Umfang und Beleggrenze in research/battle.md dokumentiert.

### Save-Restore-Reihenfolge bis zu den Nachchecks verfolgt (2026-12-29)

- `$81:EC56` (`Lufia2InitializeDefaultRecords`) läuft vor der Prüfsumme über `$3BC8–$3FFC` ($0435 Bytes). Bei Mismatch kehrt der Pfad vor dem Saved-State-Unpack zurück, nachdem Default-Recorddaten initialisiert wurden.
- Bei gültigem Record: 5+5 Headerbytes, $EA Field-State-Bytes, $100 Itemcount-Bytes; Cursor danach $3DBC. Dann sieben Partyrecords, Capsule-Record und zwei gespeicherte Tails.
- Es folgen fünf Setup-Service-Calls, die vier aktiven Party-Pointerpositionen `$0A80/$0A82/$0A84/$0A86` (nichtnull → `$81:F4E9`) und sieben Partychecks: 3-Byte-EXP ab Recordoffset `$5F` wird gegen den nächsten Levelschwellwert ab `$62` verglichen; bei EXP ≥ Schwelle und Levelbyte `$0E` ungleich 99 zählt der DP-Mismatchzähler hoch. Ein nichtnuller Zähler ruft `$81:EC56` erneut auf; übrige Childsemantik bleibt offen.
- Das ist eine Reihenfolge-/Offsetbestätigung, keine vollständige Bedeutungszuordnung der gesamten $0435-Byte-Spanne. Details in research/menus-and-save.md; kein ROM-/Laufzeittest.


### Feldkontakt- und Weltkarten-Kampfübergänge verfolgt (2026-12-29)

- Feldactor-Kontakt schreibt Kontaktklasse/Actorindex/abgeleitete Resource in den geteilten WRAM-Übergabeblock und ruft $83:83EB; Player-Service $83:83E0 setzt Battle-Source $FF vor demselben Übergang.
- Feldübergang: Upload-Zähler abwarten → $80:93FE → Layer-Redraw $83:8E66 → $83:845B (Visual $84:8BC7 und Battle-Kern $81:8821) → Ergebnis-/Fade-/Feldrückkehrpfad.
- Encounter-Loader ($81:81E6) unterscheidet Source 0, $FF und andere Nichtnullwerte; $FF verzweigt nach 8-Bit-Inkrement auf den Special-Encounter-Loader. Konkrete Resourcepayloads bleiben offen.
- Weltkarten-Encounter nutzt denselben Battle-Kern, ruft ihn aber aus $86:9D88 direkt auf und stellt bei anderem Ergebnis die vorherige Pose/Position wieder her. Shared-WRAM-Bytes sind kontextabhängig; Details und Caveats in research/battle.md.
- Statische Quellprüfung auf den gepinnten Commits; kein ROM-/Originalspiel-Laufzeittest.


### Battle-Resultat-Byte bis zur Exitsteuerung verfolgt (2026-12-29)

- Writer bei $85:93B7, $81:B08A, $81:AB94 und den Setup-/Leavepfaden verfolgt. Die belegten Werte 0/1/2 sind in unterschiedlichen Kontrollpfaden keine einfache boolesche Bedeutung.
- Leser in BattleFinishMainLoop, BattleFadeOut, Feldübergang und Weltkartenrückkehr dokumentiert. Resultat 0 führt in den BattleResults-Pfad; Nichtnull überspringt dieses Fenster; Wert 1 aktiviert zusätzliche Sonderpfade.
- Potenzielle Gleichzeitigkeit beider Gruppenmarker, Carry-/Battle-Control-Zusammenhang und sichtbare Semantik von Wert 2 bleiben offen. Details in research/battle.md; statische Quellprüfung, kein ROM-/Laufzeittest.


### Post-Loop bis Feldrückkehr gekoppelt (2026-12-29)

- Entry $81:8821 → Setup $81:8000 → Mainloop $81:886F → Ergebniszweig → Post-Loop $85:EDBB/$85:EEA1 → BattleExit $81:876B → Session-Cleanup und Registerrestauration.
- Bei Resultatbyte 0 folgen $81:D9E1/Rewards; bei Nichtnull überspringt dieser eine Reward-/Resultfensterpfad, aber der gemeinsame Exit folgt weiter. Feld-/Weltkartenrückkehr bleiben getrennte Callers.
- Details in research/battle.md. Bedeutungen der Nichtnullwerte und Erreichbarkeit von Sonderpfaden offen; keine ROM-/Laufzeitprüfung.


### Post-Loop-Statewriter bis zur Wirkung nachverfolgt (2026-12-29)

- $85:EDBB führt 16-Bit-TRB mit Maske $FFFA auf sieben Statuswörtern ($0BBC + $BE×n) aus; erhalten bleiben $0001/$0004. $10EE wird null. Feldbedeutung dieser Statusbits bleibt offen.
- $85:EEA1 überspringt Source 1/$FF; sonst schreibt es sechs Gruppenbytes plus Flagbyte in den 10-Byte-Encounterrecord bei $7FF756 + Resource×10. Der Offset entsteht über $4202/$4203/$4216.
- Genaues Recordformat und Source-/Regionzuordnung sind weiter offen. Details in research/battle.md; statisch, ohne ROM-/Originalspiel-Laufzeittest.


### Battle-Setup- und Exit-Menüzustand rückverfolgt (2026-12-29)

- Setup lädt die persistierten 28 Submenu-Bytes; Exit packt die sieben temporären 7-Byte-Slots jeweils in vier Bytes zurück. Nibble-Differenzen, drei kopierte Bytes und zwei Direct-Page-Schreibwerte sind quellseitig kartiert.
- $85:EDDB nullt bei Setup und Exit je vorhandenem Partyrecord 16 Bytes ab Offset $15 (vier Partyrecords).
- Sichtbare Bedeutung der Submenu-Felder und genaue Semantik der bereinigten Partyrecordbytes bleiben offen. Details in research/battle.md; kein ROM-/Laufzeittest.


### Encounterrecord-Writer und Reader über alle Sourcezweige gekoppelt (2026-12-29)

- 10-Byte-Slots ab $7FF756 byteweise zwischen FieldGenerateEncounter, BattleGenerateEncounterRecord, BattleLoadEncounter und StoreRemainingEncounter gekoppelt.
- Loader-Matrix: Source 0 lädt Resource-Slot; Source 1–254 generiert temporär Record 0 und lädt ihn; Source $FF nutzt Special-Encounter-Payload. Post-Loop schreibt nur für Source !=1/$FF zurück.
- Worldmap setzt Source 1 und überspringt damit diesen Restgruppen-Writer. Für andere generierte Sources ist kein direkter Roundtrip des gespeicherten Resource-Slots belegt. Details in research/battle.md und research/world-map-and-encounters.md.


### Feld-Actor-Source-0-Encounterroundtrip geschlossen (2026-12-29)

- Reveal-Actor nimmt Actor-ID−$50 als Encounter-Slot 0–31; der Generator schreibt in diesen 10-Byte-Slot.
- Feldkontakt speichert Direct Page als Source und Actor-ID−$50 als Resource. FieldTriggerChild hält den belegten Caller auf Direct Page 0.
- Loader Source 0 liest den Resource-Slot; $85:EEA1 schreibt Restgruppen zurück auf denselben Slot. Das schließt die statische Datenkette für diesen Feld-Actor-Pfad; ob und wann der Actor im Laufzeitspiel denselben Slot erneut nutzt bleibt offen.
- Weltkarten-Source 1 und Scriptbattle-Source $FF bleiben getrennte Pfade. Details in research/battle.md und research/world-map-and-encounters.md.


### Feld-Actor-Exitzustand und Hide/Reveal verkettet (2026-12-29)

- Nach Source-0-Battle wird Contact Type 1 als Songcall mit $099D ausgewertet; anschließend wird Actor-ID aus Resource+$50 rekonstruiert.
- Type 2 setzt Primary-Timer 2 und ActorFlag $10. Andere Types setzen Statebit $04, Flagbit $20 und löschen Map-Occupancy.
- Hide/Reveal-Paare sind statisch verbunden: späterer Reveal löscht Hidebit/Flag und startet Encountergenerierung für Actor-ID−$50. Welcher Event-/Cameraaufruf den Reveal in einer konkreten Map erneut auslöst bleibt offen.
- Contact-Class-Code-Semantik und konkrete Map-Laufzeitpfade bleiben datenabhängig; Details in research/battle.md und research/field-and-collision.md.


### Type-2-Encounter-Sperre mit Contact-Consumer verbunden (2026-12-29)

- $8E:BAE7 setzt ActorFlag $10; die Touch-Overlap-Routine verwirft Actor mit Flagsmaske $14, also blockiert $10 erneuten Kontakt.
- ActorPrimaryActionCore löscht $10 zu Beginn seines nächsten Primary-Action-Laufs. Belegt ist die Sperre bis zu diesem Lauf, nicht eine bestimmte Framezahl.
- Primary-Timer 2 wird gesetzt, aber Tick-/Zeitsemantik nicht weiter abgesichert. Details in research/battle.md und research/field-and-collision.md.
