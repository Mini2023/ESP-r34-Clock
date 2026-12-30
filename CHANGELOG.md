# Changelog

## v1.0.1

- The clock and CYD Studio start in English when no valid language is saved. An update keeps a saved German preference.
- Tap **Display → Language EN** to switch to German or **Display → Sprache DE** to return to English. In CYD Studio, choose **EN** or **DE** under **Display**.
- The browser installer, setup guides and printable quick-start card now explain how to choose a language.

## v1.0.0

First public release for the ESP32-2432S028R Cheap Yellow Display.

- Switch between seven touchscreen modes with a swipe or the tile menu. Choose Pixel clock, Pomodoro, Weather, Live counter, USB stats, Spotify or Media.
- Use the built-in CYD Studio dashboard to preview clock designs, adjust settings and upload images or GIFs to internal flash or an optional microSD card.
- Connect Home Assistant with a dedicated key, seven sensors and four control actions.
- Install from Chrome or Edge with [ESP Web Tools](https://mini2023.github.io/ESP-r34-Clock/). The clock initializes empty storage on first boot and runs without a microSD card or filesystem upload.
- Each device generates and saves its own 12-character Wi-Fi password. Open **QR → Wi-Fi code** to scan the code or read the password during setup.
- Switch between English and German under **Display → Language** on the clock or in CYD Studio. The saved setting applies to both interfaces.
