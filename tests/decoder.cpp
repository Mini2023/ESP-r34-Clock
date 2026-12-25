#include "../src/media.h"
#include <cassert>
#include <fstream>
#include <vector>
#include <iostream>
#include <random>
#include <zlib.h>

using Data = std::vector<uint8_t>;
struct Reader {
    const Data& data;
    size_t off = 0;
    bool take(void* dst, size_t size) {
        if (size > data.size() - off) return false;
        memcpy(dst, data.data() + off, size);
        off += size;
        return true;
    }
};
bool decode(const Data& data, bool verbose = false) {
    media::Decoder dec;
    Reader r{data};
    if (!dec.header(r)) return false;
    auto& h = dec.info;
    uint16_t screen[320 * 240];
    unsigned sum = 0;
    for (unsigned f = 0; f < h.frames; ++f) {
        if (!dec.beginFrame(r)) return false;
        sum += dec.delayCs;
        while (dec.mask) {
            if (!dec.strip(r, [&](unsigned x, unsigned y, unsigned w, uint16_t* p) {
                    for (unsigned j = 0; j < 10; j++)
                        memcpy(screen + (y + j) * h.width + x, p + j * w, 2 * w);
                }))
                return false;
        }
    }
    if (r.off != data.size() || h.crc != crc32(0, data.data() + 8, data.size() - 8)) return false;
    if (verbose && h.frames == 16 && h.width == 320) {
        assert(sum == 137);
        assert(screen[120 * 320 + 70] == 0xf800 && screen[120 * 320 + 130] == 0x07e0 &&
               screen[120 * 320 + 200] == 31);
    }
    if (verbose)
        std::cout << h.width << 'x' << h.height << " frames=" << h.frames << " delay=" << sum
                  << "cs OK\n";
    return true;
}
int main(int argc, char** argv) {
    assert(argc > 1);
    std::mt19937 rng(1234);
    for (int i = 1; i < argc; i++) {
        std::ifstream file(argv[i], std::ios::binary);
        Data bytes(std::istreambuf_iterator<char>{file}, {});
        assert(decode(bytes, true));
        for (int j = 0; j < 200; j++) {
            auto bad = bytes;
            bad[rng() % bad.size()] ^= (1u << (rng() % 8));
            assert(!decode(bad));
            bad.resize(rng() % bad.size());
            assert(!decode(bad));
        }
    }
    std::cout << "Mutation/truncation PASS\n";
}
