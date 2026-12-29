# Lufia II – Projektstand und Quellen

Stand: 2026-12-29  
Arbeitsbereich: `Gravarium/Arcanorum-worker/projects/lufia2/`  
Arbeitsbranch: `codex/lufia2-project-area-20261120`

Diese Seite ist der zentrale Einstieg in den fortlaufenden Audit. Sie hält fest, was tatsächlich im Walker-Arbeitsbereich liegt, worauf die Analyse basiert und welche Aussagen noch offen sind.

## Ziel und Grenzen

Ziel ist eine belegte technische Spezifikation der rekonstruierbaren Spielsysteme als Grundlage für ein später eigenständig programmiertes Spiel. Das ist derzeit kein fertiggestellter PC-Port und keine Behauptung einer vollständigen 1:1-Rekonstruktion. Ergebnisse aus portablen C-Routinen werden nicht automatisch als Original-Laufzeitbeobachtung ausgegeben.

Jeder Bericht soll Fakten, Schlussfolgerungen und offene Punkte trennen. Keine vermeintlichen Originalwerte ergänzen, wenn die Belege fehlen. Keine Original-ROM, extrahierten Grafiken, Musik, Texte oder sonstige Spieldaten in diesem Bereich ablegen. Quellenherkunft und verwendete Projektstände bleiben sichtbar dokumentiert.

## Arbeitsbasis und Herkunft

Der lokale Analysecheckout war:

- Recompiler: `https://github.com/Cellenseres/Lufia2SNESRecomp`
- Decomp-Submodul: `https://github.com/Cellenseres/Lufia2Decomp`
- Platform-Submodul: `https://github.com/Cellenseres/snesrecomp-platform`

Die geprüften lokalen Revisionen waren:

| Bestandteil | Revision |
|---|---|
| `Lufia2SNESRecomp` | `8c0c315d036ce38f48c18c1c766c78c7082e180b` |
| `lib/lufia2-decomp` | `91041650eadc44c80801a24eca026ecf43689590` |
| `lib/snesrecomp-platform` | `25dc98101fa9fdc1aead9c8c0c75c154cf1958b6` |

Der Walker-Bereich enthält eigene Audit-Berichte und verweist laut Projektinventar per gepinntem Git-Submodul auf den Recompiler-Clone unter `reference/Lufia2SNESRecomp`; die Decomp- und Platform-Pins sind darin nachvollziehbar. Damit bleibt die Quellherkunft sichtbar, statt den Recompiler- oder Decomp-Code als selbst geschrieben auszugeben. ROM-Ressourcen werden nicht in den Bereich kopiert. Die Quellprojekte beschreiben selbst, dass die portable C-Rekonstruktion kein wiederherstellbarer Original-C-Quelltext und keine assemblierbare Disassemblierung ist. Sie modelliert Spielabläufe und CPU-/Speicherverträge für Recompiler und Werkzeuge.

## ROM- und Laufzeitstatus

Das README des Walker-Bereichs führt für die unterstützte USA-Fassung SHA-1 `A89931C1F29B161B8BE717DFAB4A4ADB54B42B84` und SHA-256 `7C34ECB16C10F551120ED7B86CFBC947042F479B52EE74BB3C40E92FDD192B3A` bei 2.621.440 ROM-Datenbytes an. Für den zuletzt geprüften lokalen Workspace lag jedoch keine `.sfc`- oder `.smc`-Datei und keine vollständige extrahierte Spielressourcenbasis vor. Frühere Uploads in einem Chat sind nicht automatisch Dateien im Workspace. Die Kennungen werden deshalb als im README dokumentierte Referenz geführt, nicht als in diesem Workspace erneut berechnete Prüfsumme.

Die bisher dokumentierten Ergebnisse stammen aus gepinntem C-Quellcode und dessen Funktionsindex. In den jüngsten Audit-Arbeitsschritten wurden keine Original-ROM- oder Spiel-Laufzeittests durchgeführt. Der Funktionsstatus `verified` im Referenzprojekt ist nicht gleichbedeutend mit einem in diesem Auftrag erneut ausgeführten Laufzeittest.

