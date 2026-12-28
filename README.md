<h1 align="center">ESP-r34-Clock</h1>
<p align="center"><strong>An animated pixel clock for the ESP32 with touchscreen controls</strong></p>
<p align="center"><strong>English</strong> · <a href="README.de.md">Deutsch</a></p>

![Ten animated characters holding signs numbered 0 through 9](docs/readme/figuren.gif)

On the **Cheap Yellow Display (CYD)**, each digit has its own character. At **16:56**, the two sixes blink in sync. A minute later, the character on the far right makes way for the seven.

Swipe left or right to cycle through **clock, weather, Pomodoro, live counter, USB, Spotify and media**. Tap to open settings for the current mode. The characters also show your remaining focus time, the live count and CPU, GPU and RAM usage.

[Clock faces](#clock-faces) · [Touch controls and weather](#touch-controls-and-weather) · [Dashboard](#dashboard) · [Quick start](#quick-start) · [Manual (German)](docs/handbuch.md)

## CYD Studio · Hafen

[**Quick start card in German**](output/pdf/CYD-Studio-Schnellstart.pdf) · [Display controls](docs/handbuch.md#direkt-am-display)

| Morning | Evening | Night |
|:---:|:---:|:---:|
| ![Sunrise](docs/readme/morgen.png) | ![Sunset](docs/readme/abend.png) | ![Moonlight](docs/readme/hafennacht.png) |

The harbour changes colour at 06:00, 09:00, 17:00 and 21:00. Toggle the date on the clock. Swipe down to open the six-mode launcher or tap the mode name in the menu. Under **Display → Abendlicht**, set an optional overnight brightness cap.

## Clock faces

| Classic | Blue |
|:---:|:---:|
| ![Classic at 16:56 with two identical sixes on a light green background](docs/readme/klassik.png) | ![Blue at 14:48 with alternate characters against a blue stripe](docs/readme/blau.png) |
| **Night** | **Sakura** |
| ![Night at 23:07 with the moon, stars, and a city skyline](docs/readme/nacht.png) | ![Sakura at 09:32 with cherry blossoms and mountains](docs/readme/sakura.png) |
| **Polarlicht · Northern lights** | **Wolken · Clouds** |
| ![Star guild under the northern lights](docs/readme/polarlicht.png) | ![Campus cast above the school](docs/readme/wolken.png) |
| **Weiß · White** | **USB on white** |
| ![Perle on a white background](docs/readme/weiss.png) | ![CPU and GPU groups with RAM below](docs/readme/usb.png) |

Open **Design** to combine eight backgrounds with five character packs. **Auto** pairs Polarlicht with the green Sternengilde cast, Wolken with the blue Campus cast and Weiß with Perle. Characters sit on their signs or hold them overhead, in front or to one side. You can toggle the small seconds display independently. The clock supports 12- and 24-hour time, portrait and landscape layouts, and a choice of UTC or Berlin time with automatic daylight saving adjustments.

## Touch controls and weather

| On-screen settings | Weather with sample data |
|:---:|:---:|
| ![Clock settings](docs/readme/touch.png) | ![Weather with two characters, rain and 5.7 °C](docs/readme/wetter.png) |
| **Character selection** | **Focus complete** |
| ![Campus preview](docs/readme/design.png) | ![Four characters and the start break button](docs/readme/pause.png) |

Swipe to a mode and tap to adjust it. **Display** opens brightness, rotation and inversion controls. Tap **X** in the top right to close the menu. The device remembers your choices after a restart.

- **Bedside use** – Adjust brightness from 1% to 100%, with one percentage point per step up to 10%. Tap **Aus** (Off) to turn off the display. Tap the screen to wake it again.
- **Weather** – Enter a German postal code on the touchscreen or a location in the dashboard. Choose °C or °F. In weather mode, the ESP32 fetches new readings every 15 minutes. If the connection drops, the last reading and its timestamp stay on screen.
- **Pomodoro** – Set focus and break lengths separately from 1 to 99 minutes. Tap the minutes to enter a value directly. Four characters celebrate at the end. Tap **Pause starten** to start a break or **Fokus starten** for the next round.
- **Live counter** – Choose GitHub stars, the Bitcoin price in EUR or USD, YouTube subscribers or Twitch followers. YouTube and Twitch require your own API credentials.
- **USB** – Run the [PC helper](tools/usb-stats.py) over a USB data cable to display CPU, RAM and GPU usage. Show CPU and GPU side by side or put RAM in the centre. Both layouts can alternate every five seconds. GPU readings require NVIDIA’s `nvidia-smi` or a Linux driver exposing `gpu_busy_percent`. Use Python with pyserial and, outside Linux, psutil.
- **[Spotify](docs/handbuch.md#spotify)** – Control the active Spotify device over Wi-Fi with Premium. View the track, artist and progress, pause or resume and skip either way. Switch between two characters framing the cover and four holding musical signs. Pair once in CYD Studio with your Spotify app’s client ID and the redirect URI `http://127.0.0.1:43821/callback`.
- **Media** – Swipe up or down to switch images and GIFs, select by number or cycle automatically every 15, 30, 60 or 300 seconds. Pause playback and adjust the speed from 0.25× to 3×.

## Dashboard

**CYD Studio** runs directly on the ESP32. Use your browser to preview the display, set up Wi-Fi, and adjust the time format, time zone, and screen orientation. No extra app is needed.

**Already connected?** Visit [cyd-display.local](http://cyd-display.local/) or tap **QR** in the touchscreen menu for the current address and a one-time code. A browser can stay signed in for up to 30 days. Use HTTP only on your trusted LAN. Under **Netzwerk → Home Assistant**, download the [optional package](web/cyd.yaml) and generate a dedicated key. See the [German setup guide](docs/handbuch.md#home-assistant).

![CYD Studio with the Pomodoro preview, design selector, focus and break durations](docs/readme/dashboard.png)

For your own images and GIFs, open **Medien** (Media), choose how to fit the image to the screen, and click **Auf Display senden** (Send to display). Your browser prepares the file for the display. An optional FAT-formatted microSD card supports up to **1,000 media files** of up to **32 MiB each**, depending on free space. Without a card, the CYD keeps one file in internal flash.

## Quick start

You'll need an **ESP32-2432S028R** with an ILI9341 display, an XPT2046 touch controller, and 4 MiB of flash memory, plus a USB data cable and PlatformIO Core. For other CYD variants, check the [display driver and pinout](docs/handbuch.md#hardware) first.

### 1. Clone and build the project

```bash
git clone https://github.com/Mini2023/ESP-r34-Clock.git
cd ESP-r34-Clock
tools/pio-local device list
tools/pio-local run -e cyd
```

The first build generates your device password and saves it in `.secrets/ap-password.txt`. Keep it private. The compiled firmware also contains this password.

### 2. Install the firmware

[Back up the existing flash contents](docs/handbuch.md#vor-dem-überschreiben-sichern) if needed. This example uses `/dev/ttyUSB0` on Linux. If your board appears under a different name, update the port in [platformio.ini](platformio.ini).

```bash
tools/pio-local run -e cyd -t upload
```

The firmware already includes the dashboard. **Do not run `uploadfs`**. It would overwrite the media file stored in internal flash memory.

### 3. Connect to your home network

1. For initial setup, tap **QR → WLAN-Code** on the CYD and scan the code to join **CYD-Display**. Tap **Dashboard** for the second QR code.
2. Open [http://192.168.4.1/](http://192.168.4.1/). If the clock hasn't been set yet, the CYD takes the time from your browser.
3. Open **Netzwerk → WLAN einrichten** to set up a 2.4 GHz Wi-Fi connection. Internet access enables NTP time sync and weather updates.
4. Return to your home network. Tap the display, then **QR** in the top left. Scan the code or open the address shown on the display and enter the six-digit code.

Once set, the clock keeps running offline. After a power outage, reopen the dashboard if the device can't reach a time server.

## Further information

- [Calibrate the touchscreen](docs/handbuch.md#direkt-am-display) · [Troubleshoot connection issues](docs/handbuch.md#wenn-die-seite-nicht-erreichbar-ist)
- [Storage and file format](docs/handbuch.md#speicher-dateiformat-und-grenzen) · [Run the tests](docs/handbuch.md#tests) · [Test GIF](tests/reference.gif)

Weather data from [Open-Meteo](https://open-meteo.com/en/docs) and location data from [GeoNames](https://www.geonames.org/) are licensed under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). See [Open-Meteo's terms](https://open-meteo.com/en/terms) for details on free use. The dashboard uses Adwaita Sans under the [SIL Open Font License](web/FONT-LICENSE.txt).
