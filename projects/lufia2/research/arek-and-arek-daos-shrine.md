# Arek und Arek-Daos-Schrein: Befundlage

## Fragestellung

Taucht Arek nach dem Intro als Figur, Dialog, Gegner oder auslösbarer Inhalt erneut auf? Gibt es Hinweise auf nicht verwendete Arek-Inhalte oder einen geheimen Trigger?

## Bestätigte Funde

- Im lokalen Referenzcheckout `Cellenseres/Lufia2SNESRecomp` (`8c0c315d036ce38f48c18c1c766c78c7082e180b`) nennt `ENHANCEMENTS.md` den **Arek Daos Shrine** in der Liste der authored Widescreen-Karten. Das bestätigt, dass die Recompiled-Projekt-Dokumentation diesen Ortsnamen einer Kartenabdeckung zuordnet. Es beweist weder, dass Arek dort als Figur vorkommt, noch dass ein ungenutzter Event oder versteckter Trigger existiert.
- Das Widescreen-Asset `assets/widescreen/lufia2.l2rooms` ist anhand seiner Header-Prüfung an die US-ROM mit SHA-256 `7c34ecb16c10f551120ed7b86cfbc947042f479b52ee74bb3c40e92fdd192b3a` gebunden. Es enthält Darstellungs-/Kartenmetadaten, keine nachgewiesenen Dialog- oder Eventskripte.
- `src/lufia2_map_names.c` beschreibt, dass Kartenbezeichnungen zur Laufzeit aus dem ROM-Tabellenbereich `$03:8810` gelesen und expandiert werden. `lib/lufia2-decomp/src/text/scene_text_resources.c` expandiert komprimierte Textressourcen aus der ROM. Die tatsächlichen Spieltexte und ROM-Eventtabellen sind daher nicht vollständig als Klartext im Quellcheckout enthalten.
- Eine Literaltextsuche in den verfügbaren Quell- und Dokumentationsdateien liefert keine verlässliche Inventarliste für Arek-Dialoge oder Events. Die Nennung des Schreins in der Enhancement-Dokumentation ist ein Orts-/Darstellungsbeleg, kein erzählerischer Auftritt.

## Einordnung

**Bestätigt:** Ein als Arek Daos Shrine benannter Kartenbereich ist im Recompiled-Projekt als Widescreen-Abdeckung dokumentiert.

**Nicht bestätigt:** Ein späterer Arek-Auftritt, ein NPC-/Gegnerdatensatz für Arek, ein Arek-spezifischer Eventblock, ungenutzte Arek-Assets oder ein geheimer Trigger.

**Nicht ableitbar aus fehlender Klartextsuche:** Dass Arek definitiv nicht erneut vorkommt. Dialog-/Eventdaten sind ROM-gebunden und teilweise kompakt codiert; fehlende Klartexttreffer im Quellcheckout sind dafür kein Negativbeweis.

## Nächste reproduzierbare Prüfung

1. In der exakt identifizierten US-ROM die Map-Name-Tabelle ab `$03:8810` dekodieren und die genaue Karten-ID für Arek Daos Shrine ermitteln.
2. Für diese Karten-ID den Map-Header, Eventpointerblock, Objektlisten und Text-/Szenenreferenzen auswerten. Nach Figuren-IDs, Dialogreferenzen und Bedingungen suchen, die mit Arek, Daos oder dem Intro verknüpft sind.
3. Nicht nur den Schreinkartenblock untersuchen: globale Event-/Szenenlisten und Intro-/Story-Flags nach Referenzen auf denselben Datensatz oder dieselben Triggerbedingungen prüfen.
4. Kandidaten an der ROM- und Eventdatenstruktur verifizieren. Als „geheim“ oder „ungenutzt“ erst bezeichnen, wenn Aufrufbarkeit bzw. Unerreichbarkeit durch belegte Referenzen nachgewiesen ist.
5. Falls im Original getestet wird, Schreinkarte und angrenzende Storysequenzen besuchen und beobachtete Dialoge/Trigger getrennt von statischer Analyse protokollieren.

## Grenzen des aktuellen Schritts

Die US-ROM-Datei war im aktuellen Workspace nicht vorhanden. In diesem Schritt wurden keine ROM-Bytes gelesen, keine Eventskripte ausgeführt und kein Originalspielzustand beobachtet. Deshalb bleibt die inhaltliche Arek-Frage offen.


