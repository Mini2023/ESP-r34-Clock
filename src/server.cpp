#include "device.h"
#include "modes.h"
#include "access.h"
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

bool authorized(Req r) {
    // Custom header + no CORS, numeric Host allowlist, and a key on the LAN.
    sockaddr_storage local{}, peer{};
    socklen_t localLen = sizeof local, peerLen = sizeof peer;
    int fd = httpd_req_to_sockfd(r);
    uint32_t src, dst;
    if (getsockname(fd, reinterpret_cast<sockaddr*>(&local), &localLen) ||
        getpeername(fd, reinterpret_cast<sockaddr*>(&peer), &peerLen) || !ipv4(local, dst) ||
        !ipv4(peer, src))
        return false;
    IPAddress ip(dst);
#ifdef CYD_SELFTEST
    Serial.printf("[TEST] AF=%d ip=%s peer=%s host=%d origin=%d header=%d\n", local.ss_family,
                  ip.toString().c_str(), IPAddress(src).toString().c_str(),
                  sameHeader(r, "Host", "192.168.4.1"), sameHeader(r, "Origin", "http://192.168.4.1"),
                  sameHeader(r, "X-CYD", "1"));
#endif
    String host = ip.toString();
    if (!sameHeader(r, "Host", host.c_str()) && !sameHeader(r, "Host", (host + ":80").c_str()))
        return false;
    if (httpd_req_get_hdr_value_len(r, "Origin") &&
        !sameHeader(r, "Origin", ("http://" + host).c_str()))
        return false;
    if (!sameHeader(r, "X-CYD", "1")) return false;
    bool direct = ip == WiFi.softAPIP() && (ntohl(src) & 0xffffff00U) == 0xc0a80400U;
    return direct || sameHeader(r, "X-CYD-Key", AccessKey);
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
                        {"/signs.bin", "application/octet-stream", modes::SignTiles, modes::SignBytes},
                        {"/faces.js", "application/javascript", Faces, sizeof Faces},
                        {"/codec.js", "application/javascript", Codec, sizeof Codec},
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

esp_err_t status(Req r) {
    Space fs;
    char data[960], modesJson[440];
    {
        Lock guard(device.mutex);
        modes::status(modesJson, sizeof modesJson);
        auto& m = device.current;
        auto& s = device.settings;
        snprintf(data, sizeof data,
                 "{\"sd\":%u,\"onCard\":%u,\"total\":%llu,\"used\":%llu,\"limit\":%u,\"size\":%u,"
                 "\"frames\":%u,\"kind\":%u,"
                 "\"crc\":%u,\"width\":%u,\"fit\":%u,\"power\":%u,\"brightness\":%u,\"speed\":%u,"
                 "\"paused\":%u,\"rotation\":%u,\"invert\":%u,\"fault\":%u,\"station\":%u,"
                 "\"ip\":\"%s\",\"lan\":\"%s\",\"heap\":%u,%s}",
                 device.sd, device.onCard, fs.total, fs.used, fs.limit, m.size, m.frames, m.kind, m.crc,
                 m.width, m.fit, s.power, s.brightness, s.speed, s.paused, s.rotation, s.invert,
                 device.fault, device.network.ssid[0] != 0, WiFi.softAPIP().toString().c_str(),
                 WiFi.isConnected() ? WiFi.localIP().toString().c_str() : "", ESP.getFreeHeap(),
                 modesJson);
    }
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

esp_err_t configure(Req r) {
    char body[98] = {};
    if (r->content_len == 0 || r->content_len >= sizeof body ||
        !receive(r, reinterpret_cast<uint8_t*>(body), r->content_len) || strlen(body) != r->content_len)
        return fail(r, "400 Bad Request", "Ungültige Eingabe.");
    if (!strcmp(r->uri, "/api/mode")) {
        int result;
        {
            Lock lock(device.mutex);
            result = modes::configure(body);
        }
        if (result == 400)
            return fail(r, "400 Bad Request", "Ungültige Modus-Einstellung oder Ortsangabe.");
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
        saved = device.nvs.putBytes("network", &net, sizeof net) == sizeof net;
        if (saved) {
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
    if (!device.current.size) return fail(r, "404 Not Found", "Kein Medium.");
    File in = openMedia();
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
    if (!authorized(r)) return fail(r, "401 Unauthorized", "Bitte das CYD-Passwort eingeben.");
    if (!strcmp(r->uri, "/api/status")) return status(r);
    if (!strcmp(r->uri, "/api/media")) return r->method == HTTP_POST ? upload(r) : download(r);
    if (!strcmp(r->uri, "/api/wifi") || !strcmp(r->uri, "/api/mode") ||
        !strcmp(r->uri, "/api/settings"))
        return configure(r);
    return fail(r, "404 Not Found", "Unbekannte Adresse.");
}
} // namespace

bool startHttp() {
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.stack_size = 8192;
    config.max_uri_handlers = 16;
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
           add("/api/status", HTTP_GET, api) && add("/api/media", HTTP_POST, api) &&
           add("/api/media", HTTP_GET, api) && add("/api/settings", HTTP_POST, api) &&
           add("/api/wifi", HTTP_POST, api) && add("/api/mode", HTTP_POST, api);
}
