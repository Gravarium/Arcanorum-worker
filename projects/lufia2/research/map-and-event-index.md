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

Die Liste besteht laut Leserpfaden aus 3-Byte-Einträgen und endet beim Byte $FF. Das erste Byte wird für Objekt-ID-Vergleiche mit $1F maskiert:

- Karteninitialisierung prüft jeden Eintrag über die Objektbedingungsresolver und richtet bei erfüllter Bedingung das ausgewählte Objekt ein.
- Bedingte Eventobjektregionen suchen in derselben Liste nach der vom Script gelesenen ID. Kein Treffer führt in den „missing object“-Meldungspfad; Treffer lädt Objektaktions-/Regionsheader und aktualisiert die Region.
- Der Rewardpfad prüft ebenfalls die Objekt-ID gegen dieselbe Liste.
- Gruppenobjektzählung indiziert dieselbe Tabelle über Map-IDs und gruppiert Maps zusätzlich über $94:C998.

Damit ist die gemeinsame Struktur und ihre Nutzung belegt; die Bedeutungen der beiden übrigen Bytes jedes Listeneintrags und die konkreten Einträge pro Ort sind ohne Datenpayload offen.

## Datenlayoutbezug

Das Layoutinventar ordnet $CF:FCBC dem Map-Run 1235 zu; dieser Run ist 0x2D6 Bytes lang, entsprechend rechnerisch 242 × 3 Bytes. $91:B8B5 liegt laut Layout in Map-Run 1219, $8F:8000 in Exportgruppe graphics/Run 1214. Exportgruppen beschreiben den Storage-Split und sind keine fachlichen Typdeklarationen. Der Map/Eventindex-Parser benötigt später die extrahierte Payload, nicht nur diese Runmetadaten.

## Belegstatus und offene Punkte

**Quellseitig bestätigt:** Strides 3/2/3 für Mapheader-, Mapbedingungszeiger- und Eventbasisindex; Eventbasisbildung; $FFFF-Offsetzweig; 3-Byte-Objektbedingungseinträge mit $FF-Ende; ID-Maske $1F; gemeinsame Nutzung der map-spezifischen Liste durch mehrere Aufrufer.

**Noch unbekannt:** tatsächliche Pointerwerte, Eventscript-/Conditionlisten-Inhalte, Semantik der Objektbedingungsbytes 1/2, Objekt-/Map-IDs mit konkreten Bedeutungen, tatsächliche Bankfenster-/Offsetgrenzen und Laufzeitreihenfolge anhand eines konkreten Kartenstarts. Diese Punkte benötigen ROM-/gamedata-Payload und passende Laufzeitbeobachtung.

## Quellfundstellen

Referenz: Lufia2SNESRecomp 8c0c315d036ce38f48c18c1c766c78c7082e180b; Submodul Lufia2Decomp 91041650eadc44c80801a24eca026ecf43689590.

- src/field/field_map_load.c:13-60,69-96,130-163 — Tabellenindizes, Eventbasis, regulärer/Cave-Headerpfad und Aufruferfolge.
- src/system/wram.h:947 — Bedeutung des Zielworts $7F:D1A0.
- src/field/field_object_initialization.c:18-61 — Objektbedingungsliste beim Kartenaufbau.
- src/field/field_event_actors.c:2057-2160 — Suche aus bedingtem Eventobjekt und Treffer-/Fehlerpfad.
- src/field/field_object_rewards.c:54-80 — Rewardabgleich mit derselben Liste.
- src/field/group_object_conditions.c:1-90 — Mapgruppen und erneute Nutzung der Bedingungsliste.
- src/field/field_event_reader.c:78-106 und src/field/field_event_script.c:54-64 — Eventbasis-/Skriptzeigerbezug.
