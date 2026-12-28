#pragma once
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>

namespace dashboard {
constexpr char Host[] = "cyd-display";
constexpr char Local[] = "cyd-display.local";
constexpr unsigned Lifetime = 30 * 24 * 60 * 60;

inline bool authority(const char* actual, const char* expected) {
    size_t n = strlen(expected);
    return !strncasecmp(actual, expected, n) && (!actual[n] || !strcmp(actual + n, ":80"));
}
// Match the actual listening address. A browser Origin must use the same name as Host.
inline bool matches(const char* host, const char* origin, const char* ip, bool home) {
    const char* name = authority(host, ip) ? ip : home && authority(host, Local) ? Local : nullptr;
    return name && (!origin || (!strncasecmp(origin, "http://", 7) && authority(origin + 7, name)));
}

struct Pairing {
    char pin[7] = {};
    uint32_t opened = 0;
    uint8_t attempts = 0;
    bool linked = false;
    void clear() { *this = Pairing{}; }
    void open(uint32_t random, uint32_t now) {
        snprintf(pin, sizeof pin, "%06u", unsigned(random % 1000000));
        opened = now;
        attempts = 5;
        linked = false;
    }
    bool active(uint32_t now) const { return attempts && now - opened < 120000; }
    bool use(const char* value, uint32_t now) {
        if (!active(now) || strlen(value) != 6 || strspn(value, "0123456789") != 6) return false;
        --attempts;
        if (strcmp(value, pin)) return false;
        clear();
        linked = true;
        return true;
    }
};

inline bool cookie(const char* cookies, char (&out)[33]) {
    while (*cookies) {
        while (*cookies == ' ')
            ++cookies;
        const char* end = strchr(cookies, ';');
        size_t n = end ? size_t(end - cookies) : strlen(cookies);
        if (n == 36 && !memcmp(cookies, "cyd=", 4)) {
            memcpy(out, cookies + 4, 32);
            out[32] = 0;
            return strspn(out, "0123456789abcdef") == 32;
        }
        if (!end) break;
        cookies = end + 1;
    }
    return false;
}
inline bool automationCommand(const char* path, const char* body) {
    if (!strcmp(path, "/api/settings"))
        return !strncmp(body, "power=", 6) || !strncmp(body, "brightness=", 11);
    if (!strcmp(path, "/api/mode")) return !strncmp(body, "mode=", 5) || !strncmp(body, "timer=", 6);
    return false;
}
} // namespace dashboard
