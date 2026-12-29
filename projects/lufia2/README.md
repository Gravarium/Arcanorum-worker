# Lufia II – technische Spielsystem-Spezifikation

Dieses Verzeichnis ist der isolierte Arbeitsbereich für die Analyse und spätere Programmierung eines originalgetreuen 2D-Spiels auf Basis der Regeln und Abläufe von Lufia II. Eine 3D-Umsetzung ist vorerst außerhalb des Umfangs.

Der Zweck ist eine technische Implementierungsspezifikation, kein Spielerhandbuch: Regeln, Formeln, Zufallsabläufe, Puzzlebedingungen, Zustandsänderungen und Sonderfälle werden so dokumentiert, dass sie in einer eigenen Laufzeit reproduzierbar umgesetzt und geprüft werden können.

## Projektstand und Quellen

Die zentrale Übergabe mit Spielsystem-Überblick, bisherigen Befunden, Prüfgrenzen und Clone-Basis steht in [HANDOVER.md](HANDOVER.md). Der laufende Stand und die Gesamtlücken stehen in [PROJECT_STATE.md](PROJECT_STATE.md); der Quellherkunftsnachweis bleibt in [SOURCE-CHECKOUT.md](SOURCE-CHECKOUT.md) erhalten.

## Arbeitsregeln

- Keine Regel wird als bestätigt eingetragen, wenn sie nur plausibel klingt.
- Jede Regel erhält eine Quellfundstelle und einen Prüfstatus.
- Originalcode, ROM-Bilder, Musik und extrahierte Originalressourcen werden hier nicht abgelegt.
- US, Japan und Deutschland werden als getrennte ROM-Fassungen behandelt; gemeinsame Mechanik wird erst nach einem Vergleich angenommen.

## Belegstatus

- **ROM-identifiziert:** Prüfsumme und Header identifizieren die konkrete Fassung.
- **Codeverifiziert:** Funktion wurde laut Quellprojekt gegen die unterstützte Original-ROM differenziell geprüft.
- **Ablauf nachvollzogen:** Eingaben, Bedingungen, Berechnung und Nebenwirkungen wurden aus dem Code Schritt für Schritt dokumentiert.
- **Im Original beobachtet:** Verhalten wurde in einem konkreten Spielzustand oder einer Aufzeichnung geprüft.
- **Offen:** Daten oder Verhalten reichen noch nicht für eine verlässliche Regelbeschreibung.

Codeverifiziert bedeutet nicht automatisch, dass eine Mechanik bereits in verständlicher Form beschrieben ist.

## ROM-Fassungen

| Fassung | Datenumfang | Prüfsummen der ROM-Daten | Stand |
|---|---:|---|---|
| USA | 2.621.440 Bytes | SHA-1 A89931C1F29B161B8BE717DFAB4A4ADB54B42B84; SHA-256 7C34ECB16C10F551120ED7B86CFBC947042F479B52EE74BB3C40E92FDD192B3A | Exakter Treffer für die von Lufia II Recompiled verlangte USA-Fassung |
| Japan | 2.621.440 Bytes | SHA-1 FB532E487094037ABA6CFFA0F3D922383E73CB5F; SHA-256 F62DF5FFDA3047B2D7717CB49BE1029DEFA0DE28191A8C66E380D1C9ADBEBC6F | Als Estpolis Biography II identifiziert; Vergleich mit USA offen |
| Deutschland | 3.145.728 Bytes ROM-Daten plus 512-Byte-Kopierheader in der Datei | SHA-1 858197F17AC8081BD7D43F4089A75785A2016C6C; SHA-256 6313998B7292543FC429CA5CD64B5F89917842EED0A4BD4678CB01FDFF4FD40F | Als deutsche Fassung identifiziert; Vergleich mit USA offen |

Die ROM-Dateien bleiben außerhalb des öffentlichen Repositorys. Für den Arbeitsstand werden nur technische Kennungen und Prüfsummen notiert.

