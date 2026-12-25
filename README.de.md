<h1 align="center">ESP-r34-Clock</h1>
<p align="center"><strong>Eine animierte Pixeluhr für den ESP32 mit Touchscreen</strong></p>
<p align="center"><a href="README.md">English</a> · <strong>Deutsch</strong></p>

![Die zehn animierten Figuren halten die Ziffern 0 bis 9 auf ihren Schildern](docs/readme/figuren.gif)

Auf dem **Cheap Yellow Display (CYD)** hat jede Ziffer ihre eigene Figur. Um **16:56 Uhr** blinzeln die beiden Sechsen gleichzeitig. Eine Minute später macht die Figur ganz rechts Platz für die Sieben.

Ein Tipp aufs Display öffnet das Menü. Dort kannst du die Uhr für den Nachttisch dimmen, zum Wetter wechseln oder ein eigenes GIF abspielen. Für den täglichen Betrieb kann das Handy in der Tasche bleiben.

[Uhrendesigns](#uhrendesigns) · [Touch und Wetter](#touch-und-wetter) · [Dashboard](#dashboard) · [Schnellstart](#schnellstart) · [Handbuch](docs/handbuch.md)

## Uhrendesigns

| Klassik | Blau |
|:---:|:---:|
| ![Klassik um 16:56 mit zwei gleichen Sechsen auf Hellgrün](docs/readme/klassik.png) | ![Blau um 14:48 mit alternativen Figuren vor einem blauen Streifen](docs/readme/blau.png) |
| **Nacht** | **Sakura** |
| ![Nacht um 23:07 mit Mond, Sternen und einer Stadtsilhouette](docs/readme/nacht.png) | ![Sakura um 09:32 mit Kirschblüten und Bergen](docs/readme/sakura.png) |

Alle vier Designs sind in der Firmware enthalten. Die kleine Sekundenanzeige lässt sich separat einschalten. Die Uhr unterstützt das 12- und 24-Stunden-Format, Hoch- und Querformat sowie Berliner Zeit mit automatischer Sommerzeitumstellung oder UTC.

## Touch und Wetter

| Einstellungen am Display | Wetter mit Beispieldaten |
|:---:|:---:|
| ![Touch-Menü mit Moduswahl, Designs, Helligkeit, GIF-Tempo, Sekunden, Pause und Aus](docs/readme/touch.png) | ![Wettervorschau für Berlin mit 18,2 Grad, Wolken, Wind und Luftfeuchte](docs/readme/wetter.png) |

Tippe im Vollbild an eine beliebige Stelle, wähle Modus und Design und schließe das Menü oben rechts mit **X**. Das Gerät merkt sich deine Auswahl auch nach einem Neustart.

- **Nachttisch** – Die Helligkeit reicht von 1 bis 100 %. Bis 10 % kannst du sie in einzelnen Prozentpunkten einstellen. **Aus** schaltet das Display ab. Ein Tipp weckt es wieder.
- **Wetter** – Hinterlege im Dashboard einen Ort oder eine Postleitzahl. Im Wettermodus lädt der ESP32 alle 15 Minuten neue Werte. Bei einem Verbindungsabbruch bleibt die letzte Messung mit Zeitstempel sichtbar.
- **Medien** – Lade ein JPEG, PNG oder GIF hoch. Am Gerät kannst du die Wiedergabe pausieren und das Tempo zwischen 0,25× und 3× einstellen.

## Dashboard

**CYD Studio** läuft direkt auf dem ESP32. Im Browser siehst du die Vorschau, richtest das WLAN ein und stellst Zeitformat, Zeitzone und Displaydrehung ein. Eine zusätzliche App brauchst du dafür nicht.

![CYD Studio im Browser mit Sakura-Vorschau, Designwahl, Helligkeit, Rotation und Zeiteinstellungen](docs/readme/dashboard.png)

Für eigene Bilder und GIFs wählst du unter **Medien** den Bildausschnitt und klickst auf **Auf Display senden**. Der Browser bereitet die Datei für das Display auf. Eine optionale FAT-formatierte microSD bietet Platz für größere Dateien bis **32 MiB**. Ohne Karte nutzt das CYD den internen Flash. Pro Speicher bleibt ein aktives Medium erhalten.

## Schnellstart

Du brauchst ein **ESP32-2432S028R** mit ILI9341-Display, XPT2046-Touchcontroller und 4 MiB Flash, ein USB-Datenkabel und PlatformIO Core. Prüfe bei anderen CYD-Varianten zuerst den [Displaytreiber und die Pinbelegung](docs/handbuch.md#hardware).

### 1. Projekt holen und bauen

```bash
git clone https://github.com/Mini2023/ESP-r34-Clock.git
cd ESP-r34-Clock
tools/pio-local device list
tools/pio-local run -e cyd
```

Der erste Build erzeugt dein Gerätepasswort in `.secrets/ap-password.txt`. Bewahre es privat auf. Auch die erzeugte Firmware enthält dieses Passwort.

### 2. Firmware installieren

[Sichere bei Bedarf den bisherigen Flash](docs/handbuch.md#vor-dem-überschreiben-sichern). Das Beispiel verwendet unter Linux `/dev/ttyUSB0`. Passe den Port in [platformio.ini](platformio.ini) an, falls dein Board unter einem anderen Namen erscheint.

```bash
tools/pio-local run -e cyd -t upload
```

Das Dashboard ist bereits eingebettet. **Kein `uploadfs` ausführen**, da es das gespeicherte Medium im internen Flash überschreiben würde.

### 3. Uhr stellen

1. Verbinde dich mit dem WLAN **CYD-Display** und dem beim Build erzeugten Passwort.
2. Öffne [http://192.168.4.1/](http://192.168.4.1/). Fehlt die Uhrzeit, übernimmt das CYD die Zeit des Browsers.
3. Für den automatischen Zeitabgleich per NTP und aktuelle Wetterdaten richtest du unter **Netzwerk** ein 2,4-GHz-WLAN mit Internetzugang ein.

Ohne Internet läuft die Uhr nach dem Stellen selbstständig weiter. Nach einer Stromunterbrechung musst du das Dashboard erneut öffnen, wenn kein Zeitserver erreichbar ist.

## Weitere Informationen

- [Touch kalibrieren](docs/handbuch.md#direkt-am-display) · [Verbindungsprobleme beheben](docs/handbuch.md#wenn-die-seite-nicht-erreichbar-ist)
- [Speicher und Dateiformat](docs/handbuch.md#speicher-dateiformat-und-grenzen) · [Tests ausführen](docs/handbuch.md#tests) · [Test-GIF](tests/reference.gif)

Wetterdaten von [Open-Meteo](https://open-meteo.com/en/docs) und Ortsdaten von [GeoNames](https://www.geonames.org/) unter [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). Die Bedingungen für die kostenlose Nutzung stehen bei [Open-Meteo](https://open-meteo.com/en/terms). Das Dashboard verwendet Adwaita Sans unter der [SIL Open Font License](web/FONT-LICENSE.txt).
