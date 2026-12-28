#include "device.h"
#include "mode_state.h"
#include "spotify.h"
#include "access.h"
#include "sessions.h"
#include "assets.h"
#include <esp_http_server.h>
#include <lwip/sockets.h>

namespace {
using Req = httpd_req_t*;
uint8_t transfer[4096]; // All requests run on one esp_http_server task.

void headers(Req r) {
    httpd_resp_set_hdr(r, "Cache-Control", "no-store");
    httpd_resp_set_hdr(r, "X-Content-Type-Options", "nosniff");
    httpd_resp_set_hdr(r, "X-Frame-Options", "DENY");
    httpd_resp_set_hdr(r, "Content-Security-Policy",
                       "default-src 'self'; style-src 'self' 'unsafe-inline'; img-src 'self' blob: "
                       "data:; frame-ancestors 'none'; base-uri 'none'; object-src 'none'");
}

esp_err_t fail(Req r, const char* status, const char* text) {
    Serial.printf("[HTTP] %s\n", status);
    httpd_resp_set_status(r, status);
    httpd_resp_set_type(r, "text/plain; charset=utf-8");
    httpd_resp_sendstr(r, text);
    return ESP_FAIL; // discard connection including any unread request body
}

esp_err_t ok(Req r) {
    httpd_resp_set_type(r, "text/plain");
    return httpd_resp_sendstr(r, "OK");
}

bool sameHeader(Req r, const char* name, const char* expected) {
    char value[80];
    return httpd_req_get_hdr_value_str(r, name, value, sizeof value) == ESP_OK &&
           strcmp(value, expected) == 0;
}

// lwIP may accept IPv4 clients on an IPv6 listener as ::ffff:a.b.c.d.
bool ipv4(const sockaddr_storage& addr, uint32_t& result) {
    if (addr.ss_family == AF_INET) {
        result = reinterpret_cast<const sockaddr_in&>(addr).sin_addr.s_addr;
        return true;
    }
    if (addr.ss_family != AF_INET6) return false;
    auto& mapped = reinterpret_cast<const sockaddr_in6&>(addr).sin6_addr;
    static const uint8_t prefix[12] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 255, 255};
    if (memcmp(mapped.s6_addr, prefix, sizeof prefix)) return false;
    memcpy(&result, mapped.s6_addr + 12, 4);
    return true;
}

enum class Access { Invalid, Guest, Direct, Browser, Key, Automation };
dashboard::Sessions sessions;
int browser(Req r) {
    char cookies[384];
    if (httpd_req_get_hdr_value_str(r, "Cookie", cookies, sizeof cookies) != ESP_OK) return -1;
    return sessions.find(cookies);
}
Access accessFor(Req r) {
    sockaddr_storage local{}, peer{};
    socklen_t localLen = sizeof local, peerLen = sizeof peer;
    int fd = httpd_req_to_sockfd(r);
    uint32_t src, dst;
    if (getsockname(fd, reinterpret_cast<sockaddr*>(&local), &localLen) ||
        getpeername(fd, reinterpret_cast<sockaddr*>(&peer), &peerLen) || !ipv4(local, dst) ||
        !ipv4(peer, src))
        return Access::Invalid;
    IPAddress ip(dst);
    bool direct = ip == WiFi.softAPIP() && (ntohl(src) & 0xffffff00U) == 0xc0a80400U;
    bool home = WiFi.isConnected() && ip == WiFi.localIP();
    char host[64], origin[80];
    bool hasOrigin = httpd_req_get_hdr_value_len(r, "Origin") != 0;
    if ((!home && !direct) || !sameHeader(r, "X-CYD", "1") ||
        httpd_req_get_hdr_value_str(r, "Host", host, sizeof host) != ESP_OK ||
        (hasOrigin && httpd_req_get_hdr_value_str(r, "Origin", origin, sizeof origin) != ESP_OK) ||
        !dashboard::matches(host, hasOrigin ? origin : nullptr, ip.toString().c_str(), home))
        return Access::Invalid;
    char token[33];
    if (httpd_req_get_hdr_value_len(r, "X-CYD-Automation"))
        return httpd_req_get_hdr_value_str(r, "X-CYD-Automation", token, sizeof token) == ESP_OK &&
                       sessions.automation.matches(token)
                   ? Access::Automation
                   : Access::Invalid;
    if (direct) return Access::Direct;
    if (sameHeader(r, "X-CYD-Key", AccessKey)) return Access::Key;
    return browser(r) >= 0 ? Access::Browser : Access::Guest;
}

