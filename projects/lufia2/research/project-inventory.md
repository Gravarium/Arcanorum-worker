# Projektinventar und Quellstand

Abgleich am 2026-12-29. Zielbereich: `projects/lufia2/` in `Gravarium/Arcanorum-worker`, Branch `codex/lufia2-project-area-20261120`.

Dieses Inventar hält fest, welche Analyseunterlagen im Walker-Bereich tatsächlich vorhanden sind und auf welchem Quellcheckout sie beruhen. Eine geplante Datei gilt erst dann als vorhanden, wenn sie im Zielbranch abrufbar ist.

## Quellcheckout im Workspace

Der aktuelle Arbeitscheckout liegt unter `/workspace/Lufia2SNESRecomp`:

- Hauptrepo `Lufia2SNESRecomp`: Commit `8c0c315d036ce38f48c18c1c766c78c7082e180b`.
- Submodul `lib/lufia2-decomp`: Commit `91041650eadc44c80801a24eca026ecf43689590`.
- Submodul `lib/snesrecomp-platform`: Commit `25dc98101fa9fdc1aead9c8c0c75c154cf1958b6`.

Diese Quellstände werden als Referenz für die dokumentierten Funktionen und Abläufe verwendet. Der Workspace selbst enthält keinen lokalen Checkout von `Arcanorum-worker`; dessen Projektdateien werden über den verbundenen GitHub-Zugang im oben genannten Branch verwaltet.

**Transfergrenze:** Die Quellrepos und Submodule wurden nicht unter `projects/lufia2/` kopiert. In diesem Ordner liegen die eigenen Auditnotizen, Befundtabellen und Projektplanung. Original-ROM-Dateien und extrahierte Originalressourcen liegen ebenfalls nicht im Walker-Ordner. Die exakten ROM-Kennungen stehen in `README.md`; der ROM-Bytebestand war bei den zuletzt dokumentierten Schritten nicht im Workspace verfügbar.

## Im Zielbranch vorhandene Projektdateien

| Datei | Inhalt / Stand |
|---|---|
| `README.md` | Ziel, Belegstatus, ROM-Kennungen, Systemübersicht und bekannte Analysefortschritte |
| `PLAN.md` | fortlaufender Arbeitsauftrag, Vollständigkeitsliste und datiertes Arbeitsprotokoll |
| `research/source-map.md` | Quellen- und Modulkarten |
| `research/rng.md` | RNG- und Seedbefunde, synthetische Prüfresultate und offene Eingabequelle |
| `research/ancient-cave.md` | Generatorphasen, Ressourcen-/Lootbefunde und offene Graph-/Persistenzpfade |
| `research/events-and-puzzles.md` | Event-VM-/Rätselgrundlagen und dokumentiertes Secret-Skills-Cave-Beispiel |
| `research/quests-and-story.md` | getrennte Event-/Textflags, Condition-Branches und Questzuordnungsstatus |
| `research/menus-and-save.md` | Slotlayout, Streamcodierung, Checksummen, Recordpackung und Save-/Erase-Menüpfade |
| `research/initialization-and-resets.md` | Start-, Karten-, Reset-, Save-/Load- und Wiederherstellungspfade |
| `research/field-and-collision.md` | Spielerbewegungs-/Tileprobe, Spanlogik und belegte Kollisionsmasken; ROM-Tabellenwerte offen |
| `research/battle.md` | Kampfaktion, Zielwirkung, Turnqueue, Status-/Ergebnis- und Rückkehrbefunde |
| `research/party-and-progression.md` | EXP-, Level- und Statwachstum |
| `research/items-magic-equipment.md` | Inventar-/Item-/Ausrüstungsrecords sowie Spellpointer und MP-Kostenpfade |
| `research/capsule-monsters.md` | Kapselmonster, Fütterung, Formfortschritt und Status der synthetischen Quellchecks |
| `research/arek-and-arek-daos-shrine.md` | vorsichtige Arek-/Schrein-/Storyflag-Spur mit offenen ROM-Belegen |
| `tests/README.md` | dokumentierter reproduzierbarer Capsule-Harness und dessen Grenzen |

## Im Plan vorgesehene, aktuell nicht vorhandene Dateien

Folgende Namen stehen in der vorgesehenen Forschungsstruktur, sind im Branch bei diesem Abgleich aber nicht abrufbar:

- `research/region-differences.md`

Derzeit zugehörige Befunde sind teilweise in `README.md`, `PLAN.md`, `research/events-and-puzzles.md` und `research/initialization-and-resets.md` zusammengefasst. Das ersetzt keine vollständige Datei oder vollständige Spielabdeckung. Die fehlenden Dateien werden erst mit konkreten, belegten Befunden angelegt, nicht als leere Platzhalter.

## Grenzen dieses Inventars

- Diese Liste beschreibt den Zustand des genannten Walker-Branches beim Abgleich; sie behauptet keine Vollständigkeit des Spiels.
- Quellcodebefunde sind von ROM-Werten und beobachteten Laufzeitpfaden getrennt. Ein synthetischer Harness ist kein Originalspieltest.
- Keine ROM-Datei, kein Originalspiel-Code und keine Originalressourcen werden durch dieses Inventar als in den Walker übertragen ausgewiesen.
- README- und PLAN-Statuszeilen bleiben die knappe Übersicht; die Forschungsdateien enthalten Details und offene Fragen.
