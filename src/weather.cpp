#include "device.h"
#include "mode_state.h"
#include "weather_ca.h"
#include <esp_http_client.h>

namespace modes {
namespace {
constexpr unsigned Interval = 15 * 60 * 1000;
struct Response {
    char data[4096];
    size_t used;
    bool overflow;
};

esp_err_t collect(esp_http_client_event_t* e) {
    if (e->event_id != HTTP_EVENT_ON_DATA) return ESP_OK;
    auto& buf = *static_cast<Response*>(e->user_data);
    if (size_t(e->data_len) >= sizeof(buf.data) - buf.used) {
        buf.overflow = true;
        return ESP_FAIL;
    }
    memcpy(buf.data + buf.used, e->data, e->data_len);
    buf.used += e->data_len;
    return ESP_OK;
}

bool fetch(const char* url, Response& result) {
    result.used = 0;
    result.overflow = false;
    esp_http_client_config_t config = {};
    config.url = url;
    config.timeout_ms = 8500;
    config.disable_auto_redirect = true;
    config.cert_pem = WeatherCA;
    config.event_handler = collect;
    config.user_data = &result;
    config.user_agent = "CYD-Studio/2";
    config.buffer_size = 1024;
    auto client = esp_http_client_init(&config);
    if (!client) return false;
    esp_err_t err = esp_http_client_perform(client);
    int status = esp_http_client_get_status_code(client);
    esp_http_client_cleanup(client);
    result.data[result.used] = 0;
    Serial.printf("[weather] HTTP %d %s, %u bytes, heap=%u\n", status, esp_err_to_name(err),
                  result.used, ESP.getFreeHeap());
    return err == ESP_OK && status == 200 && !result.overflow && result.used;
}

WeatherState update(Forecast& data) {
    static Response response;
    char url[384];
    if (!data.place[0]) {
        if (!placeUrl(data.query, url, sizeof url)) return NotFound;
        if (!fetch(url, response)) return FetchError;
        if (!parsePlace(response.data, data)) return NotFound;
    }
    snprintf(url, sizeof url,
             "https://api.open-meteo.com/v1/forecast?latitude=%.4f&longitude=%.4f"
             "&current=temperature_2m,relative_humidity_2m,weather_code,wind_speed_10m,is_day&"
             "timeformat=unixtime&forecast_days=1",
             data.lat, data.lon);
    if (!fetch(url, response) || !parseForecast(response.data, data)) return FetchError;
    return Fresh;
}
} // namespace

WeatherState weatherStatus() {
    if (!state.opts.city[0]) return NoCity;
    if (!state.workerReady) return Disabled;
    if (!WiFi.isConnected()) return Offline;
    if (!validTime(time(nullptr))) return NeedTime;
    return state.weatherState;
}

void weatherTask(void*) {
    uint32_t due = 0, lastSaved = 0, lastRequest = 0;
    for (;;) {
        delay(500);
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
        WeatherState result = update(next); // DNS and TLS always outside the renderer and HTTP lock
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
