#pragma once
#include "dashboard.h"
#include "device.h"
#include "modes.h"
#include <mbedtls/sha256.h>

// Owned only by the single HTTP server task. Credentials never enter the
// status payload. NVS contains hashes of random tokens, not browser cookies.
namespace dashboard {
struct Digest {
    uint8_t bytes[32] = {};
    void set(const char* token) {
        mbedtls_sha256_ret(reinterpret_cast<const uint8_t*>(token), 32, bytes, 0);
    }
    bool present() const {
        const Digest blank{};
        return memcmp(bytes, blank.bytes, sizeof bytes) != 0;
    }
    bool matches(const char* token) const {
        if (strlen(token) != 32 || !present()) return false;
        Digest supplied;
        supplied.set(token);
        return !memcmp(bytes, supplied.bytes, sizeof bytes);
    }
};
inline void generate(char (&token)[33]) {
    uint8_t bytes[16];
    esp_fill_random(bytes, sizeof bytes);
    for (size_t i = 0; i < sizeof bytes; i++)
        snprintf(token + 2 * i, 3, "%02x", bytes[i]);
}
struct Session {
    Digest digest;
    uint32_t expires = 0;
};
struct Sessions {
    Session clients[4];
    Digest automation;
    uint8_t next = 0;
    void load() {
        auto& store = device.nvs;
        if (!store.isKey("dashboard") || store.getBytesLength("dashboard") != sizeof *this ||
            store.getBytes("dashboard", this, sizeof *this) != sizeof *this || next >= 4)
            *this = Sessions{};
        // Sessions established without a synced clock are valid until reset.
        for (auto& c : clients)
            if (!c.expires) c = Session{};
    }
    bool save(const Sessions& updated) {
        if (device.nvs.putBytes("dashboard", &updated, sizeof updated) != sizeof updated) return false;
        *this = updated;
        return true;
    }
    int find(const char* cookies) const {
        char token[33];
        if (!cookie(cookies, token)) return -1;
        auto now = time(nullptr);
        for (int i = 0; i < 4; i++) {
            const auto& c = clients[i];
            if ((!c.expires || (modes::validTime(now) && now < c.expires)) && c.digest.matches(token))
                return i;
        }
        return -1;
    }
    bool add(const char* token, int index) {
        auto update = *this;
        if (index < 0) {
            index = next;
            for (int i = 0; i < 4; ++i)
                if (!clients[i].digest.present()) {
                    index = i;
                    break;
                }
            update.next = (index + 1) % 4;
        }
        auto& c = update.clients[index];
        c.digest.set(token);
        auto now = time(nullptr);
        c.expires = modes::validTime(now) ? uint32_t(now) + Lifetime : 0;
        return save(update);
    }
};
} // namespace dashboard
