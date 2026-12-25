#include "device.h"
#include "mode_state.h"
#include "touch.h"
#include "theme.h"

namespace touch {
namespace {
constexpr int CS = 33, CLK = 25, DIN = 32, DOUT = 39, IRQ = 36;
Calibration calibration;
Contact contact;
bool pausedOnOpen = false;
bool opened = false, dirty = false, fromFace = false, failed = false;
int calibrating = 0;
Point firstTarget;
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
void draw(TFT_eSPI& lcd, bool full) {
    const auto& s = device.settings;
    const auto& o = modes::state.opts;
    const auto style = modes::state.style;
    const Colors c(style);
    Layout l(lcd.width(), lcd.height());
    if (full) lcd.fillScreen(c.bg);
    if (calibrating) {
        center(lcd, l.h / 2 - 19, "Touch kalibrieren", c.text, 4);
        center(lcd, l.h / 2 + 13, "Auf das Kreuz tippen", c.text);
        bool low = calibrating == 1;
        int x = (rotation < 2) == low ? l.w / 10 : 9 * l.w / 10;
        int y = ((rotation == 0 || rotation == 3) == low) ? l.h / 10 : 9 * l.h / 10;
        lcd.drawCircle(x, y, 13, c.text);
        lcd.fillRect(x - 9, y - 1, 19, 3, c.text);
        lcd.fillRect(x - 1, y - 9, 3, 19, c.text);
        return;
    }
    lcd.fillRect(0, 0, l.w, l.top, c.bg);
    star(lcd, 19, l.top / 2, c.text);
    lcd.setTextColor(c.text);
    lcd.drawString(failed ? "Speicherfehler" : "Einstellungen", 33, l.top / 2 - 9, 2);
    lcd.drawRightString(device.sd ? "SD" : "Flash", l.w - 56, l.top / 2 - 8, 2);
    auto button = [&](int left, int top, int width, int height, const char* name, bool selected) {
        board(lcd, left, top, width, height, selected ? c.accent : TFT_WHITE);
        lcd.setTextColor(selected ? TFT_WHITE : Ink);
        lcd.drawCentreString(name, left + width / 2, top + (height - 16) / 2, 2);
    };
    board(lcd, l.w - 44, 4, 36, l.top - 10, TFT_WHITE);
    for (int i = -6; i <= 6; ++i) {
        lcd.fillRect(l.w - 27 + i, l.top / 2 - 2 + i, 3, 3, Ink);
        lcd.fillRect(l.w - 27 + i, l.top / 2 - 2 - i, 3, 3, Ink);
    }
    auto choice = [&](int row, int i, int n, const char* text, bool active) {
        button(l.edge(i, n) + 2, l.top + l.step * row, l.edge(i + 1, n) - l.edge(i, n) - 6, l.step - 7,
               text, active);
    };
    choice(0, 0, 3, "Uhr", o.mode == modes::Pixel);
    choice(0, 1, 3, "Wetter", o.mode == modes::Weather);
    choice(0, 2, 3, "Medien", o.mode == modes::Media);
    choice(1, 0, 4, "Klassik", style == modes::Classic);
    choice(1, 1, 4, "Blau", style == modes::Blue);
    choice(1, 2, 4, "Nacht", style == modes::NightSky);
    choice(1, 3, 4, "Sakura", style == modes::Sakura);
    char line[36];
    for (int i = 2; i <= 3; i++) {
        int y = l.top + i * l.step;
        if (i == 2)
            snprintf(line, sizeof line, "Helligkeit   %u %%", s.brightness);
        else
            snprintf(line, sizeof line, "GIF   %u,%02ux", s.speed / 100, s.speed % 100);
        board(lcd, 8, y, 44, l.step - 7, TFT_WHITE);
        board(lcd, l.w - 54, y, 44, l.step - 7, TFT_WHITE);
        int middle = y + (l.step - 7) / 2;
        lcd.fillRect(23, middle - 1, 15, 3, Ink);
        lcd.fillRect(l.w - 39, middle - 1, 15, 3, Ink);
        lcd.fillRect(l.w - 33, middle - 7, 3, 15, Ink);
        lcd.fillRect(56, y, l.w - 112, l.step, c.bg);
        center(lcd, y + (l.step - 23) / 2, line, c.text);
    }
    choice(4, 0, 3, "Sekunden", o.seconds);
    choice(4, 1, 3, s.paused ? "Weiter" : "Pause", s.paused);
    choice(4, 2, 3, "Aus", false);
}

void close() {
    opened = false;
    calibrating = 0;
    resumeDisplay(pausedOnOpen);
    Serial.println("[touch] closed");
}
void act(Action a) {
    if (a == Close) {
        close();
        return;
    }
    if (a == Nothing) return;
    failed = false;
    if (a >= Clock && a <= Sakura) {
        static const char* commands[] = {"mode=3",  "mode=2",  "mode=0", "style=1",
                                         "style=3", "style=0", "style=2"};
        failed = modes::configure(commands[a - Clock]) != 200;
        dirty = a >= Green;
    } else if (a == Seconds) {
        failed = modes::configure(modes::state.opts.seconds ? "seconds=0" : "seconds=1") != 200;
    } else {
        auto s = device.settings;
        switch (a) {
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
        case Sleep:
            s.power = 0;
            break;
        default:
            return;
        }
        failed = !device.save(s);
        if (!failed && !s.power) close();
    }
}
} // namespace

#ifdef CYD_FACE_TEST
void preview(TFT_eSPI& lcd) {
    draw(lcd, true);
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
    const auto& s = device.settings;
    const auto now = millis();
    if (opened && !s.power) close();
    if (now - last < 9) return opened;
    last = now;
    Point raw{};
    Event e = contact.poll(sample(raw), now);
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
    if (e == Press) {
        fromFace = !opened;
        if (!opened) {
            if (!s.power) {
                auto next = s;
                next.power = 1;
                if (!device.save(next)) return false;
            }
            rotation = s.rotation;
            pausedOnOpen = s.paused;
            failed = false;
            opened = dirty = true;
            Serial.println("[touch] opened");
        } else if (calibrating) {
            if (calibrating == 1) {
                firstTarget = raw;
                calibrating = 2;
            } else {
                Calibration next;
                next.x0 = firstTarget.x;
                next.x1 = raw.x;
                next.y0 = firstTarget.y;
                next.y1 = raw.y;
                failed =
                    !next.valid() || device.nvs.putBytes("touch", &next, sizeof next) != sizeof next;
                if (!failed) calibration = next;
                calibrating = 0;
            }
            dirty = true;
        } else {
            Layout l(lcd.width(), lcd.height());
            act(l.hit(calibration.screen(raw, rotation)));
            repaint = true;
        }
    } else if (e == Hold && fromFace && opened) {
        calibrating = 1;
        started = now;
        dirty = true;
    }
    if (!opened) return false;
    if (dirty || repaint || revision != modes::state.revision || memcmp(&seen, &s, sizeof s)) {
        draw(lcd, dirty || revision != modes::state.revision);
        seen = s;
        revision = modes::state.revision;
        dirty = false;
    }
    return true;
}
} // namespace touch
