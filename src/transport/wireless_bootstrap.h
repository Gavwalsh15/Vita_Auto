#pragma once

#include "transport/bt_bootstrap.h"
#include "transport/phone_network.h"
#include "transport/tcp_transport.h"
#include "transport/wireless_config.h"

class WirelessBootstrap {
public:
    enum class Result { Waiting, Connected, Iphone, Stopped, Failed };

    WirelessBootstrap(const WirelessConfig& config, bool enabled)
        : config_(config), enabled_(enabled), listener_("", LISTEN_PORT) {}
    ~WirelessBootstrap() { end(); }

    bool enabled() const { return enabled_; }

    bool begin(bool (*cancelled)());
    Result poll(bool (*cancelled)());

    Transport& transport() { return listener_; }
    void handOff();
    void releasePhoneAudio();
    void handOffToCarplay();
    void end();

    app::AppError lastAppError() const { return listener_.lastAppError(); }
    int lastError() const { return listener_.lastError(); }

private:
    static constexpr uint16_t LISTEN_PORT = 5288;

    WirelessConfig config_;
    bool enabled_;
    TcpTransport listener_;
    BtBootstrap bt_;
    PhoneNetwork network_;
    bool apUp_ = false;
};
