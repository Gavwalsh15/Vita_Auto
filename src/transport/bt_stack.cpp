#include "transport/bt_stack.h"

#include <psp2/kernel/threadmgr.h>

#include "transport/wireless_status.h"

#include "logger/vita_log.h"
#include "transport/plugin_watch.h"
#include "vita_auto_usb.h"

namespace {

constexpr const char* CLIENT_BRIDGE_PATH = "app0:vita_auto_usb_client.suprx";
constexpr uint32_t RECONNECT_TRIES = 3;
constexpr uint64_t RECONNECT_INTERVAL_US = 20000000;
constexpr uint64_t LINK_GRACE_US = 2000000;
constexpr unsigned ALREADY_CONNECTED = 0x802f020au; // SCE_BT_ERROR_CONNECT_START_CONNECTED

bool phoneConnected(int state)
{
    // SceBt reports 6 on a connected POCO F9 Ultra and 5 on other phones.
    return state == 5 || state == 6;
}

// Names for the event ids seen so far; the rest are logged as "?". These come
// from what the logs showed, not from documentation, so treat them as hints.
const char* eventName(uint8_t id)
{
    switch (id) {
    case 0x01: return "inquiry result";
    case 0x02: return "inquiry stopped";
    case 0x04: return "pairing code";
    case 0x05: return "connected";
    case 0x06: return "disconnected";
    case 0x07: return "link activity";
    case 0x08: return "incoming class";
    case 0x09: return "device name";
    case 0x15: return "stack state";
    case 0x1c: return "audio config";
    default: return "?";
    }
}

} // namespace

bool BtStack::enable(const char* tag, const char* name, const char* recoverOriginal, uint32_t options)
{
    wireless_status::publishName(wireless_status::NameState::Unknown, "");
    tag_ = tag;
    summaryLogged_ = false;
    nameChanged_ = false;
    nameNoted_ = false;
    mismatched_ = false;
    const int loadResult = vitaAutoUsbClientLoad(CLIENT_BRIDGE_PATH);
    if (loadResult < 0) {
        vitaLog("%s: client bridge unavailable (0x%08x)", tag, static_cast<unsigned>(loadResult));
        return false;
    }
    plugin_watch::start();
    // The name must be handed over before Enable: the plugin renames the Vita
    // while it sets Bluetooth up.
    const int nameResult = vitaAutoBtConfigureName(name != nullptr ? name : "",
                                                   recoverOriginal != nullptr ? recoverOriginal : "");
    if (nameResult < 0)
        vitaLog("%s: could not set the Bluetooth name (0x%08x)", tag, static_cast<unsigned>(nameResult));
    const int optionsResult = vitaAutoBtSetOptions(options);
    if (optionsResult < 0)
        vitaLog("%s: could not set Bluetooth options (0x%08x)", tag, static_cast<unsigned>(optionsResult));
    const int result = vitaAutoBtEnable();
    if (result < 0) {
        vitaLog("%s: Bluetooth enable failed 0x%08x", tag, static_cast<unsigned>(result));
        return false;
    }
    enabled_ = true;
    return true;
}

void BtStack::disable(const char* tag)
{
    release();
    if (!enabled_)
        return;
    const int result = vitaAutoBtDisable();
    enabled_ = false;
    if (result < 0)
        vitaLog("%s: Bluetooth disable refused (0x%08x)", tag, static_cast<unsigned>(result));
    else
        vitaLog("%s: Bluetooth disabled", tag);
    // Disable puts the Vita's name back, so the saved copy is no longer needed.
    if (nameChanged_) {
        wireless_status::publishName(wireless_status::NameState::Restored, "");
        nameChanged_ = false;
    }
}

void BtStack::setReconnect(const uint32_t phone[2], bool recoverEarlyLink)
{
    reconnect_[0] = phone[0];
    reconnect_[1] = phone[1];
    reconnectTries_ = 0;
    nextReconnectUs_ = 0;
    earlyLink_ = recoverEarlyLink ? EarlyLink::Check : EarlyLink::Off;
}

