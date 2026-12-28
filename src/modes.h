#pragma once
#include <stdint.h>
#include <stddef.h>
#include <time.h>
class TFT_eSPI;

namespace modes {
enum Mode : uint8_t { Media = 0, Weather = 2, Pixel = 3, Timer = 4, Counter = 5, Usb = 6, Spotify = 7 };
constexpr Mode Order[] = {Pixel, Weather, Timer, Counter, Usb, Spotify, Media};
constexpr int ModeCount = sizeof Order / sizeof Order[0];
inline Mode adjacent(Mode current, int direction) {
    for (int i = 0; i < ModeCount; ++i)
        if (Order[i] == current) return Order[(i + ModeCount + direction) % ModeCount];
    return Pixel;
}
enum PixelStyle : uint8_t { NightSky, Classic, Sakura, Blue, Aurora, Clouds, White, Coast };
enum Cast : uint8_t { Auto, Original, Azure, Guild, Campus, Pearl };
inline Cast resolved(Cast pack, PixelStyle style) {
    if (pack != Auto) return pack;
    return style == Blue                       ? Azure
           : style == Aurora                   ? Guild
           : style == Clouds || style == Coast ? Campus
           : style == White                    ? Pearl
                                               : Original;
}
inline const char* styleName(PixelStyle style) {
    static const char* const names[] = {"Nacht",      "Klassik", "Sakura", "Blau",
                                        "Polarlicht", "Wolken",  "Weiss",  "Hafen"};
    return names[style];
}
inline const char* castName(Cast pack) {
    static const char* const names[] = {"Auto", "Original", "Blau", "Sternengilde", "Campus", "Perle"};
    return names[pack];
}
void welcome(TFT_eSPI& lcd, bool full);
void previewCast(TFT_eSPI& lcd, int top, int height);
extern const uint8_t SignTiles[];
extern const size_t SignBytes;
enum DataState : uint8_t {
    Unconfigured,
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
void usbTick();
void tick(uint32_t now); // caller holds device.mutex
int select(Mode mode);
Mode active(); // When called from other tasks, hold device.mutex.
void status(char* out, size_t size);
int configure(const char* command); // caller holds device.mutex
void render(TFT_eSPI& panel, bool reset);
} // namespace modes
