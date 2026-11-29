#pragma once

// The plugin releases USB host mode, Bluetooth and the AP once these pings stop.
// Call once the client bridge has loaded: the ping goes through it.
namespace plugin_watch {

void start();

} // namespace plugin_watch
