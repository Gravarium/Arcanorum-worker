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
