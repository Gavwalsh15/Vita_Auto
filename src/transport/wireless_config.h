#pragma once

#include <cstdint>
#include <cstdio>

inline void formatMac(char* out, const uint8_t mac[6], bool upper)
{
    std::snprintf(out, 18, upper ? "%02X:%02X:%02X:%02X:%02X:%02X" : "%02x:%02x:%02x:%02x:%02x:%02x",
                  mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
}

struct WifiNetInfo {
    char ip[16] = {};
    char ssid[33] = {};
    char bssid[18] = {};

    void setBssid(const uint8_t* mac) { formatMac(bssid, mac, false); }
};

struct WirelessConfig {
    bool recoverEarlyLink = false;
    char bluetoothName[32] = "Vita Auto";
    char recoverDeviceName[64] = {};
    char wifiPassword[64] = {};
    char wifiApPassword[64] = "vitaauto";
    uint32_t lastPhone[2] = {}; // SceBt address words of the phone to call at launch; zero: none
};
