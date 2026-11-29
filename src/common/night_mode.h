#pragma once

#include <cstdint>

namespace common {

enum class NightMode { Auto, Day, Night };

struct NightConfig {
    NightMode mode = NightMode::Auto;
    uint8_t fromHour = 19;
    uint8_t toHour = 7;
};

bool isNight(const NightConfig& config);

inline const char* nightModeName(NightMode mode)
{
    switch (mode) {
    case NightMode::Day: return "day";
    case NightMode::Night: return "night";
    case NightMode::Auto: break;
    }
    return "auto";
}

} // namespace common
