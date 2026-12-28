#include "../src/rhythm.h"
#include "../src/harbor.h"
#include "actors.h"
#include <cassert>
#include <cstdlib>
#include <cstdio>
#include <initializer_list>
using namespace rhythm;
int main() {
    Schedule n;
    assert(n.valid() && !n.active(88));
    assert(n.parse("1,88,28,4"));
    for (auto invalid : {"", "1,88,88,4", "1,96,0,9", "1,0,97,5", "1,22,32,31", "2,1,2,4", "1,0,8,0",
                         "1,0,1,-1", "1,4,8,9x", "1,4,8,1,0", "1,,0,1"}) {
        assert(!n.parse(invalid) && n.enabled == 1 && n.level == 4 && n.start == 88 && n.end == 28);
    }
    assert(n.target(80, 87) == 80 && n.target(80, 88) == 4 && n.target(80, 0) == 4);
    assert(n.target(80, 27) == 4 && n.target(80, 28) == 80 && n.target(1, 93) == 1);
    assert(n.target(80, -1) == 80 && slot(0, false) == -1);
    for (int start = 0; start < 96; start++)
        for (int end = 0; end < 96; end++) {
            n.start = start;
            n.end = end;
            if (start == end) {
                assert(!n.valid());
                continue;
            }
            for (int i = 0; i < 96; i++)
                assert(n.active(i) == ((i + 96 - start) % 96 < (end + 96 - start) % 96));
        }
    setenv("TZ", modes::Berlin, 1);
    tzset();
    assert(slot(1711846799, false) == 7 && slot(1711846800, false) == 12);
    assert(slot(1729990799, false) == 11 && slot(1729990800, false) == 8);
    assert(slot(1729990800, true) == 4);
    assert(phase(23) == 3 && phase(24) == 0 && phase(36) == 1 && phase(68) == 2 && phase(84) == 3);
    Fade f;
    f.last = UINT32_MAX - 10;
    assert(f.step(250, 1) && f.duty == 1);
    assert(f.step(250, 5000) && f.duty == 250);
    assert(f.step(10, 5120) && f.duty == 240);
    assert(f.step(10, 9000) && f.duty == 10);
    assert(f.step(0, 9001) && f.duty == 0);
    for (int w : {240, 320})
        for (int day = 0; day < 4; day++) {
            int h = 560 - w, rows = 0;
            harbor::paint(day, w, h, [&](int y, uint16_t* line) {
                assert(y >= 0 && y < h);
                for (int i = 0; i < w; i++)
                    assert(line[i] != 0);
                rows++;
            });
            assert(rows == 72);
        }
    puts("PASS daily schedule, all intervals, timezone/DST, fade, harbour in both orientations");
}
