#include "../src/pixel_styles.h"
#include "actors.h"
#include <cassert>
#include <cstdio>
#include <set>
#include <vector>

int main() {
    for (int w : {320, 240}) {
        int h = 560 - w;
        signs::Layout pos(w, h);
        assert(pos.top > 0 && pos.top + pos.height < h);
        assert(pos.x(0) >= 0 && pos.x(3) + pos.width <= w && pos.width <= 72);
        assert(pos.x(1) + pos.width <= w / 2 - 3 && pos.x(2) >= w / 2 + 3);
    }
    for (bool blue : {false, true}) {
        std::set<const uint8_t*> actors;
        for (int frame = 0; frame < 2; frame++) {
            std::vector<uint8_t> rgb(480 * 112 * 3);
            for (int d = 0; d < 10; d++) {
                auto tile = signs::tile(d, blue);
                assert(tile >= modes::SignTiles && tile + 594 < modes::SignTiles + modes::SignBytes);
                actors.insert(tile);
                int ink = 0, diff = 0;
                for (int y = 0; y < 112; y++)
                    for (int x = 0; x < 48; x++) {
                        auto bg = signs::background(blue ? modes::Blue : modes::Classic, y);
                        auto color = signs::pixel(tile, Digits[d], x, y, d, frame ? 7 : 0, blue, bg);
                        auto normal = signs::pixel(tile, Digits[d], x, y, d, 0, blue, bg);
                        if (color != normal) diff++;
                        if (x >= tile[0] - 9 && x <= tile[0] + 9 && y >= tile[1] - 10 &&
                            y <= tile[1] + 10) {
                            assert(color == 0 || color == 65535);
                            ink += color == 0;
                        }
                        int off = 3 * (480 * y + 48 * d + x);
                        rgb[off] = (color >> 11) * 255 / 31;
                        rgb[off + 1] = ((color >> 5) & 63) * 255 / 63;
                        rgb[off + 2] = (color & 31) * 255 / 31;
                    }
                assert(ink > 55 && (!frame || diff > 35));
            }
            assert(actors.size() == 10);
            fwrite(rgb.data(), 1, rgb.size(), stdout);
        }
    }
    fprintf(stderr,
            "PASS all 10 digits, unique sprites, animation, both palettes, portrait/landscape\n");
}
