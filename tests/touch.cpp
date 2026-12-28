#include "../src/touch.h"
#include <cassert>
#include <initializer_list>
#include <cstdio>
#include <cstring>
using namespace touch;
int main() {
    NumericInput entry;
    auto type = [&](const char* text) {
        for (auto p = text; *p; ++p)
            entry.enter(Action(Key0 + *p - '0'));
    };
    entry.start(City);
    type("01067");
    assert(entry.valid(0) && !strcmp(entry.digits, "01067"));
    entry.enter(Erase);
    assert(!entry.valid(0));
    for (auto field : {SetFocus, SetRest}) {
        entry.start(field);
        type("00");
        assert(!entry.valid(1000));
        entry.enter(Erase);
        entry.enter(Erase);
        entry.enter(Erase);
        type("997");
        assert(entry.valid(0) && !strcmp(entry.digits, "99"));
    }
    entry.start(PickMedia);
    type("1000");
    assert(!entry.valid(999) && entry.valid(1000));
    Calibration cal;
    for (int rot = 0; rot < 4; rot++) {
        for (auto mode : modes::Order) {
            Layout l(rot % 2 ? 240 : 320, rot % 2 ? 320 : 240, mode);
            Point p = cal.screen({550, 596}, rot);
            assert(p.x == (rot < 2 ? l.w / 10 : l.w - 1 - l.w / 10));
            assert(p.y == (rot == 0 || rot == 3 ? l.h / 10 : l.h - 1 - l.h / 10));
            assert(l.hit({l.w - 17, 20}) == Close);
            auto row = [&](int r, Action left, Action middle, Action right) {
                int y = l.y(r) + l.step / 2;
                assert(y < l.h);
                assert(l.hit({28, y}) == left);
                assert(l.hit({l.w / 2, y}) == middle);
                assert(l.hit({l.w - 28, y}) == right);
            };
            auto wide = [&](int r, Action a) { row(r, a, a, a); };
            row(3, Design, Display, Sleep);
            switch (mode) {
            case modes::Timer:
                row(0, Toggle, Reset, Reset);
                row(1, LessFocus, SetFocus, MoreFocus);
                row(2, LessRest, SetRest, MoreRest);
                break;
            case modes::Media:
                row(0, Prev, Pause, Next);
                row(1, Slower, Nothing, Faster);
                row(2, Cycle, PickMedia, PickMedia);
                break;
            case modes::Weather:
                wide(0, Refresh);
                wide(1, City);
                wide(2, Units);
                break;
            case modes::Spotify: {
                wide(0, Cover);
                wide(1, Nothing);
                wide(2, Nothing);
                Transport buttons(l.w, l.h);
                for (int i = 0; i < 3; i++) {
                    int x = buttons.left(i) + buttons.width / 2;
                    assert(buttons.hit({x, buttons.top + buttons.height / 2}) == (1 << i));
                    assert(!buttons.hit({x, buttons.top - 1}));
                    assert(!buttons.hit({buttons.left(i) - 1, buttons.top + 1}));
                    assert(buttons.left(i) + buttons.width <= l.w);
                }
                assert(buttons.top + buttons.height <= l.h);
                break;
            }
            case modes::Usb:
                wide(0, Cpu);
                wide(1, Ram);
                wide(2, Alternate);
                break;
            case modes::Pixel:
                wide(0, Format);
                wide(1, Zone);
                row(2, Seconds, Date, Date);
                break;
            case modes::Counter:
                wide(0, Refresh);
                wide(1, Stamp);
                wide(2, Currency);
                break;
            }
            l.page = Look;
            assert(l.hit({20, 20}) == Back);
            row(2, PrevStyle, Nothing, NextStyle);
            row(3, PrevPack, Nothing, NextPack);
            l.page = Panel;
            row(0, Dim, Nothing, Bright);
            row(1, RotateLeft, Nothing, RotateRight);
            row(2, Invert, OpenNight, OpenNight);
            row(3, OpenNetwork, Language, Language);
            l.page = Schedule;
            row(0, EnableNight, SaveNight, SaveNight);
            row(1, StartEarlier, Nothing, StartLater);
            row(2, EndEarlier, Nothing, EndLater);
            row(3, DimNight, Nothing, BrightNight);
            assert(l.hit({22, 19}) == Back);
            l.page = Grid;
            for (int index = 0; index < modes::ModeCount; index++) {
                int col = index % l.columns(), step = l.tileHeight();
                assert(l.hit({l.edge(col, l.rowSize(index / l.columns())) + 30,
                              l.top + (index / l.columns()) * step + step / 2}) == GridFirst + index);
            }
            assert(timerAction({l.w / 2, l.h - (l.h == 240 ? 18 : 49)}, l.w, l.h));
            assert(!timerAction({l.w / 2, l.h / 2}, l.w, l.h));
            l.page = Connect;
            assert(l.hit({22, 19}) == Back);
            wide(1, Nothing);
            row(3, SwapAddress, NewCode, NewCode);
            l.page = Main;
            assert(l.hit({22, 19}) == OpenNetwork);
            assert(l.hit({l.w / 2, 19}) == OpenGrid);
            l.page = Keypad;
            for (int i = 1; i <= 9; ++i)
                assert(l.hit({l.w / 6 + (i - 1) % 3 * l.w / 3, l.y((i - 1) / 3) + 10}) == Key0 + i);
            row(3, Erase, Key0, Save);
            FinishButton fb(l.w, l.h);
            assert(fb.hit({l.w / 2, l.h - 25}) && !fb.hit({l.w / 2, l.h - 46}) &&
                   !fb.hit({10, l.h - 20}));
        }
    }
    for (int i = 1; i <= 100; i++) {
        int n = adjustLight(i, true), m = adjustLight(i, false);
        assert(n <= 100 && m >= 1 && (i == 100 || n > i) && (i == 1 || m < i));
        assert(i >= 10 || n == i + 1);
    }
    Contact c;
    assert(c.poll(true, 1) == None && c.poll(true, 16) == None);
    assert(c.poll(false, 38) == None && c.poll(true, 70) == None);
    assert(c.poll(true, 2230) == Hold && c.poll(true, 3200) == None);
    assert(c.poll(false, 3300) == None && c.poll(true, 3400) == None && c.poll(true, 3420) == None);
    assert(c.poll(false, 3476) == Tap && c.poll(false, 3600) == None);
    for (auto end : {Point{50, 105}, Point{200, 108}, Point{155, 98}, Point{123, 102}, Point{201, 210},
                     Point{121, 10}, Point{124, 170}}) {
        Contact g;
        assert(g.poll(true, UINT32_MAX - 40, {120, 100}) == None);
        assert(g.poll(true, 24, end) == None);
        assert(g.poll(false, 76) == None);
        assert(g.poll(false, 80) == (end.x == 50    ? Left
                                     : end.x == 200 ? Right
                                     : end.x == 121 ? Up
                                     : end.x == 124 ? Down
                                     : end.x == 123 ? Tap
                                                    : None));
        assert(g.poll(false, 140) == None);
    }
    assert(c.poll(true, 4000, {100, 100}) == None && c.poll(true, 6300, {200, 100}) == None);
    assert(c.poll(false, 6500) == Right);
    assert(c.poll(true, 7100) == None && c.poll(false, 7200) == None);
    constexpr int n = modes::ModeCount;
    for (int i = 0; i < n; i++) {
        assert(modes::adjacent(modes::Order[i], 1) == modes::Order[(i + 1) % n]);
        assert(modes::adjacent(modes::Order[i], -1) == modes::Order[(i + n - 1) % n]);
    }
    puts("PASS seven modes, rotations, taps, swipes, drift, contact bounce and calibration hold");
}
