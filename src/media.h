#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <mutex>

// The browser renders into RGB565. Each strip is independent, including its
// dictionary, so the same bounded decoder serves validation and playback.
namespace media {
constexpr unsigned Rows = 10, Pixels = 320 * Rows;
constexpr uint16_t MaxFrames = 1500;
struct Info {
    uint32_t crc = 0;
    uint16_t width = 0, height = 0, frames = 0;
    uint8_t kind = 0, fit = 0;
    uint32_t size = 0;
};

inline uint16_t word(const uint8_t* b) {
    return b[0] | (b[1] << 8);
}
inline uint32_t dword(const uint8_t* b) {
    return word(b) | (uint32_t(word(b + 2)) << 16);
}

// Control 0..127: 1..128 literal words. 128..255: 3..130 words copied
// from a preceding, possibly overlapping, range. Distances are in pixels.
inline bool expand(const uint8_t* src, unsigned length, uint16_t* dst, unsigned count) {
    unsigned p = 0, out = 0;
    while (p < length) {
        const unsigned op = src[p++];
        if (op < 128) {
            unsigned n = op + 1;
            if (n > count - out || 2 * n > length - p) return false;
            memcpy(dst + out, src + p, 2 * n);
            out += n;
            p += 2 * n;
        } else {
            unsigned n = op - 125;
            if (n > count - out || length - p < 2) return false;
            const unsigned distance = word(src + p);
            p += 2;
            if (!distance || distance > out) return false;
            while (n--) {
                dst[out] = dst[out - distance];
                ++out;
            }
        }
    }
    return out == count;
}

template <class Reader> bool readInfo(Reader& in, Info& info) {
    uint8_t b[16];
    if (!in.take(b, sizeof b) || memcmp(b, "CYD1", 4)) return false;
    info.crc = dword(b + 4);
    info.width = word(b + 8);
    info.height = word(b + 10);
    info.frames = word(b + 12);
    info.kind = b[14];
    info.fit = b[15];
    return ((info.width == 320 && info.height == 240) || (info.width == 240 && info.height == 320)) &&
           info.frames && info.frames <= MaxFrames && info.kind >= 1 && info.kind <= 4 &&
           (info.kind == 3 || info.frames == 1) && info.fit <= 2;
}

// A strip has no dependencies on earlier strips. Share only the scratch space,
// never the decoder state, so idle media playback doesn't reserve a second
// 12,800 byte work area while the data task needs contiguous TLS buffers.
struct Scratch {
    std::mutex mutex;
    uint16_t rgb[Pixels];
    uint8_t packed[Pixels * 2];
};
inline Scratch& scratch() {
    static Scratch buffer;
    return buffer;
}

struct Decoder {
    Info info;
    uint32_t mask = 0;
    uint16_t delayCs = 0, frame = 0;

    // Reader must implement bool take(void*, size_t). Little-endian targets.
    template <class Reader> bool header(Reader& in) {
        mask = frame = 0;
        return readInfo(in, info);
    }

    template <class Reader> bool beginFrame(Reader& in) {
        uint8_t b[6];
        if (mask || frame >= info.frames || !in.take(b, sizeof b)) return false;
        delayCs = word(b);
        mask = dword(b + 2);
        const uint32_t all = info.height == 240 ? 0x00ffffffUL : 0xffffffffUL;
        if ((mask & ~all) || (!frame && mask != all)) return false;
        ++frame;
        return true;
    }

    template <class Reader, class Draw> bool strip(Reader& in, Draw draw) {
        uint8_t b[6];
        if (!mask || !in.take(b, sizeof b)) return false;
        const unsigned y = __builtin_ctz(mask) * Rows;
        const unsigned x = word(b), width = word(b + 2), length = word(b + 4);
        const unsigned n = width * Rows;
        if (!width || x + width > info.width || (frame == 1 && width != info.width) || !length ||
            length > n * 2)
            return false;
        auto& work = scratch();
        std::lock_guard<std::mutex> guard(work.mutex);
        auto rgb = work.rgb;
        auto packed = work.packed;
        if (length == n * 2) {
            if (!in.take(rgb, length)) return false;
        } else if (!in.take(packed, length) || !expand(packed, length, rgb, n))
            return false;
        draw(x, y, width, rgb);
        mask &= mask - 1;
        return true;
    }
};
} // namespace media
