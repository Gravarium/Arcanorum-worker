# Lufia-II-Projekt: zentrale Übergabe

Dieser Eintrag bündelt den bisherigen Arbeitsstand im separaten Walker-Bereich. Er ist der Einstieg nach einem Chat- oder Kontextwechsel; die verlinkten Berichte enthalten detaillierte Funktionspfade und Belege.

**Ablage:** Gravarium/Arcanorum-worker/projects/lufia2/  
**Arbeitsbranch:** codex/lufia2-project-area-20261120  
**Ziel:** ein belegtes technisches Verständnis der Spielsysteme als Grundlage für ein eigenständiges 2D-Spiel und, soweit später möglich, einen originalgetreuen PC-Port. Das Projekt ist nicht abgeschlossen.

## Was bereits gesichert ist

- Quellenherkunft und Clone-Basis sind festgehalten. Der Recompiler ist unter reference/Lufia2SNESRecomp als Git-Submodul verknüpft; die Decomp- und Plattform-Untermodule sind auf konkrete Commits gepinnt. Siehe [SOURCE-CHECKOUT.md](SOURCE-CHECKOUT.md).
- ROM-Fassungen und bekannte Prüfsummen, lokale Verfügbarkeit, Datenextraktionsgrenzen und Laufzeitbelegstatus sind dokumentiert. Siehe [README.md](README.md) und [research/source-map.md](research/source-map.md).
- Die vorhandenen Berichte beschreiben nachverfolgte Zustands-, Kontroll- und Datenpfade der Spielsysteme. Sie unterscheiden Quellcodebefunde, synthetische Harnessprüfungen, ROM-Datenprüfungen, Originalbeobachtungen und offene Hypothesen.
- Kleine Analysewerkzeuge und Prüf-Harnesses liegen unter tools/ und tests/; Inventar und Prüfumfang stehen in [research/project-inventory.md](research/project-inventory.md) und [tests/README.md](tests/README.md).

## Exakte Clone-Basis

