#pragma once
#include "modes.h"
#include "media.h"
#ifdef ARDUINO_ARCH_ESP32
#include <esp32/rom/miniz.h>
#else
#include <zlib.h>
#endif

// The same indexed atlas and fixed digit mapping are used in web/faces.js.
// Animation is independent of slot and wall clock. Equal digits stay in sync.
namespace signs {
constexpr uint16_t Grass = 0xaf34, Night = 0x18e9, Pink = 0xff18, Silver = 0xa514;
struct Layout {
    int width, height, top, gap, left, spacing = 0, split = 2;
    Layout(int w, int h, int count = 4, bool colon = true) {
        gap = colon ? (w == 320 ? 16 : 12) : 0;
        width = (w - (w == 320 ? 16 : 12) - gap) / count;
        if (width > 72) width = 72;
        height = width * 112 / 48;
        top = (h - height) / 2;
        left = (w - count * width - gap) / 2;
    }
    // Centre each reading in its own half, including mixed widths such as 07 and 100.
    void pair(int w, int h, int first, int second) {
        split = first;
        width = (w / 2 - 12) / (first > second ? first : second);
        if (width > 72) width = 72;
        height = width * 112 / 48;
        top = (h - height) / 2;
        left = (w / 2 - first * width) / 2;
        gap = w / 2 + (w / 2 - second * width) / 2 - left - first * width;
    }
    int x(int i) const { return left + i * (width + spacing) + (i >= split ? gap : 0); }
};

inline uint16_t background(modes::PixelStyle style, int y) {
    if (style == modes::White) return 0xffff;
    if (style == modes::Classic) return Grass;
    if (style == modes::NightSky) return Night;
    if (style == modes::Sakura) return Pink;
    if (style == modes::Aurora) return 0x116c;
    if (style == modes::Clouds) return 0xb71f;
    if (y < 13 || y >= 76) return Silver;
    if (y == 13) return 0x065f;
    return (uint16_t)((28 - (y - 14) * 6 / 62) << 5) | (31 - (y - 14) * 6 / 62);
}
inline int tileId(int digit, modes::Cast pack) {
    constexpr uint8_t blues[] = {0, 10, 2, 3, 11, 5, 6, 12, 13, 9};
    return pack == modes::Pearl    ? 34 + digit
           : pack == modes::Guild  ? 14 + digit
           : pack == modes::Campus ? 24 + digit
           : pack == modes::Azure  ? blues[digit]
                                   : digit;
}
// Only the display task uses this buffer. A tile is valid until the next call.
// Keep the inflater out of the small Arduino loop stack.
inline const uint8_t* tile(int digit, modes::Cast pack) {
    static uint8_t pixels[258 + 48 * 112];
    static int loaded = -1;
    int id = tileId(digit, pack);
    if (loaded == id) return pixels;
    loaded = -1;
    auto bytes = modes::SignTiles;
    size_t start = media::dword(bytes + 4 * id), end = media::dword(bytes + 4 * id + 4);
    if (end <= start || end > modes::SignBytes) return nullptr;
    // A nonzero first byte is a full zlib stream. Variants reference one
    // earlier stream and patch it in place, keeping a single sprite buffer.
    const uint8_t* patch = nullptr;
    auto limit = bytes + end;
    if (bytes[start] == 0) {
        if (end - start < 131) return nullptr;
        patch = bytes + start;
        int base = patch[1];
        if (base >= id) return nullptr;
        start = media::dword(bytes + 4 * base);
        end = media::dword(bytes + 4 * base + 4);
        if (end <= start || end > modes::SignBytes || !bytes[start]) return nullptr;
    }
    auto data = bytes + start;
#ifdef ARDUINO_ARCH_ESP32
    static tinfl_decompressor inflater;
    size_t size = sizeof pixels, length = end - start;
    tinfl_init(&inflater);
    if (tinfl_decompress(&inflater, data, &length, pixels, pixels, &size,
                         TINFL_FLAG_PARSE_ZLIB_HEADER | TINFL_FLAG_USING_NON_WRAPPING_OUTPUT_BUF) !=
            TINFL_STATUS_DONE ||
        size != sizeof pixels)
        return nullptr;
#else
    uLongf size = sizeof pixels;
    if (uncompress(pixels, &size, data, end - start) != Z_OK || size != sizeof pixels) return nullptr;
#endif
    if (patch) {
        auto rows = pixels + 258;
        if (patch[2]) {
            pixels[0] = 47 - pixels[0];
            for (int y = 0; y < 112; ++y)
                for (int x = 0; x < 24; ++x) {
                    auto& left = rows[48 * y + x];
                    auto& right = rows[48 * y + 47 - x];
                    auto swap = left;
                    left = right;
                    right = swap;
                }
        }
        memcpy(pixels + 2, patch + 3, 128);
        memcpy(pixels + 130, patch + 3, 128);
        patch += 131;
        while (patch < limit) {
            if (limit - patch < 3) return nullptr;
            unsigned offset = media::word(patch), n = patch[2];
            patch += 3;
            if (offset + n > 48 * 112 || limit - patch < n) return nullptr;
            memcpy(rows + offset, patch, n);
            patch += n;
        }
    }
    loaded = id;
    return pixels;
}
enum Pose { Blink = 1, Raise = 2, Twitch = 4 };
inline unsigned pose(int digit, uint32_t ms) {
    unsigned tick = ms / 100 + 7 * digit;
    unsigned breath = tick % 31;
    return (tick % (22 + digit) < 2 ? Blink : 0) | (breath >= 15 && breath < 26 ? Raise : 0) |
           ((digit == 1 || digit == 6 || digit == 7) && tick % 17 < 5 ? Twitch : 0);
}
inline uint16_t pixel(const uint8_t* sprite, const uint8_t* glyph, int x, int row, int digit,
                      unsigned phase, modes::Cast pack, uint16_t bg) {
    // Lift head and shoulders by a single source pixel. Feet stay grounded.
    int y = row + ((phase & Raise) && row < 38 && row < sprite[1] - 14);
    if (pack < modes::Guild && (phase & Twitch) && (digit == 1 || digit == 6) && x < 12 && y >= 64 &&
        y < 96)
        y += (12 - x) / 3;
    if (pack < modes::Guild && (phase & Twitch) && digit == 7 && y >= 10 && y < 30) x -= y < 23;
    const int dx = x - sprite[0], dy = y - sprite[1];
    if (dx >= -9 && dx <= 9 && dy >= -10 && dy <= 10) {
        bool ink = glyph ? dx >= -7 && dx <= 7 && dy >= -9 && dy < 9 &&
                               (glyph[(dy + 9) * 7 / 18] & (16 >> ((dx + 7) / 3)))
                         : dx >= -5 && dx <= 5 && dy >= -1 && dy <= 1;
        return ink ? 0 : 0xffff;
    }
    if (unsigned(x) >= 48) return bg;
    uint8_t index = sprite[258 + y * 48 + x];
    if ((phase & Blink) && index >= 64)
        return index >= 128 ? 0x3929 : pack >= modes::Guild ? 0xfef8 : 0xff1a;
    return index ? media::word(sprite + 2 + (pack == modes::Azure ? 128 : 0) + 2 * (index & 63)) : bg;
}
} // namespace signs
