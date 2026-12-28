#pragma once
#include <stdint.h>
#include "modes.h"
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

// Decide on release, so a drag can never open the menu first. Sample in
// rotated screen coordinates and bridge short resistive-panel dropouts.
enum Event { None, Tap, Hold, Left, Right, Up, Down };
struct Contact {
    uint32_t first = 0, last = 0;
    bool down = false, held = false, moved = false;
    Point start{}, end{};
    Event poll(bool pressed, uint32_t now, Point p = {}) {
        if (!pressed) {
            if (!down || now - last < 55) return None;
            down = false;
            if (held || last - first < 14) return None;
            int dx = end.x - start.x, dy = end.y - start.y;
            int ax = dx < 0 ? -dx : dx, ay = dy < 0 ? -dy : dy;
            if (ax >= 48 && 2 * ax > 3 * ay) return dx < 0 ? Left : Right;
            if (ay >= 48 && 2 * ay > 3 * ax) return dy < 0 ? Up : Down;
            return moved ? None : Tap;
        }
        if (!down) {
            down = true;
            held = moved = false;
            first = now;
            start = p;
        }
        last = now;
        end = p;
        int dx = p.x - start.x, dy = p.y - start.y;
        if (dx * dx + dy * dy > 20 * 20) moved = true;
        if (!held && !moved && now - first >= 2200) {
            held = true;
            return Hold;
        }
        return None;
    }
};

