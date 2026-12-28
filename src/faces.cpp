#include "device.h"
#include "mode_state.h"
#include "theme.h"
#include "touch.h"
#include "spotify.h"
#include "actors.h"
#include <algorithm>

namespace modes {
namespace {
using namespace theme;
void scene(TFT_eSPI& lcd, const signs::Layout& pos, bool colon = true) {
    int w = lcd.width(), h = lcd.height();
    Colors c(state.style);
    lcd.fillScreen(c.bg);
    if (state.style == Coast) {
        harbor::paint(state.daypart, w, h,
                      [&](int y, uint16_t* line) { lcd.pushImage(0, y, w, 1, line); });
    } else if (state.style == Blue) {
        for (int y = 0; y < pos.height; y++)
            lcd.drawFastHLine(0, pos.top + y, w, signs::background(Blue, (y * 112 + 56) / pos.height));
    } else if (state.style == Aurora) {
        for (int x = 0; x < w; x += 3) {
            int y = abs((x + 15) % 174 - 87) / 5 + abs((x + 3) % 93 - 46) / 7;
            int edge = y + 6 + (x / 3 * 7 % 5);
            lcd.fillRect(x, 0, 3, edge, 0x21cf);
            lcd.fillRect(x, y / 2, 3, edge - y / 2, 0x2372);
            lcd.fillRect(x, y, 3, edge - y + 2, 0x3575);
            lcd.fillRect(x, edge - 1, 3, 3, 0x76fa);
            if (x % 9 == 0) lcd.fillRect(x, y / 2, 3, edge - y / 2, 0x44f4);
            int ridge = 30 - abs((x + 39) % 108 - 54) / 3;
            lcd.fillRect(x, h - ridge, 3, ridge, 0x95bd);
            lcd.fillRect(x, h - ridge + 4, 3, ridge, 0x4b59);
            int hill = 8 + abs((x + 21) % 132 - 66) / 5;
            lcd.fillRect(x, h - hill, 3, hill, 0x196e);
        }
        for (int i = 0; i < 36; i++) {
            int x = (i * 67 + 16) % w, y = (i * 29 + 6) % (pos.top - 6);
            if (i % 11 == 0)
                star(lcd, x, y, 0xe7ff);
            else
                lcd.fillRect(x, y, 2, 2, 0xefff);
        }
        for (int x = 4; x < w; x += 16) {
            int y = h - 14 - (x * 3) % 17;
            for (int j = 0; j < 4; j++)
                lcd.fillRect(x - 2 * j, y + j * 4, 4 + j * 4, 6, 0x08e9);
        }
        lcd.fillRect(0, h - 6, w, 6, 0x08e9);
    } else if (state.style == Clouds) {
        lcd.fillCircle(w - 46, 17, 14, Gold);
        for (int x = -15; x < w; x += 92) {
            int y = 19 - (x + 15) / 92 % 2 * 8;
            lcd.fillRect(x, y, 60, 8, 0x8e5e);
            lcd.fillRect(x, y - 2, 60, 7, TFT_WHITE);
            lcd.fillRect(x + 8, y - 7, 37, 8, TFT_WHITE);
            lcd.fillRect(x + 14, y - 11, 19, 6, TFT_WHITE);
        }
        for (int x = 0; x < w; x += 44) {
            int y = h - 14 - (x / 44 * 7) % 14;
            lcd.fillRect(x, y, 42, 28, 0xffbb);
            lcd.fillRect(x, y - 4, 42, 5, 0x53b5);
            for (int i = 4; i < 38; i += 9)
                lcd.fillRect(x + i, y + 4, 5, 8, 0x557c);
        }
        lcd.fillRect(w - 64, h - 29, 23, 29, 0xffff);
        lcd.fillRect(w - 67, h - 32, 29, 4, 0x3a57);
        lcd.fillCircle(w - 53, h - 19, 8, 0x3a57);
        lcd.fillCircle(w - 53, h - 19, 6, TFT_WHITE);
        lcd.fillRect(w - 54, h - 24, 2, 6, Ink);
        lcd.fillRect(w - 54, h - 20, 5, 2, Ink);
        for (int x = 0; x < w; x += 8)
            lcd.fillRect(x, h - 5 - (x * 7) % 6, 8, 12, 0x4551);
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
    if (!pos.gap || !colon) return;
    const auto dots = c.text == TFT_WHITE ? Gold : state.style == Blue ? TFT_WHITE : TFT_BLACK;
    for (int dy : {-8, 8})
        lcd.fillRect(w / 2 - 3, h / 2 + dy, 6, 6, dots);
}

// Keep the per-slot pose cache so a countdown usually repaints only the rightmost character.
void figures(TFT_eSPI& lcd, const signs::Layout& pos, const char* digits, bool full, uint32_t ms,
             unsigned finish = 0, const uint8_t (*symbols)[7] = nullptr, int fill = -1) {
    static char last[10] = {};
    static unsigned poses[10] = {};
    const auto pack = resolved(state.pack, state.style);
    if (fill < 0 && state.style == Coast) fill = harbor::color(state.daypart, 0);
    uint16_t line[72];
    for (int i = 0; digits[i]; ++i) {
        bool valid = digits[i] != '-';
        int d = valid ? digits[i] - '0' : i;
        unsigned lift = 0;
        if (finish) {
            // One small staggered bow at the end, then settle back to idle.
            int t = int(desk::Pomodoro::FinishMs - finish) - i * 140;
            if (t >= 0 && t < 720) lift = (360 - abs(t - 360)) / 85;
        }
        const unsigned phase = signs::pose(d, ms) | (lift << 3);
        const unsigned change = poses[i] ^ phase;
        bool replace = full || last[i] != digits[i] || (change >> 3);
        if (!replace && !change) continue;
        last[i] = digits[i];
        poses[i] = phase;
        const auto* tile = signs::tile(d, pack);
        if (!tile) continue;
        for (int row = 0; row < pos.height; row++) {
            int y = (row * 112 + 56) / pos.height;
            if (!replace && y >= 58 && !((change & signs::Twitch) && (d == 1 || d == 6) && y < 96))
                continue;
            const uint16_t bg = fill < 0 ? signs::background(state.style, y) : fill;
            for (int col = 0; col < pos.width; col++)
                line[col] = y + lift >= 112 ? bg
                                            : signs::pixel(tile,
                                                           symbols ? symbols[i]
                                                           : valid ? Digits[d]
                                                                   : nullptr,
                                                           (col * 48 + 24) / pos.width, y + lift, d,
                                                           phase, pack, bg);
            lcd.pushImage(pos.x(i), pos.top + row, pos.width, 1, line);
        }
    }
}

void pixelFace(TFT_eSPI& lcd, const tm& t, bool valid, bool full, uint32_t ms) {
    static int second = -1;
    const auto& o = state.opts;
    const signs::Layout pos(lcd.width(), lcd.height());
    const int hr = hour(t.tm_hour, o.twelve);
    char digits[5] = "----";
    if (valid) snprintf(digits, sizeof digits, "%02d%02d", hr, t.tm_min);
    if (full) {
        scene(lcd, pos);
        char detail[40] = {};
        static const char* const days[] = {"So", "Mo", "Di", "Mi", "Do", "Fr", "Sa"};
        if (!valid)
            strcpy(detail, "Tippen > QR zum Stellen");
        else if (state.date)
            snprintf(detail, sizeof detail, "%s   %02d.%02d.%s", days[t.tm_wday], t.tm_mday,
                     t.tm_mon + 1,
                     !o.twelve        ? ""
                     : t.tm_hour < 12 ? "   AM"
                                      : "   PM");
        else if (o.twelve)
            strcpy(detail, t.tm_hour < 12 ? "AM" : "PM");
        if (detail[0]) {
            int w = lcd.textWidth(detail, 2) + 20;
            board(lcd, (lcd.width() - w) / 2, pos.top / 2 - 12, w, 22, TFT_WHITE);
            center(lcd, pos.top / 2 - 9, detail, Ink);
        }
    }
    // A soft flash on the lantern. Redraw only the lamp window.
    if (state.style == Coast) {
        static bool previousLamp = false;
        bool lamp = (ms / 500) % 6 == 0;
        if (full || previousLamp != lamp) {
            lcd.fillRect(lcd.width() / 2 + 88, lcd.height() - 28, 6, 4,
                         harbor::color(state.daypart, lamp ? 15 : 5));
            previousLamp = lamp;
        }
    }
    figures(lcd, pos, digits, full, ms);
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

void caption(TFT_eSPI& lcd, const char* text, int y, bool title) {
    const Colors c(state.style);
    const int width = title ? lcd.width() - 88 : lcd.width() - 28;
    char line[64];
    snprintf(line, sizeof line, "%s", text);
    size_t n = strlen(line);
    while (n && lcd.textWidth(line, 2) > width - 12)
        line[--n] = 0;
    board(lcd, (lcd.width() - width) / 2, y - 12, width, 23, title ? c.accent : TFT_WHITE);
    center(lcd, y - 9, line, title ? TFT_WHITE : Ink);
}

void finishFace(TFT_eSPI& lcd, bool full, uint32_t ms) {
    // Four different cast members hold TOP! after focus and LOS! after rest.
    static constexpr uint8_t words[2][4][7] = {{{31, 4, 4, 4, 4, 4, 4},
                                                {14, 17, 17, 17, 17, 17, 14},
                                                {30, 17, 17, 30, 16, 16, 16},
                                                {4, 4, 4, 4, 4, 0, 4}},
                                               {{16, 16, 16, 16, 16, 16, 31},
                                                {14, 17, 17, 17, 17, 17, 14},
                                                {15, 16, 16, 14, 1, 1, 30},
                                                {4, 4, 4, 4, 4, 0, 4}}};
    const auto& t = state.timer;
    signs::Layout pos(lcd.width(), lcd.height(), 4, false);
    pos.width = lcd.width() == 320 ? 62 : 55;
    pos.height = pos.width * 112 / 48;
    pos.left = lcd.width() / 2 - 2 * pos.width;
    pos.top = (lcd.height() - pos.height) / 2 - 6;
    if (full) {
        scene(lcd, pos);
        caption(lcd, t.rest ? "Pause geschafft!" : "Fokus geschafft!", pos.top / 2, true);
        const touch::FinishButton b(lcd.width(), lcd.height());
        board(lcd, b.left, b.top, b.w, b.h, Colors(state.style).accent);
        for (int j = -7; j <= 7; ++j)
            lcd.fillRect(b.left + 13, b.top + 19 + j, 11 - abs(j), 1, TFT_WHITE);
        char text[38];
        snprintf(text, sizeof text, "%s starten   %u min", t.rest ? "Fokus" : "Pause",
                 t.minutes[!t.rest]);
        center(lcd, b.top + 11, text, TFT_WHITE);
    }
    figures(lcd, pos, t.rest ? "1359" : "0247", full, ms, t.celebration, words[t.rest]);
}

void usbFace(TFT_eSPI& lcd, bool full, uint32_t ms) {
    const auto& pc = state.pc;
    const bool ram = state.metric == 1 || (pc.online && state.metric == 2 && (ms / 5000) % 2);
    char digits[7] = "--", gpu[4] = "--", footer[40] = "Warte auf PC-Daten";
    if (pc.online) {
        snprintf(digits, sizeof digits, "%02u", ram ? pc.ram : pc.cpu);
        if (pc.gpu >= 0) snprintf(gpu, sizeof gpu, "%02d", pc.gpu);
        if (ram) {
            if (pc.gpu >= 0)
                snprintf(footer, sizeof footer, "CPU  %u %%     GPU  %d %%", pc.cpu, pc.gpu);
            else
                snprintf(footer, sizeof footer, "CPU  %u %%     GPU  --", pc.cpu);
        } else
            snprintf(footer, sizeof footer, "RAM   %u %%", pc.ram);
    }
    const int first = strlen(digits), second = ram ? 0 : strlen(gpu);
    if (!ram) strcat(digits, gpu);
    const int w = lcd.width(), h = lcd.height();
    signs::Layout pos(w, h, first, false);
    if (!ram) pos.pair(w, h, first, second);
    // Each digit keeps its own animation slot. Repaint the scene only when the layout changes.
    static int lastFirst = 0, lastSecond = 0;
    static char lastFooter[40] = {};
    full |= lastFirst != first || lastSecond != second;
    lastFirst = first;
    lastSecond = second;
    if (full) {
        scene(lcd, pos, false);
        if (ram)
            caption(lcd, "RAM   %", pos.top / 2, true);
        else {
            const Colors c(state.style);
            int y = pos.top / 2;
            for (int side = 0; side < 2; ++side) {
                int x = w / 4 + side * w / 2;
                board(lcd, x - w / 4 + 13, y - 12, w / 2 - 26, 23, c.accent);
                lcd.setTextColor(TFT_WHITE);
                lcd.drawCentreString(side ? "GPU   %" : "CPU   %", x, y - 9, 2);
            }
            lcd.fillRect(w / 2 - 1, h / 2 - 13, 2, 26, c.text);
        }
    }
    if (full || strcmp(footer, lastFooter)) {
        caption(lcd, footer, h - (pos.top + 1) / 2, false);
        strcpy(lastFooter, footer);
    }
    figures(lcd, pos, digits, full, ms);
}

// Display long names in pages. The original UTF-8 strings remain available in Studio.
void trackLine(TFT_eSPI& lcd, const char* text, int y, uint16_t color, unsigned page) {
    char line[162];
    spotify::ascii(text, line, sizeof line);
    int limit = lcd.width() - 38;
    char* starts[12] = {line};
    unsigned count = 1;
    char* p = line;
    while (*p && count < 12) {
        char* q = p;
        int width = 0;
        while (*q) {
            char ch[2] = {*q, 0};
            int step = lcd.textWidth(ch, 2);
            if (width + step > limit - 10) break;
            width += step;
            ++q;
        }
        if (!*q) break;
        starts[count++] = p = q;
    }
    unsigned part = page % count;
    if (part + 1 < count) *starts[part + 1] = 0;
    lcd.fillRect(14, y, lcd.width() - 28, 16, TFT_WHITE);
    center(lcd, y, starts[part], color);
}

void spotifyFace(TFT_eSPI& lcd, bool full, uint32_t ms) {
    const auto& player = spotify::player;
    const auto& track = player.track;
    auto status = spotify::status();
    bool ready = status == spotify::Ready;
    bool art = ready && player.cover && player.art;
    static spotify::Status previous = spotify::Unlinked;
    static unsigned started = 0, lastPage = 0;
    static int oldProgress = -1;
    full |= previous != status;
    previous = status;
    const int w = lcd.width(), h = lcd.height(), cx = w / 2;
    const bool wide = w == 320;
    const int info = h - (wide ? 102 : 122);
    const int mid = wide ? 84 : 120, size = wide ? 88 : 112;
    const Colors c(state.style);
    const touch::Transport buttons(w, h);
    signs::Layout pos(w, h, 4, false);
    pos.width = wide ? 42 : art ? 48 : 53;
    pos.height = pos.width * 112 / 48;
    pos.top = mid - pos.height / 2;
    pos.spacing = art ? (wide ? 132 : 122) : (wide ? 14 : 3);
    pos.left = cx - (art ? pos.width + pos.spacing / 2 : 2 * pos.width + pos.spacing * 3 / 2);
    if (full) {
        started = ms;
        scene(lcd, pos, false);
        int y = wide ? 4 : 12;
        board(lcd, cx - 47, y, 94, 26, TFT_WHITE);
        lcd.fillCircle(cx - 28, y + 13, 10, TFT_BLACK);
        for (int j = 0; j < 3; ++j) {
            for (int i = -7 + j; i <= 7 - j; ++i)
                lcd.fillRect(cx - 28 + i, y + 9 + j * 3 + (i + 2) * (i + 2) / 26, 1, 2, TFT_WHITE);
        }
        lcd.setTextColor(Ink);
        lcd.drawCentreString("Spotify", cx + 11, y + 5, 2);
        if (art) {
            int x = cx - size / 2, top = mid - size / 2;
            board(lcd, x - 4, top - 4, size + 8, size + 8, TFT_WHITE);
            uint16_t row[112];
            for (int r = 0; r < size; ++r) {
                int edge = std::min(r, size - r - 1);
                int inset = edge == 0 ? 3 : edge == 1 ? 1 : 0;
                for (int i = inset; i < size - inset; ++i)
                    row[i] =
                        player
                            .art[(r * spotify::Side / size) * spotify::Side + i * spotify::Side / size];
                lcd.pushImage(x + inset, top + r, size - 2 * inset, 1, row + inset);
            }
        }
        if (wide) {
            star(lcd, 24, mid + 14, Gold);
            star(lcd, w - 25, mid - 20, Gold);
            lcd.fillRect(33, mid - 15, 4, 4, c.text);
            lcd.fillRect(w - 38, mid + 16, 4, 4, c.text);
        }
        board(lcd, 10, info, w - 20, 46, TFT_WHITE);
        if (!ready) center(lcd, info + 15, spotify::message(status), Ink);
        uint8_t allowed = spotify::controls();
        for (int i = 0; i < 3; ++i) {
            int x = buttons.left(i), a = x + buttons.width / 2, b = buttons.top + buttons.height / 2;
            bool enabled = allowed & (1 << i), pending = player.pending == (1 << i);
            bool primary = i == 1 && enabled;
            board(lcd, x, buttons.top, buttons.width, buttons.height,
                  pending   ? Gold
                  : primary ? c.accent
                            : TFT_WHITE);
            uint16_t color = primary ? TFT_WHITE : enabled || pending ? Ink : 0xad55;
            if (pending) {
                for (int k = -1; k <= 1; ++k)
                    lcd.fillRect(a - 2 + k * 8, b - 2, 4, 4, Ink);
            } else if (i == 1 && track.playing) {
                for (int k : {-7, 2})
                    lcd.fillRect(a + k, b - 9, 5, 18, color);
            } else {
                for (int k = -8; k <= 8; ++k) {
                    int n = 15 - abs(k) * 3 / 2;
                    lcd.fillRect(i == 0 ? a + 7 - n : a - 7, b + k, n, 1, color);
                }
                if (i != 1) lcd.fillRect(a + (i == 0 ? -11 : 8), b - 9, 3, 19, color);
            }
        }
    }
    static constexpr uint8_t music[4][7] = {{3, 3, 2, 2, 14, 30, 12},
                                            {15, 9, 9, 9, 27, 27, 0},
                                            {0, 10, 31, 31, 14, 4, 0},
                                            {4, 4, 21, 31, 14, 10, 17}};
    figures(lcd, pos, art ? "17" : "1738", full, ms, 0, music);
    if (!ready) return;
    unsigned page = (ms - started) / 3500;
    if (full || page != lastPage) {
        lastPage = page;
        trackLine(lcd, track.title, info + 3, Ink, page);
        trackLine(lcd, track.artist, info + 20, c.accent, page);
    }
    int length = w - 34;
    int progress = track.duration ? uint64_t(track.position(ms)) * length / track.duration : 0;
    if (full || progress != oldProgress) {
        if (progress < length) lcd.fillRect(17 + progress, info + 38, length - progress, 3, 0xce79);
        if (progress) lcd.fillRect(17, info + 38, progress, 3, c.accent);
        oldProgress = progress;
    }
}

void deskFace(TFT_eSPI& lcd, Mode view, bool full, uint32_t ms) {
    static int previousLength = 0;
    char digits[11] = "----", label[48] = {}, footer[64] = {};
    const auto& t = state.timer;
    if (view == Timer) {
        if (t.phase == desk::Done) return finishFace(lcd, full, ms);
        unsigned seconds = t.seconds();
        snprintf(digits, sizeof digits, "%02u%02u", seconds / 60, seconds % 60);
        snprintf(label, sizeof label, "%s", t.rest ? "Erholung" : "Fokus");
        const char* status = t.phase == desk::Paused    ? ">   Fortsetzen"
                             : t.phase == desk::Running ? "II   Anhalten"
                                                        : ">   Fokus starten";
        snprintf(footer, sizeof footer, "%s", status);
    } else {
        const char* names[] = {"Live-Counter", "GitHub Stars", "Bitcoin", "YouTube Abos",
                               "Twitch Follower"};
        const auto& cfg = state.counter;
        if (cfg.source == desk::Bitcoin)
            snprintf(label, sizeof label, "Bitcoin / %s", cfg.target);
        else
            strcpy(label, names[cfg.source]);
        auto status = counterStatus();
        const char* messages[] = {"Quelle im Dashboard waehlen",
                                  "Offline",
                                  "Uhr synchronisieren",
                                  "Aktualisiere ...",
                                  "",
                                  "Nicht gefunden",
                                  "Abruf fehlgeschlagen",
                                  "Zu wenig Speicher"};
        if (state.counterStamp) {
            snprintf(digits, sizeof digits, "%u", state.counterValue);
            tm when;
            civil(state.counterStamp, state.opts.utc, when);
            const char* name = cfg.source == desk::Bitcoin ? "mempool.space" : cfg.target;
            const auto* detail = status == Fresh ? name : messages[status];
            if (state.showStamp)
                snprintf(footer, sizeof footer, "%.19s  %02d:%02d", detail, when.tm_hour, when.tm_min);
            else
                snprintf(footer, sizeof footer, "%.29s", detail);
        } else
            strcpy(footer, messages[status]);
    }
    const int count = strlen(digits);
    full |= previousLength != count;
    previousLength = count;
    signs::Layout pos(lcd.width(), lcd.height(), count, view == Timer);
    if (full) {
        scene(lcd, pos);
        caption(lcd, label, pos.top / 2, true);
    }
    if (view == Timer) {
        touch::FinishButton b(lcd.width(), lcd.height());
        const int y = lcd.height() - (pos.top + 1) / 2;
        if (full) caption(lcd, footer, y, false);
        static int previousProgress = -1;
        const int width = b.w - 4;
        const int progress = width - int((uint64_t(t.remaining) * width + t.duration - 1) / t.duration);
        if (full || previousProgress != progress) {
            if (full) lcd.fillRect(b.left + 2, y + 7, width, 2, 0xce79);
            if (progress) lcd.fillRect(b.left + 2, y + 7, progress, 2, Colors(state.style).accent);
            previousProgress = progress;
        }
    } else if (full)
        caption(lcd, footer, lcd.height() - (pos.top + 1) / 2, false);
    figures(lcd, pos, digits, full, ms);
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

void weatherFace(TFT_eSPI& lcd, DataState ws, bool full, uint32_t ms) {
    auto& w = state.weather;
    const char* labels[] = {"Tippen und PLZ eingeben",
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
    signs::Layout pos(lcd.width(), lcd.height(), 2, false);
    pos.width = lcd.width() == 320 ? 50 : 44;
    pos.height = pos.width * 112 / 48;
    pos.left = (lcd.width() - 124 - 2 * pos.width) / 4;
    pos.spacing = lcd.width() - 2 * (pos.left + pos.width);
    pos.top = y - 26 - pos.height / 2;
    const int first = w.stamp ? (w.code + (w.day ? 0 : 5)) % 10 : 2;
    const char pair[] = {char('0' + first), char('0' + (first + 3) % 10), 0};
    static constexpr uint8_t badges[2][7] = {{4, 4, 21, 31, 14, 10, 17}, {0, 10, 31, 31, 14, 4, 0}};
    if (full) {
        lcd.fillScreen(c.bg);
        lcd.fillRect(0, y - 90, lcd.width(), 125, sky);
    }
    figures(lcd, pos, pair, full, ms, 0, badges, sky);
    if (!full) return;
    placeText(lcd, w.stamp ? w.place : state.opts.city[0] ? state.opts.city : "Wetter", y - 112);
    icon(lcd, x, y - 50, w.stamp ? w.code : 2, !w.stamp || w.day, sky);
    if (!w.stamp) {
        center(lcd, y + 42, labels[ws], c.text);
    } else {
        char line[64];
        snprintf(line, sizeof line, "%.1f",
                 state.fahrenheit ? w.temperature * 0.18 + 32 : w.temperature / 10.0);
        const int len = strlen(line);
        const int scale = len > 5 ? 2 : len > 4 ? 3 : 4, width = (len * 6 - 4) * scale + 20;
        board(lcd, x - 62, y - 10, 124, 41, TFT_WHITE);
        int start = x - width / 2;
        for (const char* p = line; *p; p++) {
            if (*p == '.') {
                lcd.fillRect(start, y + 9 + scale * 3, scale, scale, Ink);
                start += 2 * scale;
            } else {
                if (*p == '-')
                    lcd.fillRect(start, y + 9, scale * 4, scale, Ink);
                else
                    for (int i = 0; i < 7; i++)
                        for (int j = 0; j < 5; j++)
                            if (Digits[*p - '0'][i] & (16 >> j))
                                lcd.fillRect(start + j * scale, y + 9 + (i - 3) * scale, scale, scale,
                                             Ink);
                start += 6 * scale;
            }
        }
        lcd.drawRect(start, y - 3, 8, 8, Ink);
        lcd.drawRect(start + 1, y - 2, 6, 6, Ink);
        lcd.setTextColor(Ink);
        lcd.drawString(state.fahrenheit ? "F" : "C", start + 10, y + 6, 2);
        center(lcd, y + 36, description(w.code, w.day), c.text, 4);
        snprintf(line, sizeof line, "Wind %u km/h    Feuchte %u%%", w.wind, w.humidity);
        center(lcd, y + 63, line, c.text);
        tm when;
        civil(time_t(w.stamp), state.opts.utc, when);
        snprintf(line, sizeof line, "Stand %02d.%02d.  %02d:%02d", when.tm_mday, when.tm_mon + 1,
                 when.tm_hour, when.tm_min);
        center(lcd, y + 80, line, c.text);
        if (ws != Fresh) center(lcd, y + 96, labels[ws], c.text);
    }
    center(lcd, y + 111, "Open-Meteo", c.text, 1);
}
} // namespace

// The device greets the owner using their selected cast. Each character
// holds one letter, rendered with the same pose and sign pipeline as the clock.
void welcome(TFT_eSPI& lcd, bool full) {
    static constexpr uint8_t name[3][7] = {
        {15, 16, 16, 16, 16, 16, 15}, {17, 17, 10, 4, 4, 4, 4}, {30, 17, 17, 17, 17, 17, 30}};
    auto pos = signs::Layout(lcd.width(), lcd.height(), 3, false);
    pos.width = lcd.width() == 320 ? 58 : 64;
    pos.height = pos.width * 112 / 48;
    pos.top = (lcd.height() - pos.height) / 2;
    pos.left = (lcd.width() - 3 * pos.width) / 2;
    const auto now = millis();
    static uint32_t first;
    static uint8_t lastPart;
    if (full) first = now;
    full |= lastPart != state.daypart;
    lastPart = state.daypart;
    if (full) {
        scene(lcd, pos, false);
        const Colors c(state.style);
        const int mid = lcd.width() / 2;
        board(lcd, mid - 52, pos.top / 2 - 12, 104, 23, c.accent);
        center(lcd, pos.top / 2 - 9, "C Y D   Studio", TFT_WHITE);
        int y = pos.top + pos.height + pos.top / 2;
        const char* hint = device.network.ssid[0] ? "Tippen   /   Wischen" : "Zum Einrichten  >  QR";
        board(lcd, mid - 80, y - 12, 160, 23, TFT_WHITE);
        center(lcd, y - 9, hint, Ink);
    }
    uint32_t elapsed = now - first;
    figures(lcd, pos, "183", full, now, elapsed < 1200 ? desk::Pomodoro::FinishMs - elapsed : 0, name);
}

void previewCast(TFT_eSPI& lcd, int top, int height) {
    signs::Layout pos(lcd.width(), lcd.height(), 4, false);
    pos.width = std::min(54, height * 48 / 112);
    pos.height = pos.width * 112 / 48;
    pos.left = lcd.width() / 2 - 2 * pos.width;
    pos.top = top + (height - pos.height) / 2;
    for (int y = 0; y < pos.height; ++y)
        lcd.drawFastHLine(0, pos.top + y, lcd.width(),
                          state.style == Coast
                              ? Colors(Coast).bg
                              : signs::background(state.style, (y * 112 + 56) / pos.height));
    figures(lcd, pos, "1238", true, millis());
}

void render(TFT_eSPI& lcd, bool reset) {
    static uint32_t version = 0, lastPaint = 0;
    static time_t previous = 0;
    static DataState lastWeather = Unconfigured;
    const uint32_t ms = millis();
    if (!reset && state.revision == version && ms - lastPaint < 50) return;
    lastPaint = ms;
    const auto now = time(nullptr);
    bool full = reset || version != state.revision || validTime(previous) != validTime(now);
    version = state.revision;
    Mode view = state.timer.celebration ? Timer : active();
    if (view == Spotify) {
        spotifyFace(lcd, full, ms);
    } else if (view == Usb) {
        usbFace(lcd, full, ms);
    } else if (view == Timer || view == Counter) {
        deskFace(lcd, view, full, ms);
    } else if (view == Weather) {
        auto ws = weatherStatus();
        weatherFace(lcd, ws, full || ws != lastWeather, ms);
        lastWeather = ws;
    } else {
        tm t = {};
        if (validTime(now)) civil(now, state.opts.utc, t);
        static int day = -1, period = -1;
        if ((state.date && day != t.tm_yday) || (state.opts.twelve && period != t.tm_hour / 12))
            full = true;
        day = t.tm_yday;
        period = t.tm_hour / 12;
        pixelFace(lcd, t, validTime(now), full, ms);
    }
    previous = now;
}
} // namespace modes