## Neuer externer Event-/Storyflag-Hinweis (noch nicht lokal gegengeprüft)

Am 2026-12-29 wurde zusätzlich der öffentlich zugängliche Analyseindex von **Lufia Forge** geprüft:

- Repository: `TequilaJosh/Lufia-Forge`
- geprüfter Stand: `d3bbf3194b3e642b5c487ac645711fa9eed39d10`
- Fundstellen: `LufiaForge/LufiaForge/Data/Lufia2_StoryFlags.json`, `LufiaForge/LufiaForge/Data/Lufia2_Speakers.json`, `LufiaForge/LufiaForge/Core/Lufia2/L2Persistent.cs`, `LufiaForge/LufiaForge/Help/l2-cutscenes.md` und `LufiaForge/docs/lufia2/maps.md`
- Das README beschreibt Lufia Forge als ROM-Hack-Werkzeug für die US-Fassung und sagt, dass es keine Spieldaten mitliefert. Die JSON-Datei ist daher eine vom Werkzeug gepflegte Auswertung, keine unabhängige ROM-Datei oder offizielle Dokumentation.

Der Index führt genau zwei Flaglabels/-notizen mit dem String „Arek“:

| Flag | Eintrag im Index | Karten-/Eventreferenz |
|---|---|---|
| `0x7B` | „Opening: Arek sent Erim (prologue)“ | Arek-Daos-Schrein, Map `0x02`, Szene 01; die Notiz sagt, Szene 02 lösche den Flag und der Start-up-Event prüfe ihn |
| `0x59` | „Met Arek at the Tower of Truth“ | Tower of Truth 6F, Map `0xBD`, Talk-Event `0x12`; der Index ordnet dem Talk Iris' Anrede „Sir Arek“ zu und nennt spätere Prüfungen in Durale, Chaed und Dragon Mountain |


Weitere Dateien desselben externen Commits liefern ergänzenden, aber weiterhin sekundären Kontext:

- Der externe Event-Symbolindex ordnet Storyscript-Kommando `$35` dem Handler `$80:B2B1` zu. Das passt zum lokalen gepinnten Quellcode: Der Text-/Storyscript-Dispatcher nutzt Tabelle `$80:CA14`, und `text_party_commands.c` implementiert Handler `$80:B2B1` als `SetObjectLocation`. Der Handler liest Actor-ID, Ziel-Map und Start; steht der Actor auf der aktuellen Map, setzt er Actorzustandsbit `$04` und ruft `ActorClearMapOccupancy` auf. Danach schreibt er die gespeicherte Ziel-Map und Startnummer. Das bestätigt die allgemeine Versetzmechanik quellseitig. `field_session_setup.c` verknüpft sie mit dem Mapload: Die Actor-Installationsschleife durchläuft 64 gespeicherte Storyactor-Slots, vergleicht deren Map mit der aktuellen Map und stellt passende Actors mit gespeichertem Sprite und Start wieder her. Nicht bestätigt ist, dass die betreffende Storyactor-ID Arek ist.
- `Lufia2_Speakers.json` erklärt ihr Schema ausdrücklich: `sprites` sind Map-Spritecodes, `story` sind Storycharacter-IDs (`0x10–0x4F`). Unter `sprites` ist `0x4C` als „Arek“ gelabelt; unter `story` gibt es keinen Arek-Eintrag für ID `0x4C`. Das belegt im Sekundärindex nur die Sprite-/Sprecherlabel-Zuordnung, nicht den persistenten Actorrecord oder dessen Verwendung in Talk `0x12`.
- `Core/Lufia2/L2Persistent.cs` beschreibt die persistenten Storyactor-Records als IDs `0x10-0x4F`, ihre Map-/Start-/Sprite-Zustände in WRAM und Eventkommando `0x35` zum Versetzen. Es nennt Map `0x02`, Starts `0x07-0x0E` als „away“-Positionen außerhalb des Raums. Daraus folgt nicht, dass Arek selbst dort steht oder dass dort sein späterer Auftritt stattfindet.
- Die Cutscene-/Map-Dokumentation erklärt, dass Cutscenes normale Map-Events sind und die Stage Storycharacters zeigt, die laut Persistent-Records auf der Karte stehen. Das beschreibt die Werkzeugdarstellung, nicht den konkreten Zustand von Map `0xBD`, Event `0x12` in der unveränderten US-ROM.


