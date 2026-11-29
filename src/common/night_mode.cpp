#include "common/night_mode.h"

#include <psp2/rtc.h>

namespace common {

bool isNight(const NightConfig& config)
{
    if (config.mode != NightMode::Auto)
        return config.mode == NightMode::Night;
    if (config.fromHour == config.toHour)
        return false;
    SceDateTime now{};
    if (sceRtcGetCurrentClockLocalTime(&now) < 0)
        return false;
    const unsigned hour = now.hour;
    if (config.fromHour < config.toHour)
        return hour >= config.fromHour && hour < config.toHour;
    return hour >= config.fromHour || hour < config.toHour;
}

} // namespace common
