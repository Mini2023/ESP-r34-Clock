<h1 align="center">ESP-r34-Clock</h1>
<p align="center"><strong>An animated pixel clock for the ESP32 with touchscreen controls</strong></p>
<p align="center"><strong>English</strong> · <a href="README.de.md">Deutsch</a></p>

![Ten animated characters holding signs numbered 0 through 9](docs/readme/figuren.gif)

On the **Cheap Yellow Display (CYD)**, each digit has its own character. At **16:56**, the two sixes blink in sync. A minute later, the character on the far right makes way for the seven.

Tap anywhere on the screen to open the menu. You can dim the clock for your bedside table, check the weather, or play a GIF of your own. For everyday use, your phone can stay in your pocket.

[Clock faces](#clock-faces) · [Touch controls and weather](#touch-controls-and-weather) · [Dashboard](#dashboard) · [Quick start](#quick-start) · [Manual (German)](docs/handbuch.md)

## Clock faces

| Classic | Blue |
|:---:|:---:|
| ![Classic at 16:56 with two identical sixes on a light green background](docs/readme/klassik.png) | ![Blue at 14:48 with alternate characters against a blue stripe](docs/readme/blau.png) |
| **Night** | **Sakura** |
| ![Night at 23:07 with the moon, stars, and a city skyline](docs/readme/nacht.png) | ![Sakura at 09:32 with cherry blossoms and mountains](docs/readme/sakura.png) |

All four clock faces come with the firmware. You can toggle the small seconds display independently. The clock supports 12- and 24-hour time, portrait and landscape layouts, and a choice of UTC or Berlin time with automatic daylight saving adjustments.

## Touch controls and weather

| On-screen settings | Weather with sample data |
|:---:|:---:|
| ![Touch menu with controls for mode, clock face, brightness, GIF speed, seconds, pause, and display power](docs/readme/touch.png) | ![Weather preview for Berlin showing 18.2 °C, cloudy skies, wind speed, and humidity](docs/readme/wetter.png) |

Tap anywhere in full-screen mode, choose a mode and design, then tap **X** in the top right to close the menu. The device remembers your choices after a restart.

- **Bedside use** – Adjust brightness from 1% to 100%, with one percentage point per step up to 10%. Tap **Aus** (Off) to turn off the display. Tap the screen to wake it again.
- **Weather** – Enter a location or postal code in the dashboard. In weather mode, the ESP32 fetches new readings every 15 minutes. If the connection drops, the last reading and its timestamp stay on screen.
- **Media** – Upload a JPEG, PNG, or GIF. You can pause GIF playback on the device and adjust the speed from 0.25× to 3×.

## Dashboard

**CYD Studio** runs directly on the ESP32. Use your browser to preview the display, set up Wi-Fi, and adjust the time format, time zone, and screen orientation. No extra app is needed.

![CYD Studio in a browser with a Sakura preview, clock face selector, brightness, rotation, and time settings](docs/readme/dashboard.png)

For your own images and GIFs, open **Medien** (Media), choose how to fit the image to the screen, and click **Auf Display senden** (Send to display). Your browser prepares the file for the display. An optional FAT-formatted microSD card lets you store larger files up to **32 MiB**. Without a card, the CYD uses its internal flash memory. Each storage location keeps one active media file.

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

### 3. Set the clock

1. Connect to the **CYD-Display** Wi-Fi network using the password generated during the build.
2. Open [http://192.168.4.1/](http://192.168.4.1/). If the clock hasn't been set yet, the CYD takes the time from your browser.
3. For automatic time synchronization via NTP and current weather data, open **Netzwerk** (Network) and set up a 2.4 GHz Wi-Fi connection with internet access.

Once set, the clock keeps running offline. After a power outage, reopen the dashboard if the device can't reach a time server.

## Further information

- [Calibrate the touchscreen](docs/handbuch.md#direkt-am-display) · [Troubleshoot connection issues](docs/handbuch.md#wenn-die-seite-nicht-erreichbar-ist)
- [Storage and file format](docs/handbuch.md#speicher-dateiformat-und-grenzen) · [Run the tests](docs/handbuch.md#tests) · [Test GIF](tests/reference.gif)

Weather data from [Open-Meteo](https://open-meteo.com/en/docs) and location data from [GeoNames](https://www.geonames.org/) are licensed under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). See [Open-Meteo's terms](https://open-meteo.com/en/terms) for details on free use. The dashboard uses Adwaita Sans under the [SIL Open Font License](web/FONT-LICENSE.txt).
