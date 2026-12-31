// Exercise the real Bluetooth polling and handshake code with a fake clock and plugin.
#include "transport/bt_bootstrap.h"
#include "transport/plugin_watch.h"
#include "logger/vita_log.h"
#include "vita_auto_usb.h"
#include <psp2/kernel/threadmgr.h>

#include <cassert>
#include <cstdio>
#include <cstring>
#include <string>

namespace {
constexpr uint32_t phone[] = {0x12345678, 0x9abc}, none[] = {0, 0};
constexpr int alreadyConnected = static_cast<int>(0x802f020au);

struct Radio {
    VitaAutoBtInfo info{};
    int ms = 0, state = 6, connectResult = 0, disconnectResult = 0;
    int calls = 0, drops = 0;
    bool claimOnQuery = false;
    std::string rx;
    Radio()
    {
        info.layoutSize = sizeof(info);
        info.state = VITA_AUTO_BT_READY;
        info.iap2Installed = 1;
    }
} radio;

struct Session {
    BtBootstrap bt;
    WifiNetInfo net{"192.0.2.1", "test", "02:00:00:00:00:01"};

    explicit Session(const uint32_t* saved = phone, bool recoverEarlyLink = true)
    {
        radio = Radio{};
        const bool started = bt.begin("test", "", saved, recoverEarlyLink);
        assert(started);
    }

    void poll(int ms)
    {
        radio.ms = ms;
        const auto state = bt.poll(net, 5288, "test-only");
        assert(state != BtBootstrap::State::Failed);
    }

    void link(const uint32_t* peer = phone)
    {
        radio.info.state = VITA_AUTO_BT_LINKED;
        radio.info.peerValid = 1;
        radio.info.peerMac0 = peer[0];
        radio.info.peerMac1 = peer[1];
        radio.info.iap2Milestones = VITA_AUTO_IAP2_NO_SERVICE;
    }

    void handOff(bool acknowledge = true, const uint32_t* peer = phone)
    {
        link(peer);
        poll(100);
        assert(radio.info.claimed);
        radio.rx.assign("\0\0\0\2", 4); // Wi-Fi info request
        poll(200);
        assert(wireless_status::progress() == wireless_status::Progress::DetailsSent);
        if (acknowledge)
            radio.rx.assign("\0\2\0\6\x08\0", 6); // Wi-Fi connect status = success
        // A timeout also reaches Done. Only an explicit ACK should allow release.
        poll(acknowledge ? 300 : 6300);
        assert(bt.state() == BtBootstrap::State::Done);
        bt.handOff();
        assert(!radio.info.claimed && radio.drops == 0);
    }

    void checkRelease(int expectedDrops)
    {
        bt.releasePhoneAudio();
        bt.releasePhoneAudio();
        assert(radio.drops == expectedDrops && radio.calls == 0);
    }
};

void earlyLink(int state, int result = 0, int dropResult = 0)
{
    Session s;
    radio.state = state;
    radio.connectResult = result;
    radio.disconnectResult = dropResult;
    s.poll(0);
    s.poll(1999);
    assert(radio.drops == 0);
    s.poll(2000);
    assert(radio.drops == 1);
    const int calls = radio.calls;
    s.poll(3999);
    assert(radio.calls == calls);
    s.poll(4000);
    assert(radio.calls == calls + 1);
    s.poll(6000);
    s.poll(24000);
    assert(radio.drops == 1); // even if the phone still looks linked
}
} // namespace

