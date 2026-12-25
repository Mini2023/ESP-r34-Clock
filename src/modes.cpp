#include "device.h"
#include "mode_state.h"
#include <esp_sntp.h>
#include <atomic>
#include <sys/time.h>

namespace modes {
State state;
namespace {
std::atomic<bool> ntp{false};
bool valid(const Options& o) {
    return o.mode <= Pixel && o.utc <= 1 && o.seconds <= 1 && o.twelve <= 1 &&
           (!o.city[0] || safeCity(o.city));
}
} // namespace

Mode active() {
    return Mode(state.opts.mode);
}

void init() {
    setenv("TZ", Berlin, 1);
    tzset();
    auto& prefs = device.nvs;
    Options saved;
    if (prefs.isKey("modes") && prefs.getBytesLength("modes") == sizeof saved &&
        prefs.getBytes("modes", &saved, sizeof saved) == sizeof saved && valid(saved)) {
        if (saved.mode == 1) saved.mode = Pixel; // retired, keep other preferences
        state.opts = saved;
    }
    if (prefs.isKey("pixelStyle")) {
        uint8_t style = prefs.getUChar("pixelStyle", Classic);
        if (style <= Blue) state.style = PixelStyle(style);
    }
    Forecast prev;
    if (state.opts.city[0] && prefs.isKey("forecast") &&
        prefs.getBytesLength("forecast") == sizeof prev &&
        prefs.getBytes("forecast", &prev, sizeof prev) == sizeof prev && safeCity(prev.query) &&
        !strcmp(prev.query, state.opts.city) && safeCity(prev.place) && prev.stamp >= FirstTime &&
        prev.stamp <= LastTime && prev.lat >= -90 && prev.lat <= 90 && prev.lon >= -180 &&
        prev.lon <= 180 && prev.code <= 99 && prev.humidity <= 100 && prev.day <= 1)
        state.weather = prev;
    state.weatherState = Loading;
    sntp_set_time_sync_notification_cb([](timeval*) { ntp = true; });
    state.workerReady =
        xTaskCreatePinnedToCore(weatherTask, "weather", 10240, nullptr, 1, nullptr, 0) == pdPASS;
    Serial.printf("[modes] mode=%u weather-task=%d style=%u\n", state.opts.mode, state.workerReady,
                  unsigned(state.style));
}

void networkTick() {
    static bool online = false;
    const bool connected = WiFi.isConnected();
    if (connected == online) return;
    online = connected;
    if (connected) configTzTime(Berlin, "pool.ntp.org", "time.cloudflare.com");
    Lock lock(device.mutex);
    if (connected) state.refresh = true;
    state.revision++;
}

int configure(const char* body) {
    auto next = state.opts;
    const char* eq = strchr(body, '=');
    if (!eq) return 400;
    const char* value = eq + 1;
    auto scalar = [&](unsigned max) { return *value >= '0' && *value <= char('0' + max) && !value[1]; };
    if (!strncmp(body, "style=", 6)) {
        if (!scalar(Blue)) return 400;
        auto style = PixelStyle(*value - '0');
        if (state.style == style) return 200;
        if (device.nvs.putUChar("pixelStyle", style) != 1) return 500;
        state.style = style;
        state.revision++;
        Serial.printf("[modes] style=%u\n", unsigned(style));
        return 200;
    }
    if (!strncmp(body, "time=", 5)) {
        if (strlen(value) != 10 || strspn(value, "0123456789") != 10) return 400;
        unsigned long t = strtoul(value, nullptr, 10);
        if (t < FirstTime || t > LastTime) return 400;
        timeval tv = {time_t(t), 0};
        if (settimeofday(&tv, nullptr)) return 500;
        ntp = false;
        state.revision++;
        return 200;
    }
    if (!strcmp(body, "refresh=1")) {
        state.refresh = true;
        state.weatherState = Loading;
        state.revision++;
        return 200;
    }
    if (!strncmp(body, "city=", 5)) {
        if (*value && !safeCity(value)) return 400;
        strcpy(next.city, value);
    } else if (!strncmp(body, "mode=", 5) && scalar(Pixel) && *value != '1')
        next.mode = *value - '0';
    else if (!strncmp(body, "seconds=", 8) && scalar(1))
        next.seconds = *value - '0';
    else if (!strncmp(body, "utc=", 4) && scalar(1))
        next.utc = *value - '0';
    else if (!strncmp(body, "twelve=", 7) && scalar(1))
        next.twelve = *value - '0';
    else
        return 400;
    if (!valid(next)) return 400;
    bool location = strcmp(state.opts.city, next.city);
    if (location) memset(next.city + strlen(next.city), 0, sizeof next.city - strlen(next.city));
    if (!memcmp(&next, &state.opts, sizeof next)) return 200;
    if (device.nvs.putBytes("modes", &next, sizeof next) != sizeof next) return 500;
    if (location) {
        ++state.generation;
        state.weather = Forecast{};
        state.refresh = true;
        state.weatherState = Loading;
        if (device.nvs.isKey("forecast")) device.nvs.remove("forecast");
    }
    if (state.opts.mode != next.mode) {
        reloadDisplay();
        Serial.printf("[modes] active=%u\n", next.mode);
    }
    state.opts = next;
    state.revision++;
    return 200;
}

void status(char* out, size_t size) {
    const auto& o = state.opts;
    const auto& w = state.weather;
    const time_t t = time(nullptr);
    // Both strings were allowlisted before saving. Neither may contain JSON escapes.
    snprintf(
        out, size,
        "\"mode\":%u,\"style\":%u,\"seconds\":%u,\"utc\":%u,\"twelve\":%u,\"epoch\":%lu,\"ntp\":%u,"
        "\"city\":\"%s\",\"weather\":{\"state\":%u,\"place\":\"%s\",\"stamp\":%u,\"temp\":%d,"
        "\"wind\":%u,\"humidity\":%u,\"code\":%u,\"day\":%u}",
        o.mode, unsigned(state.style), o.seconds, o.utc, o.twelve,
        validTime(t) ? (unsigned long)t : 0UL, ntp.load(), o.city, unsigned(weatherStatus()), w.place,
        w.stamp, w.temperature, w.wind, w.humidity, w.code, w.day);
}
} // namespace modes
