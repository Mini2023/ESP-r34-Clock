#include "../src/desk.h"
#include "../src/library.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <string>

using namespace desk;

int main(int argc, char** argv) {
    Pomodoro t;
    assert(t.seconds() == 1500 && t.phase == Ready);
    assert(!t.command("pause", 10) && !t.command("next", 20));
    assert(t.command("start", UINT32_MAX - 999));
    assert(!t.tick(0) && t.seconds() == 1499);
    assert(!t.tick(120) && t.seconds() == 1499);
    assert(t.command("pause", 251) && t.remaining == 1498749);
    t.minutes[0] = 10;
    assert(t.duration == 1500000);
    assert(!t.tick(3000000) && t.remaining == 1498749);
    assert(t.command("start", 3000000));
    assert(!t.tick(4498748) && t.seconds() == 1);
    assert(t.tick(4498749) && t.phase == Done && t.celebration == Pomodoro::FinishMs);
    assert(!t.tick(4501149) && !t.celebration && !t.seconds());
    assert(t.command("next", 4502000) && t.rest && t.seconds() == 300);
    assert(t.duration == 300000);
    assert(t.tick(4902000));
    t.minutes[0] = 99;
    assert(t.command("next", 4902000) && !t.rest && t.seconds() == 5940);
    assert(t.command("reset", 4902010) && t.phase == Ready && t.seconds() == 5940);
    assert(!t.command("unknown", 5100000));

    Pc pc;
    SerialInput usb;
    auto feed = [&](const std::string& line) {
        int n = 0;
        for (char ch : line)
            n += usb.push(ch, pc, UINT32_MAX - 999);
        return n;
    };
    assert(!feed("junk\nCYD 2 4 5 6\nCYD 101 0\nCYD -1 3\nCYD 23"));
    assert(feed(" 90\r\n") == 1 && pc.online && pc.cpu == 23 && pc.ram == 90);
    assert(!feed("CYD 91 120\n") && pc.cpu == 23);
    assert(!feed(std::string(512, 'x') + "CYD 1 1\n"));
    assert(!pc.expire(4999) && pc.expire(5000) && !pc.online);
    assert(feed("CYD 0 0\nCYD 100 100\n") == 2 && pc.online && pc.cpu == 100);

    assert(feed("CYD 5 9 0\n") == 1 && pc.cpu == 5 && pc.ram == 9 && pc.gpu == 0);
    assert(feed("CYD 100 100 100\r\n") == 1 && pc.gpu == 100);
    assert(!feed("CYD 8 7 101\nCYD 4 5 \nCYD 4 5 -1\nCYD 1 1 3x\n") && pc.gpu == 100 && pc.cpu == 100);
    assert(feed("CYD 11 49\n") == 1 && pc.gpu == -1 && pc.ram == 49);
    Counter c;
    uint32_t v = 42;
    char url[256];
    assert(!counterUrl(c, url, sizeof url));
    for (auto bad : {"1", "1\n../bad", "1\nabc/..", "1\na/b/c", "1\nabc/", "1\n/o", "1\na/b?test",
                     "1\na/b\nsecret", "1\na/b\n", "2\nBTC", "3\n@name", "3\n@name\nbad\r",
                     "3\n@name&test\nkey", "4\n-12\nabc\nd", "4\n22\nclient", "5\nabc"})
        assert(!counterConfig(bad, c));
    assert(counterConfig("1\noctocat/Hello-World", c));
    assert(counterUrl(c, url, sizeof url) &&
           !strcmp(url, "https://api.github.com/repos/octocat/Hello-World"));
    assert(!counterUrl(c, url, 12));
    assert(parseCounter(c, R"({"stargazers_count":0})", v) && v == 0);
    for (auto bad :
         {"{}", "null", "[]", "{", R"({"stargazers_count":-1})", R"({"stargazers_count":4.3})",
          R"({"stargazers_count":4294967296})", R"({"stargazers_count":"33"})"})
        assert(!parseCounter(c, bad, v) && v == 0);
    if (argc > 1) {
        std::ifstream file(argv[1]);
        std::string json((std::istreambuf_iterator<char>(file)), {});
        assert(parseCounter(c, json.c_str(), v));
    }
    assert(counterConfig("2\nEUR", c) && counterUrl(c, url, sizeof url));
    assert(parseCounter(c, R"({"time":1798322709,"USD":50000,"EUR":45001})", v) && v == 45001);
    assert(!parseCounter(c, R"({"USD":50000})", v));
    assert(counterConfig("3\n@channel\nkey_123", c) && counterUrl(c, url, sizeof url));
    assert(strstr(url, "forHandle=@channel") && !strstr(url, c.secret));
    assert(parseCounter(c, R"({"items":[{"statistics":{"subscriberCount":"123000000"}}]})", v) &&
           v == 123000000);
    assert(!parseCounter(
        c, R"({"items":[{"statistics":{"subscriberCount":"23","hiddenSubscriberCount":true}}]})", v));
    assert(!parseCounter(c, R"({"items":[{"statistics":{"subscriberCount":"4294967296"}}]})", v));
    assert(counterConfig("3\nUC1234567890123456789012\nkey", c) && counterUrl(c, url, sizeof url));
    assert(strstr(url, "id=UC"));
    assert(counterConfig("4\n123456\nabc\nxyz", c) && counterUrl(c, url, sizeof url));
    assert(strstr(url, "broadcaster_id=123456") && !strstr(url, "xyz"));
    assert(parseCounter(c, R"({"data":[],"total":1246})", v) && v == 1246);
    assert(!parseCounter(c, R"({"error":true,"total":0})", v) && v == 1246);
    assert(counterConfig("0", c) && !c.client[0] && !c.secret[0] && !c.source);

    media::Library l;
    assert(l.identify("current.cyd") == 0 && l.identify("CLIP001.CYD") == 1 &&
           l.identify("clip999.cyd") == 999);
    for (auto bad : {"clip000.cyd", "clip0999.cyd", "clip1.cyd", "clip0-1.cyd", "previous.cyd",
                     "incoming.tmp", "other.gif"})
        assert(l.identify(bad) == -1);
    assert(l.vacant() == 0 && l.neighbor(false) == l.Slots);
    l.add(0);
    l.add(999);
    l.add(8);
    l.add(999);
    assert(l.count == 3 && l.vacant() == 1 && l.find(2) == 8 && l.ordinal() == 1);
    assert(l.neighbor(false) == 999 && l.neighbor(true) == 8);
    l.slot = 999;
    assert(l.ordinal() == 3 && l.neighbor(true) == 0 && l.neighbor(false) == 8);
    assert(!l.advance(100000));
    for (auto d : {15u, 30u, 60u, 300u, 0u}) {
        l.cycle = l.nextCycle();
        assert(l.cycle == d && l.validCycle(d));
        if (d) assert(!l.advance(d * 1000 - 1) && l.advance(1) && !l.elapsed);
    }
    assert(!l.validCycle(1) && !l.validCycle(301));
    l.skip(0);
    l.skip(8);
    l.cycle = 30;
    assert(!l.advance(60000) && l.count == 1 && l.ordinal() == 1);
    assert(l.vacant() == 1);
    for (unsigned id = 0; id < l.Slots; id++)
        l.add(id);
    assert(l.vacant() == l.Slots && l.count == l.Slots && l.find(1000) == 999);
    puts("PASS Pomodoro, USB framing/expiry, four providers, invalid responses and SD cycling");
}