void BtStack::rememberPeer()
{
    if ((peer_[0] | peer_[1]) != 0)
        wireless_status::publishPhone(peer_[0], peer_[1]);
}

// The phone can select the Vita as its Bluetooth speaker even in Phone
// mode. Disconnect only the saved peer that completed the bootstrap.
void BtStack::releasePhoneAudio()
{
    const auto a = reconnect_[0], b = reconnect_[1];
    VitaAutoBtInfo fresh{};
    if (!enabled_ || claimed_ || !(a | b) || peer_[0] != a || peer_[1] != b ||
        !readInfo(fresh) || fresh.state != VITA_AUTO_BT_LINKED || fresh.claimed ||
        !fresh.peerValid || fresh.peerMac0 != a || fresh.peerMac1 != b ||
        (fresh.iap2Milestones & VITA_AUTO_IAP2_SERVICE) != 0) {
        vitaLog("phone-audio: no matching saved Android peer, keeping Bluetooth");
        return;
    }
    const int state = vitaAutoBtConnectState(a, b);
    if (!phoneConnected(state)) {
        vitaLog("phone-audio: skip Bluetooth release, state=%d", state);
        return;
    }
    // This drops the complete link, so do it only after a verified handoff.
    // Leave the plugin, Wi-Fi listener, AP and session lifecycle alone.
    const int result = vitaAutoBtDisconnect(a, b);
    vitaLog("phone-audio: saved phone Bluetooth release requested, state=%d result=0x%08x",
            state, static_cast<unsigned>(result));
}

void BtStack::reconnect()
{
    if ((reconnect_[0] | reconnect_[1]) == 0 || reconnectTries_ >= RECONNECT_TRIES)
        return;
    const uint64_t nowUs = sceKernelGetSystemTimeWide();
    if (nowUs < nextReconnectUs_)
        return;

    // Bluetooth can reconnect before the plugin registers its callback.
    // Wait for a late peer event before renewing a link to the saved phone.
    const auto a = reconnect_[0], b = reconnect_[1];
    const int state = earlyLink_ == EarlyLink::Off ? 0 : vitaAutoBtConnectState(a, b);
    const int result = phoneConnected(state) ? static_cast<int>(ALREADY_CONNECTED)
                                            : vitaAutoBtConnect(a, b);
    if (earlyLink_ != EarlyLink::Off && state != 2 &&
        static_cast<unsigned>(result) == ALREADY_CONNECTED) {
        nextReconnectUs_ = nowUs + LINK_GRACE_US;
        if (earlyLink_ == EarlyLink::Check) {
            earlyLink_ = EarlyLink::Waiting;
            vitaLog("%s: saved phone already connected, waiting for link event", tag_);
            return;
        }

        // Check for a racing callback or another owner after the SceBt calls.
        // Only one reset per attempt, even if Disconnect fails.
        earlyLink_ = EarlyLink::Off;
        VitaAutoBtInfo fresh{};
        if (claimed_ || !readInfo(fresh) || fresh.state != VITA_AUTO_BT_READY ||
            fresh.peerValid || fresh.claimed)
            return;
        const int drop = vitaAutoBtDisconnect(a, b);
        vitaLog("%s: renewing early Bluetooth link (result 0x%08x)", tag_,
                static_cast<unsigned>(drop));
        return;
    }

    earlyLink_ = EarlyLink::Off;
    ++reconnectTries_;
    nextReconnectUs_ = nowUs + RECONNECT_INTERVAL_US;
    vitaLog("%s: calling the last phone (try %u of %u, result 0x%08x)", tag_,
            static_cast<unsigned>(reconnectTries_), static_cast<unsigned>(RECONNECT_TRIES),
            static_cast<unsigned>(result));
}

void BtStack::detach()
{
    release();
    enabled_ = false;
    nameChanged_ = false;
}

int BtStack::claim()
{
    const int result = vitaAutoBtStart();
    if (result >= 0)
        claimed_ = true;
    return result;
}

void BtStack::release()
{
    if (claimed_) {
        vitaAutoBtStop();
        claimed_ = false;
    }
}

