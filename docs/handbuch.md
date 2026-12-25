# CYD Studio – Handbuch

[Zurück zur Projektübersicht](../README.md) · [Hardware](#hardware) · [Installation](#bauen-und-installieren) · [Speicher](#speicher-dateiformat-und-grenzen) · [Tests](#tests)

Die Schreibtischuhr für das ESP32-2432S028R hat drei Ansichten. **Pixeluhr**, **Wetter** und **Medien** lassen sich direkt am Touchscreen auswählen. Der zuletzt gewählte Modus bleibt nach dem Ausschalten erhalten. Die Uhr und ihre Figuren sind in der Firmware enthalten. Die microSD erweitert den Speicher für Bilder und GIFs. Sie ändert die Größe der App-Partition im ESP32 nicht.

## Direkt am Display

- **Einmal irgendwo tippen** öffnet die Einstellungen. Finger anheben und dann die gewünschte Taste drücken. Im Vollbild bleibt die Bedienoberfläche unsichtbar.
- Oben zwischen **Uhr**, **Wetter** und **Medien** wechseln. Die zweite Reihe wählt die Farben und Figuren. **X** oben rechts schließt das Menü.
- Mit **−** und **+** die Helligkeit zwischen 1 und 100 % einstellen. Bis 10 % ist jeder Prozentpunkt einzeln wählbar. Darüber geht es in Fünferschritten weiter. Die GIF-Geschwindigkeit reicht von 0,25× bis 3×.
- **Sekunden** blendet ein kleines Schild unter der Uhr ein oder aus. **Pause** und **Weiter** steuern GIFs. **Aus** schaltet die Anzeige ab. Ein Tipp weckt das Display und öffnet das Menü.
- Falls die Druckpunkte abweichen, im Vollbild gut zwei Sekunden gedrückt halten. Loslassen, dann die beiden Kreuze nacheinander antippen. Die Kalibrierung bleibt nach Neustart und Drehung gültig. Nach 20 Sekunden ohne Abschluss gilt die bisherige Kalibrierung.

## In Betrieb nehmen

1. ESP32 per USB versorgen. Beim Start erscheinen der Access Point und die aktuelle IP für etwa 3,5 Sekunden. Danach startet die zuletzt gewählte Ansicht. Bei leerem Medienmodus bleibt die Adresse sichtbar.
2. Mit **CYD-Display** verbinden. Gib das beim Build erzeugte Passwort aus `.secrets/ap-password.txt` ein oder scanne den lokal erzeugten WLAN-QR-Code. Bei der Meldung „Kein Internet“ die Verbindung beibehalten.
3. Im normalen Browser ausdrücklich [http://192.168.4.1/](http://192.168.4.1/) öffnen. Das Gerät bietet HTTP an. Unter [http://192.168.4.1/ping](http://192.168.4.1/ping) antwortet es mit `OK`.
4. Unter **Medien** JPEG, JPG, PNG oder GIF auswählen oder auf die Seite ziehen. Bei leerem Speicher ist ein lokal erzeugtes Testmotiv verfügbar. **Fit** zeigt alles mit schwarzen Rändern, **Fill** schneidet mittig zu und **Stretch** füllt die Fläche durch Strecken. Transparenz erscheint vor Schwarz.
5. Die Dateizeile nennt die Größe der Quelle. Der Speicherbereich zeigt die tatsächliche Uploadgröße. Erst **Auf Display senden** tauscht die Datei aus. Die bisherige Datei bleibt bei Platzmangel oder Übertragungsfehlern erhalten.

[Test-GIF mit 16 Bildern](../tests/reference.gif)

### Pixeluhr

Nach dem ersten Einschalten ohne Internet das Dashboard öffnen. Der Browser setzt einmal die fehlende Uhrzeit. Mit **Browserzeit übernehmen** kannst du sie erneut setzen. Das Handy muss danach nicht verbunden bleiben. Nach einer Stromunterbrechung hat das CYD keine batteriegepufferte Uhr. Bei Internetzugang holt es die Zeit selbstständig von pool.ntp.org oder time.cloudflare.com.

Die Uhr zeigt Stunden und Minuten. Jede Ziffer von 0 bis 9 hat je Design eine feste Figur. Wiederholte Ziffern bewegen sich synchron. Beim Wechsel der Ziffer kommt die passende Figur mit ihrem Schild. Die Figuren blinzeln und bewegen je nach Pose leicht Kopf, Ohren oder Schwanz. Für 2 und 3 wurden eigene Varianten mit Stern und Schleife aus den gelieferten Posen abgeleitet. Bei einem Update wird die frühere Standarduhr (Modus 1) automatisch auf die Pixeluhr umgestellt.

Die Zeitzone Berlin verwendet die mitteleuropäische Sommer- und Winterzeit. UTC und das 12-Stunden-Format mit AM oder PM sind im Dashboard wählbar. Die verwendete Toolchain unterstützt hier Anfang 2024 bis Januar 2038.

| Design | Darstellung |
|---|---|
| Klassik | Hellgrün mit weißen Schildern auf unterschiedlicher Höhe |
| Blau | Blauer Streifen auf Grau mit den alternativen Figuren aus der zweiten Vorlage |
| Nacht | Sternenhimmel, Mond und Stadt |
| Sakura | Kirschblüten über einer Berglandschaft |

Browser und TFT teilen sich die 56.025 Bytes in [signs.bin](../web/signs.bin). Die Datei enthält 14 Sprites mit eigenen Paletten, Augenmasken und Schildpositionen. Die Ziffern stehen in [actors.js](../web/actors.js). Beim Bauen werden die Daten direkt eingebettet. Für einen erneuten Import der drei bereitgestellten Vorlagen mit Node.js und ImageMagick erwartet [import-signs.cjs](../tools/import-signs.cjs) die PNG-Dateien in der Reihenfolge 419 × 141, 430 × 127 und 682 × 184.

### Wetter

Die Ansicht übernimmt die gewählte Farbwelt. Das Wettersymbol und die Temperatur auf dem weißen Schild verwenden dieselbe Pixeloptik wie die Uhr.

1. Im Dialog **Netzwerk** das 2,4-GHz-Heimnetz des ESP32 einrichten. Die Mobilfunkverbindung des Handys allein reicht nicht aus. Nach einem Funkkanalwechsel ggf. erneut CYD-Display auswählen.
2. Unter **Wetter** einen Ort oder eine Postleitzahl speichern. Bei Mehrdeutigkeiten ein zweistelliges Länderkürzel ergänzen, etwa `Berlin, DE` oder `01067, DE`. Der CYD sendet das Kürzel als separaten Länderfilter und zeigt den ersten Treffer der [Open-Meteo-Ortssuche](https://open-meteo.com/en/docs/geocoding-api) an. Zulässig sind maximal 40 UTF-8-Bytes mit lateinischen Buchstaben einschließlich deutscher Umlaute, Ziffern und üblichen Ortszeichen.
3. Das CYD zeigt die Temperatur in °C, die Wetterlage, den Wind in km/h, die Luftfeuchte und den Zeitpunkt der Messung. Der Abruf läuft im Wettermodus alle 15 Minuten. Der Button **Aktualisieren** fordert ein Update an. Zwischen Abrufen liegen mindestens 15 Sekunden. Bei Netzwerkfehlern folgt nach zwei Minuten ein neuer Versuch. Bei einer erfolglosen Ortssuche bitte die Eingabe korrigieren.
4. Bei Verbindungsverlust bleiben die letzten Werte mit Zeitstempel und Hinweis sichtbar. Für den Neustart werden der erste erfolgreiche Abruf und danach höchstens stündlich ein Zwischenstand in NVS gespeichert. **Ort entfernen** löscht die Einstellung und den Wettercache.

Wetterdaten von [Open-Meteo](https://open-meteo.com/en/docs), Geodaten von [GeoNames](https://www.geonames.org/), Lizenz [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). Die freie Schnittstelle ist für [nicht kommerzielle Nutzung](https://open-meteo.com/en/terms) vorgesehen. Es wird kein API-Schlüssel benötigt. Der ESP32 übermittelt den eingegebenen Ort für die Suche und die gefundenen Koordinaten für Wetterabfragen über HTTPS. Die beiden Hosts sind fest vorgegeben. Die Zertifikatsprüfung nutzt [ISRG Root X1](../certs/ISRG_Root_X1.pem). Bei Änderungen der Zertifikatskette kann ein Firmware-Update erforderlich sein.

### Einstellungen

- Helligkeit von 1 bis 100 %, vier Orientierungen, Display an/aus, Pause, Geschwindigkeit von 0,25× bis 3× und Farbinvertierung speichert das Gerät in NVS. Schalter wirken auf das Gerät. Regler speichern beim Loslassen. Das WLAN bleibt bei ausgeschaltetem Display aktiv.
- Eine Drehung um 90° wechselt zwischen 320 × 240 und 240 × 320. Bereits gespeicherte Inhalte werden verkleinert und zentriert, sofern die Ausrichtung wechselt. Für einen neuen Zuschnitt zuerst drehen und dann das Original erneut auswählen. Die Vorschau verwendet die übertragenen Pixel und Bildzeiten. Ihre Zeitposition ist unabhängig vom ESP32.
- Unter **Netzwerk** lässt sich ein geschütztes 2,4-GHz-WLAN eintragen. SSID und Passwort dürfen höchstens 32 bzw. 63 UTF-8-Bytes lang sein. Das Passwort muss mindestens 8 Bytes lang sein. Ein Verbindungsversuch kann kurz den Funkkanal des Access Points wechseln. Bei Bedarf erneut mit CYD-Display verbinden. Die zweite IP steht im Dialog und beim nächsten Start auf dem TFT, sofern die Verbindung innerhalb der Startfrist zustande kommt.
- Im Heimnetz die IP des ESP32 im Browser öffnen und das CYD-Passwort verwenden. **Heimnetz entfernen** löscht die gespeicherten Zugangsdaten aus der Anwendung. Der eigene Access Point bleibt verfügbar. Ein Heimnetz im gleichen Subnetz 192.168.4.0/24 kann zu Adresskonflikten führen.

## Hardware

Am geprüften ESP32-2432S028R mit Micro-USB und USB-C meldete esptool einen ESP32-D0WD-V3 Revision 3.1, zwei Kerne mit 240 MHz, 40-MHz-Quarz und 4 MiB Flash. Der CH340 erschien als `/dev/ttyUSB0`. Das indizierte LCD-Register 0xD3 lieferte 41 00 93 41. Die letzten zwei Bytes identifizieren den ILI9341. Die Zahl der USB-Buchsen allein reicht zur Treiberauswahl nicht aus. Andere Chargen können einen ST7789 besitzen. Siehe [CYD-Pins](https://github.com/witnessmenow/ESP32-Cheap-Yellow-Display/blob/main/PINS.md) und [Vergleich der LCD-Kennungen](https://github.com/ropg/spi_lcd_read/blob/main/boards.md).

| Funktion | GPIO bzw. Wert |
|---|---|
| HSPI SCLK / MOSI / MISO | 14 / 13 / 12 |
| microSD VSPI SCLK / MOSI / MISO / CS | 18 / 23 / 19 / 5 |
| XPT2046 CLK / DIN / DOUT / CS / IRQ | 25 / 32 / 39 / 33 / 36 |
| TFT CS / DC | 15 / 2 |
| Reset | gemeinsam mit EN, TFT_RST = −1 |
| Displaylicht | 21, aktiv HIGH, LEDC bei 12 kHz |
| RGB-LED | 4 / 16 / 17, aktiv LOW, im Betrieb aus |
| SPI-Takt | 40 MHz Schreiben, 10 MHz Lesen |
| TFT_eSPI | BGR, Rotation 1 für Querformat |

Für den ILI9341 aktiviert [platformio.ini](../platformio.ini) den TFT_eSPI-Treiber `ILI9341_2_DRIVER`.

Das Werkzeug `tools/panel_probe.py` ist für die genannte Platine und esptool 4.x gedacht. Es nutzt die flüchtige GPIO-Konfiguration des ESP32 zum Auslesen der LCD-Kennung und löst einen Reset aus. Die Firmware liest den XPT2046 über eigene GPIOs per Software-SPI aus. Damit bleiben HSPI und VSPI für Anzeige und Karte frei. Die [CYD-Pinbelegung](https://github.com/witnessmenow/ESP32-Cheap-Yellow-Display/blob/main/PINS.md) und die [Beispielkalibrierung](https://randomnerdtutorials.com/cheap-yellow-display-esp32-2432s028r/) dienen als Ausgangspunkt.

## Bauen und installieren

Benötigt werden PlatformIO Core und Lese-/Schreibzugriff auf den seriellen Port. Auf dem geprüften Arch-Linux-System läuft PlatformIO 6.2.0 in pipx. Führe die Befehle im Stammverzeichnis des Projekts aus. Der Helfer legt die ESP32-Toolchain in `.pio-core/` im Projekt ab. Der erste Build benötigt Internetzugang zum Paketdownload. Uhr, Touch-Menü, Dashboard und Medien funktionieren danach lokal. Wetterabruf und automatischer Zeitabgleich per NTP benötigen Internet.

```bash
tools/pio-local device list
tools/pio-local run -e cyd
tools/pio-local run -e cyd -t size
```

[platformio.ini](../platformio.ini) fixiert Espressif32 6.12.0, Arduino-ESP32 2.0.17 und TFT_eSPI 2.5.43. [tools/embed.py](../tools/embed.py) bettet HTML, CSS, JavaScript, Font und Lizenz direkt in die App ein. Bei Webänderungen genügt ein normaler Build und Upload. **Kein `uploadfs` ausführen**, denn eine neue Dateisystem-Partition würde die gespeicherte Datei überschreiben.

Der erste Build erzeugt ein zufälliges 14-stelliges Passwort unter `.secrets/ap-password.txt`. Bei einem neuen Checkout entsteht ein anderes Passwort. Für einen Wechsel die Datei vor dem Build bearbeiten, 12–63 Zeichen aus A–Z, a–z, 0–9, Punkt, Unterstrich und Bindestrich. Nach dem Flashen mit `tools/wifi-qr` den QR-Code neu erzeugen, falls `qrencode` vorhanden ist. Zugangsdaten, QR-Code, Build-Dateien und vollständige Sicherungen vertraulich behandeln. Auch die Firmware enthält das AP-Passwort.

### Vor dem Überschreiben sichern

Eine vollständige Sicherung des 4-MiB-Flash kann WLAN-Zugangsdaten und private Medien enthalten. Bewahre sie lokal auf. Sichere die SD-Karte bei Bedarf separat. Das Beispiel verwendet die pipx-Installation von PlatformIO unter Linux. Passe bei Bedarf den Python-Pfad und den seriellen Port an.

```bash
python_pio="$HOME/.local/share/pipx/venvs/platformio/bin/python"
esptool_path=".pio-core/packages/tool-esptoolpy/esptool.py"
esp=("$python_pio" "$esptool_path" --chip esp32 --port /dev/ttyUSB0 --baud 460800)
"${esp[@]}" flash_id
umask 077
mkdir -p backups
file="backups/cyd-$(date +%Y%m%d-%H%M%S).bin"
"${esp[@]}" read_flash 0 0x400000 "$file" &&
  "${esp[@]}" verify_flash 0 "$file" &&
  sha256sum "$file" > "$file.sha256"
```

### Installation und Kontrolle

Der folgende Upload ersetzt Bootloader, Partitionstabelle und Firmware. Beim ersten Start kann der ESP32 den neuen LittleFS-Bereich formatieren. Spätere Starts formatieren bei Mountfehlern nicht automatisch. Bei einem normalen Update mit derselben Partitionierung bleiben Medium und Einstellungen erhalten.

```bash
tools/pio-local run -e cyd -t upload
tools/pio-local device monitor -e cyd
```

Den Monitor vor dem nächsten Upload mit Strg+C schließen. Das Öffnen eines CH340-Ports kann einen Reset auslösen. Baudrate 115200. Die Startausgabe zeigt die erkannte Hardware, das WLAN, die Dateigröße, die gewählte Ansicht und den freien Heap.

**Wiederherstellung** überschreibt den gesamten Flash einschließlich der aktuellen Einstellungen und Medien. Verwende nur die verifizierte Sicherung desselben Boards. Die folgenden Befehle setzen die Variablen `esp` und `file` aus dem Sicherungsschritt voraus.

```bash
sha256sum -c "$file.sha256" &&
  "${esp[@]}" write_flash 0x0 "$file" &&
  "${esp[@]}" verify_flash 0x0 "$file"
```

## Speicher, Dateiformat und Grenzen

Die [Partitionstabelle](../partitions.csv) enthält einen einzelnen App-Slot ohne OTA. Zwischen 0x150000 und 0x3EFFFF liegen 2.752.512 Bytes LittleFS. Der Partitionsname `spiffs` ist der Arduino-Standard für das Label. Eingehängt wird LittleFS.

**microSD im Betrieb** Die Firmware bindet eine lesbare FAT-Karte beim Start ohne Formatierung ein. Die Karte bei ausgeschaltetem Gerät wechseln. Im Menü zeigt die Kopfzeile SD oder Flash an. Im Dashboard unter Medien stehen Kapazität und freier Platz. Eine leere Karte lässt das bisherige Bild aus LittleFS sichtbar. Der nächste Upload landet auf der Karte. Ohne lesbare Karte bleibt LittleFS als eigener Speicher verfügbar.

Ein Upload ersetzt das aktive Medium im gewählten Speicher. Die Karte enthält die aufbereitete Datei unter `/CYD-STUDIO/current.cyd`. Die Software spielt keine beliebigen Originaldateien aus dem Stammverzeichnis der Karte ab. JPEG, PNG und GIF über das Dashboard auswählen. Das Gerät gibt immer ein Medium wieder. Für die originale Quelldatei und spätere Zuschnitte eine Kopie auf dem Handy oder Rechner behalten.

| Messwert | Ergebnis |
|---|---:|
| Statischer RAM laut PlatformIO | 80.984 / 327.680 Bytes (24,7 %) |
| Flash der App laut PlatformIO | 1.238.385 / 1.310.720 Bytes (94,5 %) |
| Obergrenze je aufbereiteter Datei | 32 MiB, abhängig vom freien Speicher |

Der Browser prüft die Dateisignatur, verwendet die integrierten Decoder für JPEG und PNG und verarbeitet GIF-LZW, Interlacing, Farbtabellen, Transparenz und die Behandlung vorheriger Bilder in [web/codec.js](../web/codec.js). Dadurch laufen auch GIFs über gewöhnliches HTTP ohne WebCodecs. Auf dem Gerät liegt eine für das Display aufbereitete CYD1-Datei. Das Original bleibt auf dem hochladenden Gerät und ist für einen anderen Zuschnitt wieder erforderlich.

- Die Normalisierung erhält die Reihenfolge aller GIF-Bilder und speichert die Originalzeiten in Hundertstelsekunden. Jeder Durchlauf beginnt mit einem vollständigen Bild. Danach werden nur geänderte Rechtecke in zehn Zeilen hohen Streifen gespeichert. Unveränderte Bilder behalten ihre Anzeigedauer. Der Browser überprüft das Ergebnis über denselben Datentyp in der Vorschau.
- Die Darstellung verwendet RGB565. Ein Streifen enthält höchstens 3.200 Pixel. Der ESP32 prüft jeweils Längen und Grenzen der Literal- und Rückverweisdaten. [src/media.h](../src/media.h) reserviert pro Decoder zwei Puffer zu je 6.400 Bytes. Die Wiedergabe und die Uploadprüfung arbeiten getrennt. Es gibt keinen 153.600-Byte-Vollbildpuffer im ESP32.
- Die Mindestdauer beträgt 10 ms pro Bild. Große Änderungen können durch Speicher- und SPI-Durchsatz länger benötigen. Die Wiedergabe wiederholt jedes GIF unabhängig von seinem Schleifenzähler. Sie überspringt keine Bilder. Beim Neustart oder einer Drehung beginnt das Medium von vorn. Eine gespeicherte Pause hält dann beim ersten Bild.
- Eingaben sind auf 32 MiB, 8.192 Pixel Kantenlänge und 20 Megapixel bei Standbildern begrenzt. Für GIFs gelten maximal 4.194.304 Pixel pro Leinwand, 1.500 Bilder und 120 Millionen Pixel über alle GIF-Teilbilder. Große Fotos und unruhige GIFs können nach der Umwandlung größer als die Quelle sein. Die praktisch mögliche Dauer richtet sich nach dem Inhalt. Für eine kleinere Datei helfen kürzere Animationen oder weniger wechselnde Flächen. APNG wird nicht als Animation unterstützt.
- Für den Ersatz müssen die alte und die neue Datei gleichzeitig Platz haben. Der Server zieht zusätzlich 64 KiB für Dateisystemstrukturen ab. Er empfängt bis zu 4 KiB pro Schritt in `incoming.tmp` und prüft Struktur, exakte Länge und CRC32 vor dem Austausch. LittleFS ersetzt die alte Datei durch Umbenennen. Auf FAT hält `previous.cyd` die alte Datei, bis die neue ihren endgültigen Namen hat. Fehlt beim Neustart die aktuelle Datei, wird der vorige Name wiederhergestellt. Ein abgebrochener Upload wird verworfen. Die Prüfung großer Dateien kann beim Start länger dauern. Bei wenig Platz kann zunächst ein sehr kleines, einfarbiges Bild übertragen werden.
- [src/server.cpp](../src/server.cpp) nutzt den HTTP-Server von ESP-IDF auf Core 0. [src/display.cpp](../src/display.cpp) spielt in begrenzten Arbeitsschritten im Arduino-Loop ab. Der Webserver verarbeitet Anfragen nacheinander. Während großer Übertragungen können weitere Anfragen warten. Der Player wartet nie aktiv auf das nächste GIF-Bild.
- `/api/status` und `/api/media` erlauben GET, für Änderungen dienen POST auf `/api/media`, `/api/settings`, `/api/wifi` und `/api/mode`. Der Upload erwartet das vorbereitete CYD1-Format als `application/octet-stream`. Alle API-Aufrufe verlangen `X-CYD: 1`. Host und ggf. Origin müssen zur lokalen IP passen. Im Heimnetz ist zusätzlich `X-CYD-Key` mit dem Gerätepasswort erforderlich. Direkt verbundene Teilnehmer im WPA2-Netz dürfen das Gerät bedienen. Der Server gibt das Heimnetzpasswort nie zurück.
- HTTP ist unverschlüsselt. Heimnetz nur in vertrauenswürdiger Umgebung einrichten und den Server nicht über Portfreigaben ins Internet stellen. WLAN-Daten liegen ohne Flash-Verschlüsselung im Gerät. Die CRC erkennt Übertragungsfehler und ist kein Identitätsnachweis.

Die Oberfläche verwendet eine lokale Teilmenge von Adwaita Sans unter der [SIL Open Font License](../web/FONT-LICENSE.txt).

## Tests

- Die Moduswerte sind `mode=0` für Medien, `mode=2` für Wetter und `mode=3` für Pixeluhr. Die Werte für `style` sind 0 für Nacht, 1 für Klassik, 2 für Sakura und 3 für Blau. Der Status meldet das Uploadziel mit `sd` und den Speicherort des aktuellen Mediums mit `onCard`.
- Die nativen Tests prüfen 10 Figuren pro Palette, Animation, Schilder, Touch-Ziele, Entprellung, Helligkeitsstufen und Drehung. Die Browserprüfung deckt die vier Stile, Mobilansicht, Animation, SD-Speicher über 4 GiB und den größeren Upload ab.
- Die Diagnoseversion mit `CYD_FACE_TEST=1` kann über `"$python_pio" tools/capture.py` vier TFT-Auslesungen in `.test-output/` ablegen. Die Wetteransicht nutzt dabei Testdaten. Die Produktionsfassung enthält diesen Diagnosezugriff nicht.

### Lokal reproduzieren

Für den Test der Pixeluhr einmal vorher `tools/pio-local run -e cyd` ausführen, um die eingebetteten Grafiken zu erzeugen. Die Tests benötigen zusätzlich ImageMagick, DejaVu Sans, Node.js, Playwright, einen Chromium-Browser, g++, cJSON und zlib. Diese Pakete werden zur Nutzung der Firmware nicht benötigt.

```bash
bash tests/fixtures.sh
export NODE_PATH="$PWD/.test-output/node_modules"
node tests/browser.cjs
g++ -std=c++17 -Wall -Wextra -O1 -g -fsanitize=address,undefined tests/decoder.cpp -lz -o .test-output/decoder
.test-output/decoder .test-output/*.cyd
g++ -std=c++17 -Wall -Wextra -Werror -I/usr/include/cjson tests/modes.cpp src/weather_data.cpp -lcjson -o .test-output/modes
.test-output/modes
g++ -std=c++17 -Wall -Wextra -Werror -I.pio/build/cyd/generated tests/signs.cpp -o .test-output/signs
.test-output/signs > .test-output/signs.raw
g++ -std=c++17 -Wall -Wextra -Werror tests/touch.cpp -o .test-output/touch
.test-output/touch
```

Für eine neue Testumgebung Playwright 1.56.1 z. B. mit `npm install --prefix .test-output --no-save playwright@1.56.1` installieren und den Browser über `.test-output/node_modules/.bin/playwright install chromium --only-shell` einrichten. Bei Verwendung des Playwright-Standardpfads `CHROMIUM` nicht setzen. Der Test bindet alle Browseranfragen an lokale Testantworten. Er prüft Layoutbreiten von 320 bis 1440 Pixeln, Upload, Drag-and-drop, Anmeldung, Speichergrenzen, Neuabruf, Dateitypen, Transparenz, GIF-Teilbilder und Verzögerungen. Die C++-Tests prüfen die gleichen Binärdaten mit dem originalen ESP32-Decoder sowie zufällige Bitfehler und Kürzungen. `check_log.py` erwartet einen vorherigen Build der gleichen Webdateien und identische gzip-Ausgabe.

Der **Modustest** überschreibt keine Mediendatei. Er schaltet die Ansichten für jeweils knapp fünf Sekunden durch und stellt die vorherige Auswahl wieder her. Der folgende Ablauf verwendet den oben eingerichteten Python-Pfad. Er flasht vor und nach dem Test das Board.

```bash
CYD_FACE_TEST=1 tools/pio-local run -e cyd -t upload
"$python_pio" tools/monitor.py --reset --modes --seconds 40
tools/pio-local run -e cyd -t upload
```

**Optionaler, schreibender Medientest** nach dem Browsertest. Er aktiviert die Medienansicht und überschreibt das aktuelle Medium und mehrere Displayeinstellungen. Er sollte nur auf einem Testgerät oder nach Sicherung verwendet werden. Anschließend wieder die normale Firmware installieren.

```bash
CYD_SELFTEST=1 tools/pio-local run -e cyd -t upload
"$python_pio" tools/monitor.py --reset --test --seconds 36 | tee .test-output/hardware.log
python3 tests/check_log.py .test-output/hardware.log
tools/pio-local run -e cyd -t upload
```

## Wenn die Seite nicht erreichbar ist

1. Im WLAN-Menü prüfen, ob **CYD-Display** weiterhin ausgewählt ist. Das Gerät stellt kein Internet bereit. Das Handy sollte eine Adresse im Bereich 192.168.4.x und den Router 192.168.4.1 erhalten. Die Adresse des Handys darf nicht 192.168.4.1 sein.
2. [HTTP-Test](http://192.168.4.1/ping) im Browser öffnen. Bei `OK` die [Startseite](http://192.168.4.1/) aufrufen. Das Dashboard benötigt einen aktuellen Browser mit aktiviertem JavaScript. Wichtig ist die numerische Adresse mit HTTP.
3. Im seriellen Monitor zeigen `client joined`, `DHCP`, `TCP connected` und `GET /` die einzelnen Schritte. `clients=0` bedeutet, dass gerade kein WLAN-Teilnehmer am ESP32 angemeldet ist. Bei einem Neustart durch Öffnen des Ports die erneute WLAN-Verbindung abwarten.
4. Bei Speicherfehlern zunächst das Startprotokoll sichern. Ein unbekanntes oder defektes Dateisystem nach einem früher erfolgreichen Start wird nicht automatisch formatiert.