unsigned long long sceKernelGetSystemTimeWide() { return 1000000ull + 1000ull * radio.ms; }
void vitaLog(const char*, ...) {}
void plugin_watch::start() {}
int vitaAutoUsbClientLoad(const char*) { return 0; }
int vitaAutoBtConfigureName(const char*, const char*) { return 0; }
int vitaAutoBtSetOptions(uint32_t) { return 0; }
int vitaAutoBtEnable() { return 0; }
int vitaAutoBtDisable() { return 0; }
int vitaAutoBtStart() { radio.info.claimed = 1; return 0; }
int vitaAutoBtStop() { radio.info.claimed = 0; return 0; }
int vitaAutoBtGetInfo(VitaAutoBtInfo* out) { *out = radio.info; return 0; }
int vitaAutoBtReadEvents(VitaAutoBtEvent*, uint32_t) { return 0; }
int vitaAutoBtGetOriginalName(char*, uint32_t) { return 0; }
int vitaAutoBtConnectState(uint32_t, uint32_t)
{
    if (radio.claimOnQuery)
        radio.info.claimed = 1;
    return radio.state;
}
int vitaAutoBtConnect(uint32_t a, uint32_t b)
{
    assert(a == phone[0] && b == phone[1] && !radio.info.peerValid);
    ++radio.calls;
    return radio.connectResult;
}
int vitaAutoBtDisconnect(uint32_t a, uint32_t b)
{
    assert(a == phone[0] && b == phone[1] && !radio.info.claimed);
    ++radio.drops;
    return radio.disconnectResult;
}
int vitaAutoBtWrite(const void*, uint32_t size) { return size; }
int vitaAutoBtReadWaitTimed(void* out, uint32_t size, uint32_t)
{
    const auto n = radio.rx.size();
    assert(n <= size);
    std::memcpy(out, radio.rx.data(), n);
    radio.rx.clear();
    return n;
}

int main()
{
    earlyLink(5);
    earlyLink(6);
    earlyLink(6, 0, -1);
    earlyLink(-1, alreadyConnected);
    {
        Session s(phone, false);
        radio.connectResult = alreadyConnected;
        s.poll(0);
        s.poll(2000);
        assert(!radio.drops && radio.calls == 1);
    }
    {
        radio = Radio{};
        radio.connectResult = alreadyConnected;
        BtStack stack;
        stack.setReconnect(phone); // Other users of BtStack keep the original behavior.
        const bool started = stack.enable("test", "test", "", 0);
        assert(started);
        VitaAutoBtInfo info{};
        stack.poll(info);
        radio.ms = 2000;
        stack.poll(info);
        stack.disable("test");
        assert(!radio.drops && radio.calls == 1);
    }
    {
        Session s;
        s.poll(0);
        radio.claimOnQuery = true; // Another owner arrives during the state query.
        s.poll(2000);
        assert(radio.info.claimed && !radio.drops);
    }
    {
        Session s;
        s.poll(0);
        radio.state = 2; // Connecting, even if Connect reports already connected.
        radio.connectResult = alreadyConnected;
        s.poll(2000);
        assert(!radio.drops);
    }
    {
        Session s;
        s.poll(0);
        s.link(); // The real callback wins during the grace period.
        s.poll(1900);
        s.poll(2100);
        assert(!radio.drops && !radio.calls);
    }
    {
        Session s;
        radio.state = 1;
        for (int ms : {0, 2000, 19999, 20000, 40000, 60000})
            s.poll(ms);
        assert(!radio.drops && radio.calls == 3);
    }
    {
        Session s(none);
        s.poll(0);
        s.poll(2000);
        assert(!radio.drops && !radio.calls);
    }

    // Only an acknowledged handoff to the same saved Android peer can release audio.
    for (int result : {0, -1}) {
        Session s;
        s.handOff();
        radio.disconnectResult = result;
        s.checkRelease(1);
    }
    { Session s(none); s.handOff(); s.checkRelease(0); }
    { Session s; s.handOff(false); s.checkRelease(0); }
    {
        const uint32_t other[] = {phone[0] + 1, phone[1]};
        Session s;
        s.handOff(true, other);
        radio.info.peerMac0 = phone[0]; // The cached peer must also match.
        s.checkRelease(0);
    }
    { Session s; s.handOff(); ++radio.info.peerMac1; s.checkRelease(0); }
    { Session s; s.handOff(); radio.info.claimed = 1; s.checkRelease(0); }
    { Session s; s.handOff(); radio.info.iap2Milestones = VITA_AUTO_IAP2_SERVICE; s.checkRelease(0); }
    { Session s; s.handOff(); radio.state = 2; s.checkRelease(0); }
    std::puts("Bluetooth reconnect and audio handoff passed");
}
