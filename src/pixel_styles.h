#pragma once
#include "modes.h"
#include "media.h"

// The same indexed atlas and fixed digit mapping are used in web/faces.js.
// Animation is independent of slot and wall clock. Equal digits stay in sync.
namespace signs {
constexpr uint16_t Grass = 0xaf34, Night = 0x18e9, Pink = 0xff18, Silver = 0xa514;
struct Layout {
    int width, height, top, gap, left;
    Layout(int w, int h)
        : width(w == 320 ? 72 : 54), height(width * 112 / 48), top((h - height) / 2),
          gap(w == 320 ? 16 : 12), left((w - 4 * width - gap) / 2) {}
    int x(int i) const { return left + i * width + (i >= 2 ? gap : 0); }
};

inline uint16_t background(modes::PixelStyle style, int y) {
    if (style == modes::Classic) return Grass;
    if (style == modes::NightSky) return Night;
    if (style == modes::Sakura) return Pink;
    if (y < 13 || y >= 76) return Silver;
    if (y == 13) return 0x065f;
    return (uint16_t)((28 - (y - 14) * 6 / 62) << 5) | (31 - (y - 14) * 6 / 62);
}
inline const uint8_t* tile(int digit, bool blue) {
    constexpr uint8_t blues[] = {0, 10, 2, 3, 11, 5, 6, 12, 13, 9};
    int id = blue ? blues[digit] : digit;
    return modes::SignTiles + media::dword(modes::SignTiles + 4 * id);
}
enum Pose { Blink = 1, Raise = 2, Twitch = 4 };
inline unsigned pose(int digit, uint32_t ms) {
    unsigned tick = ms / 100 + 7 * digit;
    unsigned breath = tick % 31;
    return (tick % (22 + digit) < 2 ? Blink : 0) | (breath >= 15 && breath < 26 ? Raise : 0) |
           ((digit == 1 || digit == 6 || digit == 7) && tick % 17 < 5 ? Twitch : 0);
}
inline uint16_t pixel(const uint8_t* sprite, const uint8_t* glyph, int x, int row, int digit,
                      unsigned phase, bool blue, uint16_t bg) {
    // Lift head and shoulders by a single source pixel. Feet stay grounded.
    int y = row + ((phase & Raise) && row < 38 && row < sprite[1] - 14);
    if ((phase & Twitch) && (digit == 1 || digit == 6) && x < 12 && y >= 64 && y < 96)
        y += (12 - x) / 3;
    if ((phase & Twitch) && digit == 7 && y >= 10 && y < 30) x -= y < 23;
    const int dx = x - sprite[0], dy = y - sprite[1];
    if (dx >= -9 && dx <= 9 && dy >= -10 && dy <= 10) {
        bool ink = glyph ? dx >= -7 && dx <= 7 && dy >= -9 && dy < 9 &&
                               (glyph[(dy + 9) * 7 / 18] & (16 >> ((dx + 7) / 3)))
                         : dx >= -5 && dx <= 5 && dy >= -1 && dy <= 1;
        return ink ? 0 : 0xffff;
    }
    const auto* line = sprite + 258 + y * 3;
    const auto* run = sprite + media::word(line);
    int column = x - line[2];
    if (column < 0 || column >= run[0]) return bg;
    uint8_t index = run[1 + column];
    if ((phase & Blink) && index >= 64) return index >= 128 ? 0x3929 : 0xff1a;
    return index ? media::word(sprite + 2 + (blue ? 128 : 0) + 2 * (index & 63)) : bg;
}
} // namespace signs
