#pragma once
#include "pixel_styles.h"

// The final sprite offset also marks the start of the shared harbour scene.
namespace harbor {
inline const uint8_t* data() {
    return modes::SignTiles + media::dword(modes::SignTiles + media::dword(modes::SignTiles) - 4);
}
inline uint16_t color(unsigned phase, unsigned index) {
    const auto* p = data() + phase * 32 + index * 2;
    return p[0] | (p[1] << 8);
}
// Stream one scanline at a time, keeping RAM usage under 1 KiB.
template <typename Draw> void paint(unsigned phase, int width, int height, Draw draw) {
    uint16_t line[320];
    const uint8_t* p = data() + 128;
    constexpr int scale = 2;
    const int clip = (320 - width) / 2;
    for (int row = 0; row < 54; row++) {
        bool show = row >= 36 || (row / 18 == (phase == 3));
        for (int x = 0; x < 320;) {
            uint8_t run = *p++;
            int end = x + 2 * (1 + (run >> 4));
            if (!show) {
                x = end;
                continue;
            }
            const uint16_t value = color(phase, run & 15);
            while (x < end)
                line[x++] = value;
        }
        if (!show) continue;
        int y = row >= 36 ? height + (row - 54) * scale : row % 18 * scale;
        for (int i = 0; i < scale; i++)
            draw(y + i, line + clip);
    }
}
} // namespace harbor
