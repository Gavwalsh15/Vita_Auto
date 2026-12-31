# Wireless Android Auto (beta)

## Purpose and scope

Android Auto over Wi-Fi instead of a cable. There are two ways to connect:

| | Headunit Server | Bluetooth |
| --- | --- | --- |
| Who starts it | The Vita calls the phone | The phone finds the Vita |
| Kernel plugin | Not needed | Needed |
| Wi-Fi network | The phone's hotspot, or any shared network | A router, a separate hotspot or the Vita's own network |
| On each trip | Start the server in Android Auto's developer menu | Open the app |

In Auto mode (the default) the app waits for USB and both of these at once, and the first
to connect wins. **Square** changes the mode. CarPlay has [its own page](carplay.md) but
uses the same Bluetooth code and [the Vita's own network](#the-vitas-own-network).

## Headunit Server

1. Phone, once: in Android Auto's settings tap **Version**, then tap the version details
   10 times to turn on the developer menu.
2. Phone: turn on the hotspot (2.4 GHz) and choose **Start head unit server** in the
   developer menu.
3. Vita: join the hotspot in Settings, then open Vita Auto.

The Vita calls the network's gateway on TCP port 5277. If the phone is not the gateway, set
`host=<phone IP>` in the [settings file](setup.md#settings).

## Bluetooth

1. Pair the phone once, from the Vita's Settings > Devices > Bluetooth Devices. Vita Auto
   does not answer pairing requests itself.
2. Choose the network:
   - **At home:** connect the Vita to your router and put its password after
     `wifi_password=` in the settings file, because the Vita cannot read it back.
   - **In a car:** leave the Vita's Wi-Fi on but not connected. It makes
     [its own network](#the-vitas-own-network).
3. Open Vita Auto. The phone connects over Bluetooth, is told which network to join, and
   starts Android Auto.

The Vita appears as **Vita Auto** in the phone's Bluetooth list. The app renames the Vita
while it runs and restores the name on exit, or on the next launch after a crash. Set
`bluetooth_name=` to change the name, or leave it empty to keep yours. If the Vita stays
"Vita Auto", rename it in Settings > System > Device Name.

The app remembers the last phone and calls it at launch: three tries, 20 seconds apart.

Bluetooth is only touched while the app is open, never at boot.

### Reconnecting a saved phone

If the phone connects before Vita Auto opens, the app can miss it and keep waiting. Set
`bt_recover_early=on` in the [settings file](setup.md#settings) for this. The app waits two
seconds for the phone to show up. If it does not, the app drops the old link once, waits two
seconds and calls the phone again. This also applies to an iPhone.

### Keeping music on a headset or car stereo

Some phones play their sound through the Vita even with **Music + Nav** set to Phone.
Turning off **Media audio** for the Vita on the phone can stop Android Auto from starting, so
leave it on. Connect the headset or stereo to the phone first, then set:

```text
audio=phone
bt_release_audio=on
```

Two seconds after the picture appears, the app drops the whole Bluetooth link between the
Vita and the phone. Android Auto continues over Wi-Fi, and Android picks where the sound
goes, which may be the phone's speaker. Leave this off if calls or Android Auto need the
Bluetooth link.

- It only works on [the Vita's own network](#the-vitas-own-network) with a password, and
  with a phone the app already remembered at launch.
- It is skipped on automatic retries.
- Let Android Auto join the network by itself. On the tested phone, choosing it by hand sent
  internet traffic to the Vita.

## The Vita's own network

When the app opens and the Vita is on no Wi-Fi network, it makes one, named after
`bluetooth_name`, with the password in `wifi_ap_password=` (`vitaauto` by default).

- Keep a password of 8 to 63 characters. Android Auto rejects an open network.
- Leave Wi-Fi **on** but not connected.
- **Do not leave the app while the network is up.** Firmware 3.65 crashes when any app
  starts or exits at that moment. Press **Start + Select** and wait for **Disconnected**
  first. The plugin takes the network down within a second if the app stops responding,
  but closing it from LiveArea inside that second can still crash the Vita.
- Do not join another Wi-Fi network while it is up. That is untested.

How it works inside is in [architecture.md](architecture.md#the-vitas-own-network).

## Constraints

- **The phone's own hotspot does not work with the Bluetooth way.** A phone cannot join
  its own hotspot, and the app says so (status -11). Status -10 means the phone's Wi-Fi is
  off.
- **Use a 2.4 GHz-only network name.** Android Auto ties the session to one radio, so it
  drops when the phone moves to the router's 5 GHz one.
- **The Vita's own network needs firmware 3.65** and Enable Unsafe Homebrew.

## Current limitations

- Expect more stutter than over USB.
- Some hotspots keep their clients apart, or use 10.x.x.x addresses, where the Headunit
  Server reportedly fails.
- `bt_recover_early` and `bt_release_audio` are new. An early version of both ran on a
  PCH-1101 with a POCO F9 Ultra (Android 16) that had used Android Auto on the Vita before.
  Calls, CarPlay and other phones are untested.
- Both ways are tested with few phones. Please
  [report](https://github.com/Gavwalsh15/Vita_Auto/issues/new/choose) what works.

## Reading the log

| Line | Meaning |
| --- | --- |
| `bt-bootstrap: ...` | Each message exchanged with the phone over Bluetooth |
| `bt-event: ... id=0x04` | The phone asks to pair again (diagnostic build) |
| `wifi-ap: failed: Wi-Fi driver idle` | The plugin saw no Wi-Fi activity for 60 seconds; check Wi-Fi is on |
| `wifi-ap: failed: not the firmware ...` | The firmware is not 3.65 |
| `wifi-ap: tx kicks N frames N stamped N` | How far outgoing data gets, every 10 seconds |
| `wifi-ap: stopped (...); BSS_STOP result 0` | A clean stop; `-2` means the next start cleans up first |

## References

- [WirelessAndroidAutoDongle](https://github.com/nisargjhaveri/WirelessAndroidAutoDongle):
  the Bluetooth messages, their fields and order were checked against it.
