#include "../src/dashboard.h"
#include <cassert>

int main() {
    using namespace dashboard;
    const char* ip = "192.168.1.50";
    assert(matches(ip, nullptr, ip, true));
    assert(matches("192.168.1.50:80", "http://192.168.1.50", ip, true));
    assert(matches(Local, "http://CYD-Display.local:80", ip, true));
    assert(matches("cyd-display.LOCAL:80", nullptr, ip, true));
    assert(!matches(Local, nullptr, ip, false));
    assert(!matches("other.local", nullptr, ip, true));
    assert(!matches("cyd-display.local.example", nullptr, ip, true));
    assert(!matches("192.168.1.50:3000", nullptr, ip, true));
    assert(!matches(ip, "http://cyd-display.local", ip, true));
    assert(!matches(ip, "null", ip, true));
    assert(!matches(ip, "http://192.168.1.50.example", ip, true));
    assert(matches("192.168.4.1", "http://192.168.4.1", "192.168.4.1", false));
    char value[33];
    assert(cookie("a=b; cyd=00112233445566778899aabbccddeeff; b=c", value));
    assert(!strcmp(value, "00112233445566778899aabbccddeeff"));
    assert(!cookie("mycyd=00112233445566778899aabbccddeeff", value));
    assert(!cookie("cyd=00112233445566778899aabbccddeefg", value));
    assert(!cookie("cyd=", value));

    Pairing p;
    assert(!p.active(0) && !p.use("000000", 0));
    p.open(1000012, UINT32_MAX - 999);
    assert(p.active(0) && !strcmp(p.pin, "000012"));
    assert(p.use("000012", 118999) && p.linked);
    assert(!p.use("000012", 118999));
    p.open(111111, 100);
    assert(!p.linked && !p.use("111111", 120100));
    p.open(123456, 100);
    for (int i = 0; i < 5; i++)
        assert(!p.use("654321", 200));
    assert(!p.use("123456", 300) && !p.active(300));
    p.open(123456, 0);
    p.clear();
    assert(!p.use("123456", 10));

    assert(automationCommand("/api/settings", "power=1"));
    assert(automationCommand("/api/settings", "brightness=25"));
    assert(automationCommand("/api/mode", "mode=3"));
    assert(automationCommand("/api/mode", "timer=next"));
    assert(!automationCommand("/api/settings", "rotation=2"));
    assert(!automationCommand("/api/wifi", "power=0"));
    assert(!automationCommand("/api/mode", "city=Berlin"));
    assert(!automationCommand("/api/mode", "time=12345678"));
    assert(!automationCommand("/api/automation", "create"));
    assert(!automationCommand("/api/spotify", "disconnect"));
    assert(!automationCommand("/api/mode", "spotify=toggle"));
    assert(!automationCommand("/api/mode", "cover=0"));
    puts("PASS dashboard origins, session cookies, pairing, token scope");
}
