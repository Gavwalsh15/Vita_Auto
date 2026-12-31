#pragma once

#include <cstdint>

struct VitaAutoBtInfo; // vita_auto_usb.h

class BtStack {
public:

    bool enable(const char* tag, const char* name, const char* recoverOriginal, uint32_t options);
    void disable(const char* tag);

    void detach();
    void setReconnect(const uint32_t phone[2], bool recoverEarlyLink = false);
    void rememberPeer();
    void releasePhoneAudio();
    bool enabled() const { return enabled_; }

    enum class Status { Starting, Ready, Failed };
    Status poll(VitaAutoBtInfo& info);

    int claim();
    void release();
    bool claimed() const { return claimed_; }

private:
    void noteName(const VitaAutoBtInfo& info);
    bool readInfo(VitaAutoBtInfo& info);
    void logEvents();
    void reconnect();

    uint32_t reconnect_[2] = {};
    uint32_t reconnectTries_ = 0;
    uint64_t nextReconnectUs_ = 0;
    enum class EarlyLink { Off, Check, Waiting };
    EarlyLink earlyLink_ = EarlyLink::Off;
    uint32_t peer_[2] = {};

    const char* tag_ = "bt";
    bool summaryLogged_ = false;
    bool enabled_ = false;
    bool claimed_ = false;
    bool nameChanged_ = false;
    bool nameNoted_ = false;
    bool mismatched_ = false;
};
