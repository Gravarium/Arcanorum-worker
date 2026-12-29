# Regionsvergleich: USA, Japan und europäische Veröffentlichungen

## Quellenstand und Beleggrenze

Geprüfter Workspace-Stand: Lufia2SNESRecomp 8c0c315d036ce38f48c18c1c766c78c7082e180b, Submodul Lufia2Decomp 91041650eadc44c80801a24eca026ecf43689590. Diese Notiz vergleicht im Checkout vorhandene Build-/Importlogik und feste Adressmapping-Konstanten. In diesem Schritt wurden keine USA-, Japan- oder Europa-ROM-Bytes eingelesen und keine Laufzeitvergleiche ausgeführt.

## Belegte Programmaufteilung

- Das Recompilerprojekt enthält separate Programmlisten für USA und Japan in recomp/program/usa.asm und recomp/program/japan.asm. Die Recompiler-Konfiguration sagt explizit: Die europäischen Veröffentlichungen führen das US-Programm aus.
- Die japanische Version besitzt einen eigenen generierten nativen Programmpfad. scripts/japanese_program.py legt 248 Analyse-Einstiegspunkte und eine japanische Bankliste fest: $80–$85, $8D und $A6. Die USA-Bankliste des gemeinsamen Generatorgerüsts ist $80–$86 und $8E.
- Der Japan-Generator enthält 112 feste USA→Japan-Adresszuordnungen für Stellen, an denen Portcode eintritt oder Code aufruft. 32 Paare behalten dieselbe Adresse, 80 sind verschoben; bei 11 dieser Paare ändert sich außerdem die Bank. Das sind Generator-Konstanten und keine vollständige Funktions-/Byte-für-Byte-Differenzliste.
- Zusätzlich sind fünf RAM-Adressintervalle mit unterschiedlichen japanischen Verschiebungen festgelegt: USA $0119D–$01724 → −29, $019E0–$01A93 → −47, $01AEF–$01C0B → −47, $01E50–$01E5B → −29 und $1F080–$1FB4A → −52. Der Mapper wendet diese Korrekturen nur auf die angegebenen Intervalle an; außerhalb gelten keine aus dieser Tabelle ableitbaren Verschiebungen.
- Die Importlogik behandelt die USA- und Japan-Programme getrennt. Für Datenressourcen aligniert sie Codebereiche, um program code von Daten zu unterscheiden. Sie ersetzt außerdem den japanischen Soundprogrammbereich $8F:C000–$8F:FD36 mit dem USA-Soundprogramm ab $90:C000 (Länge $3D37), weil dieses dieselben Befehle liefern soll. Das ist eine explizite Gemeinsamkeit im Importpfad, aber kein Beleg dafür, dass sämtliche Sounddaten oder Ressourcen identisch sind.

## ROM-Erkennung im Importwerkzeug

scripts/japanese_import.py definiert CRC32-Erwartungen für die normalisierten ROM-Daten: USA $20F2AC29, Japan $D9665BBC. Der Reader entfernt vor der Prüfung einen nicht auf 1024 Byte ausgerichteten Kopierheaderanteil. Diese CRC-Konstanten sind Identifikationschecks des Importwerkzeugs; hier wurden sie nicht gegen lokale ROM-Dateien erneut geprüft.

Das importierte japanische Programm entsteht aus der ROM durch scripts/japanese_program.py. Ein veröffentlichter Build enthält bereits die generierte Datei recomp/program/japan.asm und kann das native Programm daraus assemblieren. Die Herstellung/Prüfung der japanischen Ressourcenpatches erfordert weiterhin die USA- und Japan-ROM sowie die exportierten USA-Gamedaten.

## Speicher- und Sprachtrennung

Die Übersetzungsdokumentation führt japanische Spielstände unter saves/japan und sagt, dass sie nicht mit den anderen Sprachen kompatibel sind. Das ist eine Nutzer-/Formatgrenze, nicht der Beweis für einen einzelnen abweichenden Recordoffset. Die allgemeinen Save-Routinen und die regionspezifische Daten-/Programmauswahl sind in menus-and-save.md bzw. dieser Notiz getrennt dokumentiert.

## Status nach Veröffentlichung

