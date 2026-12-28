#pragma once
#include <stdint.h>
#include <stddef.h>
#include <memory>

namespace spotify {
// These values also appear in the dashboard. Each bit corresponds to a touch target.
enum Status : uint8_t {
    Unlinked,
    Offline,
    Clock,
    Loading,
    Idle,
    Ready,
    Denied,
    Limited,
    Failed,
    Login,
    Storage,
    Disabled
};
enum Action : uint8_t { None = 0, Previous = 1, Toggle = 2, Next = 4 };

// A transiently empty response isn't proof that playback has stopped.
// Only reads are retried. Never repeat a skip that may already have reached Spotify.
struct Recovery {
    uint8_t failures = 0;
    bool confirmingIdle = false;
    void reset() { *this = {}; }
    uint32_t retry(bool idle) {
        if (idle && confirmingIdle) return 0;
        confirmingIdle = idle;
        constexpr uint16_t delays[] = {750, 2000, 5000};
        return failures < 3 ? delays[failures++] : 0;
    }
};
struct Track {
    char title[161] = {}, artist[121] = {}, id[23] = {}, image[41] = {};
    bool playing = false;
    uint8_t allowed = 0;
    uint32_t duration = 0, progress = 0, stamp = 0;
    uint32_t position(uint32_t now) const {
        uint32_t delta = playing ? now - stamp : 0;
        return delta >= duration - progress ? duration : progress + delta;
    }
    void toggleConfirmed(uint32_t now) {
        progress = position(now);
        stamp = now;
        playing = !playing;
    }
};
constexpr unsigned Side = 64, Pixels = Side * Side;
struct Player {
    Track track;
    const uint16_t* art = nullptr;
    uint32_t version = 0;
    uint8_t cover = 1;
    Status status = Unlinked;
    Action pending = None;
};
extern Player player;
// The single data worker can decode into the fixed slot only after unpublishing it.
const uint16_t* decode(const char* data, unsigned bytes);

// Only the shared data task talks to Spotify. All other calls hold device.mutex.
void init();
void update();
void leave();
Status status();
const char* message(Status s);
uint8_t controls();
bool command(Action action);
bool setup(const char* body, char* reply, size_t capacity);
bool json(char* out, size_t size);

struct Grant {
    char client[33] = {}, refresh[769] = {};
    bool valid() const;
};
struct Access {
    char bearer[1536] = {};
    uint32_t lifetime = 0;
};
bool clientId(const char* value);
bool codeValid(const char* value);
bool token(const char* data, Grant& grant, Access& access);
void omitMarkets(char* data);
Status playback(const char* data, Track& track);
void ascii(const char* utf8, char* out, size_t capacity);
} // namespace spotify
