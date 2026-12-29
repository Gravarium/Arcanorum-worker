# Quests und Storyfortschritt: Flags, Bedingungen und Zuordnung

## Geltungsbereich und Quellstand

Diese Notiz fasst den questrelevanten Event-/Dialog-Unterbau zusammen. Sie ist **kein vollständiger Katalog der Haupt- und Nebenquests**: Im aktuellen Workspace fehlen die ROM-Bytes und ein Karten-/Textdump, der einzelne Bedingungen und Folgen mit Ortsnamen verbinden würde.

Geprüfter Quellstand: `Lufia2SNESRecomp` `8c0c315d036ce38f48c18c1c766c78c7082e180b`, Submodul `Lufia2Decomp` `91041650eadc44c80801a24eca026ecf43689590`. Die genannten Referenzfunktionen werden im Decomp-Funktionsindex als geprüft ausgewiesen. Diese Arbeit hat keinen Original-ROM-Durchlauf ausgeführt.

## Zwei getrennte Flagbereiche

| Ebene | Adresse | Belegter Zweck und Zugriff |
|---|---|---|
| Allgemeine Eventflags | `$7E:077E` | `WRAM_EVENT_FLAGS`. Die Text-VM prüft Flags über Opcode `$15` und setzt/löscht über `$1A/$1B`. Der Index wird in Byte `n >> 3` und Bit `n & 7` zerlegt; die Bitmaske kommt aus einer ROM-Tabelle ab `$80:BE45`. Das ist der relevante Nummernraum für Dialog-/Storyabfragen. |
| Feldskriptflags | `$7F:D100` | Die Feld-Event-VM greift bitweise auf diesen Bereich zu. Bedingungen können ein Flag lesen und springen; Eventbefehle setzen bzw. löschen Flags. |
| Feldskriptbedingungen | `$7F:D19A` | Arbeitsresultat einer Eventbedingung; Bit 7 steht in der internen VM-Konvention für wahr. Es ist kein Storyflagbereich. |
| Globale Feld-Eventvariablen | `$7F:D074` | Werte, die Event-VM-Operanden als Variablen adressieren können. Sie dürfen nicht ohne Lebensdauer-/Resetbeleg als dauerhafte Questflags interpretiert werden. |
| Eventslot-Variablen | `$7F:D15C` | Vier lokale Werte je Skriptslot in Stride 8. Aufruf-/Rückkehrpfade sichern lokale Variablen und Bedingungen in Call-Frames. |

Die Adressen und getrennten Zugriffe sind quellseitig bestätigt. Welche konkrete Flagnummer ein Kapitel, eine Person, ein Schatz oder ein Rätsel abbildet, ist ohne die jeweiligen Skript-/Textdaten unbekannt. Feldskriptflags werden beim dokumentierten selektiven Karten-Eventreset nicht direkt gelöscht; daraus lässt sich keine generelle Persistenzregel über alle Start-/Ladepfade ableiten.

## Bedingungs- und Verzweigungspfad

Der Feld-Eventdispatcher liest ein Opcodebyte und indiziert damit die Handler-Tabelle ab `$80:E5A4`. `Lufia2FieldRunEventScript` läuft den Handler, bis der Handler fortsetzt, beendet, wartet oder an einen anderen Ausführungspfad übergibt. Ein `goto` liest einen 16-Bit-Little-Endian-Offset, addiert ihn zur 24-Bit-Skriptbasis und setzt den Skriptzeiger neu; bei nicht genommenem Branch wird der zweibyte Zieloperand übersprungen.

Die analysierten Condition-Handler testen unter anderem:

- ein gesetztes/gelöschtes Feldskriptflag;
- Leader auf einer Position oder innerhalb einer Box;
- Zellen-/Tilebits an Koordinaten, in einer Box oder in einer Condition-Liste;
- passende Objekte bzw. Objekttypen an einer Position oder innerhalb eines Bereichs;
- Positions- und Tilevergleiche sowie Eventvariablen.

Der gemeinsame Resultpfad speichert Operand und Bedingungsbyte in den Eventslot. Branchhandler entscheiden auf Basis des Resultats, ob sie den relativen Sprung ausführen oder dessen Operand überspringen. Das belegt die Mechanik für Questbedingungen, verrät aber keine konkrete Questbedingung ohne die jeweilige Karte.

Dialog-/Szenentexte besitzen eine eigene VM: Opcode `$15` verzweigt bei gesetztem allgemeinen Eventflag; `$1A` und `$1B` setzen bzw. löschen dieses Flag. Die Text-/Partykommandos können zusätzlich Besitz oder Anzahl eines Items, Gold, Objektbits, Gruppenmitglieder und weitere Zustände prüfen oder verändern. Deshalb muss eine Storykette von der Kartenaktion durch Eventaufruf, Textscript, Flag-/Itemänderung und Folgeaufruf verfolgt werden; eine Dialogzeile allein reicht als Beleg nicht.

## Was bisher für konkrete Inhalte belegt ist

- Frühere USA-ROM-Prüfungen im Projekt haben 242 gültige Kartenkopf-IDs (0–241), 146 Karten mit Eventblock und 825 Verweise in Karten-Eventlisten erfasst. Diese Zahlen sind Bestandsergebnisse und keine Orts-/Questzuordnung.
- Vorhandene Notizen dokumentieren ein Originalspielbeispiel aus der Secret Skills Cave: Tutorialtexte, Arrow-Schalter/Brücke, Säule/Bodenplatte/Tür und beobachtete Resetfolgen. Die Einzelheiten stehen unter [Ereignisse und Rätsel](events-and-puzzles.md). Es ist kein Beleg für die allgemeine Persistenz aller Storyflags.
- Die Arek-Spur enthält eine externe Indexreferenz auf einen späteren Storyflag-/Talk-Eintrag, aber keine lokale ROM-Bestätigung oder Sprecheridentifikation. Siehe [Arek-/Schreinbefund](arek-and-arek-daos-shrine.md).