enum Page { Main, Look, Panel, Keypad, Connect, Grid, Schedule };
enum Action {
    Nothing,
    Close,
    Back,
    OpenNetwork,
    Language,
    NewCode,
    SwapAddress,
    Design,
    Display,
    Sleep,
    Dim,
    Bright,
    RotateLeft,
    RotateRight,
    Invert,
    PrevStyle,
    NextStyle,
    PrevPack,
    NextPack,
    Seconds,
    Format,
    Zone,
    Refresh,
    City,
    Units,
    Stamp,
    Currency,
    Slower,
    Faster,
    Pause,
    Prev,
    Cycle,
    Next,
    LessFocus,
    MoreFocus,
    LessRest,
    MoreRest,
    Toggle,
    Reset,
    Cpu,
    Ram,
    Alternate,
    SetFocus,
    SetRest,
    PickMedia,
    Erase,
    Save,
    OpenGrid,
    GridFirst,
    GridLast = GridFirst + modes::ModeCount - 1,
    Cover,
    Date,
    OpenNight,
    EnableNight,
    SaveNight,
    StartEarlier,
    StartLater,
    EndEarlier,
    EndLater,
    DimNight,
    BrightNight,
    Key0,
    Key9 = Key0 + 9
};
struct NumericInput {
    Action field = City;
    char digits[6] = {};
    unsigned length = 0;
    void start(Action what) {
        field = what;
        length = 0;
        digits[0] = 0;
    }
    void enter(Action key) {
        unsigned limit = field == City ? 5 : field == PickMedia ? 4 : 2;
        if (key == Erase) {
            if (length) --length;
        } else if (key >= Key0 && key <= Key9 && length < limit) {
            digits[length++] = char('0' + key - Key0);
        }
        digits[length] = 0;
    }
    bool valid(unsigned items) const {
        if (field == City) return length == 5;
        unsigned value = 0;
        for (unsigned i = 0; i < length; ++i)
            value = value * 10 + digits[i] - '0';
        return value > 0 && value <= (field == PickMedia ? items : 99);
    }
};
struct Layout {
    int w, h, top, step;
    modes::Mode mode;
    Page page;
    Layout(int w, int h, modes::Mode mode, Page page = Main)
        : w(w), h(h), top(h == 240 ? 42 : 52), step((h - top) / 4), mode(mode), page(page) {}
    int edge(int i, int n) const { return 6 + (w - 12) * i / n; }
    int y(int row) const { return top + row * step; }
    int columns() const { return w == 320 ? 4 : 2; }
    int rowSize(int row) const {
        int left = modes::ModeCount - row * columns();
        return left < columns() ? left : columns();
    }
    int tileHeight() const { return (h - top) / ((modes::ModeCount + columns() - 1) / columns()); }
    Action hit(Point p) const {
        if (p.y < top) {
            if (p.x >= w - 48) return Close;
            if (p.x < 48) return page == Main ? OpenNetwork : Back;
            return page == Main ? OpenGrid : Nothing;
        }
        if (page == Grid) {
            int row = (p.y - top) / tileHeight(), count = rowSize(row);
            if (count <= 0) return Nothing;
            int col = bound((p.x - 6) * count / (w - 12), 0, count - 1);
            return Action(GridFirst + row * columns() + col);
        }
        int row = (p.y - top) / step;
        if (row >= 4) return Nothing;
        int col = bound((p.x - 6) * 3 / (w - 12), 0, 2);
        auto adjust = [&](Action minus, Action plus) {
            return p.x < 56 ? minus : p.x >= w - 56 ? plus : Nothing;
        };
        if (page == Connect) return row != 3 ? Nothing : p.x < w / 2 ? SwapAddress : NewCode;
        if (page == Keypad) {
            if (row == 3) return col == 0 ? Erase : col == 1 ? Key0 : Save;
            return Action(Key0 + 1 + row * 3 + col);
        }
        if (page == Look) {
            if (row == 2) return adjust(PrevStyle, NextStyle);
            return row == 3 ? adjust(PrevPack, NextPack) : Nothing;
        }
        if (page == Schedule) {
            if (row == 0) return p.x < w / 2 ? EnableNight : SaveNight;
            if (row == 1) return adjust(StartEarlier, StartLater);
            if (row == 2) return adjust(EndEarlier, EndLater);
            return adjust(DimNight, BrightNight);
        }
        if (page == Panel) {
            if (row == 0) return adjust(Dim, Bright);
            if (row == 1) return adjust(RotateLeft, RotateRight);
            if (row == 2) return p.x < w / 2 ? Invert : OpenNight;
            return p.x < w / 2 ? OpenNetwork : Language;
        }
        if (row == 3) return col == 0 ? Design : col == 1 ? Display : Sleep;
        switch (mode) {
        case modes::Timer:
            if (!row) return p.x < w / 2 ? Toggle : Reset;
            if (p.x >= 56 && p.x < w - 56) return row == 1 ? SetFocus : SetRest;
            return row == 1 ? adjust(LessFocus, MoreFocus) : adjust(LessRest, MoreRest);
        case modes::Media:
            if (!row) return col == 0 ? Prev : col == 1 ? Pause : Next;
            return row == 1 ? adjust(Slower, Faster) : p.x < w / 2 ? Cycle : PickMedia;
        case modes::Pixel:
            return row == 0 ? Format : row == 1 ? Zone : p.x < w / 2 ? Seconds : Date;
        case modes::Weather:
            return row == 0 ? Refresh : row == 1 ? City : Units;
        case modes::Counter:
            return row == 0 ? Refresh : row == 1 ? Stamp : Currency;
        case modes::Spotify:
            return row == 0 ? Cover : Nothing;
        case modes::Usb:
            return row == 0 ? Cpu : row == 1 ? Ram : Alternate;
        }
        return Nothing;
    }
};
struct Transport {
    int width, top, height;
    Transport(int w, int h)
        : width((w - 32) / 3), top(h - (h == 240 ? 48 : 64)), height(h == 240 ? 38 : 46) {}
    int left(int i) const { return 10 + i * (width + 6); }
    int hit(Point p) const {
        if (p.y >= top && p.y < top + height)
            for (int i = 0; i < 3; ++i)
                if (p.x >= left(i) && p.x < left(i) + width) return 1 << i;
        return 0;
    }
};
inline bool timerAction(Point p, int w, int h) {
    int center = h - (h == 240 ? 18 : 49);
    return p.x >= 12 && p.x < w - 12 && p.y >= center - 18 && p.y < center + 18;
}
// Draw and hit-test the same full-screen Pomodoro action, including the
// short celebration overlay shown when another face is active.
struct FinishButton {
    int left, top, w, h;
    FinishButton(int width, int height) : left(14), top(height - 45), w(width - 28), h(38) {}
    bool hit(Point p) const { return p.x >= left && p.x < left + w && p.y >= top && p.y < top + h; }
};
#ifdef CYD_FACE_TEST
void preview(TFT_eSPI& lcd, Page show = Main);
#endif
void init();
bool tick(TFT_eSPI& lcd); // called under device.mutex, true while menu owns LCD
} // namespace touch
