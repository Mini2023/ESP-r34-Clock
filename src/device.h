#pragma once
#include <Arduino.h>
#include <LittleFS.h>
#include <Preferences.h>
#include <WiFi.h>
#include <mutex>
#include "media.h"
#include "library.h"
#include "dashboard.h"

constexpr char ApName[] = "CYD-Display";
constexpr char Current[] = "/current.cyd";
constexpr char Incoming[] = "/incoming.tmp";
constexpr char SdDir[] = "/CYD-STUDIO";
constexpr char SdCurrent[] = "/CYD-STUDIO/current.cyd";
constexpr char SdIncoming[] = "/CYD-STUDIO/incoming.tmp";
constexpr char SdPrevious[] = "/CYD-STUDIO/previous.cyd";
constexpr uint32_t MaxUpload = 32U * 1024 * 1024;
constexpr uint32_t Reserve = 65536; // CTZ links, directories, free erase blocks

struct Settings {
    uint8_t brightness = 80, rotation = 0, power = 1, paused = 0, invert = 0;
    uint16_t speed = 100;
    bool valid() const {
        return brightness >= 1 && brightness <= 100 && rotation <= 3 && power <= 1 && paused <= 1 &&
               invert <= 1 && speed >= 25 && speed <= 300;
    }
};

struct Network {
    char ssid[33] = {};
    char key[64] = {};
};

struct Device {
    std::mutex mutex;
    Settings settings;
    Network network;
    char apPassword[64] = {}; // Set once at boot, never included in status.
    dashboard::Pairing pairing;
    uint32_t homeIP = 0;
    bool mdns = false;
    Preferences nvs;
    media::Info current;
    media::Library library;
    bool sd = false, onCard = false, mounted = false, fault = false, networkChanged = false;
    bool save(const Settings& next);
};
using Lock = std::lock_guard<std::mutex>;
extern Device device;

struct Reader {
    File file;
    bool check = false;
    uint32_t offset = 0, crc = 0;
    bool take(void* dst, size_t size);
};

struct Space {
    uint64_t total = 0, used = 0;
    uint32_t limit = 0;
    Space();
};
fs::FS& destination();
File openMedia();
bool inspect(fs::FS& fs, const char* path, media::Info& info);
int configureMedia(const char* body);
bool stepMedia(bool forward, bool persist);
bool commitUpload(); // caller holds device.mutex, player stream closed
void initStorage();
void restoreMedia();
void initDisplay();
void beginWelcome();
void displayTick(bool starting);
void resumeDisplay(bool pausedOnOpen);
void reloadDisplay(); // caller holds device.mutex
bool startHttp();