## Rekonstruktionsbasis

Der bestätigte Dateibestand, die Workspace-Quellrevisionen und die Übertragungsgrenzen sind im [Projektinventar](research/project-inventory.md) erfasst. Das gepinnte Hauptrepo ist unter [`reference/Lufia2SNESRecomp`](reference/Lufia2SNESRecomp) als Submodul verknüpft; Pins und Wiederherstellungsschritte stehen im [Quellencheckout](SOURCE-CHECKOUT.md).

- **Lufia2Decomp:** portable semantische Rekonstruktion der US-SNES-Spiel-Logik in C. Der aktuell für diese Analyse geprüfte Commit ist `91041650eadc44c80801a24eca026ecf43689590`; der Status `verified` im Funktionsindex bezeichnet den Referenzstatus und ersetzt keine hier wiederholte ROM-Prüfung. Das Projekt rekonstruiert beobachtbares Verhalten und ist keine bytegenaue Original-Disassemblierung.
- **Lufia2SNESRecomp:** nativer PC-Recompiler für die US-Fassung, geprüft auf `8c0c315d036ce38f48c18c1c766c78c7082e180b`. Der Plattform-Submodul-Pin ist ebenfalls im Quellencheckout dokumentiert.
- Die Quellbereiche umfassen unter anderem Actor/Objekt-VM, Kampf, Höhle, Feld und Ereignisskripte, Gegenstände, Menüs, Gruppe, System, Text, Titel und Weltkarte.

