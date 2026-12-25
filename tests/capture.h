#pragma once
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
    s.opts.mode = modes::Pixel;
    s.style = modes::Classic;
    modes::render(panel, true);
    capture("classic");
    touch::preview(panel);
    capture("menu");
    s.style = modes::Blue;
    modes::render(panel, true);
    capture("blue");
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
    modes::state = saved;
    Serial.println("DONE");
    Serial.flush();
    Serial.updateBaudRate(115200);
    reloadDisplay();
}
