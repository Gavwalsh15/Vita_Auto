# Apple CarPlay

## Purpose and scope

Wireless CarPlay on the Vita. There is no USB mode and no CarPlay switch: in the Auto and
Wi-Fi modes the Vita asks every phone that links over Bluetooth what it offers. An iPhone
gets CarPlay and any other phone gets Android Auto. When the iPhone leaves, the app waits
for any phone again.

## What you need

- **An accessory identity.** The iPhone checks an Apple MFi certificate. **This project
  ships no identity, does not generate or extract one, and does not help obtain one.** Put
  your own files in `ux0:data/vita_auto/carplay/`:

  | File | Contents |
  | --- | --- |
  | `identity.pk8` | Private key: PKCS#8 DER, P-256 |
  | `certificate.p7b` | Its certificate, sent as stored |

- **A paired iPhone.** The Vita refuses to pair unsupported device types, so this needs a
  Bluetooth patch that allows them. Vita Auto does not include one.
- **A network.** With the Vita off Wi-Fi it makes
  [its own](wireless.md#the-vitas-own-network). On a router, set `wifi_password=`.

Pairing is remembered in `pairing.bin` in the same folder. Delete it to forget every phone.

## How it works

1. **Bluetooth.** The plugin searches each phone that links for the iAP2 service, and only
   dials a phone that has it. The Android Auto wait then hands the open link to CarPlay.
2. **Identification.** The phone sends `0x1D00`. The Vita answers as a wireless CarPlay
   accessory and runs the MFi exchange (`0xAA00` to `0xAA05`) with your identity.
3. **Wi-Fi handoff.** The phone asks for the Wi-Fi details (`0x5702`) and is told which
   network to join (`0x5703`) and where the receiver listens (`0x4300`, `0x4301`).
4. **AirPlay.** The phone connects to port 7000. The Vita pairs (SRP, then Ed25519 and
   X25519), answers `/info` and `/auth-setup`, and opens the screen, audio, timing, event
   and iAP2 streams.
5. **Projection.** Video and audio use the same code as Android Auto. Touch and buttons go
   back as HID reports. Stream 130 carries a second iAP2 exchange.

Once the phone sends `disableBluetooth` and that second exchange is authenticated, the app
drops the Bluetooth link two seconds later.

With `audio=phone` the Vita offers no audio, so the iPhone plays everything itself.

### Where the code is

`src/carplay/core` is the protocol: state machines with no I/O. `src/carplay` around it owns
the sockets, Bluetooth, video and audio.

| Piece | Where |
| --- | --- |
| iAP2 link, messages and authentication | `core/iap2_*`, `core/auth.h` |
| AirPlay pairing, requests, encryption and media | `core/pairing`, `srp`, `rtsp`, `bplist`, `crypto`, `media`, `screen`, `audio`, `timing`, `events` |
| Identification, handoff, second iAP2 exchange | `iap2_endpoint.cpp` |
| Identity files | `mfi_authenticator.cpp` |
| AirPlay requests and stream setup | `airplay_control.cpp` |
| Sockets and session | `carplay_session.cpp`, `carplay_media.cpp`, `carplay_input.cpp` |
| Buffered music | `buffered_music.cpp` |
| Bonjour | `bonjour.cpp` |
| Order of events: Bluetooth, network, session | `carplay_bootstrap.cpp` |
| Bluetooth service search and data link | `kernel/vita_auto_bt_client.inc` |

## Verify

Connect the paired iPhone and read the [log](setup.md#logs-and-troubleshooting). A working
run shows these in order; the first one missing is where it stopped.

1. `identity loaded`
2. `access point up`, or `on Wi-Fi '...'; the phone joins that`
3. `AirPlay receiver listening`
4. `stack up. ... iAP2 client running`, then `link steps 0x...`, ending with `pipe`
5. `phone message 0x...`
6. `the phone accepted the authentication`
7. `wireless handoff sent`
8. `phone connected to the AirPlay control port`, then `phone paired`
9. `first video frame`, then a summary every 10 seconds

`no accessory identity` means the two files are missing. `DM (refused)` means the phone
rejected the Bluetooth data link. The names after `link steps` are the `VITA_AUTO_IAP2_*`
bits in `kernel/include/vita_auto_usb.h`.

## Current limitations

- Picture, touch, sound, pairing and a clean exit are tested on a Vita. The microphone,
  buffered music, night mode and quieter music during prompts are built but not yet tried.
- On a router the phone is not told the Wi-Fi channel.

## References

The protocol core is ported from DiPlay (GPL-3.0); each file names the part it came from.
