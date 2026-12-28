#include "device.h"
#include "mode_state.h"
#include "spotify.h"
#include <esp_sntp.h>
#include <atomic>
#include <sys/time.h>

namespace modes {
State state;
namespace {
std::atomic<bool> ntp{false};
template <typename T> int choice(const char* value, const char* key, unsigned limit, T& field) {
    if (*value < '0' || *value > char('0' + limit) || value[1]) return 400;
    T next = T(*value - '0');
    if (field == next) return 200;
    if (device.nvs.putUChar(key, next) != 1) return 500;
    field = next;
    ++state.revision;
    return 200;
}
bool valid(const Options& o) {
    return o.mode <= Spotify && o.utc <= 1 && o.seconds <= 1 && o.twelve <= 1 &&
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
    rhythm::Schedule schedule;
    if (prefs.isKey("night") && prefs.getBytesLength("night") == sizeof schedule &&
        prefs.getBytes("night", &schedule, sizeof schedule) == sizeof schedule && schedule.valid())
        state.night = schedule;
    state.date = prefs.getUChar("date", 0) == 1;
    Options saved;
    if (prefs.isKey("modes") && prefs.getBytesLength("modes") == sizeof saved &&
        prefs.getBytes("modes", &saved, sizeof saved) == sizeof saved && valid(saved)) {
        if (saved.mode == 1) saved.mode = Pixel; // retired, keep other preferences
        state.opts = saved;
    }
    if (prefs.isKey("pixelStyle")) {
        uint8_t style = prefs.getUChar("pixelStyle", Classic);
        if (style <= Coast) state.style = PixelStyle(style);
    }
    uint8_t pack = prefs.getUChar("pack", Auto);
    if (pack <= Pearl) state.pack = Cast(pack);
    state.fahrenheit = prefs.getUChar("fahrenheit", 0) == 1;
    state.metric = prefs.getUChar("metric", 0);
    if (state.metric > 2) state.metric = 0;
    state.showStamp = prefs.getUChar("showStamp", 1) != 0;
    if (prefs.isKey("durations")) {
        uint16_t d = prefs.getUShort("durations");
        if ((d & 255) >= 1 && (d & 255) <= 99 && d >> 8 >= 1 && d >> 8 <= 99) {
            state.timer.minutes[0] = d & 255;
            state.timer.minutes[1] = d >> 8;
            state.timer.reset();
        }
    }
    desk::Counter config;
    if (prefs.isKey("counter") && prefs.getBytesLength("counter") == sizeof config &&
        prefs.getBytes("counter", &config, sizeof config) == sizeof config && config.valid())
        state.counter = config;
    Forecast prev;
    if (state.opts.city[0] && prefs.isKey("forecast") &&
        prefs.getBytesLength("forecast") == sizeof prev &&
        prefs.getBytes("forecast", &prev, sizeof prev) == sizeof prev && safeCity(prev.query) &&
        !strcmp(prev.query, state.opts.city) && safeCity(prev.place) && prev.stamp >= FirstTime &&
        prev.stamp <= LastTime && prev.lat >= -90 && prev.lat <= 90 && prev.lon >= -180 &&
        prev.lon <= 180 && prev.code <= 99 && prev.humidity <= 100 && prev.day <= 1)
        state.weather = prev;
    spotify::init();
    state.weatherState = Loading;
    sntp_set_time_sync_notification_cb([](timeval*) { ntp = true; });
#ifndef CYD_SELFTEST
    // The offline upload test embeds full media fixtures and never needs external TLS.
    state.workerReady =
        xTaskCreatePinnedToCore(dataTask, "data", 10240, nullptr, 1, nullptr, 0) == pdPASS;
#endif
    Serial.printf("[modes] mode=%u data-task=%d style=%u\n", state.opts.mode, state.workerReady,
                  unsigned(state.style));
}

void networkTick() {
    static bool online = false;
    const bool connected = WiFi.isConnected();
    if (connected == online) return;
    online = connected;
    if (connected) configTzTime(Berlin, "pool.ntp.org", "time.cloudflare.com");
    Lock lock(device.mutex);
    if (connected)
        state.refresh = state.refreshCounter = true;
    else if (active() == Spotify)
        spotify::leave();
    state.revision++;
}

void usbTick() {
    static desk::SerialInput input;
    desk::Pc sample;
    for (int i = 0; i < 64 && Serial.available(); ++i) {
        if (input.push(Serial.read(), sample, millis())) {
            Lock lock(device.mutex);
            state.pc = sample;
        }
    }
}

void tick(uint32_t now) {
    static time_t lastTime = 0;
    static uint8_t lastZone = 255;
    time_t epoch = time(nullptr);
    if (lastTime != epoch || lastZone != state.opts.utc) {
        lastTime = epoch;
        lastZone = state.opts.utc;
        state.slot = rhythm::slot(epoch, lastZone);
        uint8_t phase = rhythm::phase(state.slot);
        if (phase != state.daypart && state.style == Coast) ++state.revision;
        state.daypart = phase;
    }
    if (state.timer.tick(now)) ++state.revision;
    state.pc.expire(now);
}

int select(Mode mode) {
    char body[] = "mode=0";
    body[5] += mode;
    return configure(body);
}

int configure(const char* body) {
    auto next = state.opts;
    const char* eq = strchr(body, '=');
    if (!eq) return 400;
    const char* value = eq + 1;
    auto scalar = [&](unsigned max) { return *value >= '0' && *value <= char('0' + max) && !value[1]; };
    if (!strncmp(body, "item=", 5) || !strncmp(body, "cycle=", 6)) return configureMedia(body);
    if (!strncmp(body, "timer=", 6)) {
        auto previous = state.timer.phase;
        bool accepted = state.timer.command(value, millis());
        if (accepted || previous != state.timer.phase) ++state.revision;
        return accepted ? 200 : 400;
    }
    if (!strncmp(body, "focus=", 6) || !strncmp(body, "rest=", 5)) {
        unsigned minutes;
        if (!desk::decimal(value, 99, minutes) || !minutes) return 400;
        auto& t = state.timer;
        int index = *body == 'r';
        if (t.minutes[index] == minutes) return 200;
        uint16_t durations = index ? (minutes << 8) | t.minutes[0] : (t.minutes[1] << 8) | minutes;
        if (device.nvs.putUShort("durations", durations) != 2) return 500;
        t.minutes[index] = minutes;
        if (t.phase == desk::Ready) t.reset();
        ++state.revision;
        return 200;
    }
    if (!strncmp(body, "counter=", 8)) {
        desk::Counter config;
        if (!desk::counterConfig(value, config)) return 400;
        if (device.nvs.putBytes("counter", &config, sizeof config) != sizeof config) return 500;
        state.counter = config;
        ++state.counterGeneration;
        state.counterStamp = state.counterValue = 0;
        state.counterState = Loading;
        state.refreshCounter = true;
        ++state.revision;
        return 200;
    }
    if (!strcmp(body, "update=1")) {
        state.refreshCounter = true;
        state.counterState = Loading;
        ++state.revision;
        return 200;
    }
    if (!strncmp(body, "lang=", 5)) {
        if (strcmp(value, "en") && strcmp(value, "de")) return 400;
        if (!strcmp(value, ui::language())) return 200;
        if (device.nvs.putString("lang", value) != 2) return 500;
        ui::german() = !strcmp(value, "de");
        ++state.revision;
        if (active() == Media && !device.current.size) reloadDisplay();
        return 200;
    }
    if (!strncmp(body, "date=", 5)) return choice(value, "date", 1, state.date);
    if (!strncmp(body, "night=", 6)) {
        rhythm::Schedule schedule;
        if (!schedule.parse(value)) return 400;
        if (!memcmp(&state.night, &schedule, sizeof schedule)) return 200;
        if (device.nvs.putBytes("night", &schedule, sizeof schedule) != sizeof schedule) return 500;
        state.night = schedule;
        ++state.revision;
        return 200;
    }
    if (!strncmp(body, "style=", 6)) return choice(value, "pixelStyle", Coast, state.style);
    if (!strncmp(body, "pack=", 5)) return choice(value, "pack", Pearl, state.pack);
    if (!strncmp(body, "fahrenheit=", 11)) return choice(value, "fahrenheit", 1, state.fahrenheit);
    if (!strncmp(body, "cover=", 6)) {
        int result = choice(value, "cover", 1, spotify::player.cover);
        if (!spotify::player.cover) spotify::player.art = nullptr;
        return result;
    }
    if (!strncmp(body, "spotify=", 8)) {
        auto action = !strcmp(value, "previous") ? spotify::Previous
                      : !strcmp(value, "toggle") ? spotify::Toggle
                      : !strcmp(value, "next")   ? spotify::Next
                                                 : spotify::None;
        return spotify::command(action) ? 200 : 400;
    }
    if (!strncmp(body, "metric=", 7)) return choice(value, "metric", 2, state.metric);
    if (!strncmp(body, "showStamp=", 10)) return choice(value, "showStamp", 1, state.showStamp);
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
    } else if (!strncmp(body, "mode=", 5) && scalar(Spotify) && *value != '1')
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
        if (active() == Spotify) spotify::leave();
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
    const auto& timer = state.timer;
    const auto& pc = state.pc;
    const auto& n = state.night;
    const time_t t = time(nullptr);
    // City, place and counter target are allowlisted. Never expose provider credentials.
    snprintf(out, size,
             "\"lang\":\"%s\",\"date\":%u,\"night\":{\"enabled\":%u,\"start\":%u,\"end\":%u,\"level\":%"
             "u,\"active\":%u},"
             "\"mode\":%u,\"style\":%u,\"pack\":%u,\"metric\":%u,\"fahrenheit\":%u,\"showStamp\":%u,"
             "\"uptime\":%lu,\"seconds\":%u,\"utc\":%u,\"twelve\":%u,\"epoch\":%lu,\"ntp\":%u,"
             "\"city\":\"%s\",\"weather\":{\"state\":%u,\"place\":\"%s\",\"stamp\":%u,\"temp\":%d,"
             "\"wind\":%u,\"humidity\":%u,\"code\":%u,\"day\":%u},"
             "\"timer\":{\"focus\":%u,\"rest\":%u,\"break\":%u,\"phase\":%u,\"ms\":%u,\"duration\":%u,"
             "\"finish\":%u},"
             "\"counter\":{\"source\":%u,\"target\":\"%s\",\"state\":%u,\"value\":%u,\"stamp\":%u},"
             "\"usb\":{\"online\":%u,\"cpu\":%u,\"ram\":%u,\"gpu\":%d}",
             ui::language(), state.date, n.enabled, n.start, n.end, n.level,
             n.active(rhythm::slot(t, o.utc)), o.mode, unsigned(state.style), unsigned(state.pack),
             state.metric, state.fahrenheit, state.showStamp, (unsigned long)millis(), o.seconds, o.utc,
             o.twelve, validTime(t) ? (unsigned long)t : 0UL, ntp.load(), o.city,
             unsigned(weatherStatus()), w.place, w.stamp, w.temperature, w.wind, w.humidity, w.code,
             w.day, timer.minutes[0], timer.minutes[1], timer.rest, unsigned(timer.phase),
             timer.remaining, timer.duration, timer.celebration, unsigned(state.counter.source),
             state.counter.target, unsigned(counterStatus()), state.counterValue, state.counterStamp,
             pc.online, pc.cpu, pc.ram, pc.online ? pc.gpu : -1);
}
} // namespace modes
