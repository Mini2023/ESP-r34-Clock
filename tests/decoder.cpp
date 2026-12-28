#include "../src/media.h"
#include <cassert>
#include <fstream>
#include <vector>
#include <iostream>
#include <random>
#include <thread>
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
// Simulate upload verification while the display consumes another strip. The
// callback must retain exclusive access to its pixels until it returns.
void simultaneousStrips(uint8_t fill) {
    Data bytes{0, 0, 1, 0, 20, 0};
    bytes.resize(26, fill);
    media::Decoder dec;
    dec.info.width = 1;
    dec.frame = 1;
    for (unsigned i = 0; i < 500; ++i) {
        Reader input{bytes};
        dec.mask = 1;
        assert(dec.strip(input, [&](unsigned, unsigned, unsigned, uint16_t* pixels) {
            std::this_thread::yield();
            for (unsigned j = 0; j < media::Rows; ++j) assert(pixels[j] == fill * 257);
        }));
    }
}
int main(int argc, char** argv) {
    assert(argc > 1);
    std::thread verifier(simultaneousStrips, 0xa5);
    simultaneousStrips(0x5a);
    verifier.join();
    std::cout << "Concurrent strips PASS\n";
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
