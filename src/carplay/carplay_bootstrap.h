#pragma once

#include <cstddef>

#include "app/app_errors.h"
#include "common/night_mode.h"
#include "transport/wireless_config.h"

namespace carplay {

struct Config {
    WirelessConfig wireless;
    bool bufferedMusic = false;
    common::NightConfig night;
    uint8_t duckPercent = 25;
    bool audioOnVita = true;
    bool returnWhenIdle = false;

    char dataDirectory[96] = "ux0:data/vita_auto/carplay";
};

app::AppError run(const Config& config, bool (*cancelled)());

} // namespace carplay
