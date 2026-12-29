# Map-/Eventindex: Loader und map-spezifische Objektbedingungen

Stand: 2026-12-29. Dieser Bericht folgt ausschließlich dem gepinnten portablen Quellstand. Er wertet keine Tabellenpayload der ROM aus.

## Belegter Quellpfad

### Kartenheader

Lufia2FieldLoadMapHeader liest das Map-Flagbit 0. Ist es aus, wird die Map-ID mit 3 multipliziert und damit aus der Tabelle ab $CF:FCBC die 16-Bit-Adresse sowie aus $CF:FCBE das zugehörige Bankbyte geladen. Das ist ein 3-Byte-Eintrag pro Map-ID. Die Adresse/Bank werden als Pointer für den Headerloader weitergegeben. Ist Flagbit 0 gesetzt, wird diese Tabelle umgangen: Adresse und Bank kommen aus dem Cave-Headerpointer in WRAM. Der Quellpfad belegt damit einen separaten Headerpfad für diesen Kartenmodus; die konkrete Laufzeitbelegung des Flags ist hier nicht unabhängig verifiziert.

Nach dem Headerload werden Headerrecords am Arbeitsbereich $7E:F000 in 10-Byte-Schritten abgegangen. Byte 7 und 8 jedes Records werden in Maprecord-WRAM publiziert. Das Ende wird erkannt, wenn das erste Recordbyte $FF ist. Anschließend initialisiert der Pfad die Map-Eventbasis, ruft weitere Object-/Field-Initialisierung auf und startet den Eventtimer-Caller.

### Eventscriptbasis pro Map

Lufia2FieldInitializeMapEvents löscht zuerst den Event-Call-Recordbereich. Für die Map-ID m liest es danach:

- einen 16-Bit-Wert bei $91:B8B5 + 2*m und schreibt ihn nach $7F:D1A0;
- einen 16-Bit-Offset bei $8F:8000 + 3*m;
- das Bankbyte aus $8F:8002 + 3*m.

Wenn der Offset nicht $FFFF ist, wird $8000 zum Offset addiert und $8F zum Bankbyte addiert. Das resultierende 24-Bit-Skriptbasisfeld wird in WRAM abgelegt. Bei Offset $FFFF wird $FFFF als Basiswort und $FF als Basisbank abgelegt. Die Eventreader-/VM-Schicht setzt Skriptzeiger relativ zu dieser Basis; bei Y-Unterlauf kann sie zur Folgebank weiterschalten. Aus der Sentinelbehandlung allein folgt nicht, dass alle VM-Aufrufpfade für scriptlose Maps unerreichbar sind.

### Korrektur: $91:B8B5 ist die Map-Objektbedingungsliste

Der 16-Bit-Wert aus $91:B8B5 + 2*m ist kein direktes Skriptparameterwort. $7F:D1A0 ist in wram.h als WRAM_FIELD_OBJECT_CONDITION_LIST_OFFSET benannt. Die Aufrufer setzen Datenbank $91 und laden diesen Offset nach Y. Ab dort lesen sie die map-spezifische Liste bei Bank $91, Adresse Offset + Y.

Die Liste besteht laut Leserpfaden aus 3-Byte-Einträgen und endet beim Byte $FF. Das erste Byte wird für Objekt-ID-Vergleiche mit $1F maskiert. Der Reward-Sammelpfad überspringt Einträge mit gesetztem Bit 5. Bit 6 wird zusammen mit Byte 2 zu (Byte0.bit6 ? $0100 : 0) | Byte2 zusammengesetzt; der Rewardpfad übernimmt das 16-Bit-Ergebnis in REWARD_VALUE. Es ist eine 9-Bit-Itemrecord-ID: Der reguläre Itempfad schreibt Lowbyte und Highbyte&1 in WRAM_ITEM_RECORD_ID, und die Inventarlogik vergleicht Itemrecords mit Maske $01FF. Byte 2 sind somit die unteren 8 ID-Bits und Byte-0-Bit 6 ist ID-Bit 8. Das negative Highbyte ist im separaten Rewardbeschreiber der Spellrecordpfad, für den aus diesem Record gebildeten Wert aber nicht gesetzt. Bit 7 ist das Erweiterungsbit für den Conditionbitindex. Das zweite Byte wird durch den gemeinsamen Bit-Helfer in Bitmaske = 1 << (Byte1 & 7) und Byteindex = Byte1 >> 3 zerlegt; bei gesetztem Erweiterungsbit kommen 32 zum Byteindex hinzu. Der abschließende Test nutzt diese Bitmaske gegen das Byte $7E:093B + Byteindex. Der Bereich umfasst 64 Bytes, wird beim Scene-Reset genullt und ist im Rewardcode als CHOICE_FLAGS bekannt: Der Sammelpfad prüft die Bits und übernimmt bei gesetztem Bit den zweiten Listeneintrag in die Kandidatenwerte; spätere Auswahl markiert einen Wert und löscht das passende CHOICE_FLAGS-Bit. Der 9-Bit-Wert ist bis zur Itemrecord-ID und Inventarübergabe zurückverfolgt:

- Karteninitialisierung prüft jeden Eintrag über die Objektbedingungsresolver und richtet bei erfüllter Bedingung das ausgewählte Objekt ein.
- Bedingte Eventobjektregionen suchen in derselben Liste nach der vom Script gelesenen ID. Kein Treffer führt in den „missing object“-Meldungspfad; Treffer lädt Objektaktions-/Regionsheader und aktualisiert die Region.
- Der Rewardpfad prüft ebenfalls die Objekt-ID gegen dieselbe Liste.
- Gruppenobjektzählung indiziert dieselbe Tabelle über Map-IDs und gruppiert Maps zusätzlich über $94:C998.

