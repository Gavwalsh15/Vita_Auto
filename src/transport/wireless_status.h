#pragma once

#include <cstddef>
#include <cstdint>

namespace wireless_status {

enum class Progress {
    Off,
    Waiting,        // Advertising
    NoWifi,         // Phone linked, but the Vita is not on Wi-Fi
    Sending,        // Waiting for the phone's reply
    NoChannel,      // Phone linked, but it has not opened channel
    SendFailed,     // The first Bluetooth send failed
    DetailsSent,
    WaitingForWifi, // Waiting for its TCP connection
    PhoneRejected,  // Phone reported a non-zero Wi-Fi status
    Failed
};

enum class NameState { Unknown, Changed, Restored };

Progress progress();
int failureStage();
NameState nameState(char* original, size_t size);
bool phone(uint32_t& mac0, uint32_t& mac1);

void publish(Progress progress, int failureStage = 0);
void publishName(NameState state, const char* original);
void publishPhone(uint32_t mac0, uint32_t mac1);

} // namespace wireless_status
