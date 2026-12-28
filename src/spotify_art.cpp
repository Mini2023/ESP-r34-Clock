#include "spotify.h"
#include <esp32/rom/tjpgd.h>
#include <cstring>
#ifdef CYD_SPOTIFY_TEST
#include <Arduino.h>
#endif

namespace spotify {
namespace {
struct Decoder {
    const char* data;
    unsigned left;
    uint16_t* pixels;
};
unsigned read(JDEC* jd, uint8_t* buf, unsigned count) {
    auto& d = *static_cast<Decoder*>(jd->device);
    if (count > d.left) count = d.left;
    if (buf) memcpy(buf, d.data, count);
    d.left -= count;
    d.data += count;
    return count;
}
// Sample the complete square from the ROM decoder, including partial edge blocks.
unsigned block(JDEC* jd, void* rgb, JRECT* r) {
    auto& d = *static_cast<Decoder*>(jd->device);
    unsigned size = jd->width, stride = r->right - r->left + 1;
    for (unsigned y = r->top * Side / size; y < Side; ++y) {
        unsigned sy = (y * size + size / 2) / Side;
        if (sy > r->bottom) break;
        if (sy < r->top) continue;
        for (unsigned x = r->left * Side / size; x < Side; ++x) {
            unsigned sx = (x * size + size / 2) / Side;
            if (sx > r->right) break;
            if (sx < r->left) continue;
            auto p = static_cast<uint8_t*>(rgb) + 3 * ((sy - r->top) * stride + sx - r->left);
            d.pixels[y * Side + x] = ((p[0] & 248) << 8) | ((p[1] & 252) << 3) | (p[2] >> 3);
        }
    }
    return 1;
}
} // namespace

const uint16_t* decode(const char* data, unsigned bytes) {
    // Keep this long-lived allocation out of the heap. Placing it between
    // transient JPEG buffers can split the next TLS receive buffer in two.
    static uint16_t pixels[Pixels];
    std::unique_ptr<uint8_t[]> work(new (std::nothrow) uint8_t[4096]);
    JDEC jd{};
    Decoder d{data, bytes, pixels};
    auto result = work ? jd_prepare(&jd, read, work.get(), 4096, &d) : JDR_MEM1;
    if (result == JDR_OK && jd.width == jd.height && jd.width >= Side && jd.width <= 1024)
        result = jd_decomp(&jd, block, 0);
    else if (result == JDR_OK)
        result = JDR_FMT1;
#ifdef CYD_SPOTIFY_TEST
    Serial.printf("[spotify-test] JPEG %ux%u status=%d heap=%u max=%u\n", jd.width, jd.height, result,
                  ESP.getFreeHeap(), ESP.getMaxAllocHeap());
#endif
    if (result != JDR_OK) return nullptr;
    return pixels;
}
} // namespace spotify
