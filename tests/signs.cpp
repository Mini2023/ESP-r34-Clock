#include "../src/pixel_styles.h"
#include "actors.h"
#include <cassert>
#include <cstdio>
#include <set>
#include <vector>

int main() {
    for (int w : {320, 240}) {
        int h = 560 - w;
        for (int digits = 1; digits <= 10; digits++) {
            signs::Layout row(w, h, digits, false);
            assert(row.width <= 72 && row.top >= 36 && row.left >= 0 &&
                   row.x(digits - 1) + row.width <= w);
            for (int i = 1; i < digits; i++)
                assert(row.x(i - 1) + row.width == row.x(i));
        }
        for (int cpu : {2, 3})
            for (int gpu : {2, 3}) {
                signs::Layout pair(w, h, cpu, false);
                pair.pair(w, h, cpu, gpu);
                assert(pair.width <= 72 && pair.top >= 36 && pair.left >= 0);
                assert(pair.x(cpu - 1) + pair.width <= w / 2 - 5 && pair.x(cpu) >= w / 2 + 5);
                assert(pair.x(cpu + gpu - 1) + pair.width <= w);
            }
        signs::Layout pos(w, h);
        assert(pos.top > 0 && pos.top + pos.height < h);
        assert(pos.x(0) >= 0 && pos.x(3) + pos.width <= w && pos.width <= 72);
        assert(pos.x(1) + pos.width <= w / 2 - 3 && pos.x(2) >= w / 2 + 3);
    }
    assert(modes::resolved(modes::Auto, modes::White) == modes::Pearl);
    assert(modes::resolved(modes::Original, modes::White) == modes::Original);
    assert(signs::background(modes::White, 46) == 65535);
    for (auto style : {modes::Classic, modes::Blue, modes::Aurora, modes::Clouds, modes::White}) {
        const auto pack = modes::resolved(modes::Auto, style);
        assert(pack != modes::Auto);
        std::set<int> actors, heights;
        for (int frame = 0; frame < 2; frame++) {
            std::vector<uint8_t> rgb(480 * 112 * 3);
            for (int d = 0; d < 10; d++) {
                auto tile = signs::tile(d, pack);
                assert(tile && tile[0] < 48 && tile[1] < 112);
                heights.insert(tile[1]);
                actors.insert(signs::tileId(d, pack));
                int ink = 0, diff = 0;
                for (int y = 0; y < 112; y++)
                    for (int x = 0; x < 48; x++) {
                        auto bg = signs::background(style, y);
                        auto color = signs::pixel(tile, Digits[d], x, y, d, frame ? 7 : 0, pack, bg);
                        auto normal = signs::pixel(tile, Digits[d], x, y, d, 0, pack, bg);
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
            if (pack >= modes::Guild)
                assert(heights.size() >= 6 && *heights.begin() <= 15 && *heights.rbegin() >= 94);
            fwrite(rgb.data(), 1, rgb.size(), stdout);
        }
    }
    fprintf(stderr, "PASS all 10 digits, unique sprites, animation, five casts, portrait/landscape\n");
}
