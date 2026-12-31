# Vita Auto

A head unit for a PlayStation Vita: Android Auto over USB or wireless, and wireless
Apple CarPlay.

[![ko-fi](https://ko-fi.com/img/githubbutton_sm.svg)](https://ko-fi.com/H7G22878U4)

## Purpose and scope

Vita Auto is experimental homebrew for people with a hacked Vita who want to use it as a
car screen. The phone runs Android Auto or CarPlay; the Vita shows the picture, plays the
sound and sends back touch, buttons and microphone.

It does not hack the Vita, and it does not supply the accessory identity CarPlay needs.

## Quick start

New to this? Follow the [beginner's guide](docs/beginner-guide.md), one step at a time.

1. Turn on **Enable Unsafe Homebrew** in HENkaku Settings and install `vita_auto.vpk`.
2. Copy `vita_auto_usb.skprx` to `ur0:tai/` and add it under `*KERNEL` in
   `ur0:tai/config.txt`.
3. Reboot, open Vita Auto and connect the phone.

A wired phone needs a powered adapter: see [setup](docs/setup.md#what-you-need).

## System overview

```mermaid
flowchart LR
    Android[Android phone] -->|USB, or Bluetooth then Wi-Fi| Vita[PS Vita running Vita Auto]
    iPhone -->|Bluetooth, then Wi-Fi| Vita
    Vita -->|Picture and sound| Driver([Car owner])
    Driver -->|Touch and buttons| Vita
```

| File | What it is |
| --- | --- |
| `vita_auto.vpk` | The app |
| `vita_auto_usb.skprx` | Kernel plugin: USB host mode, Bluetooth and the Vita's own Wi-Fi network |
| `vita_auto_usb_client.suprx` | Bridge between the two; the app already contains it |

## Documentation

| Page | For |
| --- | --- |
| [Beginner's guide](docs/beginner-guide.md) | Android Auto and CarPlay from start to finish, step by step |
| [Setup](docs/setup.md) | Hardware, install, controls, settings, logs, troubleshooting |
| [Wireless Android Auto](docs/wireless.md) | Headunit Server, Bluetooth, the Vita's own network |
| [Apple CarPlay](docs/carplay.md) | What you must supply, how it works, how to test it |
| [Architecture](docs/architecture.md) | How the code fits together, for contributors |

## Build, run and verify

You need [VitaSDK](https://vitasdk.org) with `VITASDK` set, CMake and Git.

```bash
git clone --recurse-submodules https://github.com/Gavwalsh15/Vita_Auto.git
cd Vita_Auto
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_TOOLCHAIN_FILE=$VITASDK/share/vita.toolchain.cmake
cmake --build build --parallel
```

In an existing checkout, run `git submodule update --init --recursive` first. The three
files are written to `dist/`. Install them together and reboot the Vita.

For the diagnostic build, add `-DVITA_AUTO_VERBOSE_LOGGING=ON -DVITA_AUTO_PERFORMANCE=ON`.
The Bluetooth reconnect code has PC tests: run `sh tests/bluetooth/run.sh` with a C++17
compiler. Check everything else on a Vita and read the
[log](docs/setup.md#logs-and-troubleshooting).

## Constraints

- The app, plugin and bridge must come from the same release.
- The Bluetooth and access point code is written for firmware 3.65.
- The Vita's Wi-Fi is 2.4 GHz only.
- CarPlay is wireless only and needs identity files you supply.

## Current limitations

| Feature | Status |
| --- | --- |
| Android Auto over USB | Works; the plugin accepts Google, Samsung, Motorola, OnePlus and Xiaomi phones |
| Android Auto through Headunit Server | Works in testing |
| Android Auto over Bluetooth, and the Vita's own network | Works in testing; experimental |
| Early Bluetooth reconnect and releasing phone audio | Off by default; an early version worked on one phone |
| CarPlay picture, touch and sound | Works in testing |
| CarPlay microphone and buffered music | Built, not yet tried on a Vita |
| Night mode and quieter music during navigation prompts | Built, not yet tried on a Vita |
| Charging the Vita while wired | Depends on the adapter; Vita Auto does not control charging |

## Roadmap

Stability updates.
[Open a feature request](https://github.com/Gavwalsh15/Vita_Auto/issues/new/choose) or add
your use case to an existing one.

## License

Copyright (C) 2026 Gavin Walsh.

Vita Auto project code is free software: you can redistribute it and/or modify it
under the terms of the GNU General Public License as published by the Free Software
Foundation, version 3. See [LICENSE](LICENSE).

Third-party dependencies under `third_party/` retain their own licenses. Release
artifacts are built from the tagged source tree, including the pinned submodules and
the checked-in Mbed TLS patch.