## Vorhandene Ergebnisberichte

- [Audio- und Soundtreiberpfade](research/audio-system.md) – Boot- und Transferablauf, Ports, Queue und Reset; konkrete Track-/ID-Bedeutungen offen.
- [Initialisierung, Reset und Wiederherstellung](research/initialization-and-resets.md) – unterschiedliche Resetpfade und belegte Speicherbereiche; keine unbelegte globale INI-Analogie.
- [Kampf](research/battle.md) – Dispatch bis zu Treffer-/Ressourcenwirkungen; die hier beschriebenen Grenzen und Party-/Gegner-Slots sind quellbezogen.
- [Poker](research/poker.md) – Sitz-/Runden-/Hand-/Guthabenpfade; sichtbare Originalbezeichnung und Payload nicht bestätigt.
- [Brettspielmodul](research/board-game.md) – 25 Zellen, Linien, Rundenzustand und Einsatzpfad; sichtbare Originalbezeichnung und Startdaten offen.
- [Card-Table-/Spaltenpfad](research/card-table.md) – Walzen-/Spaltenähnlicher Pfad, Auswahl, Treffer und Auszahlung; sichtbarer Spielname sowie ROM-Payload offen.

## Abdeckung laut aktuellem Arbeitsstand

Teilberichte existieren für Audio/Boot, Reset- und Wiederherstellungspfade, ausgewählte Kampfpfade und mehrere optionale Tisch-/Minispielmodule. Die Detailtiefe ist je System unterschiedlich. Die folgende Gesamtfläche ist noch nicht abgeschlossen:

- ROM-Layout, Header/Checksummen und Versionsvergleich USA/Japan/Deutschland
- Hauptschleife, Szenenwechsel, Weltkarte, Karten-/Gebietsdaten
- Bewegung, Kollision, Interaktion, NPCs und Dialog-/Event-VM
- Rätselbedingungen, Trigger, Gegenstände und Zustandsfortschreibung
- vollständige Kampf-, Gegner-, Zauber-, Status-, XP- und Levelpfade
- Inventar, Ausrüstung, Menüs und Persistenz: SRAM-Slots, Feldsnapshot, Record-Prüfsumme, Party-/Capsule-Pack/Unpack und Restore-Vorbereitung sind quellseitig nachverfolgt; Cursorrechnung reicht bis einschließlich $7E:3FD8; 36 prüfsummierte Bytes $7E:3FD9–$7E:3FFC haben keinen expliziten Packwriter. Der Save-Decoder schreibt Bufferoffsets 4–0x7FF, einschließlich dieses offenen Tails bei 0x7D9–0x7FC. Das Save-Menü lädt vorher belegte Slots in diesen Buffer; Erhalt des letzten Preview-Inhalts bis zum Save ist plausibel, Zwischenwriter offen. Record-Unterfelder und mehrere Handoffs offen. Der Originalpfad nutzt SRAM, keinen INI-Dateipfad.
- PC-Port-Konfiguration separat: vorhandene `config.ini` bleibt bei der Default-Erzeugung erhalten; Launcherannahmen und einzelne UI-Optionen schreiben sie später gezielt. `platform.ini` wird für VSync gelesen/bei Fehlen erstellt. `Ctrl+R` lädt den frühen Power-On-Snapshot, kopiert SRAM vorher/nachher und ruft keine Datei-/Configpersistenz auf. Das gepinnte `recomp-ui` enthält einen Restore-Defaults-Modalpfad plus Lufia-Feature-Reset, aber der aktuelle Host setzt keinen `default_settings`-Pointer; deshalb versteckt das Modell die Schaltfläche. Startup migriert `saves/lufia2.srm` per Kopie nach `saves/save.srm`, aber nur wenn das generische Ziel fehlt; Quelle bleibt erhalten. Der japanische Runtime-Root `saves/japan` ist getrennt. Settings-Reset und `Ctrl+R` bleiben getrennte Pfade. Details: [pc-config-and-reset.md](research/pc-config-and-reset.md).
- Kapselmonster, Gruppenlogik und belegbare Partygrenzen
- Grafik-/Animationsdaten und vollständige Audiozuordnung
- Ancient Cave und prozedurale Auswahl-/Generierungspfade
- Arek: Intro-Auftritt, weitere Code-/Text-/Assetreferenzen und mögliche ungenutzte Pfade; bislang nicht nachgewiesen, dass er später im Spiel vorkommt
- offene dynamische Laufzeitpfade, die der statische Quellstand allein nicht klärt

