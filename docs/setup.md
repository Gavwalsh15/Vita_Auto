# Setup

## Purpose and scope

Hardware, install, controls, settings and troubleshooting. For the same thing one step at a
time, see the [beginner's guide](beginner-guide.md). Wireless Android Auto and CarPlay have
their own pages: [wireless.md](wireless.md), [carplay.md](carplay.md).

## What you need

- A hacked Vita with taiHEN.
- An Android phone with Android Auto, or an iPhone.
- For a wired phone, a powered adapter. The Vita cannot power a phone, so a charger (2 A or
  more) has to feed 5 V into the connection.

```mermaid
flowchart LR
    Vita[Vita] <-->|USB data| Adapter[Powered adapter]
    Adapter <-->|USB data| Phone[Android phone]
    Power[USB charger] -->|5 V| Adapter
    Adapter -->|5 V| Phone
    Adapter -->|5 V, only if wired| Vita
```

**To charge the Vita too, the adapter must feed 5 V to the Vita's plug as well as the
phone's.** Many OTG Y-cables power only the phone's side, and then no software can charge the
Vita. An adapter that powers both is two USB-A sockets with their data lines joined and the
charger on both ([wiring](https://github.com/isage/vita-usb-ether#hardware)). The Vita's own
cable goes in one and the phone's in the other.

## Install

| File | Copy it yourself? | Purpose |
| --- | --- | --- |
| `vita_auto.vpk` | Yes | The app |
| `vita_auto_usb.skprx` | Yes | Kernel plugin, loaded by taiHEN |
| `vita_auto_usb_client.suprx` | No | Bridge between them; the app contains it |

1. Turn on **Enable Unsafe Homebrew** in Settings > HENkaku Settings, then install
   `vita_auto.vpk`.
2. Copy `vita_auto_usb.skprx` to `ur0:tai/` and add it to `ur0:tai/config.txt`. If
   `ux0:tai/config.txt` exists, the Vita uses that file instead.

   ```text
   *KERNEL
   ur0:tai/vita_auto_usb.skprx
   ```

3. Reboot, open Vita Auto, connect the phone, unlock it and accept its prompts.

Without the plugin only the [Headunit Server](wireless.md#headunit-server) works. When you
update, replace the app and the plugin together and reboot.

## Controls

On the connection screen:

| Button | Action |
| --- | --- |
| Cross | Retry or reconnect |
| Circle | Exit |
| Square | Change **Mode**: Auto (whichever connects first), USB or Wi-Fi |
| Triangle | Change **Music + Nav**: Vita or Phone |
| Start + Select | Disconnect; also works during a session |

**Music + Nav** set to Phone leaves music and navigation to the phone. With Android Auto,
system sounds and the microphone stay on the Vita; with CarPlay all sound stays on the phone.
The phone reads this only when it connects, so disconnect first to change it.

In a session:

| Button | Action |
| --- | --- |
| Touch screen | Touch |
| Cross / Circle | Select / back |
| Square | Voice assistant (Android Auto only) |
| Triangle | Play or pause |
| L / R | Previous / next track |
| D-pad left/right, left stick | Turn the rotary knob; hold to repeat |
| D-pad up/down, right stick | Move the focus |

Sticks and D-pad give one direction at a time. Anything held down when the session starts is
ignored until you let go.

HOME is blocked while the app uses USB, including between retries. Press **Start + Select**
and wait for **Disconnected** first.

## Settings

The app writes every option, with a description, to
`ux0:data/vita_auto/vita_auto_settings.txt`. Edit it while the app is closed.

| Option | Default | Values |
| --- | --- | --- |
| `audio` | `vita` | `vita` or `phone`: the Music + Nav choice |
| `bt_recover_early` | `off` | `on`: [reconnect a phone](wireless.md#reconnecting-a-saved-phone) that linked before the app opened |
| `bt_release_audio` | `off` | `on`, with `audio=phone`: [keep music on a headset or stereo](wireless.md#keeping-music-on-a-headset-or-car-stereo) |
| `connection` | `auto` | `auto`, `usb` or `wifi` |
| `host` | empty | Phone's address for [Headunit Server](wireless.md#headunit-server) |
| `bluetooth_name` | `Vita Auto` | Name the phone sees, and of the Vita's own network; empty keeps yours |
| `wifi_password` | empty | Password of the network the Vita is on |
| `wifi_ap_password` | `vitaauto` | Password of the Vita's own network, 8 to 63 characters |
| `carplay_buffered` | `off` | `on`: Apple Music sends music ahead, so short Wi-Fi gaps are not heard |
| `night_mode` | `auto` | `auto`, `day` or `night`: dark maps and screens |
| `night_hours` | `19-7` | When `auto` counts as night, on the Vita's clock |
| `duck_volume` | `25` | Music volume in percent during navigation prompts; `100` turns this off |
| `last_phone` | | Set by the app: the phone it calls at launch |
| `original_device_name` | | Set by the app; leave it alone |

## Logs and troubleshooting

The log is `ux0:data/vita_auto/vita_auto.log`. The release comes in two builds: **quiet** for
normal use, and **diagnostic** for bug reports, which logs much more. Include the error
number from the screen in a report.

| Problem | Check |
| --- | --- |
| Stays on **Waiting for phone** (wired) | The plugin is under `*KERNEL` and the Vita was rebooted; the cable carries data; the charger is on; the phone is unlocked |
| `the kernel plugin is not the build this app was made with` | The app and plugin are from different releases: install both again and reboot |
| **Restart required** | Clean-up failed and HOME stays locked: restart the Vita, and check the log if it happens again |
| The Vita does not charge while wired | See below |

**Does the adapter charge the Vita?** Restart the Vita and plug in only the charger, the
adapter and the Vita, without the phone or the app. If the battery symbol does not show
charging, use another adapter. When wireless, the port is free for the normal charger.

## Current limitations

See the [status table](../README.md#current-limitations).
