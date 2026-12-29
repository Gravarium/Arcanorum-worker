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

Die Liste besteht laut Leserpfaden aus 3-Byte-Einträgen und endet beim Byte $FF. Das erste Byte wird für Objekt-ID-Vergleiche mit $1F maskiert. Der Reward-Sammelpfad überspringt Einträge mit gesetztem Bit 5. Bit 6 wird zusammen mit Byte 2 zu (Byte0.bit6 ? $0100 : 0) | Byte2 zusammengesetzt; der Rewardpfad übernimmt das 16-Bit-Ergebnis in REWARD_VALUE. Der anschließende Beschreibungs-/Auszahlungspfad behandelt negative Highbytes als Spellrecordpfad. Für diesen Conditionwert ist Highbyte aber 0 oder 1, daher geht Byte 2 als Itemrecord-ID weiter und Highbyte&1 wird in das zweite Byte des Itemrecords geschrieben. InventoryReceive zerlegt dieses Byte per Rechtsshift in den ganzzahligen Anteil; InventoryAdd verarbeitet das niederwertige Bit beim Packed-Count-Merge weiter. Deshalb dokumentiere ich Bit 6 als Itemrecord-Countmarker im Eingabeformat und nicht als volle Menge. Bit 7 ist das Erweiterungsbit für den Conditionbitindex. Das zweite Byte wird durch den gemeinsamen Bit-Helfer in Bitmaske = 1 << (Byte1 & 7) und Byteindex = Byte1 >> 3 zerlegt; bei gesetztem Erweiterungsbit kommen 32 zum Byteindex hinzu. Der abschließende Test nutzt diese Bitmaske gegen das Byte $7E:093B + Byteindex. Der Bereich umfasst 64 Bytes, wird beim Scene-Reset genullt und ist im Rewardcode als CHOICE_FLAGS bekannt: Der Sammelpfad prüft die Bits und übernimmt bei gesetztem Bit den zweiten Listeneintrag in die Kandidatenwerte; spätere Auswahl markiert einen Wert und löscht das passende CHOICE_FLAGS-Bit. Der 9-Bit-Wert wird vom Rewardcode weiterverwendet; seine konkrete Datenbedeutung ist anhand dieses Pfades allein nicht vollständig geklärt:

- Karteninitialisierung prüft jeden Eintrag über die Objektbedingungsresolver und richtet bei erfüllter Bedingung das ausgewählte Objekt ein.
- Bedingte Eventobjektregionen suchen in derselben Liste nach der vom Script gelesenen ID. Kein Treffer führt in den „missing object“-Meldungspfad; Treffer lädt Objektaktions-/Regionsheader und aktualisiert die Region.
- Der Rewardpfad prüft ebenfalls die Objekt-ID gegen dieselbe Liste.
- Gruppenobjektzählung indiziert dieselbe Tabelle über Map-IDs und gruppiert Maps zusätzlich über $94:C998.

Damit sind Objekt-ID, Reward-Sammelfilter (Bit 5), 9-Bit-Wert aus Bit 6 und Byte 2, Erweiterungsbit und Bitindexabbildung des zweiten Bytes quellseitig erklärt. Offen bleiben die fachliche Bedeutung des 9-Bit-Werts, Bitbelegung 0-4 abseits der ID, konkrete Werte pro Ort und Datenpayload.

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
- src/field/field_camera_services.c:107-118 — Byte 2 plus Byte-0-Bit-6 als 16-Bit-Ergebnis.
- src/field/field_object_rewards.c:444-477 und src/item/inventory_receive.c:11-34 — Item-/Spellzweig und Übergabe des Itemrecord-Countbytes an Inventarlogik.
- src/item/inventory.c:136-202 — Inventarslot und Countbyte-Verarbeitung.
- src/field/group_object_conditions.c:1-90 — Mapgruppen und erneute Nutzung der Bedingungsliste.
- src/field/field_event_reader.c:78-106 und src/field/field_event_script.c:54-64 — Eventbasis-/Skriptzeigerbezug.