Quellen: [Lufia2Decomp](https://github.com/Cellenseres/Lufia2Decomp), [Architekturübersicht](https://github.com/Cellenseres/Lufia2Decomp/blob/91041650eadc44c80801a24eca026ecf43689590/docs/ARCHITECTURE.md), [Lufia II Recompiled](https://github.com/Cellenseres/Lufia2SNESRecomp).

## Systeme und Analysefortschritt

| System | Zu erfassende Regeln | Status |
|---|---|---|
| NPCs und Story-Actor-Persistenz | Actor-IDs, gespeicherte Map-/Recorddaten, Belegung und Szenenwiederherstellung | 64 gespeicherte Einträge einschließlich separatem Reserved Actor; 40 Szenen-/Actorarrayplätze, Feldparty-Schleife über Positionen 0–5 und separater 32er Objekt-Spawnscan; Map-Text-Runner vor Restore und SET_OBJECT_LOCATION verfolgt. Sichtbare NPC-Höchstzahl bleibt wegen Party-/Sprite-/Mapbelegung offen ([Forschung](research/initialization-and-resets.md#story-actor-persistenz-map-restore-und-kapazitäten)) |
| Weltkarte und Begegnungen | Zufallscheck, Sperren, Sondergruppen, Regionengewichte und Battle-Handoff | Schrittzähler-/RNG-Arithmetik und fünf gewichtete Gruppen je Regionsrecord quellseitig nachverfolgt; USA-Tabellenpayload und konkrete Gruppenzuordnung offen ([Forschung](research/world-map-and-encounters.md)) |
| Feldsteuerung und Kollision | Bewegung, Tile-Prüfung, Laufzustände, Übergänge | Spieler-Schritt/Probe, Spanbedingungen, Richtungsbitmasken und Block-/Commit-Verzweigung quellseitig nachverfolgt; Maskensemantik, konkrete Mapdaten, Tabellenziele und Laufzeitpfade offen ([Forschung](research/field-and-collision.md)) |
| Quests und Story-Fortschritt | Voraussetzungen, Flagketten, Reihenfolge, optionale Inhalte, Wiederholungen, Belohnungen und Folgen | Eventflags `$7E:077E` und Feldskriptflags `$7F:D100` getrennt; Text-/Event-Conditionpfade verfolgt. Konkrete Flagnummern und Questketten offen ([Forschung](research/quests-and-story.md)) |
| Ereignisse und Rätsel | Auslöser, Bedingungen, Schalter, Objekte, Reihenfolge, Lösung, Fehlschläge und Folgen | Secret Skills Cave im USA-Original: Arrow-Schalter, Säule/Bodenplatte/Tür und RESET-Wirkung beobachtet; übrige Quest- und Rätselketten offen ([Forschung](research/events-and-puzzles.md)) |
| Initialisierung und Reset | Neues Spiel, Laden, Kartenwechsel, Event-/Objektzustand, Rast/Heilung, Niederlage und Wiederaufnahme | Boot-, Feldszene-, Save-/Load-, Recovery-, Karten-Event- und Höhlenroutinen erfasst; kompletter Aufruferpfad offen ([Forschung](research/initialization-and-resets.md)) |
| Kampf | Zugreihenfolge, Aktionen, Schaden, Treffer, Status, Gegnerverhalten, Belohnungen | Zielwirkung/Rewards, Turnqueue/Initiative, Status-Ticks einschließlich Elf-Slot-Scan, Timed-Bit/Timer-Expiry und drei unabhängiger Recovery-Maskentests, Ergebniscodes, Exit-Cleanup und Feldübergang; Enemy-Turnqueue mit 6 Slotbits/3-Byte-Einträgen, Actionrecord-Auswahl per First-Set-Bit und Seitenoffset über $85:9EEC samt 12-Byte-Copy, Enemy-Arm von $81:A79A, Battler-Scriptresolver, VM-Operanddecoder (Bit-15-Marker, Bit-7 global/lokal, 16-Bit-Zugriff), Opcodegruppen und Script→Aktionsdispatcher bis zum Actiontyp/Handler (Defaultscript $85:EF20; konkrete Enemy-Scriptbytes und KI-Entscheidungen weiter offen); außerdem UI-Zielauswahl mit 4 regulären Partyrecords, separater Capsule-Zielposition und 6 Gegnerrecords, Auswahlmodi, Markierung/Abbruch und veröffentlichter Actor-Bitmaske quellseitig nachverfolgt; zusätzlich Encounter-Loader zählt vier Party-ID-Positionen zur Encountergrößenwahl und schreibt höchstens sechs Enemy-Slots, dynamischer Recordpuffer, normale/spezielle Recordlesung, Formation sowie Enemy-Slot-Reorder mit Aktions-/Zielmasken-Remap sowie Laufzeit-Gegnerinsert mit First-Free-Slot, Grafik-/Recordvorbereitung, Rebuild-Aufrufen und direkter Dispatch-/Action07-Triggerkette (Typen $08/$18; Capacity-Gate $85:E0E4 prüft freien Actor-/Grafik-/Spaltenplatz) quellseitig nachvollzogen. Konkrete Script-/Encounterdaten, Actorrecords und ROM-Laufzeitpfade offen ([Forschung](research/battle.md)) |
| Gruppe und Wachstum | Erfahrungskurven, Levelaufstieg, Grundwerte, Zufalls-/Tabellenwachstum, Grenzen | 24-Bit-EXP-Kurvenformel, Level-Up-Schleife und Stat-Growth-Ablauf quellseitig nachvollzogen; Charaktertabellen und genaue Statkurven offen ([Forschung](research/party-and-progression.md)) |
| Zauber, Fähigkeiten und Gegenstände | Kosten, Ziele, Wirkungen, Statusänderungen, Benutzung und Ausrüstung | Item-ID/Recordlayout, Mengenpackung, sechs Slots und Modifier-Rebuild; Menü-Itemeffekt, Zielprüfung, Verbrauch und gepackter 96-Slot-Bestand; Shop-Stückpreis/Discountbedingung, Kaufmengenlimit, Itemaufnahme, Zahlungsdispatcher, Verkaufssperre, Slotabzug und 24-Bit-Goldcap; dazu Spellpointer, Kostenbyte `$0C`, Menü-/Kampf-MP-Prüfung und Abzugsreihenfolge, ungekosteter Spellpfad sowie Spell-Shop-Lernprüfung mit 36 Spellslots, Eligibility-/Known-Checks, Goldzahlung und Store in ersten freien Slot quellseitig verfolgt; konkrete Tabellenwerte, Wirkungen und ROM-Abgleich offen ([Forschung](research/items-magic-equipment.md)) |
| Brettspielmodul | Zell-/Gruppenauswahl, Ziehungen, Linienwertung, Stakes und Auszahlung | 25 Zellen, 12 Linien (5 Zeilen, 5 Spalten, 2 Diagonalen), Completed-Schwelle 100, Near-Lines 88–99, Einsatz 1–99 und Guthabencap quellseitig nachverfolgt; Werte-/Symbolmapping und genaue Paytable offen ([Forschung](research/board-game.md)) |
| Poker-Tischspiel | Eintritt, Stake, Deal, Handwertung, Tie, Pot und Replay | Vier Sitzindexe, 10er Eintritt aus 24-Bit-Exchange-Guthaben, Carryoverpfad und Rang-/Suit-/Straight-/Match-Auswertung quellseitig verfolgt; Kartendaten, Handnamen, AI und Originalwerte offen ([Forschung](research/poker.md)) |
| Card-Table-/Spaltenpfad | Sessionvarianten, Einsatz, Linien, Symboltreffer und Auszahlungszustände | Quellseitig verfolgt; Originalmenüname, Odds-/Symbolpayload und Persistenz über Saves offen ([Forschung](research/card-table.md)) |
| Kapselmonster | Werte, Formen, Erfahrung, Fähigkeiten, Lernen und Kampfeinbindung | 178 synthetische Quell-Harnesschecks bestanden; der Quellablauf für Nahrungsklassifizierung, Tierwahl und Formfortschritt ist nachvollzogen, Tabellenwerte und ROM-Laufzeit bleiben offen ([Forschung](research/capsule-monsters.md), [Tests](tests/README.md)) |
| Ahnenhöhle / Ancient Cave | Eintritt, Gruppenreset, Stockwerksaufbau, Räume, Objekte, Truhen, Beute, Tod und Verlassen | Etagenzähler, Phasenfolge, Itemfilter und USA-Beutetabellen geprüft; Graph, Objekttabellen, voller RNG-Trace und Exit-Persistenz offen ([Forschung](research/ancient-cave.md)) |
| Zufallssystem | Seed, Zufallszustand, Tabelle, Zufallsbereich und Aufrufreihenfolge | Vier RNG-Helfer bestanden 622.592 Fälle, die Seedroutine weitere 256; Seedquelle und spielweiter Verbrauch offen ([Forschung](research/rng.md)) |
| Speichern und Menüs | Speicherformat, Auswahl, Inventar, Statusanzeigen und Bedienabläufe | vier 0x800-Byte-Slots, Header/Seed/Checksumme und 2044-Byte-RNG-Stream; Save-Caller, Feldsnapshot, innerer Recordchecksumme-Check, Party-/Capsule-Unpack und Restore-Rebuildfolge quellseitig verfolgt; explizite Cursorrechnung endet bei $7E:3FD8; die von der Prüfsumme abgedeckten Bytes $7E:3FD9–$7E:3FFC (36 Bytes) bleiben ohne expliziten Packwriter; Save-Decoder deckt den ganzen Lücke ab; Erhalt der Bytes aus dem letzten Preview bis zum Speichern ist plausibel, aber Zwischenwriter sind nicht laufzeitgeprüft; einzelne Rebuild-Handoffs offen ([Forschung](research/menus-and-save.md)) |
| PC-Port-Konfiguration und Reset | Host-`config.ini`/`platform.ini`, Launcher-Persistenz, `Ctrl+R` und SRAM-Erhalt | Defaults werden nur bei fehlender Datei erzeugt; Ctrl+R lädt Power-On-Snapshot und restauriert zuvor kopiertes SRAM; kein INI-Reset in diesem Pfad ([Forschung](research/pc-config-and-reset.md)) |
| Audio und Soundtreiber | Bootinitialisierung, APU-Portprotokoll, Soundcommands, Resourcequeue und Reset | Bootblocktransfer/Acknowledge, vier Queue-Slots, Quellcursor-/Bankwechsel, Commandgate und Resource-Reset quellseitig nachverfolgt; keine ROM-Soundpayload, Trackzuordnung oder hörbare Laufzeitprüfung ([Forschung](research/audio-system.md)) |
| Regionsvergleich | gemeinsame Regeln sowie Abweichungen USA/Japan/Deutschland | Japan eigener Programmpfad mit 112 Hook-/Call-Adressmappings und fünf RAMverschiebungsbereichen; Europa nutzt US-Programm laut Recompilerkonfiguration. ROM-Daten-/Tabellenvergleich bleibt offen ([Forschung](research/region-differences.md)) |

Der Arbeitsauftrag gilt für das **gesamte Spielsystem**. Dazu gehören auch Questketten und konkrete Rätsel pro Ort sowie sämtliche Wege, auf denen Spielzustände initialisiert, zurückgesetzt, gespeichert, geladen, geheilt oder nach einem Szenenwechsel wiederhergestellt werden. Ein allgemeiner VM-Befund gilt nicht als fertige Quest- oder Rätselanalyse.


### Feld-Event-VM (Quellstand 2026-12-29)

Dispatch ab `$80:E5A4`, acht Eventslots, Byte-/Wortleser mit Bankwechsel, Basis+Wort-GOTOs, WAIT sowie CALL/RETURN sind im gepinnten portablen Quellstand nachvollzogen. Der aktuelle Detailbericht trennt Interpreterfakten von noch nicht zugeordneten ROM-Scriptbytes, Questflags und Laufzeitreihenfolgen ([Feld-Event-VM](research/events-and-puzzles.md#feld-event-vm-bytecode-slots-und-operandpfad)).
## ROM-Daten und Programmlisting

Der lokale Quellcheckout enthält `recomp/program/usa.asm` mit Programmlisting und Sprungtabellen, aber keine volle ROM und keine extrahierten `gamedata`. Das Buildskript assembliert nur Programbytes; Karten, Text, Grafik und Sound bleiben im erzeugten Image null. Dadurch sind native Programmpfade quellseitig analysierbar, konkrete Event-/Quest-/Spell-Records aber nicht aus diesem Listing allein rekonstruierbar. Das Datenlayout zählt 1.237 Runs: 197.931 Programbytes plus 2.424.733 bytes in sechs exportierten Text-/Font-/Grafik-/Musik-/Map-/Tabellendateien; es liefert Größen und CRCs, nicht die Payload. Aufteilung und Rechenweg stehen im [Quellencheckout](SOURCE-CHECKOUT.md#datenlayout-split-ohne-payload). Dort ist auch der Runtime-Datenabdeckungscheck dokumentiert: er kann bei vorhandener gamedata ungedeckte ROM-Reads bis zu 32 Adressen melden.

## Aktueller Build- und Teststatus

Der gepinnte Linux-Release-Checkout wurde sauber neu gebaut; `Lufia2Recomp` wurde erfolgreich gelinkt. Für den Hauptbuild sind keine CTest-Tests registriert. Vorhandene Plattform-Smokes bestanden in einem temporären Runner, nachdem ungültige Mode-7-Testfixtures korrigiert wurden; das optionale offizielle Testsetup des gepinnten Plattform-Submoduls verweist außerdem auf mehrere nicht vorhandene Testdateien. Details, Befehle und Grenzen stehen im neuesten [Arbeitsprotokoll](PLAN.md).

## Codebefunde zu RNG und Ahnenhöhle

Der Referenzstand wurde auf `cc7e14744606e2e3b642101e8d440d8cc0e1f98f` festgesetzt. Der RNG nutzt eine 55-Byte-Tabelle mit in-place XOR-Refills. Zufallswerte mit Grenze entstehen durch das obere Produktbyte. Die Seedroutine mischt die Tabelle vor dem ersten anschließenden Bytezugriff dreimal vor; dieser Zugriff löst wegen des gespeicherten Index 54 noch einen Refill aus. Herkunft des Seedwerts und Aufrufpfad bleiben offen.

Der Höhlengenerator verwendet getrennte 16×16-Raster. Sein belegter Phasenablauf reicht vom Listenaufbau und den Truhen über Raumplatzierung, Verbindungen und Objekte bis zu Tiles, Dekorationen und Kartenkopf. Feldgegenstände müssen feldbenutzbar, nicht ausgeschlossen und billiger als die Grenze sein. Die Grenze ist intern `1000 × (Etagenzähler + 1)` unterhalb `0x3C`, danach `0xFFFF`. Story-/Scrolltruhen haben eigene Pfade. Die USA-ROM besteht den Ressourcencheck mit 680 von 680 Ressourcen. Die Kardinalitäten der vier direkten Beutetabellen wurden erfasst. Vollständiger Ziehungs-Trace, Graphregeln, Japan-Abgleich und Exit-Persistenz sind offen.

Die Belege, Quellfunktionen und Prüfergebnisse stehen in [Quellenkarte](research/source-map.md), [Zufallssystem](research/rng.md), [Ahnenhöhle](research/ancient-cave.md), [Ereignis-VM/Rätselgrundlagen](research/events-and-puzzles.md), [Kapselmonster](research/capsule-monsters.md), [Arek-/Schrein-/Storyflagbefund](research/arek-and-arek-daos-shrine.md), [Capsule-Prüfharness](tests/README.md) und [Harness-Quelltext](tests/capsule_resume_test.c) und [Initialisierung/Reset/Wiederherstellung](research/initialization-and-resets.md). Die bereitgestellte USA-ROM wurde auf Kartenkopf- und Eventzeigerlisten untersucht; das ergab 242 Karten-IDs, 146 Eventblöcke und 825 Listenverweise. Ein frischer Originalspielstart und die Eingabe in der ersten Dialogszene wurden mit RetroArch/BSNES beobachtet; Emulator, ROM und Spielstände blieben außerhalb des Repositories. Die kompilierten RNG-Helfer bestanden 622.592 Formelvergleiche und die Seedroutine 256 Seedfälle. Der Originaldurchlauf ist noch am Anfang; weitere Quests, Rätsel, Resetpfade und Gameplay-Systeme werden weiter geprüft.

### Karten-Event-Reset (Quellstand 2026-12-29)

Der Karteninstaller ruft bei gelöschtem Map-Flagbit 0 nach dem Laden der Ressourcen einen selektiven Eventreset auf: 48 WRAM-Bytes, vier Punktarrays zu je 64 Bytes und ein überlappender 32-Byte-Variablenbereich. Das ist kein globaler Save-/Questreset; Details und Scope-Grenzen stehen im [Resetbericht](research/initialization-and-resets.md#karteninstallierung-selektiver-reset-des-eventzustands). Daneben sind Saved-Scene-Reset und Session-Map-Setup getrennte Pfade; der Bericht vergleicht ihre Schreibwirkungen ohne ihnen eine pauschale Persistenz- oder Reset-Zauberwirkung zuzuschreiben. Zusätzlich ist die Load-Kette `Slot lesen → $8E:B993 Field-State restore → $85:C60E Record restore` belegt; die Reset-Zauber-ID bleibt offen; ein Special-Spell-Laufzeitwert 2 folgt im Code einem `escape`-Branch, ist aber noch keiner Spell-ID zugeordnet. Er schreibt den Menü-Rückgabewert `$7E:09C9=2`; der FieldMenu-Handler kehrt bei 2 ohne Zielkarte/-koordinate zurück. Dieser Branch allein erklärt den beobachteten Positionswechsel nicht. Die Spell-ID-Auflösung läuft über `$95:FA5B`; der Menüpfad nutzt Recordoffset `$12` als Scriptpointer (Details: [Spellrecord-Auflösung](research/items-magic-equipment.md#spellrecord-auflosung-und-feldgrenze-der-reset-zuordnung)). Der Field-Snapshot belegt im 2-KiB-Savebuffer Map/Layer, 0x22C Eventflagbytes, Actor-/Objekt-/Szenenblöcke und vier Scriptflagbytes.

## Format für jede fertige Mechanik

1. Zweck und Auslöser
2. Voraussetzungen und betroffene Spielzustände
3. Verwendete Tabellen und Werte
4. Berechnung oder Ablauf in Pseudocode
5. Ergebnis und Nebenwirkungen
6. Grenzen, Sonderfälle und Fehlerverhalten
7. Abweichungen zwischen USA-, Japan- und Deutschland-Fassung
8. Quellfundstelle und Belegstatus
9. Prüffälle, mit denen eine spätere Implementierung gegen das Original verglichen wird

## Nächste Arbeitsschritte

1. Fehlende RNG-Eingabequelle und Referenz-ROM-Daten für einen Seed-bis-Ergebnis-Trace klären.
2. Raumgraph, Zellformen, Tabellenwerte und Exit-/Defeat-Persistenz der Ahnenhöhle vollständig verfolgen.
3. Karten-IDs Orts-/Szenenbezeichnungen zuordnen und Ereignis-/Textskripte systematisch in Quest- und Rätselabläufe übersetzen.
4. Kampf, Gruppenwerte, Erfahrung, Ausrüstung, Zauber und Kapselmonster als Implementierungsregeln dokumentieren.
5. Regeln gegen beobachtete Originalabläufe prüfen und die Unterschiede der deutschen und japanischen Fassungen markieren.


## SNES-Adresse zu Datenrun

Das reproduzierbare Werkzeug [`tools/map_data_runs.py`](tools/map_data_runs.py) ordnet 24-Bit-LoROM-Adressen Imageoffsets, Exportgruppen und Runindizes im gepinnten `gamedata`-Layout zu. Der geprüfte Mapheader-Pointer bei `$CF:FCBC` liegt in Run 1235; der Run umfasst exakt 242 × 3 Byte. Weitere Zuordnungen: `$91:B8B5` → Map-Eventparameter (Run 1219), `$8F:8000` → Eventscript-Offsettabelle laut Loader (Exportgruppe `graphics`, Run 1214), `$95:FA5B` → Spellrecord-Pointertabelle (Run 1220). Exportgruppen benennen Speicherbereiche, nicht sicher die fachliche Datenart. Das Tool liest keine Payload; ROM und extrahierte `gamedata` sind für konkrete Recordwerte weiterhin erforderlich. Details und Kommando stehen in [SOURCE-CHECKOUT.md](SOURCE-CHECKOUT.md); der genaue Loader-/Aufruferpfad ist im [Map-/Eventindexbericht](research/map-and-event-index.md) dokumentiert.


### Story-Actor-Persistenz und NPC-Map-Restore

Die Quellbasis liegt im Walker-Projektbereich als gepinnte Referenz unter `reference/Lufia2SNESRecomp`; die Decomp- und Plattformpins sowie Wiederherstellungsschritte sind in [SOURCE-CHECKOUT.md](SOURCE-CHECKOUT.md) festgehalten. Der Quellcode wird nicht dupliziert und keine ROM-/Originalressourcen werden in diesen Projektordner kopiert. Die Ergebnisse dieses Auditpfads stehen in [Initialisierung/Reset](research/initialization-and-resets.md#story-actor-persistenz-map-restore-und-kapazitäten): 64 gespeicherte Einträge, 40 Laufzeitslots und ein getrennt behandelter Reserved Actor; Map-Restore und `SET_OBJECT_LOCATION` sind nachvollzogen. Diese Pools sagen noch nicht, wie viele NPCs gleichzeitig sichtbar sein können.
