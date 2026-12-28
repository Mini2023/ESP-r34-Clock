#include "desk.h"
#include <cJSON.h>
#include <cstdio>
#include <memory>

namespace desk {
namespace {
bool safe(const char* text, const char* extras) {
    if (!*text) return false;
    for (; *text; text++) {
        char c = *text;
        if ((c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
            strchr(extras, c))
            continue;
        return false;
    }
    return true;
}
bool field(const char*& p, char* dest, size_t capacity) {
    if (!p) return false;
    const char* end = strchr(p, '\n');
    size_t size = end ? size_t(end - p) : strlen(p);
    if (!size || size >= capacity) return false;
    memcpy(dest, p, size);
    dest[size] = 0;
    p = end ? end + 1 : nullptr;
    return true;
}
} // namespace

bool Counter::valid() const {
    if (target[sizeof target - 1] || client[sizeof client - 1] || secret[sizeof secret - 1])
        return false;
    switch (source) {
    case Unset:
        return !target[0] && !client[0] && !secret[0];
    case Github: {
        const char* sep = strchr(target, '/');
        return !client[0] && !secret[0] && sep && sep != target && sep - target <= 39 &&
               strlen(sep + 1) <= 100 && safe(target, "-/._") && safe(sep + 1, "-._") &&
               target[0] != '.' && strcmp(sep + 1, ".") && strcmp(sep + 1, "..");
    }
    case Bitcoin:
        return !client[0] && !secret[0] && (!strcmp(target, "EUR") || !strcmp(target, "USD"));
    case Youtube:
        return !client[0] && safe(secret, "-_") &&
               (target[0] == '@'
                    ? strlen(target) <= 31 && safe(target + 1, "-_.")
                    : !strncmp(target, "UC", 2) && strlen(target) == 24 && safe(target, "-_"));
    case Twitch:
        return safe(client, "-_") && safe(secret, "-._~") && strlen(target) <= 20 && target[0] != '0' &&
               *target && strspn(target, "0123456789") == strlen(target);
    default:
        return false;
    }
}

bool counterConfig(const char* value, Counter& config) {
    Counter next;
    if (strcmp(value, "0")) {
        if (*value < '1' || *value > '4' || value[1] != '\n') return false;
        next.source = Source(*value - '0');
        value += 2;
        if (!field(value, next.target, sizeof next.target)) return false;
        if (next.source == Twitch && !field(value, next.client, sizeof next.client)) return false;
        if ((next.source == Youtube || next.source == Twitch) &&
            !field(value, next.secret, sizeof next.secret))
            return false;
        if (value || !next.valid()) return false;
    }
    config = next;
    return true;
}

bool counterUrl(const Counter& config, char* out, size_t capacity) {
    if (!config.valid()) return false;
    int len;
    switch (config.source) {
    case Github:
        len = snprintf(out, capacity, "https://api.github.com/repos/%s", config.target);
        break;
    case Bitcoin:
        len = snprintf(out, capacity, "https://mempool.space/api/v1/prices");
        break;
    case Youtube:
        len = snprintf(out, capacity,
                       "https://www.googleapis.com/youtube/v3/channels?part=statistics&%s=%s",
                       config.target[0] == '@' ? "forHandle" : "id", config.target);
        break;
    case Twitch:
        len = snprintf(out, capacity,
                       "https://api.twitch.tv/helix/channels/followers?broadcaster_id=%s&first=1",
                       config.target);
        break;
    default:
        return false;
    }
    return len > 0 && size_t(len) < capacity;
}

bool parseCounter(const Counter& config, const char* json, uint32_t& result) {
    std::unique_ptr<cJSON, decltype(&cJSON_Delete)> doc(cJSON_ParseWithOpts(json, nullptr, 1),
                                                        cJSON_Delete);
    auto get = cJSON_GetObjectItemCaseSensitive;
    if (!cJSON_IsObject(doc.get()) || get(doc.get(), "error")) return false;
    if (config.source == Youtube) {
        auto row = cJSON_GetArrayItem(get(doc.get(), "items"), 0);
        auto stats = get(row, "statistics");
        auto count = get(stats, "subscriberCount");
        if (!cJSON_IsString(count) || cJSON_IsTrue(get(stats, "hiddenSubscriberCount"))) return false;
        unsigned n;
        if (!decimal(count->valuestring, UINT32_MAX, n)) return false;
        result = n;
        return true;
    }
    const char* key = config.source == Github    ? "stargazers_count"
                      : config.source == Bitcoin ? config.target
                                                 : "total";
    auto count = get(doc.get(), key);
    if (!config.source || !cJSON_IsNumber(count)) return false;
    double n = count->valuedouble;
    if (!(n >= 0 && n <= UINT32_MAX) || n != uint32_t(n) || (config.source == Bitcoin && !n))
        return false;
    result = uint32_t(n);
    return true;
}
} // namespace desk
