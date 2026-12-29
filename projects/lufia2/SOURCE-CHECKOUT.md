# Quellencheckout und Projektbasis

Dieser Bereich hält den Lufia-II-Audit, seine Quellenstände und Arbeitsergebnisse zusammen. Er dokumentiert, worauf die Analyse basiert und wie der Referenzcheckout reproduzierbar bezogen werden kann.

## Referenzquellen

| Bestandteil | Herkunft | Geprüfter Commit |
|---|---|---|
| SNES-Recompiler-Hauptprojekt | [Cellenseres/Lufia2SNESRecomp](https://github.com/Cellenseres/Lufia2SNESRecomp) | `8c0c315d036ce38f48c18c1c766c78c7082e180b` |
| Disassemblierung/rekonstruierte Routinen | [Cellenseres/Lufia2Decomp](https://github.com/Cellenseres/Lufia2Decomp) (Submodul `lib/lufia2-decomp`) | `91041650eadc44c80801a24eca026ecf43689590` |
| Recompiler-Plattform | [Cellenseres/snesrecomp-platform](https://github.com/Cellenseres/snesrecomp-platform) (Submodul `lib/snesrecomp-platform`) | `25dc98101fa9fdc1aead9c8c0c75c154cf1958b6` |

Diese Pins sind der tatsächlich geprüfte Quellstand. Ein Checkout von aktuellem `main` kann davon abweichen; für wiederholbare Befunde sind die Commit-IDs maßgeblich.

## Reproduktion des Checkouts

```sh
git clone https://github.com/Cellenseres/Lufia2SNESRecomp.git
cd Lufia2SNESRecomp
git checkout 8c0c315d036ce38f48c18c1c766c78c7082e180b
git submodule update --init --recursive
```

Danach die beiden Submodule auf die im obigen Tableau aufgeführten Commit-IDs prüfen. Der Superproject-Gitlink legt diese Pins bereits fest.

## Was liegt in diesem Walker-Bereich

- `README.md` ist der Audit-Einstieg und verlinkt auf Umfang und Beleggrenzen.
- `PLAN.md` führt erledigte Analyseschritte, Prüfstatus und offene Arbeit chronologisch fort.
- `research/` enthält Systemberichte, darunter Quellenkarte, Initialisierung/Reset, Events/Quest/Rätsel, Feld/Kollision, Kampf, Party/Wachstum, Zauber/Items, Kapselmonster, Menüs/Speichern, Regionsunterschiede, RNG, Ahnenhöhle und Arek.
- `tests/README.md` beschreibt die vorhandenen, tatsächlich ausgeführten Harness-Prüfungen samt Grenzen.
- `research/project-inventory.md` führt Dateien im Walker-Projekt und unterscheidet sie vom externen Referenzcheckout.

Das Hauptprojekt liegt zusätzlich als echtes, auf den oben genannten Commit gepinntes Git-Submodul unter [`reference/Lufia2SNESRecomp`](reference/Lufia2SNESRecomp). Dessen beide Submodule werden durch `git submodule update --init --recursive` nachgeladen. So ist der geklonte Arbeitsstand im Walker-Projekt direkt verknüpft, ohne eine zweite Vollkopie des Quellbaums in den Walker-Git-Verlauf zu schreiben. Die Forschungsberichte stehen daneben und benennen ihre Fundstellen und Beleggrenzen.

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