### Rewardkandidaten, Kartenobjekte und Events

Der Code verbindet die gemeinsame Mapconditionliste an drei Stellen:

1. **Rewardkandidaten sammeln.** GatherCollectedChoices durchläuft eine Wortzeigerfolge ab $91:B8B5 + X (X beginnt bei 2) bis zum $FFFF-Sentinel bzw. zur Schleifengrenze $1E2. Jeder geladene Offset zeigt auf eine Liste von 3-Byte-Records in derselben Bank. Records mit Byte0-Bit5 werden im Sammelpfad übersprungen. Für die übrigen berechnet der Conditionresolver aus Byte0-Bit7 und Byte1 den CHOICE_FLAGS-Bitort; wenn das Bit gesetzt ist, wird Byte1 in CHOICE_VALUES übernommen. Der Auswahlpfad markiert den gewählten Kandidaten mit $8000 und löscht das passende CHOICE_FLAGS-Bit.
2. **Reward auf Kartenobjekt.** Lufia2FieldTryObjectReward liest den aktuellen Objektrecord bei $7E:F000, sucht dessen Objekt-ID in der aktuellen Mapconditionliste (Byte0 & $1F) und bricht ohne Treffer ab. Bei Treffer prüft ApplyConditionReward das zugehörige CHOICE_FLAGS-Bit; wenn es bereits gesetzt ist, kehrt der Pfad früh zurück. Sonst wird Byte2 plus Byte0-Bit6 als 9-Bit-Item-ID benutzt. Falls der Conditionwert in der gewählten Kandidatenliste vorkommt, schreibt der Code anstelle des direkten Lookupwerts $2B in REWARD_VALUE; die vollständige Bedeutung dieses Ersatzpfads ist aus diesem lokalen Ausschnitt noch offen.
3. **Eventregion für bedingtes Objekt.** Eventopcode $D5 nimmt eine Objekt-ID aus dem Script, sucht dieselbe Mapconditionliste und meldet „missing object“, falls die ID fehlt. Bei Treffer lädt er Aktions-/Regionsheader, wertet dasselbe Conditionbit aus und wählt aus dem Kartenobjektrecord eine der beiden Koordinaten-/Größenvarianten (Offset +2 oder +6), bevor er die Eventregion aktualisiert.

Davon getrennt sind Eventopcodes $05/$04/$70: Ihr Decoder behandelt einen platzierten Objekttyp n+$10 und prüft Position, Box oder Boxliste. Das ist ein weiterer Objekt-/Eventconditionpfad; der Quellcode verbindet ihn nicht direkt mit dem 3-Byte-Mapconditionrecord.

**Beleggrenze:** Diese Verdrahtung ist quellseitig bestätigt. Ohne Tabellen- und Scriptpayload bleiben konkrete Map-IDs, Objekt-IDs, Byte1-Kandidaten, Flagzustände, der reale Ersatzreward und die tatsächliche Karten-/Eventreihenfolge offen.

Damit sind Objekt-ID, Reward-Sammelfilter (Bit 5), 9-Bit-Itemrecord-ID aus Bit 6 und Byte 2, Erweiterungsbit und Bitindexabbildung des zweiten Bytes quellseitig erklärt. Offen bleiben Bitbelegung 0-4 abseits der ID, konkrete IDs pro Ort und Datenpayload.

### Conditionbit-Lebenszyklus im Map-/Scene-Reset

