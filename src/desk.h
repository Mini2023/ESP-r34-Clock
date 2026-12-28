#pragma once
#include "i18n.h"
#include <stdint.h>
#include <stddef.h>
#include <string.h>

namespace desk {
inline bool decimal(const char* text, unsigned limit, unsigned& result) {
    if (!*text) return false;
    uint64_t n = 0;
    for (; *text; text++) {
        if (*text < '0' || *text > '9') return false;
        n = n * 10 + (*text - '0');
        if (n > limit) return false;
    }
    result = n;
    return true;
}

enum Phase { Ready, Running, Paused, Done };
struct Pomodoro {
    uint8_t minutes[2] = {25, 5};
    bool rest = false;
    Phase phase = Ready;
    uint32_t duration = 25 * 60000, remaining = 25 * 60000, previous = 0, celebration = 0;
    static constexpr unsigned FinishMs = 2400;

    // Advance on the monotonic clock, even with display off or another face active.
    bool tick(uint32_t now) {
        uint32_t delta = now - previous;
        previous = now;
        celebration = delta < celebration ? celebration - delta : 0;
        if (phase != Running) return false;
        if (delta < remaining) {
            remaining -= delta;
            return false;
        }
        remaining = 0;
        phase = Done;
        celebration = FinishMs;
        return true;
    }
    void reset() {
        phase = Ready;
        duration = remaining = minutes[rest] * 60000U;
        celebration = 0;
    }
    bool command(const char* action, uint32_t now) {
        tick(now);
        if (!strcmp(action, "reset")) {
            rest = false;
            reset();
        } else if (!strcmp(action, "start") && (phase == Ready || phase == Paused)) {
            phase = Running;
        } else if (!strcmp(action, "pause") && phase == Running) {
            phase = Paused;
        } else if (!strcmp(action, "next") && phase == Done) {
            rest = !rest;
            reset();
            phase = Running;
        } else
            return false;
        return true;
    }
    unsigned seconds() const { return (remaining + 999) / 1000; }
    const char* action() const { return phase == Done ? "next" : phase == Running ? "pause" : "start"; }
    const char* label() const {
        return phase == Done      ? (rest ? ui::startFocus() : ui::startRest())
               : phase == Running ? ui::hold
               : phase == Paused  ? ui::resume()
                                  : ui::start;
    }
};

struct Pc {
    unsigned cpu = 0, ram = 0;
    int gpu = -1; // A missing measurement must not look like an idle GPU.
    uint32_t stamp = 0;
    bool online = false;
    bool expire(uint32_t now) {
        if (!online || now - stamp < 6000) return false;
        online = false;
        return true;
    }
};
// A malformed or oversized line is discarded through the next newline.
struct SerialInput {
    char line[20];
    size_t used = 0;
    bool push(char ch, Pc& pc, uint32_t now) {
        if (ch != '\n') {
            if (ch == 0) used = sizeof line;
            if (used < sizeof line) line[used++] = ch;
            return false;
        }
        size_t n = used;
        used = 0;
        if (n >= sizeof line || n < 7) return false;
        if (line[n - 1] == '\r') --n;
        line[n] = 0;
        if (strncmp(line, "CYD ", 4)) return false;
        char* sep = strchr(line + 4, ' ');
        if (!sep) return false;
        *sep++ = 0;
        char* graphics = strchr(sep, ' ');
        if (graphics) *graphics++ = 0;
        unsigned cpu, ram, gpu;
        if (graphics && !decimal(graphics, 100, gpu)) return false;
        if (!decimal(line + 4, 100, cpu) || !decimal(sep, 100, ram)) return false;
        pc.cpu = cpu;
        pc.ram = ram;
        pc.gpu = graphics ? int(gpu) : -1;
        pc.online = true;
        pc.stamp = now;
        return true;
    }
};

enum Source : uint8_t { Unset, Github, Bitcoin, Youtube, Twitch };
struct Counter {
    Source source = Unset;
    char target[145] = {};
    char client[65] = {};
    char secret[129] = {};
    bool valid() const;
};
bool counterConfig(const char* value, Counter& config);
bool counterUrl(const Counter& config, char* out, size_t capacity);
bool parseCounter(const Counter& config, const char* json, uint32_t& result);
} // namespace desk
