# Map-Eventblock und mapbezogene Object-Condition-Liste

**Arbeitsstand:** statischer Quellcodeabgleich im gepinnten lokalen Checkout.  
**Beleggrenze:** keine Inhalte der Tabellen wurden gegen ROMbytes oder einen extrahierten Datensatz geprüft.

## Zwei getrennte Map-ID-Indizes beim Event-Setup

`Lufia2FieldInitializeMapEvents` verarbeitet die aktuelle `WRAM_FIELD_MAP_ID` auf zwei unterschiedliche Arten:

1. `mapID * 2` indiziert eine 16-Bit-Tabelle ab `$91:B8B5`; der gelesene Wert wird nach `$7F:D1A0` geschrieben.
2. `mapID * 3` indiziert die Scriptoffset-Tabelle ab `$8F:8000`; das Wort `$FFFF` ist der None-Sentinel. Sonst addiert der Code `$8000` zum Wort und addiert `$8F` zum zugehörigen Bankbyte aus `$8F:8002 + mapID*3`, um `EVENT_SCRIPT_BASE` und `EVENT_SCRIPT_BASE_BANK` zu setzen.

Damit sind mapbezogene Condition-/Parameterdaten und die Map-Eventskriptbasis getrennte Tabellenpfade mit unterschiedlicher Schrittweite und Banklogik. Das beschreibt nur die Quellroutine, nicht den Inhalt konkreter Maps.

## `$7F:D1A0` ist mit der Condition-Liste verbunden

Im Event-Setup heißt die lokale Konstante `EVENT_MAP_PARAMETER`. Die System-WRAM-Deklaration nennt dieselbe Adresse `WRAM_FIELD_OBJECT_CONDITION_LIST_OFFSET`. Andere Quellpfade bestätigen die Verwendung:

- `Lufia2FieldApplyObjectConditions` lädt den Wert aus `$7F:D1A0` nach Y, setzt DB auf `$91` und läuft die Liste ab dem so adressierten Eintrag.
- `field_event_actors.c` benutzt denselben WRAM-Wert als Y-Basis für die skriptgesteuerte Conditional-Object-Suche im ROM-Bank `$91`.
- Beide Listensuchpfade erkennen einen führenden `$FF` als Terminator und bewegen sich für die gezeigten Condition-Records in 3-Byte-Schritten. Condition-Records werden anhand eines 5-Bit-Objekt-/Record-IDs selektiert; die zweite Condition-Auflösung wird über die bestehenden Condition-Helper ausgeführt.
- `group_object_conditions.c` indiziert `$91:B8B5` ebenfalls mit `mapID*2`, dann zählt es 3-Byte-Listeneinträge bis `$FF`. Das ist ein unabhängiger Verbraucher derselben Tabellenbasis.

Diese Querverweise sprechen dafür, `$7F:D1A0` im Event-Setup als Startoffset/Zeiger für mapbezogene Object-Condition-Records zu lesen. Der Quellcode belegt, dass derselbe Wert bei Objektcondition-Routinen verwendet wird; er belegt nicht, dass die Variable nie weitere Verbraucher hat. Deshalb bleibt `EVENT_MAP_PARAMETER` eine lokale Arbeitsbezeichnung und kein alleiniger semantischer Beweis.

## Verknüpfung zum Event-VM-Verhalten

Die Feld-Event-VM hat Conditional-Object-Operationen, welche `$7F:D1A0` verwenden. Der Map-Event-Setup setzt daher nicht nur die Scriptbasis, sondern stellt auch mapbezogene Condition-Liste für objektbezogene Events bereit. Diese Verbindung ist im Quellcode sichtbar und erklärt, warum Map-Event- und Objektcondition-Aufbau beide dieselbe WRAM-Adresse/Tabelle referenzieren.

## Sicher / offen

**Bestätigt aus Source:** Tabelle ab `$91:B8B5` wird in mindestens zwei mapID-indexierten Pfaden mit `2*mapID` gelesen; Event-Setup schreibt den Wert an `$7F:D1A0`; weitere Routinen konsumieren denselben Wert in DB `$91` als Liste; `$FF` terminates und gezeigte Condition-Records schreiten 3 Byte; Scriptoffsetpfad nutzt eigene `3*mapID`-Tabelle und `$FFFF` Sentinel mit `$8000`-/`$8F`-Adresskorrektur.

**Offen:** konkrete MapID-Werte/Offsets, voller Tabellensatz, alle Condition-Recordbits und Effekte, jeder weitere Consumer von `$7F:D1A0`, reale Skriptblöcke pro Map, und ob alle Maps dieselben Condition-Recordformen nutzen.

**Tests:** keine ROM-Bytes, kein Emulator, kein Build und keine Tests in dieser Arbeitseinheit.
