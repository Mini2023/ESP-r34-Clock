#include "../src/touch.h"
#include <cassert>
#include <cstdio>
using namespace touch;
int main() {
    Calibration cal;
    for (int rot = 0; rot < 4; rot++) {
        Layout l(rot % 2 ? 240 : 320, rot % 2 ? 320 : 240);
        Point p = cal.screen({550, 596}, rot);
        assert(p.x == (rot < 2 ? l.w / 10 : l.w - 1 - l.w / 10));
        assert(p.y == (rot == 0 || rot == 3 ? l.h / 10 : l.h - 1 - l.h / 10));
        assert(l.hit({l.w - 17, 20}) == Close);
        for (int row = 0; row < 5; row++) {
            int n = row == 1 ? 4 : 3;
            Action acts[][4] = {{Clock, Weather, Media},
                                {Green, Blue, Night, Sakura},
                                {Dim, Nothing, Bright},
                                {Slower, Nothing, Faster},
                                {Seconds, Pause, Sleep}};
            for (int col = 0; col < n; col++) {
                int x = (l.edge(col, n) + l.edge(col + 1, n)) / 2;
                if (row == 2 || row == 3) x = col == 0 ? 28 : col == 2 ? l.w - 28 : x;
                assert(l.hit({x, l.top + row * l.step + l.step / 2}) == acts[row][col]);
            }
        }
    }
    for (int i = 1; i <= 100; i++) {
        int n = adjustLight(i, true), m = adjustLight(i, false);
        assert(n <= 100 && m >= 1 && (i == 100 || n > i) && (i == 1 || m < i));
        assert(i >= 10 || n == i + 1);
    }
    Contact c;
    assert(c.poll(true, 1) == None && c.poll(true, 16) == Press);
    assert(c.poll(false, 38) == None && c.poll(true, 70) == None);
    assert(c.poll(true, 2230) == Hold && c.poll(true, 3200) == None);
    assert(c.poll(false, 3300) == None && c.poll(true, 3400) == None && c.poll(true, 3420) == Press);
    puts("PASS touch geometry, pressure bounce, long press, one action per contact");
}