struct Asset {
    const char* path;
    const char* type;
    const unsigned char* bytes;
    size_t size;
};
const Asset assets[] = {{"/", "text/html; charset=utf-8", Page, sizeof Page},
                        {"/style.css", "text/css", Css, sizeof Css},
                        {"/app.js", "application/javascript", App, sizeof App},
                        {"/actors.js", "application/javascript", Actors, sizeof Actors},
                        {"/atlas.bin", "application/octet-stream", modes::SignTiles, modes::SignBytes},
                        {"/faces.js", "application/javascript", Faces, sizeof Faces},
                        {"/codec.js", "application/javascript", Codec, sizeof Codec},
                        {"/cyd.yaml", "text/plain; charset=utf-8", HomeAssistant, sizeof HomeAssistant},
                        {"/sans.woff", "font/woff", Font, sizeof Font},
                        {"/FONT-LICENSE.txt", "text/plain", License, sizeof License}};

esp_err_t asset(Req r) {
    headers(r);
    auto a = static_cast<const Asset*>(r->user_ctx);
    httpd_resp_set_type(r, a->type);
    if (a->bytes != Font && a->bytes != modes::SignTiles)
        httpd_resp_set_hdr(r, "Content-Encoding", "gzip");
    auto result = httpd_resp_send(r, reinterpret_cast<const char*>(a->bytes), a->size);
    Serial.printf("[HTTP] GET %s %u bytes %s\n", a->path, a->size, esp_err_to_name(result));
    return result;
}

// A periodic Home Assistant poll needs neither storage accounting nor
// private fields such as the weather location and the counter target.
esp_err_t automationStatus(Req r) {
    char data[256];
    {
        Lock guard(device.mutex);
        const auto& s = device.settings;
        const auto& state = modes::state;
        const auto& pc = state.pc;
        snprintf(data, sizeof data,
                 "{\"mode\":%u,\"power\":%u,\"brightness\":%u,\"timer\":{\"ms\":%u},"
                 "\"usb\":{\"online\":%u,\"cpu\":%u,\"ram\":%u,\"gpu\":%d}}",
                 state.opts.mode, s.power, s.brightness, state.timer.remaining, pc.online, pc.cpu,
                 pc.ram, pc.online ? pc.gpu : -1);
    }
    httpd_resp_set_type(r, "application/json");
    return httpd_resp_sendstr(r, data);
}

