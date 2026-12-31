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
- `group_object_conditions.c` verwendet dieselbe Basis `$91:B8B5`, aber einen eigenen Indexpfad: Map-ID liest zunächst eine Gruppen-ID aus `$94:C998 + mapID`; für jeden Gruppenlistenindex mit passender ID wird ein 16-Bit-Offset aus `$91:B8B5 + 2*gruppenindex` gelesen. Anschließend beginnt die 3-Byte-Condition-Liste bei `$91:B8B5 + offset` und endet beim ersten Recordbyte `$FF`. Der Tabellenzugriff ist daher dort nicht direkt `mapID*2`.

Diese Querverweise sprechen dafür, `$7F:D1A0` im Event-Setup als Startoffset/Zeiger für mapbezogene Object-Condition-Records zu lesen. Der Quellcode belegt, dass derselbe Wert bei Objektcondition-Routinen verwendet wird; er belegt nicht, dass die Variable nie weitere Verbraucher hat. Deshalb bleibt `EVENT_MAP_PARAMETER` eine lokale Arbeitsbezeichnung und kein alleiniger semantischer Beweis.

`Lufia2FieldInitializeMapEvents` (`$80:E844`) bildet den Wert durch `MapID*2` als Long-Read aus `$91:B8B5` und schreibt das Wort explizit nach `$7F:D1A0`. Separat leert es 32 vierbyte Event-Call-Records und berechnet die Scriptbasis aus `MapID*3` ab `$8F:8000`: `$FFFF` wird als None-Sentinel direkt nach `EVENT_SCRIPT_BASE` übernommen und setzt die Basisbank auf `$FF`; sonst wird `$8000` auf das Wort addiert und der Bytewert aus `$8F:8002 + 3*MapID` mit `$8F` zur Scriptbank addiert. Beide Indizes teilen die MapID, sind aber getrennte Tabellenverträge.

## Verknüpfung zum Event-VM-Verhalten

Die Feld-Event-VM hat Conditional-Object-Operationen, welche `$7F:D1A0` verwenden. Der Map-Event-Setup setzt daher nicht nur die Scriptbasis, sondern stellt auch mapbezogene Condition-Liste für objektbezogene Events bereit. Diese Verbindung ist im Quellcode sichtbar und erklärt, warum Map-Event- und Objektcondition-Aufbau beide dieselbe WRAM-Adresse/Tabelle referenzieren.

## Sicher / offen

**Bestätigt aus Source:** Tabelle ab `$91:B8B5` wird in mindestens zwei mapID-indexierten Pfaden mit `2*mapID` gelesen; Event-Setup schreibt den Wert an `$7F:D1A0`; weitere Routinen konsumieren denselben Wert in DB `$91` als Liste; `$FF` terminates und gezeigte Condition-Records schreiten 3 Byte; Scriptoffsetpfad nutzt eigene `3*mapID`-Tabelle und `$FFFF` Sentinel mit `$8000`-/`$8F`-Adresskorrektur.

**Offen:** konkrete MapID-Werte/Offsets, voller Tabellensatz, alle Condition-Recordbits und Effekte, jeder weitere Consumer von `$7F:D1A0`, reale Skriptblöcke pro Map, und ob alle Maps dieselben Condition-Recordformen nutzen.

## Gruppen-Condition-Zählpfad

`tools/field_group_object_condition_count_test.c` führt `Lufia2FieldCountGroupObjectConditions` unter synthetischen Tabellen aus. Zwei Checks belegen den frühen Rückweg für Map-ID 1 ohne Child-Aufrufe und eine Map-ID-2-Fixture mit drei aufeinanderfolgenden Gruppenlisten-Einträgen, 16-Bit-Offsets in 2-Byte-Schritten, 3-Byte-Condition-Records und `$FF`-Sentinels. Die Child-Stubs setzen die Condition-Bitprobe kontrolliert; der Harness prüft vier Selektor-/Resolver-Paare und den resultierenden Bytezähler.

Der Harness bestätigt außerdem zwei Details der gepinnten C-Routine: Nach Eintritt mit A8 bleibt das obere Akkumulatorbyte am Rückweg erhalten (Fixture-Ergebnis `$0201`, wobei der Zähler im niedrigen Byte liegt), und die im Body ausgeführte Push-/Pull-Reihenfolge liefert X/Y vertauscht zurück. Der direkte Caller in `menu_special_effects.c` prüft den A8-Zähler auf null und nutzt X/Y nach dem Child nicht weiter. Das sind Source- und synthetische Fixture-Befunde; sie validieren weder Retail-Tabellen noch die konkreten, von Event-Flags gelieferten Werte.

## Record tag and event-flag resolution

