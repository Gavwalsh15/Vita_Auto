# Architecture

## Purpose and scope

How the code fits together, for contributors. To use the app, start at
[setup.md](setup.md).

Vita Auto runs one protocol at a time: Android Auto (USB or wireless) or wireless Apple
CarPlay. The phone that links decides which.

## System overview

### Files on the Vita

```mermaid
flowchart LR
    subgraph Vita[PS Vita]
        App[vita_auto.vpk<br/>screens, settings, session]
        Bridge[vita_auto_usb_client.suprx<br/>user-mode bridge]
        Plugin[vita_auto_usb.skprx<br/>USB host, Bluetooth, Wi-Fi network]
        App --> Bridge --> Plugin
    end
    Plugin <-->|USB accessory mode| Android[Android phone]
    Plugin <-->|Bluetooth| Android
    Plugin <-->|Bluetooth| iPhone
    App <-->|Wi-Fi| Android
    App <-->|Wi-Fi| iPhone
```

- **App:** owns the session, both protocols, video, audio and input.
- **Bridge:** imports the plugin's syscalls and exports functions the app can call
  (`vitaAutoUsbStart`, `vitaAutoUsbWrite`, ...). Loaded from `app0:`.
- **Plugin:** owns USB host mode, Android Open Accessory setup, the USB data pipes, the
  Bluetooth stack and the Vita's own Wi-Fi network.

### Parts of the app

```mermaid
flowchart TB
    DS[direct_session<br/>runs one session] --> AA[android_auto<br/>framing, TLS, channels]
    DS --> CP[carplay<br/>iAP2, AirPlay]
    AA --> Auto[auto_transport<br/>first to connect wins]
    Auto --> USB[usb_transport]
    Auto --> TCP[tcp_transport]
    Auto --> WB[wireless_bootstrap]
    WB --> BT[bt_stack]
    WB --> PN[phone_network, wifi_ap]
    CP --> BT
    CP --> PN
    USB --> Bridge[Bridge and plugin]
    BT --> Bridge
    PN --> Bridge
    AA --> Media[Shared video, audio, input]
    CP --> Media
```

`direct_session.cpp` starts with Android Auto's transports. If an iPhone links over
Bluetooth, it runs `carplay::run()` instead ([carplay.md](carplay.md)).

### Source layout

| Folder | Responsibility |
| --- | --- |
| `src/app` | Lifecycle, connection screens, retry/exit policy (`recovery.h`), settings |
| `src/android_auto` | Android Auto framing, service discovery, TLS, channels |
| `src/carplay` | Wireless CarPlay: iAP2 endpoint, AirPlay control, session, Bonjour ([carplay.md](carplay.md)) |
| `src/audio` | PCM/AAC playback and microphone capture |
| `src/inputs` | Vita buttons, touch, input event queue |
| `src/video` | H.264 parsing/decoding, frame ordering, presentation |
| `src/transport` | `Transport` interface: USB, Wi-Fi (TCP), Auto (waits on all); also the Bluetooth stack (`bt_stack`), Android Auto's Bluetooth bootstrap, the Wi-Fi AP and the shared wireless settings (`wireless_config.h`) |
| `src/logger`, `src/common` | Logging, shared utilities |
| `kernel` | Kernel plugin (`.inc` files share one translation unit), user-mode bridge, exports, loader |

### Shared by Android Auto and CarPlay

| Piece | Where |
| --- | --- |
| Video: H.264 queue, decoder, presentation (`video::pipeline::Frame` is the protocol-neutral input) | `src/video` |
| Audio: one `audio::Stream` per incoming stream (PCM either byte order, or AAC-LC) into a playback port | `src/audio/audio_stream.*`, `audio_output.*`, `aac_decoder.*` |
| Touch, buttons, input queue and latency mark | `src/inputs`, `src/video/input_mark.h` |
| Decoder-failure and start-timeout checks | `src/app/session_watch.h` |
| Bluetooth bring-up, status and failure checks, name handling, stream claim, event log | `src/transport/bt_stack.*` |
| Wireless settings (Bluetooth name, Wi-Fi network, access point) | `src/transport/wireless_config.h` |
| The network the phone is sent to: the Vita's own Wi-Fi or its access point | `src/transport/phone_network.*`, `wifi_ap.*`, `kernel/vita_auto_ap.inc` |
| Listening TCP and bound UDP sockets | `src/transport/net_socket.*` |
| Status and connection screens | `src/video/status_screen.*`, `src/app/connection_screen.*` |

### Threads

| Task | Files | Owns |
| --- | --- | --- |
| Main thread | `main.cpp`, `app/application.cpp` | Lifecycle, screens, retry/exit, final video presentation |
| Session thread | `app/direct_session.cpp`, `android_auto/aa_direct*.cpp`, `transport/*`; for CarPlay `carplay/*` | Transport, AA framing, TLS, channels, audio outputs, microphone coordination; CarPlay's Bluetooth, AirPlay sockets and projection |
| Input producer | `inputs/*` | Buttons, sticks, touch; only enqueues events |
| Microphone worker | `audio/microphone_input.cpp` | Capture into a frame queue |
| Video decoder worker | `video/video_pipeline.cpp` | Ordered compressed queue, H.264 decoder, latest frame |
| Audio playback | `audio/audio_output.cpp` | One playback port per `audio::Stream` |
| Kernel callbacks | `kernel/vita_auto_usb_bulk.inc`, `vita_auto_usb_session.inc` | Attach/detach, transfer completion, pipe state |
| Kernel syscalls | `kernel/vita_auto_usb_syscalls.inc`, `kernel/client/` | Start/stop/read/write/wake entry points |