- Im Pfad von FieldInstallMap, wenn Map-Flagbit 0 die Ressourceninstallation freigibt, ist die Reihenfolge innerhalb dieses Helpers: Mapressourcen laden; Attributbereich vorbereiten; FieldResetMapEventState aufrufen; danach 80:EA5B; FieldApplyObjectConditions ($83:86EA); SavedObjectControls ($83:8728). Die Liste wird also im Installer nach dessen selektivem Eventreset ausgewertet.
- FieldResetMapEventState löscht 48 Bytes ab $7F:D104, vier 64-Byte-Pointarrays und 32 Bytes ab $7F:D114. In dieser Routine gibt es keinen Schreibzugriff auf $7E:093B.
- FieldResetSavedScene ruft SceneClearActorState auf; diese Routine setzt die 64 Bytes $7E:093B-$7E:097A auf 0. Das ist der belegte Clearpfad für das CHOICE_FLAGS-Aliasfeld. Obwohl der Saveblock ab `$7E:077E` als `WRAM_EVENT_FLAGS` benannt ist, adressieren die regulären Eventflagpfade den CHOICE_FLAGS-Bereich nicht: Ein 8-Bit-Flagindex wird zu Byteindex `flag >> 3`, also höchstens 31; das ergibt `$7E:077E-$7E:079D`. Textflag-Opcode und Systemflag-Tester nutzen diese Abbildung. Die Diagnostics-Ansicht verwendet ebenfalls einen 8-Bit-Index mit derselben Bit-/Bytezerlegung. Der Ancient-Cave-Carrypfad erzeugt seine Eventflagnummern aus `$C8` plus einem begrenzten Tabellenindex, also ebenfalls innerhalb der ersten 32 Flagbytes. CHOICE_FLAGS bei `$7E:093B-$7E:097A` ist damit eine separate, explizit angesprochene Ablage innerhalb des größeren Save-Snapshotblocks. Der direkte Producer im portablen Quellcode ist `ApplyConditionReward`: nach Conditionbitprüfung und Rewardwertauflösung prüft der Pfad `REWARD_REMAINING`; im Nullzweig berechnet er das Conditionbit erneut und ORt es in `$7E:093B + Byteindex`, bevor er den Reward-Transfer-Child aufruft. Damit ist der Setzpfad an die Conditionreward-Verarbeitung gebunden. Ob jedes gesetzte Bit einen tatsächlich gewährten Gegenstand oder einen konkreten Original-Rewardzustand bedeutet, hängt von den nachfolgenden Childroutinen und Datenrecords ab und ist hier nicht weiter verallgemeinert.
- Daraus folgt nur: Map-Eventreset selbst löscht CHOICE_FLAGS nicht; Saved-Scene-Reset tut es. Session-Setup ruft den Saved-Scene-Reset sowohl über den ResetScene-Wrapper als auch in der Destinationauswahl direkt auf. FieldReloadMap beginnt mit einem Display-/Reload-Reset und ruft FieldRestore sowie LoadMapHeader auf, aber keinen ResetScene-Wrapper. Das beschreibt die direkten Childsequenzen dieser Helfer; Childroutinen können weitere Zustände ändern, daher ist daraus keine vollständige Persistenzaussage für jeden Übergang abgeleitet. Save-Restore ist inzwischen quellseitig nachverfolgt: `Lufia2CaptureFieldSaveState` und `Lufia2RestoreSavedFieldState` kopieren denselben 0x22C-Byte-Block von `$7E:077E` bis einschließlich `$7E:09A9` in den Savebuffer ab `$7E:3812` und zurück. `$7E:093B` liegt bei Offset `$01BD` innerhalb dieses Blocks; sein Snapshotbyte liegt bei `$7E:39CF`. Damit werden die 64 CHOICE_FLAGS-Bytes `$7E:093B-$7E:097A` durch Capture/Restore mitgeführt (Snapshotbereich `$7E:39CF-$7E:3A0E`). Der Save-/Load-Caller ruft Capture vor Record-/Slot-Schreiben und Restore nach dem Slotlesen auf. Das belegt ihre Mitnahme im Savebuffer und beim Laden; es belegt nicht, wann ein anderes Session-/Scene-Reset den Zustand davor oder danach löscht.



### Reset-Callerpräzisierung: Scene-Clear und FieldRestore getrennt

- `$83:ADDF` ist im Funktionsindex `Lufia2FieldResetSavedScene`. Der Wrapper `$83:ADCA` ruft ihn an Callsite `$83:ADD6` auf und danach `$83:A686`; in diesem Wrapper liegt zwischen diesen beiden Calls keine zusätzliche Verzweigung. Der direkte Destinationpfad `$83:AD7A` ruft ebenfalls `$83:ADDF`, danach `$83:A686`, und prüft dann `$7E:0B51` mit Maske `$02` (Bit 1) zur Wahl seiner Mapdestination.
- `$83:B062` ist dagegen `Lufia2FieldRestore`. Der Map-Reload ruft es als erstes Reloadkind bei `$83:8637` auf; weitere Calls stehen in Session-Setup bei `$83:ACF9` und `$83:B220`. Diese Adresse darf nicht als Scene-Clear verbucht werden.
- Der geprüfte `FieldRestore` setzt Präsentations-/PPU-Zustand zurück und überträgt Arbeitsbuffer nach Bank `$A6`; die direkte Routine referenziert `$7E:093B-$7E:097A` nicht. Der Befund gilt für diesen Helper und seine expliziten Transferziele. Er ersetzt keine Analyse sämtlicher Childroutinen.
- Damit bleibt die enge Aussage: der Map-Reload-Wrapper führt den eigenen Display-Restore und den Map-Eventreset aus, aber ruft in seiner direkten Childsequenz nicht `$83:ADDF` auf. Die Session-/Destinationpfade rufen `$83:ADDF` explizit auf; dort wird der 64-Byte-Bereich gelöscht. Das sagt noch nicht, welche übergeordneten Spielsituationen jeweils in diese Pfade gelangen.

Quellen: `src/field/field_scene_reset.c` (ResetSavedScene/ResetScene), `src/field/field_reload.c` (Reload-Childliste), `src/field/field_restore.c` (FieldRestore), `src/field/field_session_setup.c` (Session-/Destination-Callsites), `docs/FUNCTION_INDEX.md`.


### Session-Entry-Reset-Kaskade und Branchgrenzen

`Lufia2FieldBeginSessionSetup` (`$83:ACB7`) ruft zunächst bei `$83:ACC3` den ResetScene-Wrapper `$83:ADCA` auf. Danach prüft es Direct-Page-Byte `$47`, Bit 7:

- **Bit 7 klar:** Der Helper setzt Ziel-/Mapfelder auf Map-ID 2 und geht direkt in `PrepareSessionMap`.
- **Maske `$80` gesetzt (Bit 7):** Er geht nach `RunSessionSelection`. Dieser Pfad ruft bei `$83:ACF5` erneut `$83:ADCA` auf, danach `$83:B062` (`FieldRestore`). Anschließend prüft er `$7E:0B51` mit Maske `$80` (Bit 7). Bei gesetztem Bit kehrt er über `ResumeSessionSetup` zurück; bei gelöschtem Bit läuft `SelectSessionDestination` (`$83:AD7A`), das `$83:ADDF` direkt aufruft und danach `$83:A686`.

