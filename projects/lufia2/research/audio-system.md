# Audio- und Soundtreiberpfade

## Geltungsbereich und Belegstatus

Dieser Bericht fasst die im gepinnten Decomp-Quellstand nachvollziehbaren Aufruf-, Transfer- und Queuepfade zusammen. Er beschreibt native Programmabläufe, keine konkrete Musik, Soundeffekt-IDs oder Original-Sampleinhalte. Im Walker-Projektordner liegen weder ROM noch extrahierte Sounddaten.

- **Ablauf nachvollzogen:** Startinitialisierung, Bootdaten-Upload, Command-Handoff, Resource-Queue, Quellcursor-/Bankfortschritt und Reset der Soundressourcen.
- **Offen:** Tabellen-/Payloadzuordnung, Bedeutungen einzelner IDs und Modusbytes, genaue APU-Treibersemantik, musikalische Ereigniszuordnung und Verhalten im Original zur Laufzeit.
- Registeradressen und Werte unten sind Quellkonstanten; daraus werden keine Namen für Tracks oder Instrumente abgeleitet.

## Boot und Uploadprotokoll

`Lufia2InitializeBootSound` initialisiert den Quellcursor (`$C000`) und die Quellbank (`$90`), ruft die Transfer-/Setup-Unterprogramme auf und prüft anschließend Portzustände. Die Routine schreibt die Bytes `$AB` und `$CD` an die Sounddaten-/Parameterports `$2140/$2141`, setzt ein zweibyteiges Marker-Paar über `$2142/$2143` und ruft danach den Boottransfer auf. Die Portprüfschleifen sind im rekonstruierten C auf höchstens 65.536 Polls begrenzt; ein nicht erreichter Vergleich führt zu einem Handoff-Fehlerpfad.

Der Boottransfer liest Blockmetadaten aus dem laufenden Quellpointer und schreibt sie an die APU-I/O-Ports. Danach sendet er Datenwörter in Paaren und wartet auf ein Acknowledge über `$2140`. Der äußere Transfer begrenzt die Blockzahl auf 4.096. Das ist der im Quellcode sichtbare Protokollablauf; ohne ROM-/Soundpayload werden weder tatsächliche Blockinhalte noch deren APU-Zielbedeutung bestimmt.

## Laufende Soundressourcen

Der normale Resourcepfad initialisiert eine Queue aus vier WRAM-Bytes ab `$7E:0590`; `$FF` kennzeichnet dort einen freien Queueeintrag. Der erste nicht-`$FF` Eintrag wird beim Queueupdate entnommen und gelöscht, bevor der Ressourcen-Upload gestartet wird. Die Quellbeschreibung wird als 16-Bit-Cursor (`$7E:0589`), Bankbyte (`$7E:058B`) und 16-Bit-Länge (`$7E:058C`) geführt. Beim Cursorüberlauf über `$FFFF` wird die Quellbank erhöht und der Cursor auf `$8000` gesetzt. Das Payload-Advance-Modul zählt Sequenzfortschritt in Zweibyteschritten.

WRAM-Transfersteuerung:
- `$7E:058E`: Parameter-/Transfer-Inhibit-Status, in den Pfaden als Zustandsbyte verwendet.
- `$7E:058F`: aufgeschobener Command; `$FF` bedeutet in diesem Callerpfad, dass kein wartender Command vorliegt.
- `$7E:0590-$7E:0593`: vier Resource-Queue-Einträge.
- `$7E:17AC`: Feld-Soundcommand, das durch unmittelbare oder verzögerte Caller geschrieben wird.

Bei ausstehendem Transfer wird der Uploadfortschritt weiter bedient. Wenn kein Transfer aussteht, prüft die Routine zuerst die Resourcequeue. Ein wartender Resourceeintrag wird an den Transferpfad übergeben. Im Abschlusszweig kann ein gespeicherter Command an Port `$2140` gesendet und Modus `$04` über `$2142/$2143` gesetzt werden. Weitere Requestmodi wie `$03`, `$12`, `$14`, `$16` und `$1D` sind als konkrete Quellwerte belegt; ihre fachliche Bedeutung ist aus den Aufrufstellen allein nicht gesichert.

## Commands und Kartenbedingung

`Lufia2SendSoundCommand` akzeptiert den Commandpfad nur, wenn der Wert kleiner als `$8F` ist. Er schreibt den Wert an `$2140`, setzt danach Treibermodus `$04` an `$2142` und `$2143` und ruft die Acknowledge-/Handshake-Routine auf. Der unmittelbare Feldcaller und der deferred caller prüfen beide Bit `$02` in `WRAM_FIELD_MAP_FLAGS`; bei gesetztem Bit wird der Command nicht in der üblichen Weise abgeschickt. Der deferred caller legt ihn in `WRAM_SOUND_COMMAND` ab. Das ist die überprüfte Gate-Bedingung; eine allgemeine Interpretation als Menü-, Kampf- oder Cutscene-Mute wäre ohne vollständige Caller-/Datenanalyse nicht belegt.

## Resetpfad

`Lufia2ResetSoundResources` löscht den Inhibit-Status, setzt den Deferred-Command auf `$FF`, schreibt `$FFFF` in beide 16-Bit-Resource-Output-Wörter und ruft anschließend den Sound-Unterpfad auf. Danach setzt es den Music-Sample-Upload-Modus (`$7E:0588`) auf null. Die Routine ist damit ein Resource-/Transferreset; aus ihr allein folgt kein allgemeiner Save- oder INI-Reset und kein Beleg, dass sämtliche APU-internen Zustände gelöscht werden.

## Reproduzierbare Quellfundstellen

Geprüfter Decomp-Pin: `91041650eadc44c80801a24eca026ecf43689590`; Recompiler-Hauptpin: `8c0c315d036ce38f48c18c1c766c78c7082e180b`.

- `src/system/sound_startup.c`: Bootinitialisierung und Reset.
- `src/system/sound_boot_blocks.c`: Boottransferblöcke und Acknowledge-Polling.
- `src/system/sound_queue.c`: vier Slots, Queueentnahme und Uploadstart.
- `src/system/sound_upload.c`: Header-/Payloadfortschritt und Quellbankwechsel.
- `src/system/sound_commands.c`, `sound_driver.c`, `sound_transfer.c`: Command-/Modus-/Handshakepfade.
- `src/system/sound.c`, `src/field/field_session_setup.c`, `field_recovery.c`, `field_reload.c`: aufgeschobene und unmittelbare Caller.
- `src/system/wram.h`: Symboladressen der Soundzustände.

Die Dateien rekonstruieren Soundtreiberaufrufe und native Datentransfers. Sie enthalten keine extrahierten Sounddaten und belegen keine konkreten Tracknamen oder hörbaren Originalresultate.
