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

Der Reset-Harness prüft den Füllwert direkt: Mit synthetischem D=`$12A5` und M=8 schreibt die Routine `$A5` in alle drei Löschbereiche und erhält `$7F:D100-$7F:D103`. Außerdem prüft er beide Native-Mode-Guards: M=16 oder X=8 liefert die `$83:B581`-Boundary, bevor sich ein geprüftes Byte ändert. Das belegt TDC-Low-Byte-Verhalten und Eintrittsbedingungen der Routine; der tatsächliche D-Wert an den Mapinstall-Aufrufstellen bleibt offen.

Der reguläre Caller ist jetzt enger eingegrenzt: `Lufia2FieldInstallMap` ruft den Reset bei `$83:B572` per simuliertem JSR auf, nachdem `$80:EAE7` Ressourcen installiert hat, einen TDC-basierten Mapattribute-Store ausgeführt hat und M wieder auf 8 gesetzt wurde. `field_map_install.c` und seine gemappten C-Ressourcen-/Dekompressions-/Section-Handler weisen D nicht zu; dieser modellierte Pfad trägt daher das Installer-Eintritts-D unverändert bis zum Reset. Die Session-Root-Bridges `$83:ACB7`, `$83:AD23` und `$83:ACEF` fordern D=0. Ihre Quellpfade enthalten Installer-Aufrufe bei `$83:AD5A`, `$83:B406` und `$83:8551`. D-Erhalt über jedes dazwischenliegende Child und alle Installationsrouten ist jedoch nicht belegt; der native Fallbackpfad ist hier ebenfalls nicht verfolgt. Der tatsächliche Füllwert bleibt daher offen.

Die Brückengrenze präzisiert, was bei einem Nichtnull-D passiert: `Lufia2DecompBridge_83B53B` prüft M/X, Native Mode und Dezimalmodus, aber nicht D, und ruft daher den rekonstruierten `Lufia2FieldInstallMap`-Wrapper auch mit einem Nichtnull-D auf. Der dortige Child-Aufruf `$83:B572 → $83:B581` trifft anschließend auf `Lufia2DecompBridge_83B581`, die D=0 verlangt. Bei D≠0 führt diese Bridge den nativen Fallback ab `$83:B581` aus; die Listingfolge beginnt mit `TDC` und speichert A in `$7F:D104,X`, also den Low-Byte-Wert von D. Bei D=0 übernimmt die rekonstruierte Resetfunktion denselben TDC-Storewert. Damit ist der beobachtete Bridgevertrag für beide Pfade konsistent: Null wird nur bei D=0 geschrieben; ein anderer eingehender D-Wert wird nicht durch die Bridge auf null normalisiert. Das beweist weiterhin nicht, welcher D-Wert jede native Callsite tatsächlich erreicht.

`tools/field_map_install_d_register_test.c` now invokes actual `Lufia2FieldInstallMap` and `Lufia2FieldResetMapEventState` with D=`$0000` and D=`$12A5`. Resource decoder/section services and other install children are controlled; the fixture checks six resource-service calls and 48 bytes at `$7F:D104`, all four 64-byte event-point arrays, the 32-byte value-variable region, return stack, and D preservation. Both cases write D's low byte throughout those reset areas. This exercises the translated C path at both D values, not the host bridge's nonzero-D native fallback; that fallback conclusion remains from the explicit bridge guard and USA listing comparison.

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
- `field_save_state.c` kopiert genau vier Bytes ab `$7F:D100` in den Field-Block des 2-KiB-Save-Arbeitspuffers. Der komplette Spielstandszyklus ist inzwischen zusätzlich bis zum SRAM-Schreiber verfolgt; die genaue Position dieser vier Bytes im 2-KiB-Datensatz ist separat von der gepackten Record-Nutzlast zu betrachten.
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
5. ROM-/WRAM-Vorher-Nachher-Vergleich für normale Mapwechsel und Cave-Übergänge.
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


## Ergänzung: Scriptflags bis zum SRAM-Schreiber

Der zuvor offene Übergang vom Field-Save-Transfer zur persistierten Datei ist durch die Aufrufkette in `system/save.c`, `system/save_state_pack.c`, `system/save_state_restore.c` und `system/field_save_state.c` jetzt auf Source-Ebene nachvollzogen:

1. `Lufia2SaveGameFile` bei `$80:90C9` ruft zuerst `$8E:BA0D` (Capture des Field-Save-Zustands), dann `$85:C954` (Packen des Spielstands) und danach `$80:9184` (Schreiben der gewählten Save-Datei) auf.
2. Capture kopiert `$7F:D100-$7F:D103` in den Field-Save-Arbeitspuffer bei `$7E:3800 + $3B3`; derselbe Transfer nimmt weitere Field- und Actorzustände mit. Die vier Bytes sind damit Bestandteil des 2-KiB-Arbeitspuffers, der für den Datei-Schreibpfad verwendet wird.
3. Das Record-Packing schreibt seine separate Record-Nutzlast ab `$7E:3BC8`, kopiert den dort definierten Field-State-Teil und berechnet einen Record-Checksum über `$0435` Bytes. Das ist nicht dasselbe wie die Lage der vier Scriptflagbytes im vorangestellten Bereich des 2-KiB-Puffers.
4. `Lufia2WriteGameFile` löst den Datei-SRAM-Zeiger in Bank `$70` auf, streamt den 2-KiB-Puffer byteweise durch den Verschlüsselungspfad und schreibt anschließend den Datei-Checksum und den Header-Nibble. Der separate Save-File-Checksum und Record-Checksum dürfen nicht verwechselt werden.
5. Beim Laden führt `Lufia2LoadGameFile` den Gegenpfad aus: Datei lesen/entschlüsseln, Field-Save-Zustand restaurieren (`$8E:B993`) und danach den gepackten Zustand entpacken. `RestoreSavedFieldState` kopiert die vier Bytes zurück nach `$7F:D100-$7F:D103`.

**Status der Aussage:** Die Kette von den vier Live-Flagbytes über den Save-Arbeitspuffer zum originalen SRAM-Dateischreiber und zurück ist durch die rekonstruierten Source-Routinen und Call-Sites belegt. Sie wurde nicht mit einer vorhandenen Original-ROM oder einem echten Save-Datensatz zur Laufzeit gegengeprüft. Der Host-Batterie-SRAM-/Savestate-Layer bleibt eine eigene Portschicht und ist nicht Teil dieser Aussage.

**Quellen für die Ergänzung:**

- `lib/lufia2-decomp/src/system/save.c` (`Lufia2SaveGameFile`, `Lufia2LoadGameFile`, `Lufia2WriteGameFile`, `Lufia2ReadGameFile`)
- `lib/lufia2-decomp/src/system/save_state_pack.c` (`Lufia2SavePackState`, Checksum-Umfang)
- `lib/lufia2-decomp/src/system/save_state_restore.c` (Record-Restore und Field-State-Restore)
- `lib/lufia2-decomp/src/system/field_save_state.c` (Offset `$3B3` und D100-D103)


## Sessionpfade für Script- und Scene-Basen

Die Feldsession-Aufrufer zeigen, wann die mapabhängigen Pointer frisch gesetzt werden:

- `Lufia2FieldResumeSessionSetup` ruft in Reihenfolge `$80:E844` (`Lufia2FieldInitializeMapEvents`), `$83:B5AD` (`Lufia2FieldSelectSceneRecordBase`), `$83:B5D3` (`Lufia2FieldLoadMapHeader`), danach Actor-Installations-/Folgepfade auf. Im Event-Setup wird der 32×4-Byte-Call-Record-Bereich beschrieben; die Scriptbasis und `$7F:D1A0` werden aus der aktuellen Map-ID neu berechnet. Die Recordstores benutzen TDC als Füllwert, daher wird hier kein Nullwert behauptet, solange der D-Register-Callkontext nicht belegt ist.
- `LoadSessionMap` ruft in einem anderen beobachteten Ablauf zunächst Transition-/Actor-Pfade, dann `$80:E844`, `$83:B5AD` und `$83:B5D3` auf. Die Reihenfolge ist also abhängig vom Sessionpfad und nicht als ein universelles lineares Resetrezept zu verallgemeinern.
- `Lufia2FieldSelectSceneRecordBase` überschreibt `WRAM_SCENE_RECORD_BASE` (`$7E:099E`) und `WRAM_SCENE_RECORD_BANK` (`$7E:09A0`) aus einer `mapID*8`-Tabelle. In dieser Routine ist kein explizites Clear von `WRAM_SCENE_SCRIPT_BANK` oder `WRAM_SCENE_CURSOR_STATE` enthalten; spätere Scene-Record-Leser laden die Recordbank und setzen ihren Suchcursor selbst.

Damit ist belegt, dass die mapabhängigen Script-/Scene-Basen in den genannten Sessionpfaden neu bestimmt werden. Ein pauschaler Reset aller Text-/Scene-Zustandsfelder folgt daraus nicht: andere Zustände sind in separaten Text- und Scene-Bootstraproutinen zu prüfen.

**Quellen:** `field_session_setup.c` (`Lufia2FieldResumeSessionSetup`, `LoadSessionMap`), `field_map_load.c` (`Lufia2FieldInitializeMapEvents`), `field_bootstrap.c` (`Lufia2FieldSelectSceneRecordBase`), `field_scene_records.c` (`Lufia2SceneScriptFindRecord`).