Da `$83:ADCA` intern `$83:ADDF` aufruft, enthält der zweite Branch bei normaler Rückkehr mindestens zwei Scene-Clear-Aufrufe und im `0B51 & $80 = 0`-Zielwahlzweig zusätzlich einen dritten. Im `DP:$47.bit7=0`-Zweig ist in diesem untersuchten Pfad nur der erste Wrapper-Aufruf belegt. Die Bitfelder sind in diesem Ausschnitt nicht fachlich benannt; deshalb wird hier nur die Kontrollflussfolge festgehalten und keine Bedeutung wie New Game/Continue behauptet.

Quellen: `src/field/field_session_setup.c` (`Lufia2FieldBeginSessionSetup`, `RunSessionSelection`, `SelectSessionDestination`), `src/field/field_scene_reset.c` (`Lufia2FieldResetScene`, `Lufia2FieldResetSavedScene`), `docs/FUNCTION_INDEX.md`.


### Eingänge in den Session-Resetpfad

Der separate Einstieg `$83:ACEF` ist `Lufia2FieldSelectSessionSetup` und springt direkt nach `RunSessionSelection`; er umgeht den DP-`$47`-Test im `$83:ACB7`-Einstieg. Im geprüften Quellstand geben folgende Pfade an `$83:ACEF` ab:

- Text-Systemkommando `RESTART_FIELD`: stellt Stack `$1FFF` und Programmbank `$83` her.
- FieldMenuRequest-Rückkehr: stellt ebenfalls den Stack um und gibt an `$83:ACEF` ab.
- BattleReturn bei Battle-Resultat `1`, außer wenn Map-ID `$F0` oder `$F1`: setzt den Stack und gibt an `$83:ACEF` ab.
- World-Encounter bei Ergebnis `1`: setzt Stack und Programmbank und gibt an `$83:ACEF` ab.

Diese Callers teilen sich den technischen Sessionauswahleinstieg, aber der Codeausschnitt weist ihnen keine einheitliche fachliche Ursache oder denselben späteren Zustand zu. Direct-Page-Adresse `$47` ist außerdem in anderen Modulen als jeweiliges Eingabe-/Scratchbyte benannt (u. a. World-Input, Battle-Held-Input und Menu-Auswahl). Ihr Session-Setup-Name ist lokal; aus der Adresse allein folgt kein globales Saveflag.

Quellen: `src/field/field_session_setup.c`, `src/text/text_system_commands.c`, `src/field/field_update.c`, `src/field/field_battle_transition.c`, `src/world/world_scene.c`, `docs/FUNCTION_INDEX.md`.


### Unterschiedliche Übergabedaten der Rückkehr-Caller

Die Quellcaller unterscheiden sich vor dem gemeinsamen Einstieg `$83:ACEF`:

- **Textkommando `RESTART_FIELD`:** setzt Stack auf `$1FFF`, Programmbank auf `$83`, übergibt dann an `$83:ACEF`. Im Kommando selbst ist kein Map-/Battle-Resultat-Gate.
- **Menü-Rückkehr:** `Lufia2FieldMenuRequestWithServices` übergibt nach Menüaufruf und Wiederherstellung des Stackwerts `$1FFF` an `$83:ACEF`.
- **Kampfrückkehr:** erst nach Warten auf leeren Field-Uploadzähler, Audio-/Übergangs-Children und Lesen von `WRAM_FIELD_BATTLE_RESULT`. Nur Wert `1` wählt den Sonderzweig; auf Maps `$F0/$F1` wird ein anderer Child (`$84:8B9C`) gerufen. Auf anderen Map-IDs wird der Stack auf `$1FFF` gesetzt und `$83:ACEF` erreicht. Andere Resultatwerte laufen in den Fade-/Map-Reentry-Pfad.
- **Weltkartenbegegnung:** `WORLD_ENCOUNTER_RESULT == 1` setzt Stack `$1FFF`, Programmbank `$83` und springt zu `$83:ACEF`; andere Werte stellen gesicherte Positionen wieder her.

Die Nummer `1` in Battle- und World-Resultatfeldern ist nur als jeweilige Vergleichskonstante bestätigt. Eine gemeinsame fachliche Bedeutung ist aus diesen Aufrufern nicht belegt.

Quellen: `src/field/field_update.c` (FieldMenuRequest), `src/field/field_battle_transition.c` (BattleReturn), `src/world/world_scene.c` (RunWorldEncounter), `src/text/text_system_commands.c` (`RESTART_FIELD`), `src/field/field_session_setup.c` (`Lufia2FieldSelectSessionSetup`).


### ResumeSessionSetup: belegte Map-Reentry-Reihenfolge

Wenn `$7E:0B51 & $80` im `RunSessionSelection` gesetzt ist, geht der Code an `$83:AD23` (`Lufia2FieldResumeSessionSetup`). Der Helper setzt zunächst `$05C0`, `$05C1`, `$7F:D0BF`, `$7F:D0FE` und `$7F:E75A` auf die aktuellen Marker-/Direct-Page-Werte. Danach folgen diese direkten Calls:

1. `$80:E844` — `FieldInitializeMapEvents`
2. `$83:B5AD` — `FieldSelectSceneRecordBase`
3. `$83:B5D3` — `FieldLoadMapHeader`
4. `$83:AB61` — `SpriteResetAllocations`
5. `$83:A82E` — `ActorRebuildSceneState`
6. Reloadbyte `$05B3` wird mit `A=$10` getestet; Child `$80:BEAF` ist `SceneRunMapText`.
7. Derselbe `A=$10`-Test erfolgt vor `$83:B53B` (`FieldInstallMap`).
8. `$80:F821` (`FieldTraceCellEdges`), `$80:93FE` (Scene-Song-Pfad), Scroll-Speed-Bytes nullen, `$83:85DC` (`FieldReloadMap`) und `$83:AFCD` (`FieldFadeIn`).
9. Der Helper übergibt anschließend an `$83:8000` (`FieldRunLoop`).

