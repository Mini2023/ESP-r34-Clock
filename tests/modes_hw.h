#pragma once
#include "mode_state.h"
#include <cJSON.h>
#include <memory>

// Explicitly enabled diagnostic image only. No upload requests, no Wi-Fi
// credentials and no settings changes except mode (restored after the test).
void captureFaces();
namespace faceTest {
uint32_t epoch;
bool exchange(const char* body, int expected, int mode = -1) {
    WiFiClient client;
    client.setTimeout(4);
    if (!client.connect(WiFi.softAPIP(), 80, 3000)) return false;
    client.printf(
        "%s /api/%s HTTP/1.1\r\nHost: 192.168.4.1\r\nOrigin: http://192.168.4.1\r\n"
        "X-CYD: 1\r\nConnection: close\r\nContent-Type: text/plain\r\nContent-Length: %u\r\n\r\n%s",
        body ? "POST" : "GET", body ? "mode" : "status", body ? strlen(body) : 0, body ? body : "");
    String line = client.readStringUntil('\n');
    int code = line.substring(9, 12).toInt();
    unsigned length = 0;
    while (client.connected() || client.available()) {
        auto row = client.readStringUntil('\n');
        if (row == "\r" || !row.length()) break;
        if (row.startsWith("Content-Length: ")) length = row.substring(16).toInt();
    }
    static char buf[2600];
    if (!length || length >= sizeof buf || client.readBytes(buf, length) != length) return false;
    buf[length] = 0;
    client.stop();
    if (body) {
        Serial.printf("[faces] POST %s status=%d\n", body, code);
        return code == expected;
    }
    std::unique_ptr<cJSON, decltype(&cJSON_Delete)> json(cJSON_Parse(buf), cJSON_Delete);
    auto value = [&](const char* key) {
        auto* field = cJSON_GetObjectItemCaseSensitive(json.get(), key);
        return cJSON_IsNumber(field) ? field->valueint : -1;
    };
    Serial.printf("[faces] mode=%d epoch=%d media=%d heap=%d\n", value("mode"), value("epoch"),
                  value("size"), value("heap"));
    return code == expected && value("mode") == mode && value("epoch") >= 1704067200 &&
           unsigned(value("size")) == device.current.size && !value("fault");
}

void run(void*) {
    int initial;
    {
        Lock lock(device.mutex);
        initial = modes::active();
    }
    char setting[32];
    snprintf(setting, sizeof setting, "time=%u", epoch);
    bool pass = exchange(setting, 200);
    pass &= exchange("mode=9", 400);
    pass &= exchange("mode=1", 400);
    pass &= exchange("style=8", 400);
    pass &= exchange("pack=6", 400);
    pass &= exchange("metric=3", 400);
    pass &= exchange("cover=2", 400);
    pass &= exchange("spotify=skip", 400);
    pass &= exchange("fahrenheit=2", 400);
    pass &= exchange("showStamp=2", 400);
    pass &= exchange("city=bad/location", 400);
    for (int id : {0, 2, 3, 4, 5, 6, 7, initial}) {
        snprintf(setting, sizeof setting, "mode=%d", id);
        pass &= exchange(setting, 200);
        delay(700);
        pass &= exchange(nullptr, 200, id);
        delay(4000);
    }
    Serial.printf("[faces] %s min=%u\n", pass ? "PASS" : "FAIL", ESP.getMinFreeHeap());
    vTaskDelete(nullptr);
}
void tick() {
    static bool ran = false;
    if (!Serial.available() || ran) return;
    if (Serial.peek() == 'V') {
        Serial.read();
        captureFaces();
        return;
    }
    if (Serial.available() < 11 || Serial.read() != 'D') return;
    epoch = Serial.parseInt();
    if (!modes::validTime(epoch)) return;
    ran = true;
    xTaskCreatePinnedToCore(run, "faces-test", 6144, nullptr, 1, nullptr, 1);
}
} // namespace faceTest
