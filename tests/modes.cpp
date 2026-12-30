#include "../src/modes.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace {
struct LanguageStore {
    const char* saved = nullptr;
    int writes = 0;
    bool readable = true;
    bool isKey(const char* key) const { return !strcmp(key, "lang") && saved; }
    size_t getString(const char* key, char* out, size_t capacity) const {
        if (!readable || !isKey(key) || strlen(saved) >= capacity) return 0;
        strcpy(out, saved);
        return strlen(saved) + 1;
    }
    void putString(const char* key, const char* code) {
        assert(!strcmp(key, "lang") && !strcmp(code, "en"));
        saved = "en";
        ++writes;
    }
};

void testLanguage() {
    LanguageStore prefs;
    assert(!strcmp(ui::language(), "en"));
    ui::loadLanguage(prefs, true);
    assert(prefs.writes == 1 && !strcmp(prefs.saved, "en") && !strcmp(ui::pixel(), "Pixel clock"));
    ui::loadLanguage(prefs, true);
    assert(prefs.writes == 1);
    prefs.saved = "de";
    ui::loadLanguage(prefs, true);
    assert(!strcmp(ui::pixel(), "Pixeluhr") && prefs.writes == 1);
    prefs.readable = false;
    ui::loadLanguage(prefs, true);
    assert(!strcmp(ui::language(), "en") && prefs.writes == 1);
    prefs.readable = true;
    ui::loadLanguage(prefs, true);
    assert(!strcmp(ui::language(), "de"));
    ui::loadLanguage(prefs, false);
    assert(!strcmp(ui::language(), "en") && prefs.writes == 1);
    prefs.saved = "xx";
    ui::loadLanguage(prefs, true);
    assert(!strcmp(ui::language(), "en") && prefs.writes == 2);
    assert(!ui::validLanguage("") && !ui::validLanguage("de-DE"));
}
} // namespace

int main() {
    using namespace modes;
    testLanguage();
    setenv("TZ", Berlin, 1);
    tzset();
    tm t;
    civil(1774745999, false, t);
    assert(t.tm_hour == 1 && t.tm_min == 59 && !t.tm_isdst);
    civil(1774746000, false, t);
    assert(t.tm_hour == 3 && t.tm_min == 0 && t.tm_isdst == 1);
    civil(1792890000, false, t);
    assert(t.tm_hour == 2 && !t.tm_isdst);
    civil(1792890000, true, t);
    assert(t.tm_hour == 1);
    assert(hour(0, true) == 12 && hour(12, true) == 12 && hour(23, true) == 11 &&
           hour(23, false) == 23);
    assert(!validTime(0) && validTime(1798071300));
    assert(safeCity("München, DE") && safeCity("01067") && safeCity("Frankfurt am Main"));
    assert(!safeCity("Berlin\"") && !safeCity("/") && !safeCity("a\nb") && !safeCity("  "));
    assert(!safeCity("https://example.com") && !safeCity("12345678901234567890123456789012345678901"));
    char url[384];
    assert(!strcmp(ui::language(), "en") && !strcmp(description(61, false), "Rain"));
    assert(!strcmp(styleName(Coast), "Harbor") && !strcmp(castName(Pearl), "Pearl"));
    assert(placeUrl("Berlin, DE", url, sizeof url) && strstr(url, "language=en&"));
    ui::german() = true;
    assert(!strcmp(ui::language(), "de") && !strcmp(styleName(Coast), "Hafen"));
    assert(placeUrl("Berlin, DE", url, sizeof url));
    assert(!strcmp(url, "https://geocoding-api.open-meteo.com/v1/search?name=Berlin"
                        "&count=1&language=de&format=json&countryCode=DE"));
    assert(placeUrl("München , de", url, sizeof url));
    assert(strstr(url, "name=M%C3%BCnchen&") && strstr(url, "&countryCode=DE"));
    assert(placeUrl("01067,DE", url, sizeof url) && strstr(url, "name=01067&"));
    assert(placeUrl("Frankfurt am Main", url, sizeof url));
    assert(strstr(url, "name=Frankfurt%20am%20Main&") && !strstr(url, "countryCode"));
    assert(!placeUrl("Berlin, DE", url, 8));
    assert(!placeUrl(", DE", url, sizeof url));
    assert(!placeUrl("a&b", url, sizeof url));
    Forecast f;
    assert(!parsePlace("{}", f));
    assert(!parsePlace("null", f));
    assert(!parsePlace("{bad", f));
    assert(!parsePlace(R"({"results":[{"name":"Berlin","latitude":95,"longitude":13}]})", f));
    assert(parsePlace(
        R"({"results":[{"name":"Berlin","latitude":52.52437,"longitude":13.41053,"country_code":"DE"}]})",
        f));
    assert(!strcmp(f.place, "Berlin, DE"));
    assert(parseForecast(
        R"({"current":{"time":1798071300,"interval":900,"temperature_2m":5.7,"relative_humidity_2m":88,"weather_code":61,"wind_speed_10m":14.9,"is_day":0}})",
        f));
    assert(f.stamp == 1798071300 && f.temperature == 57 && f.humidity == 88 && f.wind == 15 && !f.day &&
           f.code == 61);
    assert(!strcmp(description(f.code, f.day), "Regen"));
    assert(!parseForecast(
        R"({"current":{"time":1798071300,"interval":900,"temperature_2m":null,"relative_humidity_2m":88,"weather_code":61,"wind_speed_10m":14.9,"is_day":0}})",
        f));
    assert(!parseForecast("bad", f) && f.stamp == 1798071300 && f.temperature == 57);
    puts("PASS timezone, DST, 12/24h, city checks, Open-Meteo responses and invalid data");
}
