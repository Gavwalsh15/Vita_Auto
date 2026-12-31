#include "transport/wireless_bootstrap.h"

#include "logger/vita_log.h"

bool WirelessBootstrap::begin(bool (*cancelled)())
{
    apUp_ = false;
    // Bluetooth needs a listener to hand the phone, so both must start.
    if (!listener_.beginOpen(cancelled) ||
        !bt_.begin(config_.bluetoothName, config_.recoverDeviceName, config_.lastPhone,
                   config_.recoverEarlyLink)) {
        bt_.end();
        listener_.close();
        return false;
    }
    network_.begin(config_, "direct-auto");
    return true;
}

WirelessBootstrap::Result WirelessBootstrap::poll(bool (*cancelled)())
{
    network_.poll();
    if (network_.accessPointUp() != apUp_) {
        apUp_ = network_.accessPointUp();
        listener_.useOwnAccessPoint(apUp_);
    }

    PhoneNetwork::Info net;
    network_.current(net);
    const BtBootstrap::State bt = bt_.poll(net, LISTEN_PORT, net.password);
    if (bt == BtBootstrap::State::Failed) {
        vitaLog("direct-auto: Bluetooth stopped, continuing without it");
        end();
        return Result::Stopped;
    }
    if (bt == BtBootstrap::State::Iphone)
        return Result::Iphone;

    const OpenPoll poll = listener_.pollOpen(cancelled);
    if (poll == OpenPoll::Connected)
        return Result::Connected;
    return poll == OpenPoll::Failed ? Result::Failed : Result::Waiting;
}

void WirelessBootstrap::handOff()
{
    bt_.handOff();
}

void WirelessBootstrap::releasePhoneAudio()
{
    if (apUp_ && config_.wifiApPassword[0] != '\0')
        bt_.releasePhoneAudio();
}

void WirelessBootstrap::handOffToCarplay()
{
    bt_.detach();
    end();
}

void WirelessBootstrap::end()
{
    // Join the DHCP worker and close its socket before the last TCP
    // transport releases SceNet.
    network_.end();
    listener_.close();
    listener_.useOwnAccessPoint(false);
    apUp_ = false;
    bt_.end();
}