esp_err_t status(Req r, Access role) {
    Space fs;
    // This single server task also owns the transfer buffer.
    char* data = reinterpret_cast<char*>(transfer);
    char modesJson[1152];
    bool complete;
    {
        Lock guard(device.mutex);
        modes::status(modesJson, sizeof modesJson);
        auto& m = device.current;
        const auto& lib = device.library;
        auto& s = device.settings;
        int n = snprintf(
            data, sizeof transfer,
            "{\"mdns\":%u,\"direct\":%u,\"automation\":%u,\"sd\":%u,\"onCard\":%u,\"total\":%llu,"
            "\"used\":%llu,\"limit\":%u,\"size\":%u,"
            "\"frames\":%u,\"kind\":%u,\"items\":%u,\"item\":%u,\"cycle\":%u,"
            "\"crc\":%u,\"width\":%u,\"fit\":%u,\"power\":%u,\"brightness\":%u,\"speed\":%u,"
            "\"paused\":%u,\"rotation\":%u,\"invert\":%u,\"fault\":%u,\"station\":%u,"
            "\"ip\":\"%s\",\"lan\":\"%s\",\"heap\":%u,%s",
            device.mdns && WiFi.isConnected(), role == Access::Direct, sessions.automation.present(),
            device.sd, device.onCard, fs.total, fs.used, fs.limit, m.size, m.frames, m.kind, lib.count,
            lib.ordinal(), lib.cycle, m.crc, m.width, m.fit, s.power, s.brightness, s.speed, s.paused,
            s.rotation, s.invert, device.fault, device.network.ssid[0] != 0,
            WiFi.softAPIP().toString().c_str(),
            WiFi.isConnected() ? WiFi.localIP().toString().c_str() : "", ESP.getFreeHeap(), modesJson);
        complete = n > 0 && size_t(n) < sizeof transfer &&
                   spotify::json(data + n, sizeof transfer - n);
    }
    if (!complete) return fail(r, "500 Internal Server Error", "Status zu lang.");
    httpd_resp_set_type(r, "application/json");
    return httpd_resp_sendstr(r, data);
}

bool receive(Req r, uint8_t* dst, size_t count) {
    const uint32_t start = millis();
    while (count) {
        if (millis() - start > 10000) return false;
        int n = httpd_req_recv(r, reinterpret_cast<char*>(dst), count);
        if (n <= 0) return false;
        dst += n;
        count -= n;
    }
    return true;
}

esp_err_t spotifyApi(Req r) {
    if (r->method == HTTP_GET) {
        // Copy a single thumbnail before writing to the network. A track change
        // during the transfer cannot invalidate the buffer or stall the panel.
        std::unique_ptr<uint16_t[]> pixels;
        char version[12];
        {
            Lock lock(device.mutex);
            auto& p = spotify::player;
            if (p.cover && p.art && modes::active() == modes::Spotify) {
                pixels.reset(new (std::nothrow) uint16_t[spotify::Pixels]);
                if (pixels) memcpy(pixels.get(), p.art, spotify::Pixels * 2);
                snprintf(version, sizeof version, "%u", p.version);
            }
        }
        if (!pixels) return fail(r, "404 Not Found", "Kein Cover.");
        httpd_resp_set_hdr(r, "X-CYD-Art", version);
        httpd_resp_set_type(r, "application/octet-stream");
        return httpd_resp_send(r, reinterpret_cast<char*>(pixels.get()), spotify::Pixels * 2);
    }
    auto body = reinterpret_cast<char*>(transfer);
    if (!r->content_len || r->content_len > 1100 || !receive(r, transfer, r->content_len) ||
        memchr(body, 0, r->content_len))
        return fail(r, "400 Bad Request", "Ungültige Eingabe.");
    body[r->content_len] = 0;
    char reply[512] = "OK";
    bool accepted;
    {
        Lock lock(device.mutex);
        accepted = spotify::setup(body, reply, sizeof reply);
    }
    memset(transfer, 0, r->content_len);
    if (!accepted) return fail(r, "400 Bad Request", "Eingabe prüfen oder Anmeldung neu starten.");
    httpd_resp_set_type(r, "text/plain");
    return httpd_resp_sendstr(r, reply);
}

