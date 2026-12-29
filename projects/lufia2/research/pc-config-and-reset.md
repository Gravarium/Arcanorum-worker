# PC-Port: config.ini, Power-On-Reset und SRAM-Erhalt

## Belegstatus und Abgrenzung

Dieser Bericht beschreibt die Host-Anwendung im gepinnten `Lufia2SNESRecomp`-Checkout, nicht das ursprüngliche SNES-Spiel:

- Recompiler: `8c0c315d036ce38f48c18c1c766c78c7082e180b`
- Decomp-Submodul: `91041650eadc44c80801a24eca026ecf43689590`

Die Befunde stammen aus `src/main.c`. Keine Datei wurde im Workspace verändert, zurückgesetzt oder gelöscht. Die Funktionen sind aus dem Quellcode verfolgt; kein GUI-Laufzeittest dieses Verhaltens wurde ausgeführt.

## Start und INI-Dateien

Vor dem Einlesen der Einstellungen verankert der Host das Arbeitsverzeichnis am Executable-Ordner und migriert Legacy-SRAM. Danach:

1. `EnsureDefaultConfig("config.ini")` legt die eingebaute Vorlage nur an, wenn die Datei noch nicht existiert. Eine vorhandene Datei wird nicht durch Defaults überschrieben.
2. `ParseConfigFile` liest allgemeine Plattformoptionen; `LoadVisualConfig` und weitere Getter lesen Grafik- und Lufia-spezifische Werte.
3. `EnsureDefaultPlatformConfig("platform.ini")` erzeugt bei Abwesenheit nur `[Video] VSync = 1`.
4. Der Launcher schreibt seine Auswahl mit `WriteConfigFile("config.ini")`; zusätzliche Feature-/Visualwerte werden einzeln über Persist-Helper in `config.ini` aktualisiert.
5. Die Defaultvorlage sagt ausdrücklich, dass Controller-Tasten separat in `keybinds.ini` liegen.

Aus diesem Pfad folgt: ein Start mit vorhandener INI setzt sie nicht automatisch zurück. Ein fehlender INI-File wird neu angelegt. Eine Funktion zum Zurücksetzen aller Einstellungen wurde in den hier geprüften Pfaden nicht gefunden.

## Wirkung von Ctrl+R

Der Keymap-Dispatch ruft für `kKeys_Reset` `ResetConsole` auf. Die Resetgrundlage ist ein Host-Runtime-Snapshot:

- `KeepPowerOnState` speichert einen Snapshot nach dem ersten Frame, bevor das Spiel Eingaben verarbeitet oder Savefiles gelesen hat.
- `ResetConsole` kopiert das aktuelle SRAM in einen temporären Puffer.
- Anschließend wird der Power-On-Snapshot mit `RtlLoadSnapshotFromMemory` geladen.
- Danach kopiert die Routine das zuvor gesicherte SRAM zurück in den Runtime-Speicher.

Damit startet Ctrl+R die emulierte Konsole nahe am frühen Power-On-Zustand und erhält den aktuellen Inhalt der SRAM-Save-Slots. Die Routine löscht oder überschreibt `config.ini`, `platform.ini` oder `keybinds.ini` nicht. SNES-Save-Slots und Host-Einstellungen sind getrennte Persistenzbereiche.

Wenn temporäre SRAM-Allokation oder Power-On-Snapshot fehlt, zeigt die Routine „Reset unavailable“ und kehrt zurück. Falls das Laden des Snapshots fehlschlägt, wird dies protokolliert; der Code versucht danach weiterhin, das gesicherte SRAM zurückzukopieren.

## Grenzen und offene Fragen

- Ein vollständiger „Reset settings to defaults“-UI-Pfad ist durch diese Quellstellen nicht belegt.
- Verhalten beim Löschen einzelner INI-Dateien ist aus der Startlogik ableitbar: die jeweilige Datei wird beim Start neu mit Defaults erzeugt. Das wurde hier nicht als Laufzeittest ausprobiert.
- Alle weiteren Einstellungen, die außerhalb von `src/main.c` oder über Launcher-/Platformbibliotheken verwaltet werden, müssen bei Bedarf mit deren Implementierung verfolgt werden.