Das bestätigt den Reentry-Ablauf in Quellreihenfolge. Der Ausschnitt nennt keine fachliche Bedeutung für Reloadbyte-Bit `$10`; daher wird es nicht „Maptext laden“, „neue Map“ oder einem Save-/Continue-Modus gleichgesetzt. Die direkte Callfolge enthält keinen `$83:ADDF`-Scene-Clear. Die Map-Reloadroutine enthält ebenfalls keinen direkten Call auf `$83:ADDF`; indirekte Zustandsänderungen ihrer Kinder werden nicht pauschal ausgeschlossen.

Quellen: `src/field/field_session_setup.c`, `src/field/field_map_load.c`, `src/field/field_map_install.c`, `src/field/field_reload.c`, `src/field/scene_bootstrap.c`, `src/field/field_cell_edges.c`, `src/actor/actor_scene_rebuild.c`, `src/actor/sprite_reset.c`, `docs/FUNCTION_INDEX.md`.


### Map-ID-Feld, Headerwahl und erster Event-/Objektaufbau

Die Feldadressen sind getrennt zu lesen: `$05AC` ist `WRAM_FIELD_MAP_ID`, `$05AE` ist `WRAM_FIELD_DESTINATION_MAP`. Die Tabellenwahl in `FieldLoadMapHeader` indiziert ausdrücklich mit `$05AC`; `SessionDestination` schreibt seine Mapkonstante ebenfalls direkt nach `$05AC` und setzt `$05B3` (Reloadbyte) auf `1`. Aus einem Wert in `$05AE` allein folgt daher nicht, dass der Headerloader ihn bereits als aktuelle Map-ID verwendet.

`WRAM_FIELD_MAP_FLAGS.bit0` steuert zwei passende Modusentscheidungen:

- In `FieldLoadMapHeader`: Bit klar → Map-ID × 3 indexiert die normale Headerpointertabelle `$CF:FCBC`; Bit gesetzt → Pointer/Bank kommen aus dem Cave-Header-WRAM. Der gesetzte Zweig ruft zusätzlich `$8E:B847` (`CaveBuildMapHeader`) auf.
- In `FieldInstallMap`: Bit klar → normaler Mapressourcen-/Attributpfad; Bit gesetzt → dieser reguläre Installationsblock wird übersprungen.

Nach Pointerwahl/Parsing publiziert `FieldLoadMapHeader` Byte 7 und 8 der 10-Byte-Headerrecords. Anschließend initialisiert es Map-Eventbasis und Callrecords (`$80:E844`), ruft `FieldStartEvent` (`$80:E722`) mit X=0 und Y=`$001E`, dann `FieldEventTimerTick` (`$80:CBAE`). Diese Aufrufreihenfolge ist bestätigt; die konkrete Event-/Scriptbedeutung dieser Registerwerte benötigt den zugehörigen Datenblock.

Im normalen `FieldInstallMap`-Zweig folgen auf Ressourcenload und Attributgridkopie: Map-Event-State-Reset (`$83:B581`), Pending-Object-Initialisierung (`$80:EA5B`), Map-Objektbedingungen (`$83:86EA`) und gespeicherte Object Controls (`$83:8728`). Damit ist der erste direkte Objektaufbaupfad nach der Header/Eventinitialisierung verbunden. Karten-/Eventpayload und die tatsächlich sichtbaren Objekte bleiben datenabhängig.

Quellen: `src/field/field_session_setup.c` (`SessionDestination`), `field_map_load.c`, `field_map_install.c`, `field_event_script.c`, `field_pending_initialization.c`, `system/wram.h`, `docs/FUNCTION_INDEX.md`.


### Mapresource-Selector und Sectionlayout

Im normalen Resourcezweig nimmt `FieldLoadMapResources` die aktuelle Map-ID als 8-Bit-Eingabe und legt sie mit Null-Highbyte im Direct Page ab. Nach dem Zurücksetzen der Section-Slots wird der erste Resource-Selector mit 16-Bit-Arithmetik als `2 * MapID + $003F` gebildet und an `$80:8E9D` (`DecompressResource`) übergeben; Ziel ist Bank `$7F`, Offset 0.

Ein optionaler weiterer Selector folgt nur dann, wenn der Byteeintrag `$CF:F90E + MapID` ungleich null ist und die unteren vier Bits des 16-Bit-Werts bei `$CF:F9FE + 2*MapID` ungleich null sind. Der Code addiert `$0162` zu diesem Wort, setzt als Ziel den Direct-Page-Second-Section-Offset (zuvor auf 0 gesetzt), Bank `$7F`, und ruft erneut den Resource-Decompressor auf. Danach läuft die Section-Record-Ladung. Ein abschließender Selector wird als Byte bei `$CF:F72E + MapID` plus `$0130` erzeugt und an `$80:EC98` (`FieldDecompressMapData`) übergeben. Die konkreten Tablebytes und daraus resultierenden IDs sind ohne Payload nicht bestimmbar.