esp_err_t account(Req r, Access role) {
    char body[80] = {}, token[33] = {}, setCookie[128];
    if (!r->content_len || r->content_len >= sizeof body ||
        !receive(r, reinterpret_cast<uint8_t*>(body), r->content_len) || strlen(body) != r->content_len)
        return fail(r, "400 Bad Request", "Ungültige Eingabe.");
    const bool privileged = role == Access::Browser || role == Access::Direct || role == Access::Key;
    if (!strcmp(r->uri, "/api/automation")) {
        if (!privileged) return fail(r, "401 Unauthorized", "Bitte anmelden.");
        auto update = sessions;
        if (!strcmp(body, "create")) {
            dashboard::generate(token);
            update.automation.set(token);
        } else if (!strcmp(body, "remove"))
            update.automation = {};
        else
            return fail(r, "400 Bad Request", "Ungültige Aktion.");
        if (!sessions.save(update)) return fail(r, "500 Storage Error", "Speichern fehlgeschlagen.");
        httpd_resp_set_type(r, "text/plain");
        return httpd_resp_sendstr(r, token[0] ? token : "OK");
    }
    const int index = browser(r);
    unsigned lifetime = 0;
    if (!strncmp(body, "login=", 6)) {
        bool granted = !strcmp(body + 6, AccessKey);
        if (!granted) {
            Lock lock(device.mutex);
            granted = device.pairing.use(body + 6, millis());
        }
        if (!granted) return fail(r, "401 Unauthorized", "Code abgelaufen oder Eingabe falsch.");
        dashboard::generate(token);
        if (!sessions.add(token, index))
            return fail(r, "500 Storage Error", "Speichern fehlgeschlagen.");
        lifetime = dashboard::Lifetime;
    } else if (!strcmp(body, "logout") || (privileged && !strcmp(body, "all"))) {
        auto update = sessions;
        if (!strcmp(body, "all")) {
            for (auto& c : update.clients)
                c = {};
            Lock lock(device.mutex);
            device.pairing.clear();
        } else if (index >= 0)
            update.clients[index] = {};
        if ((index >= 0 || !strcmp(body, "all")) && !sessions.save(update))
            return fail(r, "500 Storage Error", "Speichern fehlgeschlagen.");
    } else
        return fail(r, "400 Bad Request", "Ungültige Aktion.");
    snprintf(setCookie, sizeof setCookie, "cyd=%s; Path=/api; HttpOnly; SameSite=Strict; Max-Age=%u",
             token, lifetime);
    httpd_resp_set_hdr(r, "Set-Cookie", setCookie);
    return ok(r);
}

esp_err_t configure(Req r, Access role) {
    char body[384] = {};
    if (r->content_len == 0 || r->content_len >= sizeof body ||
        !receive(r, reinterpret_cast<uint8_t*>(body), r->content_len) || strlen(body) != r->content_len)
        return fail(r, "400 Bad Request", "Ungültige Eingabe.");
    if (role == Access::Automation && !dashboard::automationCommand(r->uri, body))
        return fail(r, "403 Forbidden", "Aktion nicht freigegeben.");
    if (!strcmp(r->uri, "/api/mode")) {
        int result;
        {
            Lock lock(device.mutex);
            result = modes::configure(body);
        }
        if (result == 400)
            return fail(r, "400 Bad Request", "Ungültige Einstellung. Bitte die Eingaben prüfen.");
        if (result != 200)
            return fail(r, "500 Storage Error", "Einstellung konnte nicht gespeichert werden.");
        return ok(r);
    }
    bool saved = false;
    if (!strcmp(r->uri, "/api/wifi")) {
        Network net;
        if (strcmp(body, "-")) {
            char* split = strchr(body, '\n');
            if (!split || split == body || split - body > 32 || strlen(split + 1) < 8 ||
                strlen(split + 1) > 63 || strchr(split + 1, '\n') || strchr(body, '\r'))
                return fail(r, "400 Bad Request", "SSID oder WLAN-Passwort ungültig.");
            *split++ = 0;
            strcpy(net.ssid, body);
            strcpy(net.key, split);
        }
        Lock guard(device.mutex);
        saved = sessions.save({}) && device.nvs.putBytes("network", &net, sizeof net) == sizeof net;
        if (saved) {
            device.pairing.clear();
            device.network = net;
            device.networkChanged = true;
        }
    } else {
        char* sep = strchr(body, '=');
        if (!sep || !sep[1] || strlen(sep + 1) > 3 || strspn(sep + 1, "0123456789") != strlen(sep + 1))
            return fail(r, "400 Bad Request", "Ungültiger Wert.");
        *sep++ = 0;
        unsigned v = atoi(sep);
        bool valid = true;
        {
            Lock guard(device.mutex);
            auto s = device.settings;
            if (!strcmp(body, "brightness") && v <= 100)
                s.brightness = v;
            else if (!strcmp(body, "speed"))
                s.speed = v;
            else if (!strcmp(body, "power") && v <= 1)
                s.power = v;
            else if (!strcmp(body, "paused") && v <= 1)
                s.paused = v;
            else if (!strcmp(body, "invert") && v <= 1)
                s.invert = v;
            else if (!strcmp(body, "rotation") && v <= 3)
                s.rotation = v;
            else
                valid = false;
            valid = valid && s.valid();
            if (valid) saved = device.save(s);
        }
        if (!valid) return fail(r, "400 Bad Request", "Wert außerhalb des Bereichs.");
    }
    if (!saved) return fail(r, "500 Storage Error", "Einstellungen konnten nicht gespeichert werden.");
    return ok(r);
}

