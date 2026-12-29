# Mapwechsel: Resetumfang der Feld-Eventzustände

**Arbeitsstand:** statischer Sourcebefund zum Map-Installationspfad  
**Abgrenzung:** Dies beschreibt WRAM-Initialisierung beim Kartenladen. Es ist nicht der Host-INI-Reset, kein Savegame-Reset und keine Aussage über SRAM-Persistenz.

## Aufrufreihenfolge beim Map-Installieren

Im regulären Map-Installationszweig von `Lufia2FieldInstallMap` ist folgende Reihenfolge sichtbar:

1. Mapressourcen laden (`$80:EAE7`).
2. Mapattribute-/Gridbereich installieren.
3. `$83:B581`: `Lufia2FieldResetMapEventState`.
4. `$80:EA5B`: `Lufia2FieldInitializePendingObjects`.
5. zwei weitere Karten-/Actor-Initialisierungspfade (`$83:86EA`, `$83:8728`).

Der Branch läuft, wenn das Map-Loaded-Bit vor dem Installationspfad gesetzt war. Der Reset ist daher an Mapinstallation gekoppelt; das allein bestimmt noch nicht, ob jeder Spielzustandswechsel denselben Branch nimmt.

## Was der Reset konkret überschreibt

`Lufia2FieldResetMapEventState` verlangt A8 und X16, prüft aber den Direct-Page-Zustand nicht. Vor den Schleifen führt es TDC aus (`TransferDirectToA`), also übernimmt D in A; der Storewert hängt daher vom aktiven Direct-Page-Register des Callers ab. Die Routine schreibt diesen Wert in folgende WRAM-Bereiche:

- `$7F:D104-$7F:D133`: 48 Bytes ab dem neutral benannten Feld `WRAM_UNK_7FD104`.
- `$7F:D1A3-$7F:D2A2`: vier parallele 64-Byte-Arrays für Eventpunkt-X, Eventpunkt-Y, Copy-X und Copy-Y.
- `$7F:D114-$7F:D133`: anschließend nochmals 32 Event-Value-Variable-Bytes.

Der Value-Variablenbereich liegt innerhalb des zuvor gelöschten 48-Byte-Bereichs. Diese überlappende Nullung ist im Source sichtbar; die Feldnamen allein sagen nicht, dass die beiden Bereiche unabhängige Strukturen sind.

`TransferDirectToA` bedeutet hier TDC (D → A), nicht „A bleibt unverändert“ und nicht das Laden eines WRAM-Bytewerts. Ob der Storewert im konkreten Mapinstallationspfad null ist, erfordert den vollständigen CPU-Callzustand samt D-Register; dieser Bericht behauptet es nicht.

## Andere Eventdaten und ihre Behandlung

`Lufia2FieldInitializeMapEvents` bei `$80:E844` löscht separat 32 Event-Call-Records mit 4-Byte-Schrittweite und baut anschließend anhand der Map-ID den Scriptbasiszeiger auf.

Scriptflags verwenden eine Bitbasis bei `$7F:D100`; Flag `n` wird über Byte `n >> 3` und Bit `n & 7` adressiert. Die Text-VM-Funktion für Befehl `$AA` beschreibt laut Kommentar genau `$7F:D100-D103` mit dem Direct-Page-Wert (TDC) und ist damit ein eigener Vier-Byte-Resetpfad. Der Map-Reset `$83:B581` beginnt bei `$7F:D104` und lässt diese ersten vier Bytes direkt unangetastet.

Da die Scriptflagbasis nicht durch die Indexroutine begrenzt wird, würden höhere Flagindizes rechnerisch in `$D104` und darüber liegen, wo der Map-Reset andere Felder und die Value-Variablen beschreibt. Welche IDs die Originalskripte tatsächlich verwenden und ob diese Speicherbereiche bewusst als Union dienen, ist ohne ROM-/Datensatzprüfung offen. Daher ist nur die Adressgrenze bestätigt, nicht die globale/maplokale Semantik aller Flagbereiche.

Die Resetfunktion `$83:B581` selbst schreibt nicht in die im Source benannten Bereiche:

- die ersten vier Script-Flagbytes `$7F:D100-$7F:D103`,
- Eventslot-Pointer ab `$7F:D134`,
- Eventtimer ab `$7F:D18C`,
- Event-Skriptbasis ab `$7F:D194`.

Andere Pfade behandeln Teile davon gezielt:

- `field_session_setup.c` in `PrepareMapDisplay` schreibt den TDC-Wert in alle acht Timerbytes `$7F:D18C-$7F:D193`.
- Im selben Session-Setup schreibt `EnterWorldMap` den TDC-Wert als zwei 16-bit Stores nach `$7F:D100` und `$7F:D102` (vier Bytes insgesamt).
- `text_engine.c`-Opcode `$AA` schreibt ebenfalls die ersten vier Bytes ab `$7F:D100`.
- `field_save_state.c` kopiert genau vier Bytes ab `$7F:D100` zwischen Live-WRAM und dem Field-Save-Puffer. Das belegt, dass diese vier Bytes in diesem Save-State-Transfer mitgeführt werden; es beweist nicht allein den kompletten SRAM-/Spielstand-Speicherzyklus.
- Kein in dieser Recherche gefundener Writer setzt pauschal alle Eventslot-Pointer oder die ganze Scriptbasis zurück. WAIT/END/Eventstart ändern einzelne Timer-/Pointer-Slots im normalen VM-Fluss.

