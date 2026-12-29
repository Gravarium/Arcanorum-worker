# PC-Port: config.ini, Power-On-Reset und SRAM-Erhalt

## Belegstatus und Abgrenzung

Dieser Bericht beschreibt die Host-Anwendung im gepinnten `Lufia2SNESRecomp`-Checkout, nicht das ursprüngliche SNES-Spiel:

- Recompiler: `8c0c315d036ce38f48c18c1c766c78c7082e180b`
- Decomp-Submodul: `91041650eadc44c80801a24eca026ecf43689590`
- CMake-gepinntes SNES-Runtime-Backend (`LUFIA2_SNESRECOMP_REVISION`): `678b0656de909ffb9b762ff32dabc9e13425c811`
- CMake-gepinntes `recomp-ui`: `b36636d4baf3c166c89f1ce91f16f9b248ca287b`

Die Befunde stammen aus `src/main.c` sowie `lib/snesrecomp-platform/src/host_boot_desktop.c`. Keine Datei wurde im Workspace verändert, zurückgesetzt oder gelöscht. Die Funktionen sind aus dem Quellcode verfolgt; kein GUI-Laufzeittest dieses Verhaltens wurde ausgeführt. Das UI-Backend `recomp-ui` wird durch CMake mit Pin `b36636d4baf3c166c89f1ce91f16f9b248ca287b` in den Build-Cache geladen; die Keybind- und Resetmodellpfade konnten deshalb quellseitig zusätzlich geprüft werden. Der Fetch-Quellbaum liegt unter `build/linux/_deps` und ist kein Git-Submodul.

## Start und INI-Dateien

Vor dem Einlesen der Einstellungen verankert der Host das Arbeitsverzeichnis am Executable-Ordner und migriert Legacy-SRAM. Danach:

1. `EnsureDefaultConfig("config.ini")` legt die eingebaute Vorlage nur an, wenn die Datei noch nicht existiert. Eine vorhandene Datei wird nicht durch Defaults überschrieben.
2. `ParseConfigFile` liest allgemeine Plattformoptionen; `LoadVisualConfig` und weitere Getter lesen Grafik- und Lufia-spezifische Werte.
3. `EnsureDefaultPlatformConfig("platform.ini")` erzeugt bei Abwesenheit nur `[Video] VSync = 1`.
4. Der Launcher schreibt seine Auswahl mit `WriteConfigFile("config.ini")`; zusätzliche Feature-/Visualwerte werden einzeln über Persist-Helper in `config.ini` aktualisiert.
5. Die Defaultvorlage sagt ausdrücklich, dass Controller-Tasten separat in `keybinds.ini` liegen.

Aus diesem Pfad folgt: ein Start mit vorhandener INI setzt sie nicht automatisch zurück. Ein fehlender INI-File wird neu angelegt. Das Launcher-UI enthält zwar einen bestätigungspflichtigen „Restore Defaults“-Pfad; für diese Lufia-Integration ist die Schaltfläche im aktuellen Hostmodell jedoch nicht freigeschaltet (siehe unten).

## SRAM-Migration und Dateipfade

Der Runtimepin `678b0656de909ffb9b762ff32dabc9e13425c811` definiert `RtlMigrateLegacySram` in `runner/src/common_rtl.c`. Beim normalen Root `saves` liest der Helper zuerst `saves/save.srm`: existiert die Datei, wird nichts migriert. Fehlt sie, sucht der Code `saves/lufia2.srm` und kopiert sie in 4096-Byte-Blöcken nach `saves/save.srm`. Die alte Datei wird nicht entfernt. Ein Fehler beim Öffnen des Ziels lässt die Quelle stehen; der Kopierloop prüft `fwrite` nicht und ist kein transaktionaler Umzug.

`ResolveRomWithLauncher` ruft `RtlMigrateLegacySram("lufia2")` nach dem Anchoring an den Executable-Ordner auf, bevor Konfiguration/Languages aufgelöst werden. `RtlReadSram` ruft die Migration später erneut als Fallback auf. Für japanische Gamedata setzt `main.c` nach ROMauflösung den Root auf `saves/japan`; dort ist die generische Legacy-Migration durch den Root-Guard gesperrt. Der japanische Runtime-Pfad ist `saves/japan/save.srm`, der normale Pfad `saves/save.srm`. `gi.sram_path` gibt dem Launcher denselben Regionspfad für sein Saves-Panel.

Beim normalen Lufia-Prozessende ruft `main.c` `RtlWriteSram` auf. Diese Routine schreibt den aktuellen SRAM in die Root-`save.srm` und versucht, den bisherigen Datensatz als `.bak` zu rotieren; der Helper `RtlTryWriteSram` (mit `.tmp`/Sync) ist im untersuchten Lufia-`main.c` nicht der Shutdown-Aufrufer. Es wurden keine vorhandenen Save-Dateien angefasst und kein echter Migrationslauf ausgeführt.
## Weitere Konfigurationsschreibpfade

`config.ini` wird nicht nur bei der Ersterzeugung gelesen: Nach Rückkehr aus dem Launcher schreibt `main.c` die übernommenen Standardoptionen mit `WriteConfigFile("config.ini")`. Danach werden zusätzliche Lufia-/Grafikwerte, die laut Kommentar nicht vollständig von `mmx_config.c` persistiert werden, gezielt mit `PersistInt`/`PersistText` beziehungsweise `launcher_ini_kv_write` abgelegt. Auch spätere UI-Aktionen wie Vollbild, Fenstergröße, Renderer und Widescreen rufen Persistenzhelfer auf. `platform.ini` wird in den geprüften Startpfaden für `Video/VSync` eingelesen und bei Fehlen mit dem kleinen Default erzeugt.

