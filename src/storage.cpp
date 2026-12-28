#include "device.h"
#include "desk.h"
#include "i18n.h"
#include "unit.h"
#include <bootloader_random.h>
#include <esp_crc.h>
#include <esp_littlefs.h>
#include <esp_random.h>
#include <esp_spi_flash.h>
#include <algorithm>
#include <SD.h>
#include <sys/stat.h>

namespace {
void initPassword() {
    auto& key = device.apPassword;
    auto& prefs = device.nvs;
    if (prefs.isKey("apPassword") && prefs.getString("apPassword", key, sizeof key) && strlen(key) >= 8)
        return;
    if (InitialKey[0]) {
        strcpy(key, InitialKey);
    } else {
        // Wi-Fi is still off. Enable the hardware entropy source just for this draw.
        constexpr char alphabet[] = "23456789abcdefghjkmnpqrstuvwxyzABCDEFGHJKLMNPQRSTUVWXYZ";
        bootloader_random_enable();
        for (int i = 0; i < 12; ++i)
            key[i] = alphabet[esp_random() % (sizeof alphabet - 1)];
        bootloader_random_disable();
        key[12] = 0;
    }
    if (prefs.putString("apPassword", key) != strlen(key))
        Serial.println("[NVS] temporary AP password for this boot");
}

bool mountFlash(bool first) {
    auto part =
        esp_partition_find_first(ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_DATA_SPIFFS, "spiffs");
    if (!part || part->address != 0x150000 || part->size != 0x2a0000) return false;
    // Both LittleFS superblocks start in the first two sectors. On a blank
    // board format before mounting, avoiding a spurious corruption report.
    // Never use format-on-failure on an installed clock.
    uint8_t block[512];
    bool blank = true;
    for (size_t offset = 0; offset < part->size; offset += sizeof block) {
        if (esp_partition_read(part, offset, block, sizeof block) != ESP_OK) return false;
        if (blank)
            blank = std::all_of(block, block + sizeof block, [](uint8_t b) { return b == 0xff; });
        if (blank) continue;
        // Preserve recognizable LittleFS even if NVS alone was erased.
        if (!first || memmem(block, sizeof block, "littlefs", 8)) return LittleFS.begin(false);
        // A different firmware may have left non-erased data. Try mounting
        // before allowing initialisation on this first installation only.
        if (offset + sizeof block >= 2 * SPI_FLASH_SEC_SIZE) return LittleFS.begin(true);
    }
    return esp_littlefs_format("spiffs") == ESP_OK && LittleFS.begin(false);
}

String cardPath(unsigned slot) {
    if (!slot) return SdCurrent;
    char path[32];
    snprintf(path, sizeof path, "%s/clip%03u.cyd", SdDir, slot);
    return path;
}
bool existsOnFlash(const char* path) {
    struct stat s;
    return stat((String("/littlefs") + path).c_str(), &s) == 0;
}
} // namespace

fs::FS& destination() {
    if (device.sd) return SD;
    return LittleFS;
}

File openMedia() {
    return device.onCard ? SD.open(cardPath(device.library.slot), FILE_READ)
                         : LittleFS.open(Current, FILE_READ);
}

Space::Space() {
    if (!device.mounted) return;
    total = device.sd ? SD.totalBytes() : LittleFS.totalBytes();
    used = device.sd ? SD.usedBytes() : LittleFS.usedBytes();
    if (total > used + Reserve) limit = std::min<uint64_t>(MaxUpload, total - used - Reserve);
}

// A verified upload gets a fresh name. No rename or removal of older media.
bool commitUpload() {
    if (!device.sd) return LittleFS.rename(Incoming, Current);
    auto& lib = device.library;
    unsigned id = lib.vacant();
    if (id == lib.Slots) return false;
    String path = cardPath(id);
    if (SD.exists(path) || !SD.rename(SdIncoming, path)) return false;
    lib.add(id);
    lib.slot = id;
    lib.elapsed = 0;
    device.nvs.putUShort("selected", id);
    return true;
}

namespace {
// Uploaded files were checked in full before commit. Only read their header
// here. Playback verifies the stream incrementally, without blocking touch.
bool selectMedia(unsigned id, bool persist) {
    auto& lib = device.library;
    if (!lib.has(id)) return false;
    Reader in;
    in.file = SD.open(cardPath(id), FILE_READ);
    media::Info next;
    if (!in.file || in.file.size() > MaxUpload || !media::readInfo(in, next)) {
        if (id != lib.slot) lib.skip(id);
        return false;
    }
    next.size = in.file.size();
    if (persist && device.nvs.putUShort("selected", id) != 2) return false;
    reloadDisplay();
    device.current = next;
    device.fault = false;
    device.onCard = true;
    lib.slot = id;
    lib.elapsed = 0;
    return true;
}
} // namespace

bool stepMedia(bool forward, bool persist) {
    auto& lib = device.library;
    // Bound attempts per action even with an unreadable card.
    for (int attempt = 0; attempt < 4 && lib.count > 1; ++attempt) {
        unsigned id = lib.neighbor(forward);
        if (selectMedia(id, persist)) return true;
        if (lib.has(id)) break; // NVS failure, not a bad file
    }
    return false;
}

