#include "../src/spotify.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <string>

using namespace spotify;
int main() {
    Grant login;
    Access access;
    assert(!login.valid());
    // Generate a dummy ID instead of storing a Spotify application ID.
    memset(login.client, 'a', 32);
    assert(clientId(login.client));
    assert(!clientId("010") && !clientId("0123456789abcdef0123456789abcde&"));
    assert(!codeValid("") && codeValid("tc-ABC_~.") && !codeValid("abc&x=3"));
    assert(!codeValid(std::string(1025, 'X').c_str()));
    assert(!token(R"({"access_token":"ABC","expires_in":3600})", login, access));
    assert(token(R"({"access_token":"ABC","expires_in":3600,"refresh_token":"XY-Z"})", login, access));
    assert(login.valid() && !strcmp(access.bearer, "Bearer ABC") && access.lifetime == 3570000);
    assert(token(R"({"access_token":"DEF","expires_in":3600})", login, access));
    assert(!strcmp(login.refresh, "XY-Z"));
    assert(token(R"({"access_token":"G","expires_in":300,"refresh_token":"R2"})", login, access));
    assert(!strcmp(login.refresh, "R2"));
    for (auto invalid : {R"({"error":"invalid_grant"})", R"({"expires_in":300,"access_token":"a\rb"})",
                         R"({"expires_in":30,"access_token":"def"})", R"({"access_token":"a"})"})
        assert(!token(invalid, login, access));
    Track t;
    assert(playback("{}", t) == Failed);
    assert(playback(R"({"is_playing":true,"item":null})", t) == Idle);
    std::string countries = R"("GB")";
    for (int i = 0; i < 180; ++i)
        countries += R"(, "DE")";
    auto large = R"({"is_playing":true,"item":{"name":"\"available_markets\": [test]",
        "available_markets" : [)" +
                 countries + R"(],"artists":[{"name":"Küstenlicht"}],
        "album":{"available_markets":[)" +
                 countries + "]}}}";
    omitMarkets(large.data());
    assert(large.find("GB") == std::string::npos && large.find("DE") == std::string::npos);
    assert(playback(large.c_str(), t) == Ready && !strcmp(t.artist, "Küstenlicht"));
    assert(!strcmp(t.title, "\"available_markets\": [test]"));
    for (std::string value : {"[\"DE\",]", "[\"US\", 0]", "[\"A", "[\"AB", "[\"ABC\"]", "null"}) {
        std::string raw = "{\"available_markets\":" + value;
        auto copy = raw;
        omitMarkets(copy.data());
        assert(copy == raw);
    }
    assert(playback(
               R"({"is_playing":true,"progress_ms":57000,"actions":{"disallows":{"skipping_prev":true}},
        "item":{"id":"AB12345678901234567890","name":"Ärger \"Test\"\nMüller","duration_ms":60000,
        "artists":[{"name":"Küstenlicht"},{"name":"Delta"}],"album":{"images":[
          {"width":300,"url":"https://i.scdn.co/image/aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"},
          {"width":64,"url":"https://i.scdn.co/image/bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb"},
          {"width":64,"url":"https://evil.invalid/image/cccccccccccccccccccccccccccccccccccccccc"}
        ]}}})",
               t) == Ready);
    assert(!strcmp(t.title, "Ärger \"Test\" Müller") && !strcmp(t.artist, "Küstenlicht, Delta"));
    assert(t.image[0] == 'b' && strlen(t.id) == 22 && t.allowed == (Toggle | Next));
    char text[64];
    ascii(t.title, text, sizeof text);
    assert(!strcmp(text, "Aerger \"Test\" Mueller"));
    ascii("größer ☀️", text, sizeof text);
    assert(!strncmp(text, "groesser ", 9));
    t.stamp = UINT32_MAX - 999;
    assert(t.position(0) == 58000 && t.position(8000) == 60000);
    t.toggleConfirmed(0);
    assert(!t.playing && t.position(5000) == 58000);
    t.toggleConfirmed(6000);
    assert(t.playing && t.position(7000) == 59000);
    Recovery recovery;
    assert(recovery.retry(false) == 750);
    assert(recovery.retry(false) == 2000);
    assert(recovery.retry(false) == 5000);
    assert(!recovery.retry(false));
    recovery.reset();
    assert(recovery.retry(true) && !recovery.retry(true));
    recovery.reset();
    assert(recovery.retry(false) && recovery.retry(true) && !recovery.retry(true));
    assert(playback(R"({"is_playing":false,"progress_ms":9000,"device":{"is_restricted":true},
      "item":{"name":"Hafen","duration_ms":8000,"id":"bad","album":{"images":[
        {"width":64,"url":"https://i.scdn.co/image/aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa/"}
      ]}}})",
                    t) == Ready);
    assert(!t.playing && !t.id[0] && !t.image[0] && !t.allowed && !t.position(999));
    assert(playback(R"({"is_playing":false,"progress_ms":15,"actions":{"disallows":{"resuming":true}},
      "item":{"name":"Folge 1","type":"episode","duration_ms":100,"show":{"name":"Meer"}}})",
                    t) == Ready);
    assert(t.allowed == (Previous | Next) && t.position(999) == 15 && !strcmp(t.artist, "Meer"));
    auto data = R"({"is_playing":true,"item":{"name":")" + std::string(159, 'A') + "Ü" + R"("}})";
    assert(playback(data.c_str(), t) == Ready && strlen(t.title) == 159);
    puts("PASS Spotify tokens, player state, market lists, cover validation, retries and rollover");
}
