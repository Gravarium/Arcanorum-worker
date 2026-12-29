# Feld-Event-VM: Ausführung, Pointer und Timer

**Arbeitsstand:** statische Quellcodeanalyse  
**Belegstufe:** Implementierungsdetails im lokalen decomp-Projekt nachvollziehbar; vollständige Übereinstimmung mit US-ROM und alle ROM-Datenwerte hier nicht neu verifiziert. Kein Emulator- oder Spieltest in dieser Arbeitseinheit.

## Kernergebnis

Feld-Events laufen über eine eigene VM in Bank $80. Der Interpreter liest ein Opcode-Byte an der aktuellen Skriptposition, multipliziert es mit zwei und lädt den Handler-Zieloffset aus der Sprungtabelle bei $80:E5A4. Danach führen spezialisierte Handler Parameterlesen, Zustandsänderungen, Sprünge, Warte-/Yield-Verhalten oder ein Handoff an noch nicht in diesem Interpreter behandelte native Routinen aus.

Die Feld-VM ist kein einzelner einfacher „Textskript“-Interpreter: Ihre Handler delegieren in Objekt-, Actor-, Party-, Szenensteuerungs- und Kartenlogik. Dieselben Skriptoperanden können außerdem an Eventslots gebundene Variablen verwenden. Die Battle-VM hat einen separaten Dispatchpfad.

## Belegte Ausführungsstruktur

| Teil | Beobachtung aus Source |
|---|---|
| Dispatch | `Lufia2FieldDispatchEventOpcode` erwartet CPU-Kontext in Bank $80, A8, X16, Dezimalmodus aus, DP=0 und zulässigem Stackbereich. Es ruft den Byte-Reader als Child auf und liefert anschließend den indirekten Zieloffset aus der Tabelle bei $80:E5A4 zurück. |
| Opcode-Index | Der Opcode wird als 8-bit Wert behandelt; `PrepareEventOpcode` berechnet den Tabellenoffset `opcode * 2`. |
| Run loop | `EventRunScript` liest den nächsten Byte, wählt den Handler und interpretiert die Handler-Rückgabe: NEXT setzt fort, END und YIELD beenden den aktuellen Durchlauf, alle übrigen Flows geben einen Handoff-PC zurück. |
| Arbeitsbudget | `EVENT_OPCODE_LIMIT` ist 4096. Handler mit großen Nebenwirkungen addieren zusätzlich 63 oder 255 Einheiten zu `run.total`; beim Erreichen des Limits wird an die Originalroutine bei $80:CC3F übergeben. Das ist ein Schutz-/Ausführungsbudget im Port, kein nachgewiesenes Spiel-Limit pro Skript. |
| Eventslots | `EVENT_SLOT_COUNT` ist 8. Timerwerte und Pointer liegen laut internen Konstanten bei $7F:D18C und $7F:D134. Timer werden in `RunEventTimerBody` pro Slot geprüft; fällige Scripts werden fortgesetzt. |
| WAIT | Opcode $11 liest einen Byte-Wert, markiert den Slot-Timer mit Bit 7 und speichert die Fortsetzungsadresse (Y und DB) im Slotpointer. Liefert YIELD, damit der Scriptlauf für diesen Tick endet. |
| END | Der END-Handler disarmt den aktuellen Slot, indem er das Timerbyte aus dem Direct-Page-Slotindex speichert, und liefert END. Mehrere Opcode-IDs teilen sich laut Enum diesen Handler. |
| Script-Pointer | Byte-Lesen inkrementiert Y; beim Überlauf in den Bereich außerhalb des Bankfensters wird die Eventbank erhöht und Y auf $8000 gesetzt. Rückwärtslesen vermindert analog die Bank, wenn Y unter $8000 fällt. |
| Word-Operanden | Zwei Bytes werden low byte first gelesen; danach wird M auf 16-bit gesetzt. |
| Relative GOTO | `Lufia2EventGoto` liest ein Wort, addiert es zur Event-Skriptbasis und setzt die Eventposition. Ein nicht genommenes GOTO-Ziel wird mit zwei Byte-Leseoperationen übersprungen. |
| Variablen | Der Reader erkennt Slotvariablen: $C0-$DF beziehen sich auf Variablen 0-$1F des aktuellen Slots. Die Value-Operandroutine behandelt außerdem $A0-$BF als Variablenreferenz; genaue Operandklassen müssen je Handler betrachtet werden. |

## Opcode- und Handlerumfang