Der Launcher erhält `keybinds.ini` als separaten Pfad und nach dem Launcheraufruf wird `recompui_keybinds_init(NULL)` zur Neuladung der Tastaturbelegung aufgerufen. Die eigentliche Dateiimplementierung liegt außerhalb der hier verfügbaren Recompiler-/Platform-Quellen; daher ist ihre genaue Erzeugungs- und Resetsemantik noch nicht belegt.

## Launcher-Einstellungen: „Restore Defaults“ und Lufia-Gate

Der gepinnte `recomp-ui`-Quellbaum enthält eine Settings-Footer-Schaltfläche und ein Bestätigungsmodal. Der Text des Modals sagt, dass Display-, Audio-, Controller- und Launcheroptionen zurückgesetzt werden, während gewählte ROM, SRAM und Save States erhalten bleiben. `launcher_model_restore_defaults` ersetzt den Launcherzustand durch `default_settings`, lässt den Sessionwert `record_replay` stehen und normalisiert einzelne Werte. Die Lufia-CMake-Overlaydatei `cmake/Lufia2LauncherFeatures.cmake` erweitert den bestätigten Handler zusätzlich: Soundmenüfix und Achievementsound an, Sprache automatisch, Frue deaktiviert, Foomy deaktiviert, Achievement-Key auf Standard; Frue-Version wird abhängig von installierten Dateien gewählt.

Für Lufia wird die Schaltfläche aktuell durch das Modell-Gate verborgen: `launcher_model_can_restore_defaults` liefert nur dann wahr, wenn `LauncherModel.has_default_settings` gesetzt ist. `launcher_model_init` setzt dieses Flag nur, wenn `game->default_settings` nicht null ist. `src/main.c` nullinitialisiert `RecompLauncherCGameInfo gi` und setzt nach `launcher_profile_apply("snes", &gi)` keinen `default_settings`-Pointer; im SNES-Profil wird dieser Pointer ebenfalls nicht gesetzt. Daher ist das Modal samt Lufia-Resetcode in dieser Integration derzeit nicht über die Settings-UI erreichbar. Das ist eine statische Schlussfolgerung aus dem Hostcaller, dem Profil, der Modell-Gatefunktion und dem UI-Aufrufer; kein GUI-Laufzeittest.

Der allgemeine `recomp-ui`-Pfad speichert geänderte Launcherwerte beim Verlassen der UI auch bei Quit. Für den aktuellen Lufia-Host bleibt dieser Persistenzpfad relevant für normale Einstellungsänderungen; der Restore-Defaults-Zweig wird wegen des fehlenden Defaultsettings-Pointers nicht angeboten. Damit sind drei getrennte Dinge belegt: Datei-Defaults beim Start, reguläre Launcher-Persistenz und der im Lufia-Host derzeit gesperrte Restore-Defaults-Modalpfad.

CMake-Pin: `LUFIA2_RECOMP_UI_REVISION=b36636d4baf3c166c89f1ce91f16f9b248ca287b`. Quellstellen: `CMakeLists.txt`; `cmake/Lufia2LauncherFeatures.cmake`; `src/main.c`; Build-Cache `recomp-ui/src/common/launcher_model.c` und generiertes `launcher_imgui.cpp`.

## Wirkung von Ctrl+R

Der Keymap-Dispatch ruft für `kKeys_Reset` `ResetConsole` auf. Die Resetgrundlage ist ein Host-Runtime-Snapshot:

- `KeepPowerOnState` speichert einen Snapshot nach dem ersten Frame, bevor das Spiel Eingaben verarbeitet oder Savefiles gelesen hat.
- `ResetConsole` kopiert das aktuelle SRAM in einen temporären Puffer.
- Anschließend wird der Power-On-Snapshot mit `RtlLoadSnapshotFromMemory` geladen.
- Danach kopiert die Routine das zuvor gesicherte SRAM zurück in den Runtime-Speicher.

Damit startet Ctrl+R die emulierte Konsole nahe am frühen Power-On-Zustand und erhält den aktuellen Inhalt der SRAM-Save-Slots. Im ResetConsole-Körper werden nur SRAM-Bytes gesichert/zurückkopiert und der Runtime-Snapshot geladen; es gibt dort keinen Aufruf der Config- oder Keybind-Persistenzhelfer und keine Dateioperation. Deshalb löscht oder überschreibt dieser Resetpfad `config.ini`, `platform.ini` oder `keybinds.ini` nicht. SNES-Save-Slots und Host-Einstellungen sind getrennte Persistenzbereiche.

Wenn temporäre SRAM-Allokation oder Power-On-Snapshot fehlt, zeigt die Routine „Reset unavailable“ und kehrt zurück. Falls das Laden des Snapshots fehlschlägt, wird dies protokolliert; der Code versucht danach weiterhin, das gesicherte SRAM zurückzukopieren.

## Grenzen und offene Fragen

- Der allgemeine UI-Pfad für „Restore Defaults“ ist belegt, aber im aktuellen Lufia-Host statisch nicht freigeschaltet, weil kein `default_settings`-Pointer übergeben wird. Es ist offen, ob das eine absichtliche Einschränkung oder Integrationslücke ist.
- Verhalten beim Löschen einzelner INI-Dateien ist aus der Startlogik ableitbar: die jeweilige Datei wird beim Start neu mit Defaults erzeugt. Das wurde hier nicht als Laufzeittest ausprobiert.
- `keybinds.ini` wird an `recomp-ui` übergeben; seine konkreten Lade-/Schreibpfade liegen im gepinnten Buildcache. Der Default-Reset-UIpfad bleibt für den Lufia-Host unerreichbar, die reguläre Persistenz der Eingabeänderungen ist davon getrennt.
