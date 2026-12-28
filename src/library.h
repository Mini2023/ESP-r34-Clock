#pragma once
#include <stdint.h>
#include <string.h>
#include <strings.h>

namespace media {
// Slot 0 is the pre-library current.cyd. Compact occupancy map, no file handles.
struct Library {
    static constexpr unsigned Slots = 1000;
    uint8_t present[Slots / 8] = {};
    uint8_t unreadable[Slots / 8] = {}; // never overwrite a failed file
    unsigned slot = 0, count = 0;
    uint32_t elapsed = 0;
    unsigned cycle = 0;

    static int identify(const char* name) {
        if (!strcasecmp(name, "current.cyd")) return 0;
        if (strlen(name) != 11 || strncasecmp(name, "clip", 4) || strcasecmp(name + 7, ".cyd"))
            return -1;
        int n = 0;
        for (int i = 4; i < 7; ++i) {
            if (name[i] < '0' || name[i] > '9') return -1;
            n = n * 10 + name[i] - '0';
        }
        return n ? n : -1;
    }
    bool has(unsigned id) const { return id < Slots && (present[id / 8] & (1 << (id % 8))); }
    void add(unsigned id) {
        if (id >= Slots || has(id)) return;
        present[id / 8] |= 1 << (id % 8);
        ++count;
    }
    void skip(unsigned id) {
        if (!has(id)) return;
        present[id / 8] &= ~(1 << (id % 8));
        unreadable[id / 8] |= 1 << (id % 8);
        --count;
    }
    unsigned vacant() const {
        for (unsigned i = 0; i < Slots; ++i)
            if (!has(i) && !(unreadable[i / 8] & (1 << (i % 8)))) return i;
        return Slots;
    }
    unsigned ordinal() const {
        unsigned n = 0;
        for (unsigned i = 0; i <= slot && i < Slots; ++i)
            n += has(i);
        return n;
    }
    unsigned find(unsigned n) const {
        if (n)
            for (unsigned i = 0; i < Slots; ++i)
                if (has(i) && !--n) return i;
        return Slots;
    }
    unsigned neighbor(bool forward) const {
        unsigned id = slot;
        for (unsigned i = 0; i < Slots; ++i) {
            id = (id + (forward ? 1 : Slots - 1)) % Slots;
            if (has(id)) return id;
        }
        return Slots;
    }
    static bool validCycle(unsigned n) { return !n || n == 15 || n == 30 || n == 60 || n == 300; }
    unsigned nextCycle() const {
        return !cycle ? 15 : cycle == 15 ? 30 : cycle == 30 ? 60 : cycle == 60 ? 300 : 0;
    }
    bool advance(uint32_t delta) {
        if (!cycle || count < 2) return false;
        elapsed += delta;
        if (elapsed < cycle * 1000U) return false;
        elapsed = 0;
        return true;
    }
};
} // namespace media
