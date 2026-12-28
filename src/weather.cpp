#include "device.h"
#include "mode_state.h"
#include "weather_ca.h"
#include "counter_ca.h"
#include "https.h"
#include "spotify.h"
#ifdef CYD_SPOTIFY_TEST
void spotifyTlsCheck();
#endif

namespace modes {
namespace {
constexpr unsigned Interval = 15 * 60 * 1000;
using https::Response;
bool fetch(const char* url, Response& result, const desk::Counter* source = nullptr) {
    static const char* const roots[] = {WeatherCA, GithubCA, BitcoinCA, YoutubeCA, TwitchCA};
    return result.request(url, roots[source ? unsigned(source->source) : 0], HTTP_METHOD_GET, nullptr,
                          nullptr, source) == 200 &&
           result.used;
}

DataState update(Forecast& data) {
    Response response;
    char url[384];
    if (!data.place[0]) {
        if (!placeUrl(data.query, url, sizeof url)) return NotFound;
        if (!fetch(url, response)) return FetchError;
        if (!parsePlace(response.data.get(), data)) return NotFound;
    }
    snprintf(url, sizeof url,
             "https://api.open-meteo.com/v1/forecast?latitude=%.4f&longitude=%.4f"
             "&current=temperature_2m,relative_humidity_2m,weather_code,wind_speed_10m,is_day&"
             "timeformat=unixtime&forecast_days=1",
             data.lat, data.lon);
    if (!fetch(url, response) || !parseForecast(response.data.get(), data)) return FetchError;
    return Fresh;
}
// All online modes share one TLS worker. Never hold the display lock during DNS, TLS or JSON parsing.
void updateCounter() {
    static uint32_t lastRequest[desk::Twitch + 1] = {}, interval = 0;
    desk::Counter source;
    uint32_t generation, now = millis();
    {
        Lock lock(device.mutex);
        if (active() != Counter || !state.counter.source || !WiFi.isConnected() ||
            !validTime(time(nullptr)))
            return;
        auto provider = state.counter.source;
        uint32_t minimum = provider == desk::Github ? 65000 : 15000;
        uint32_t last = lastRequest[provider];
        if (last && now - last < (state.refreshCounter ? minimum : interval)) return;
        lastRequest[provider] = now;
        source = state.counter;
        generation = state.counterGeneration;
        state.counterState = Loading;
        state.refreshCounter = false;
        ++state.revision;
    }
    char url[256];
    Response response(source.source == desk::Github ? 24576 : 4096);
    uint32_t value = 0;
    bool ok = counterUrl(source, url, sizeof url) && fetch(url, response, &source) &&
              parseCounter(source, response.data.get(), value);
    interval = ok && source.source != desk::Github ? 60000 : 120000;
    Lock lock(device.mutex);
    if (generation != state.counterGeneration) return;
    if (ok) {
        state.counterValue = value;
        state.counterStamp = time(nullptr);
    }
    state.counterState = ok ? Fresh : FetchError;
    ++state.revision;
}
DataState dataStatus(bool configured, DataState result) {
    if (!configured) return Unconfigured;
    if (!state.workerReady) return Disabled;
    if (!WiFi.isConnected()) return Offline;
    if (!validTime(time(nullptr))) return NeedTime;
    return result;
}
} // namespace

DataState counterStatus() {
    return dataStatus(state.counter.source, state.counterState);
}

DataState weatherStatus() {
    return dataStatus(state.opts.city[0], state.weatherState);
}

void dataTask(void*) {
    uint32_t due = 0, lastSaved = 0, lastRequest = 0;
    for (;;) {
        delay(150);
#ifdef CYD_SPOTIFY_TEST
        spotifyTlsCheck();
#endif
        spotify::update();
        updateCounter();
        Forecast next;
        uint32_t generation, now = millis();
        {
            Lock lock(device.mutex);
            if (active() != Weather || !state.opts.city[0] || !WiFi.isConnected() ||
                !validTime(time(nullptr)))
                continue;
            if (lastRequest && now - lastRequest < 15000) continue;
            if (!state.refresh && int32_t(now - due) < 0) continue;
            next = state.weather;
            generation = state.generation;
            if (!next.query[0]) strcpy(next.query, state.opts.city);
            state.weatherState = Loading;
            state.refresh = false;
            state.revision++;
        }
        lastRequest = now;
        DataState result = update(next); // DNS and TLS always outside the renderer and HTTP lock
        Lock lock(device.mutex);
        if (state.generation != generation) continue;
        state.weatherState = result;
        state.revision++;
        due = millis() + (result == Fresh || result == NotFound ? Interval : 120000);
        if (result == Fresh) {
            bool first = !state.weather.stamp;
            state.weather = next;
            // Keep a reboot-safe snapshot, at most hourly for the same location.
            if (first || !lastSaved || millis() - lastSaved >= 3600000) {
                if (device.nvs.putBytes("forecast", &next, sizeof next) == sizeof next)
                    lastSaved = millis();
            }
        }
    }
}
} // namespace modes