Die aus dem geladenen Stream gelesene Sectionliste beginnt mit einem Countbyte; nach einem sechsbyteigen Listenpräfix folgen Einträge. Jeder Eintrag enthält ein 16-Bit-Sectionwort, Widthbyte, Heightbyte und danach pro Zelle zwei Bytes. Der nächste Eintrag wird mit `4 + 2*(Width*Height)` Bytes Abstand adressiert. Width und Height werden in 16-Bit-Layerfeldern gespeichert; der Quellpfad belegt dabei die 8-Bit-Datenbreite der beiden Inputwerte.

Für die gewählte Layersektion multipliziert der Code Width × Height, rundet die Zellenzahl auf eine ganze Vierergruppe auf und packt je vier Zellen in ein Byte. Aus Byte 1 jeder Zweibytezelle werden nur Bits `$30` übernommen; die vier Zwei-Bit-Werte werden als Byte in `$7F:C000` abgelegt. Abschnittsbreite/-höhe werden separat in `WRAM_FIELD_SECTION_WIDTH/HEIGHT` publiziert. Das beschreibt den Codepfad und das Datenlayout; die Bedeutung einzelner Attributcodes und echte Sectionwerte bleiben an die Map-Payload gebunden.

Quellen: `src/field/field_map_install.c`, `src/field/field_section_entries.c`, `src/field/field_sections.c`, `src/field/field_attributes.c`, `src/system/wram.h`, `docs/FUNCTION_INDEX.md`.


### Section-Slots zur aktiven Layerauswahl verbunden

`FieldLoadSectionRecords` legt pro Section parallele Records in Bank `$7F` ab: Recordpointer ab `$D000`, Cellbasepointer ab `$D008`, Width ab `$D010`, Height ab `$D018` und Sectionwort ab `$D020`. Der Slotfortschritt in `$7F:D038` wird pro Section um zwei Bytes erhöht. Width/Height kommen als je ein Inputbyte aus dem Stream; die Tabellenfelder werden als 16-Bit-Slots adressiert.

`WRAM_FIELD_LAYER_TABLE_OFFSET` bei `$05AA` wird in den Layer-/Attributroutinen direkt als Byteoffset in diesen parallelen Arrays verwendet. `FieldResetPresentationState` setzt `$05AA=$02` und `$05AB=0`, was rechnerisch Slotindex 1 auswählt (`2*1`). `FieldBuildPackedAttributes` und `FieldPublishSectionSize` lesen `$05AA` direkt. `FieldBuildAttributes` nimmt den Slotoffset als Eingabewert; `FieldReloadMap` lädt dafür zuvor `$05AA` in A und ruft dann `$80:ED9C` auf. Damit ist die Verbindung vom Sectionrecord zur aktiven Layerauswahl in diesem Reloadpfad quellseitig geschlossen.

Grenze: Die Quellstruktur besitzt mehrere 16-Bit-Slots; ohne Mapresourcepayload ist nicht belegt, ob der gewählte Slot für jede konkrete Map existiert, welcher sichtbaren Ebene er entspricht oder welche Werte er enthält. Das Offset `2` ist hier nur der numerische Slotindex 1, keine fachliche Layerbezeichnung.

Quellen: `src/field/field_section_entries.c`, `src/field/field_sections.c`, `src/field/field_attributes.c`, `src/field/field_presentation_reset.c`, `src/field/field_cell_view.c`, `src/system/wram.h`.

### Save-/Load-Sequenz für den Field-Snapshot

Im portablen Quellcode sind die direkten Aufruferfolgen:

- **Speichern:** `Lufia2SaveGameFile` ruft zuerst `$8E:BA0D` (Field-Snapshot-Capture), dann `$85:C954` (Save-Record-Vorbereitung) und danach `$80:9184` (Slot schreiben) auf. Capture kopiert den Live-Block `$7E:077E-$7E:09A9` in den 2-KB-Puffer `$7E:3800-$7E:3FFF`; CHOICE_FLAGS landen bei `$7E:39CF-$7E:3A0E`.
- **Laden:** `Lufia2LoadGameFile` liest den Slot über `$80:914B`. Wenn das Header-Nibble die Erfolgsbedingung erfüllt, ruft es zuerst `$8E:B993` (Field-Snapshot-Restore) und danach `$85:C60E` (inneren Save-Record restaurieren) auf. Der innere Recordpfad berechnet/vergleicht seine 0x435-Byte-Prüfsumme, bevor er den Party-/Field-Recordinhalt übernimmt. Der äußere Ablauf stellt den Field-Snapshot also vor dem inneren Recordrestore wieder her.
- **Abgrenzung:** Das belegt Aufrufreihenfolge und Kopierbereiche, nicht den sichtbaren Endzustand nach allen Childroutinen. Insbesondere wird hier nicht behauptet, dass kein späterer Session-/Scene- oder Record-Child die 64 Bytes noch verändert. Der direkte Field-Reloadhelper hat keinen Scene-Reset-Wrapper. Ein Reloadkind ist `$8E:BA81` (`FieldResetPresentationState`): dessen explizite Writes betreffen Camera-/Animation-/Text-/Layerfelder, nicht `$7E:093B-$7E:097A`. Die weiteren identifizierten Kinder `$80:EF8E` (`FieldLoadSceneGraphics`), `$83:A76D` (`FieldRebuildSceneActors`) und `$83:AB61` (`SpriteResetAllocations`) enthalten ebenfalls keine direkte Referenz auf `$7E:093B`; der explizite Sprite-Reset schreibt in Allocation-Flags. Das grenzt direkte Writes dieser Helfer ab, beweist wegen ihrer eigenen Kindaufrufe und möglicher breiter Transfers aber nicht, dass die gesamte verschachtelte Reloadkette den Bereich unangetastet lässt. Das abschließende `$83:B154`-Kind bleibt ebenfalls separat.

