# Kapselmonster-Prüfharness

Der ausführbare Harness-Quelltext liegt neben diesem Bericht in [capsule_resume_test.c](capsule_resume_test.c); er ist Teil des Walker-Projektbereichs und nicht nur eine lokale Build-Datei.

`capsule_resume_test.c` ist ein selbst geschriebener Standalone-Harness mit einem synthetischen 24-Bit-Bus. Er enthält keine ROM-Datei, ROM-Bytes oder extrahierten Originalressourcen und ist derzeit nicht in CTest registriert.

## Ausgeführter Lauf

Der Harness wurde mit GCC und `-std=c11 -Wall -Wextra -Werror` gegen `liblufia2_decomp.a` des wiederhergestellten Recompiler-Checkouts kompiliert. Ergebnis: **178 Checks bestanden**.

Abgedeckt sind:

- gespeicherte ID-/EXP-/Stat-Offsets für Capsule-IDs 0–6;
- Laden und Speichern von Level, 24-Bit-EXP und fünf Stats sowie Leeren der übrigen Arbeits-Statbytes;
- EXP-Cap auf `9.999.999` bei Level 98 und 255;
- Formindex und synthetische Recordpointer für IDs 0–6 und Formen 1–4;
- Ability-Maskenverschiebung für Formen 1–4 und Unlock-Fälle mit verfügbarer Fähigkeit, fehlendem Recordeintrag sowie bereits gesetztem Bit.

Die Assertions verwenden absichtlich synthetische Tabellenwerte. Sie prüfen Quellfunktionsverhalten und Adressarithmetik, nicht die tatsächlichen ROM-Tabellen, Original-Maschinencodepfade oder Spielverhalten.

## Lokal erneut ausführen

Mit dem Recompiler unter `/workspace/Lufia2SNESRecomp` und dem Walker-Checkout als aktuellem Arbeitsverzeichnis:

```sh
SOURCE_ROOT=/workspace/Lufia2SNESRecomp
cc -std=c11 -Wall -Wextra -Werror \
  -I"$SOURCE_ROOT/lib/lufia2-decomp/include" \
  capsule_resume_test.c \
  "$SOURCE_ROOT/build/linux/_deps/lufia2-decomp/liblufia2_decomp.a" \
  -o "$SOURCE_ROOT/build/capsule_resume_test"
"$SOURCE_ROOT/build/capsule_resume_test"
```

Voraussetzung ist ein zuvor erfolgreich gebauter Recompiler, der das statische Decomp-Archiv erzeugt. CTest bleibt davon getrennt und meldet aktuell `No tests were found!!!`.