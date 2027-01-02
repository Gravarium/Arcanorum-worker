# Feld-Condition-Indirecttabelle

**Befund:** Im eingecheckten USA-Assemblylisting lässt sich die indirekte Handler-Tabelle bei `$80:E59E` reproduzierbar auslesen. Die Analyse nutzt Listing und rekonstruierten C-Source, keine separat gehashte Retail-ROM.

## Was den Tabellenindex bestimmt

Bei `$80:E566` sichert `TestConditionList` das eingehende X in Direct Page `$8B`. Für jeden Listeneintrag lädt die Routine das Byte, addiert `$60` in 8-Bit-A und führt danach `LDX $8B` sowie `JSR ($E59E,X)` aus. Die Addition `$60` ist damit ein A-Wert für den aufgerufenen Handler; **sie ist nicht der Tabellenindex**. Der Index kommt aus dem beim Eintritt gesicherten X.

Das Inventar leitet die X-Werte direkt aus den Source-Aufrufen von `EventConditionList` ab: Leader-Listen laden `$0000` und kehren bei `$80:E158` zurück, Zell-Listen laden `$0002` mit Rückkehr bei `$80:E39E`, Objekt-Listen `$0004` mit Rückkehr bei `$80:CD7F` (`field_event_conditions.c`). Das Listing bestätigt an genau diesen drei Tabellenslots die Ziele:

| Gesichertes X / Tabellenslot | Handlerziel | C-Route |
| ---: | --- | --- |
| `$00` | `$80:E15A` | Leader-in-Area |
| `$02` | `$80:E458` | Cells-in-Area |
| `$04` | `$80:CD88` | Objects-in-Area |

## Statisches Tabelleninventar

Das Tool [`field_condition_dispatch_table.py`](../tools/field_condition_dispatch_table.py) erfasst alle 128 geraden Tabellenoffsets `$00..$FE`. Diese sind Tabellenzeiger-Slots und keine Liste der Condition-Bytes. Insgesamt gibt es 103 verschiedene Ziele: 100 stimmen mit benannten `EVENT_OP_*`-Adressen aus `event_script_internal.h` überein; drei sind die direkt behandelten Condition-Unterhandler oben. Die 100 benannten Ziele tauchen alle in mindestens einer vorhandenen C-Routinggruppe auf; die Gruppen können sich überschneiden. Es bleibt kein Tabellenziel ohne Namens-Join und kein benanntes Opcode-Ziel ohne erfasste C-Routinggruppe.

Diese Volltabelle beweist **nicht**, dass alle 128 Slots in einem tatsächlich ausgeführten Pfad verwendet werden. Aus den im C-Source gefundenen Aufrufstellen sind nur `$00/$02/$04` als X-Indizes belegt. Weitere erreichbare Callers oder authored Record-Varianten sind anhand der hier verfügbaren Daten nicht bestätigt.

## Native CFG coverage boundary for `$80:E566`

The generated native manifest has an LLE-only `80E566:M1X0` variant (24 instructions). Its indirect `JSR ($E59E,X)` at `$80:E58B` contributes 166 distinct static-dispatch targets and 152 `unproven_call` targets. The listing-backed table inventory above reads exactly 128 even offsets `$00..$FE`, with 103 unique targets; all 103 appear in the manifest set, plus 63 targets beyond the end of that table. Fifty-nine of those extra addresses are among the unproven-return candidates.

The analyzer's automatic `JSR (abs,X)` recovery allows up to 256 entries and stops on padding, null sentinels, or inferred handler boundaries. `bank80.cfg` has no explicit dispatch bound for `$80:E58B`, so the analyzer scans into bytes following the documented 128-slot table. This is a concrete source of spurious CFG candidates. It does not explain the remaining 93 unproven return targets that are inside the documented table.

The three source-confirmed callers load X `$00`, `$02`, and `$04`; the checked-in USA listing also has exactly three direct `JSR $E566` sites and no other direct `JSR/JSL/JMP/JML/BRA/BRL` target to that entry. In a temporary copy of the generated CFG, adding `indirect_dispatch E58B 3 idx:X tables:E59E` reduced the site to three targets and made `80E566:M1X0` AOT-eligible; the manifest total changed from 31 to 30 LLE-only variants. This is a caller-bounded diagnostic, not a persistent CFG change or retail-ROM proof. The C bridge explicitly hands unrecognized selected targets to the interpreter, so the broader table remains a supported handoff path and should not be silently removed.

## Belegte Grenzen

- Bestätigt durch Listing und C-Source: das Eventlistenbyte wird um `$60` erhöht, X wird anschließend aus DP `$8B` wiederhergestellt und indiziert den JSR-Zeiger.
- Bestätigt durch vorhandene C-Aufrufstellen: X-Indizes `$00/$02/$04` für Leader-, Cell- und Objektlisten.
- Bestätigt durch Listing/Enum-Join: 128 gerade Tabellenzeiger-Slots, 103 Ziele, 100 benannte Event-Opcode-Ziele und drei bekannte Condition-Unterhandler.
- Nicht bestätigt: weitere Caller, Laufzeitreichweite aller Tabellenslots, konkrete Condition-Listenbytes aus der Retail-ROM und ROM-Byteidentität.
- Die exakte Retail-US-ROM ist in dieser Arbeitsumgebung nicht vorhanden.

## Reproduktion

```sh
python3 projects/lufia2/tools/field_condition_dispatch_table.py
```

Erwartete Zusammenfassung: `128 even table indices, 103 unique targets; 100 targets join to named event handlers, 3 to direct C handlers, 0 unmatched; 0 lack a C route.`