| Veröffentlichung | Quellseitig belegter Programmpfad | Was daraus folgt | Was hier offen bleibt |
|---|---|---|---|
| USA | eigenes USA-Programm und USA-basierte Decomp-Rekonstruktion | Hauptreferenz für die dokumentierten C-Abläufe | Konkrete ROM-Datensätze bleiben nur belegt, wenn sie separat aus der exakten ROM ausgelesen wurden |
| Japan | eigener generierter Programmpfad; feste Code- und RAM-Address-Mapper; Japan-spezifischer Datenimport | USA-Adressen und Zustandsfelder können nicht pauschal als japanische Adressen übernommen werden | vollständiger Tabellen-/Dialog-/Event-/Mapvergleich und tatsächliche Laufzeitabweichungen |
| Deutschland | europäische Veröffentlichung führt laut Recompilerkonfiguration das US-Programm aus | Programmcode wird geteilt | Daten-/Text-/Save-Abweichungen gegenüber USA, konkrete Werte |
| Spanien | Recompiler-/Übersetzungsunterlagen nennen spanische ROM als importierbare Sprache; europäischer Programmweg ist US | Textimport und USA-Programmpfad sind dokumentiert | konkrete Spiel-Datenabweichungen |
| Niederlande | Recompiler-/Übersetzungsunterlagen nennen niederländische ROM als importierbare Sprache; europäischer Programmweg ist US | Textimport und USA-Programmpfad sind dokumentiert | konkrete Spiel-Datenabweichungen |

Keine Tabelle darf nur deshalb als identisch markiert werden, weil ein gemeinsamer Programmcode ausgeführt wird. ROM-Tabellen, Textlängen, Event-/Mapdaten, Headerkonventionen und Savekompatibilität müssen einzeln verglichen werden.

## Sichere Aussagen und offene Fragen

**Bestätigt aus Repositorycode/-dokumentation:** USA/Japan besitzen getrennte Programmabbilder; europäische Releases laufen laut Recompiler-README mit US-Programm; japanische Bank-, Hook-Adress- und RAM-Adressmappings sind fest im Generator hinterlegt; Japan hat im Launcher einen separaten Savebereich; Importwerkzeuge erwarten die genannten CRC32-Werte.

**Nicht daraus ableitbar:** dass eine einzelne Spielmechanik oder alle Daten zwischen USA und Europa identisch sind; dass die Adressmappings alle Japanunterschiede abdecken; dass der Soundchipcode im tatsächlich gelieferten Spielstand unter allen Pfaden identisch bleibt; dass Save-Dateien allein wegen anderer Ordner andere interne Felder besitzen.

**Noch zu prüfen:** konkrete ROM-Versionen/Checksummen, Map-/Event-/Skript-/Item-/Monster-/Zaubertabellen, Texte und deren Sprungziele, Japan-spezifische Menü-/Gameplay-Korrekturen, deutsche Daten-/Textabweichungen und Saveformatvergleich.

## Nächste Schritte

1. USA und Japan-ROMs als Eingabedateien wieder verfügbar machen und die Importwerkzeug-CRC-Werte reproduzieren.
2. Generierte Programmabbilder gegen ROM-Codebankranges vergleichen und alle Abweichungen außerhalb der festen 112 Hook-/Call-Mappings kartieren.
3. Karten-/Event-/Szenen-/Textzeiger und Tabellen auf gemeinsame sowie regionseigene Datenbereiche aufteilen.
4. Save-/Loadrecords und Menüoptionen zwischen den Formaten vergleichen; separate Verzeichnisse nicht mit Formatunterschieden gleichsetzen.
5. Deutschland/Spanien/Niederlande mit passenden ROMs prüfen, statt allein vom gemeinsamen US-Programm auf Datenidentität zu schließen.

## Fundstellen

- README.md und recomp/README.md: unterstützte Regionen und gemeinsamer europäischer Programmweg.
- scripts/japanese_program.py: Japanese-Programmbankliste, 248 Seeds, 112 Adressmappings und fünf RAMintervalle.
- scripts/japanese_import.py: ROM-CRC, Codebankverknüpfung und Soundprogrammtransfer.
- scripts/TRANSLATIONS.md: Japan-Programmpfad und japanischer Savebereich.
- scripts/port_routines.py: US-/Japan-Adresskorrekturen und dokumentierte USA-/Europa-Bugkommentare.
- recomp/program/usa.asm und recomp/program/japan.asm: gepflegte Programmabbilder.
