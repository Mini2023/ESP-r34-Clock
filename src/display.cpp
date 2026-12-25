#include "device.h"
#include "modes.h"
#include "theme.h"
#include "touch.h"
#include "mode_state.h"

namespace {
TFT_eSPI panel;
media::Decoder decoder;
Reader stream;
bool reset = true, still = false;
uint16_t seekFrame = 0;
// Remaining GIF time in hundredths of a millisecond at normal speed.
// A pause freezes even long delays and speed changes take effect immediately.
uint32_t lastTick = 0, remaining = 0;
int brightness = -1, power = -1, rotation = -1, inversion = -1;
constexpr int Backlight = 21;

void message(int y, const String& text, uint16_t color, int font = 2) {
    panel.setTextColor(color, TFT_BLACK);
    panel.drawCentreString(text, panel.width() / 2, y, font);
}

// A change between landscape and portrait fits the old canvas inside the new
// one. The inverse mapping keeps neighbouring delta rectangles aligned.
void draw(unsigned x, unsigned y, unsigned width, uint16_t* pixels) {
    if (panel.width() == decoder.info.width) {
        panel.pushImage(x, y, width, media::Rows, pixels);
        return;
    }
    auto edge = [](unsigned a) { return (a * 3 + 3) / 4; };
    const int dx = (panel.width() - edge(decoder.info.width)) / 2;
    const int dy = (panel.height() - edge(decoder.info.height)) / 2;
    uint16_t line[240];
    unsigned n = edge(x + width) - edge(x);
    if (!n) return;
    for (unsigned j = edge(y); j < edge(y + media::Rows); ++j) {
        auto row = pixels + (j * 4 / 3 - y) * width;
        for (unsigned i = 0; i < n; ++i)
            line[i] = row[(i + edge(x)) * 4 / 3 - x];
        panel.pushImage(dx + edge(x), dy + j, n, 1, line);
    }
}

void error() {
    stream.file.close();
    device.fault = true;
    still = true;
    panel.fillScreen(TFT_BLACK);
    message(panel.height() / 2, "Lesefehler - erneut hochladen", TFT_ORANGE);
    Serial.println("[LCD] media read failed");
}
} // namespace

void initDisplay() {
    for (int pin : {4, 16, 17}) {
        pinMode(pin, OUTPUT);
        digitalWrite(pin, HIGH);
    }
    ledcSetup(0, 12000, 8);
    ledcAttachPin(Backlight, 0);
    ledcWrite(0, 0);
    touch::init();
    panel.init();
    panel.setRotation((1 + device.settings.rotation) % 4);
    panel.setSwapBytes(true);
    panel.invertDisplay(device.settings.invert);
    panel.fillScreen(TFT_BLACK);
    ledcWrite(0, device.settings.power ? (device.settings.brightness * 255 + 50) / 100 : 0);
    Serial.printf("[LCD] ILI ID %02x%02x, %dx%d\n", panel.readcommand8(0xd3, 2),
                  panel.readcommand8(0xd3, 3), panel.width(), panel.height());
}

void showAddress(bool starting) {
    const theme::Colors c(modes::state.style);
    panel.fillScreen(c.bg);
    const int x = panel.width() / 2, y = panel.height() / 2;
    theme::star(panel, x - 24, y - 94, c.text);
    theme::star(panel, x + 24, y - 94, c.text);
    theme::star(panel, x, y - 94, theme::Gold);
    theme::center(panel, y - 75, ApName, c.text, 4);
    theme::board(panel, x - 98, y - 40, 196, 42, TFT_WHITE);
    theme::center(panel, y - 32, WiFi.softAPIP().toString().c_str(), theme::Ink, 4);
    if (WiFi.isConnected()) {
        theme::center(panel, y + 18, "WLAN", c.text);
        theme::center(panel, y + 37, WiFi.localIP().toString().c_str(), c.text, 4);
    }
    theme::center(panel, y + 80,
                  starting              ? "Wird gestartet ..."
                  : !device.mounted     ? "Speicherfehler"
                  : device.fault        ? "Datei defekt - neu hochladen"
                  : device.current.size ? "Medium geladen"
                  : device.sd           ? "SD bereit zum Upload"
                                        : "Bereit zum Upload",
                  c.text);
}

