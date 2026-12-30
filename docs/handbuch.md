# CYD Studio – Handbuch

[Zurück zur Projektübersicht](../README.md) · [Heimnetz](#dashboard-im-heimnetz) · [Home Assistant](#home-assistant) · [Hardware](#hardware) · [Installation](#bauen-und-installieren) · [Speicher](#speicher-dateiformat-und-grenzen) · [Tests](#tests)

Die Schreibtischuhr für das ESP32-2432S028R hat sieben Ansichten. **Pixeluhr**, **Wetter**, **Pomodoro**, **Live-Counter**, **USB**, **Spotify** und **Medien** lassen sich direkt am Touchscreen auswählen. Der zuletzt gewählte Modus bleibt nach dem Ausschalten erhalten. Die Uhr und ihre Figuren sind in der Firmware enthalten. Die microSD erweitert den Speicher für Bilder und GIFs. Sie ändert die Größe der App-Partition im ESP32 nicht.

[Schnellstartkarte zum Ausdrucken](../output/pdf/CYD-Studio-Schnellstart.pdf) · A6, beidseitig, lange Kante

**Sprache wählen** · Die Uhr und CYD Studio starten standardmäßig auf Englisch. Tippe am Touchscreen auf **Display → Language EN** für Deutsch oder auf **Display → Sprache DE** für Englisch. In CYD Studio kannst du unter **Display** direkt **EN** oder **DE** auswählen. Das Gerät speichert die Sprache für beide Oberflächen und behält sie bei Updates bei. Die folgenden Schritte verwenden die deutschen Menünamen.

## Direkt am Display

- **Nach links wischen** blättert im Vollbild von der Uhr über Wetter, Pomodoro, Live-Counter, USB, Spotify und Medien zurück zur Uhr. **Nach rechts wischen** geht in umgekehrter Reihenfolge. Zum Wechsel den Finger mindestens 48 Pixel bewegen und loslassen.
- **Nach unten wischen** öffnet die Schnellwahl. Tippe auf eines der sieben Symbole. Der Stern markiert die aktuelle Ansicht. Im Medienmodus blättern vertikale Gesten durch die SD-Bibliothek. Die Schnellwahl erreichst du in allen Modi auch über den Modusnamen mit dem Kachelsymbol im Menü.
- **Einmal tippen** öffnet die Einstellungen des sichtbaren Modus. Die Uhr bietet Zeitformat, Zeitzone und Sekunden. Die weiteren Modi sind unten beschrieben. Der Pfeil führt eine Ebene zurück, **X** schließt das Menü.
- **QR** oben links zeigt die Dashboard-Adresse und im Heimnetz einen Einmalcode. Die gleiche Seite öffnet sich über **Display → Netzwerk & QR**.
- **Design** öffnet die Figurenvorschau. Die oberen Pfeile wählen den Hintergrund, die unteren das Figurenpack. Diese Auswahl gilt für alle Ansichten mit Figuren. Ein eigenes Bild oder GIF bleibt unverändert.
- **Display** öffnet Helligkeit, Drehung, Farbinvertierung, Sprache und [Abendlicht](#abendlicht). Mit **−** und **+** die Helligkeit zwischen 1 und 100 % einstellen. Bis 10 % ist jeder Prozentpunkt einzeln wählbar. Darüber geht es in Fünferschritten weiter.
- **Aus** schaltet die Anzeige ab. Ein Tipp weckt das Display und öffnet das Menü.
- Falls die Druckpunkte abweichen, im Vollbild gut zwei Sekunden gedrückt halten. Loslassen, dann die beiden Kreuze nacheinander antippen. Die Kalibrierung bleibt nach Neustart und Drehung gültig. Nach 20 Sekunden ohne Abschluss gilt die bisherige Kalibrierung.

| Begrüßung | Schnellwahl |
|:---:|:---:|
| ![Drei Figuren halten die Buchstaben CYD](readme/start.png) | ![Alle sieben Modi mit Symbolen](readme/spotify-grid.png) |

## In Betrieb nehmen

**WLAN schon eingerichtet?** Gehe direkt zum [Dashboard im Heimnetz](#dashboard-im-heimnetz). Für die erste Verbindung oder bei einem Routerwechsel bleibt der direkte Zugang verfügbar.

1. Per USB anschließen. Drei Figuren begrüßen dich beim Start. Nach der Medienprüfung öffnet sich die zuletzt verwendete Ansicht. Ein Tipp überspringt die Begrüßung und öffnet das Menü.
2. Tippe oben links auf **QR** und anschließend auf **WLAN-Code** (auf Englisch **Wi-Fi code**). Scanne den Code mit dem Handy und bleibe im WLAN **CYD-Display**, auch bei der Meldung „Kein Internet“. Der WLAN-Code enthält das dauerhafte Gerätepasswort. Zeige ihn nur Personen, denen du Zugriff geben möchtest. Er verschwindet nach 45 Sekunden und ist nur ohne gespeichertes Heimnetz abrufbar. Das Passwort zum manuellen Verbinden steht neben oder unter dem QR-Code.
3. Am CYD auf **Dashboard** tippen und den zweiten Code scannen oder [http://192.168.4.1/](http://192.168.4.1/) aufrufen. Auf der Startseite **WLAN einrichten** wählen.
4. Unter **Netzwerk → WLAN einrichten** ein geschütztes 2,4-GHz-Netz speichern. Wenn unter **QR** eine Heimnetz-IP steht, das Handy wieder mit dem Heimnetz verbinden. Im Alltag reicht dieses Netz. Wetter und Zeitserver benötigen Internet, das Dashboard selbst läuft lokal.
5. Unter **Medien** JPEG, JPG, PNG oder GIF auswählen oder auf die Seite ziehen. Bei leerem Speicher ist ein lokal erzeugtes Testmotiv verfügbar. **Fit** zeigt alles mit schwarzen Rändern, **Fill** schneidet mittig zu und **Stretch** füllt die Fläche durch Strecken. Transparenz erscheint vor Schwarz.
6. Die Dateizeile nennt die Größe der Quelle. Der Speicherbereich zeigt die tatsächliche Uploadgröße. Mit **Auf Display senden** fügst du eine Datei zur SD-Bibliothek hinzu. Ohne Karte ersetzt der Upload das Medium im Flash. Die bisherige Datei bleibt bei Platzmangel oder Übertragungsfehlern erhalten.

[Test-GIF mit 16 Bildern](../tests/reference.gif)

## Dashboard im Heimnetz

1. Handy oder PC ins gleiche lokale Netz wie das CYD bringen. Am CYD einmal tippen und **QR** oben links wählen. Den QR-Code vor dem Schließen des Menüs scannen. Er öffnet direkt die aktuelle Heimnetz-IP und meldet den Browser an.
2. Am PC geht es auch ohne Kamera. [http://cyd-display.local/](http://cyd-display.local/) oder die angezeigte IP mit `http://` öffnen und die sechs Ziffern eingeben. Alternativ funktioniert das Passwort des Geräte-WLANs. Das Passwort des Routers gehört nicht in die Anmeldung.
3. Die geöffnete Adresse als Lesezeichen speichern. Der Einmalcode ist dann schon aus der Adresszeile entfernt. **QR mit Name** verwendet den festen Namen. **QR mit IP** funktioniert auch ohne [mDNS](https://docs.espressif.com/projects/esp-idf/en/v4.4.8/esp32/api-reference/protocols/mdns.html).

![Beispiel mit fiktiver IP und ungültigem Beispielcode](readme/netzwerk.png)

Der Code gilt höchstens zwei Minuten, für eine Anmeldung und bis zu fünf Versuche. **Neuer Code** ersetzt ihn sofort. Beim Verlassen des Menüs verfällt er. Teile den aktiven QR-Code nicht. Der Zugang verwendet unverschlüsseltes HTTP und gehört ausschließlich ins vertraute Heimnetz. Keine Portfreigabe einrichten.

Das CYD merkt sich bis zu vier Browser über ein [HttpOnly-Cookie](https://developer.mozilla.org/en-US/docs/Web/HTTP/Reference/Headers/Set-Cookie). Die Anmeldung gilt bis zu 30 Tage. Fehlt bei der Anmeldung eine gültige Uhrzeit, endet sie spätestens beim nächsten Neustart. Nach einem Neustart kann der Zeitabgleich kurz dauern. IP und Name haben getrennte Cookies. Unter **Netzwerk** kannst du dich selbst oder alle Browser abmelden. Eine Änderung am gespeicherten WLAN widerruft auch den Home-Assistant-Zugang. Bei einem Wechsel des Gerätepassworts vorhandene Browser und ggf. den Home-Assistant-Schlüssel im Dashboard separat widerrufen. Das Geräte-WLAN bleibt für die Einrichtung erreichbar.

**Falls der Name nicht funktioniert**, die IP unter **QR** ablesen. Für ein dauerhaftes IP-Lesezeichen kannst du dem CYD im Router immer dieselbe IPv4-Adresse zuweisen. Bei einem Adresswechsel erneut scannen. Wenn auch die IP nicht geht, prüfe, ob das Gastnetz oder die WLAN-Client-Isolation direkte Verbindungen verhindert. Ohne Heimnetz zeigt der QR-Code die Adresse des Geräte-WLANs. Dann vorher mit **CYD-Display** verbinden.

## Home Assistant

Die optionale Anbindung nutzt [REST-Sensoren](https://www.home-assistant.io/integrations/rest/) und [REST-Befehle](https://www.home-assistant.io/integrations/rest_command/). Das Dashboard funktioniert unabhängig davon. Das Paket ist für ein CYD pro Home-Assistant-Installation ausgelegt.

1. Im Dashboard **Netzwerk → Home Assistant** aufklappen. **Paket laden** speichert `cyd.yaml` ohne Zugangsdaten. Wenn der Home-Assistant-Server den Namen nicht auflösen kann, **Heimnetz-IP statt .local verwenden** aktivieren. Bei Zugriff per IP ist das schon ausgewählt. Die [Vorlage](../web/cyd.yaml) im Projekt verwendet den Namen.
2. Im Konfigurationsordner von Home Assistant die Datei unter `packages/cyd.yaml` ablegen. Falls [Pakete](https://www.home-assistant.io/docs/configuration/packages/) noch nicht aktiviert sind, in `configuration.yaml` den Eintrag ergänzen. Einen vorhandenen `homeassistant`-Abschnitt erweitern und doppelte Schlüssel vermeiden.

```yaml
homeassistant:
  packages: !include_dir_named packages
```

3. Im Dashboard **Schlüssel erstellen** wählen. Die vollständige Zeile mit `cyd_dashboard_token` in [secrets.yaml](https://www.home-assistant.io/docs/configuration/secrets/) neben der `configuration.yaml` kopieren. Der Schlüssel erscheint einmalig. Wenn er verloren geht, **Schlüssel widerrufen** wählen und einen neuen erstellen. Dieser Zugang ist unabhängig von Browseranmeldungen.
4. Die Konfiguration in Home Assistant prüfen und anschließend Home Assistant neu starten. Nach dem ersten Abruf nach **CYD** suchen.

![Heimnetz und Home Assistant im Dashboard mit Beispieladresse](readme/heimnetz.png)

Alle 15 Sekunden ruft Home Assistant mit einer Anfrage den Displayzustand, die Helligkeit, den Modus, die Pomodoro-Restzeit in Sekunden sowie CPU, GPU und RAM ab. Fehlende PC-Werte erscheinen als nicht verfügbar. Bei großen Medienübertragungen kann ein Abruf aussetzen. Die Befehle wirken sofort, die Anzeige der Sensoren folgt beim nächsten Abruf.

| Aktion | Datenfeld | Werte |
|---|---|---|
| `rest_command.cyd_display` | `power` | 0 aus, 1 an |
| `rest_command.cyd_brightness` | `brightness` | 1 bis 100 |
| `rest_command.cyd_mode` | `mode` | 0 Medien, 2 Wetter, 3 Uhr, 4 Pomodoro, 5 Live-Counter, 6 USB, 7 Spotify |
| `rest_command.cyd_timer` | `timer` | `start`, `pause`, `next` nach Ablauf, `reset` |

Ein Beispiel für die Entwicklerwerkzeuge unter **Aktionen** stellt die Helligkeit auf 25 Prozent ein.

```yaml
action: rest_command.cyd_brightness
data:
  brightness: 25
```

## Ansichten und Bedienung

### Abendlicht

Unter **Display → Abendlicht** oder im Dashboard im Bereich **Display** lässt sich ein tägliches Helligkeitslimit einrichten. Es ist anfangs ausgeschaltet. Die vorbelegten Werte sind 22:00 bis 07:00 Uhr und 4 %. Drücke am Gerät **Aktivieren**, stelle **Ab**, **Bis** und **Limit** ein und tippe auf **Speichern**. Langes Drücken auf die seitlichen Tasten beschleunigt die Eingabe. Pfeil zurück oder **X** verwirft den Entwurf.

![Abendlicht mit einem Zeitfenster über Mitternacht](readme/abendlicht.png)

- Start und Ende sind im 15-Minuten-Raster frei wählbar und müssen verschieden sein. Das Limit von 1 bis 30 % gilt ab Beginn bis unmittelbar vor Ende. Die Uhr folgt der eingestellten Zeitzone, einschließlich der Zeitumstellung in Berlin.
- Die Helligkeit gleitet über maximal etwa drei Sekunden zum Ziel. Ein niedrigerer Tageswert bleibt erhalten. Der Zeitplan schaltet ein ausgeschaltetes Display nie ein. Die Regelung benötigt keinen Lichtsensor.
- Fehlt nach einem Neustart noch die Uhrzeit, gilt bei aktiviertem Abendlicht vorsorglich das Limit. Die Synchronisation per NTP oder über das Dashboard stellt den normalen Zeitplan wieder her.
- Der normale Helligkeitsregler und die Home-Assistant-Aktion setzen den Tageswert. Das Dashboard zeigt bei aktivem Zeitplan unter **Abendlicht** den begrenzten Wert. Die Einstellungen bleiben nach einem Neustart erhalten.


### Pixeluhr

Nach dem ersten Einschalten ohne Internet das Dashboard öffnen. Der Browser setzt einmal die fehlende Uhrzeit. Mit **Browserzeit übernehmen** kannst du sie erneut setzen. Das Handy muss danach nicht verbunden bleiben. Nach einer Stromunterbrechung hat das CYD keine batteriegepufferte Uhr. Bei Internetzugang holt es die Zeit selbstständig von pool.ntp.org oder time.cloudflare.com.

Die Uhr zeigt Stunden und Minuten. Jede Ziffer von 0 bis 9 hat pro Figurenpack eine feste Figur. Wiederholte Ziffern bewegen sich synchron. Beim Wechsel der Ziffer kommt die passende Figur mit ihrem Schild. Die Figuren blinzeln und bewegen je nach Pose leicht Kopf, Ohren oder Schwanz. Für 2 und 3 wurden eigene Varianten mit Stern und Schleife aus den gelieferten Posen abgeleitet. Bei einem Update wird die frühere Standarduhr (Modus 1) automatisch auf die Pixeluhr umgestellt.

Die Zeitzone Berlin verwendet die mitteleuropäische Sommer- und Winterzeit. UTC und das 12-Stunden-Format mit AM oder PM sind im Uhrmenü und im Dashboard wählbar. Die verwendete Toolchain unterstützt hier Anfang 2024 bis Januar 2038.

| Design | Darstellung |
|---|---|
| Klassik | Hellgrün mit weißen Schildern auf unterschiedlicher Höhe |
| Blau | Blauer Streifen auf Grau |
| Nacht | Sternenhimmel, Mond und Stadt |
| Sakura | Kirschblüten über einer Berglandschaft |
| Polarlicht | Türkisfarbene Lichter über verschneiten Gipfeln und Tannen |
| Wolken | Heller Himmel über Schulgebäuden mit Uhrturm |
| Weiß | Reinweißer Hintergrund mit Graphit als Akzent |
| Hafen | Segelboot, Lichtsignal und vier Farbpaletten je nach Tageszeit |

Im Uhrmenü sind **Datum** und **Sekunden** einzeln schaltbar. Das Datum enthält den Wochentag. **Hafen** richtet sich nach der gewählten Uhrzeit. Die Tageszeiten im Dashboard unter **Nur Vorschau** verändern weder die Geräteuhr noch den aktiven Zeitplan. Mit **Live** kehrst du zur aktuellen Ansicht zurück.

| Morgen ab 06:00 | Tag ab 09:00 |
|:---:|:---:|
| ![Morgenrot](readme/morgen.png) | ![Hafen bei Tag](readme/tag.png) |
| **Abend ab 17:00** | **Nacht ab 21:00** |
| ![Sonnenuntergang](readme/abend.png) | ![Mondlicht](readme/hafennacht.png) |

Die Aufnahmen zeigen zur Veranschaulichung alle vier Lichtstimmungen mit derselben Uhrzeit. Ohne gültige Zeit verwendet das CYD die Tagespalette.

[Hochformat am Gerät](readme/hafen-hoch.png) · [Tageszeiten im Dashboard ansehen](readme/dashboard-hafen.png)

**Auto** kombiniert Polarlicht mit der grünen Sternengilde, Wolken und Hafen mit dem blauen Campus-Pack, Weiß mit Perle und Blau mit den Figuren der zweiten Vorlage. Bei Klassik, Nacht und Sakura erscheinen die Originalfiguren. Ein fest gewähltes Pack bleibt auch beim Wechsel des Hintergrunds aktiv. Im Dashboard heißt die automatische Auswahl **Passend zum Design**.

| Design am Display | Nach der Fokuszeit |
|:---:|:---:|
| ![Figuren auswählen](readme/design.png) | ![Vier Schilder und direkter Start der Pause](readme/pause.png) |

![Sternengilde, Campus und Perle mit allen zehn Ziffern](readme/packs.png)

Beim Build verbindet [embed.py](../tools/embed.py) die 14 Vorlagen aus [signs.bin](../web/signs.bin) mit 30 Figuren aus [characters.py](../tools/characters.py). Die drei neuen Packs greifen die Posen der Vorlagen auf. Manche Figuren sitzen auf dem Schild, andere halten es vor dem Körper, seitlich oder über dem Kopf. TFT und Browser verwenden dieselben 44 Sprites aus `/atlas.bin` (50.363 Bytes). Varianten teilen sich die Grundpose und ergänzen eine Palette und die abweichenden Pixel. Die Firmware hält immer nur eine entpackte Figur im Speicher. Die Ziffern stehen in [actors.js](../web/actors.js). Für einen erneuten Import der drei bereitgestellten Vorlagen mit Node.js und ImageMagick erwartet [import-signs.cjs](../tools/import-signs.cjs) die PNG-Dateien in der Reihenfolge 419 × 141, 430 × 127 und 682 × 184.

### Wetter

Zwei Figuren flankieren das Wettersymbol und die Temperatur. Welche beiden erscheinen, hängt von der Wetterlage und von der Tageszeit ab. Der Wechsel zwischen °C und °F funktioniert auch mit einer gespeicherten Messung.

1. Im Dialog **Netzwerk** das 2,4-GHz-Heimnetz des ESP32 einrichten. Die Mobilfunkverbindung des Handys allein reicht nicht aus. Nach einem Funkkanalwechsel ggf. erneut CYD-Display auswählen.
2. Am Display **Ort per PLZ / DE** wählen, die fünf Ziffern einschließlich führender Nullen eingeben und **OK** antippen. Im Dashboard unter **Wetter** ist auch die Eingabe eines Ortsnamens oder einer ausländischen Postleitzahl möglich. Bei Mehrdeutigkeiten ein zweistelliges Länderkürzel ergänzen, etwa `Berlin, DE` oder `01067, DE`. Der CYD sendet das Kürzel als separaten Länderfilter und zeigt den ersten Treffer der [Open-Meteo-Ortssuche](https://open-meteo.com/en/docs/geocoding-api) an. Zulässig sind maximal 40 UTF-8-Bytes mit lateinischen Buchstaben einschließlich deutscher Umlaute, Ziffern und üblichen Ortszeichen.
3. Das CYD zeigt die Temperatur in °C oder °F, die Wetterlage, den Wind in km/h, die Luftfeuchte und den Zeitpunkt der Messung. Der Abruf läuft im Wettermodus alle 15 Minuten. Der Button **Aktualisieren** fordert ein Update an. Zwischen Abrufen liegen mindestens 15 Sekunden. Bei Netzwerkfehlern folgt nach zwei Minuten ein neuer Versuch. Bei einer erfolglosen Ortssuche bitte die Eingabe korrigieren.
4. Bei Verbindungsverlust bleiben die letzten Werte mit Zeitstempel und Hinweis sichtbar. Für den Neustart werden der erste erfolgreiche Abruf und danach höchstens stündlich ein Zwischenstand in NVS gespeichert. **Ort entfernen** löscht die Einstellung und den Wettercache.

Wetterdaten von [Open-Meteo](https://open-meteo.com/en/docs), Geodaten von [GeoNames](https://www.geonames.org/), Lizenz [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). Die freie Schnittstelle ist für [nicht kommerzielle Nutzung](https://open-meteo.com/en/terms) vorgesehen. Es wird kein API-Schlüssel benötigt. Der ESP32 übermittelt den eingegebenen Ort für die Suche und die gefundenen Koordinaten für Wetterabfragen über HTTPS. Die beiden Hosts sind fest vorgegeben. Die Zertifikatsprüfung nutzt [ISRG Root X1](../certs/ISRG_Root_X1.pem). Bei Änderungen der Zertifikatskette kann ein Firmware-Update erforderlich sein.

### Pomodoro

![Laufender Countdown mit Fortschrittsbalken und Direktsteuerung](readme/fokus.png)

1. Zu **Pomodoro** wischen. Die Schaltfläche unter den Figuren startet, pausiert oder setzt den Countdown fort. Der Balken zeigt den Fortschritt der laufenden Phase. Ein Tipp auf die Figuren öffnet das Menü. Fokus und Pause haben eigene Zeilen. Standard sind 25 und 5 Minuten. Mit **−** und **+** lässt sich die Dauer in Einzelschritten ändern. Ein Tipp auf die Minuten öffnet die Zahlentastatur für Werte von 1 bis 99. Die Eingabe mit **OK** bestätigen.
2. **Start** schließt das Menü und startet den Countdown in Minuten und Sekunden. Tippe erneut, um mit **Pause**, **Weiter** oder **Reset** zu steuern. Die eingestellten Minuten gelten beim nächsten Start der jeweiligen Phase. Reset führt zur startbereiten Fokusphase.
3. Am Ende heben vier unterschiedliche Figuren kurz nacheinander ihre Schilder. Nach der Fokuszeit zeigen sie **TOP!**, nach der Pause **LOS!**. Tippe direkt darunter auf **Pause starten** oder **Fokus starten**. Die Taste zeigt die Dauer der nächsten Phase an.
4. Im Timer bleibt die Abschlusstaste sichtbar. In anderen Vollbildansichten ist sie während der Animation für etwa 2,4 Sekunden aktiv. Danach kannst du jederzeit zurück zu Pomodoro wischen. Ein geöffnetes Menü und ein ausgeschaltetes Display bleiben ungestört.

Die Zeit läuft auch beim Wischen, bei geöffnetem Menü und bei ausgeschaltetem Display weiter. WLAN und Uhrzeit spielen für die Dauer keine Rolle. Ein Neustart beendet die Sitzung. Das Gerät behält die beiden eingestellten Zeiten.

### Live-Counter

Richte das Heimnetz ein und wähle im Dashboard **Live-Counter**. Speichere eine Quelle. Das Display zeigt jede Ziffer mit ihrer Figur an. Die Zeile darunter enthält Quelle oder Status und die Uhrzeit des letzten erfolgreichen Abrufs. Im Menü lässt sich der Zeitstempel ausblenden. Bei Bitcoin kannst du dort direkt zwischen EUR und USD wechseln. Bei einem Fehler bleiben die letzten Werte im Arbeitsspeicher. Striche bedeuten, dass noch kein Wert vorliegt. Eine echte Null bekommt ihre eigene Figur.

| Quelle | Eingaben im Dashboard | Abruf im Live-Modus |
|---|---|---|
| [GitHub Stars](https://docs.github.com/en/rest/repos/repos#get-a-repository) | Öffentliches Repository wie `octocat/Hello-World` | alle 2 Minuten |
| [Bitcoin-Preis](https://mempool.space/api/v1/prices) | EUR oder USD für 1 BTC, ganze Währungseinheiten | jede Minute |
| [YouTube-Abos](https://developers.google.com/youtube/v3/docs/channels/list) | `@Handle` mit ASCII-Zeichen oder 24-stellige Kanal-ID, API-Key für YouTube Data API v3 | jede Minute |
| [Twitch-Follower](https://dev.twitch.tv/docs/api/reference/channels/#get-channel-followers) | Numerische Broadcaster-ID, Client-ID und zugehöriges User Access Token ohne `Bearer` | jede Minute |

YouTube [rundet die öffentliche Zahl auf drei signifikante Stellen ab](https://developers.google.com/youtube/v3/docs/channels#statistics.subscriberCount). Verborgene Abos werden nicht als null gewertet. Für Twitch ein gültiges Token des Kanals oder eines Moderators mit `moderator:read:followers` verwenden. Bei abgelaufenem Token die Quelle erneut speichern. Die Firmware wertet nur die Gesamtzahl aus.

**Neu laden** am Gerät oder **Aktualisieren** im Browser fordert einen neuen Abruf an. Der Mindestabstand beträgt bei GitHub 65 Sekunden, sonst 15 Sekunden. Bei Fehlern versucht es das Gerät nach zwei Minuten erneut. Prüfe bei anhaltenden Fehlern die Internetverbindung, Uhrzeit und Eingaben. Die festen HTTPS-Ziele verwenden die mitgelieferten [Stammzertifikate](../certs/). Der ESP32 verarbeitet Antworten bis knapp 24 KiB bei GitHub und knapp 4 KiB bei den übrigen Diensten.

**Zugangsdaten** nur über das private Geräte-WLAN eintragen. Das lokale Dashboard nutzt HTTP und der ESP32 speichert die Einstellungen unverschlüsselt. Der Status enthält weder API-Key noch Token. **Quelle entfernen** löscht die aktive Konfiguration. Die Auswahl einer anderen Quelle ersetzt die vorherige einschließlich ihrer Zugangsdaten.

### PC-Werte über USB

Ein Tipp im USB-Modus öffnet die Auswahl. Alle Angaben sind Prozentwerte.

| Ansicht | Große Figuren | Untere Zeile |
|---|---|---|
| CPU + GPU | CPU links, GPU rechts | RAM |
| RAM im Fokus | RAM mittig | CPU und GPU |
| Wechsel alle 5 s | Abwechselnd beide Ansichten | Jeweils die übrigen Werte |

| CPU und GPU mit Beispieldaten | RAM mit Beispieldaten |
|:---:|:---:|
| ![Zwei Figurengruppen für CPU und GPU](readme/usb.png) | ![RAM mittig, CPU und GPU darunter](readme/ram.png) |

Die Figurengruppen zeigen mindestens zwei Stellen, z. B. **06** für 6 %. Bei 100 % passen sich beide Gruppen der Breite an. Ohne GPU-Messwert erscheinen dort Striche. Ein gemessener Leerlauf bleibt als **00** erkennbar.

1. Seriellen Monitor schließen und mit `tools/pio-local device list` den Port bestimmen.
2. Am Rechner [usb-stats.py](../tools/usb-stats.py) mit Python und pyserial starten. Unter Linux nutzt der Helfer `/proc`, andernfalls braucht er zusätzlich psutil. Bei der hier verwendeten pipx-Installation enthält die Python-Umgebung von PlatformIO bereits pyserial.
3. Auf **USB** wischen. Nach sechs Sekunden ohne Daten erscheinen Striche. Zum Flashen den Helfer mit Strg+C beenden.

```bash
~/.local/share/pipx/venvs/platformio/bin/python tools/usb-stats.py /dev/ttyUSB0
```

Alternativ in einer Python-Umgebung mit den genannten Paketen `python3 tools/usb-stats.py /dev/ttyUSB0` ausführen. Windows verwendet beispielsweise `python tools/usb-stats.py COM3`. Für die GPU fragt der Helfer die Auslastung der ersten NVIDIA-Karte über `nvidia-smi` ab. Unter Linux kann er auch den vom Treiber bereitgestellten Wert `/sys/class/drm/card*/device/gpu_busy_percent` verwenden. Gibt es keinen nutzbaren Sensor, laufen CPU und RAM weiter. Bei einem Firmware-Update auch den PC-Helfer neu starten.

Der Helfer sendet etwa einmal pro Sekunde eine ASCII-Zeile mit LF bei 115200 Baud. Bei `CYD 34 61 47` steht 34 für CPU, 61 für RAM und 47 für GPU. Das ältere Format `CYD 34 61` bleibt gültig. Im Status steht `usb.gpu = -1` für einen fehlenden Wert. Ungültige Zeilen verwirft der Empfänger. Beim Öffnen des seriellen Ports können manche Boards neu starten.

### Spotify

Das CYD zeigt Titel, Interpret und Fortschritt und steuert das aktive Spotify-Gerät über WLAN. Die Musik läuft zum Beispiel auf dem Handy oder einem Spotify-Connect-Lautsprecher. Nach der Einrichtung können PC und Browser ausgeschaltet bleiben.

| Cover an | Cover aus |
|---|---|
| ![Zwei Figuren umrahmen das Cover im Abendlicht](readme/spotify-cover.png) | ![Vier Figuren halten Musikschilder unter dem Polarlicht](readme/spotify-figures.png) |

Die Bilder stammen direkt vom CYD und zeigen einen Beispieltitel. So sieht er im [Hochformat](readme/spotify-vertical.png) und in [CYD Studio](readme/spotify-studio.png) aus.

#### Einmal verbinden

1. Verbinde das CYD mit dem [Heimnetz](#dashboard-im-heimnetz). Öffne CYD Studio auf einem Handy oder Rechner mit Internetzugang und wähle **Spotify**.
2. Melde dich mit deinem Premium-Konto im [Spotify Developer Dashboard](https://developer.spotify.com/dashboard) an. Erstelle eine eigene App für die **Web API**. Speichere unter **Redirect URIs** exakt diese Adresse ohne abschließenden Schrägstrich.

   ```text
   http://127.0.0.1:43821/callback
   ```

3. Kopiere die **Client ID** der App in CYD Studio. Das Client Secret wird nicht benötigt. Klicke auf **Anmeldung vorbereiten** und anschließend auf **Bei Spotify anmelden**. Erlaube Spotify, den Wiedergabestatus zu lesen und die Wiedergabe zu steuern.
4. Nach der Freigabe meldet der neue Tab, dass die lokale Seite nicht erreichbar ist. Das ist bei diesem Verfahren normal. Kopiere die **vollständige Adresse** aus der Adresszeile, einschließlich `?code=…` und `state`. Füge sie innerhalb von fünf Minuten im ursprünglichen Tab unter **Rückgabeadresse** ein und tippe auf **Verbinden**. Teile die Adresse mit niemandem. Ist sie abgelaufen, starte die Anmeldung neu.
5. Starte einen Titel in deiner Spotify-App. Sobald die Wiedergabe erkannt ist, kannst du den Browser schließen.

Spotify erlaubt für lokale HTTP-Rückgaben eine [Loopback-Adresse](https://developer.spotify.com/personal/documentation/web-api/concepts/redirect_uri). Sie verweist auf das Gerät mit dem Browser. Das CYD tauscht den einmaligen Code selbst über HTTPS mit [PKCE](https://developer.spotify.com/personal/documentation/web-api/concepts/authorization-code-pkce-flow) aus. Das Dashboard bekommt keine Spotify-Tokens. Nutze es nur im vertrauten Netz, da es lokal HTTP verwendet. Das CYD speichert die Client ID und den Refresh-Token unverschlüsselt im Flash. Behandle auch Sicherungen vertraulich.

#### Bedienen

- Die drei Tasten unten springen zurück, pausieren oder setzen fort und springen weiter. Ein ausgegrautes Symbol bedeutet, dass der Befehl gerade nicht verfügbar ist. [Spotify verlangt Premium](https://developer.spotify.com/personal/documentation/web-api/reference/start-a-users-playback) für die Wiedergabesteuerung. Wenn kein Gerät aktiv ist, starte zuerst Musik in Spotify.
- Tippe auf den Titel oder die Figuren und wähle **Cover an** bzw. **Cover aus**. Im Dashboard heißt der Schalter **Albumcover anzeigen**. Das Gerät merkt sich die Wahl. Das Bild bleibt zwischen zwei Figuren. Ohne Cover halten vier Figuren Noten, Herz und Stern hoch.
- **Design** ändert Hintergrund und Figurenpack wie bei der Pixeluhr. Lange Namen erscheinen in mehreren Abschnitten. Das TFT ersetzt Umlaute durch ae, oe und ue. Die Webansicht zeigt die Namen in UTF-8.
- Die Fortschrittsanzeige läuft lokal. Während der Wiedergabe fragt das CYD den Status ungefähr alle sieben Sekunden ab, in Pause alle zwölf Sekunden. Eigene Tastendrücke lösen eine zusätzliche Aktualisierung aus. Beim Wechsel der Ansicht und mit ausgeschaltetem Display ruhen die Abfragen. Spotify kann [Anfragen zeitweise begrenzen](https://developer.spotify.com/personal/documentation/web-api/concepts/rate-limits-personal).
- Nach der Bestätigung von Spotify wechselt das Symbol direkt zwischen Pause und Wiedergabe. Bei einer leeren oder unvollständigen Statusantwort bleiben Titel und Cover kurz sichtbar. Das CYD fragt nach 0,75 Sekunden erneut nach und verlängert bei weiteren Fehlern die Wartezeit auf zwei und fünf Sekunden. Es wiederholt keine Tastendrücke. So löst eine verlorene Antwort auf **Weiter** keinen doppelten Titelsprung aus.
- Das CYD verwendet die verschlüsselte Verbindung zur Wiedergabe möglichst weiter. Für ein neues Cover wechselt es kurz zum Bildserver. Ein Tastendruck während des Downloads kann deshalb einige Sekunden länger dauern. Nach einem Titelsprung wartet das CYD kurz mit dem Bildabruf, damit du schnell weiterblättern kannst.
- Das CYD lädt bei eingeschaltetem Cover eine quadratische JPEG-Vorschau von `i.scdn.co` in den Arbeitsspeicher. Ist das Bild zu groß, fehlt es oder kann der ESP32 es nicht dekodieren, bleiben die Figuren sichtbar. Die Medienbibliothek bleibt unverändert.
- **Verbindung trennen** löscht die lokale Anmeldung. Du kannst der App zusätzlich im [Spotify-Konto](https://www.spotify.com/account/apps/) den Zugriff entziehen. Laut Spotify gilt die [Freigabe für Apps im Developer Dashboard](https://developer.spotify.com/personal/documentation/web-api/concepts/refresh-tokens) für 180 Tage. Wenn das CYD „Erneut verbinden“ anzeigt, trenne die Verbindung und melde dich mit derselben Client ID erneut an.

### SD-Bibliothek

Wähle unter **Medien** ein GIF oder Standbild aus und sende es ans Display. Wiederhole das für weitere Dateien. Bei mindestens zwei Einträgen wischst du im Vollbild **nach oben** zum nächsten und **nach unten** zum vorigen Medium. Alternativ öffnet ein Tipp das Medienmenü. Dort findest du **Zurueck** und **Vor**. Mit **Nr. waehlen** gibst du die gewünschte Position direkt ein. Oben rechts steht die aktuelle Position in der Bibliothek.

**Auto** wechselt zwischen aus, 15, 30, 60 und 300 Sekunden. **Pause** hält GIF und Wechselintervall an. Auch im Menü, in einer anderen Ansicht oder bei ausgeschaltetem Display ruht der Wechsel. **−** und **+** ändern das Tempo in Schritten von 0,25×. Die letzte manuelle Auswahl und das Intervall bleiben über Neustarts erhalten. Automatische Wechsel schreiben keine Einstellungen in den Flash.

### Einstellungen

- Helligkeit von 1 bis 100 %, vier Orientierungen, Display an/aus, Pause, Geschwindigkeit von 0,25× bis 3× und Farbinvertierung speichert das Gerät in NVS. Schalter wirken auf das Gerät. Regler speichern beim Loslassen. Das WLAN bleibt bei ausgeschaltetem Display aktiv.
- Eine Drehung um 90° wechselt zwischen 320 × 240 und 240 × 320. Bereits gespeicherte Inhalte werden verkleinert und zentriert, sofern die Ausrichtung wechselt. Für einen neuen Zuschnitt zuerst drehen und dann das Original erneut auswählen. Die Vorschau verwendet die übertragenen Pixel und Bildzeiten. Ihre Zeitposition ist unabhängig vom ESP32.
- Unter **Netzwerk** lässt sich ein geschütztes 2,4-GHz-WLAN eintragen. SSID und Passwort dürfen höchstens 32 bzw. 63 UTF-8-Bytes lang sein. Das Passwort muss mindestens 8 Bytes lang sein. Ein Verbindungsversuch kann kurz den Funkkanal des Access Points wechseln. Bei Bedarf erneut mit CYD-Display verbinden. Die zweite IP steht im Dialog und beim nächsten Start auf dem TFT, sofern die Verbindung innerhalb der Startfrist zustande kommt.
- Im Heimnetz den [QR-Code oder Gerätenamen](#dashboard-im-heimnetz) verwenden. **Heimnetz entfernen** löscht die gespeicherten Zugangsdaten aus der Anwendung. Der eigene Access Point bleibt verfügbar. Ein Heimnetz im gleichen Subnetz 192.168.4.0/24 kann zu Adresskonflikten führen.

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

Benötigt werden PlatformIO Core und Lese-/Schreibzugriff auf den seriellen Port. Auf dem geprüften Arch-Linux-System läuft PlatformIO 6.2.0 in pipx. Führe die Befehle im Stammverzeichnis des Projekts aus. Der Helfer legt die ESP32-Toolchain in `.pio-core/` im Projekt ab. Der erste Build benötigt Internetzugang zum Paketdownload. Uhr, Touch-Menü, Dashboard und Medien funktionieren danach lokal. Wetterabruf, Live-Counter und automatischer Zeitabgleich per NTP benötigen Internet.

```bash
tools/pio-local device list
tools/pio-local run -e cyd
tools/pio-local run -e cyd -t size
```

[platformio.ini](../platformio.ini) fixiert Espressif32 6.12.0, Arduino-ESP32 2.0.17 und TFT_eSPI 2.5.43. [tools/embed.py](../tools/embed.py) bettet HTML, CSS, JavaScript, Home-Assistant-Paket, Font und Lizenz direkt in die App ein. Bei Webänderungen genügt ein normaler Build und Upload. **Kein `uploadfs` ausführen**, denn eine neue Dateisystem-Partition würde die gespeicherte Datei überschreiben.

Beim ersten Start erzeugt das Gerät ein zufälliges WLAN-Passwort mit zwölf Zeichen und speichert es im NVS. Das Passwort bleibt bei normalen Updates erhalten. Der Standard-Build liest keine lokalen Passwörter ein. Für einen privaten QR-Ausdruck fragt `tools/wifi-qr` das angezeigte Passwort ab und speichert den Code mit `qrencode` unter `.secrets/wifi.png`.

### Mehrere Geräte vorbereiten

Dieselbe öffentliche Firmware kann auf alle Geräte. Nur für einen privaten Build mit vorhandenem Geräteschlüssel nutzt du beim Bauen und beim Upload dieselbe Kennung. Erlaubt sind 1 bis 32 Buchstaben (ASCII), Ziffern, Bindestriche und Unterstriche.

```bash
CYD_UNIT=tisch01 tools/pio-local run -e cyd
CYD_UNIT=tisch01 tools/pio-local run -e cyd -t upload
```

Falls `.secrets/unit-tisch01.txt` existiert, übernimmt dieser private Build den Schlüssel aus der Datei (12–63 Zeichen aus A–Z, a–z, 0–9, Punkt, Unterstrich und Bindestrich). Veröffentliche ein solches Image nicht. Ein bereits im NVS gespeichertes Passwort hat Vorrang. Fehlt die Datei, erzeugt jedes Gerät sein eigenes Passwort. Für mehrere Geräte im selben Heimnetz die jeweilige IP-Adresse nutzen, da der Hostname gleich ist.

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

**microSD im Betrieb** Die Firmware bindet eine lesbare FAT-Karte beim Start ohne Formatierung ein. Die Karte bei ausgeschaltetem Gerät wechseln. Im Medienmenü zeigt die Kopfzeile SD oder Flash an. Im Medienmodus mit aktiver SD-Datei zeigt sie stattdessen die Position in der Bibliothek an. Im Dashboard unter Medien stehen Kapazität und freier Platz. Eine leere Karte lässt das bisherige Bild aus LittleFS sichtbar. Der nächste Upload landet auf der Karte. Ohne lesbare Karte bleibt LittleFS als eigener Speicher verfügbar.

Die SD-Bibliothek umfasst je nach freiem Platz bis zu 1.000 aufbereitete Medien. Im Verzeichnis `/CYD-STUDIO/` belegt die bisherige `current.cyd` den ersten Platz, gefolgt von `clip001.cyd` bis `clip999.cyd`. Das Gerät sucht beim Start diese Namen und belegt beim Upload den ersten freien Platz. Zum Aufräumen das Gerät ausschalten und unerwünschte CYD-Dateien am Rechner von der Karte nehmen. Ohne Karte steht ein einzelnes Medium im internen Flash zur Verfügung.

Neue JPEG-, PNG- und GIF-Dateien über das Dashboard aufbereiten. Direkt kopierte Originale mit der Endung `.gif` spielt die Firmware nicht ab. Die Originaldatei für spätere Zuschnitte auf dem Handy oder Rechner behalten.

| Messwert | Ergebnis |
|---|---:|
| Statischer RAM laut PlatformIO | 94.912 / 327.680 Bytes (29,0 %) |
| Flash der App laut PlatformIO | 1.300.617 / 1.310.720 Bytes (99,2 %) |
| Fertiges Firmware-Image einschließlich Ausrichtung und Prüfsumme | 1.307.200 Bytes, noch 3.520 Bytes im App-Slot frei |
| Obergrenze je aufbereiteter Datei | 32 MiB, abhängig vom freien Speicher |

Der Browser prüft die Dateisignatur, verwendet die integrierten Decoder für JPEG und PNG und verarbeitet GIF-LZW, Interlacing, Farbtabellen, Transparenz und die Behandlung vorheriger Bilder in [web/codec.js](../web/codec.js). Dadurch laufen auch GIFs über gewöhnliches HTTP ohne WebCodecs. Auf dem Gerät liegt eine für das Display aufbereitete CYD1-Datei. Das Original bleibt auf dem hochladenden Gerät und ist für einen anderen Zuschnitt wieder erforderlich.

- Die Normalisierung erhält die Reihenfolge aller GIF-Bilder und speichert die Originalzeiten in Hundertstelsekunden. Jeder Durchlauf beginnt mit einem vollständigen Bild. Danach werden nur geänderte Rechtecke in zehn Zeilen hohen Streifen gespeichert. Unveränderte Bilder behalten ihre Anzeigedauer. Der Browser überprüft das Ergebnis über denselben Datentyp in der Vorschau.
- Die Darstellung verwendet RGB565. Ein Streifen enthält höchstens 3.200 Pixel. Der ESP32 prüft jeweils Längen und Grenzen der Literal- und Rückverweisdaten. Wiedergabe und Uploadprüfung verwalten ihre Lesepositionen getrennt und teilen sich in [src/media.h](../src/media.h) zwei Puffer zu je 6.400 Bytes. Jeweils ein Decoder nutzt die Puffer für einen Streifen. Das Spotify-Cover hat einen eigenen festen Speicherbereich von 8.192 Bytes.
- Die Mindestdauer beträgt 10 ms pro Bild. Große Änderungen können durch Speicher- und SPI-Durchsatz länger benötigen. Die Wiedergabe wiederholt jedes GIF unabhängig von seinem Schleifenzähler. Sie überspringt keine Bilder. Beim Neustart oder einer Drehung beginnt das Medium von vorn. Eine gespeicherte Pause hält dann beim ersten Bild.
- Eingaben sind auf 32 MiB, 8.192 Pixel Kantenlänge und 20 Megapixel bei Standbildern begrenzt. Für GIFs gelten maximal 4.194.304 Pixel pro Leinwand, 1.500 Bilder und 120 Millionen Pixel über alle GIF-Teilbilder. Große Fotos und unruhige GIFs können nach der Umwandlung größer als die Quelle sein. Die praktisch mögliche Dauer richtet sich nach dem Inhalt. Für eine kleinere Datei helfen kürzere Animationen oder weniger wechselnde Flächen. APNG wird nicht als Animation unterstützt.
- Für den Upload müssen die bisherigen Dateien und die neue Datei gleichzeitig Platz haben. Der Server zieht zusätzlich 64 KiB für Dateisystemstrukturen ab. Er empfängt bis zu 4 KiB pro Schritt in `incoming.tmp` und prüft Struktur, exakte Länge und CRC32 vor dem Austausch. LittleFS ersetzt die alte Datei durch Umbenennen. Auf FAT bekommt die geprüfte Datei einen freien Namen. Eine verbliebene `previous.cyd` aus der alten Firmware wird bei fehlender `current.cyd` wiederhergestellt. Ein abgebrochener Upload wird verworfen. Die Prüfung großer Dateien kann beim Start länger dauern. Bei wenig Platz im internen Flash kann zunächst ein sehr kleines, einfarbiges Bild übertragen werden.
- [src/server.cpp](../src/server.cpp) nutzt den HTTP-Server von ESP-IDF auf Core 0. [src/display.cpp](../src/display.cpp) spielt in begrenzten Arbeitsschritten im Arduino-Loop ab. Der Webserver verarbeitet Anfragen nacheinander. Während großer Übertragungen können weitere Anfragen warten. Der Player wartet nie aktiv auf das nächste GIF-Bild.
- `/api/status` und `/api/media` erlauben GET, für Änderungen dienen POST auf `/api/media`, `/api/settings`, `/api/wifi` und `/api/mode`. Der Upload erwartet das vorbereitete CYD1-Format als `application/octet-stream`. Alle API-Aufrufe verlangen `X-CYD: 1`. Host und ggf. Origin müssen zur lokalen IP oder im Heimnetz zu `cyd-display.local` passen. Im Heimnetz erfolgt die Anmeldung über `POST /api/session` mit `login=<Code oder Gerätepasswort>`. Die Antwort setzt ein Cookie für `/api`. `logout` und `all` widerrufen Sitzungen. Bestehende Clients können weiterhin `X-CYD-Key` mit dem Gerätepasswort senden. Direkt verbundene Teilnehmer im WPA2-Netz dürfen das Gerät bedienen. Der Server gibt das Heimnetzpasswort nie zurück.
- `POST /api/automation` mit `create` erzeugt einen separaten Schlüssel, `remove` widerruft ihn. Mit `X-CYD-Automation` gibt `GET /api/status` nur die für das Paket benötigten Felder zurück. Erlaubt sind außerdem genau die vier Befehlsarten in der Tabelle. Kein Zugriff auf Medien, WLAN-Konfiguration, Ortsdaten oder Zugangsverwaltung.
- Für Spotify verwendet das Dashboard `POST /api/spotify` zur Anmeldung und Trennung sowie `GET /api/spotify` für das aktuelle RGB565-Vorschaubild. `POST /api/mode` nimmt `cover=0`, `cover=1` und bei aktiver Wiedergabe `spotify=previous`, `spotify=toggle` oder `spotify=next` an. Der Home-Assistant-Schlüssel erlaubt keine Wiedergabebefehle und keinen Zugriff auf die Titel.
- Für das Datum akzeptiert `POST /api/mode` die Werte `date=0` und `date=1`. Der gesamte Zeitplan wird atomar mit `night=1,88,28,4` gesetzt. Die vier Werte stehen für Aktivierung, Beginn und Ende in Viertelstunden seit Mitternacht und Helligkeitslimit in Prozent. Fehler lassen die bisherige Einstellung intakt.
- HTTP ist unverschlüsselt. Heimnetz nur in vertrauenswürdiger Umgebung einrichten und den Server nicht über Portfreigaben ins Internet stellen. WLAN-Daten liegen ohne Flash-Verschlüsselung im Gerät. Die CRC erkennt Übertragungsfehler und ist kein Identitätsnachweis.

Die Oberfläche verwendet eine lokale Teilmenge von Adwaita Sans unter der [SIL Open Font License](../web/FONT-LICENSE.txt).

## Tests

- Für `/api/mode` gelten `mode=0` für Medien, `mode=2` für Wetter, `mode=3` für Pixeluhr, `mode=4` für Pomodoro, `mode=5` für Live-Counter, `mode=6` für USB und `mode=7` für Spotify. Die Werte für `style` sind 0 für Nacht, 1 für Klassik, 2 für Sakura, 3 für Blau, 4 für Polarlicht, 5 für Wolken, 6 für Weiß und 7 für Hafen. Bei `pack` steht 0 für Auto, 1 für Original, 2 für Blau, 3 für Sternengilde, 4 für Campus und 5 für Perle. `metric` nimmt 0 für CPU + GPU, 1 für RAM oder 2 für automatische Umschaltung an. `fahrenheit` und `showStamp` sind Schalter mit den Werten 0 und 1. Der Status meldet das Uploadziel mit `sd` und den Speicherort des aktuellen Mediums mit `onCard`.
- Die nativen Tests prüfen den Timer einschließlich Zeitüberlauf, vier Counter-Quellen, USB-Zeilen, SD-Reihenfolge, Gesten, zehn Figuren pro Pack, Animation, Schilder, Touch-Ziele, Entprellung, Helligkeitsstufen und Drehung. Die Browserprüfung mit simuliertem Gerätestatus deckt die sieben Modi, acht Hintergründe und die Figurenwahl, Mobilansicht, Animation, SD-Speicher über 4 GiB und den größeren Upload ab.
- Die Diagnoseversion mit `CYD_FACE_TEST=1` kann über `"$python_pio" tools/capture.py` 27 TFT-Auslesungen in `.test-output/` ablegen. Die Wetter- und PC-Ansichten nutzen dabei Testdaten. Die Produktionsfassung enthält diesen Diagnosezugriff nicht.

### Lokal reproduzieren

Für den Test der Pixeluhr einmal vorher `tools/pio-local run -e cyd` ausführen, um die eingebetteten Grafiken zu erzeugen. Die Tests benötigen zusätzlich ImageMagick, DejaVu Sans, Node.js, Playwright, einen Chromium-Browser, g++, cJSON und zlib. Diese Pakete werden zur Nutzung der Firmware nicht benötigt.

```bash
bash tests/fixtures.sh
export NODE_PATH="$PWD/.test-output/node_modules"
node tests/browser.cjs
python3 tests/home_assistant.py  # PyYAML und Jinja2
python3 tests/units.py
g++ -std=c++17 -Wall -Wextra -Werror -I.pio/build/cyd/generated tests/rhythm.cpp -lz -o .test-output/rhythm
.test-output/rhythm
g++ -std=c++17 -Wall -Wextra -Werror tests/dashboard.cpp -o .test-output/dashboard
.test-output/dashboard
python3 tests/usb_stats.py
g++ -std=c++17 -Wall -Wextra -O1 -g -fsanitize=address,undefined tests/decoder.cpp -lz -pthread -o .test-output/decoder
.test-output/decoder .test-output/*.cyd
g++ -std=c++17 -Wall -Wextra -Werror -I/usr/include/cjson tests/modes.cpp src/weather_data.cpp -lcjson -o .test-output/modes
.test-output/modes
g++ -std=c++17 -Wall -Wextra -Werror -I.pio/build/cyd/generated tests/signs.cpp -lz -o .test-output/signs
.test-output/signs > .test-output/signs.raw
g++ -std=c++17 -Wall -Wextra -Werror -I/usr/include/cjson tests/desk.cpp src/desk.cpp -lcjson -o .test-output/desk
.test-output/desk
g++ -std=c++17 -Wall -Wextra -Werror -I/usr/include/cjson tests/spotify.cpp src/spotify_data.cpp -lcjson -o .test-output/spotify
.test-output/spotify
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

Für den Spotify-Gerätetest zuerst mit `bash tests/fixtures.sh` das Test-JPEG erzeugen. Danach die Diagnoseversion mit `CYD_SPOTIFY_TEST=1 tools/pio-local run -e cyd -t upload` installieren und `"$python_pio" tools/capture.py --spotify` ausführen. Sie prüft ohne Zugangsdaten die TLS-Verbindungen und liest fünf TFT-Ansichten mit Beispieldaten aus. HTTP 400 oder 401 sind hier bei den absichtlich nicht autorisierten Anfragen zu erwarten. Beide TFT-Diagnoseversionen sparen Flash, indem sie im Browser die Systemschrift verwenden. Anschließend wieder die normale Firmware installieren.

**Optionaler, schreibender Medientest** nach dem Browsertest. Er aktiviert die Medienansicht und überschreibt mehrere Displayeinstellungen. Er fügt der SD-Karte drei Medien hinzu oder ersetzt das aktuelle Medium im Flash. Er sollte nur auf einem Testgerät oder nach Sicherung verwendet werden. Anschließend wieder die normale Firmware installieren.

```bash
CYD_SELFTEST=1 tools/pio-local run -e cyd -t upload
"$python_pio" tools/monitor.py --reset --test --seconds 36 | tee .test-output/hardware.log
python3 tests/check_log.py .test-output/hardware.log
tools/pio-local run -e cyd -t upload
```

## Wenn die Seite nicht erreichbar ist

**Im Heimnetz** zuerst am CYD das Menü **QR** öffnen. Teste im Browser `http://<angezeigte IP>/ping`. Bei `OK` die Adresse ohne `ping` öffnen und mit dem aktuellen Code anmelden. Bei Namensproblemen [die Hinweise zum Heimnetz](#dashboard-im-heimnetz) beachten.

**Für die direkte Verbindung zum Geräte-WLAN** gelten die folgenden Schritte.

1. Im WLAN-Menü prüfen, ob **CYD-Display** weiterhin ausgewählt ist. Das Gerät stellt kein Internet bereit. Das Handy sollte eine Adresse im Bereich 192.168.4.x und den Router 192.168.4.1 erhalten. Die Adresse des Handys darf nicht 192.168.4.1 sein.
2. [HTTP-Test](http://192.168.4.1/ping) im Browser öffnen. Bei `OK` die [Startseite](http://192.168.4.1/) aufrufen. Das Dashboard benötigt einen aktuellen Browser mit aktiviertem JavaScript. Für den Direktzugang die numerische Adresse mit HTTP verwenden.
3. Im seriellen Monitor zeigen `client joined`, `DHCP`, `TCP connected` und `GET /` die einzelnen Schritte. `clients=0` bedeutet, dass gerade kein WLAN-Teilnehmer am ESP32 angemeldet ist. Bei einem Neustart durch Öffnen des Ports die erneute WLAN-Verbindung abwarten.
4. Bei Speicherfehlern zunächst das Startprotokoll sichern. Ein unbekanntes oder defektes Dateisystem nach einem früher erfolgreichen Start wird nicht automatisch formatiert.
