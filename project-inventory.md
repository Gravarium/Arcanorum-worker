# Projektinventar und Quellstand

Abgleich am 2026-12-29. Zielbereich: `projects/lufia2/` in `Gravarium/Arcanorum-worker`, Branch `codex/lufia2-project-area-20261120`.

Dieses Inventar hält fest, welche Analyseunterlagen im Walker-Bereich tatsächlich vorhanden sind und auf welchem Quellcheckout sie beruhen. Reproduzierbare Quellenpins und Clone-Schritte stehen nun zusätzlich in [SOURCE-CHECKOUT.md](../SOURCE-CHECKOUT.md). Eine geplante Datei gilt erst dann als vorhanden, wenn sie im Zielbranch abrufbar ist.

## Quellcheckout im Workspace

Der aktuelle Arbeitscheckout liegt unter `/workspace/Lufia2SNESRecomp`:

- Hauptrepo `Lufia2SNESRecomp`: Commit `8c0c315d036ce38f48c18c1c766c78c7082e180b`.
- Submodul `lib/lufia2-decomp`: Commit `91041650eadc44c80801a24eca026ecf43689590`.
- Submodul `lib/snesrecomp-platform`: Commit `25dc98101fa9fdc1aead9c8c0c75c154cf1958b6`.

Diese Quellstände werden als Referenz für die dokumentierten Funktionen und Abläufe verwendet. Der Workspace selbst enthält keinen lokalen Checkout von `Arcanorum-worker`; dessen Projektdateien werden über den verbundenen GitHub-Zugang im oben genannten Branch verwaltet.

**Transfergrenze:** Das Hauptrepo ist im Walker-Bereich als gepinntes Git-Submodul unter `reference/Lufia2SNESRecomp` verlinkt; dessen Submodule/Commit-Pins und Clone-Schritte stehen in `SOURCE-CHECKOUT.md`. Die Auditnotizen, Befundtabellen und Projektplanung liegen als eigene Dateien daneben. ROM-Dateien und extrahierte Originalressourcen liegen nicht im Walker-Ordner. Original-ROM-Dateien und extrahierte Originalressourcen liegen ebenfalls nicht im Walker-Ordner. Die exakten ROM-Kennungen stehen in `README.md`; der ROM-Bytebestand war bei den zuletzt dokumentierten Schritten nicht im Workspace verfügbar.

## Im Zielbranch vorhandene Projektdateien

