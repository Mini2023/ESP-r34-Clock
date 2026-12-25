#include "device.h"
#include "mode_state.h"
#include "theme.h"
#include "actors.h"

namespace modes {
namespace {
using namespace theme;
void scene(TFT_eSPI& lcd, const signs::Layout& pos) {
    int w = lcd.width(), h = lcd.height();
    Colors c(state.style);
    lcd.fillScreen(c.bg);
    if (state.style == Blue) {
        for (int y = 0; y < pos.height; y++)
            lcd.drawFastHLine(0, pos.top + y, w, signs::background(Blue, (y * 112 + 56) / pos.height));
    } else if (state.style == NightSky) {
        for (int i = 0; i < 34; i++) {
            int x = (37 * i + 11) % w, y = (i * i * 11 + 19 * i + 7) % (pos.top - 4);
            lcd.fillRect(x, y, 2, 2, 0x93bd);
            if (i % 9 == 1) star(lcd, x, y, Gold);
        }
        for (int x = 0; x < w; x += 12) {
            int n = (x / 12 * 13 + 3) % (pos.top - 12);
            lcd.fillRect(x, h - 10 - n, 12, 10 + n, 0x39ee);
            if (n > 7) lcd.fillRect(x + 4, h - 5 - n, 3, 4, 0xfcd3);
            lcd.fillRect(x, h - 5 - (n % 11), 12, 16, 0x2950);
        }
        lcd.fillCircle(w - 27, 19, 12, Gold);
        lcd.fillCircle(w - 22, 15, 11, c.bg);
    } else if (state.style == Sakura) {
        lcd.fillRect(0, 0, w, pos.top, 0xf678);
        lcd.fillCircle(w - 37, pos.top / 2, 15, 0xfff9);
        for (int x = 0; x < w; x += 4) {
            int back = 14 + abs((x + 63) % 144 - 72) / 4, front = 10 + abs((x + 6) % 112 - 56) / 5;
            lcd.fillRect(x, h - back, 4, back, 0xd539);
            lcd.fillRect(x, h - front, 4, front, 0xa455);
        }
        lcd.fillRect(0, h - 8, w, 8, 0x82d2);
        for (int i = 0; i < 17; i++) {
            int x = i * 5, y = 6 + i;
            lcd.fillRect(x, y, 7, 4, 0x69ed);
            if (i % 3 != 1) continue;
            y += i % 2 ? 7 : -6;
            lcd.fillRect(x - 8, y - 4, 18, 9, 0xe434);
            lcd.fillRect(x - 4, y - 8, 10, 17, 0xf557);
            lcd.fillRect(x - 4, y - 4, 7, 7, 0xff5d);
            lcd.fillRect(x, y, 4, 4, 0xff53);
        }
    }
    const auto dots = state.style == NightSky ? Gold : state.style == Blue ? TFT_WHITE : TFT_BLACK;
    for (int dy : {-8, 8})
        lcd.fillRect(w / 2 - 3, h / 2 + dy, 6, 6, dots);
}

void pixelFace(TFT_eSPI& lcd, const tm& t, bool valid, bool full, uint32_t ms) {
    static int last[4] = {-1, -1, -1, -1}, second = -1;
    static unsigned poses[4] = {};
    const auto& o = state.opts;
    const signs::Layout pos(lcd.width(), lcd.height());
    const Colors c(state.style);
    const int hr = hour(t.tm_hour, o.twelve);
    const int digits[] = {hr / 10, hr % 10, t.tm_min / 10, t.tm_min % 10};
    if (full) {
        scene(lcd, pos);
        if (!valid || o.twelve)
            center(lcd, (pos.top - 16) / 2,
                   !valid           ? "Dashboard oeffnen"
                   : t.tm_hour < 12 ? "AM"
                                    : "PM",
                   c.text);
    }
    const bool blue = state.style == Blue;
    uint16_t line[72];
    for (int i = 0; i < 4; i++) {
        const int d = valid ? digits[i] : i;
        const unsigned phase = signs::pose(d, ms);
        bool replace = full || last[i] != d;
        const unsigned change = poses[i] ^ phase;
        if (!replace && !change) continue;
        last[i] = d;
        poses[i] = phase;
        const auto* tile = signs::tile(d, blue);
        for (int row = 0; row < pos.height; row++) {
            int y = (row * 112 + 56) / pos.height;
            if (!replace && y >= 58 && !((change & signs::Twitch) && (d == 1 || d == 6) && y < 96))
                continue;
            const auto bg = signs::background(state.style, y);
            for (int col = 0; col < pos.width; col++)
                line[col] = signs::pixel(tile, valid ? Digits[d] : nullptr, (col * 48 + 24) / pos.width,
                                         y, d, phase, blue, bg);
            lcd.pushImage(pos.x(i), pos.top + row, pos.width, 1, line);
        }
    }
    if (valid && o.seconds && (full || second != t.tm_sec)) {
        second = t.tm_sec;
        int x = lcd.width() / 2, y = pos.top + pos.height + (pos.top - 22) / 2;
        if (full) board(lcd, x - 18, y, 36, 21, TFT_WHITE);
        for (int j = 0; j < 2; j++) {
            const auto* digit = Digits[j ? second % 10 : second / 10];
            for (int r = 0; r < 7; r++)
                for (int k = 0; k < 5; k++)
                    lcd.fillRect(x - 12 + 14 * j + 2 * k, y + 4 + 2 * r, 2, 2,
                                 (digit[r] & (16 >> k)) ? Ink : TFT_WHITE);
        }
    }
}

// Pixel icons use a 4 px grid. Outlines keep clouds readable on light themes.
void icon(TFT_eSPI& lcd, int x, int y, int code, bool day, uint16_t bg) {
    auto block = [&](int i, int j, int w, int h, uint16_t color) {
        lcd.fillRect(x + i * 4, y + j * 4, w * 4, h * 4, color);
    };
    if (code < 3) {
        int dx = code ? 3 : 0, dy = code ? -3 : 0;
        for (int i = -4; i <= 4; i++) {
            int half = abs(i) < 2 ? 4 : abs(i) < 4 ? 3 : 1;
            block(dx - half, dy + i, 2 * half + 1, 1, Gold);
            if (!day && i < 3) block(dx + 2 - half, dy + i, 2 * half + 1, 1, bg);
        }
        if (day)
            for (int i : {-1, 1}) {
                block(dx + 6 * i, dy - 1, 1, 3, Gold);
                block(dx - 1, dy + 6 * i, 3, 1, Gold);
            }
        if (!code) return;
    }
    static const int8_t cloud[] = {2, 0, -1, -1, -1, -3, -4, -4, -4, -3, -1, 0, 0, 1, 2};
    for (int i = 0; i < 15; i++) {
        block(i - 7, cloud[i], 1, 5 - cloud[i], Ink);
        if (i > 0 && i < 14) {
            block(i - 7, cloud[i] + 1, 1, 3 - cloud[i], TFT_WHITE);
            block(i - 7, 3, 1, 1, 0xc71f);
        }
    }
    if (code >= 95) {
        block(0, 4, 2, 2, Gold);
        block(-1, 6, 3, 1, Gold);
        block(-1, 7, 1, 2, Gold);
    } else if (code >= 51) {
        bool snow = (code >= 71 && code <= 77) || code == 85 || code == 86;
        for (int i = -1; i <= 1; i++) {
            if (snow)
                star(lcd, x + 16 * i, y + 29, TFT_WHITE);
            else {
                block(i * 4, 6, 1, 2, state.style == Blue ? 0xbfff : 0x04bf);
                block(i * 4 - 1, 8, 1, 1, state.style == Blue ? 0x5eff : 0x0238);
            }
        }
    } else if (code >= 45) {
        block(-5, 6, 11, 1, 0x7454);
        block(-3, 8, 10, 1, 0x7454);
    }
}
// Built-in TFT fonts are ASCII only. Preserve German place names with digraphs.
void placeText(TFT_eSPI& lcd, const char* text, int y) {
    char out[84] = {};
    unsigned n = 0;
    for (const unsigned char* p = (const unsigned char*)text; *p && n < 80; p++) {
        if (*p < 128) {
            out[n++] = *p;
            continue;
        }
        ++p;
        const char* replacement = *p == 0xbc   ? "ue"
                                  : *p == 0xa4 ? "ae"
                                  : *p == 0xb6 ? "oe"
                                  : *p == 0x9f ? "ss"
                                  : *p == 0x9c ? "Ue"
                                  : *p == 0x84 ? "Ae"
                                  : *p == 0x96 ? "Oe"
                                               : "?";
        while (*replacement)
            out[n++] = *replacement++;
    }
    while (n && lcd.textWidth(out, 2) > lcd.width() - 20)
        out[--n] = 0;
    center(lcd, y, out, Colors(state.style).text);
}

void weatherFace(TFT_eSPI& lcd, WeatherState ws) {
    auto& w = state.weather;
    const char* labels[] = {"Ort im Dashboard setzen",
                            "Heim-WLAN verbinden",
                            "Uhr synchronisieren",
                            "Aktualisiere ...",
                            "",
                            "Ort nicht gefunden",
                            "Abruf fehlgeschlagen",
                            "Zu wenig Speicher"};
    const int x = lcd.width() / 2, y = lcd.height() / 2;
    const Colors c(state.style);
    const uint16_t sky = state.style == Blue ? 0x02dd : c.bg;
    lcd.fillScreen(c.bg);
    lcd.fillRect(0, y - 76, lcd.width(), 88, sky);
    if (!w.stamp) {
        icon(lcd, x, y - 33, 2, true, sky);
        placeText(lcd, state.opts.city[0] ? state.opts.city : "Wetter", y - 106);
        center(lcd, y + 32, labels[ws], c.text);
    } else {
        placeText(lcd, w.place, y - 106);
        icon(lcd, x - 75, y - 34, w.code, w.day, sky);
        char line[64];
        snprintf(line, sizeof line, "%.1f", w.temperature / 10.0);
        const int len = strlen(line);
        const int scale = len > 5 ? 3 : 4, width = (len * 6 - 4) * scale + 12;
        board(lcd, x - 31, y - 65, 141, 62, TFT_WHITE);
        int start = x + 40 - width / 2;
        for (const char* p = line; *p; p++) {
            if (*p == '.') {
                lcd.fillRect(start, y - 34 + scale * 3, scale, scale, Ink);
                start += 2 * scale;
            } else {
                if (*p == '-')
                    lcd.fillRect(start, y - 34, scale * 4, scale, Ink);
                else
                    for (int i = 0; i < 7; i++)
                        for (int j = 0; j < 5; j++)
                            if (Digits[*p - '0'][i] & (16 >> j))
                                lcd.fillRect(start + j * scale, y - 34 + (i - 3) * scale, scale, scale,
                                             Ink);
                start += 6 * scale;
            }
        }
        lcd.drawRect(start, y - 49, 9, 9, Ink);
        lcd.drawRect(start + 1, y - 48, 7, 7, Ink);
        center(lcd, y + 16, description(w.code, w.day), c.text, 4);
        snprintf(line, sizeof line, "Wind %u km/h    Feuchte %u%%", w.wind, w.humidity);
        center(lcd, y + 47, line, c.text);
        tm when;
        civil(time_t(w.stamp), state.opts.utc, when);
        snprintf(line, sizeof line, "Stand %02d.%02d.  %02d:%02d", when.tm_mday, when.tm_mon + 1,
                 when.tm_hour, when.tm_min);
        center(lcd, y + 66, line, c.text);
        if (ws != Fresh) center(lcd, y + 84, labels[ws], c.text);
    }
    center(lcd, y + 105, "Open-Meteo", c.text, 1);
}
} // namespace

void render(TFT_eSPI& lcd, bool reset) {
    static uint32_t version = 0, lastPaint = 0;
    static time_t previous = 0;
    static WeatherState lastWeather = NoCity;
    const uint32_t ms = millis();
    if (!reset && state.revision == version && ms - lastPaint < 50) return;
    lastPaint = ms;
    const auto now = time(nullptr);
    bool full = reset || version != state.revision || validTime(previous) != validTime(now);
    version = state.revision;
    if (active() == Weather) {
        auto ws = weatherStatus();
        if (full || ws != lastWeather) weatherFace(lcd, ws);
        lastWeather = ws;
    } else {
        tm t = {};
        if (validTime(now)) civil(now, state.opts.utc, t);
        pixelFace(lcd, t, validTime(now), full || (state.opts.twelve && now / 3600 != previous / 3600),
                  ms);
    }
    previous = now;
}
} // namespace modes