void reloadDisplay() {
    seekFrame = 0;
    stream.file.close();
    reset = true;
}

// GIF deltas depend on previous frames. Recreate a paused image in bounded
// steps after the menu has covered it, skipping delays up to that frame.
void resumeDisplay(bool pausedOnOpen) {
    bool restore = !reset && (pausedOnOpen || device.settings.paused) &&
                   modes::active() == modes::Media && device.current.frames > 1 && !device.fault;
    reloadDisplay();
    if (restore) seekFrame = decoder.frame;
}

void displayTick(bool starting) {
    Lock lock(device.mutex);
    const Settings& s = device.settings;
    if (inversion != s.invert) panel.invertDisplay(inversion = s.invert);
    if (power != s.power || brightness != s.brightness) {
        power = s.power;
        brightness = s.brightness;
        panel.writecommand(power ? TFT_DISPON : TFT_DISPOFF);
        ledcWrite(0, power ? (brightness * 255 + 50) / 100 : 0);
    }
    uint32_t now = millis(), elapsed = now - lastTick;
    lastTick = now;

    if (rotation != s.rotation) {
        rotation = s.rotation;
        panel.setRotation((1 + rotation) % 4);
        reloadDisplay();
    }
    static bool skipSplash = false, hadLan = false;
    if (touch::tick(panel)) {
        skipSplash = true;
        return;
    }
    if (!power) return;
    if (starting && !skipSplash) {
        if (hadLan != WiFi.isConnected()) {
            hadLan = WiFi.isConnected();
            showAddress();
        }
        return;
    }
    if (modes::active() != modes::Media) {
        modes::render(panel, reset);
        reset = false;
        return;
    }
    if (reset) {
        reset = false;
        still = !device.current.size;
        if (still) {
            showAddress();
            return;
        }
        panel.fillScreen(TFT_BLACK);
        stream.file = openMedia();
        if (!stream.file || !decoder.header(stream)) {
            error();
            return;
        }
        remaining = 0;
    }
    if (still) return;
    if (!s.paused) {
        const uint32_t step = std::min(elapsed, uint32_t(10000000)) * s.speed;
        remaining = step >= remaining ? 0 : remaining - step;
    }
    if (!decoder.mask) {
        if (decoder.frame >= seekFrame) {
            seekFrame = 0;
            if (decoder.frame && (s.paused || remaining)) return;
        }
        if (decoder.frame == decoder.info.frames) {
            if (!stream.file.seek(16)) {
                error();
                return;
            }
            decoder.frame = 0;
        }
        if (!decoder.beginFrame(stream)) {
            error();
            return;
        }
        remaining = std::max(uint32_t(s.speed * 10U), uint32_t(decoder.delayCs * 1000U));
    }
    // Never wait for a frame deadline here. Bound the work per loop pass.
    uint32_t start = micros();
    while (decoder.mask && micros() - start < 7000) {
        if (!decoder.strip(stream, draw)) {
            error();
            return;
        }
    }
#ifdef CYD_SELFTEST
    if (!decoder.mask && decoder.frame == 1 && panel.width() == 320) {
        Serial.printf("[TEST] TFT readback %04x %04x %04x frame=%u of %u ms=%lu\n",
                      panel.readPixel(70, 120), panel.readPixel(130, 120), panel.readPixel(200, 120),
                      decoder.frame, decoder.info.frames, millis());
    }
#endif
    if (!decoder.mask && decoder.info.frames == 1) {
        still = true;
        stream.file.close();
    }
}

#ifdef CYD_FACE_TEST
#include "../tests/capture.h"
#endif
