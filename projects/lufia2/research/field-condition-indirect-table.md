# Feld-Condition-Indirecttabelle

**Befund:** Im eingecheckten USA-Assemblylisting lässt sich die indirekte Handler-Tabelle bei `$80:E59E` reproduzierbar auslesen. Die Analyse nutzt das Listing und den rekonstruierten C-Dispatcher, keine separat gehashte Retail-ROM.

## Tabellenaufbau

`$80:E566` liest für jeden Listeneintrag ein Byte, addiert `$60` mit 8-Bit-Arithmetik und führt `JSR ($E59E,X)` aus. Damit rotiert der Tabellenoffset bei `$100` zurück zum Anfang. Für gerade Eingabebytes `$00..$FE` ergeben sich 128 16-Bit-Handlerzeiger, 103 verschiedene Ziele. Das Tool [`field_condition_dispatch_table.py`](../tools/field_condition_dispatch_table.py) rekonstruiert alle Zeilen direkt aus `recomp/program/usa.asm`.

Die drei C-Routen, die `TestConditionList` derzeit explizit erkennt, sind bestätigt in der Tabelle:

| Listeneintrag | Tabellenoffset | Handlerziel | C-Route |
| ---: | ---: | --- | --- |
| `$A0` | `$00` | `$80:E15A` | Leader-in-Area |
| `$A2` | `$02` | `$80:E458` | Cells-in-Area |
| `$A4` | `$04` | `$80:CD88` | Objects-in-Area |

Die übrigen 125 geraden Eingabebytes führen im rekonstruierten Dispatcher zum jeweiligen nativen Ziel-Handoff. Das ist kein Nachweis, dass alle 128 Werte in den authored Eventlisten vorkommen. Der Tabellenbereich enthält außerdem viele Ziele in Handlerfamilien, nicht nur je einen Zeiger pro semantischer Condition.

## Belegte Grenzen

- Bestätigt durch Listing: Addition `$60`, 8-Bit-Überlauf, indirekter JSR über `$E59E`, die 128 Zeilen für gerade Selectorbytes und die drei passenden Zieladressen.
- Bestätigt durch C-Source: nur `$E15A`, `$E458` und `$CD88` werden in diesem Dispatcher intern behandelt; andere Ziele werden als Handoff ausgegeben.
- Nicht bestätigt: konkrete Selectorbytes in Retail-Eventlisten, Bedeutungen sämtlicher nativer Handler, Nutzbarkeit ungerader Bytes und tatsächliche Karten-/Story-Reichweite.
- Die Tabelle ersetzt keinen ROM-Bytevergleich. Die exakte Retail-US-ROM ist in dieser Arbeitsumgebung nicht vorhanden.

## Reproduktion

```sh
python3 projects/lufia2/tools/field_condition_dispatch_table.py
```

Erwartete Zusammenfassung: `128 even selectors, 103 unique targets; 3 route to the three explicit C handlers.`
