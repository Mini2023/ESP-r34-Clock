#include "device.h"
#include "mode_state.h"
#include "touch.h"
#include "spotify.h"
#include "launcher.h"
#include <qrcode.h>

namespace touch {
namespace {
constexpr int CS = 33, CLK = 25, DIN = 32, DOUT = 39, IRQ = 36;
Calibration calibration;
Contact contact;
bool pausedOnOpen = false;
bool opened = false, dirty = false, failed = false;
int calibrating = 0;
Point firstTarget, contactRaw;
uint32_t started;
int rotation;
using namespace theme;

// XPT2046 on the dedicated GPIOs. Neither SPI controller is reconfigured:
// HSPI remains with TFT_eSPI, VSPI remains with the SD library.
int readChannel(uint8_t command) {
    unsigned result = 0;
    for (int i = 0; i < 24; i++) {
        digitalWrite(DIN, (command & 0x80) != 0);
        command <<= 1;
        delayMicroseconds(1);
        digitalWrite(CLK, HIGH);
        if (i >= 8) result = (result << 1) | digitalRead(DOUT);
        delayMicroseconds(1);
        digitalWrite(CLK, LOW);
    }
    return (result >> 3) & 4095;
}
int median(int a, int b, int c) {
    return a + b + c - std::min({a, b, c}) - std::max({a, b, c});
}
bool sample(Point& raw) {
    if (digitalRead(IRQ)) return false;
    digitalWrite(CS, LOW);
    int z1 = readChannel(0xb1), z2 = readChannel(0xc1);
    readChannel(0x91); // discard settling conversion
    int x1 = readChannel(0x91), x2 = readChannel(0x91), x3 = readChannel(0x91);
    readChannel(0xd1);
    int y1 = readChannel(0xd1), y2 = readChannel(0xd1), y3 = readChannel(0xd0);
    digitalWrite(CS, HIGH);
    raw = {median(x1, x2, x3), median(y1, y2, y3)};
    return z1 + 4095 - z2 > 240 && raw.x > 40 && raw.x < 4055 && raw.y > 40 && raw.y < 4055;
}
Page page = Main;
rhythm::Schedule editNight;
NumericInput entry;
const char* title(modes::Mode mode) {
    switch (mode) {
    case modes::Timer:
        return ui::timer;
    case modes::Weather:
        return ui::weather();
    case modes::Counter:
        return ui::live();
    case modes::Spotify:
        return ui::spotify;
    case modes::Usb:
        return ui::usb();
    case modes::Media:
        return ui::media();
    default:
        return ui::pixel();
    }
}

// The QR callback runs synchronously on the display task. Keep the four-module
// quiet zone white even on dark themes. Nothing is printed to the serial port.
TFT_eSPI* qrDisplay = nullptr;
bool byIP = true;
uint32_t codeAddress = 0;
// Only after an explicit local tap on an unprovisioned device. Never render
// the Wi-Fi secret when a configured router is temporarily unreachable.
bool joining = false;
uint32_t joinStarted = 0;
bool canJoin() {
    return !device.homeIP && !device.network.ssid[0];
}
void drawCode(esp_qrcode_handle_t code) {
    auto& lcd = *qrDisplay;
    const int size = esp_qrcode_get_size(code);
    const int scale = 148 / (size + 8);
    int left = (lcd.width() == 320 ? 80 : 120) - size * scale / 2;
    int top = (lcd.width() == 320 ? 114 : 127) - size * scale / 2;
    for (int y = 0; y < size; y++) {
        for (int x = 0; x < size; x++) {
            if (!esp_qrcode_get_module(code, x, y)) continue;
            int first = x;
            while (x + 1 < size && esp_qrcode_get_module(code, x + 1, y))
                ++x;
            lcd.fillRect(left + scale * first, top + scale * y, scale * (x - first + 1), scale,
                         TFT_BLACK);
        }
    }
}

void newCode() {
    joining = false;
    codeAddress = device.homeIP;
    device.pairing.clear();
    if (device.homeIP) device.pairing.open(esp_random(), millis());
    dirty = true;
}
void drawNetwork(TFT_eSPI& lcd, const Layout& l, const Colors& c) {
    const auto& pair = device.pairing;
    const bool wifi = joining && canJoin();
    const bool home = device.homeIP != 0, active = home && pair.active(millis());
    const bool wide = l.w == 320;
    const String ip = home ? IPAddress(device.homeIP).toString() : WiFi.softAPIP().toString();
    const char* name = home && device.mdns && !byIP ? dashboard::Local : ip.c_str();
    int x = wide ? 80 : 120, y = wide ? 114 : 127;
    lcd.fillRect(x - 74, y - 74, 148, 148, TFT_WHITE);
#ifdef CYD_FACE_TEST
    // Neither the QR nor the text in a serial capture may reveal a real password.
    const char* key = "CYD-test-1234";
#else
    const char* key = device.apPassword;
#endif
    if (active || !home) {
        char url[168];
        if (wifi) {
            // A stored custom WPA key may contain QR field separators.
            char* out = url + snprintf(url, sizeof url, "WIFI:T:WPA;S:%s;P:", ApName);
            for (const char* p = key; *p; ++p) {
                if (strchr("\\;,:\"", *p)) *out++ = '\\';
                *out++ = *p;
            }
            strcpy(out, ";;");
        } else
            snprintf(url, sizeof url, "http://%s/%s%s", name, active ? "#" : "",
                     active ? pair.pin : "");
        esp_qrcode_config_t cfg = {drawCode, wifi ? 9 : 3, ESP_QRCODE_ECC_MED};
        qrDisplay = &lcd;
        auto result = esp_qrcode_generate(&cfg, url);
        qrDisplay = nullptr;
        if (result != ESP_OK) {
            lcd.setTextColor(Ink);
            lcd.drawCentreString(ui::manual(), x, y - 8, 2);
        }
    } else {
        lcd.setTextColor(Ink);
        star(lcd, x, y - 18, c.accent);
        lcd.drawCentreString(pair.linked ? ui::connected() : ui::expired(), x, y + 5, 2);
    }
    lcd.setTextColor(c.text);
    int col = wide ? 236 : 120;
    lcd.drawCentreString(home && device.mdns ? dashboard::Local : ApName, col, wide ? 51 : 202, 2);
    if (wifi) {
        if (wide) lcd.drawCentreString(ui::password(), col, 76, 2);
        // Keep the 148 px QR quiet zone clear. Long private keys wrap in
        // fixed-width rows above the bottom buttons in either rotation.
        if (!strchr(key, '`') && lcd.textWidth(key, 2) <= (wide ? 148 : 228)) {
            lcd.drawCentreString(key, col, wide ? 96 : 220, 2);
        } else {
            const int columns = wide ? 23 : 36;
            char line[37];
            for (int i = 0; i * columns < int(strlen(key)); ++i) {
                snprintf(line, sizeof line, "%.*s", columns, key + i * columns);
                lcd.drawCentreString(line, col, (wide ? 98 : 219) + i * 9, 1);
            }
        }
        lcd.drawCentreString(ui::then(), col, wide ? 144 : 237, 2);
        return;
    }
    lcd.drawCentreString(ip.c_str(), col, wide ? 73 : 220, 2);
    if (active) {
        if (wide) lcd.drawCentreString(ui::pin(), col, 107, 2);
        lcd.drawCentreString(pair.pin, wide ? col : 120, wide ? 132 : 235, wide ? 4 : 2);
    } else if (!home && wide) {
        lcd.drawCentreString(canJoin() ? ui::first() : ui::ap(), col, 109, 2);
        lcd.drawCentreString(canJoin() ? ui::second() : ui::connect(), col, 132, 2);
        if (canJoin()) lcd.drawCentreString(ui::scan(), col, 148, 2);
    }
}

void draw(TFT_eSPI& lcd, bool full) {
    const auto& s = device.settings;
    const auto& state = modes::state;
    const auto& o = state.opts;
    const auto& lib = device.library;
    const auto& t = state.timer;
    const Colors c(state.style);
    Layout l(lcd.width(), lcd.height(), modes::active(), page);
    if (full) lcd.fillScreen(c.bg);
    if (calibrating) {
        center(lcd, l.h / 2 - 19, ui::calibrate(), c.text, 4);
        center(lcd, l.h / 2 + 13, ui::cross(), c.text);
        bool low = calibrating == 1;
        int x = (rotation < 2) == low ? l.w / 10 : 9 * l.w / 10;
        int y = ((rotation == 0 || rotation == 3) == low) ? l.h / 10 : 9 * l.h / 10;
        lcd.drawCircle(x, y, 13, c.text);
        lcd.fillRect(x - 9, y - 1, 19, 3, c.text);
        lcd.fillRect(x - 1, y - 9, 3, 19, c.text);
        return;
    }
    char line[52];
    lcd.fillRect(0, 0, l.w, l.top, c.bg);
    const int mid = l.top / 2 - 2;
    if (page == Main) {
        board(lcd, 6, 4, 36, l.top - 10, TFT_WHITE);
        lcd.setTextColor(Ink);
        lcd.drawCentreString(ui::qr, 24, mid - 8, 2);
    } else {
        board(lcd, 8, 4, 34, l.top - 10, TFT_WHITE);
        for (int i = 0; i < 8; i++) {
            lcd.fillRect(20 + i, mid - i, 3, 3, Ink);
            lcd.fillRect(20 + i, mid + i, 3, 3, Ink);
        }
    }
    if (page == Keypad) {
        if (entry.field == PickMedia)
            snprintf(line, sizeof line, ui::item(), entry.digits, lib.count);
        else if (entry.field == City)
            snprintf(line, sizeof line, ui::postal(), entry.digits);
        else
            snprintf(line, sizeof line, "%s   %s min",
                     entry.field == SetFocus ? ui::focus() : ui::rest(), entry.digits);
    }
    if (page == Main) {
        board(lcd, 51, 4, l.w - 104, l.top - 10, c.accent);
        for (int j = 0; j < 4; j++)
            lcd.fillRect(61 + j % 2 * 7, mid - 6 + j / 2 * 7, 5, 5, TFT_WHITE);
        lcd.setTextColor(TFT_WHITE);
        const char* label = title(l.mode);
        if (l.mode == modes::Media && lib.count) {
            snprintf(line, sizeof line, ui::mediaCount(), lib.ordinal(), lib.count);
            if (lcd.textWidth(line, 2) < l.w - 138) label = line;
        }
        lcd.drawCentreString(failed ? ui::error() : label, l.w / 2 + 8, mid - 8, 2);
    } else {
        lcd.setTextColor(c.text);
        lcd.drawString(failed             ? ui::error()
                       : page == Keypad   ? line
                       : page == Look     ? ui::look()
                       : page == Grid     ? ui::grid()
                       : page == Schedule ? ui::night()
                       : page == Connect  ? (device.homeIP ? ui::home() : ApName)
                                          : ui::display,
                       52, mid - 8, 2);
    }
    board(lcd, l.w - 44, 4, 36, l.top - 10, TFT_WHITE);
    for (int i = -6; i <= 6; ++i) {
        lcd.fillRect(l.w - 27 + i, mid + i, 3, 3, Ink);
        lcd.fillRect(l.w - 27 + i, mid - i, 3, 3, Ink);
    }
    auto button = [&](int row, int i, int count, const char* text, bool on) {
        int left = l.edge(i, count) + 2, width = l.edge(i + 1, count) - l.edge(i, count) - 6;
        board(lcd, left, l.y(row), width, l.step - 8, on ? c.accent : TFT_WHITE);
        lcd.setTextColor(on ? TFT_WHITE : Ink);
        lcd.drawCentreString(text, left + width / 2, l.y(row) + (l.step - 24) / 2, 2);
    };
    auto adjust = [&](int row, const char* name, bool arrows) {
        int y = l.y(row), m = y + (l.step - 8) / 2;
        for (int x : {8, l.w - 54}) {
            board(lcd, x, y, 44, l.step - 8, TFT_WHITE);
            if (arrows) {
                for (int i = -7; i <= 7; i++)
                    lcd.fillRect(x + 21 + (x == 8 ? 1 : -1) * (abs(i) - 3), m + i, 3, 3, Ink);
            } else {
                lcd.fillRect(x + 15, m - 1, 15, 3, Ink);
                if (x != 8) lcd.fillRect(x + 21, m - 7, 3, 15, Ink);
            }
        }
        if (page == Main && l.mode == modes::Timer) {
            board(lcd, 58, y, l.w - 118, l.step - 8, TFT_WHITE);
            center(lcd, m - 8, name, Ink);
        } else {
            lcd.fillRect(56, y, l.w - 112, l.step, c.bg);
            center(lcd, m - 8, name, c.text);
        }
    };
    if (page == Grid) return launcher(lcd, l, c);
    if (page == Schedule) {
        button(0, 0, 2, editNight.enabled ? ui::active() : ui::enable(), editNight.enabled);
        button(0, 1, 2, editNight.valid() ? ui::save() : ui::checkTime(), editNight.valid());
        for (int j = 0; j < 2; j++) {
            unsigned slot = j ? editNight.end : editNight.start;
            snprintf(line, sizeof line, "%s   %02u:%02u", j ? ui::to() : ui::from(), slot / 4,
                     slot % 4 * 15);
            adjust(j + 1, line, false);
        }
        snprintf(line, sizeof line, ui::limit, editNight.level);
        adjust(3, line, false);
        return;
    }
    if (page == Keypad) {
        for (int i = 1; i <= 9; i++) {
            snprintf(line, sizeof line, "%d", i);
            button((i - 1) / 3, (i - 1) % 3, 3, line, false);
        }
        button(3, 0, 3, ui::erase(), false);
        button(3, 1, 3, "0", false);
        button(3, 2, 3, ui::ok, entry.valid(lib.count));
        return;
    }
    if (page == Connect) {
        drawNetwork(lcd, l, c);
        if (canJoin())
            button(3, 0, 2, joining ? ui::dashboard : ui::wifiCode(), true);
        else if (device.homeIP && device.mdns)
            button(3, 0, 2, byIP ? ui::qrName() : ui::qrIp(), false);
        else
            button(3, 0, 2, ui::back(), false);
        button(3, 1, 2, device.homeIP ? ui::newCode() : ui::close(), !canJoin());
        return;
    }
    if (page == Panel) {
        snprintf(line, sizeof line, ui::light(), s.brightness);
        adjust(0, line, false);
        snprintf(line, sizeof line, ui::rotation(), s.rotation * 90);
        adjust(1, line, true);
        button(2, 0, 2, ui::invert(), s.invert);
        button(2, 1, 2, ui::night(), state.night.enabled);
        button(3, 0, 2, ui::network(), false);
        button(3, 1, 2, ui::lang(), false);
        return;
    }
    if (page == Look) {
        modes::previewCast(lcd, l.top, 2 * l.step - 6);
        adjust(2, modes::styleName(state.style), true);
        snprintf(line, sizeof line, "%s%s", state.pack == modes::Auto ? ui::autoCast : "",
                 modes::castName(modes::resolved(state.pack, state.style)));
        adjust(3, line, true);
        return;
    }
    switch (l.mode) {
    case modes::Timer:
        button(0, 0, 2, t.label(), true);
        button(0, 1, 2, ui::reset, false);
        snprintf(line, sizeof line, ui::focusTime(), t.minutes[0]);
        adjust(1, line, false);
        snprintf(line, sizeof line, ui::restTime(), t.minutes[1]);
        adjust(2, line, false);
        break;
    case modes::Media:
        if (lib.count > 1) {
            button(0, 0, 3, ui::prev(), false);
            button(0, 2, 3, ui::next(), false);
        }
        button(0, lib.count > 1 ? 1 : 0, lib.count > 1 ? 3 : 1, s.paused ? ui::resume() : ui::hold,
               true);
        snprintf(line, sizeof line, ui::speed(), s.speed / 100, s.speed % 100);
        adjust(1, line, false);
        if (lib.count > 1) {
            snprintf(line, sizeof line, ui::autoTime, lib.cycle);
            button(2, 0, 2, lib.cycle ? line : ui::autoOff(), lib.cycle);
            button(2, 1, 2, ui::pick(), false);
        } else
            center(lcd, l.y(2) + (l.step - 24) / 2, device.sd ? ui::more() : ui::noCard(), c.text);
        break;
    case modes::Weather:
        button(0, 0, 1, ui::refresh(), true);
        button(1, 0, 1, ui::location(), false);
        button(2, 0, 1, state.fahrenheit ? ui::fahrenheit() : ui::celsius(), false);
        break;
    case modes::Pixel:
        button(0, 0, 1, o.twelve ? ui::h12() : ui::h24(), true);
        button(1, 0, 1, o.utc ? ui::utc() : ui::berlin(), false);
        button(2, 0, 2, ui::seconds(), o.seconds);
        button(2, 1, 2, ui::date(), state.date);
        break;
    case modes::Counter:
        button(0, 0, 1, ui::reload(), true);
        button(1, 0, 1, state.showStamp ? ui::stampOn() : ui::stampOff(), state.showStamp);
        if (state.counter.source == desk::Bitcoin)
            button(2, 0, 1, state.counter.target[0] == 'E' ? ui::btcEur : ui::btcUsd, false);
        else
            center(lcd, l.y(2) + (l.step - 24) / 2, ui::source(), c.text);
        break;
    case modes::Spotify:
        button(0, 0, 1, spotify::player.cover ? ui::coverOn() : ui::coverOff(), spotify::player.cover);
        center(lcd, l.y(1) + (l.step - 20) / 2, ui::controls(), c.text);
        center(lcd, l.y(2) + (l.step - 20) / 2, ui::fullScreen(), c.text);
        break;
    case modes::Usb:
        button(0, 0, 1, ui::cpuGpu, state.metric == 0);
        button(1, 0, 1, ui::ram(), state.metric == 1);
        button(2, 0, 1, ui::alternate(), state.metric == 2);
        break;
    }
    button(3, 0, 3, ui::design(), false);
    button(3, 1, 3, ui::display, false);
    button(3, 2, 3, ui::off(), false);
}

void close() {
    device.pairing.clear();
    opened = false;
    calibrating = 0;
    resumeDisplay(pausedOnOpen);
    Serial.println("[touch] closed");
}
void act(Action a) {
    if (a == Nothing) return;
    failed = false;
    auto& t = modes::state.timer;
    auto& lib = device.library;
    auto& state = modes::state;
    auto s = device.settings;
    char body[32];
    auto set = [&](const char* key, unsigned value) {
        snprintf(body, sizeof body, "%s=%u", key, value);
        failed = modes::configure(body) != 200;
    };
    if (a >= Key0 || a == Erase) {
        entry.enter(a);
        return;
    }
    if (a >= GridFirst && a <= GridLast) {
        failed = modes::select(modes::Order[a - GridFirst]) != 200;
        if (!failed) {
            state.timer.celebration = 0;
            close();
        }
        return;
    }
    switch (a) {
    case OpenGrid:
        page = Grid;
        dirty = true;
        return;
    case OpenNight:
        editNight = state.night;
        page = Schedule;
        dirty = true;
        return;
    case EnableNight:
        editNight.enabled = !editNight.enabled;
        return;
    case StartEarlier:
    case StartLater:
    case EndEarlier:
    case EndLater: {
        auto& slot = a == StartEarlier || a == StartLater ? editNight.start : editNight.end;
        slot = (slot + (a == StartEarlier || a == EndEarlier ? 95 : 1)) % 96;
        return;
    }
    case DimNight:
    case BrightNight:
        editNight.level = bound(editNight.level + (a == BrightNight ? 1 : -1), 1, 30);
        return;
    case SaveNight:
        if (!editNight.valid()) return;
        snprintf(body, sizeof body, "night=%u,%u,%u,%u", editNight.enabled, editNight.start,
                 editNight.end, editNight.level);
        failed = modes::configure(body) != 200;
        if (!failed) {
            page = Panel;
            dirty = true;
        }
        return;
    case Date:
        set("date", !state.date);
        return;
    case Close:
        close();
        return;
    case Language:
        failed = modes::configure(ui::german() ? "lang=en" : "lang=de") != 200;
        return;
    case OpenNetwork:
        page = Connect;
        byIP = true;
        newCode();
        return;
    case NewCode:
        if (!device.homeIP)
            close();
        else
            newCode();
        return;
    case SwapAddress:
        if (canJoin()) {
            joining = !joining;
            joinStarted = millis();
            dirty = true;
            return;
        }
        if (device.homeIP && device.mdns) {
            byIP = !byIP;
            dirty = true;
            return;
        }
        // fall through
    case Back:
        device.pairing.clear();
        page = page == Schedule ? Panel : Main;
        dirty = true;
        return;
    case Design:
        page = Look;
        dirty = true;
        return;
    case Display:
        page = Panel;
        dirty = true;
        return;
    case PickMedia:
        if (lib.count < 2) return;
        // fall through
    case SetFocus:
    case SetRest:
    case City:
        entry.start(a);
        page = Keypad;
        dirty = true;
        return;
    case Save:
        if (!entry.valid(lib.count)) return;
        if (entry.field == City)
            snprintf(body, sizeof body, "city=%s, DE", entry.digits);
        else
            snprintf(body, sizeof body, "%s=%s",
                     entry.field == PickMedia  ? "item"
                     : entry.field == SetFocus ? "focus"
                                               : "rest",
                     entry.digits);
        failed = modes::configure(body) != 200;
        if (!failed) {
            if (entry.field == SetFocus || entry.field == SetRest) {
                page = Main;
                dirty = true;
            } else
                close();
        }
        return;
    case PrevStyle:
    case NextStyle:
        set("style", (state.style + (a == NextStyle ? 1 : modes::Coast)) % (modes::Coast + 1));
        return;
    case PrevPack:
    case NextPack:
        set("pack", (state.pack + (a == NextPack ? 1 : modes::Pearl)) % (modes::Pearl + 1));
        return;
    case Cover:
        set("cover", !spotify::player.cover);
        if (!failed) close();
        return;
    case Seconds:
        set("seconds", !state.opts.seconds);
        return;
    case Zone:
        set("utc", !state.opts.utc);
        return;
    case Format:
        set("twelve", !state.opts.twelve);
        return;
    case Units:
        set("fahrenheit", !state.fahrenheit);
        return;
    case Stamp:
        set("showStamp", !state.showStamp);
        return;
    case Currency:
        if (state.counter.source == desk::Bitcoin)
            failed = modes::configure(state.counter.target[0] == 'E' ? "counter=2\nUSD"
                                                                     : "counter=2\nEUR") != 200;
        return;
    case Cpu:
    case Ram:
    case Alternate:
        set("metric", a - Cpu);
        return;
    case Refresh:
        set(modes::active() == modes::Weather ? "refresh" : "update", 1);
        if (!failed) close();
        return;
    case LessFocus:
    case MoreFocus:
    case LessRest:
    case MoreRest: {
        bool rest = a == LessRest || a == MoreRest;
        int delta = a == LessRest || a == LessFocus ? -1 : 1;
        set(rest ? "rest" : "focus", bound(t.minutes[rest] + delta, 1, 99));
        return;
    }
    case Toggle:
    case Reset:
        snprintf(body, sizeof body, "timer=%s", a == Reset ? "reset" : t.action());
        failed = modes::configure(body) != 200;
        if (!failed && t.phase == desk::Running) close();
        return;
    case Prev:
    case Next:
    case Cycle:
        if (lib.count < 2) return;
        if (a == Cycle)
            set("cycle", lib.nextCycle());
        else {
            failed = !stepMedia(a == Next, true);
            if (!failed) close();
        }
        return;
    case Dim:
    case Bright:
        s.brightness = adjustLight(s.brightness, a == Bright);
        break;
    case Slower:
    case Faster:
        s.speed = bound(s.speed + (a == Slower ? -25 : 25), 25, 300);
        break;
    case Pause:
        s.paused = !s.paused;
        break;
    case RotateLeft:
    case RotateRight:
        s.rotation = (s.rotation + (a == RotateLeft ? 3 : 1)) % 4;
        break;
    case Invert:
        s.invert = !s.invert;
        break;
    case Sleep:
        s.power = 0;
        break;
    default:
        return;
    }
    failed = !device.save(s);
    if (!failed && !s.power) close();
}
} // namespace

#ifdef CYD_FACE_TEST
void preview(TFT_eSPI& lcd, Page show) {
    auto old = page;
    auto wasJoining = joining;
    if (show == Schedule) editNight = modes::state.night;
    joining = show == Connect && !device.homeIP && canJoin();
    page = show;
    draw(lcd, true);
    page = old;
    joining = wasJoining;
}
#endif
void init() {
    pinMode(CS, OUTPUT);
    digitalWrite(CS, HIGH);
    pinMode(CLK, OUTPUT);
    digitalWrite(CLK, LOW);
    pinMode(DIN, OUTPUT);
    pinMode(DOUT, INPUT);
    pinMode(IRQ, INPUT);
    digitalWrite(CS, LOW);
    readChannel(0xd0);
    digitalWrite(CS, HIGH);
    Calibration saved;
    if (device.nvs.isKey("touch") && device.nvs.getBytesLength("touch") == sizeof saved &&
        device.nvs.getBytes("touch", &saved, sizeof saved) == sizeof saved && saved.valid())
        calibration = saved;
    Serial.printf("[touch] XPT2046 IRQ=%d\n", digitalRead(IRQ));
}

bool tick(TFT_eSPI& lcd) {
    static uint32_t last = 0, revision = 0;
    static Settings seen;
    static unsigned item, count, cycle;
    const auto& s = device.settings;
    const auto now = millis();
    static modes::Mode seenMode = modes::Pixel;
    if (opened && seenMode != modes::active()) {
        device.pairing.clear();
        page = Main;
        dirty = true;
    }
    seenMode = modes::active();
    if (opened && !s.power) close();
    if (now - last < 9) return opened;
    last = now;
    Point raw{};
    bool pressed = sample(raw);
    if (pressed && !contact.down) contactRaw = raw;
    Event e = contact.poll(pressed, now, pressed ? calibration.screen(raw, s.rotation) : Point{});
    bool repaint = false;
    if (opened && rotation != s.rotation) {
        dirty = true;
        rotation = s.rotation;
        calibrating = 0;
    }
    if (calibrating && now - started > 20000) {
        calibrating = 0;
        dirty = true;
    }
    // Hold a schedule control for fast increments. Only Save writes to flash.
    static uint32_t repeated = 0;
    if (opened && page == Schedule && pressed && !contact.moved && now - contact.first > 460 &&
        now - repeated >= 115) {
        Action key = Layout(lcd.width(), lcd.height(), modes::active(), page).hit(contact.start);
        if (key >= StartEarlier && key <= BrightNight) {
            act(key);
            repeated = now;
            contact.held = true;
            repaint = true;
        }
    }
    if (!opened && s.power) {
        if (e == Left || e == Right) {
            modes::state.timer.celebration = 0;
            if (modes::select(modes::adjacent(modes::active(), e == Left ? 1 : -1)) == 200) return true;
            opened = dirty = failed = true;
            page = Main;
        }
        if ((e == Up || e == Down) && modes::active() == modes::Media && device.library.count > 1)
            stepMedia(e == Up, true);
        auto& t = modes::state.timer;
        if (e == Down && modes::active() != modes::Media) {
            pausedOnOpen = s.paused;
            rotation = s.rotation;
            failed = false;
            opened = dirty = true;
            page = Grid;
        }
        if (e == Tap && modes::active() == modes::Spotify && !t.celebration) {
            int key = Transport(lcd.width(), lcd.height()).hit(contact.start);
            if (key) {
                spotify::command(spotify::Action(key));
                return false;
            }
        }
        if (e == Tap && modes::active() == modes::Timer && t.phase != desk::Done &&
            timerAction(contact.start, lcd.width(), lcd.height())) {
            if (modes::configure(t.phase == desk::Running ? "timer=pause" : "timer=start") == 200)
                return true;
        }
        if (e == Tap && t.phase == desk::Done && (modes::active() == modes::Timer || t.celebration) &&
            FinishButton(lcd.width(), lcd.height()).hit(contact.start)) {
            if (modes::select(modes::Timer) == 200 && modes::configure("timer=next") == 200)
                return true;
        }
    }
    if (e == Tap || (e == Hold && !opened)) {
        if (!opened) {
            if (!s.power) {
                auto next = s;
                next.power = 1;
                if (!device.save(next)) return false;
            }
            rotation = s.rotation;
            pausedOnOpen = s.paused;
            page = Main;
            if (e == Hold) {
                calibrating = 1;
                started = now;
            }
            failed = false;
            opened = dirty = true;
            Serial.println("[touch] opened");
        } else if (calibrating) {
            if (calibrating == 1) {
                firstTarget = contactRaw;
                calibrating = 2;
            } else {
                Calibration next;
                next.x0 = firstTarget.x;
                next.x1 = contactRaw.x;
                next.y0 = firstTarget.y;
                next.y1 = contactRaw.y;
                failed =
                    !next.valid() || device.nvs.putBytes("touch", &next, sizeof next) != sizeof next;
                if (!failed) calibration = next;
                calibrating = 0;
            }
            dirty = true;
        } else {
            Layout l(lcd.width(), lcd.height(), modes::active(), page);
            Action action = l.hit(contact.start);
            if (page == Main && l.mode == modes::Media && device.library.count < 2 && action == Prev)
                action = Pause;
            if (page == Main && l.mode == modes::Media && device.library.count < 2 && action == Next)
                action = Pause;
            act(action);
            repaint = true;
        }
    }
    if (!opened) return false;
    if (page == Connect) {
        static bool previousActive, previousMdns, previousSetup;
        if (joining && (!canJoin() || millis() - joinStarted >= 45000)) {
            joining = false;
            dirty = true;
        }
        if (previousSetup != canJoin()) dirty = true;
        previousSetup = canJoin();
        if (codeAddress != device.homeIP) newCode();
        if (previousMdns != device.mdns) dirty = true;
        previousMdns = device.mdns;
        bool active = device.pairing.active(millis());
        if (!active) device.pairing.attempts = 0;
        if (previousActive != active) dirty = true;
        previousActive = active;
    }
    const auto& lib = device.library;
    if (lib.slot != item || lib.count != count || lib.cycle != cycle) {
        item = lib.slot;
        count = lib.count;
        cycle = lib.cycle;
        dirty = true;
    }
    if (dirty || repaint || revision != modes::state.revision || memcmp(&seen, &s, sizeof s)) {
        draw(lcd, dirty || revision != modes::state.revision);
        seen = s;
        revision = modes::state.revision;
        dirty = false;
    }
    return true;
}
} // namespace touch