Die Enum-Tabelle in `field/event_script_internal.h` führt Handlerziele mit Opcode-Kommentaren. Der Dispatch in `field_event_script.c` routet zusätzlich Gruppen an spezialisierte Module:

- Kartenobjektregionen und Objektflächen: `field_event_object_region.c` / `field_event_object_area.c`
- Parteiaktualisierung und Ebenenzentrierung: `field_event_actor_refresh.c`
- Szenensteuerung: `field_event_control_script.c`
- Fork/Fork-if und Scriptfluss
- Actor-, Objekt-, Positions- und Bewegungsoperationen: `field_event_actors.c`
- Zell-, Flag-, Objekt- und Kartenbedingungen: `field_event_conditions.c`
- Punkt-/Koordinaten- und Feldoperationen in weiteren `field_event_*.c)-Modulen

Die Enum hat viele symbolisch benannte Einträge, aber einige Handler heißen absichtlich nur `EVENT_OP_XX`. Das ist ein Zeichen für noch ungeklärte Bedeutung, nicht für fehlende Dispatchmechanik. Handlernamen sind interne Arbeitsbezeichnungen und nicht automatisch Spielbegriffe.

## Wichtige Zustands- und Bitbreitenregeln

- Der Interpreter modelliert CPU-Bitbreiten und Statusflags über `Lufia2CpuState`; seine Guards geben an nicht unterstützten CPU-Kontexten an die originale Laufzeitadresse ab.
- Die Eventposition besteht praktisch aus Y plus Eventbank/DB-Zustand; Fortsetzung und Wait speichern beide Teile.
- Opcode- und Operandbytes werden 8-bit gelesen. Wortoperanden sind 16-bit little-endian.
- Das Skriptfenster ist $8000-$FFFF; Bankwechsel werden im Reader explizit nachgebildet. Der Handler- und Operandpfad muss daher mit Cross-bank-Skripten rechnen.
- Ein Handoff bedeutet: Der untersuchte native Pfad übernimmt an der angegebenen Adresse. Es bedeutet nicht automatisch, dass der Opcode im Original unbekannt oder unsupported ist.

## Quellen

- `lib/lufia2-decomp/src/field/field_event_script.c`: opcode-handler dispatch, loop, Wait/End, GOTO und Timerlauf
- `lib/lufia2-decomp/src/field/field_event_reader.c`: Byte-/Wortleser, Bankwechsel und Pointersetzung
- `lib/lufia2-decomp/src/field/field_event_pointer.c`: Veröffentlichung der laufenden Eventposition
- `lib/lufia2-decomp/src/field/event_script_internal.h`: Tabellen-Handlerzuordnung, Slot- und Budgetkonstanten
- `lib/lufia2-decomp/docs/DECOMP_STATUS.md`, Abschnitt „Literal VM opcode dispatch prefixes“: dokumentierter Präfixvertrag $80:CC35 bis Dispatch bei CC3F. Der dort beschriebene Differentialcheckpoint belegt den geprüften Präfix, nicht die Vollständigkeit aller Eventskripte.

## Offene Punkte

1. Original-ROM-Tabellenbytes und alle Handlerziele erneut gegen die exakte US-ROM-Prüfsumme verifizieren; sie waren in dieser Arbeitseinheit nicht lokal verfügbar.
2. Jedes Opcode-Byte mit Operandlayout und Zustandswirkung in ein vollständiges Ledger überführen; unbekannte Handlerbezeichnungen beibehalten, bis Code-/Datenbelege reichen.
3. Eventscript-Datenquellen und Pointerketten mit Map-/Objekttriggern verknüpfen, damit die statische VM-Abdeckung zu konkreten Spielereignissen wird.
4. Save-/Persistenzpfade der Eventflags und Slotzustände separat prüfen; ein Feld in WRAM ist nicht automatisch dauerhaft gespeichert.
5. Zusammenhängende Tests/Builds nach einer konkreten semantischen Änderung ausführen; dieser Bericht dokumentiert eine lesende Analyse und beansprucht keinen neuen Build.

## Fazit

Die vorhandene Implementierung modelliert bereits zentrale Mechanik einer mehrslotigen Feld-Event-VM: bankübergreifendes Lesen, Dispatch, relative Kontrollflüsse, Slotvariablen, Timer und Yield/End. Die offene Arbeit liegt vor allem darin, alle Opcode-/Operandverträge und Datenquellen systematisch zu verknüpfen und bestätigte Original-ROM-/Laufzeitpfade klar von reiner Sourceabdeckung zu unterscheiden.