`Lufia2FieldSelectObjectCondition` liest an `bank $91 : ($B8B5 + X)` zuerst das Tagbyte: bit 7 wird zu `WRAM_FIELD_OBJECT_CONDITION_EXTENDED` normalisiert (`0` oder `1`), danach folgt das Flag-ID-Byte in `WRAM_FIELD_OBJECT_CONDITION_FLAG`. `Lufia2FieldResolveObjectCondition` verwendet die gemeinsame `$80:BE45`-Maske: `flagID & 7` wählt das Bitmaskenbyte, `flagID >> 3` den Event-Flag-Byteindex. Bei Extended wird anschließend 32 auf den Byteindex addiert. A enthält die Maske; X enthält den finalen Byteindex. Der Group-Counter verwendet diesen Rückgabepaarwert für seine `BIT`-Probe.

`tools/field_object_condition_resolve_test.c` führt beide echten Routinen für zwei synthetische Records aus. Es prüft ein normales Flag `0x29` → Byteindex 5/Maske `$02` sowie ein gesetztes Tagbit mit Flag `0x2B` → Byteindex 37/Maske `$08`; außerdem prüft es normalisierte Extended-Flags, Return-PC, Stack, DB und M8. Die `$80:BE45`-Maske und die Flag-IDs sind Fixtures; Retail-Flagbelegung und konkrete Condition-Bedeutungen bleiben unbekannt.

Kein Retail-ROM und kein Emulator wurden in diesen Quellpfadtests verwendet.

`tools/field_map_event_initialization_test.c` führt diese echte Initialisierungsroutine in drei synthetischen Fällen aus. Die zwei direkten Setup-Fälle prüfen den `$91:B8B5 + 2*MapID`-Conditionoffset und das Leeren aller 32 Call-Records. Ein Scriptoffset `$1234` mit Bankbyte `$03` wird zu `$9234:$92`; der `$FFFF`-Sentinel ergibt Base `$FFFF`/Bank `$FF`. Der dritte Fall speist das erzeugte Base-/Bank-Paar in die echte `Lufia2FieldStartEvent`-Routine: Ein Fixture-Header bei `$92:9234` verweist auf die Eventliste `$92:9334`; deren Schlüssel 6 und relativer Scriptoffset `$0200` starten Slot 0 bei `$92:9434`. Der Test prüft Timer, Pointer, Bank, kopierte Schlüssel/Flags, Stack und PB. Das sind Source-Fixtures, keine authored Mapwerte oder Retail-Scriptinhalte.

## Object-condition application beim Map-Aufbau

`Lufia2FieldApplyObjectConditions` (`$83:86EA`) ist vom Event-Opcodepfad zu unterscheiden: Es iteriert die gesamte für den aktuellen Map-Aufbau gesetzte Liste, statt einen einzelnen Objektselektor zu suchen. Der Zeiger in `$7F:D1A0` wird explizit als 16-Bit-Offset nach Y geladen; der Recordzugriff läuft mit DB `$91` ab `$91:B8B5 + Y`. Das erste Byte `$FF` beendet die Liste. Sonst ruft der Loop für jedes 3-Byte-Record nacheinander Selector `$8E:C338` und Resolver `$8E:C34F` auf. Die Condition-Bitprobe liest `$093B + X` mit DB `$91`; Bank `$91` im Niedrigadressbereich ist die SNES-WRAM-Spiegelung für `$7E:093B + X`.

Bei gesetztem Condition-Bit nimmt die Routine das erste Recordbyte `& $1F` als Objekt-Record-ID, lädt den Type-4-Action-Header über `$83:87A3` und wendet den Objekt-/Region-Record über `$83:873F` an. Bei nicht gesetztem Bit überspringt sie beide Apply-Children und geht zum nächsten 3-Byte-Record. Der ursprüngliche Y-Listenzeiger wird über diese beiden Children erhalten. In dieser Loop ist in der C-Routine kein separater Recordzähler oder Guard sichtbar; normale Beendigung hängt daher am `$FF`-Sentinel. Das ist eine Aussage über den dekompilierten Quellpfad, nicht über Daten außerhalb einer gültigen Liste.

`tools/field_apply_object_conditions_test.c` führt den echten äußeren Loop sowie echte Selector- und Resolver-Routinen mit einem synthetischen 3-Record-Array aus. Zwei Conditions treffen und lösen Objekt-IDs 5 und 6 in der Reihenfolge Action-Header → Region-Apply aus; die dritte Condition trifft nicht. Der Test prüft drei Selector-/Resolver-Paare, zwei Apply-Paare, Sentinel-Ende und CPU-Stack/DB/PB-Rückkehr. Alle Condition- und Headerbytes sind Fixtures. Es sind weder Retail-Offsets noch konkrete Map- oder Event-Flag-Bedeutungen daraus abgeleitet.