## Zuordnungsformat für jede Quest

Jede konkrete Quest oder jedes ortsgebundene Rätsel erhält erst nach der Skriptverknüpfung einen eigenen Belegsatz:

1. Karten-ID, Karten-/Szenenname und ROM-Fassung;
2. Eventblock, Listen-Kontext, Schlüssel/Trigger-ID und tatsächlicher Aufrufer;
3. Text-/Eventskriptstart samt Bank und relativen Zeigern;
4. benötigte Flags mit getrenntem Nummernraum, Items, Party-/Statusbedingungen und Ortsbedingungen;
5. Branches für Erfolg, Fehlschlag, Wiederholung und bereits erledigten Zustand;
6. Zustandsänderungen, sichtbarer Dialog, Objekte, Items, Gruppe und nächste Szenen;
7. Belegquelle: C-Ablauf, ROM-Daten, Originalbeobachtung und Regionsvergleich jeweils separat.

Solange einer dieser Belege fehlt, wird die Kette als teilweise oder offen markiert. Es werden keine Questnamen oder Originalflagnummern aus plausiblen Erzählmustern abgeleitet.

## Nächste Schritte

1. USA-ROM erneut bereitstellen bzw. lokal verfügbar machen, damit Karten-Eventlisten und Text-/Szenenrecorddaten konkret geparst werden können.
2. Karten-IDs mit vorhandenen Projektdaten in Ortsnamen auflösen; danach pro Karten-ID Event- und Szeneneinstieg erfassen.
3. Eventflag- und Textflagleser/-schreiber vom konkreten Opcode bis zum jeweiligen Datenoperanden verfolgen und gleiche Nummern nur dann zusammenführen, wenn die VM dies belegt.
4. Eine Questkette pro belegtem Map-/Dialogcluster erstellen und Voraussetzungen, Wiederholungen und Folgen bis zu Save-/Resetpfaden nachweisen.
5. USA/Japan/Deutschland getrennt vergleichen; keine globale Regel aus einer einzelnen Region ableiten.

## Fundstellen

- `src/field/event_script_internal.h`: `EVENT_SCRIPT_FLAGS`, Slot-, Variablen- und Condition-WRAM-Konstanten.
- `src/field/field_event_script.c`: Eventbyte/-wort-Leser, relativer Goto, Flagbit-/Eventslot- und VM-Dispatcherpfad.
- `src/field/field_event_conditions.c`: Flag-, Leader-, Objekt-, Zellen- und Listenbedingungen.
- `src/system/system_flag_read.c`: allgemeine Eventflag-Bitadresse/-maske und Test bei `$80:BE1E`.
- `src/text/text_engine.c`: Textopcode `$15` und Flagmutation `$1A/$1B`.
- `src/text/text_conditions.c`, `src/text/text_party_commands.c`: Dialogbedingungen und questrelevante Party-/Item-/Gold-/Objektaktionen.
- `src/field/field_event_triggers.c`: Trigger am Probe- und Positionspfad.
- `docs/FUNCTION_INDEX.md`: Adress- und Verified-Index der genannten Routinen.

## Feldskriptzustand: Flagnummer und acht Ausführungsslots

Der Feldskript-Flagraum `$7F:D100` wird direkt aus dem Operand `n` adressiert: Byteindex ist `n >> 3`, Bitmaske ist `1 << (n & 7)` (die konkrete Maske wird aus `$80:BE45` gelesen). Opcodefamilien `$01/$0C` verzweigen bei gesetzt/gelöscht; `$08/$09` setzen/löschen. Diese Nummern gehören zur Feldskript-VM und sind nicht automatisch dieselben wie die allgemeinen Text-/Eventflags bei `$7E:077E`.

Die Event-VM hat acht laufende Slots. Der belegte Speicherzusammenhang ist:

| Zustand | Basis / Layout | Belegter Zweck |
|---|---|---|
| Resume-Zeiger | `$7F:D134`, 3 Bytes pro Slot | 16-Bit-Zeiger plus Bankbyte; `EventSleep` legt den Fortsetzungspunkt hier ab. |
| Slot-Bits | `$7F:D14C`, 1 Byte pro Slot | Bedingungsbyte; Handler `$19` prüft Bit 7. |
| Slotvariablen | `$7F:D15C + 8*v + slot`, `v=0..3` | Vier 8-Bit-Werte pro Slot, mit 8-Byte-Stride zwischen Variablen. |
| Timer/armed | `$7F:D18C`, 1 Byte pro Slot | Bit 7 markiert armed; Bits 0–6 tragen den Framewert. `$00`-Ende disarmt den Slot; Wait setzt Bit 7 und speichert den Resume-Zeiger. |
| Gemeinsames Condition-Arbeitsbyte | `$7F:D19A` | Temporäres Ergebnis der Condition-Prüfung; Bit 7 bedeutet wahr. |

Quellbasis: `event_script_internal.h` Konstanten; `field_event_script.c` `Lufia2EventSleep`, `EventOpEnd`, Flaghandler und Condition-Speicherpfad. Die Tabellen belegen die VM-Speicherstruktur, aber nicht, welche konkreten Story-/Questflags in einer bestimmten Szene benutzt werden oder welche dieser Bereiche über jeden Reset-, Kartenwechsel- oder Save/Load-Pfad erhalten bleiben. Das bleibt ein separater Laufzeit-/Callerpfad.