## Nächste Arbeit

1. Die offenen 36 Recordtailbytes (`$7E:3FD9–$7E:3FFC`) sind auf direkte symbolische Bufferwriter geprüft: keiner wurde gefunden. Indirekte Alias-/Pointerwriter und die genaue Bedeutung des Preview-Tails sind weiterhin offen; der explizite Save-Pack-Cursor endet bei `$7E:3FD8`.
2. Der Restore-Defaults-Modalpfad im gepinnten `recomp-ui` und seine Lufia-Overlay-Änderungen sind verfolgt. Der Button ist im aktuellen Lufia-Host wegen fehlendem `default_settings` verborgen; offen bleibt, ob dies absichtlich ist oder eine Integrationserwartung fehlt. Keine Hostmechanik geändert.
3. Kampf-Audit bis zur Turnqueue-/Actionrecord-Auswahl erweitert: `$81:C254` erzeugt Enemyturns, `$81:890A` konsumiert sie, `$81:A79A` routet über `$85:CDD0`/`$85:CDFA` (first-set-bit + Seitenoffset, Pointertable `$85:9EEC`, 12-Byte-Copy) zu `$81:B1C9`; Recordfelder `$4A/$50` führen über `$81:FCE2` und `$81:FAC9` zur `$85:B452`-VM; Operanddecoder für 16-Bit-Literal/Variablendeskriptor, Bit-7 global/lokal, globales WRAM und zwei Battler-Lokalbasen ergänzt; danach `$81:A832`/`$81:A867`. Actor-/Pointerindex und die sechs 12-Byte-Enemy-action slots samt Reorder/Targetremap sind jetzt dokumentiert. Ohne ROM-/gamedata-Bytes bleiben die $85:9EEC-Pointerwerte, Feldsemantik und konkrete Gegner-Aktionen offen.
4. Pro Bericht angeben, welche Referenz vorlag und ob Laufzeit geprüft wurde; abschließend eine Abdeckungsmatrix erstellen.

Der Auftrag ist aktiv. Die vorliegende Dokumentation ist Zwischenstand, keine Abschlussbehauptung.

## Neuester Befund: Party-Zielarray

Im gepinnten Decomp-Checkout wurde der Zielrecordpfad statisch bis zum fünften Parteizielslot verfolgt. Vier Slots werden aus regulären Party-Recordpointern befüllt; Slot 4 wird beim Abschluss des Aufbaus auf unavailable gesetzt und im geprüften Ziel-/Battle-C-Code nicht wieder freigeschaltet. Das identifiziert den Slot nicht als Kapselziel. Der Bereich ist in `research/battle.md`, `research/capsule-monsters.md`, `PLAN.md` und `HANDOVER.md` dokumentiert. Es gab hierbei keinen ROM- oder Laufzeittest.

## Quellenkorrektur

Die URL des Plattform-Submoduls lautet `https://github.com/Cellenseres/snesrecomp-platform`; der geprüfte Gitlink-Pin bleibt `25dc98101fa9fdc1aead9c8c0c75c154cf1958b6`. Die exakten Repositories und drei Commitpins stehen in [SOURCE-CHECKOUT.md](SOURCE-CHECKOUT.md).


## Neuester Save-/Restore-Befund