| Datei | Inhalt / Stand |
|---|---|
| `README.md` | Ziel, Belegstatus, ROM-Kennungen, Systemübersicht und bekannte Analysefortschritte |
| `SOURCE-CHECKOUT.md` | geprüfte Projekt-/Submodul-Commits, Clone-Anleitung, Transfergrenze und ROM-/Laufzeit-Beleggrenzen |
| `PLAN.md` | fortlaufender Arbeitsauftrag, Vollständigkeitsliste und datiertes Arbeitsprotokoll |
| `research/source-map.md` | Quellen- und Modulkarten |
| `research/rng.md` | RNG- und Seedbefunde, synthetische Prüfresultate und offene Eingabequelle |
| `research/ancient-cave.md` | Generatorphasen, Ressourcen-/Lootbefunde und offene Graph-/Persistenzpfade |
| `research/events-and-puzzles.md` | Event-VM-/Rätselgrundlagen und dokumentiertes Secret-Skills-Cave-Beispiel |
| `research/quests-and-story.md` | getrennte Event-/Textflags, Condition-Branches und Questzuordnungsstatus |
| `research/menus-and-save.md` | Slotlayout, Streamcodierung, Checksummen, Recordpackung und Save-/Erase-Menüpfade |
| `research/region-differences.md` | belegte Programm-/Adressmappings, Importlogik und offene Regionsvergleiche |
| `research/initialization-and-resets.md` | Start-, Karten-, Reset-, Save-/Load- und Wiederherstellungspfade; Actor-/Partygrenzen (40 Szenenslots, 6 Feldpartypositionen, 32er Objekt-Spawnscan) getrennt belegt, NPC-Maximum offen |
| `research/field-and-collision.md` | Spielerbewegungs-/Tileprobe, Spanlogik und belegte Kollisionsmasken; ROM-Tabellenwerte offen |
| `research/battle.md` | Kampfaktion, Zielwirkung, Turnqueue, Status-/Ergebnis- und Rückkehrbefunde; vier reguläre Partyrecords, separater Capsule-Record, fünf Party-Zielpositionen und sechs Gegnerplätze |
| `research/party-and-progression.md` | EXP-, Level- und Statwachstum |
| `research/audio-system.md` | Bootsoundtransfer, APU-Porthandshake, Soundcommandpfade, Resourcequeue, WRAM-Zustand und Reset; Payload/Trackzuordnung offen |
| `research/board-game.md` | Brettspielmodul: 25-Zellenraster, 12 Linien, Drawcount-/Gruppenpfad, Stakewahl, Near-Lines und Auszahlung; Payload-/Paytablegrenzen offen |
| `research/poker.md` | Poker-Tischspiel: Eintritt, vier Sitzindexe, Stakes/Pot, Tie-Carryover, Handwertungshelpers und offene Daten-/UI-Fragen |
| `research/card-table.md` | Card-Table-/Spaltenpfad: reguläre und alternative Session, Einsatz-/Linienwahl, Zufallsmodi, Treffer- und Auszahlungspfade; sichtbarer Name, Odds-/Symbolpayload und Persistenz offen |
| `research/items-magic-equipment.md` | Inventar-/Item-/Ausrüstungsrecords, Kauf/Verkauf, Spellpointer/MP-Pfade sowie Spell-Shop-Lernprüfung mit 36 Spellslots, Eligibility-/Known-Checks, Zahlung und Store im ersten freien Slot |
| `research/capsule-monsters.md` | Kapselmonster, Fütterung, Formfortschritt und Status der synthetischen Quellchecks |
| `research/arek-and-arek-daos-shrine.md` | vorsichtige Arek-/Schrein-/Storyflag-Spur mit offenen ROM-Belegen |
| `tests/README.md`, `tests/capsule_resume_test.c` | ausführbarer Capsule-Harness-Quelltext, dokumentierte 178 Checks und deren Grenzen |

## Zentrale Projektstandseite

`PROJECT_STATE.md` bündelt Ziel, drei Quellpins, ROM-/Workspace-Grenzen, vorhandene Systemberichte und offene Gesamtabdeckung. Der README-Index verlinkt darauf.

| `research/pc-config-and-reset.md` | Host-Konfiguration `config.ini`/ `platform.ini`, Defaults, Launcherpersistenz und Ctrl+R-Power-On-Snapshot mit SRAM-Erhalt |

## Geplante Berichte

Die vorgesehenen Forschungsberichte sind angelegt. Das bedeutet nicht, dass die dort beschriebenen Spielsysteme vollständig untersucht oder implementierungsfertig sind; offene Regeln und fehlende ROM-/Laufzeitbelege stehen in den jeweiligen Berichten.

## Grenzen dieses Inventars

- Diese Liste beschreibt den Zustand des genannten Walker-Branches beim Abgleich; sie behauptet keine Vollständigkeit des Spiels.
- Quellcodebefunde sind von ROM-Werten und beobachteten Laufzeitpfaden getrennt. Ein synthetischer Harness ist kein Originalspieltest.
- Keine ROM-Datei, kein Originalspiel-Code und keine Originalressourcen werden durch dieses Inventar als in den Walker übertragen ausgewiesen.
- README- und PLAN-Statuszeilen bleiben die knappe Übersicht; die Forschungsdateien enthalten Details und offene Fragen.


## Bestätigter Ablageort (2026-12-29)

Der separate Lufia-Projektbereich ist `projects/lufia2/` in `Gravarium/Arcanorum-worker`, Branch `codex/lufia2-project-area-20261120`. Die `.gitmodules`-Datei im Zielbranch bestätigt den gepinnten Recompilerpfad `projects/lufia2/reference/Lufia2SNESRecomp` und dessen URL `https://github.com/Cellenseres/Lufia2SNESRecomp.git`. Alle hier erfassten Analysen und Arbeitsschritte werden unter diesem Ordner versioniert; das verknüpfte Submodul hält den exakten geklonten Quellstand fest. ROM- und extrahierte `gamedata`-Bytes sind nicht Bestandteil dieses öffentlichen Ablagebereichs.
