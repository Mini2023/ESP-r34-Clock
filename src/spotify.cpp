#include "device.h"
#include "mode_state.h"
#include "https.h"
#include "spotify.h"
#include "spotify_ca.h"
#include <mbedtls/base64.h>
#include <mbedtls/sha256.h>

namespace spotify {
Player player;
namespace {
constexpr char Key[] = "spotify";
constexpr char Redirect[] = "http%3A%2F%2F127.0.0.1%3A43821%2Fcallback";
constexpr char Base[] = "https://api.spotify.com/v1/me/player";
struct Pairing {
    char client[33] = {}, state[33] = {}, verifier[65] = {};
    uint32_t started = 0;
};
Pairing pairing;
Grant saved;
std::unique_ptr<char[]> exchange;
bool linking = false, sent = false;
Recovery recovery;
uint32_t generation = 0, due = 0, artDue = 0, blockedAt = 0, backoff = 0;

void clearTrack() {
    player.track = {};
    player.art = nullptr;
    player.pending = None;
    sent = false;
    recovery.reset();
    artDue = 0;
}
void change(Status s) {
    if (s != player.status) {
        player.status = s;
        ++modes::state.revision;
    }
    if (s != Ready) clearTrack();
}
void releaseButton() {
    player.pending = None;
    sent = false;
    ++modes::state.revision;
}
void failedRead(uint32_t now, bool idle = false) {
    uint32_t wait = idle && player.status != Ready ? 0 : recovery.retry(idle);
    if (!wait) {
        change(idle ? Idle : Failed);
        due = now + 15000;
        return;
    }
    // Keep the last track, its cover and the controls available during brief interruptions.
    due = now + wait;
}
void randomHex(char* dest, unsigned bytes) {
    for (unsigned i = 0; i < bytes; i += 4)
        snprintf(dest + 2 * i, 9, "%08x", esp_random());
}
// Only the challenge leaves the board. The browser relays the one-time callback.
bool begin(const char* client, char* reply, size_t capacity) {
    if (!clientId(client) || linking || saved.client[0]) return false;
    Pairing p;
    strcpy(p.client, client);
    randomHex(p.state, 16);
    randomHex(p.verifier, 32);
    unsigned char hash[32], challenge[45];
    size_t n;
    if (mbedtls_sha256_ret((uint8_t*)p.verifier, 64, hash, 0) ||
        mbedtls_base64_encode(challenge, sizeof challenge, &n, hash, sizeof hash))
        return false;
    for (size_t i = 0; i < n; ++i) {
        if (challenge[i] == '+') challenge[i] = '-';
        if (challenge[i] == '/') challenge[i] = '_';
        if (challenge[i] == '=') challenge[i] = 0;
    }
    int len = snprintf(
        reply, capacity,
        "https://accounts.spotify.com/authorize?response_type=code&client_id=%s&redirect_uri=%s"
        "&scope=user-read-playback-state%%20user-modify-playback-state&state=%s"
        "&code_challenge_method=S256&code_challenge=%s",
        client, Redirect, p.state, challenge);
    if (len <= 0 || size_t(len) >= capacity) return false;
    p.started = millis();
    pairing = p;
    return true;
}
bool finish(const char* value) {
    if (!pairing.state[0] || millis() - pairing.started >= 300000 ||
        strncmp(value, pairing.state, 32) || value[32] != '\n' || !codeValid(value + 33) || linking ||
        !WiFi.isConnected())
        return false;
    exchange.reset(new (std::nothrow) char[1400]);
    if (!exchange) return false;
    snprintf(exchange.get(), 1400,
             "grant_type=authorization_code&client_id=%s&code=%s"
             "&redirect_uri=%s&code_verifier=%s",
             pairing.client, value + 33, Redirect, pairing.verifier);
    pairing.state[0] = 0;
    pairing.verifier[0] = 0;
    ++generation;
    linking = true;
    change(Loading);
    return true;
}
void throttle(const https::Response& response) {
    blockedAt = millis();
    backoff = (response.retry ? response.retry : 60) * 1000u;
    change(Limited);
}
bool persist(const Grant& grant) {
    if (!strcmp(grant.client, saved.client) && !strcmp(grant.refresh, saved.refresh)) return true;
    const size_t size = sizeof grant.client + strlen(grant.refresh) + 1;
    if (device.nvs.putBytes(Key, &grant, size) != size) return false;
    saved = grant;
    return true;
}
void cover(const char* id, uint32_t version) {
    char url[80];
    snprintf(url, sizeof url, "https://i.scdn.co/image/%s", id);
    https::Response response(24576);
    int http = response.request(url, ImageCA);
    auto art = http == 200 && response.used ? decode(response.data.get(), response.used) : nullptr;
    Lock lock(device.mutex);
    if (generation != version || !player.cover || strcmp(player.track.image, id)) return;
    if (art) {
        player.art = art;
        ++player.version;
        ++modes::state.revision;
    } else
        artDue = millis() + 1000u * (response.retry ? response.retry : 120);
}
} // namespace

void init() {
    player.cover = device.nvs.getUChar("cover", 1) != 0;
    if (device.nvs.isKey(Key)) {
        auto n = device.nvs.getBytesLength(Key);
        if (n > sizeof saved || device.nvs.getBytes(Key, &saved, n) != n || !saved.valid()) {
            saved = {};
            player.status = Login;
        } else
            player.status = Loading;
    }
}
void leave() {
    clearTrack();
    due = millis();
    if (saved.client[0] && player.status != Login && player.status != Storage)
        player.status = backoff ? Limited : Loading;
}
Status status() {
    if (!modes::state.workerReady) return Disabled;
    if (!WiFi.isConnected()) return Offline;
    if (!modes::validTime(time(nullptr))) return Clock;
    return player.status;
}
const char* message(Status s) {
    static const char* const names[] = {
        "Im Dashboard verbinden", "Heim-WLAN verbinden",      "Uhr synchronisieren",
        "Verbinde ...",           "In Spotify Musik starten", "",
        "Zugriff verweigert",     "Spotify-Limit erreicht",   "Verbindung fehlgeschlagen",
        "Erneut verbinden",       "Speicherfehler",           "Zu wenig Speicher"};
    return names[s];
}
uint8_t controls() {
    return device.settings.power && modes::active() == modes::Spotify && status() == Ready &&
                   !player.pending
               ? player.track.allowed
               : 0;
}
bool command(Action action) {
    if (!(controls() & action)) return false;
    player.pending = action;
    ++modes::state.revision;
    return true;
}
bool setup(const char* body, char* reply, size_t capacity) {
    if (!strcmp(body, "disconnect")) {
        if (device.nvs.isKey(Key) && !device.nvs.remove(Key)) return false;
        ++generation;
        saved = {};
        exchange.reset();
        linking = false;
        pairing = {};
        change(Unlinked);
        return true;
    }
    if (modes::active() != modes::Spotify || !modes::state.workerReady) return false;
    if (!strncmp(body, "start=", 6)) return begin(body + 6, reply, capacity);
    return !strncmp(body, "finish=", 7) && finish(body + 7);
}

// Run at most one network operation per tick. No DNS, TLS, image decode or JSON
// parsing under the display lock. A disconnect invalidates in-flight results.
void update() {
    static Access access; // private to the data task
    static https::Response reply(24576);
    static uint32_t session = 0, issued = 0;
    static bool renewed = false;
    uint32_t version;
    bool login = false, authorize = false;
    Grant grant;
    std::unique_ptr<char[]> form;
    Action action = None;
    char image[41] = {};
    bool playing = false;
    {
        std::unique_lock<std::mutex> lock(device.mutex);
        uint32_t now = millis();
        version = generation;
        if (session != version) {
            session = version;
            access = {};
            renewed = false;
        }
        bool inactive = !saved.client[0] || modes::active() != modes::Spotify ||
                        !device.settings.power || player.status == Login || player.status == Storage;
        if ((!linking && inactive) || status() == Offline || status() == Clock) {
            if (player.pending) change(Loading);
            lock.unlock();
            return reply.close();
        }
        if (backoff && now - blockedAt < backoff) return;
        backoff = 0;
        login = linking;
        bool send = player.pending && !sent;
        if (!login && !send && int32_t(now - due) < 0) {
            if (player.status != Ready || player.pending || !player.cover || player.art ||
                recovery.failures || !player.track.image[0] || (artDue && int32_t(now - artDue) < 0))
                return;
            strcpy(image, player.track.image);
        } else if (login || !access.lifetime || now - issued >= access.lifetime) {
            authorize = true;
            if (login) {
                strcpy(grant.client, pairing.client);
                form = std::move(exchange);
            } else {
                grant = saved;
                form.reset(new (std::nothrow) char[900]);
                if (!form) {
                    change(Failed);
                    due = now + 15000;
                    return;
                }
                snprintf(form.get(), 900, "grant_type=refresh_token&client_id=%s&refresh_token=%s",
                         grant.client, grant.refresh);
            }
        } else if (send) {
            action = player.pending;
            playing = player.track.playing;
        }
    }
    // The ESP32 has room for one TLS session. Release it before changing hosts.
    if (image[0] || authorize) reply.close();
    if (image[0]) return cover(image, version);
    if (authorize) {
        https::Response auth(4096);
        int http = auth.request("https://accounts.spotify.com/api/token", AccountCA, HTTP_METHOD_POST,
                                nullptr, form.get());
        bool ok = http == 200 && auth.used && token(auth.data.get(), grant, access);
        Lock lock(device.mutex);
        if (generation != version) return;
        linking = false;
        pairing = {};
        if (http == 429) return throttle(auth);
        if (!ok) {
            change(login || http == 400 || http == 401 ? Login : Failed);
            due = millis() + 30000;
            return;
        }
        if (!persist(grant)) {
            change(Storage);
            return;
        }
        issued = due = millis();
        if (player.status != Ready) change(Loading);
        return;
    }

    char url[96];
    const char* suffix = action == Next       ? "/next"
                         : action == Previous ? "/previous"
                         : action == Toggle   ? (playing ? "/pause" : "/play")
                                              : "?additional_types=track,episode";
    snprintf(url, sizeof url, "%s%s", Base, suffix);
    int http = reply.request(url, PlayerCA,
                             action == Toggle ? HTTP_METHOD_PUT
                             : action         ? HTTP_METHOD_POST
                                              : HTTP_METHOD_GET,
                             access.bearer);
    Track next;
    Status result = Failed;
    if (!action && http == 200 && reply.used) {
        omitMarkets(reply.data.get());
        result = playback(reply.data.get(), next);
        if (result == Failed) {
            // A large item can leave too little room for cJSON alongside TLS.
            // Reuse the same bytes once after releasing the session.
            reply.close();
            result = playback(reply.data.get(), next);
        }
    }
    reply.data.reset();
    if (!action && result == Failed) reply.close();
    Lock lock(device.mutex);
    if (generation != version || modes::active() != modes::Spotify || !device.settings.power) return;
    uint32_t now = millis();
    due = now + 15000;
    if (http == 429) return throttle(reply);
    if (http == 401) {
        access.lifetime = 0;
        due = now;
        if (renewed)
            change(Login);
        else if (player.status != Ready)
            change(Loading);
        else if (sent || action)
            releaseButton();
        renewed = true;
        return;
    }
    renewed = false;
    if (http == 403) return change(Denied);
    if (http == 404) return change(Idle);
    if (action) {
        if (http != 200 && http != 204 && http != 202) {
            releaseButton();
            return failedRead(now);
        }
        if (action == Toggle) {
            player.track.toggleConfirmed(now);
            releaseButton();
        } else {
            sent = true;
        }
        due = now + 400;
        return;
    }
    bool skipped = sent;
    if (sent) releaseButton();
    if (result != Ready) return failedRead(now, http == 204 || result == Idle);
    recovery.reset();
    auto& t = player.track;
    if (strcmp(t.image, next.image)) {
        player.art = nullptr;
        // Give a rapid second skip priority over the slower CDN handshake.
        artDue = skipped ? now + 1200 : 0;
    }
    if (t.playing != next.playing || t.allowed != next.allowed || strcmp(t.title, next.title) ||
        strcmp(t.artist, next.artist) || strcmp(t.id, next.id) || strcmp(t.image, next.image))
        ++modes::state.revision;
    change(Ready);
    t = next;
    t.stamp = now;
    uint32_t wait = t.playing ? 7000 : 12000;
    if (t.playing && t.duration && t.duration - t.progress + 500 < wait)
        wait = t.duration - t.progress + 500;
    due = now + (wait < 2000 ? 2000 : wait);
}

bool json(char* out, size_t size) {
    const auto& t = player.track;
    auto s = status();
    char escaped[2 * sizeof t.title + 2 * sizeof t.artist + 10];
    char* p = escaped;
    for (auto value : {t.title, t.artist}) {
        *p++ = '"';
        for (; *value; ++value) {
            if (*value == '"' || *value == '\\') *p++ = '\\';
            *p++ = *value;
        }
        *p++ = '"';
        *p++ = ',';
    }
    p[-1] = 0;
    int len = snprintf(out, size,
                       ",\"cover\":%u,\"spotify\":{\"linked\":%u,\"state\":%u,\"busy\":%u,"
                       "\"playing\":%u,\"allowed\":%u,\"position\":%u,\"duration\":%u,"
                       "\"art\":%u,\"id\":\"%s\",\"names\":[%s]}}",
                       player.cover, !!saved.client[0], unsigned(s), linking || player.pending,
                       t.playing, controls(), t.position(millis()), t.duration,
                       player.cover && player.art ? player.version : 0, t.id, escaped);
    return len > 0 && size_t(len) < size;
}
} // namespace spotify

#ifdef CYD_SPOTIFY_TEST
// Probe TLS from the actual ESP32. No login, tokens or user data.
void spotifyTlsCheck() {
    static bool ran = false;
    if (ran || !WiFi.isConnected() || !modes::validTime(time(nullptr))) return;
    ran = true;
    Serial.printf("[spotify-test] time=%lu heap=%u largest=%u\n", time(nullptr), ESP.getFreeHeap(),
                  ESP.getMaxAllocHeap());
    https::Response reply(24576);
    int account = reply.request("https://accounts.spotify.com/api/token", AccountCA, HTTP_METHOD_POST,
                                nullptr, "grant_type=refresh_token");
    int player = reply.request("https://api.spotify.com/v1/me/player", PlayerCA);
    // Public sample artwork from the Get Playback State reference, held in RAM only.
    int image =
        reply.request("https://i.scdn.co/image/ab67616d00001e02ff9ca10b55ce82ae553c8228", ImageCA);
    bool decoded = image == 200 && reply.used && spotify::decode(reply.data.get(), reply.used);

    Serial.printf("[spotify-test] TLS account=%d player=%d image=%d cover=%d stack=%u\n", account,
                  player, image, decoded, uxTaskGetStackHighWaterMark(nullptr));
}
#endif
