#pragma once

#include <cstdint>

#include "common/night_mode.h"
#include "carplay/iap2_endpoint.h"

namespace carplay::core { class Authenticator; }

namespace carplay {

struct SessionConfig {
    Handoff handoff;
    char statePath[160] = {};
    bool bufferedMusic = false;
    bool audioOnVita = true;
    common::NightConfig night;
    uint8_t duckPercent = 25;
};

class Session {
public:
    Session(const SessionConfig& config, core::Authenticator& authenticator);
    ~Session();
    Session(const Session&) = delete;
    Session& operator=(const Session&) = delete;

    // Loads or creates the pairing identity (its public key goes into the
    // handoff, so call this before sending one) and opens the listeners.
    bool begin();
    void end();
    const char* publicKeyHex() const;
    const char* pairingId() const;
    // The Vita's real Bluetooth address (most significant byte first), which /info
    // lists in bluetoothIDs and the tunnel's identification names. Until it is set
    // the AirPlay device id stands in.
    void setBluetoothAddress(const uint8_t address[6]);

    void service(uint32_t waitUs);

    bool phoneConnected() const;
    // The phone asked for the Bluetooth link to be dropped and the second iAP2
    // exchange (inside the AirPlay session) is authenticated, so nothing needs the
    // Bluetooth link any more.
    bool bluetoothNoLongerNeeded() const;

    struct Impl; // public only so the implementation file's helpers can name it

private:
    Impl* impl_;
};

} // namespace carplay
