#include "device.h"
#include <esp_crc.h>
#include <SD.h>
#include <sys/stat.h>

namespace {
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
    return device.onCard ? SD.open(SdCurrent, FILE_READ) : LittleFS.open(Current, FILE_READ);
}

Space::Space() {
    if (!device.mounted) return;
    total = device.sd ? SD.totalBytes() : LittleFS.totalBytes();
    used = device.sd ? SD.usedBytes() : LittleFS.usedBytes();
    if (total > used + Reserve) limit = std::min<uint64_t>(MaxUpload, total - used - Reserve);
}

// FAT cannot replace an existing file in a single rename. Keep the last
// committed file until the new name is in place, including across resets.
bool commitUpload() {
    if (!device.sd) return LittleFS.rename(Incoming, Current);
    bool hadFile = SD.exists(SdCurrent);
    if (SD.exists(SdPrevious)) return false;
    if (hadFile && !SD.rename(SdCurrent, SdPrevious)) return false;
    if (!SD.rename(SdIncoming, SdCurrent)) {
        if (hadFile) SD.rename(SdPrevious, SdCurrent);
        return false;
    }
    if (hadFile) SD.remove(SdPrevious);
    return true;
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
// The player uses its own decoder, so verifying an upload never borrows its buffer.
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
    if (!device.nvs.begin("cydmedia", false)) {
        Serial.println("[NVS] open failed");
        return;
    }
    Settings saved;
    if (device.nvs.isKey("screen") && device.nvs.getBytesLength("screen") == sizeof saved &&
        device.nvs.getBytes("screen", &saved, sizeof saved) == sizeof saved && saved.valid())
        device.settings = saved;
    Network net;
    if (device.nvs.isKey("network") && device.nvs.getBytesLength("network") == sizeof net &&
        device.nvs.getBytes("network", &net, sizeof net) == sizeof net && !net.ssid[32] && !net.key[63])
        device.network = net;

    // Allow formatting an uninitialised partition only on first installation.
    bool first = !device.nvs.getBool("formatted", false);
    if (ESP.getFlashChipSize() == 4194304 && LittleFS.begin(first)) {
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
        Serial.println("[SD] mount failed, using internal flash");
}

void restoreMedia() {
    if (device.sd) {
        if (SD.exists(SdPrevious) && !SD.exists(SdCurrent)) SD.rename(SdPrevious, SdCurrent);
        if (SD.exists(SdCurrent)) {
            device.onCard = inspect(SD, SdCurrent, device.current);
            device.fault = !device.onCard;
            if (device.onCard && SD.exists(SdPrevious)) SD.remove(SdPrevious);
        }
    }
    if (!device.onCard && device.mounted && existsOnFlash(Current))
        device.fault = !inspect(LittleFS, Current, device.current);
    device.mounted |= device.sd;
    Serial.printf("[FS] source=%s media=%u bytes, %u frames crc=%08x error=%d\n",
                  device.onCard ? "SD" : "flash", device.current.size, device.current.frames,
                  device.current.crc, device.fault);
}
