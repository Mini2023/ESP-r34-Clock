#pragma once
#include <stdint.h>
class TFT_eSPI;

namespace touch {
struct Point {
    int x, y;
};
inline int bound(int n, int low, int high) {
    return n < low ? low : n > high ? high : n;
}
inline int adjustLight(int n, bool up) {
    // At bedside levels, a five-point jump can be very noticeable.
    if (up) return bound(n < 10 ? n + 1 : (n / 5 + 1) * 5, 1, 100);
    return bound(n <= 10 ? n - 1 : ((n - 1) / 5) * 5, 1, 100);
}
struct Calibration {
    // Measured positions at 10% and 90% of the landscape axes.
    int x0 = 550, x1 = 3350, y0 = 596, y1 = 3444;
    bool valid() const {
        return (x0 - x1 > 1600 || x1 - x0 > 1600) && (y0 - y1 > 1600 || y1 - y0 > 1600) &&
               unsigned(x0) < 4096 && unsigned(x1) < 4096 && unsigned(y0) < 4096 && unsigned(y1) < 4096;
    }
    Point screen(Point raw, int rotation) const {
        int x = bound(32 + (raw.x - x0) * 256 / (x1 - x0), 0, 319);
        int y = bound(24 + (raw.y - y0) * 192 / (y1 - y0), 0, 239);
        switch (rotation) {
        case 1:
            return {y, 319 - x};
        case 2:
            return {319 - x, 239 - y};
        case 3:
            return {239 - y, x};
        default:
            return {x, y};
        }
    }
};

// A tap is one action. A finger held on the display while the menu opens
// cannot also press a control. Ignore brief dropouts from a resistive panel.
enum Event { None, Press, Hold };
struct Contact {
    uint32_t first = 0, last = 0;
    bool down = false, fired = false, held = false;
    Event poll(bool pressed, uint32_t now) {
        if (!pressed) {
            if (down && now - last >= 55) down = fired = held = false;
            return None;
        }
        if (!down) {
            down = true;
            first = now;
        }
        last = now;
        if (!fired && now - first >= 14) {
            fired = true;
            return Press;
        }
        if (!held && now - first >= 2200) {
            held = true;
            return Hold;
        }
        return None;
    }
};

enum Action {
    Nothing,
    Close,
    Clock,
    Weather,
    Media,
    Green,
    Blue,
    Night,
    Sakura,
    Dim,
    Bright,
    Slower,
    Faster,
    Seconds,
    Pause,
    Sleep
};
struct Layout {
    int w, h, top, step;
    Layout(int w, int h) : w(w), h(h), top(h == 240 ? 41 : 55), step(h == 240 ? 39 : 52) {}
    int edge(int i, int n) const { return 6 + (w - 12) * i / n; }
    Action hit(Point p) const {
        if (p.y < top) return p.x >= w - 50 ? Close : Nothing;
        int row = (p.y - top) / step;
        int count = row == 1 ? 4 : 3;
        int col = bound((p.x - 6) * count / (w - 12), 0, count - 1);
        switch (row) {
        case 0:
            return Action(Clock + col);
        case 1:
            return Action(Green + col);
        case 2:
            return p.x < 56 ? Dim : p.x >= w - 56 ? Bright : Nothing;
        case 3:
            return p.x < 56 ? Slower : p.x >= w - 56 ? Faster : Nothing;
        case 4:
            return Action(Seconds + col);
        default:
            return Nothing;
        }
    }
};
#ifdef CYD_FACE_TEST
void preview(TFT_eSPI& lcd);
#endif
void init();
bool tick(TFT_eSPI& lcd); // called under device.mutex, true while menu owns LCD
} // namespace touch
