#pragma once
#include "samples.h"
#include <esp_crc.h>
// Compiled only when CYD_SELFTEST=1. Invoked once by 'T' on USB.
// Exercise the same HTTP handlers as a browser using the local AP address.
namespace diagnostic {
String exchange(const char* path, const uint8_t* body = nullptr, size_t length = 0, bool header = true,
                bool shortBody = false, bool badCrc = false) {
    WiFiClient client;
    client.setTimeout(7);
    if (!client.connect(WiFi.softAPIP(), 80, 2500)) {
        Serial.println("[TEST] connect failed");
        return "";
    }
    client.printf(
        "%s %s HTTP/1.1\r\nHost: 192.168.4.1\r\nOrigin: http://192.168.4.1\r\n"
        "%sContent-Type: application/octet-stream\r\nContent-Length: %u\r\nConnection: close\r\n\r\n",
        body ? "POST" : "GET", path, header ? "X-CYD: 1\r\n" : "", length);
    if (body && shortBody) {
        client.write(body, 36);
        client.stop();
        delay(400);
        return "";
    }
    if (body) {
        // Change just the CRC on the wire instead of embedding the animation twice.
        if (badCrc) {
            client.write(body, 4);
            client.write(uint8_t(body[4] ^ 0x80));
        }
        for (size_t i = badCrc ? 5 : 0; i < length; i += 1024) {
            auto n = std::min(size_t(1024), length - i);
            if (client.write(body + i, n) != n) break;
            delay(3);
        }
    }
    String line = client.readStringUntil('\n');
    Serial.printf("[TEST] %s %s\n", path, line.c_str());
    unsigned n = 0;
    while (client.connected() || client.available()) {
        auto row = client.readStringUntil('\n');
        if (row == "\r" || !row.length()) break;
        if (row.startsWith("Content-Length: ")) n = row.substring(16).toInt();
    }
    if (n < 1600 && n) {
        static char buf[1600];
        size_t got = client.readBytes(buf, n);
        buf[got] = 0;
        Serial.printf("[TEST] %s\n", buf);
    }
    client.stop();
    return line;
}

void setting(const char* value) {
    exchange("/api/settings", reinterpret_cast<const uint8_t*>(value), strlen(value));
    delay(250);
}

// Read the exact response body, including a chunked media download.
void get(const char* path, uint32_t minimum, bool checkMedia = false) {
    WiFiClient client;
    client.setTimeout(5);
    bool good = client.connect(WiFi.softAPIP(), 80, 2500);
    if (!good) {
        Serial.println("[TEST] GET connect failed");
        return;
    }
    client.printf("GET %s HTTP/1.1\r\nHost: 192.168.4.1\r\nX-CYD: 1\r\nConnection: close\r\n\r\n",
                  path);
    String line = client.readStringUntil('\n');
    good = line.startsWith("HTTP/1.1 200");
    unsigned n = 0, total = 0;
    bool chunked = false;
    while (client.connected() || client.available()) {
        auto row = client.readStringUntil('\n');
        if (row == "\r" || !row.length()) break;
        if (row.startsWith("Content-Length: ")) n = row.substring(16).toInt();
        if (row.startsWith("Transfer-Encoding: chunked")) chunked = true;
    }
    uint8_t buf[512];
    uint32_t crc = 0;
    do {
        if (chunked) {
            String len = client.readStringUntil('\n');
            n = strtoul(len.c_str(), nullptr, 16);
            if (!n) break;
        }
        while (n && good) {
            unsigned part = std::min(n, unsigned(sizeof buf));
            good = client.readBytes(buf, part) == part;
            crc = esp_crc32_le(crc, buf, part);
            total += part;
            n -= part;
        }
        if (chunked) client.readStringUntil('\n');
    } while (chunked && good);
    if (checkMedia)
        good = good && total == sizeof animation && crc == esp_crc32_le(0, animation, sizeof animation);
    Serial.printf("[TEST] GET %s %u bytes crc=%08x %s\n", path, total, crc,
                  good && total >= minimum ? "OK" : "FAIL");
    client.stop();
}

void task(void*) {
    Serial.println("[TEST] START");
    const uint8_t mediaMode[] = "mode=0";
    exchange("/api/mode", mediaMode, sizeof mediaMode - 1);
    exchange("/api/status", nullptr, 0, false);
    exchange("/api/status");
    exchange("/api/media", photo, sizeof photo);
    delay(900);
    exchange("/api/status");
    exchange("/api/media", stillImage, sizeof stillImage);
    delay(1100);
    exchange("/api/status");
    exchange("/api/media", animation, sizeof animation, true, true);
    exchange("/api/media", animation, sizeof animation, true, false, true);
    exchange("/api/status");
    exchange("/api/media", animation, sizeof animation);
    delay(1100);
    setting("speed=400");
    setting("paused=1");
    setting("brightness=60");
    setting("speed=125");
    exchange("/api/status");
    setting("rotation=1");
    delay(500);
    setting("rotation=0");
    setting("power=0");
    setting("power=1");
    setting("speed=100");
    setting("brightness=80");
    setting("paused=0");
    delay(1500);
    exchange("/api/status");
    get("/", 1000);
    get("/app.js", 2000);
    get("/i18n.js", 1000);
    get("/actors.js", 100);
    get("/atlas.bin", modes::SignBytes);
    get("/faces.js", 500);
    get("/codec.js", 2000);
    get("/style.css", 1000);
    get("/sans.woff", 20000);
    get("/cyd.yaml", 500);
    get("/FONT-LICENSE.txt", 500);
    get("/api/media", sizeof animation, true);
    Serial.printf("[TEST] END heap=%u min=%u\n", ESP.getFreeHeap(), ESP.getMinFreeHeap());
    vTaskDelete(nullptr);
}
void tick() {
    static bool ran = false;
    if (ran || !Serial.available()) return;
    if (Serial.read() != 'T') return;
    ran = true;
    xTaskCreatePinnedToCore(task, "test", 6144, nullptr, 1, nullptr, 1);
}
} // namespace diagnostic
