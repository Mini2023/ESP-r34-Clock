#include "spotify.h"
#include <cJSON.h>
#include <cstring>
#include <cstdio>

namespace spotify {
namespace {
using Doc = std::unique_ptr<cJSON, decltype(&cJSON_Delete)>;
const auto get = cJSON_GetObjectItemCaseSensitive;
constexpr char Hex[] = "0123456789abcdefABCDEF";
constexpr char Alpha[] = "0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ";
const char* text(const cJSON* node, const char* key) {
    auto field = get(node, key);
    return cJSON_IsString(field) ? field->valuestring : "";
}
bool credential(const char* value, size_t capacity, const char* extra) {
    if (!*value || strnlen(value, capacity) == capacity) return false;
    for (; *value; ++value)
        if (!strchr(Alpha, *value) && !strchr(extra, *value)) return false;
    return true;
}
// Preserve UTF-8 for the browser. Never split the final codepoint or emit control characters.
void append(char* dest, size_t capacity, const char* src) {
    size_t i = strlen(dest);
    while (*src) {
        size_t bytes = 1;
        while ((src[bytes] & 0xc0) == 0x80)
            ++bytes;
        if (i + bytes >= capacity) break;
        if ((unsigned char)*src < 32)
            dest[i++] = ' ';
        else {
            memcpy(dest + i, src, bytes);
            i += bytes;
        }
        src += bytes;
    }
    dest[i] = 0;
}
} // namespace

bool clientId(const char* s) {
    return strlen(s) == 32 && strspn(s, Hex) == 32;
}
bool codeValid(const char* value) {
    return credential(value, 1025, "-._~");
}
bool Grant::valid() const {
    return !client[32] && clientId(client) && credential(refresh, sizeof refresh, "-._~");
}
bool token(const char* data, Grant& grant, Access& access) {
    Doc doc(cJSON_ParseWithOpts(data, nullptr, 1), cJSON_Delete);
    auto root = doc.get();
    auto expires = get(root, "expires_in");
    auto bearer = text(root, "access_token"), refresh = text(root, "refresh_token");
    if (get(root, "error") || !cJSON_IsNumber(expires) || expires->valueint < 60 ||
        expires->valueint > 86400 || !credential(bearer, sizeof access.bearer - 7, "-._~+/="))
        return false;
    if (*refresh) {
        if (!credential(refresh, sizeof grant.refresh, "-._~")) return false;
        strcpy(grant.refresh, refresh);
    }
    if (!grant.valid()) return false;
    snprintf(access.bearer, sizeof access.bearer, "Bearer %s", bearer);
    access.lifetime = (expires->valueint - 30) * 1000u;
    return true;
}

// Both track and album can include hundreds of two-letter country codes.
// Avoid a cJSON node and string allocation per code while TLS is resident.
// Only blank entire, well-formed lists, leaving all other JSON untouched.
void omitMarkets(char* data) {
    constexpr char key[] = "\"available_markets\"";
    auto space = [](char* p) { return p + strspn(p, " \t\r\n"); };
    auto upper = [](char c) { return c >= 'A' && c <= 'Z'; };
    char* cursor = data;
    while ((cursor = strstr(cursor, key))) {
        char* field = cursor;
        cursor += sizeof key - 1;
        if (field > data && field[-1] == '\\') continue;
        char* p = space(cursor);
        if (*p != ':') continue;
        p = space(p + 1);
        if (*p != '[') continue;
        char* begin = p + 1;
        p = space(begin);
        while (*p == '"' && upper(p[1]) && upper(p[2]) && p[3] == '"') {
            p = space(p + 4);
            if (*p == ']') {
                memset(begin, ' ', p - begin);
                cursor = p + 1;
                break;
            }
            if (*p != ',') break;
            p = space(p + 1);
        }
    }
}

Status playback(const char* data, Track& result) {
    Doc doc(cJSON_ParseWithOpts(data, nullptr, 1), cJSON_Delete);
    auto root = doc.get();
    auto playing = get(root, "is_playing"), item = get(root, "item");
    if (!cJSON_IsBool(playing) || get(root, "error")) return Failed;
    if (cJSON_IsNull(item)) return Idle;
    if (!*text(item, "name")) return Failed;
    Track t;
    t.playing = cJSON_IsTrue(playing);
    append(t.title, sizeof t.title, text(item, "name"));
    bool episode = !strcmp(text(item, "type"), "episode");
    auto album = get(item, episode ? "show" : "album");
    auto artists = get(item, "artists");
    const cJSON* entry;
    cJSON_ArrayForEach(entry, artists) {
        auto name = text(entry, "name");
        if (!*name) continue;
        if (t.artist[0]) append(t.artist, sizeof t.artist, ", ");
        append(t.artist, sizeof t.artist, name);
    }
    if (!t.artist[0]) append(t.artist, sizeof t.artist, text(album, "name"));
    const char* id = text(item, "id");
    if (!episode && strlen(id) == 22 && strspn(id, Alpha) == 22) strcpy(t.id, id);
    auto progress = get(root, "progress_ms"), duration = get(item, "duration_ms");
    if (cJSON_IsNumber(progress) && cJSON_IsNumber(duration) && progress->valueint >= 0 &&
        duration->valueint >= progress->valueint) {
        t.duration = duration->valueint;
        t.progress = progress->valueint;
    }
    auto blocked = get(get(root, "actions"), "disallows");
    if (!cJSON_IsTrue(get(get(root, "device"), "is_restricted"))) {
        if (!cJSON_IsTrue(get(blocked, "skipping_prev"))) t.allowed |= Previous;
        if (!cJSON_IsTrue(get(blocked, t.playing ? "pausing" : "resuming"))) t.allowed |= Toggle;
        if (!cJSON_IsTrue(get(blocked, "skipping_next"))) t.allowed |= Next;
    }
    // Only the ID can reach the fixed CDN URL. Prefer the smallest complete thumbnail.
    constexpr char prefix[] = "https://i.scdn.co/image/";
    int best = 1025;
    auto images = get(episode ? item : album, "images");
    cJSON_ArrayForEach(entry, images) {
        auto url = text(entry, "url");
        auto width = get(entry, "width");
        if (strncmp(url, prefix, sizeof prefix - 1)) continue;
        auto hash = url + sizeof prefix - 1;
        int n = cJSON_IsNumber(width) ? width->valueint : 1024;
        if (strlen(hash) == 40 && strspn(hash, Hex) == 40 && n >= int(Side) && n < best) {
            strcpy(t.image, hash);
            best = n;
        }
    }
    result = t;
    return Ready;
}

// The built-in TFT fonts have no Unicode glyphs.
void ascii(const char* utf8, char* out, size_t capacity) {
    size_t i = 0;
    for (auto p = (const unsigned char*)utf8; *p && i + 1 < capacity;) {
        unsigned c = *p++;
        if (c < 128) {
            out[i++] = char(c);
            continue;
        }
        if (c == 0xc3 && *p) {
            const char latin[] = "AAAAAAACEEEEIIIIDNOOOOOxOUUUUYTsaaaaaaaceeeeiiiidnooooo/ouuuuyty";
            const unsigned v = *p;
            if (v >= 128 && v < 192) {
                out[i++] = latin[v - 128];
                if (i + 1 < capacity) {
                    if (v == 159)
                        out[i++] = 's';
                    else if ((v & ~32u) == 132 || (v & ~32u) == 150 || (v & ~32u) == 156)
                        out[i++] = 'e';
                }
            }
        } else
            out[i++] = '?';
        while ((*p & 0xc0) == 0x80)
            ++p;
    }
    out[i] = 0;
}
} // namespace spotify