esp_err_t download(Req r) {
    File in;
    bool available;
    {
        Lock guard(device.mutex);
        available = device.current.size != 0;
        if (available) in = openMedia();
    }
    if (!available) return fail(r, "404 Not Found", "Kein Medium.");
    if (!in) return fail(r, "500 Storage Error", "Datei nicht lesbar.");
    httpd_resp_set_type(r, "application/octet-stream");
    size_t left = in.size();
    while (left) {
        size_t n = in.read(transfer, std::min(left, sizeof transfer));
        if (!n || httpd_resp_send_chunk(r, reinterpret_cast<char*>(transfer), n) != ESP_OK)
            return ESP_FAIL;
        left -= n;
    }
    return httpd_resp_send_chunk(r, nullptr, 0);
}

esp_err_t upload(Req r) {
    if (!device.mounted) return fail(r, "503 Unavailable", "Kein Speicher verfügbar.");
    if (!sameHeader(r, "Content-Type", "application/octet-stream") || r->content_len < 22)
        return fail(r, "400 Bad Request", "Mediendaten fehlen.");
    if (device.sd) {
        bool full;
        {
            Lock guard(device.mutex);
            full = device.library.vacant() == media::Library::Slots;
        }
        if (full) return fail(r, "507 Insufficient Storage", "SD-Bibliothek voll.");
    }
    auto& fs = destination();
    const char* path = device.sd ? SdIncoming : Incoming;
    if (device.sd && !fs.exists(SdDir) && !fs.mkdir(SdDir))
        return fail(r, "507 Insufficient Storage", "SD-Verzeichnis nicht verfügbar.");
    if (fs.exists(path) && !fs.remove(path))
        return fail(r, "507 Insufficient Storage", "Temporäre Datei gesperrt.");
    if (r->content_len > Space().limit)
        return fail(r, "413 Payload Too Large", "Nicht genug Platz neben der aktuellen Datei.");
    File out = fs.open(path, FILE_WRITE);
    if (!out) return fail(r, "507 Insufficient Storage", "Temporäre Datei nicht verfügbar.");
    size_t left = r->content_len;
    uint32_t start = millis();
    while (left) {
        size_t n = std::min(left, sizeof transfer);
        if (millis() - start > 420000 || !receive(r, transfer, n) || out.write(transfer, n) != n) break;
        left -= n;
    }
    out.close();
    media::Info next;
    if (left || !inspect(fs, path, next) || next.size != r->content_len) {
        fs.remove(path);
        Serial.println("[HTTP] rejected incomplete or invalid media");
        return fail(r, "422 Invalid Media", "Übertragung oder Integritätsprüfung fehlgeschlagen.");
    }
    bool replaced;
    {
        Lock guard(device.mutex);
        reloadDisplay(); // release the read handle before committing the upload
        replaced = commitUpload();
        if (replaced) {
            device.current = next;
            device.onCard = device.sd;
            device.fault = false;
        }
    }
    if (!replaced) {
        fs.remove(path);
        return fail(r, "500 Storage Error", "Datei konnte nicht ersetzt werden.");
    }
    Serial.printf("[HTTP] committed %u bytes, %u frames in %u ms\n", next.size, next.frames,
                  millis() - start);
    return ok(r);
}

