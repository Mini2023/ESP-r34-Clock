<h1 align="center">ESP-r34-Clock</h1>
<p align="center"><strong>An animated pixel clock for the ESP32 with touchscreen controls</strong></p>
<p align="center"><strong>English</strong> · <a href="README.de.md">Deutsch</a></p>

> [!TIP]
> **[Flash in Browser (No Install Required) →](https://mini2023.github.io/ESP-r34-Clock/)**
>
> Connect the CYD with a USB data cable and open the installer in desktop Chrome or Edge. **Updating?** Leave **Erase device** unchecked to keep your settings and media.

**English is the default** on the clock and in CYD Studio. On the touchscreen, tap **Display → Language EN** to switch to German or **Display → Sprache DE** to return to English. In CYD Studio, choose **EN** or **DE** under **Display**. Both interfaces share your choice and keep it through restarts and updates.

![Ten animated characters holding signs numbered 0 through 9](docs/readme/figuren.gif)

On the **Cheap Yellow Display (CYD)**, each digit has its own character. At **16:56**, the two sixes blink in sync. A minute later, the character on the far right makes way for the seven.

**New in CYD Studio** · Four additions bring the total to seven modes. You can now run a Pomodoro timer, follow a live counter, check PC usage over USB or control Spotify over Wi-Fi. The clock has eight backgrounds and five character packs. Add a microSD card to store up to 1,000 images and GIFs.

[Quick start](#quick-start) · [Seven modes](#seven-modes) · [Clock faces](#clock-faces) · [Spotify](#spotify) · [Dashboard](#dashboard) · [Home Assistant](#home-assistant)

[German manual](docs/handbuch.md) · [Printable quick start card in German](output/pdf/CYD-Studio-Schnellstart.pdf)

## Seven modes

| Pixel clock at sunset | Quick selection |
|:---:|:---:|
| ![Four characters holding the time above the harbour](docs/readme/abend.png) | ![Seven tiles with a star marking Spotify as the current mode](docs/readme/spotify-grid.png) |

**Swipe left or right** to switch modes. The CYD remembers the last mode after a restart.

**Swipe down** to open the seven tiles. In Media, vertical swipes browse files instead. You can reach the tiles in any mode by tapping the background and then the mode name beside the grid icon.

| Menu | What it shows | What you need |
|---|---|---|
| [Pixel clock](#clock-faces) | Animated time with optional weekday, date and seconds | Time from your browser or a time server |
| [Weather](#weather-and-live-counter) | Temperature, conditions, wind and humidity | Internet and a location |
| [Pomodoro](#pomodoro) | Focus and break countdowns | Just the CYD |
| [Live counter](#weather-and-live-counter) | GitHub stars, Bitcoin price, YouTube subscribers or Twitch followers | Internet, plus credentials for YouTube or Twitch |
| [USB](#usb) | CPU, RAM and optional GPU usage | A PC running the USB helper |
| [Spotify](#spotify) | Track, artist, progress and playback controls | Wi-Fi with internet, Premium and an active player |
| [Media](#media) | Your own images and GIFs | Internal flash or an optional microSD card |

Tap a character or the background to change settings. **X** closes the menu. If taps land in the wrong place, close the menu, press and hold for two seconds, release and tap the two calibration targets. [Touch controls](docs/handbuch.md#direkt-am-display)

## Clock faces

Open **Style**. The top arrows choose the background and the bottom arrows select **Original**, **Blue**, **Star Guild**, **Campus** or **Pearl**. Use **Auto** to match the characters to each background. A pack you choose manually stays the same across backgrounds and modes, including Spotify.

| Aurora | Clouds | White | Harbor |
|:---:|:---:|:---:|:---:|
| ![Star Guild under the northern lights](docs/readme/polarlicht.png) | ![Campus above a school](docs/readme/wolken.png) | ![Pearl on white](docs/readme/weiss.png) | ![Campus by the harbour in daylight](docs/readme/tag.png) |
| **Classic** | **Blue** | **Night** | **Sakura** |
| ![Original characters on light green](docs/readme/klassik.png) | ![Blue characters against a blue stripe](docs/readme/blau.png) | ![Moonlit city skyline](docs/readme/nacht.png) | ![Cherry blossoms above the mountains](docs/readme/sakura.png) |

[Character picker](docs/readme/design.png) · [All 30 new characters](docs/readme/packs.png) · [Portrait layout](docs/readme/hafen-hoch.png)

**Harbor** follows the clock's time zone. The harbour changes at [06:00](docs/readme/morgen.png) for sunrise, [09:00](docs/readme/tag.png) for daylight, [17:00](docs/readme/abend.png) for sunset and [21:00](docs/readme/hafennacht.png) for moonlight. Try all four under **Preview only** in the dashboard without changing the device time.

| Clock settings | Evening light |
|:---:|:---:|
| ![Controls for time format, zone, seconds and date](docs/readme/touch.png) | ![Example brightness limit of 4% from 22:00 to 07:00](docs/readme/abendlicht.png) |

- **Pixel clock** offers 12- or 24-hour time, UTC or Berlin time with automatic daylight saving adjustments, and separate switches for the date and seconds.
- **Display** controls rotation, colour inversion and brightness from 1% to 100%, with single percentage points up to 10%. Tap **Off** to turn the screen off and tap again to wake it.
- **[Night light](docs/handbuch.md#abendlicht)** gently dims the screen on a daily schedule. It starts disabled, with a suggested cap of 4% from 22:00 to 07:00. Choose a cap from 1% to 30%. A dimmer setting stays as it is.

## Pomodoro

| Focus session | Time for a break |
|:---:|:---:|
| ![Countdown with progress bar and pause button](docs/readme/fokus.png) | ![Four characters spell TOP! above the button to start a break](docs/readme/pause.png) |

Start with **25 minutes of focus and a 5-minute break**. Tap the characters, then either duration to enter 1–99 minutes. The bottom button starts, pauses or resumes the countdown. When the signs spell **TOP!** (**LOS!** after a break in German), tap below them to start the next phase.

The [timer](docs/handbuch.md#pomodoro) keeps running when you change modes or turn off the screen. A restart ends the session and keeps both durations.

## Weather and live counter

**[Weather](docs/handbuch.md#wetter)** accepts a German postal code on the touchscreen. For other countries, enter a place or postal code and a country code in CYD Studio. Choose °C or °F. Weather mode refreshes every 15 minutes and keeps the last reading and timestamp visible if the connection drops. [Sample weather screen](docs/readme/wetter.png)

Pick a source for the **[Live counter](docs/handbuch.md#live-counter)** in CYD Studio. While this mode is active, the CYD checks a public GitHub repository's star count every two minutes. Bitcoin prices in EUR or USD, YouTube subscribers and Twitch followers refresh once a minute. Only YouTube and Twitch need your own API credentials. Enter those over the device's private Wi-Fi network.

## USB

| CPU and GPU | RAM in focus |
|:---:|:---:|
| ![Two groups show CPU and GPU, with memory usage below](docs/readme/usb.png) | ![RAM usage in the centre with CPU and GPU below](docs/readme/ram.png) |

Connect a USB data cable, close the serial monitor and run the [PC helper](tools/usb-stats.py) with Python and `pyserial`. Outside Linux, install `psutil` too. Replace the port below with your own.

```bash
python3 tools/usb-stats.py /dev/ttyUSB0
```

Readings arrive about once a second. Choose either layout or alternate every five seconds. GPU readings require `nvidia-smi` or a Linux driver exposing `gpu_busy_percent`. If unavailable, dashes appear for the GPU. Stop the helper with **Ctrl+C** before flashing. [USB setup and Windows example](docs/handbuch.md#pc-werte-über-usb)

## Spotify

Control the Spotify player on your phone or Connect speaker directly over Wi-Fi. Once paired, **the PC and browser can stay off**. Tap the bottom buttons to go back, pause or resume, or skip ahead. The same controls are in CYD Studio.

| Album cover on | Album cover off |
|:---:|:---:|
| ![Two characters frame the sample cover at sunset](docs/readme/spotify-cover.png) | ![Four characters hold music, heart and star signs under the northern lights](docs/readme/spotify-figures.png) |

Tap the title or characters to switch the cover on or off. In CYD Studio, use **Show album cover**. The CYD remembers your choice and shows characters when artwork is unavailable.

If a status update comes back empty, the display briefly keeps the current track while it checks again. It never repeats a skip command automatically. [Portrait view](docs/readme/spotify-vertical.png) · [Connection and playback help](docs/handbuch.md#spotify)

<details>
<summary><strong>Pair a Spotify Premium account</strong></summary>

1. [Connect the CYD to your home Wi-Fi](#quick-start). Create a Web API app in the [Spotify Developer Dashboard](https://developer.spotify.com/dashboard). Save this exact redirect URI without a trailing slash.

   ```text
   http://127.0.0.1:43821/callback
   ```

2. In **CYD Studio → Spotify**, enter your app's Client ID. Leave the client secret out. Select **Prepare sign-in**, then **Sign in to Spotify** and grant access.
3. The new tab will say the local page is unreachable. This is expected. Copy the **entire address** from that tab into **Return address** in the original tab within five minutes. Select **Connect**. Keep the return address private.
4. Start a track in Spotify. Once the CYD shows it, you can close the browser.

</details>

## Media

Drop a JPEG, PNG or GIF into **Media**. Choose **Fit** for the full image, **Fill** for a centred crop or **Stretch** to fill the screen. Your browser prepares the file locally. **Send to display** replaces the single file in internal flash or adds it to the [SD library](docs/handbuch.md#sd-bibliothek).

A FAT-formatted microSD card holds up to **1,000 files of up to 32 MiB each**, depending on free space. Swipe up for the next file or down for the previous one. You can also pick a number or cycle every 15, 30, 60 or 300 seconds. **Pause** stops both animation and automatic switching. GIF speed ranges from 0.25× to 3×.

## Dashboard

**CYD Studio** runs on the ESP32. Open it on your phone or computer to preview designs, upload media and configure all seven modes. Once the clock is set, the display can run offline. Online services and automatic time sync need internet access.

<p align="center"><img src="docs/readme/spotify-studio.png" width="720" alt="CYD Studio with all seven tabs, a Spotify preview using sample data, background choices and display controls"></p>

**Already on your home Wi-Fi?** Tap **QR** on the CYD. Scan the code or open [cyd-display.local](http://cyd-display.local/) or the displayed IP address and enter the six digits. Leave the QR menu open until you sign in. The single-use code expires after two minutes or when you close the menu.

Up to four browsers can stay signed in for up to 30 days. Under **Network**, sign out this browser or all browsers. The [local dashboard](docs/handbuch.md#dashboard-im-heimnetz) uses HTTP. Keep it on a trusted network and leave router port forwarding off.

### Home Assistant

Under **Network → Home Assistant**, download the [package](web/cyd.yaml) to `packages/cyd.yaml` and generate a dedicated key. Copy the line shown once into `secrets.yaml`. Follow the [setup guide](docs/handbuch.md#home-assistant) to enable packages and verify the configuration.

Home Assistant reads display power, brightness, mode, timer and CPU, GPU and RAM usage every 15 seconds. Four commands let you switch the display on or off, adjust brightness, change modes and control the timer.

## Quick start

### Supported boards & requirements

- **ESP32-2432S028R** (Cheap Yellow Display), ILI9341 display, XPT2046 touch controller and 4 MiB flash. Check the [driver and pinout](docs/handbuch.md#hardware) before using other variants.
- A USB data cable and desktop Chrome or Edge with Web Serial. No microSD card is required.

Close the serial monitor and USB helper. [Back up the board](docs/handbuch.md#vor-dem-überschreiben-sichern) before flashing. Open the **[browser installer](https://mini2023.github.io/ESP-r34-Clock/)**, click **Install ESP-r34-Clock**, select your CYD's serial port and confirm. After reboot, [open CYD Studio](#open-cyd-studio).

> [!WARNING]
> **Never run `uploadfs`.** CYD Studio is embedded in the firmware. A filesystem upload overwrites internal media. For updates, leave **Erase device** unchecked. The merged binary at `0x0` is for fresh installations only and overwrites saved settings.

When upgrading from a build with an embedded password, the CYD creates a new device password unless one is already saved. If you already use home Wi-Fi, sign in with the [one-time QR code](#dashboard).

### Build from source with PlatformIO

For development, install PlatformIO Core. In an existing checkout, run `git pull --ff-only` and `tools/pio-local run -e cyd` before uploading. For a new checkout, run the following commands.

```bash
git clone https://github.com/Mini2023/ESP-r34-Clock.git
cd ESP-r34-Clock
tools/pio-local device list
tools/pio-local run -e cyd
```

The default build works without `.secrets/`. You can flash the same image on [multiple devices](docs/handbuch.md#mehrere-geräte-vorbereiten). Each CYD generates a random 12-character Wi-Fi password on first boot and keeps it in NVS across normal updates. Leave `CYD_UNIT` unset for public builds. A named private build can embed an existing unit key.

Keep backups private. They can contain Wi-Fi credentials, Spotify tokens and personal media. The Linux example uses `/dev/ttyUSB0`. If your board appears under a different name, set the port in [platformio.ini](platformio.ini). Upload the firmware with the following command.

```bash
tools/pio-local run -e cyd -t upload
```

### Open CYD Studio

1. Tap the screen, then **QR → Wi-Fi code** (**WLAN-Code** in German). Scan the code or enter the password shown beside or below it to join **CYD-Display**. Stay connected even if your phone reports no internet. Keep both private. This screen is available for 45 seconds at a time, only before home Wi-Fi is configured.
2. Tap **Dashboard** and scan the second code or open [http://192.168.4.1/](http://192.168.4.1/). If the clock is unset, it takes the time from the browser.
3. For internet features, go to **Network → Set up Wi-Fi** and save a password-protected 2.4 GHz Wi-Fi network. Return your phone to that network and [sign in via QR](#dashboard).

With internet access, the clock syncs automatically via NTP. After a power loss without internet, reopen the dashboard to set the time.

## Further information

- [Calibrate the touchscreen](docs/handbuch.md#direkt-am-display) · [Troubleshoot connection issues](docs/handbuch.md#wenn-die-seite-nicht-erreichbar-ist)
- [Storage and file format](docs/handbuch.md#speicher-dateiformat-und-grenzen) · [Run the tests](docs/handbuch.md#tests) · [Test GIF](tests/reference.gif)

Weather data from [Open-Meteo](https://open-meteo.com/en/docs) and location data from [GeoNames](https://www.geonames.org/) are licensed under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). See [Open-Meteo's terms](https://open-meteo.com/en/terms) for details on free use. The dashboard uses Adwaita Sans under the [SIL Open Font License](web/FONT-LICENSE.txt).
