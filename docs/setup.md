# Setup and Install

For wireless see [wireless.md](wireless.md), for CarPlay [carplay.md](carplay.md),
for the code [architecture.md](architecture.md).

## What you need

- A hacked Vita with taiHEN, and either an Android phone with Android Auto or, for
  CarPlay, an iPhone.
- A USB data cable and an OTG/power arrangement that makes the phone see a stable
  5 V host. The Vita has no powered USB-A host port, so use a powered OTG adapter
  or Y-cable. The supply feeds the phone and the Vita together, so use a 2 A or
  stronger one. The Vita does not normally charge in host mode; the plugin asks it
  to, and the log line `direct-usb: power ...` shows whether it is charging.

```mermaid
flowchart LR
    Vita[Vita\nVita Auto + USB plugin] <-->|USB data| Adapter[Powered OTG adapter or Y-cable]
    Adapter <-->|USB data| Phone[Android phone]
    Power[External 5 V USB power] -->|5 V| Adapter
```

## Install

The release zip holds three files; do not rename them.

| File | Install manually? | Purpose |
| --- | --- | --- |
| `vita_auto.vpk` | Yes | The app (also bundles the bridge as `app0:vita_auto_usb_client.suprx`) |
| `vita_auto_usb.skprx` | Yes | Kernel plugin loaded by taiHEN |
| `vita_auto_usb_client.suprx` | No | User-mode bridge, loaded from inside the VPK |

1. Install `vita_auto.vpk`. It is an unsafe app: turn on **Enable Unsafe Homebrew**
   in Settings > HENkaku Settings first.
2. Copy `vita_auto_usb.skprx` to `ur0:tai/` and add it under `*KERNEL` in
   `ur0:tai/config.txt`:

   ```text
   *KERNEL
   ur0:tai/vita_auto_usb.skprx
   ```

3. Reboot, open Vita Auto, connect the phone through the powered OTG setup, unlock
   it and accept any Android Auto prompts.

## Controls

The connection screen shows the state (Waiting for phone, Connecting, ...) and two
settings as rows of choices with the active one in brackets: **Mode** (Auto, USB,
Wi-Fi, CarPlay) and **Music + Nav** (Vita, Phone; Android Auto only). The button for
changing each is shown beside it.

- **Cross** retries; on **Disconnected** it reconnects.
- **Circle** exits from a connection/error screen or **Disconnected**.
- **Start + Select** disconnects, including while streaming or waiting.
- **Square** cycles the connection: Auto (USB, Wi-Fi or Bluetooth, first to appear),
  USB only, Wi-Fi only (Headunit Server and Bluetooth).
- **Triangle** toggles **Music + Nav: Vita / Phone** on any connection screen. While
  waiting or connecting it reconnects with the new choice; on a retry screen it pauses
  automatic retries (press **Cross** to connect). The phone only reads it when it
  connects, so on the streaming screen disconnect first (Triangle is play/pause there).
  **Phone** leaves music and navigation to Android's own routing; system sounds and
  the microphone stay on the Vita.

In a session (the same for Android Auto and CarPlay):

- **Cross** selects, **Circle** goes back, **Square** is the voice assistant (Android
  Auto), **Triangle** play/pause, **L** / **R** previous/next track.
- **D-pad left/right** and the **left stick** turn the rotary knob one item at a
  time (held: repeats). **D-pad up/down** and the **right stick** move the focus.
- Each stick and the D-pad give one direction at a time: a diagonal is the axis
  pushed further, a second D-pad direction is ignored while the first is held, and
  the bounce of a released stick does not count as a step the other way. Whatever is
  held when the session starts is ignored until it is let go.

HOME is blocked while the app owns USB, including between retries: press
**Start + Select** and wait for **Disconnected** first. If cleanup fails the app
shows **Restart required** and keeps HOME locked.

## Settings

`ux0:data/vita_auto/vita_auto_settings.txt` holds every option, written by the app
with a description of each at the top (lines without `=` are comments):

```
audio=vita              vita | phone
bt_recover_early=off    on = retry a saved Bluetooth link that predates the app
bt_release_audio=off    on = release Bluetooth after video on the Vita hotspot (audio=phone)
connection=auto         auto | usb | wifi
host=                   Headunit Server address (wireless.md)
bluetooth_name=Vita Auto  also the name of the network the Vita hosts
wifi_password=          network the phone is told to join (wireless.md)
wifi_ap_password=vitaauto  network the Vita hosts when it is on none (wireless.md)
carplay_buffered=off    on = Apple Music sends music ahead over TCP, so short Wi-Fi gaps
                        are not heard
night_mode=auto         auto | day | night: dark maps and screens, CarPlay and Android Auto
night_hours=19-7        when auto counts as night, on the Vita's clock
duck_volume=25          music volume in percent while a navigation prompt plays (100: off)
last_phone=             managed by the app: the phone Bluetooth calls at launch (empty: none)
original_device_name=   managed by the app; leave it alone
```

## Logs, errors, troubleshooting

The log is `ux0:data/vita_auto/vita_auto.log`. The error screen shows a numeric code
and label; include both in bug reports. Use the quiet release normally and the
diagnostic release when you need extra USB, protocol, audio, video or reconnect logs
(it also writes the raw Bluetooth event, AirPlay and mDNS dumps; the quiet one keeps
only outcomes and errors).

`bt: the kernel plugin is not the build this app was made with` means the app and
`vita_auto_usb.skprx` come from different builds: install all three files together
and reboot the Vita.

If the app stays on the waiting screen (Android Auto): check `vita_auto_usb.skprx` is under
`*KERNEL` and the Vita was rebooted, the cable carries data, the adapter supplies
5 V to the phone side, and the phone is unlocked. After a cleanup/restart error,
reboot the Vita and check the log if it repeats.