Der Restore ruft `$81:EC56` (`Lufia2InitializeDefaultRecords`) vor der Prüfsumme auf. Bei Prüfsummenfehlern wird der Saved-State nicht entpackt; Default-Recorddaten waren zuvor initialisiert, anschließend wird die 16-Bit-Prüfdifferenz nach `$09F0` geschrieben. Bei gültigem Save folgen Field-/Item-, sieben Party-, Capsule- und Tailübertragungen sowie aktive Party-Pointer-Nachchecks. Die sieben Partychecks vergleichen EXP (3 Byte ab `$5F`) mit dem nächsten Levelschwellwert (3 Byte ab `$62`); EXP ≥ Schwelle bei Levelbyte ungleich 99 zählt als Mismatch und kann erneute Defaultinitialisierung auslösen. Die Defaultlöschung über WRAM-Port `$2180` beginnt bei `$09F0` und umfasst `$07E8` Bytes, getrennt vom Savebuffer. Quellbelege und Reihenfolge: [menus-and-save.md](research/menus-and-save.md). Direkte symbolische Suche fand keinen Writer in die finalen 36 Savebytes; vollständige indirekte Alias- und Laufzeitprüfung steht aus. Nach diesem Audit-Schritt wurde `cmake --build build/linux --parallel 2` im gepinnten Checkout erfolgreich abgeschlossen; es gab keine C-Codeänderungen. Kein ROM-/Spiel-Laufzeittest in diesem Schritt.


## Neuester Befund: Feldkontakt- und Weltkarten-Kampfübergang

Der Kampf-Audit umfasst jetzt die Call-Reihenfolge vom Feldactor-Kontakt bzw. Player-Native-Service bis zum Battle-Kern und die davon getrennte Weltkarten-Encounter-Kette. Battle-Source $FF ist im Encounter-Loader ein Sonderfall; Source 0 und andere Nichtnullwerte laufen über andere Setupzweige. Die WRAM-Bytes $7FF8A0–$7FF8A5 werden in Feld- und Weltkartenphasen unterschiedlich verwendet, weshalb die Reports nur belegte Caller-/Reader-/Writerrollen festhalten. Fundstellen, Abzweige und offene Bedeutungen stehen in [research/battle.md](research/battle.md). Statisch aus den gepinnten C-Quellen geprüft, ohne aktuelle ROM-Binärdatei oder Originalspiel-Laufzeittest.


## Neuester Befund: Battle-Resultatbyte und Exitkontrolle

Der Resultatbyte-Pfad wurde von den Outcome-, Präsentations- und Collective-Action-Schreibern bis zu Hauptloop, Fade und Feld-/Weltkartenrückkehr verfolgt. Die Werte 0, 1 und 2 steuern unterschiedliche Zweige; sie sind nicht als ein einfacher Wahrheitswert belegbar. Die Leser-/Schreiberliste und noch offene Semantik stehen in [research/battle.md](research/battle.md). Statischer Quellbefund aus den gepinnten Revisionen, keine ROM-Ausführung und kein Originalspiel-Laufzeittest.


## Neuester Befund: Post-Loop, Belohnungen und Session-Exit

Die Callkette vom Battle-Entry über Mainloop und Resultatbyte bis zu Belohnungen, Post-Loop, BattleExit und Session-Cleanup ist dokumentiert. Resultatbyte 0 führt in den BattleResults-/Rewardpfad; Nichtnull überspringt diesen Call, teilt aber den nachfolgenden Battle-Exit. Der Feld- und Weltkarten-Caller setzt danach seine eigene Rückkehrlogik fort. Verbleibende Semantik-/Erreichbarkeitsfragen stehen in [research/battle.md](research/battle.md); kein ROM-/Laufzeittest.


## Neuester Befund: Post-Loop-Status und Encounter-Persistenz