BtStack::Status BtStack::poll(VitaAutoBtInfo& info)
{
    logEvents();
    if (!readInfo(info)) {
        if (!mismatched_)
            return Status::Starting;
        release();
        wireless_status::publish(wireless_status::Progress::Failed, -3);
        return Status::Failed;
    }
    if (info.state == VITA_AUTO_BT_FAILED) {
        vitaLog("%s: Bluetooth failed stage=%d result=0x%08x", tag_, info.failureStage,
                static_cast<unsigned>(info.failureResult));
        if (info.failureStage == VITA_AUTO_BT_FAILURE_CALLBACK &&
            static_cast<unsigned>(info.failureResult) == 0x802f0c02u)
            vitaLog("%s: SceBt has no free callback slot (earlier runs of an older plugin leaked "
                    "them); restart the Vita to clear it", tag_);
        release();
        wireless_status::publish(wireless_status::Progress::Failed, info.failureStage);
        return Status::Failed;
    }
    if (info.state != VITA_AUTO_BT_READY && info.state != VITA_AUTO_BT_LINKED)
        return Status::Starting;
    if (!summaryLogged_) {
        summaryLogged_ = true;
        vitaLog("%s: stack up. SDP record %s, service search patch %s (result %d), RFCOMM credit "
                "patch %s (result %d), hooks %s (result %d), iAP2 client %s (result %d)",
                tag_, info.patchVerified ? "verified" : "NOT verified",
                info.searchPatched ? "applied" : "NOT applied", info.searchResult,
                info.rfcommPatched ? "applied" : "NOT applied", info.rfcommResult,
                info.rfcommHooked ? "in" : "NOT in", info.rfcommHookResult,
                info.iap2Installed ? "running" : "not running", info.iap2InstallResult);
    }
    noteName(info);
    if (info.peerValid) {
        peer_[0] = info.peerMac0;
        peer_[1] = info.peerMac1;
        reconnectTries_ = RECONNECT_TRIES;
    } else if (info.state == VITA_AUTO_BT_READY && !info.claimed && !claimed_) {
        reconnect();
    }
    return Status::Ready;
}

void BtStack::noteName(const VitaAutoBtInfo& info)
{
    if (nameNoted_)
        return;
    nameNoted_ = true;
    if (info.nameChanged) {
        char original[64] = {};
        if (vitaAutoBtGetOriginalName(original, sizeof(original)) > 0) {
            wireless_status::publishName(wireless_status::NameState::Changed, original);
            nameChanged_ = true;
        }
        vitaLog("%s: Bluetooth name changed (the Vita's own name is saved in settings)", tag_);
    } else {
        vitaLog("%s: Bluetooth name not changed (0x%08x)", tag_, static_cast<unsigned>(info.nameResult));
    }
}

bool BtStack::readInfo(VitaAutoBtInfo& info)
{
    info = VitaAutoBtInfo{};
    if (vitaAutoBtGetInfo(&info) < 0)
        return false;
    if (info.layoutSize != sizeof(info)) {
        if (!mismatched_)
            vitaLog("bt: the kernel plugin is not the build this app was made with (it reports layout %u, "
                    "the app expects %u); install all three files from dist/ and reboot the Vita",
                    static_cast<unsigned>(info.layoutSize), static_cast<unsigned>(sizeof(info)));
        mismatched_ = true;
        return false;
    }
    return true;
}

void BtStack::logEvents()
{
    VitaAutoBtEvent events[8];
    for (;;) {
        const int count = vitaAutoBtReadEvents(events, 8);
        if (count <= 0)
            return;
        for (int i = 0; i < count; i++) {
            const uint8_t* d = events[i].data;
            if (VITA_AUTO_VERBOSE_LOGGING)
                vitaLog("bt-event: t=%u id=0x%02x (%s) raw=%02x%02x%02x%02x %02x%02x%02x%02x "
                        "%02x%02x%02x%02x %02x%02x%02x%02x",
                        static_cast<unsigned>(events[i].timeMs), d[0], eventName(d[0]),
                        d[0], d[1], d[2], d[3], d[4], d[5], d[6], d[7],
                        d[8], d[9], d[10], d[11], d[12], d[13], d[14], d[15]);
        }
    }
}
