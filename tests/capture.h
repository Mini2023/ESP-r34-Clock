#pragma once
#ifdef CYD_SPOTIFY_TEST
#include "spotify_hw.h"
#endif
// Serial-only, opt-in TFT readback. No files or preferences written on the device.
void captureFaces() {
    Lock lock(device.mutex);
    auto saved = modes::state;
    Serial.flush();
    Serial.updateBaudRate(921600);
    delay(250);
    auto capture = [](const char* name) {
        uint8_t line[3 * 320];
        Serial.printf("\nLCD %s %d %d\n", name, panel.width(), panel.height());
        for (int y = 0; y < panel.height(); ++y) {
            panel.readRectRGB(0, y, panel.width(), 1, line);
            Serial.write(line, 3 * panel.width());
            if (y % 24 == 0) delay(1);
        }
        Serial.println();
    };
    auto& s = modes::state;
#ifdef CYD_SPOTIFY_TEST
    spotifyScreenTest(capture);
#else
    panel.setRotation(1);
    s.pack = modes::Auto;
    s.timer = desk::Pomodoro{};
    s.fahrenheit = 0;
    s.opts.mode = modes::Pixel;
    s.date = 0;
    s.opts.twelve = 0;
    s.style = modes::Classic;
    modes::render(panel, true);
    capture("classic");
    touch::preview(panel);
    capture("menu");
    s.style = modes::Coast;
    s.daypart = 1;
    s.date = 1;
    s.opts.seconds = 1;
    modes::welcome(panel, true);
    capture("welcome");
    touch::preview(panel, touch::Grid);
    capture("grid");
    s.night.enabled = 1;
    touch::preview(panel, touch::Schedule);
    capture("evening");
    for (int i = 0; i < 4; i++) {
        s.daypart = i;
        modes::render(panel, true);
        const char* const names[] = {"dawn", "day", "dusk", "night"};
        capture(names[i]);
    }
    panel.setRotation(2);
    modes::render(panel, true);
    capture("coast-portrait");
    touch::preview(panel, touch::Grid);
    capture("grid-portrait");
    panel.setRotation(1);
    s.style = modes::Classic;
    s.date = 0;
    // Use sample data only. Keep the fixture under the display lock so the
    // HTTP task can never consume this code.
    const auto oldIP = device.homeIP;
    const auto oldMdns = device.mdns;
    const auto oldPair = device.pairing;
    auto first = device.network.ssid[0];
    device.network.ssid[0] = 0;
    device.homeIP = 0;
    touch::preview(panel, touch::Connect);
    capture("join");
    device.network.ssid[0] = first;
    device.homeIP = uint32_t(IPAddress(192, 168, 1, 50));
    device.mdns = true;
    device.pairing.open(123456, millis());
    touch::preview(panel, touch::Connect);
    capture("network");
    panel.setRotation(2);
    touch::preview(panel, touch::Connect);
    capture("network-portrait");
    panel.setRotation(1);
    device.homeIP = oldIP;
    device.mdns = oldMdns;
    device.pairing = oldPair;
    s.style = modes::Blue;
    modes::render(panel, true);
    capture("blue");
    s.style = modes::Aurora;
    modes::render(panel, true);
    capture("aurora");
    s.style = modes::Clouds;
    modes::render(panel, true);
    capture("campus");
    s.style = modes::White;
    modes::render(panel, true);
    capture("white");
    s.opts.mode = modes::Usb;
    s.metric = 0;
    s.pc.online = true;
    s.pc.cpu = 6;
    s.pc.gpu = 42;
    s.pc.ram = 58;
    modes::render(panel, true);
    capture("dual");
    s.metric = 1;
    s.style = modes::Aurora;
    modes::render(panel, true);
    capture("ram");
    panel.setRotation(2);
    s.style = modes::Clouds;
    s.metric = 0;
    s.pc.gpu = s.pc.cpu = 100;
    modes::render(panel, true);
    capture("max");
    panel.setRotation(1);
    s.opts.mode = modes::Timer;
    touch::preview(panel);
    capture("timer-menu");
    s.timer.phase = desk::Running;
    s.timer.remaining = 610000;
    modes::render(panel, true);
    capture("progress");
    touch::preview(panel, touch::Look);
    capture("design");
    s.style = modes::Aurora;
    s.timer.phase = desk::Done;
    modes::render(panel, true);
    capture("finish");
    s.style = modes::Clouds;
    // Fixture avoids including a private weather location in documentation.
    s.opts.mode = modes::Weather;
    strcpy(s.opts.city, "Berlin");
    s.weatherState = modes::Fresh;
    strcpy(s.weather.place, "Berlin, DE");
    s.weather.stamp = 1798071300;
    s.weather.temperature = 57;
    s.weather.humidity = 88;
    s.weather.wind = 15;
    s.weather.code = 61;
    s.weather.day = 1;
    modes::render(panel, true);
    capture("weather");
    panel.setRotation(2);
    s.weather.temperature = -125;
    s.weather.code = 71;
    s.pack = modes::Guild;
    modes::render(panel, true);
    capture("portrait");
#endif
    panel.setRotation((1 + device.settings.rotation) % 4);
    modes::state = saved;
    Serial.println("DONE");
    Serial.flush();
    Serial.updateBaudRate(115200);
    reloadDisplay();
}
