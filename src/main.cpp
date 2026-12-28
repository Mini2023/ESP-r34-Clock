#include "device.h"
#include "modes.h"
#include "access.h"
#include <esp_wifi.h>
#include <mdns.h>
#ifdef CYD_SELFTEST
#include "../tests/selftest.h"
#elif defined(CYD_FACE_TEST)
#include "../tests/modes_hw.h"
#endif

namespace {
uint32_t startup, reconnect;
bool connecting = false;

// ESP-IDF listens for station address changes and re-announces services.
void advertise() {
    static bool initialized = false;
    static uint32_t lastTry = 0;
    if (device.mdns || !WiFi.isConnected() || (lastTry && millis() - lastTry < 30000)) return;
    lastTry = millis();
    if (!initialized) initialized = mdns_init() == ESP_OK;
    if (initialized && mdns_hostname_set(dashboard::Host) == ESP_OK &&
        mdns_service_add("CYD Studio", "_http", "_tcp", 80, nullptr, 0) == ESP_OK) {
        Lock guard(device.mutex);
        device.mdns = true;
        Serial.printf("[mDNS] http://%s/\n", dashboard::Local);
    } else
        Serial.println("[mDNS] IP only, retrying");
}

void station(const Network& net) {
    if (WiFi.getMode() & WIFI_STA) WiFi.disconnect(false, false);
    connecting = net.ssid[0];
    if (connecting) {
        WiFi.mode(WIFI_AP_STA);
        WiFi.begin(net.ssid, net.key);
        reconnect = millis();
    } else
        WiFi.mode(WIFI_AP);
}

void networkTick() {
    static uint32_t changeAt = 0;
    static IPAddress last;
    Network next;
    bool apply = false;
    {
        Lock guard(device.mutex);
        if (device.networkChanged) {
            device.networkChanged = false;
            changeAt = millis() + 700;
        }
        if (changeAt && int32_t(millis() - changeAt) >= 0) {
            changeAt = 0;
            apply = true;
            next = device.network;
        }
    }
    if (apply) station(next);
    static uint32_t report = 0;
    if (millis() - report >= 15000) {
        report = millis();
        Serial.printf("[AP] clients=%u channel=%d heap=%u min=%u\n", WiFi.softAPgetStationNum(),
                      WiFi.channel(), ESP.getFreeHeap(), ESP.getMinFreeHeap());
    }
    if (connecting && !WiFi.isConnected() && millis() - reconnect > 30000) {
        WiFi.reconnect();
        reconnect = millis();
    }
    advertise();
    IPAddress now = WiFi.isConnected() ? WiFi.localIP() : IPAddress();
    if (now != last) {
        last = now;
        Serial.printf("[WiFi] station=%s\n", now.toString().c_str());
        Lock guard(device.mutex);
        device.homeIP = uint32_t(now);
        device.pairing.clear();
        if (!device.current.size) reloadDisplay();
    }
}
} // namespace

void setup() {
    Serial.begin(115200);
    Serial.printf("\n[CYD] %s CPU=%u MHz flash=%u reset=%d\n", ESP.getChipModel(), ESP.getCpuFreqMHz(),
                  ESP.getFlashChipSize(), esp_reset_reason());
    initStorage();
    initDisplay();
    WiFi.onEvent([](WiFiEvent_t event, WiFiEventInfo_t info) {
        if (event == ARDUINO_EVENT_WIFI_AP_STACONNECTED) Serial.println("[AP] client joined");
        if (event == ARDUINO_EVENT_WIFI_AP_STADISCONNECTED) Serial.println("[AP] client left");
        if (event == ARDUINO_EVENT_WIFI_AP_STAIPASSIGNED)
            Serial.printf("[AP] DHCP %s\n",
                          IPAddress(info.wifi_ap_staipassigned.ip.addr).toString().c_str());
    });
    WiFi.persistent(false);
    WiFi.setHostname(dashboard::Host);
    // Keep the native DHCP server and its lease range on the default AP network.
    IPAddress ap(192, 168, 4, 1);
    bool ready = WiFi.softAP(ApName, AccessKey, 6, false, 4);
    if (ready && WiFi.softAPIP() != ap) ready = WiFi.softAPConfig(ap, ap, IPAddress(255, 255, 255, 0));
    esp_wifi_set_bandwidth(WIFI_IF_AP, WIFI_BW_HT20);
    WiFi.setSleep(false);
    Serial.printf("[AP] %s %s %s\n", ApName, WiFi.softAPIP().toString().c_str(),
                  ready ? "OK" : "ERROR");
    station(device.network);
    modes::init();
    beginWelcome();
    restoreMedia();
    modes::networkTick();
    startup = millis();
    bool server = ready && startHttp();
    Serial.printf("[HTTP] %s heap=%u min=%u\n", server ? "ready" : "FAILED", ESP.getFreeHeap(),
                  ESP.getMinFreeHeap());
}

void loop() {
    static bool started = false;
    static uint32_t last = 0;
    if (millis() - last >= 250) {
        last = millis();
        networkTick();
        modes::networkTick();
    }
    if (!started && millis() - startup >= 2100) started = true;
#if !defined(CYD_FACE_TEST) && !defined(CYD_SELFTEST)
    modes::usbTick();
#endif
    displayTick(!started);
#ifdef CYD_SELFTEST
    if (started) diagnostic::tick();
#elif defined(CYD_FACE_TEST)
    if (started) faceTest::tick();
#endif
    delay(1);
}
