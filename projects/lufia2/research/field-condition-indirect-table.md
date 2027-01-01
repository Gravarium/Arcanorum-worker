# Feld-Condition-Indirecttabelle

**Befund:** Im eingecheckten USA-Assemblylisting lässt sich die indirekte Handler-Tabelle bei `$80:E59E` reproduzierbar auslesen. Die Analyse nutzt das Listing und den rekonstruierten C-Dispatcher, keine separat gehashte Retail-ROM.

## Tabellenaufbau

`$80:E566` liest für jeden Listeneintrag ein Byte, addiert `$60` mit 8-Bit-Arithmetik und führt `JSR ($E59E,X)` aus. Damit rotiert der Tabellenoffset bei `$100` zurück zum Anfang. Für gerade Eingabebytes `$00..$FE` ergeben sich 128 16-Bit-Handlerzeiger, 103 verschiedene Ziele. Das Tool [`field_condition_dispatch_table.py`](../tools/field_condition_dispatch_table.py) rekonstruiert alle Zeilen direkt aus `recomp/program/usa.asm`.

Der Join mit `enum EventOpcodeHandler` in `event_script_internal.h` löst 100 der 103 eindeutigen Tabellenziele auf Namen auf. Danach wurden diese Namen gegen `event_opcode_route_inventory.py` geprüft: alle 100 sind mindestens einer vorhandenen C-Routinggruppe zugeordnet. Die Gruppen überlappen. Die übrigen drei Ziele sind die Condition-Unterhandler, die `TestConditionList` direkt erkennt:

| Listeneintrag | Tabellenoffset | Handlerziel | C-Route |
| ---: | ---: | --- | --- |
| `$A0` | `$00` | `$80:E15A` | Leader-in-Area |
| `$A2` | `$02` | `$80:E458` | Cells-in-Area |
| `$A4` | `$04` | `$80:CD88` | Objects-in-Area |

Damit sind alle 103 eindeutigen Ziele abgedeckt: 100 stimmen mit je einem benannten Event-Opcode-Handler im Enum überein; drei werden als Condition-Unterhandler direkt ausgeführt. Die übrigen 125 Eingabebytes führen im rekonstruierten Dispatcher zum jeweiligen nativen Ziel-Handoff, wobei jedes Ziel nun einen Namen im Enum und mindestens einen erfassten C-Routingpfad hat. Beispiele: `$00/$02 -> EVENT_OP_END`, `$04 -> EVENT_OP_SET_VARIABLE_VALUE` und `$F6 -> EVENT_OP_OBJECT_BIT_BY_RESULT`. Die Zuordnung belegt Zieladressen im Listing und Source-Routing, aber noch keine authored Verwendung dieser Bytes in einer Retail-Conditionliste oder Laufzeit.

## Belegte Grenzen

- Bestätigt durch Listing: Addition `$60`, 8-Bit-Überlauf, indirekter JSR über `$E59E`, die 128 Zeilen für gerade Selectorbytes und die drei passenden Zieladressen.
- Bestätigt durch Source und Listing-Join: 100 Tabellenziele entsprechen benannten `EVENT_OP_*`-Konstanten und sind in den bestehenden C-Opcode-Routinggruppen vertreten; drei weitere Ziele sind die direkt behandelten `$E15A/$E458/$CD88`-Condition-Unterhandler. Der Join findet weder unbenannte Ziele noch Event-Opcode-Ziele ohne erfassten C-Routingpfad.
- Bestätigt durch C-Source: nur `$E15A`, `$E458` und `$CD88` werden in diesem Dispatcher intern behandelt; andere Ziele werden als Handoff ausgegeben.
- Nicht bestätigt: konkrete Selectorbytes in Retail-Eventlisten, Bedeutungen sämtlicher nativer Handler, Nutzbarkeit ungerader Bytes und tatsächliche Karten-/Story-Reichweite.
- Die Tabelle ersetzt keinen ROM-Bytevergleich. Die exakte Retail-US-ROM ist in dieser Arbeitsumgebung nicht vorhanden.

## Reproduktion

```sh
python3 projects/lufia2/tools/field_condition_dispatch_table.py
```

Erwartete Zusammenfassung: `128 even selectors, 103 unique targets; 100 targets join to named event handlers, 3 to direct C handlers, 0 unmatched; 0 lack a C route.`
