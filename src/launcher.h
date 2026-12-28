#pragma once
#include "theme.h"
#include "touch.h"

namespace touch {
// Small, hand-pixelled badges. The same order is used when swiping.
inline void badge(TFT_eSPI& lcd, int cx, int cy, int id) {
    using namespace theme;
    constexpr uint16_t Water = 0x5d9f, Reef = 0x3555, Pink = 0xfaaa, Leaf = 0x36ee;
    const int scale = lcd.width() == 320 ? 3 : 2;
    auto r = [&](int x, int y, int w, int h, uint16_t color) {
        lcd.fillRect(cx + x * scale, cy + y * scale, w * scale, h * scale, color);
    };
    auto disc = [&](int x, int y, int radius, uint16_t color) {
        for (int i = -radius; i < radius; ++i) {
            int d = abs(2 * i + 1);
            int inset = d > 2 * radius - 2 ? 2 : d > 2 * radius - 4 ? 1 : 0;
            r(x - radius + inset, y + i, 2 * (radius - inset), 1, color);
        }
    };
    switch (id) {
    case 0:
        disc(0, 0, 6, Ink);
        disc(0, 0, 5, Water);
        disc(0, 0, 4, TFT_WHITE);
        r(-1, -3, 1, 4, Ink);
        r(-1, 0, 4, 1, Ink);
        r(-1, 0, 1, 1, Pink);
        break;
    case 1:
        disc(2, -2, 5, Ink);
        disc(2, -2, 4, Gold);
        for (int i = 0; i < 2; ++i) {
            auto c = i ? TFT_WHITE : Ink;
            r(-7 + i, 0 + i, 12 - 2 * i, 5 - 2 * i, c);
            r(-5 + i, -2 + i, 8 - 2 * i, 4, c);
            r(-3 + i, -3 + i, 5 - 2 * i, 3, c);
        }
        r(-6, 3, 10, 1, Water);
        break;
    case 2:
        disc(0, 1, 6, Ink);
        disc(0, 1, 5, Pink);
        r(-4, -5, 8, 2, Ink);
        r(-1, -7, 2, 3, Ink);
        r(-3, -5, 6, 1, Leaf);
        r(0, -6, 1, 1, Leaf);
        r(-4, 1, 8, 2, TFT_WHITE);
        r(0, 0, 1, 3, Ink);
        r(-3, -2, 1, 2, TFT_WHITE);
        break;
    case 3:
        for (int j = 0; j < 3; ++j) {
            r(-6 + 4 * j, -3 * j, 4, 6 + 3 * j, Ink);
            r(-5 + 4 * j, 1 - 3 * j, 2, 4 + 3 * j, j == 0 ? Pink : j == 1 ? Gold : Leaf);
        }
        r(-5, -5, 1, 3, Reef);
        r(-6, -4, 3, 1, Reef);
        break;
    case 4:
        r(-7, -6, 14, 10, Ink);
        r(-6, -5, 12, 7, Reef);
        r(-2, 4, 4, 1, Ink);
        r(-4, 5, 8, 1, Ink);
        r(-4, -3, 2, 2, Leaf);
        r(2, -3, 2, 2, Leaf);
        r(-2, 0, 4, 1, TFT_WHITE);
        break;
    case 5:
        for (int i = 0; i < 2; ++i) {
            auto color = i ? Leaf : Ink;
            r(-4 + i, -6 + i, 10 - 2 * i, 4 - 2 * i, color);
            for (int j = 0; j < 2; ++j) {
                r(-4 + j * 7 + i, -5 + i, 3 - 2 * i, 10 - 2 * i, color);
                r(-7 + j * 7 + i, 2 + i, 6 - 2 * i, 5 - 2 * i, color);
            }
        }
        break;
    default:
        r(-7, -6, 14, 12, Ink);
        r(-6, -5, 12, 10, TFT_WHITE);
        r(-5, -4, 10, 7, Water);
        r(2, -3, 2, 2, Gold);
        for (int j = 0; j < 4; ++j)
            r(-5 + j, 2 - j, 7 - j * 2, j + 1, Reef);
        for (int j = 0; j < 3; ++j)
            r(-1 + j, 2 - j, 6 - j * 2, j + 1, Leaf);
    }
}
inline void launcher(TFT_eSPI& lcd, const Layout& l, const theme::Colors& c) {
    static const char* const names[] = {"Pixeluhr", "Wetter",  "Pomodoro", "Counter",
                                        "USB",      "Spotify", "Medien"};
    int cols = l.columns(), step = l.tileHeight();
    for (int i = 0; i < modes::ModeCount; ++i) {
        int col = i % cols, count = l.rowSize(i / cols);
        int x = l.edge(col, count) + 2, y = l.top + i / cols * step,
            w = l.edge(col + 1, count) - l.edge(col, count) - 6, h = step - 8;
        bool active = l.mode == modes::Order[i];
        theme::board(lcd, x, y, w, h, active ? c.accent : TFT_WHITE);
        badge(lcd, x + w / 2, y + (h - 18) / 2, i);
        lcd.setTextColor(active ? TFT_WHITE : theme::Ink);
        lcd.drawCentreString(names[i], x + w / 2, y + h - 24, 2);
        if (active) theme::star(lcd, x + w - 12, y + 11, theme::Gold);
    }
}
} // namespace touch