int configureMedia(const char* body) {
    auto& lib = device.library;
    if (!device.sd) return 400;
    unsigned n;
    if (!strncmp(body, "cycle=", 6)) {
        if (!desk::decimal(body + 6, 300, n) || !lib.validCycle(n)) return 400;
        if (device.nvs.putUShort("cycle", n) != 2) return 500;
        lib.cycle = n;
        lib.elapsed = 0;
        return 200;
    }
    if (!strcmp(body, "item=next") || !strcmp(body, "item=prev"))
        return lib.count < 2 ? 400 : stepMedia(body[5] == 'n', true) ? 200 : 500;
    if (strncmp(body, "item=", 5) || !desk::decimal(body + 5, lib.count, n) || !n) return 400;
    return selectMedia(lib.find(n), true) ? 200 : 500;
}

Device device;

bool Device::save(const Settings& next) {
    if (!next.valid() || nvs.putBytes("screen", &next, sizeof next) != sizeof next) return false;
    settings = next;
    return true;
}

bool Reader::take(void* dst, size_t size) {
    uint8_t* bytes = static_cast<uint8_t*>(dst);
    if (file.read(bytes, size) != size) return false;
    if (check) {
        size_t skip = offset < 8 ? std::min(size, size_t(8 - offset)) : 0;
        crc = esp_crc32_le(crc, bytes + skip, size - skip);
    }
    offset += size;
    return true;
}

// Only the setup task (before HTTP starts) and the single HTTP worker call this.
// The verifier and player have independent cursors and share scratch space for one strip at a time.
bool inspect(fs::FS& fs, const char* path, media::Info& info) {
    static media::Decoder verifier;
    Reader in;
    in.check = true;
    in.file = fs.open(path, FILE_READ);
    if (!in.file || in.file.size() > MaxUpload || !verifier.header(in)) return false;
    uint32_t lastYield = millis();
    while (verifier.frame < verifier.info.frames) {
        if (!verifier.beginFrame(in)) return false;
        while (verifier.mask) {
            if (!verifier.strip(in, [](unsigned, unsigned, unsigned, uint16_t*) {})) return false;
            if (millis() - lastYield >= 12) {
                delay(1);
                lastYield = millis();
            }
        }
    }
    if (in.offset != in.file.size() || in.crc != verifier.info.crc) return false;
    info = verifier.info;
    info.size = in.offset;
    return true;
}

void initStorage() {
    // Arduino-ESP32 initialises the default NVS partition before setup().
    // Opening read/write creates our namespace on a freshly erased board.
    bool ready = device.nvs.begin("cydmedia", false);
    if (!ready) Serial.println("[NVS] using volatile defaults");
    initPassword();
    char lang[3] = {};
    if (device.nvs.isKey("lang") && device.nvs.getString("lang", lang, sizeof lang))
        ui::german() = !strcmp(lang, "de");
    else if (ready)
        device.nvs.putString("lang", "en");
    Settings saved;
    if (device.nvs.isKey("screen") && device.nvs.getBytesLength("screen") == sizeof saved &&
        device.nvs.getBytes("screen", &saved, sizeof saved) == sizeof saved && saved.valid())
        device.settings = saved;
    Network net;
    if (device.nvs.isKey("network") && device.nvs.getBytesLength("network") == sizeof net &&
        device.nvs.getBytes("network", &net, sizeof net) == sizeof net && !net.ssid[32] && !net.key[63])
        device.network = net;

    // Allow formatting an uninitialised partition only on first installation.
    bool first = ready && !device.nvs.getBool("formatted", false);
    if (mountFlash(first)) {
        if (first) device.nvs.putBool("formatted", true);
        device.mounted = true;
        if (existsOnFlash(Incoming)) LittleFS.remove(Incoming);
    } else
        Serial.println("[FS] flash unavailable");
    SPI.begin(18, 19, 23, 5);
    // Never initialise or format the contents of a removable card.
    if (SD.begin(5, SPI, 20000000, "/sd", 6, false) || SD.begin(5, SPI, 4000000, "/sd", 6, false)) {
        device.sd = true;
        Serial.printf("[SD] mounted %llu MiB\n", SD.cardSize() >> 20);
    } else
        Serial.println("[SD] no card mounted");
}

void restoreMedia() {
    if (device.sd) {
        if (SD.exists(SdPrevious) && !SD.exists(SdCurrent)) SD.rename(SdPrevious, SdCurrent);
        auto& lib = device.library;
        unsigned interval = device.nvs.getUShort("cycle", 0);
        if (lib.validCycle(interval)) lib.cycle = interval;
        if (SD.exists(SdIncoming)) SD.remove(SdIncoming);
        if (SD.exists(SdDir)) {
            File dir = SD.open(SdDir);
            while (dir && dir.isDirectory()) {
                bool folder = false;
                String path = dir.getNextFileName(&folder);
                if (!path.length()) break;
                if (folder) continue;
                int id = lib.identify(path.c_str() + path.lastIndexOf('/') + 1);
                if (id >= 0) lib.add(id);
            }
        }
        unsigned id = device.nvs.getUShort("selected", 0);
        if (!lib.has(id)) id = lib.find(1);
        while (lib.count) {
            lib.slot = id;
            if (inspect(SD, cardPath(id).c_str(), device.current)) {
                device.onCard = true;
                device.fault = false;
                break;
            }
            device.fault = true;
            lib.skip(id);
            id = lib.neighbor(true);
        }
    }
    if (!device.onCard && device.mounted && existsOnFlash(Current))
        device.fault = !inspect(LittleFS, Current, device.current);
    device.mounted |= device.sd;
    Serial.printf("[FS] source=%s media=%u bytes, %u frames crc=%08x error=%d\n",
                  device.onCard ? "SD" : "flash", device.current.size, device.current.frames,
                  device.current.crc, device.fault);
}
