#include "app/settings.h"
#include "app/config.h"
#include "logger/vita_log.h"

#include <psp2/io/stat.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace app {
namespace {

// One row per setting: how it is read, how it is written, and what the file says about it.
struct Entry {
    const char* key;
    const char* help;
    void (*load)(Settings&, const char* value);
    void (*store)(const Settings&, char* out, size_t size);
};

void copyText(char* dest, size_t size, const char* value)
{
    std::snprintf(dest, size, "%s", value);
}

const char* onOff(bool on) { return on ? "on" : "off"; }

const Entry ENTRIES[] = {
    {"bt_recover_early", "on or off (retry a saved Bluetooth link that predates the app)",
     [](Settings& s, const char* v) { s.wireless.recoverEarlyLink = std::strcmp(v, "on") == 0; },
     [](const Settings& s, char* o, size_t n) { copyText(o, n, onOff(s.wireless.recoverEarlyLink)); }},
    {"audio", "vita or phone (music and navigation, Android Auto and CarPlay)",
     [](Settings& s, const char* v) { s.audioOnVita = std::strcmp(v, "phone") != 0; },
     [](const Settings& s, char* o, size_t n) { copyText(o, n, s.audioOnVita ? "vita" : "phone"); }},
    {"bt_release_audio", "on or off (disconnect Bluetooth after Android Auto video on the Vita hotspot with phone audio)",
     [](Settings& s, const char* v) { s.releasePhoneAudio = std::strcmp(v, "on") == 0; },
     [](const Settings& s, char* o, size_t n) { copyText(o, n, onOff(s.releasePhoneAudio)); }},
    {"connection", "auto, usb or wifi",
     [](Settings& s, const char* v) {
         s.connection = std::strcmp(v, "usb") == 0 ? ConnectionMode::Usb
             : std::strcmp(v, "wifi") == 0 ? ConnectionMode::Wireless
             : ConnectionMode::Auto;
     },
     [](const Settings& s, char* o, size_t n) { copyText(o, n, connectionModeName(s.connection)); }},
    {"host", "phone IP for the Headunit Server when it is not the hotspot gateway",
     [](Settings& s, const char* v) { copyText(s.host, sizeof(s.host), v); },
     [](const Settings& s, char* o, size_t n) { copyText(o, n, s.host); }},
    {"carplay_buffered", "on or off (experiment: Apple Music sends music ahead, so Wi-Fi gaps are not heard)",
     [](Settings& s, const char* v) { s.carplayBuffered = std::strcmp(v, "on") == 0; },
     [](const Settings& s, char* o, size_t n) { copyText(o, n, onOff(s.carplayBuffered)); }},
    {"night_mode", "auto, day or night (dark maps and screens; auto follows night_hours)",
     [](Settings& s, const char* v) {
         s.night.mode = std::strcmp(v, "day") == 0 ? common::NightMode::Day
             : std::strcmp(v, "night") == 0 ? common::NightMode::Night
             : common::NightMode::Auto;
     },
     [](const Settings& s, char* o, size_t n) { copyText(o, n, common::nightModeName(s.night.mode)); }},
    {"night_hours", "when auto is night on the Vita's clock, e.g. 19-7 for 19:00 to 07:00",
     [](Settings& s, const char* v) {
         int from = 0, to = 0;
         if (std::sscanf(v, "%d-%d", &from, &to) == 2 && from >= 0 && from < 24 && to >= 0 && to < 24) {
             s.night.fromHour = static_cast<uint8_t>(from);
             s.night.toHour = static_cast<uint8_t>(to);
         }
     },
     [](const Settings& s, char* o, size_t n) {
         std::snprintf(o, n, "%u-%u", static_cast<unsigned>(s.night.fromHour), static_cast<unsigned>(s.night.toHour));
     }},
    {"duck_volume", "0-100: music volume in percent while a navigation prompt plays (100: no ducking)",
     [](Settings& s, const char* v) {
         const int percent = std::atoi(v);
         if (percent >= 0 && percent <= 100)
             s.duckPercent = static_cast<uint8_t>(percent);
     },
     [](const Settings& s, char* o, size_t n) { std::snprintf(o, n, "%u", static_cast<unsigned>(s.duckPercent)); }},
    {"bluetooth_name", "name shown to phones and of the network the Vita hosts, empty keeps the Vita name",
     [](Settings& s, const char* v) { copyText(s.wireless.bluetoothName, sizeof(s.wireless.bluetoothName), v); },
     [](const Settings& s, char* o, size_t n) { copyText(o, n, s.wireless.bluetoothName); }},
    {"wifi_password", "password of the Wi-Fi network the Vita is on (sent to the phone)",
     [](Settings& s, const char* v) { copyText(s.wireless.wifiPassword, sizeof(s.wireless.wifiPassword), v); },
     [](const Settings& s, char* o, size_t n) { copyText(o, n, s.wireless.wifiPassword); }},
    {"wifi_ap_password", "password of the network the Vita hosts when it is on none: empty for open, else 8-63 characters",
     [](Settings& s, const char* v) { copyText(s.wireless.wifiApPassword, sizeof(s.wireless.wifiApPassword), v); },
     [](const Settings& s, char* o, size_t n) { copyText(o, n, s.wireless.wifiApPassword); }},
    {"last_phone", "set by the app: the phone Bluetooth calls when the app opens (empty: none)",
     [](Settings& s, const char* v) {
         unsigned mac0 = 0, mac1 = 0;
         if (std::sscanf(v, "%8x:%8x", &mac0, &mac1) == 2) {
             s.wireless.lastPhone[0] = mac0;
             s.wireless.lastPhone[1] = mac1;
         }
     },
     [](const Settings& s, char* o, size_t n) {
         if ((s.wireless.lastPhone[0] | s.wireless.lastPhone[1]) == 0)
             copyText(o, n, "");
         else
             std::snprintf(o, n, "%08x:%08x", static_cast<unsigned>(s.wireless.lastPhone[0]),
                           static_cast<unsigned>(s.wireless.lastPhone[1]));
     }},
    {"original_device_name", "set by the app, do not edit",
     [](Settings& s, const char* v) { copyText(s.wireless.recoverDeviceName, sizeof(s.wireless.recoverDeviceName), v); },
     [](const Settings& s, char* o, size_t n) { copyText(o, n, s.wireless.recoverDeviceName); }},
};

void applyValue(Settings& settings, const char* key, const char* value)
{
    for (const Entry& entry : ENTRIES) {
        if (std::strcmp(key, entry.key) == 0) {
            entry.load(settings, value);
            return;
        }
    }
}

bool loadSettingsFile(Settings& settings)
{
    FILE* file = std::fopen(config::SETTINGS_PATH, "r");
    if (file == nullptr)
        return false;
    char line[96];
    while (std::fgets(line, sizeof(line), file) != nullptr) {
        line[std::strcspn(line, "\r\n")] = '\0';
        char* equals = std::strchr(line, '=');
        if (equals == nullptr)
            continue;
        *equals = '\0';
        applyValue(settings, line, equals + 1);
    }
    std::fclose(file);
    return true;
}

} // namespace

Settings loadSettings()
{
    Settings settings;
    if (!loadSettingsFile(settings))
        saveSettings(settings); // Missing or unreadable: write the defaults.
    return settings;
}

bool saveSettings(const Settings& settings)
{
    sceIoMkdir("ux0:data", 0777);
    sceIoMkdir(config::DATA_DIR, 0777);
    FILE* file = std::fopen(config::SETTINGS_PATH, "w");
    if (file == nullptr) {
        vitaLog("settings: could not open settings file");
        return false;
    }
    // Every option is always written, so the file shows what can be changed.
    // Lines without '=' are comments and are ignored when loading.
    bool written = std::fprintf(file, "Vita Auto settings. Edit and save, then reopen the app.\n") >= 0;
    for (const Entry& entry : ENTRIES)
        written = written && std::fprintf(file, "%s: %s\n", entry.key, entry.help) >= 0;
    for (const Entry& entry : ENTRIES) {
        char value[96];
        entry.store(settings, value, sizeof(value));
        written = written && std::fprintf(file, "%s=%s\n", entry.key, value) >= 0;
    }
    const bool closed = std::fclose(file) == 0;
    if (!written || !closed)
        vitaLog("settings: could not save settings file");
    return written && closed;
}

} // namespace app