esp_err_t api(Req r) {
    headers(r);
    Serial.printf("[HTTP] %s %s\n", r->method == HTTP_GET ? "GET" : "POST",
                  !strcmp(r->uri, "/api/status")  ? "status"
                  : !strcmp(r->uri, "/api/media") ? "media"
                                                  : "config");
    auto role = accessFor(r);
    if (role == Access::Invalid) return fail(r, "401 Unauthorized", "Anmeldung erforderlich.");
    if (role != Access::Automation &&
        (!strcmp(r->uri, "/api/session") || !strcmp(r->uri, "/api/automation")))
        return account(r, role);
    if (role == Access::Guest) return fail(r, "401 Unauthorized", "Bitte Gerät entsperren.");
    if (!strcmp(r->uri, "/api/status"))
        return role == Access::Automation ? automationStatus(r) : status(r, role);
    if (role == Access::Automation && strcmp(r->uri, "/api/settings") && strcmp(r->uri, "/api/mode"))
        return fail(r, "403 Forbidden", "Aktion nicht freigegeben.");
    if (!strcmp(r->uri, "/api/spotify")) return spotifyApi(r);
    if (!strcmp(r->uri, "/api/media")) return r->method == HTTP_POST ? upload(r) : download(r);
    if (!strcmp(r->uri, "/api/wifi") || !strcmp(r->uri, "/api/mode") ||
        !strcmp(r->uri, "/api/settings"))
        return configure(r, role);
    return fail(r, "404 Not Found", "Unbekannte Adresse.");
}
} // namespace

bool startHttp() {
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.stack_size = 8192;
    sessions.load();
    config.max_uri_handlers = 22;
    config.max_open_sockets = 7;
    config.open_fn = [](httpd_handle_t, int) -> esp_err_t {
        Serial.println("[HTTP] TCP connected");
        return ESP_OK;
    };
    config.lru_purge_enable = true;
    config.core_id = 0;
    httpd_handle_t http;
    if (httpd_start(&http, &config) != ESP_OK) return false;
    for (auto code :
         {HTTPD_400_BAD_REQUEST, HTTPD_408_REQ_TIMEOUT, HTTPD_431_REQ_HDR_FIELDS_TOO_LARGE}) {
        httpd_register_err_handler(http, code, [](Req r, httpd_err_code_t c) -> esp_err_t {
            Serial.printf("[HTTP] parser error %d\n", int(c));
            httpd_resp_send_err(r, c, nullptr);
            return ESP_FAIL;
        });
    }
    auto add = [http](const char* path, httpd_method_t method, esp_err_t (*fn)(Req),
                      void* ctx = nullptr) {
        httpd_uri_t route = {};
        route.uri = path;
        route.method = method;
        route.handler = fn;
        route.user_ctx = ctx;
        return httpd_register_uri_handler(http, &route) == ESP_OK;
    };
    for (auto& a : assets)
        if (!add(a.path, HTTP_GET, asset, const_cast<Asset*>(&a))) return false;
    return add("/ping", HTTP_GET,
               [](Req r) -> esp_err_t {
                   Serial.println("[HTTP] ping");
                   return ok(r);
               }) &&
           add("/api/session", HTTP_POST, api) && add("/api/automation", HTTP_POST, api) &&
           add("/api/spotify", HTTP_GET, api) && add("/api/spotify", HTTP_POST, api) &&
           add("/api/status", HTTP_GET, api) && add("/api/media", HTTP_POST, api) &&
           add("/api/media", HTTP_GET, api) && add("/api/settings", HTTP_POST, api) &&
           add("/api/wifi", HTTP_POST, api) && add("/api/mode", HTTP_POST, api);
}
