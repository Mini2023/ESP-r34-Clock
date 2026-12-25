#pragma once
#include <stdint.h>
#include <stddef.h>
#include <time.h>
class TFT_eSPI;

namespace modes {
enum Mode : uint8_t { Media = 0, Weather = 2, Pixel = 3 };
enum PixelStyle : uint8_t { NightSky, Classic, Sakura, Blue };
extern const uint8_t SignTiles[];
extern const size_t SignBytes;
enum WeatherState : uint8_t {
    NoCity,
    Offline,
    NeedTime,
    Loading,
    Fresh,
    NotFound,
    FetchError,
    Disabled
};
struct Options {
    uint8_t mode = Pixel;
    uint8_t seconds = 0, utc = 0, twelve = 0;
    char city[41] = {};
};
struct Forecast {
    char query[41] = {};
    char place[41] = {};
    double lat = 0, lon = 0;
    uint32_t stamp = 0;
    int16_t temperature = 0; // tenths of a degree Celsius
    uint16_t wind = 0;       // km/h
    uint8_t humidity = 0, code = 0, day = 0;
};
constexpr char Berlin[] = "CET-1CEST,M3.5.0,M10.5.0/3";
constexpr uint32_t FirstTime = 1704067200; // 2024-01-01
constexpr uint32_t LastTime = 2147483647;
inline bool validTime(time_t t) {
    return t >= time_t(FirstTime) && t <= time_t(LastTime);
}
inline void civil(time_t t, bool utc, tm& result) {
    if (utc)
        gmtime_r(&t, &result);
    else
        localtime_r(&t, &result);
}
inline int hour(int h, bool twelve) {
    return twelve ? ((h + 11) % 12) + 1 : h;
}
bool safeCity(const char* city);
bool placeUrl(const char* query, char* out, size_t capacity);
bool parsePlace(const char* json, Forecast& data);
bool parseForecast(const char* json, Forecast& data);
const char* description(int code, bool day);
void init();
void networkTick();
Mode active(); // When called from other tasks, hold device.mutex.
void status(char* out, size_t size);
int configure(const char* command); // caller holds device.mutex
void render(TFT_eSPI& panel, bool reset);
} // namespace modes
