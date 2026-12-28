#include "modes.h"
#include <cJSON.h>
#include <cctype>
#include <cmath>
#include <cstring>
#include <cstdio>
#include <memory>

namespace modes {
namespace {
using Json = std::unique_ptr<cJSON, decltype(&cJSON_Delete)>;
bool number(cJSON* obj, const char* key, double low, double high, double& result) {
    auto* v = cJSON_GetObjectItemCaseSensitive(obj, key);
    if (!cJSON_IsNumber(v) || !std::isfinite(v->valuedouble) || v->valuedouble < low ||
        v->valuedouble > high)
        return false;
    result = v->valuedouble;
    return true;
}
bool letter(unsigned char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}
bool plain(unsigned char c) {
    return letter(c) || (c >= '0' && c <= '9') || c == ' ' || c == '-' || c == '.' || c == ',' ||
           c == '\'';
}
} // namespace

bool safeCity(const char* s) {
    size_t n = strnlen(s, 41);
    if (!n || n > 40 || s[0] == ' ' || s[n - 1] == ' ') return false;
    unsigned chars = 0;
    for (size_t i = 0; i < n; ++i) {
        unsigned char c = s[i];
        if (plain(c)) {
            if (letter(c) || (c >= '0' && c <= '9')) ++chars;
            continue;
        }
        // Latin-1 letters encoded as UTF-8. Reject control characters and JSON delimiters.
        if (c != 0xc3 || ++i == n || (unsigned char)s[i] < 128 || (unsigned char)s[i] > 191)
            return false;
        ++chars;
    }
    return chars >= 2;
}

bool placeUrl(const char* query, char* out, size_t capacity) {
    if (!safeCity(query)) return false;
    const char* end = query + strlen(query);
    char country[3] = {};
    // A comma followed by two letters means an explicit ISO country filter.
    // Passing the suffix inside "name" can return no hits or select a region.
    if (const char* comma = strrchr(query, ',')) {
        const char* suffix = comma + 1;
        while (*suffix == ' ')
            ++suffix;
        if (end - suffix == 2 && letter(suffix[0]) && letter(suffix[1])) {
            country[0] = char(std::toupper(suffix[0]));
            country[1] = char(std::toupper(suffix[1]));
            end = comma;
            while (end > query && end[-1] == ' ')
                --end;
            if (end - query < 2) return false;
        }
    }
    char encoded[3 * 40 + 1];
    size_t n = 0;
    for (const char* p = query; p != end; ++p) {
        unsigned char c = *p;
        if (letter(c) || (c >= '0' && c <= '9')) {
            encoded[n++] = c;
        } else {
            snprintf(encoded + n, 4, "%%%02X", unsigned(c));
            n += 3;
        }
    }
    encoded[n] = 0;
    int len = snprintf(out, capacity,
                       "https://geocoding-api.open-meteo.com/v1/search?name=%s"
                       "&count=1&language=%s&format=json%s%s",
                       encoded, ui::language(), country[0] ? "&countryCode=" : "", country);
    return len > 0 && size_t(len) < capacity;
}

bool parsePlace(const char* json, Forecast& data) {
    Json doc(cJSON_ParseWithOpts(json, nullptr, 1), cJSON_Delete);
    auto* row = cJSON_GetArrayItem(cJSON_GetObjectItemCaseSensitive(doc.get(), "results"), 0);
    auto* name = cJSON_GetObjectItemCaseSensitive(row, "name");
    auto* country = cJSON_GetObjectItemCaseSensitive(row, "country_code");
    double lat, lon;
    if (!cJSON_IsString(name) || !number(row, "latitude", -90, 90, lat) ||
        !number(row, "longitude", -180, 180, lon))
        return false;
    data.lat = lat;
    data.lon = lon;
    const char* text = safeCity(name->valuestring) ? name->valuestring : data.query;
    if (cJSON_IsString(country) && strlen(country->valuestring) == 2 &&
        letter(country->valuestring[0]) && letter(country->valuestring[1]) && strlen(text) <= 36)
        snprintf(data.place, sizeof data.place, "%.36s, %.2s", text, country->valuestring);
    else
        snprintf(data.place, sizeof data.place, "%s", text);
    return true;
}

bool parseForecast(const char* json, Forecast& data) {
    Json doc(cJSON_ParseWithOpts(json, nullptr, 1), cJSON_Delete);
    auto* row = cJSON_GetObjectItemCaseSensitive(doc.get(), "current");
    double stamp, temp, humidity, wind, code, day;
    if (!number(row, "time", FirstTime, LastTime, stamp) ||
        !number(row, "temperature_2m", -100, 80, temp) ||
        !number(row, "relative_humidity_2m", 0, 100, humidity) ||
        !number(row, "wind_speed_10m", 0, 500, wind) || !number(row, "weather_code", 0, 99, code) ||
        !number(row, "is_day", 0, 1, day) || code != int(code) || day != int(day))
        return false;
    data.stamp = uint32_t(stamp);
    data.temperature = int16_t(lround(temp * 10));
    data.humidity = uint8_t(lround(humidity));
    data.wind = uint16_t(lround(wind));
    data.code = uint8_t(code);
    data.day = uint8_t(day);
    return true;
}

const char* description(int code, bool day) {
    if (code == 0) return day ? ui::sunny() : ui::clear();
    if (code == 1) return ui::fair();
    if (code == 2) return ui::cloudy();
    if (code == 3) return ui::overcast();
    if (code == 45 || code == 48) return ui::fog();
    if (code >= 51 && code <= 57) return ui::drizzle();
    if ((code >= 71 && code <= 77) || code == 85 || code == 86) return ui::snow();
    if (code >= 95) return ui::storm();
    if (code >= 80 && code <= 82) return ui::showers();
    if (code >= 61 && code <= 67) return ui::rain();
    return ui::mixed();
}
} // namespace modes
