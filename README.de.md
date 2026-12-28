<h1 align="center">ESP-r34-Clock</h1>
<p align="center"><strong>Eine animierte Pixeluhr für den ESP32 mit Touchscreen</strong></p>
<p align="center"><a href="README.md">English</a> · <strong>Deutsch</strong></p>

![Die zehn animierten Figuren halten die Ziffern 0 bis 9 auf ihren Schildern](docs/readme/figuren.gif)

Auf dem **Cheap Yellow Display (CYD)** hat jede Ziffer ihre eigene Figur. Um **16:56 Uhr** blinzeln die beiden Sechsen gleichzeitig. Eine Minute später macht die Figur ganz rechts Platz für die Sieben.

Wische nach links oder rechts zwischen **Uhr, Wetter, Pomodoro, Live-Counter, USB, Spotify und Medien**. Ein Tipp öffnet die Einstellungen des aktuellen Modus. Die Figuren zeigen auch die verbleibende Fokuszeit, den Live-Wert und die Auslastung von CPU, GPU und RAM.

[Uhrendesigns](#uhrendesigns) · [Touch und Wetter](#touch-und-wetter) · [Dashboard](#dashboard) · [Schnellstart](#schnellstart) · [Handbuch](docs/handbuch.md)

## CYD Studio · Hafen

[**Schnellstartkarte**](output/pdf/CYD-Studio-Schnellstart.pdf) · [Abendlicht](docs/handbuch.md#abendlicht) · [Bedienung](docs/handbuch.md#direkt-am-display)

| Morgen | Abend | Nacht |
|:---:|:---:|:---:|
| ![Morgenlicht](docs/readme/morgen.png) | ![Sonnenuntergang](docs/readme/abend.png) | ![Hafennacht](docs/readme/hafennacht.png) |

Der Hafen wechselt ab 06:00, 09:00, 17:00 und 21:00 Uhr die Farben. Im Uhrmenü kannst du das Datum einblenden. Wische nach unten für die Schnellwahl oder tippe im Menü auf den Modusnamen. Unter **Display → Abendlicht** lässt sich das Display nachts per Zeitplan dimmen.

## Uhrendesigns

| Klassik | Blau |
|:---:|:---:|
| ![Klassik um 16:56 mit zwei gleichen Sechsen auf Hellgrün](docs/readme/klassik.png) | ![Blau um 14:48 mit alternativen Figuren vor einem blauen Streifen](docs/readme/blau.png) |
| **Nacht** | **Sakura** |
| ![Nacht um 23:07 mit Mond, Sternen und einer Stadtsilhouette](docs/readme/nacht.png) | ![Sakura um 09:32 mit Kirschblüten und Bergen](docs/readme/sakura.png) |
| **Polarlicht** | **Wolken** |
| ![Sternengilde vor dem Polarlicht](docs/readme/polarlicht.png) | ![Campus über der Schule](docs/readme/wolken.png) |
| **Weiß** | **USB im weißen Design** |
| ![Perle auf weißem Hintergrund](docs/readme/weiss.png) | ![CPU und GPU mit Figuren, RAM darunter](docs/readme/usb.png) |

Unter **Design** kombinierst du acht Hintergründe mit fünf Figurenpacks. **Auto** kombiniert Polarlicht mit der grünen Sternengilde, Wolken und Hafen mit dem blauen Campus-Pack und Weiß mit Perle. Die Figuren sitzen auf den Schildern oder halten sie vor dem Körper, seitlich oder über dem Kopf. Die kleine Sekundenanzeige lässt sich separat einschalten. Die Uhr unterstützt das 12- und 24-Stunden-Format, Hoch- und Querformat sowie Berliner Zeit mit automatischer Sommerzeitumstellung oder UTC.

## Touch und Wetter

| Einstellungen am Display | Wetter mit Beispieldaten |
|:---:|:---:|
| ![Einstellungen der Pixeluhr](docs/readme/touch.png) | ![Wetter mit zwei Figuren bei 5,7 Grad und Regen](docs/readme/wetter.png) |
| **Figurenauswahl** | **Fokus geschafft** |
| ![Vorschau der Campus-Figuren](docs/readme/design.png) | ![Vier Figuren und die Taste Pause starten](docs/readme/pause.png) |

Wische zum gewünschten Modus und tippe für die passenden Einstellungen. **Display** öffnet Helligkeit, Drehung und Farbinvertierung. Mit **X** schließt du das Menü. Das Gerät merkt sich deine Auswahl auch nach einem Neustart.

- **Nachttisch** – Die Helligkeit reicht von 1 bis 100 %. Bis 10 % kannst du sie in einzelnen Prozentpunkten einstellen. **Aus** schaltet das Display ab. Ein Tipp weckt es wieder.
- **Wetter** – Gib eine deutsche PLZ direkt am Display oder einen Ort im Dashboard ein. Wähle °C oder °F. Im Wettermodus lädt der ESP32 alle 15 Minuten neue Werte. Bei einem Verbindungsabbruch bleibt die letzte Messung mit Zeitstempel sichtbar.
- **[Pomodoro](docs/handbuch.md#pomodoro)** – Stelle Fokus und Erholung auf jeweils 1 bis 99 Minuten. Tippe die Minuten an, um den Wert direkt einzugeben. Am Ende erscheint die Taste **Pause starten** oder **Fokus starten** unter den vier Figuren.
- **[Live-Counter](docs/handbuch.md#live-counter)** – Wähle GitHub Stars, den Bitcoin-Preis in EUR oder USD, YouTube-Abos oder Twitch-Follower im Dashboard. YouTube und Twitch benötigen eigene API-Zugangsdaten.
- **[USB](docs/handbuch.md#pc-werte-über-usb)** – Der [PC-Helfer](tools/usb-stats.py) sendet CPU, RAM und bei unterstütztem Treiber die GPU-Auslastung. Wähle **CPU + GPU**, **RAM im Fokus** oder den Wechsel alle fünf Sekunden.
- **[Spotify](docs/handbuch.md#spotify)** – Steuere mit Spotify Premium dein aktives Gerät per WLAN. Das CYD zeigt Titel, Interpret und Fortschritt. Über den Cover-Schalter wechselst du zwischen dem Albumcover mit zwei Figuren und vier Figuren mit Musikschildern. Die Einrichtung erfolgt einmalig im Dashboard.
- **[Medien](docs/handbuch.md#sd-bibliothek)** – Wische im Vollbild nach oben oder unten oder wähle die Nummer im Menü. Der automatische Wechsel bietet 15, 30, 60 oder 300 Sekunden. Die Wiedergabe lässt sich pausieren und zwischen 0,25× und 3× einstellen.

## Dashboard

**CYD Studio** läuft direkt auf dem ESP32. Im Browser siehst du die Vorschau, richtest das WLAN ein und stellst Zeitformat, Zeitzone und Displaydrehung ein. Eine zusätzliche App brauchst du dafür nicht.

**Schon im Heimnetz?** Öffne [cyd-display.local](http://cyd-display.local/) oder tippe am Gerät auf **QR**. Dort stehen die aktuelle IP und dein Einmalcode. Der Browser bleibt bis zu 30 Tage angemeldet. Nutze das Dashboard nur im vertrauten lokalen Netz (HTTP). Unter **Netzwerk → Home Assistant** findest du das [optionale Paket](docs/handbuch.md#home-assistant).

![CYD Studio mit Pomodoro-Vorschau, Designwahl und einstellbarer Fokus- und Erholungsdauer](docs/readme/dashboard.png)

Für eigene Bilder und GIFs wählst du unter **Medien** den Bildausschnitt und klickst auf **Auf Display senden**. Der Browser bereitet die Datei für das Display auf. Eine FAT-formatierte microSD bietet je nach freiem Platz bis zu **1.000 Medien** mit maximal **32 MiB je Datei**. Ohne Karte behält das CYD ein einzelnes Medium im internen Flash.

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

### 3. Heimnetz einrichten

1. Bei der ersten Einrichtung tippe am Gerät auf **QR → WLAN-Code**. Scanne den Code mit dem Handy, um dich mit **CYD-Display** zu verbinden. Tippe dann auf **Dashboard**.
2. Öffne [http://192.168.4.1/](http://192.168.4.1/). Fehlt die Uhrzeit, übernimmt das CYD die Zeit des Browsers.
3. Richte unter **Netzwerk → WLAN einrichten** ein 2,4-GHz-WLAN ein. Für den Zeitabgleich per NTP und aktuelle Wetterdaten braucht das CYD Internetzugang.
4. Wechsle zurück ins Heimnetz. Tippe auf das Display, dann oben links auf **QR**. Scanne den Code mit dem Handy oder öffne die angezeigte Adresse im Browser und gib den Einmalcode ein.

Ohne Internet läuft die Uhr nach dem Stellen selbstständig weiter. Nach einer Stromunterbrechung musst du das Dashboard erneut öffnen, wenn kein Zeitserver erreichbar ist.

## Weitere Informationen

- [Touch kalibrieren](docs/handbuch.md#direkt-am-display) · [Verbindungsprobleme beheben](docs/handbuch.md#wenn-die-seite-nicht-erreichbar-ist)
- [Speicher und Dateiformat](docs/handbuch.md#speicher-dateiformat-und-grenzen) · [Tests ausführen](docs/handbuch.md#tests) · [Test-GIF](tests/reference.gif)

Wetterdaten von [Open-Meteo](https://open-meteo.com/en/docs) und Ortsdaten von [GeoNames](https://www.geonames.org/) unter [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). Die Bedingungen für die kostenlose Nutzung stehen bei [Open-Meteo](https://open-meteo.com/en/terms). Das Dashboard verwendet Adwaita Sans unter der [SIL Open Font License](web/FONT-LICENSE.txt).