Die beiden Cleanup-/Persistenzhelfer nach dem Battle-Mainloop sind jetzt bis zu ihren Schreibwirkungen untersucht. $85:EDBB lässt in sieben Charakterstatuswörtern nur Bitmaske $0005 übrig und nullt $10EE; die Bedeutungen bleiben datenabhängig. $85:EEA1 speichert für Sourcewerte außer 1/$FF sechs überlebende Gegnergruppen plus Flagbyte in einen Encounterrecord mit 10-Byte-Stride. Details und Grenzen: [research/battle.md](research/battle.md). Statischer Quellbefund, kein ROM-/Laufzeittest.


## Neuester Befund: Battle-Setup-/Exit-Menüpersistenz

Das Setup-/Exit-Paar für Battle-Submenuzustand ist dokumentiert: ein 28-Byte-Puffer speichert sieben temporäre 7-Byte-Slots als je vier Bytes; Load und Store verwenden Nibble-Differenzen. Zusätzlich nullt $85:EDDB 16 Bytes ab Offset $15 in jedem belegten Battle-Partyrecord, bei Setup und Exit. Die sichtbare Feldsemantik bleibt offen. Details: [research/battle.md](research/battle.md); statischer Quellbefund ohne ROM-/Laufzeittest.


## Neuester Befund: Encounterrecord-Rundreise und Source-Gates

Die 10-Byte-Encounterrecordtabelle ab $7FF756 wurde writer-/readerseitig verbunden. Source 0 lädt den Resource-Slot direkt; Source 1–254 generiert temporär Slot 0; Source $FF nutzt einen Special-Encounter-Payload. Der Post-Loop speichert Restgruppen nur bei Source ungleich 1/$FF. Da die Weltkarte Source 1 setzt, schreibt dieser Post-Loop für Weltkartenkämpfe keine Restgruppen in die Slot-Tabelle. Ob Resource-Slots anderer generierter Quellen später als Source 0 gelesen werden, bleibt offen. Details: [battle.md](research/battle.md) und [world-map-and-encounters.md](research/world-map-and-encounters.md).


## Neuester Befund: Feld-Actor-Encounter-Roundtrip geschlossen

Der Source-0-Read-/Write-Pfad ist einem konkreten Feld-Actor-Flow zugeordnet: Reveal wählt Actor-ID−$50 als Slot, Feldkontakt schreibt bei Direct Page 0 Source 0 und dieselbe Resource, der Battle-Loader lädt diesen Slot direkt und der Post-Loop schreibt Restgruppen zurück. Das ist eine statische Pfadzuordnung, keine Laufzeitgarantie für erneute Actorsichtbarkeit/-nutzung. Weltkarten-Source 1 und Scriptbattle-Source $FF bleiben getrennt. Details: [battle.md](research/battle.md) und [world-map-and-encounters.md](research/world-map-and-encounters.md).


## Neuester Befund: Feld-Actor-Zustand nach dem Kampf

Die Rückkehrkette nach Source-0-Feldkampf ist weiter verfolgt: Type 1 spielt $099D; Actor-ID wird aus Resource+$50 wiedergefunden; Type 2 erhält Timer 2/Flag $10; andere Types verstecken den Actor über Statebit $04/Flagbit $20 und Map-Occupancy-Clear. Ein späterer Reveal löscht die Hidebits und generiert den Encounter-Slot erneut. Konkrete Reveal-Trigger und sichtbare Contact-Class-Bedeutungen bleiben offen. Details: [battle.md](research/battle.md) und [field-and-collision.md](research/field-and-collision.md).


## Neuester Befund: Type-2-Encounter-Sperre

Die Type-2-Rückkehr setzt ActorFlag $10; der Touch-Overlap-Check verwirft Actor bei Flagmaske $14. ActorPrimaryActionCore löscht $10 zu Beginn des nächsten Primary-Action-Laufs. So ist eine Kontaktsperre bis zu diesem Lauf belegt. Primary-Timer 2 wird mitgeschrieben, seine Dauer-/Ticksemantik bleibt offen. Details: [battle.md](research/battle.md) und [field-and-collision.md](research/field-and-collision.md).