| Bestandteil | Repository | Gepinnter Commit |
|---|---|---|
| SNES-Recompiler und Projekt-Submodule | [Cellenseres/Lufia2SNESRecomp](https://github.com/Cellenseres/Lufia2SNESRecomp) | 8c0c315d036ce38f48c18c1c766c78c7082e180b |
| Portable Decomp-/Spiellogik | [Cellenseres/Lufia2Decomp](https://github.com/Cellenseres/Lufia2Decomp) | 91041650eadc44c80801a24eca026ecf43689590 |
| SNES-Recompiler-Plattform | [Cellenseres/snesrecomp-platform](https://github.com/Cellenseres/snesrecomp-platform) | 25dc98101fa9fdc1aead9c8c0c75c154cf1958b6 |

Das Hauptrepo ist ein Submodul im Walker-Repo; die .gitmodules-Datei bestätigt Pfad und Repository-URL. Die Befunde beziehen sich auf die oben genannten Revisionen, nicht automatisch auf aktuelle main-Branches. Die Reproduktion steht in [SOURCE-CHECKOUT.md](SOURCE-CHECKOUT.md).

## Analysierte Bereiche und vorhandene Berichte

| Bereich | Aktueller dokumentierter Stand |
|---|---|
| Initialisierung und Reset | Boot-, Session-, Szenenreset-, Save-/Load- und Map-Eventpfade getrennt; `$83:ACB7/$83:ACF5` → `$83:ADCA` → `$83:ADDF`; Save `$80:90C9` → `$8E:BA0D` → `$85:C954`, Load `$80:9099` → `$8E:B993` → `$85:C60E`; vollständige Titelauswahl-/Continue-/Kartenübergangszuordnung offen. [Bericht](research/initialization-and-resets.md) |
| Weltkarte und Begegnungen | RNG-/Schrittzählerpfade und Auswahlstruktur verfolgt; konkrete Tabellenpayload und Gruppenzuordnung offen. [Bericht](research/world-map-and-encounters.md) |
| Feld, Kollision und Maps | Bewegung/Probe, Spanbedingungen, Masken und Block-/Commit-Pfade; der spezielle `$83:BCC8` → `$83:BDFC` Lower-Step-Zweig startet `$80:E722` mit Listen-Schlüssel `$01`; echte Mapattribute und konkrete Triggerfolgen bleiben offen. [Bericht](research/field-and-collision.md) |
| Events, Quests und Rätsel | Event-/Textflags; Condition-Opcodefamilien/Branch-Tails und disjunktiver Short-circuit bei Condition-Listen kartiert (No-hit-Resultbyte callerseitig offen); Eventslot-Sättigung quellseitig kartiert (8 Slots; bei Vollbelegung wird Slot 0 reinitialisiert); Reset-Lebenszyklen getrennt: `$7E:077E–079D` wird im konkreten Szenen-Reset geleert, Feld-Snapshot sichert 0x22C Bytes ab `$7E:077E` plus separat `$7F:D100–D103`, Textopcode `$AA` löscht diesen Scriptflagblock; Secret Skills Cave mit Schalter-, Säulen-, Bodenplatten-, Tür- und RESET-Verhalten beobachtet; konkrete Quest-/Ortsketten offen. [Events](research/events-and-puzzles.md), [Quests](research/quests-and-story.md), [Map-/Eventindex](research/map-and-event-index.md) |
| Kampf | Queue/Initiative, Zielwirkung, Status, Recovery, Ergebnis-/Exit-Cleanup, Zielauswahl, Encounter-Loader, Enemy-Slots und dynamischer Insert quellseitig nachverfolgt. Neu ist die Kette Enemy-Slot → dreibyte Turnqueue (Actorbyte `$80 | 1<<slot`; 3-Byte-Einträge; Priority = Base+Bonus mit Spread 13, zwei skalierten Zufallswerten und 16-Bit-Clamp; absteigend sortiert, Gleichstand stabil) → `$81:A79A` → `$85:CDD0` → `$85:CDFA` first-set-bit/side-offset pointer lookup via `$85:9EEC` and 12-byte Recordcopy → `$81:B1C9`; Recordoffset `$4A` ist relativer Scriptoffset, `$50` die Actor-ID → `$81:FCE2` `$96`-Basis → `$81:FAC9` Basis+Offset → `$85:B452` VM (16-bit immediate/variable descriptor; bit 7 global/local selector; two 16-bit battler-local bases) → Opcode `$01` → `$81:A832` → Actiontyp-/Handlerlookup `$81:A867`. Konkrete Enemy-Scriptbytes und Laufzeitpfade bleiben offen; Pointertabelle `$85:9EEC` liegt im ausgelagerten `tables.dat`-Run 986, dessen Payload hier fehlt. [Bericht](research/battle.md) |
| Party und Fortschritt | EXP-Kurvenformel, Levelschleife und Stat-Growth-Ablauf nachvollzogen; Tabellenwerte und exakte Kurven offen. [Bericht](research/party-and-progression.md) |
| Items, Ausrüstung, Zauber und Shops | Recordlayouts, Inventar-/Ausrüstungs- und Kauf-/Verkaufpfade, Spellpointer, Kosten/MP und Spell-Shop-Lernprüfung verfolgt; konkrete Daten/Wirkungen offen. [Bericht](research/items-magic-equipment.md) |
| Kapselmonster | Feeding-/Formfortschrittslogik und Recordpfade; 178 synthetische Harnesschecks bestanden; Tabellenwerte und ROM-Laufzeit offen. [Bericht](research/capsule-monsters.md) |
| Ancient Cave | Generatorphasen, Zufall, Itemfilter und ausgewählte USA-Lootdaten geprüft; vollständige Raumgraph-/Objekt-/RNG- und Persistenzpfade offen. [Bericht](research/ancient-cave.md) |
| Speichern und Menüs | vier SRAM-Slots, Checksumme, gepackter Record, Preview-/Save-Aufrufer und Restore-Teilpfade; 36 Bytes am Save-Recordende sind im expliziten Packcursor nicht beschrieben und bleiben offen. [Bericht](research/menus-and-save.md) |
| RNG | Seed-/Refill-/Skalierungsroutinen und Höhlenhelfer; Harness deckt ausgewählte mathematische Fälle, nicht den spielweiten Aufrufstrom. [Bericht](research/rng.md) |
| Audio | Boottransfer, APU-Portprotokoll, Queues und Reset; Track-/Ressourcenzuordnung und Hörprüfung offen. [Bericht](research/audio-system.md) |
| PC-Port-Konfiguration | vorhandene config.ini bleibt beim Start; Ctrl+R lädt den Power-On-Snapshot und erhält SRAM, setzt INIs nicht zurück. [Bericht](research/pc-config-and-reset.md) |
| Optionale Tischspiele | Brettspiel, Poker und Card-Table-/Spaltenpfade quellseitig untersucht; konkrete Payload, sichtbare Namen und Auszahlungsdaten teilweise offen. [Brettspiel](research/board-game.md), [Poker](research/poker.md), [Card Table](research/card-table.md) |
| Arek / Arek Daos Shrine | Intro-/Text-/Schreinspur mit offenen ROM-Belegen; späterer Auftritt oder geheimer Trigger ist nicht belegt. [Bericht](research/arek-and-arek-daos-shrine.md) |
| Regionen | USA-/Japan-Programmpfade und Adressmappings sowie europäischer US-Codepfad dokumentiert; vollständiger Daten-/Gameplayvergleich offen. [Bericht](research/region-differences.md) |

## Grenzen und belegte Prüfungen

- Historisch bereitgestellte ROM-Kennungen stehen in README.md. Sie belegen nicht, dass die ROM-Binärdateien im aktuellen Workspace liegen. Zuletzt war dort keine ROM und keine vollständige extrahierte gamedata vorhanden.
- Eine ausgewählte USA-ROM-Prüfung dekodierte 680/680 Ressourcen; ausgewählte Ancient-Cave-Lootdaten wurden gelesen. Japan wurde erkannt, aber nicht mit dem USA-Programm vollständig verglichen.
- Der öffentliche Referenzcheckout enthält eine portable C-Rekonstruktion und gepflegte Programmlistings, keinen wiederherstellbaren Original-C-Code und keine vollständige ROM-Payload. Map-, Grafik-, Text-, Gegner-, Spell-, Audio- und sonstige Datentabellen bleiben teilweise ROM-/gamedata-abhängig.
- Synthetische C-Harnesses prüfen rekonstruierte Routinen gegen unabhängige Formeln. Das ist keine Ausführung der originalen SNES-ROM. Im Referenzcheckout wurden keine CTest-Fälle gefunden; frühere Builds und Harness-Ergebnisse sind mit Grenzen im [Arbeitsprotokoll](PLAN.md) notiert.
- Im öffentlichen Walker-Bereich bleiben ROM-Dateien und extrahierte Originalressourcen außen vor. Die Source-Pins und funktionalen Analyseberichte bleiben sichtbar, sodass die Herkunft der Referenz nicht verschleiert wird.

## Arbeitsfortsetzung

Der vollständige Status ist in [PROJECT_STATE.md](PROJECT_STATE.md) zusammengefasst. Für die laufende Aufgabenliste und datierte Prüfschritte siehe [PLAN.md](PLAN.md). Weiterarbeiten am nächsten offenen, belegbaren Systempfad; bei jedem Schritt konkrete Fundstellen, tatsächlich ausgeführte Prüfungen und offene Daten-/Laufzeitlücken festhalten. Keine Vollständigkeit behaupten, solange die offenen Bereiche nicht geprüft sind.


## Neuester Buildstatus (2026-12-29)

Der gepinnte Release-Checkout ließ sich sauber bauen; `build/linux/Lufia2Recomp` ist ein gültiges x86-64-ELF-Binary. CTest listet 0 registrierte Tests, und dieser Build nutzte keine ROM-Payload. Die genauen Schritte und Grenzen stehen in [tests/README.md](tests/README.md). Der Gesamtauftrag bleibt offen; die dokumentierten Systemlücken sind in [PLAN.md](PLAN.md) und den einzelnen [Forschungsberichten](research/) nach Bereichen verzeichnet.


## Zusätzlicher Befund: Textskriptbedingungen

Der $14-Textopcode besitzt eine eigene Bedingungs-VM mit Flag-/Variablenprüfungen, Kurzschluss-/Goto-Kontrolle und Spezialprädikaten für Items, Records, Zielparameter und Actorflags. Die Selector- und Operandenpfade sind in research/events-and-puzzles.md festgehalten; konkrete Dialog-/Questzuordnungen bleiben datenabhängig.


## Zusätzlicher Befund: Feld-Party-Skriptbefehle

Die Textbefehle für Add/Remove wurden bis zum Feld-Actor-Rebuilder verfolgt. Fünf Scene-Party-ID-Slots sind vom Vierer-Menü-/Battlearray getrennt; der Kapselrecord ist im Kampf nochmals separat. Ein Codepfad bei fünf belegten Scene-Slots würde den ersten Slot überschreiben, seine Erreichbarkeit bleibt datenabhängig. Details und Fundstellen: [party-and-progression.md](research/party-and-progression.md).


## Zusätzlicher Befund: RNG-Seed-Lebenszyklus

Der Bootseed $96 und der Save-Codecseed sind getrennt: Boot seeding in einem Sound-Signaturzweig; Save nutzt RandomScale($70) als Slotseed und verbraucht 2044 Werte zum Codieren bzw. Decodieren. In den geprüften Save-Pack-/Restore-Routinen gibt es keinen expliziten Transfer der RNG-Tabelle/des Cursors. Siehe RNG (research/rng.md), Save (research/menus-and-save.md) und Reset (research/initialization-and-resets.md); Warmstart-RAM-Verhalten bleibt offen.


## Zusätzlicher Befund: Weltkarte bis Encounterrecord

Die Weltkarte übergibt Stil, Quelle und Gruppen-ID an den Battle-Loader. Der Generator liest einen 8-Byte-Kandidatenblock, mischt und begrenzt Gruppen nach Gesamtbreite und schreibt sechs Gegnerplätze samt Slotflagbyte in den dynamischen Record bei $7F:F756. Schleifen- und Adresspfade sind dokumentiert, konkrete Monster-/Gruppendaten bleiben payloadabhängig. Siehe [World encounters](research/world-map-and-encounters.md) und [Battle generator](research/battle.md).


## Zusätzlicher Befund: Kapselturn

Der Capsule-Recordpointer und Statusmaskentest entscheiden, ob Actorbyte $10 in die gemeinsame drei Byte breite Turnqueue kommt. Er nutzt sechs skalierte RNG-Ziehungen für seinen Prioritätswurf und routet danach über Actionrecordload zum konfigurierten Battle-Script. Das belegt den Ablauf, aber keine konkrete Kapselaktion oder AI-Auswahl. Details: [capsule-monsters.md](research/capsule-monsters.md) und [battle.md](research/battle.md).

## Zusätzlicher Befund: fünfter Party-Zielslot

Der Party-Target-Cursor zählt fünf Slots; vier werden aus normalen Party-Recordpointern befüllt. Slot 4 wird bei $1BC2 als unavailable markiert und im geprüften Ziel-/Battle-Code nicht wieder freigeschaltet. Das reicht nicht aus, um ihn als Capsule-Ziel zu identifizieren. Die Suche ist statisch und auf dekompilierte Ziel-/Battle-C-Dateien begrenzt; Laufzeitpfade und ROM-Payload bleiben offen. Details: [battle.md](research/battle.md) und [capsule-monsters.md](research/capsule-monsters.md).

## Zusätzlicher Befund: Battle-Target-Auswahl

Die Target-VM unterscheidet Startseite über Request-Bit 7 und Bestätigung über die unteren zwei Modusbits. Der spezielle Mehrfachmodus läuft über genau vier reguläre Party-Selected-Bytes; publizierte Masken filtern unavailable Records heraus. Das fünfte Partyarray-Element bleibt $FF-gesperrt und ist nicht als Capsule-Ziel identifiziert. [battle.md](research/battle.md) enthält Kontrollfluss, Maskenpfad und Quellfundstellen; der Befund ist statisch, ohne ROM-/Laufzeitprüfung.

## Zusätzlicher Befund: Zielmasken-Fallback

Der Resolver behält angeforderte aktive Ziele bei; wenn keine aktive Schnittmenge besteht, wählt er über RandomScale(6) aus einer ROM-Bit-Tabelle wiederholt ein aktives Ziel derselben Seite. PartyActiveMask umfasst vier reguläre Slots, EnemyActiveMask sechs. Tabellendaten sind in dieser Quellprüfung nicht gelesen; keine Laufzeitprüfung. Siehe [battle.md](research/battle.md).

## Zusätzlicher Befund: Enemy-Turnrecord-Pfad

Der Actorcode wird auf einen 16-Bit-Pointer aus $85:9EEC abgebildet; der Loader kopiert daraus 12 Bytes in den Actionrecord-Arbeitsbereich. Sechs Enemy-Actionslots zu je 12 Bytes werden bei Enemy-Reorder synchron permutiert und Zielmaskenbytes remappt. Konkrete Pointer und Actionpayloads bleiben datenabhängig und unbekannt. Details und Callersequenz: [battle.md](research/battle.md).

## Datenzugriff begrenzt: ROM-Payload fehlt im aktuellen Workspace

Die USA-Programmliste zeigt Referenzen auf $85:9EEC, stellt aber keine vollständigen ROM-Daten bereit: `program_listing.py` füllt nicht gelistete Bereiche mit null und erklärt das Ergebnis für nicht spielfähig. Bei der Workspace-Suche lag keine .sfc/.smc-Datei vor. Deshalb können Pointeradressen und Caller belegt werden, während Tabellenwerte und konkrete Gegneraktionen offen bleiben. Details: [battle.md](research/battle.md).

## Zusätzlicher Befund: Save-Restore-Reihenfolge

Vor der $0435-Byte-Prüfsumme ruft der Restorepfad `$81:EC56` (`Lufia2InitializeDefaultRecords`) auf. Bei Mismatch folgt kein Saved-State-Unpack; zuvor initialisierte Default-Recorddaten bleiben stehen. Bei Treffer werden Header, $EA Field-State-Bytes und $100 Itemcount-Bytes geladen, danach sieben Partyrecords, Capsule-Record und Tails. Setup-Services und vier aktive Partypointer folgen. Danach vergleichen sieben Partychecks 3-Byte-EXP (`+$5F`) mit dem nächsten Levelschwellwert (`+$62`); EXP ≥ Schwelle bei Levelbyte ungleich 99 erhöht den Zähler, und ein Mismatch kann die Defaultinitialisierung erneut auslösen. Die vollständige Bytebedeutung bleibt offen.


## Host-Reset: Restore Defaults UI-Gate

Der allgemeine `recomp-ui`-Pin `b36636d4baf3c166c89f1ce91f16f9b248ca287b` enthält ein bestätigtes Settings-Modal, das laut UI Display/Audio/Controller/Launcherwahl zurücksetzt und ROM, SRAM sowie Save States behält. Das Lufia-CMake-Overlay ergänzt Feature-Defaults. In dieser Integration setzt `main.c` jedoch keinen `default_settings`-Pointer in `RecompLauncherCGameInfo`; das Modell zeigt den Restore-Button nur bei vorhandenem Pointer. Der Modalpfad ist daher statisch verborgen. Das ist Host-UI, getrennt vom `Ctrl+R`-Power-On-Reset und SNES-SRAM. Details/Quellstellen: [pc-config-and-reset.md](research/pc-config-and-reset.md).

## Host-SRAM-Migration

Vor Config-/Language-Auflösung migriert der Recompiler-Runtimepin alte `saves/lufia2.srm`-Daten nach `saves/save.srm`, falls die generische Datei fehlt. Es wird kopiert, nicht verschoben; vorhandenes `save.srm` verhindert die Migration und lässt die alte Datei liegen. Japanisch nutzt später separat `saves/japan/save.srm`, dessen Root den generischen Migrationspfad sperrt. Normaler Lufia-Shutdown schreibt über `RtlWriteSram`; Details und Versionspins: [pc-config-and-reset.md](research/pc-config-and-reset.md).

## Neuester Kampf-Befund: Feld- und Weltkarten-Übergabe

Die Feldkontakt-/Player-Service-Kette und der getrennte Weltkarten-Encounter-Caller sind jetzt bis zum Battle-Kern sowie in die Ergebnis-/Rückkehrzweige verfolgt. Der Bericht hält die Kontextaliasse im Block $7FF8A0–$7FF8A5 fest und vermeidet eine globale Byte-Semantik ohne Beleg. Encounter-Loader-Source 0, $FF und sonstige Nichtnullwerte sind als unterschiedliche Setupzweige dokumentiert. Details: [research/battle.md](research/battle.md). Der Befund ist statisch auf den gepinnten Referenzquellen; ROM-/Laufzeitprüfung steht aus.


## Neuester Battle-Befund: Resultatbyte

Resultat-Schreiber bei $85:93B7, $81:B08A und $81:AB94 sowie die Leser in Loop, Fade und Feld-/Weltkartenrückkehr sind nachgetragen. Wert 0/1/2 wird kontextabhängig ausgewertet; die sichtbare Semantik und erreichbare Sonderpfade bleiben offen. Details: [research/battle.md](research/battle.md). Kein ROM-/Laufzeittest in diesem Schritt.


## Neuester Battle-Befund: Post-Loop und Rückkehr

Battle-Entry, Resultatgate, Rewardpfad, gemeinsame Post-Loop-/Exit-Sequenz und anschließende getrennte Feld-/Weltkartenrückkehr sind miteinander verknüpft. Resultatbyte 0 führt zu BattleResults, Nichtnull überspringt den Rewardcall; beide Pfade führen in die gemeinsame Exit-/Session-Cleanup-Reihenfolge. Details: [research/battle.md](research/battle.md). Statische Quellprüfung, kein ROM-/Laufzeittest.


## Neuester Battle-Befund: Status- und Encounter-Persistenz

$85:EDBB bewirkt TRB-Maskierung an sieben Statuswörtern und leert $10EE. $85:EEA1 speichert bei freigegebenen Sourcewerten die übrigen Gegnergruppen in den 10-Byte-Encounterrecord. Masken-/Recordbedeutungen und Sourcezuordnung bleiben offen. Fundstellen und genaue Bytefolge: [research/battle.md](research/battle.md).


## Neuester Battle-Befund: gespeicherte Submenu-Auswahl

Battle-Setup und Exit erhalten die sieben temporären Submenu-Slots über einen 7-zu-4-Byte-Codec; außerdem werden 16 Bytes je belegtem Partyrecord am Offset $15 genullt. Bytegenaue Operationen und offene Bedeutungen stehen in [research/battle.md](research/battle.md).


## Neuester Befund: Encounterrecord-Rundreise

Encounter-Generator, Battle-Loader und Post-Loop-Writer teilen dieselbe 10-Byte-Recordtabelle. Die Loader-Sourcematrix und die Weltkarten-Ausnahme sind dokumentiert; ein vollständiger späterer Roundtrip für generierte Nicht-Weltkarten-Encounter ist noch nicht belegt. Details: [research/battle.md](research/battle.md), [research/world-map-and-encounters.md](research/world-map-and-encounters.md).


## Neuester Encounter-Befund: Source-0-Feld-Actor

Actor-ID−$50 verbindet Feld-Reveal, Encounter-Slot, Feldkontakt-Resource, Source-0-Load und Restgruppen-Writeback auf denselben 10-Byte-Slot. Caller-/ROM-Laufzeitbedingungen bleiben offen. Details: [research/battle.md](research/battle.md).


## Neuester Feld-Actor-Befund: Hide und Reveal

Battle-Rückkehr markiert Actor je nach Contact Type: Songcall, Timer/Flag oder Hidebits plus Occupancy-Clear. Das Reveal-Gegenstück kann später Hidebits löschen und den Encounter-Slot neu generieren; konkreter Trigger/Laufzeit bleibt offen. Details: [research/battle.md](research/battle.md).


## Neuester Actor-Befund: Type-2-Kontaktsperre

Type 2 markiert Flagbit $10; der Touch-Check lehnt den Actor damit ab. Der nächste Actor-Primary-Action-Lauf löscht das Flag. Timerwert 2 bleibt zeitlich unbenannt. Details: [research/battle.md](research/battle.md).