Die Pfade wurden in dieser Nachprüfung am exakt gepinnten öffentlichen Commit korrigiert: Die Cutscene-Hilfe liegt unter `LufiaForge/LufiaForge/Help/l2-cutscenes.md`, die Map-Dokumentation unter `LufiaForge/docs/lufia2/maps.md`. Das README desselben Commits beschreibt Lufia Forge als ROM-Hack-Werkzeug und sagt ausdrücklich, dass es keine Spieldaten enthält. Der untersuchte Index ist folglich Werkzeugannotation, keine mitgelieferte Original-ROM oder offizielle Quelle.

**Vorläufige Schlussfolgerung:** Der externe Eventindex widerspricht der Annahme „Arek kommt nur im Intro vor“: Er weist später im Spiel ein Arek-bezogenes Storyereignis am Tower of Truth aus. Das ist ein belastbarer Hinweis auf ein späteres Treffen beziehungsweise eine relevante Storyszene. Der Index belegt eine spätere Arek-bezogene Talk-/Storyflag-Zuordnung und eine Iris-Zeile mit „Sir Arek“. Zusammen mit dem Spritelabel `0x4C = Arek` ist ein späteres sichtbares Auftreten plausibel, aber aus den hier ausgewerteten Sekundärindexen nicht bestätigt. Der lokale Storyscript-Handler `$35` und der Feld-VM-Opcode `$35` sind verschiedene Opcode-Namensräume: ersterer versetzt Storyactors über `$80:CA14`; letzterer vergleicht Feldvariablen über `$80:E5A4`. Der Index allein beweist weder, dass der Talkactor die Arek-Sprite-ID nutzt, noch dass Arek selbst spricht, statt nur von Iris angesprochen zu werden. Es gibt weiterhin keinen Beleg für einen geheimen oder ungenutzten Trigger.

**Belegstufe:** externe statische Sekundärquelle geprüft; ROM- und Eventdaten des eigenen US-Referenzcheckouts noch nicht verifiziert. Lufia Forge nennt im untersuchten JSON keinen ROM-Hash. Die Map-ID- und Eventzuordnung muss daher gegen die exakte USA-ROM und deren Map-/Eventpointer bestätigt werden.

### Nächste Prüfung für Arek

1. Wenn die exakte USA-ROM erneut im Workspace verfügbar ist, Flag `0x59`, Map `0xBD`, Talk `0x12` und die zugehörigen Event-/Textzeiger direkt nachverfolgen.
2. Prüfen, ob Talk `0x12` ein Dialog mit Arek, ein dialogischer Verweis auf ihn oder Teil einer Szene ist; Sprite-/Actor-Erzeugung und Sprecher-IDs getrennt erfassen.
3. Das Introereignis `0x7B` auf Map `0x02` gegen die Start-up- und Szenenlisten prüfen; danach mit der späteren Flagkette vergleichen.
4. Den Tower-of-Truth-Abschnitt im Original beobachten und Sichtbarkeit, Sprecher, Flagwechsel und spätere Folgen dokumentieren.

## Erneute lokale Literalsuche am 2026-12-29

Die Suche wurde auf exakte Wortgrenzen für `Arek` und `Daos` beschränkt und über USA-/Japan-Programmlistings, Decomp-Quellen, Metadaten, `ENHANCEMENTS.md` und `docs` ausgeführt. Einziger Treffer war `ENHANCEMENTS.md:19`, das Arek Daos Shrine in der Widescreen-Abdeckung aufzählt. In den USA-/Japan-Programmlistings sowie den Decomp-Quellen und Metadaten gab es keine exakten Treffer.

Zusätzlich ergab die Dateisuche im lokalen Referenzcheckout keine `gamedata`-Dateien, `maps.dat`, `text.dat` oder `Lufia2_StoryFlags.json`. Die externen Storyflag-Notizen können deshalb weiterhin nicht mit den Event-/Textbytes der exakten USA-ROM gegengeprüft werden.

Das ist ein reproduzierbarer Befund über die verfügbaren lokalen Dateien. Es ist **kein Negativbeweis** für einen Arek-Auftritt: Die Programmlistings enthalten keinen Text-/Map-Payload, und die benötigten ROM-Tabellen liegen im Checkout nicht vor. Die externe Zuordnung Map `0xBD` / Talk `0x12` bleibt Sekundärquellen-Hinweis.
