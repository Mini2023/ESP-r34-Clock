<h1 align="center">ESP-r34-Clock</h1>
<p align="center"><strong>Eine animierte Pixeluhr für den ESP32 mit Touchscreen</strong></p>
<p align="center"><a href="README.md">English</a> · <strong>Deutsch</strong></p>

> [!TIP]
> **[Im Browser flashen (ohne Installation) →](https://mini2023.github.io/ESP-r34-Clock/)**
>
> Verbinde das CYD per USB-Datenkabel und öffne die Seite am Computer in Chrome oder Edge. **Beim Update** lässt du **Erase device** deaktiviert, damit Einstellungen und Medien erhalten bleiben.

**Englisch ist die Standardsprache** auf der Uhr und in CYD Studio. Tippe am Touchscreen auf **Display → Language EN**, um auf Deutsch zu wechseln. Über **Display → Sprache DE** wechselst du zurück auf Englisch. In CYD Studio wählst du unter **Display** die Option **EN** oder **DE**. Die Auswahl gilt für beide Oberflächen und bleibt bei Neustarts und Updates erhalten.

![Die zehn animierten Figuren halten die Ziffern 0 bis 9 auf ihren Schildern](docs/readme/figuren.gif)

Auf dem **Cheap Yellow Display (CYD)** hat jede Ziffer ihre eigene Figur. Um **16:56 Uhr** blinzeln die beiden Sechsen gleichzeitig. Eine Minute später macht die Figur ganz rechts Platz für die Sieben.

**Neu in CYD Studio** · Mit Pomodoro, Live-Counter, PC-Werten über USB und der Spotify-Fernbedienung gibt es jetzt sieben statt drei Modi. Für die Pixeluhr stehen acht Hintergründe und fünf Figurenpacks zur Wahl. Auf einer microSD-Karte kannst du bis zu 1.000 Bilder und GIFs sammeln.

[Schnellstart](#schnellstart) · [Sieben Modi](#sieben-modi) · [Uhrendesigns](#uhrendesigns) · [Spotify](#spotify) · [Dashboard](#dashboard) · [Home Assistant](#home-assistant)

[Handbuch](docs/handbuch.md) · [Schnellstartkarte zum Ausdrucken](output/pdf/CYD-Studio-Schnellstart.pdf)

## Sieben Modi

| Pixeluhr am Abend | Schnellwahl |
|:---:|:---:|
| ![Vier Figuren zeigen die Uhrzeit am Hafen bei Sonnenuntergang](docs/readme/abend.png) | ![Sieben Kacheln mit einem Stern am aktiven Spotify-Modus](docs/readme/spotify-grid.png) |

**Wische nach links oder rechts**, um die Modi der Reihe nach zu wechseln. Das CYD merkt sich den letzten Modus auch nach einem Neustart.

**Wische nach unten** für die Schnellwahl. Im Medienmodus blätterst du damit durch die Dateien. Die Schnellwahl erreichst du in jedem Modus über das Menü. Tippe dazu auf den Hintergrund und dann auf den Modusnamen mit dem Kachelsymbol.

| Modus | Das siehst du | Das brauchst du |
|---|---|---|
| [Pixeluhr](#uhrendesigns) | Uhrzeit mit Figuren, auf Wunsch mit Wochentag, Datum und Sekunden | Uhrzeit vom Browser oder einem Zeitserver |
| [Wetter](#wetter-und-live-counter) | Temperatur, Wetterlage, Wind und Luftfeuchte | Internet und einen Ort |
| [Pomodoro](#pomodoro) | Countdown für Fokus und Pause | Nur das CYD |
| [Live-Counter](#wetter-und-live-counter) | GitHub-Sterne, Bitcoin-Kurs, YouTube-Abos oder Twitch-Follower | Internet, für YouTube oder Twitch zusätzlich eigene Zugangsdaten |
| [USB](#usb) | Auslastung von CPU, RAM und optional GPU | Einen PC mit laufendem USB-Helfer |
| [Spotify](#spotify) | Titel, Interpret, Fortschritt und Wiedergabesteuerung | WLAN mit Internet, Premium und ein aktives Wiedergabegerät |
| [Medien](#medien) | Eigene Bilder und GIFs | Internen Flash oder eine microSD-Karte |

Tippe für die Einstellungen auf eine Figur oder den Hintergrund. **X** schließt das Menü. Reagiert der Touchscreen versetzt, halte im Vollbild zwei Sekunden lang gedrückt, lass los und tippe nacheinander auf die beiden Kreuze. [Bedienung am Display](docs/handbuch.md#direkt-am-display)

## Uhrendesigns

Unter **Design** wählst du mit den oberen Pfeilen den Hintergrund und mit den unteren das Figurenpack. Zur Auswahl stehen **Original**, **Blau**, **Sternengilde**, **Campus** und **Perle**. **Auto** wählt die passenden Figuren zum Hintergrund. Ein fest gewähltes Pack bleibt beim Wechsel von Hintergrund und Modus aktiv, auch bei Spotify.

| Polarlicht | Wolken | Weiß | Hafen |
|:---:|:---:|:---:|:---:|
| ![Sternengilde unter dem Polarlicht](docs/readme/polarlicht.png) | ![Campus über der Schule](docs/readme/wolken.png) | ![Perle vor weißem Hintergrund](docs/readme/weiss.png) | ![Campus am Hafen bei Tag](docs/readme/tag.png) |
| **Klassik** | **Blau** | **Nacht** | **Sakura** |
| ![Originalfiguren auf Hellgrün](docs/readme/klassik.png) | ![Blaue Figuren vor einem blauen Streifen](docs/readme/blau.png) | ![Stadt im Mondlicht](docs/readme/nacht.png) | ![Kirschblüten vor den Bergen](docs/readme/sakura.png) |

[Figurenauswahl](docs/readme/design.png) · [Alle 30 neuen Figuren](docs/readme/packs.png) · [Hochformat](docs/readme/hafen-hoch.png)

Im **Hafen** richtet sich das Licht nach der eingestellten Zeitzone. Um [06:00 Uhr](docs/readme/morgen.png) beginnt der Morgen, um [09:00 Uhr](docs/readme/tag.png) der Tag, um [17:00 Uhr](docs/readme/abend.png) der Abend und um [21:00 Uhr](docs/readme/hafennacht.png) die Nacht. Unter **Nur Vorschau** kannst du im Dashboard alle vier Lichtstimmungen ausprobieren, ohne die Gerätezeit zu ändern.

| Uhrmenü | Abendlicht |
|:---:|:---:|
| ![Zeitformat, Zeitzone, Sekunden und Datum am Touchscreen](docs/readme/touch.png) | ![Beispiel für ein Helligkeitslimit von 4 % zwischen 22 und 7 Uhr](docs/readme/abendlicht.png) |

- **Pixeluhr** bietet das 12- und 24-Stunden-Format, UTC oder Berliner Zeit mit automatischer Zeitumstellung. Datum und Sekunden lassen sich einzeln einblenden.
- **Display** öffnet die Einstellungen für Drehung, Farbinvertierung und Helligkeit. Du kannst zwischen 1 und 100 % wählen, bis 10 % in einzelnen Prozentpunkten. **Aus** schaltet die Anzeige ab. Ein Tipp weckt sie wieder.
- **[Abendlicht](docs/handbuch.md#abendlicht)** dimmt das Display sanft nach einem täglichen Zeitplan. Die Funktion ist anfangs ausgeschaltet. Voreingestellt sind 4 % von 22:00 bis 07:00 Uhr. Das Limit ist von 1 bis 30 % wählbar. Ist die Anzeige schon dunkler, bleibt sie so.

## Pomodoro

| Fokuszeit | Zeit für die Pause |
|:---:|:---:|
| ![Countdown mit Fortschrittsbalken und Taste zum Anhalten](docs/readme/fokus.png) | ![Vier Figuren zeigen TOP! über der Taste zum Starten der Pause](docs/readme/pause.png) |

Voreingestellt sind **25 Minuten Fokus und 5 Minuten Pause**. Tippe auf die Figuren und dann auf die jeweilige Minutenangabe, um 1 bis 99 Minuten einzugeben. Mit der unteren Taste startest du den Countdown, hältst ihn an oder setzt ihn fort. Sobald die Figuren **TOP!** oder **LOS!** zeigen, startest du darunter die nächste Phase.

Der [Timer](docs/handbuch.md#pomodoro) läuft beim Moduswechsel und bei ausgeschaltetem Display weiter. Ein Neustart beendet die Sitzung. Die eingestellten Zeiten bleiben erhalten.

## Wetter und Live-Counter

Unter **[Wetter](docs/handbuch.md#wetter)** kannst du eine deutsche PLZ direkt am Touchscreen eingeben. Für andere Länder gibst du in CYD Studio den Ort oder die PLZ mit Länderkürzel ein. Du kannst zwischen °C und °F wählen. Im Wettermodus lädt das CYD alle 15 Minuten neue Daten. Bei einem Verbindungsabbruch bleibt die letzte Messung mit Zeitstempel sichtbar. [Wetter mit Beispieldaten](docs/readme/wetter.png)

Für den **[Live-Counter](docs/handbuch.md#live-counter)** wählst du in CYD Studio eine Quelle. Solange der Modus aktiv ist, aktualisiert das CYD die Anzahl der Sterne eines öffentlichen GitHub-Projekts alle zwei Minuten. Den Bitcoin-Kurs in EUR oder USD, YouTube-Abos und Twitch-Follower ruft es jede Minute ab. Nur YouTube und Twitch benötigen eigene API-Zugangsdaten. Gib sie über das private Geräte-WLAN ein.

## USB

| CPU und GPU | RAM im Fokus |
|:---:|:---:|
| ![Zwei Figurengruppen für CPU und GPU, darunter die RAM-Auslastung](docs/readme/usb.png) | ![RAM in der Mitte, CPU und GPU darunter](docs/readme/ram.png) |

Schließe ein USB-Datenkabel an, beende den seriellen Monitor und starte den [PC-Helfer](tools/usb-stats.py) mit Python und `pyserial`. Außerhalb von Linux brauchst du zusätzlich `psutil`. Passe den Port an deinen Rechner an.

```bash
python3 tools/usb-stats.py /dev/ttyUSB0
```

Die Werte kommen etwa einmal pro Sekunde an. Du kannst eine Ansicht fest einstellen oder alle fünf Sekunden wechseln lassen. Für die GPU braucht der Helfer `nvidia-smi` oder einen Linux-Treiber mit `gpu_busy_percent`. Fehlt der Messwert, erscheinen dort Striche. Beende den Helfer vor dem Flashen mit **Strg+C**. [USB-Einrichtung und Windows-Beispiel](docs/handbuch.md#pc-werte-über-usb)

## Spotify

Steuere die Musikwiedergabe auf deinem Handy oder einem Spotify-Connect-Lautsprecher direkt über WLAN. Nach der Einrichtung **kann der PC ausgeschaltet bleiben**. Tippe unten in der Mitte auf Wiedergabe oder Pause. Die äußeren Tasten springen zum vorherigen oder nächsten Titel. Die gleichen Tasten findest du in CYD Studio.

| Cover an | Cover aus |
|:---:|:---:|
| ![Zwei Figuren umrahmen das Beispielcover im Abendlicht](docs/readme/spotify-cover.png) | ![Vier Figuren halten Noten, Herz und Stern unter dem Polarlicht](docs/readme/spotify-figures.png) |

Tippe auf den Titel oder die Figuren, um das Cover ein- oder auszuschalten. In CYD Studio heißt der Schalter **Albumcover anzeigen**. Das CYD merkt sich die Auswahl. Fehlt das Cover, bleiben die Figuren sichtbar.

Liefert Spotify kurzzeitig keinen Status, bleibt der Titel sichtbar, während das CYD erneut nachfragt. Einen Titelsprung wiederholt es dabei nie automatisch. [Hochformat](docs/readme/spotify-vertical.png) · [Hilfe zu Verbindung und Wiedergabe](docs/handbuch.md#spotify)

<details>
<summary><strong>Spotify Premium verbinden</strong></summary>

1. [Verbinde das CYD mit dem Heimnetz](#schnellstart). Erstelle im [Spotify Developer Dashboard](https://developer.spotify.com/dashboard) eine eigene App für die Web API. Speichere diese Redirect URI exakt so, ohne abschließenden Schrägstrich.

   ```text
   http://127.0.0.1:43821/callback
   ```

2. Trage unter **CYD Studio → Spotify** die Client ID deiner App ein. Ein Client Secret brauchst du dafür nicht. Wähle **Anmeldung vorbereiten**, dann **Bei Spotify anmelden** und erlaube den Zugriff.
3. Der neue Tab meldet, dass die lokale Seite nicht erreichbar ist. Das ist bei diesem Verfahren normal. Kopiere innerhalb von fünf Minuten die **vollständige Adresse** aus dem neuen Tab in das Feld **Rückgabeadresse** im ursprünglichen Tab. Tippe auf **Verbinden**. Halte die Rückgabeadresse geheim.
4. Starte in Spotify einen Titel. Sobald er auf dem CYD erscheint, kannst du den Browser schließen.

</details>

## Medien

Ziehe ein JPEG, PNG oder GIF in **Medien**. **Fit** zeigt das ganze Bild, **Fill** schneidet es mittig zu und **Stretch** streckt es auf die Displaygröße. Der Browser bereitet die Datei lokal auf. **Auf Display senden** ersetzt die einzelne Datei im internen Flash oder ergänzt die [SD-Bibliothek](docs/handbuch.md#sd-bibliothek).

Auf eine FAT-formatierte microSD-Karte passen je nach freiem Platz **bis zu 1.000 Dateien mit jeweils bis zu 32 MiB**. Wische nach oben für die nächste und nach unten für die vorherige Datei. Alternativ wählst du die Nummer direkt oder lässt das CYD alle 15, 30, 60 oder 300 Sekunden wechseln. **Pause** hält die Animation und den automatischen Wechsel an. Das GIF-Tempo reicht von 0,25× bis 3×.

## Dashboard

**CYD Studio** läuft direkt auf dem ESP32. Am Handy oder Rechner kannst du Designs ausprobieren, Medien hochladen und alle sieben Modi einrichten. Nach dem Stellen läuft die Uhr offline weiter. Die Online-Dienste und der automatische Zeitabgleich brauchen Internet.

<p align="center"><img src="docs/readme/spotify-studio.png" width="720" alt="CYD Studio mit allen sieben Modi, Spotify-Vorschau mit Beispieldaten, Hintergrundwahl und Displayeinstellungen"></p>

**Schon im Heimnetz?** Tippe am CYD auf **QR**. Scanne den Code oder öffne [cyd-display.local](http://cyd-display.local/) bzw. die angezeigte IP und gib die sechs Ziffern ein. Lass das QR-Menü bis zur Anmeldung offen. Der Einmalcode verfällt nach zwei Minuten oder beim Schließen des Menüs.

Das CYD merkt sich bis zu vier Browser für höchstens 30 Tage. Unter **Netzwerk** kannst du den aktuellen oder alle Browser abmelden. Das [lokale Dashboard](docs/handbuch.md#dashboard-im-heimnetz) nutzt HTTP. Verwende es nur im vertrauten Netz und richte keine Portfreigabe ein.

### Home Assistant

Lade unter **Netzwerk → Home Assistant** das [Paket](web/cyd.yaml) herunter, lege es unter `packages/cyd.yaml` ab und erstelle einen eigenen Schlüssel. Kopiere die einmalig angezeigte Zeile in `secrets.yaml`. Die [Anleitung](docs/handbuch.md#home-assistant) zeigt, wie du Pakete aktivierst und die Konfiguration prüfst.

Home Assistant liest alle 15 Sekunden Displayzustand, Helligkeit, Modus, Timer und die Auslastung von CPU, GPU und RAM aus. Mit vier Befehlen kannst du das Display ein- und ausschalten, die Helligkeit einstellen, den Modus wechseln und den Timer steuern.

## Schnellstart

### Unterstützte Boards und Voraussetzungen

- **ESP32-2432S028R** (Cheap Yellow Display) mit ILI9341-Display, XPT2046-Touchcontroller und 4 MiB Flash. Prüfe bei anderen CYD-Varianten zuerst den [Displaytreiber und die Pinbelegung](docs/handbuch.md#hardware).
- USB-Datenkabel und Chrome oder Edge mit Web Serial am Computer. Eine microSD-Karte ist optional.

Beende den seriellen Monitor und den USB-Helfer. [Sichere den bisherigen Flash](docs/handbuch.md#vor-dem-überschreiben-sichern). Öffne den **[Web-Flasher](https://mini2023.github.io/ESP-r34-Clock/)**, klicke auf **Install ESP-r34-Clock**, wähle den seriellen Anschluss des CYD und bestätige. Nach dem Neustart kannst du [CYD Studio öffnen](#cyd-studio-öffnen).

> [!WARNING]
> **Nie `uploadfs` ausführen.** CYD Studio ist bereits eingebettet. Ein Dateisystem-Upload überschreibt die internen Medien. Lass **Erase device** beim Update deaktiviert. Die zusammengeführte Binärdatei für `0x0` ist nur für Neuinstallationen gedacht und überschreibt gespeicherte Einstellungen.

Beim Wechsel von einer Firmware mit eingebettetem Passwort erzeugt das CYD ein neues Gerätepasswort, falls noch keines gespeichert ist. Ist das Heimnetz bereits eingerichtet, melde dich mit dem [QR-Einmalcode](#dashboard) an.

### Aus dem Quellcode mit PlatformIO bauen

Für die Entwicklung brauchst du PlatformIO Core. In einem vorhandenen Projektordner führst du vor dem Upload `git pull --ff-only` und `tools/pio-local run -e cyd` aus. Für eine neue Arbeitskopie verwendest du die folgenden Befehle.

```bash
git clone https://github.com/Mini2023/ESP-r34-Clock.git
cd ESP-r34-Clock
tools/pio-local device list
tools/pio-local run -e cyd
```

Der Standard-Build funktioniert ohne `.secrets/`. Du kannst dieselbe Firmware auf [mehrere Geräte](docs/handbuch.md#mehrere-geräte-vorbereiten) flashen. Jedes CYD erzeugt beim ersten Start ein zufälliges zwölfstelliges WLAN-Passwort und speichert es dauerhaft im NVS. Für öffentliche Builds lässt du `CYD_UNIT` ungesetzt. Bei privaten Builds mit Kennung kann ein vorhandener Geräteschlüssel eingebettet sein.

Bewahre Sicherungen privat auf. Sie können WLAN-Zugangsdaten, Spotify-Tokens und eigene Medien enthalten. Das Linux-Beispiel nutzt `/dev/ttyUSB0`. Passe bei Bedarf den Port in [platformio.ini](platformio.ini) an. Lade die Firmware dann mit folgendem Befehl hoch.

```bash
tools/pio-local run -e cyd -t upload
```

### CYD Studio öffnen

1. Tippe auf das Display und dann auf **QR → Wi-Fi code** (auf Deutsch **QR → WLAN-Code**). Scanne den Code oder gib das daneben oder darunter angezeigte Passwort für **CYD-Display** ein. Bleibe auch bei „Kein Internet“ verbunden. Halte Code und Passwort privat. Beide sind jeweils 45 Sekunden und nur ohne gespeichertes Heimnetz sichtbar.
2. Tippe auf **Dashboard** und scanne den zweiten Code oder öffne [http://192.168.4.1/](http://192.168.4.1/). Fehlt die Uhrzeit, übernimmt das CYD die Zeit des Browsers.
3. Für die Online-Funktionen speicherst du unter **Netzwerk → WLAN einrichten** ein passwortgeschütztes 2,4-GHz-WLAN. Wechsle am Handy zurück in dieses Netz und [melde dich per QR-Code an](#dashboard).

Mit Internetzugang gleicht das CYD die Uhrzeit automatisch per NTP ab. Nach einem Stromausfall ohne Internet öffnest du das Dashboard erneut, um die Uhr zu stellen.

## Weitere Informationen

- [Touch kalibrieren](docs/handbuch.md#direkt-am-display) · [Verbindungsprobleme beheben](docs/handbuch.md#wenn-die-seite-nicht-erreichbar-ist)
- [Speicher und Dateiformat](docs/handbuch.md#speicher-dateiformat-und-grenzen) · [Tests ausführen](docs/handbuch.md#tests) · [Test-GIF](tests/reference.gif)

Wetterdaten von [Open-Meteo](https://open-meteo.com/en/docs) und Ortsdaten von [GeoNames](https://www.geonames.org/) unter [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). Die Bedingungen für die kostenlose Nutzung stehen bei [Open-Meteo](https://open-meteo.com/en/terms). Das Dashboard verwendet Adwaita Sans unter der [SIL Open Font License](web/FONT-LICENSE.txt).