Das heißt: Mapwechsel-Reset, Session-Setup, Textbefehl und Save-State-Transfer sind getrennte Lifecycle-Pfade. Die höhere Flag-ID-Semantik bleibt wegen der adressmäßigen Überschneidung mit weiteren WRAM-Feldern ungeklärt; aus den ersten vier gesicherten Bytes darf nicht auf ein vollständiges Flagschema geschlossen werden.

## Gesicherte Aussage über Resetverhalten

- Beim Mapinstallationspfad ruft der Loader `$83:B581` auf, löscht den beschriebenen Map-Event-WRAM-Bereich und initialisiert anschließend Pending-Objekte.
- `$80:E844` löscht 32 Call-Records und setzt die mapabhängige Eventbasis; das ist ein separater Schritt.
- Der Map-Reset schreibt die ersten vier Script-Flagbytes D100-D103 nicht an. Textopcode $AA kann diese vier Bytes separat beschreiben; Field-Save-Capture/Restore überträgt genau diese vier Bytes zum/vom Field-Save-Puffer.
- Der Session-Setup-Pfad schreibt TDC in alle acht Timerbytes. Das belegt Timer-Reset in diesem Pfad, nicht pauschal bei jedem normalen Kartenwechsel.
- Der mapbezogene Reset-Body allein macht keine Aussage über spätere Änderungen: Eventstart, Timerupdate und Scriptopcodes können nach dem Reset einzelne Slots/Flags verändern.

## Offene Fragen

1. Bedeutung der 48 Bytes bei `$7F:D104` und Grund für die überlappende zweite Variablenlöschung.
2. D-Registerwerte am konkreten Eintritt in Mapreset, Session-Setup und Textopcode-$AA.
3. Welche höheren Scriptflag-IDs die ROM-Skripte verwenden und ob die Adressüberlappung mit Value-Variablen beabsichtigt ist.
4. Vollständiger Lifecycle der Eventslot-Pointer und Timer über normale Mapwechsel, Fade, Reload und Save/Load.
5. Unterschied zwischen normaler Map und Cave-/Ancient-Cave-Installationspfad.
6. Tests mit ROM-/WRAM-Referenzzuständen vor und nach Mapwechsel.

## Cross-check im USA-65816-Listing

Die mitgeklonte `recomp/program/usa.asm` enthält dieselben wesentlichen Instruktionsfolgen wie die C-Rekonstruktion:

- Mapinstall ruft `JSR $B581` auf.
- Der Reset verwendet `LDX #$002F`, `TDC`, `STA $7FD104,X` und dekrementiert bis zum Ende; danach werden die vier 64-Byte-Pointarrays in einem $3F..0-Loop beschrieben und schließlich 32 Variablebytes.
- Session-Setup setzt X auf 7, führt TDC aus und schreibt in `$7FD18C,X` bis X=0.
- Die Field-Save-Transferfolge kopiert genau vier Bytes ab `$7F:D100` zum Save-Puffer beziehungsweise zurück; MVN mit A=`$0003` kopiert 4 Bytes, weil die Länge inklusiv ist.

Das stärkt die Zuordnung zwischen rekonstruierter Routine und Listing-Instruktionen. Das Listing endet bei dargestellten Codebereichen in Bank $8E und enthält keine `org $8F...`-Sektion; insbesondere sind die Einträge der Map-Event-Offset-Tabelle ab `$8F:8000` dort nicht enthalten. Es kann daher Codeabläufe cross-checken, aber keine mapabhängigen Scriptzielbytes liefern. Das Listing ist mitgeklonte Projektartefakt-Analyse, kein neuer ROM-Dump; die fehlende kommerzielle ROM wurde damit nicht ersetzt.

## Quellen

- `recomp/program/usa.asm` (native Listing-Sequenzen für Mapreset, Sessiontimer und Field-Save-Transfer)
- `lib/lufia2-decomp/src/field/field_map_install.c`
- `lib/lufia2-decomp/src/field/field_event_reset.c`
- `lib/lufia2-decomp/src/text/text_engine.c` (Textopcode `$AA`, schreibt `$7F:D100-$7F:D103`)
- `lib/lufia2-decomp/src/field/field_session_setup.c` (Session-Timer-/Flagwrites)
- `lib/lufia2-decomp/src/system/field_save_state.c` (vier Script-Flagbytes im Save-State-Transfer)
- `lib/lufia2-decomp/src/field/field_pending_initialization.c`
- `lib/lufia2-decomp/src/field/field_map_load.c`
- `lib/lufia2-decomp/src/system/wram.h`
