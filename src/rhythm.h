#pragma once
#include "desk.h"
#include "modes.h"

namespace rhythm {
// Quarter-hour slots in the selected civil time zone. The range is half open.
struct Schedule {
    uint8_t enabled = 0, start = 88, end = 28, level = 4;
    bool valid() const {
        return enabled <= 1 && start < 96 && end < 96 && start != end && level >= 1 && level <= 30;
    }
    bool active(int slot) const {
        if (!enabled || slot < 0 || slot >= 96) return false;
        return start < end ? slot >= start && slot < end : slot >= start || slot < end;
    }
    unsigned target(unsigned day, int slot) const { return active(slot) && day > level ? level : day; }
    bool parse(const char* body) {
        // enabled,start,end,level. Validate the entire schedule before saving it.
        unsigned numbers[4];
        for (unsigned i = 0; i < 4; i++) {
            const size_t n = strspn(body, "0123456789");
            if (n < 1 || n > 2 || body[n] != (i == 3 ? '\0' : ',')) return false;
            numbers[i] = body[0] - '0';
            if (n == 2) numbers[i] = numbers[i] * 10 + body[1] - '0';
            body += n + (i != 3);
        }
        Schedule next;
        next.enabled = numbers[0];
        next.start = numbers[1];
        next.end = numbers[2];
        next.level = numbers[3];
        if (!next.valid()) return false;
        *this = next;
        return true;
    }
};
inline int slot(time_t now, bool utc) {
    if (!modes::validTime(now)) return -1;
    tm local{};
    modes::civil(now, utc, local);
    return local.tm_hour * 4 + local.tm_min / 15;
}
inline uint8_t phase(int slot) {
    return slot < 0 ? 1 : slot < 24 || slot >= 84 ? 3 : slot < 36 ? 0 : slot < 68 ? 1 : 2;
}
// Move one 8-bit PWM step per 12 ms for a full-range fade in ~3 s.
// Short manual adjustments stay responsive and elapsed time survives millis wrap.
struct Fade {
    uint32_t last = 0;
    int duty = 0;
    bool step(int target, uint32_t now) {
        uint32_t delta = now - last;
        if (target == duty) {
            last = now;
            return false;
        }
        if (!target) {
            duty = 0;
            last = now;
            return true;
        }
        if (delta < 12) return false;
        int n = delta / 12;
        last = now - delta % 12;
        if (duty < target)
            duty += n < target - duty ? n : target - duty;
        else
            duty -= n < duty - target ? n : duty - target;
        return true;
    }
};
} // namespace rhythm