### USB data path

```mermaid
flowchart LR
    Phone[Android phone] <--> Pipes[Kernel USB pipes]
    Pipes <--> Ring[Kernel DMA/ring buffers]
    Ring <--> Bridge[vita_auto_usb_client.suprx]
    Bridge <--> Transport[UsbTransport]
    Transport <--> Session[DirectSession / aa_direct]
    Session --> Video[Video pipeline] --> Display[Main display presenter]
    Session --> Audio[Audio output]
    Inputs[Input producer] --> Session
    Mic[Microphone worker] --> Session
```

USB reads complete in kernel callbacks into ring storage and wake the app, which reads them
through `UsbTransport`. The input and microphone threads only queue events; the session
decides when to send them, so channel order stays controlled.

## Interfaces and dependencies

| Interface | Used for |
| --- | --- |
| TCP 5277 | The Vita calls Headunit Server on the phone |
| TCP 5288 | The phone calls the Vita after the Bluetooth handshake |
| TCP 7000 | The iPhone calls the AirPlay receiver |
| UDP 67 | DHCP server on the Vita's own network |
| Bluetooth RFCOMM | Android Auto's wireless setup, and iAP2 for CarPlay |

Mbed TLS and libvita2d are submodules under `third_party/`.
`cmake/ApplyMbedTlsPatch.cmake` applies `patches/mbedtls-x509-legacy-timezone.patch`, so the
head-unit certificate's old timezone suffix loads without changing its bytes.

## Lifecycle

### Startup

1. `main.cpp` resets the log and calls the app runner.
2. `application.cpp` locks HOME and automatic USB (`usb_shell_lock.cpp`), then starts input
   and display.
3. `direct_session.cpp` starts the session. `usb_transport.cpp` loads the bridge, and the
   plugin negotiates accessory mode and the Android Auto version.
4. `aa_direct.cpp` starts TLS and service setup. Video, audio, microphone and input begin
   when the phone opens their channels.

Wi-Fi has no kernel step, so `android_auto::DirectSession::start()` sends the version request
itself.

### Disconnect and recovery

1. Stop accepting input, then stop the threads that produce it.
2. Close the USB session and wait for its callbacks to finish.
3. Hand back the display before GXM and libvita2d are freed.
4. Decide what happens next. `recovery.h` picks automatic retry, manual retry or restart, and
   `application.cpp` applies it.

On a user disconnect the session thread calls `vitaAutoUsbDrainReads()` and keeps answering
pings while it reads the remaining packets. Then it sends the shutdown request. The first
error is kept until reset, and a clean-up failure never replaces it.

If the phone is unplugged while it is still connecting, `UsbTransport::pollOpen` starts the
host again and waits for it.

## The Vita's own network

`kernel/vita_auto_ap.inc` sends the Marvell commands `UAP_SYS_CONFIG` and `UAP_BSS_START`
through SceWlanBt's own command path. It waits up to 60 seconds for a driver command it can
see, then gives a fresh driver 10 seconds to settle.

SceWlanBt (NID `0x94fa8830`) needs two fixes before it can send in this mode:

- The output callback at `0x7348` frees every frame unless a station is connected, so the
  plugin wakes the transmit worker itself.
- The transmit worker at `0x235c` marks each frame as station traffic (`bss_type` 0), so hooks
  on the SDIO writes set it to 1 on data frames.

The network runs on channel 6. Its BSSID is the Wi-Fi MAC with the locally administered bit
set. The bridge gives `wlan0` the address 192.168.77.1, and `src/transport/wifi_ap.cpp` is a
small DHCP server that hands out .10 to .13.

## Build and release

`VITA_AUTO_VERBOSE_LOGGING` adds startup and runtime logs and the raw Bluetooth, AirPlay and
mDNS dumps. `VITA_AUTO_PERFORMANCE` adds counters. Outcomes and errors are always logged.

GitHub Actions builds a **quiet** flavour (both off) and a **diagnostic** flavour (both on).
Tagged releases package both with checksums.

## Constraints

- The app, bridge and plugin must come from the same release.
- `.inc` files under `kernel/` are one translation unit.
- HOME stays locked until USB, input, video and display clean-up succeed, including between
  automatic retries. This follows VitaShell's `sceShellUtilLock`.
- If USB or display clean-up cannot finish, the app asks for a restart and refuses a new
  attempt, because it no longer knows who owns the state.
- The system crashes if any app starts or exits while the Vita's own network is up, so the app
  takes it down first.

## Current limitations

- A physical unplug can strand USB requests without callbacks. That needs a reboot.
- There is no automated test suite. Changes are checked on a Vita.
