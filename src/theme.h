#pragma once
#include "harbor.h"
#include "mode_state.h"
#include <TFT_eSPI.h>

namespace theme {
constexpr uint16_t Ink = 0x10c4, Gold = 0xfece;
struct Colors {
    uint16_t bg, text, accent;
    Colors(modes::PixelStyle style) {
        if (style == modes::Coast) {
            bg = harbor::color(modes::state.daypart, 0);
            text = modes::state.daypart == 3 ? 0xffff : Ink;
            accent = modes::state.daypart == 2 ? 0x8029 : 0x19ed;
            return;
        }
        bg = signs::background(style, 0);
        text = (style == modes::NightSky || style == modes::Aurora) ? 0xffff : Ink;
        accent = style == modes::White     ? 0x2147
                 : style == modes::Classic ? 0x2b6b
                 : style == modes::Blue    ? 0x0238
                 : style == modes::Aurora  ? 0x0370
                 : style == modes::Clouds  ? 0x3a57
                 : style == modes::Sakura  ? 0x88af
                                           : 0x4ab4;
    }
};
inline void board(TFT_eSPI& lcd, int x, int y, int w, int h, uint16_t fill) {
    lcd.fillRect(x + 2, y + 3, w, h, Ink);
    lcd.fillRect(x, y, w, h, Ink);
    lcd.fillRect(x + 2, y + 2, w - 4, h - 4, fill);
}
inline void center(TFT_eSPI& lcd, int y, const char* text, uint16_t color, uint8_t font = 2) {
    lcd.setTextColor(color);
    lcd.drawCentreString(text, lcd.width() / 2, y, font);
}
inline void star(TFT_eSPI& lcd, int x, int y, uint16_t color) {
    lcd.fillRect(x - 1, y - 5, 3, 11, color);
    lcd.fillRect(x - 5, y - 1, 11, 3, color);
    lcd.fillRect(x - 3, y - 3, 7, 7, color);
}
} // namespace theme