## Normaler Mapinstallationspfad gegenüber Ancient Cave

Die Session- und Generatorquellen erlauben jetzt einen engeren Vergleich, aber noch keinen Laufzeitvergleich mit einer Retail-ROM:

- Reguläres `Lufia2FieldInstallMap` lädt bei gesetztem Map-Loaded-Bit `$80:EAE7`, installiert das Attributgrid und ruft danach ausdrücklich `$83:B581` (`Lufia2FieldResetMapEventState`) auf. Anschließend folgen Pending-Objekte und zwei Actor-/Mapdienste.
- `LoadSessionMap` ruft `$83:9E31` (`Lufia2AncientCaveGenerateFloor`) nur im sichtbaren Spezialzweig auf: Zielmap `$F0`, Quellmap ungleich null und Cave-Floor-Zähler `$7FE696` gleich null. Danach laufen unter anderem `$83:AC7A`, `$83:AB61`, `$80:E844`, `$83:B5AD` und `$83:B5D3`.
- Der Cave-Generator baut Raum-/Tile-/Objekt- und Sectiondaten in seinem eigenen `Lufia2CaveBuildFloor`-Pfad. `CaveTileMapBase` verwendet dabei die gemeinsamen Section-Helfer `Lufia2FieldReadSections`, `Lufia2FieldDecompressMapData`, `Lufia2FieldSectionSize` und `Lufia2FieldPackSectionAttributes`.
- In den genannten `LoadSessionMap`- und `Lufia2CaveBuildFloor`-Sequenzen ist kein direkter Aufruf von `$83:B53B` (`Lufia2FieldInstallMap`) oder `$83:B581` sichtbar. Die Session ruft aber `$80:E844` auf, das Call-Records und die mapbezogene Eventbasis initialisiert. Das ist ein belegter gemeinsamer Event-Setup-Schritt und nicht gleichbedeutend mit dem vollständigen Map-Eventreset.

**Einordnung:** Der normale Installationspfad enthält den expliziten B581-Reset. Im untersuchten Ancient-Cave-Sessionpfad wird der Floor generiert, danach werden gemeinsame Event-/Scene-Basen vorbereitet; ein B581-Aufruf ist dort nicht Teil der sichtbaren direkten Sequenz. Daraus folgt keine Aussage über jeden Cave-Eintritt, jeden späteren Unterpfad oder das finale WRAM-Ergebnis: dazu fehlen eine vollständige dynamische Callspur und Retail-ROM-/WRAM-Referenzzustände. B581 bleibt deshalb als expliziter Resetunterschied belegt, während die tatsächliche Cave-Resetwirkung außerhalb der dokumentierten Stores offen bleibt.

**Quellen:** `lib/lufia2-decomp/src/field/field_map_install.c` (`Lufia2FieldInstallMap`), `field_session_setup.c` (`LoadSessionMap`), `lib/lufia2-decomp/src/cave/ancient_cave.c` (`Lufia2CaveBuildFloor`, `CaveTileMapBase`), sowie `src/decomp_bridge/actor_bridge.c`-Bridges für `$83:9E31`, `$83:B53B`, `$83:B581`.


## Scene-Bootstrap-Reset ist feldbegrenzt

`scene_bootstrap.c` zeigt weitere konkrete Resetmengen, die neben dem Map-Eventreset laufen:

- `Lufia2SceneResetTextState` setzt `WRAM_BATTLE_DISPLAY_MODE`, `WRAM_SCENE_TEXT_AUXILIARY` und `WRAM_TEXT_STATE` auf null.
- `SceneBootstrapClearText` setzt `WRAM_TEXT_STATE` und `WRAM_SCENE_TEXT_CONTROL` auf null.
- Initial-, Transition- und Resume-Szenen gehen über Saved-Recordcodes A=`0/1/2` und X=`2` in den gemeinsamen Scene-Finder/Textengine-Pfad. `SceneRunStartRecord` ruft Text nur aus, wenn der Finder nicht `$FFFF` liefert.
- `Lufia2SceneRunMapText` liest mapID-indexierte Startpointer aus dem zweiten Offset-/Bankpaar `$87:8013 + 8*mapID` / `$87:8015 + 8*mapID` (relativ zur deklarierten Tabellenbasis `$87:8010`). Es speichert den Textpointer, überschreibt `WRAM_SCENE_RECORD_BASE` temporär mit `$8000`, führt die Textengine aus und stellt die vorherige Basis wieder her.

Diese Resetlisten sind enger als „gesamter Dialogzustand“: `WRAM_SCENE_SCRIPT_BANK`, Cursor, Returnpointer, Choicezustand und alle Scene-Actor-Daten müssen separat nach ihren jeweiligen Init-/Use-Sites geprüft werden. Der Source belegt nur die oben genannten Stores.
