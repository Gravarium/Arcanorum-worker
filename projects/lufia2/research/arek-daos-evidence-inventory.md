# Arek/Daos: vorhandene Projektbelege und offene Fragen

**Scope:** gezielte Textsuche und Prüfung der vorhandenen Shrine-/Portnotizen; keine ROM-Byteanalyse in diesem Arbeitsschritt.

## Ergebnis

Im aktuellen Checkout gibt es konkrete Belege für eine Karten-/Assetgruppe „Arek Daos Shrine“ bzw. „Daos Shrine“. Ich fand in den durchsuchten Projekttexten aber keinen zweiten Beleg für Arek als eigenständige Figur, einen zusätzlichen Storyauftritt, einen versteckten Trigger oder ungenutzte Arek-Dialoge.

Das ist ein begrenztes Suchergebnis, kein Beweis, dass solche Inhalte im Original-ROM fehlen: komprimierter Text und Scriptdaten erscheinen nicht zwingend als lesbare Namen in Quelltext oder Metadaten.

## Direkt belegte Projektstellen

- `ENHANCEMENTS.md` führt „Arek Daos Shrine“ als eine der authored Widescreen-Mapgruppen. Das belegt, dass der Port Karten-/Sichtbarkeitsdaten für den Ort enthält; es belegt keinen zusätzlichen Storyauftritt Areks.
- `patches/SHRINE_GRAPHICS.md` sagt, dass fünf Daos-Shrine-Maps Layout, Definitionen, Properties und Pixel der Originalkarten behalten. Die beschriebenen Grafikreparaturen betreffen dagegen Submarine Shrine und Ancient Cave Final Floor.
- `scripts/frue_import.py` führt eine Gruppe von Shrine-Ressourcenindizes zum Import aus Frue Lufia auf. Der Kommentar „Foomy takes the place of Daos“ beschreibt eine Änderung in diesem Fremdpatch-/Importkontext, nicht eine verborgene Funktion in Lufia II USA.
- `scripts/european_import.py` sagt, die Daos-Shrine-Ressourcen seien in der Europa-Version intakt und müssten aus derselben Spielversion übernommen werden. Das ist Asset-/Versionslogik, kein Hinweis auf zusätzliche USA-Storyskripte.

Eine gezielte Suche nach „Arek“, „Arec“ und „Daos“ im lesbaren Workspace fand außer diesen Projekt-/Import-/Patchreferenzen keine Dialog- oder Eventtextpassage. Die Suche erfasst nicht alle möglichen Kodierungen in ROM-Daten.

## Folgerung

Sicher ist nur: Der Ort ist in Widescreen-/Map- und Assetdaten vertreten. Aus den vorhandenen Textnotizen lässt sich weder ein weiterer Auftritt Areks noch ein geheimer Trigger ableiten. Die Aussage „Arek erscheint nur im Intro“ kann anhand dieser Quellen weder bestätigt noch widerlegt werden.

## Wie sich die Frage belastbar prüfen lässt

1. Die exakte US-ROM lokal verfügbar machen und Prüfsumme dokumentieren.
2. Shrine-Map-IDs und Ressourcenpointer aus Map-/Eventheadern auslesen.
3. Eventlisten sowie Actor-/Object-Scriptreferenzen dieser Maps bis zum terminierenden Datensatz verfolgen.
4. Text-/Eventressourcen durchsuchen, auch wenn Namen nur über komprimierte Texttabellen decodierbar sind.
5. Intro- und Shrine-Scriptreferenzen getrennt vergleichen; unreferenzierte Bytes nur als Kandidaten für Reste markieren, nicht als geplante/geschnittene Szenen ausgeben.

## Quellen

- `ENHANCEMENTS.md`
- `patches/SHRINE_GRAPHICS.md`
- `scripts/frue_import.py`
- `scripts/european_import.py`

Diese vier Dateien beschreiben Port-/Assetarbeit. Keine davon enthält selbst einen vollständigen US-ROM-Eventkatalog.