Quellstellen: `src/system/save.c` (LoadGameFile/SaveGameFile/ReadGameFile/WriteGameFile), `src/system/field_save_state.c` (Blocktransfer), `src/system/save_state_restore.c` (innerer Record-Checksum-/Restorepfad), `src/field/field_reload.c` (direkte Reload-Childsequenz).


### Symbolische Direktreferenzen auf CHOICE_FLAGS

Repositoryweite Suche in `src/` nach `WRAM_UNK_7E093B`, `CHOICE_FLAGS` und dem Literal `0x093B` findet diese direkten Nutzer:

- **Lesen:** `field_object_initialization.c` (Mapobjekt aktivieren), `field_event_actors.c` (Eventopcode D5 wählt Regionsvariante), `group_object_conditions.c` (Gruppenzählung) und Rewardroutinen in `field_object_rewards.c`.
- **Schreiben:** `field_object_rewards.c` setzt ein Conditionbit und löscht das abgearbeitete Choicebit; `field_scene_reset.c` leert 64 Bytes.
- **Größe/Alias:** `system/wram.h` definiert Basis `$093B` und Länge 64; die Capture-/Restore-Blockkopie wird separat unter Save-/Load-Sequenz beschrieben.

Das ist eine Inventur direkter symbolischer Referenzen im gepinnten portablen Quellstand. Sie ersetzt keine vollständige Analyse aller indirekten Schreibpfade; insbesondere breite Kopien und auf andere Basen indizierte Speicherzugriffe müssen über deren jeweilige Grenzen beurteilt werden.

## Datenlayoutbezug

Das Layoutinventar ordnet $CF:FCBC dem Map-Run 1235 zu; dieser Run ist 0x2D6 Bytes lang, entsprechend rechnerisch 242 × 3 Bytes. $91:B8B5 liegt laut Layout in Map-Run 1219, $8F:8000 in Exportgruppe graphics/Run 1214. Exportgruppen beschreiben den Storage-Split und sind keine fachlichen Typdeklarationen. Der Map/Eventindex-Parser benötigt später die extrahierte Payload, nicht nur diese Runmetadaten.

## Belegstatus und offene Punkte

**Quellseitig bestätigt:** Strides 3/2/3 für Mapheader-, Mapbedingungszeiger- und Eventbasisindex; Eventbasisbildung; $FFFF-Offsetzweig; 3-Byte-Objektbedingungseinträge mit $FF-Ende; ID-Maske $1F; Reward-Sammelfilter in Bit 5; Bit 6 plus Byte 2 als 9-Bit-Wert; Bit 7 als Erweiterung um 32 Bytes; Byte 1 als Bitnummer; Test gegen den 64-Byte-Bereich $7E:093B; gemeinsame Nutzung der map-spezifischen Liste durch mehrere Aufrufer.

**Noch unbekannt:** tatsächliche Pointerwerte und Eventscript-/Conditionlisten-Inhalte, genaue sichtbare Mengensemantik des Countmarkers und Zuordnung/Erzeugung aller Bits bei $7E:093B, Objekt-/Map-IDs mit konkreten Bedeutungen, tatsächliche Bankfenster-/Offsetgrenzen und Laufzeitreihenfolge anhand eines konkreten Kartenstarts. Diese Punkte benötigen ROM-/gamedata-Payload und passende Laufzeitbeobachtung.

## Quellfundstellen

Referenz: Lufia2SNESRecomp 8c0c315d036ce38f48c18c1c766c78c7082e180b; Submodul Lufia2Decomp 91041650eadc44c80801a24eca026ecf43689590.

- src/field/field_map_load.c:13-60,69-96,130-163 — Tabellenindizes, Eventbasis, regulärer/Cave-Headerpfad und Aufruferfolge.
- src/system/wram.h:947 — Bedeutung des Zielworts $7F:D1A0.
- src/field/field_object_initialization.c:18-61 — Objektbedingungsliste beim Kartenaufbau.
- src/field/field_event_actors.c:2057-2160 — Suche aus bedingtem Eventobjekt und Treffer-/Fehlerpfad.
- src/field/field_object_rewards.c:54-80,168-238,293-345,349-400 — ID-Abgleich, 9-Bit-Wert, Choice-Kandidaten sammeln und Auswahlbits ändern.
- src/field/field_map_install.c:43-84, src/field/field_event_reset.c:10-33 und src/field/field_scene_reset.c:51-75,117-152 — Map-Reset versus Scene-Reset und Zeitpunkt der Objektbedingungsprüfung.
- src/field/field_session_setup.c:130-174,209-241 und src/field/field_reload.c:66-82 — direkte Session-/Reload-Childsequenzen.
- src/field/field_camera_services.c:107-118 — Byte 2 plus Byte-0-Bit-6 als 16-Bit-Ergebnis.
- src/field/field_object_rewards.c:444-477 und src/item/inventory_receive.c:11-34 — Item-/Spellzweig und Übergabe des Itemrecord-Countbytes an Inventarlogik.
- src/item/inventory.c:136-202 — Inventarslot und Countbyte-Verarbeitung.
- src/field/group_object_conditions.c:1-90 — Mapgruppen und erneute Nutzung der Bedingungsliste.
- src/field/field_event_reader.c:78-106 und src/field/field_event_script.c:54-64 — Eventbasis-/Skriptzeigerbezug.


## Punktrecord bis Eventslot und Timer

Der Punktrecordpfad ist mit dem Eventslotstart verbunden:

1. `$80:E7FA` sucht die 3-Byte-Punktrecordliste, deren Pointerfeldoffset der Caller in X liefert. Gesucht werden Probe-X/Y gegen die Recordbytes +1/+2; Byte 0 wird bei Treffer als Eventlistenindex verwendet.
2. Der Index wird verdoppelt und an `$80:E722` übergeben. `FieldStartEvent` verarbeitet den Listeneintrag `Y/2`: es löst zuerst den maprelativen Eventlisten-/Bedingungseintrag über `$80:E78D` auf und legt bei Erfolg dessen Scriptpointer/Bank als Slotresumezeiger ab. Bei Basisbank `$FF` wird kein Slot angelegt.
3. Der Eventstart sucht in acht Slots den ersten Timer ohne gesetztes Bit 7. Er markiert den Slot mit Timerwert `$81`, initialisiert Slot-/Variablen-/Callzustand und speichert 24-Bit-Skriptresumezeiger plus Probe-X/Y. Wenn alle acht Timer armed sind, setzt der Quellpfad den Slotindex auf 0 und schreibt dort weiter; die Quelle belegt dieses Fallback, nicht seine Häufigkeit im Originalspiel.
4. `$80:CBAE` scannt die acht Timer im Field-Update. Bei gesetztem Bit 7 zählt es den unteren 7-Bit-Wert herunter; bei 0 nach dem Dekrement ruft es den Slot-Resume-/Eventscriptpfad auf. Im normalen Feldframe wird dieser Timerdienst am Trigger-Update früh vor Kontakt-/Pending-Event- und Regionsprüfungen ausgeführt. Der Mapheaderpfad ruft ihn ebenfalls nach seinem initialen Eventstart auf.

Die Startwerte/Flags und Reihenfolge sind Quellfakten. Ob ein bestimmter Punktrecord pro Karte existiert, ob der betreffende Scriptpointer gültig ist und ob bei voller Slotbelegung tatsächlich Slot 0 überschrieben wird, kann ohne ROM-/gamedata-Payload bzw. Laufzeit nicht pro Map bestätigt werden.

**Fundstellen:** `src/field/field_event_triggers.c` (`$80:E7FA`), `field_event_conditions.c` (`$80:E78D`), `field_event_script.c` (`$80:E722/$80:CBAE`), `field_triggers.c`, `field_map_load.c`.


## Script-Wait, Zeigerpersistenz und Resume

Der Slot-Timer wird auch durch Wait-Opcode `$11` aus dem laufenden VM-Script bedient:

- Der Handler liest das Wait-Operandbyte; `Lufia2EventSleep` setzt dessen Bit 7, speichert den Timer in `$7F:D18C+slot` und speichert den Fortsetzungs-Y sowie die Scriptbank in den drei Pointerbytes des Slots (`$7F:D134+3*slot`).
- Der VM-Lauf gibt bei Yield einen anderen Resume-PC zurück als bei End. End schreibt den Slotindex (0 bis 7) in das Timerbyte und löscht damit das Armed-Bit. Yield lässt den Timer armed.
- Wenn `$80:CBAE` einen fälligen Slot findet, lädt `$80:CBCC` dessen 16-Bit-Zeiger und Bank zurück in den aktiven Scriptzustand, setzt DB auf die Scriptbank und ruft die VM erneut auf.
- Ein Scriptdurchlauf ist im rekonstruierten Dispatcher auf 4096 Opcode-Ausführungen begrenzt; der Quellpfad übergibt dann an `$80:CC3F`. Die Fork-/Call-Verschachtelung hat separat ein Limit von 8 Ebenen.

Das belegt das Fortsetzungsformat und die Kontrolle zwischen VM und Timer. Die Wait-Arithmetik lässt sich statisch exakt aus `EventOpWait`, `Lufia2EventSleep` und `EventTimerSlotDue` herleiten: Der Timer wird als `operand | $80` gespeichert; pro Timeraufruf wird ein armed Wert dekrementiert und danach mit `$7F` maskiert. Bei Ergebnis 0 wird das Script fortgesetzt.

| Operand | gespeicherter Timer | Folge bei späteren Timeraufrufen |
|---:|---:|---|
| `$00` | `$80` | wird zu `$7F`; Armed-Bit ist weg, Script wird dadurch nicht fortgesetzt |
| `$01` | `$81` | nach 1 Timeraufruf zu `$80`; Script wird fortgesetzt |
| `$02` | `$82` | nach 2 Timeraufrufen zu `$80`; Script wird fortgesetzt |
| `$7F` | `$FF` | nach 127 Timeraufrufen zu `$80`; Script wird fortgesetzt |
| `$80`–`$FF` | identisch zu `operand & $7F` | effektiver Count ist das untere 7-Bit-Feld |

**Sourcebefund, keine Laufzeitmessung:** Operand 0 disarmt nach einem Timeraufruf, ohne den Scriptresume auszulösen. Für nichtnullige Werte 1–127 wird die Fortsetzung nach genau so vielen späteren Timeraufrufen erreicht. Diese Aufrufe sind nicht automatisch gleichbedeutend mit sichtbaren Frames, da der Timer an mehreren Feldpfaden aufgerufen wird. Original-ROM-Verhalten und tatsächliche Einsatzhäufigkeit dieser Randwerte sind weiterhin nicht geprüft.

**Fundstellen:** `src/field/field_event_script.c` (`EventOpWait/$80:D319`, `Lufia2EventSleep/$80:D31C`, `EventRunScript`, `EventResumeSlot/$80:CBCC`, `$80:CBAE`), `event_script_internal.h`.
