# Beginner's guide: Android Auto and CarPlay on a PS Vita

Every step, from a hacked Vita to Android Auto or CarPlay on its screen. Do the parts in
order and do not skip the "You should see" checks: they tell you which step went wrong.

Set everything up at home or parked, never while driving.

## What you need

- **A hacked PS Vita on firmware 3.65.** Look in Settings > System > System Information
  for the firmware. If the Settings app has a **HENkaku Settings** entry, the Vita is
  hacked. If not, follow [vita.hacks.guide](https://vita.hacks.guide) first and come back.
- **VitaShell**, the file manager on the Vita. That same guide installs it.
- **A phone.** Either an Android phone with Android Auto, which is built into Android 10 and
  newer, or an iPhone. An iPhone needs extra files this project cannot give you, so read
  [method D](#method-d-iphone) before you start.
- **A computer** and the USB cable that connects the Vita to it.

## Choose how to connect

| Method | Phone | How it connects | Each time you use it | Status |
| --- | --- | --- | --- | --- |
| [A](#method-a-phone-hotspot) | Android | Wireless, over the phone's hotspot | Start two things on the phone | Works in testing |
| [B](#method-b-wireless-without-a-hotspot) | Android | Wireless, **no hotspot needed** | Open the app | Works in testing; experimental |
| [C](#method-c-usb-cable) | Android | USB, with a powered cable | Plug in, open the app | Works |
| [D](#method-d-iphone) | iPhone | Wireless, **no hotspot needed** | Open the app | Works in testing; needs your own files |

- **Android:** start with A. It needs no plugin and has the fewest things that can go wrong.
  Go straight to B if you do not want to use your phone's hotspot. C works with Google,
  Samsung, Motorola, OnePlus and Xiaomi phones.
- **iPhone:** D is the only one that works.

B, C and D need the plugin (step 4).

## Step 1: Download

1. On the computer, open the
   [latest release](https://github.com/Gavwalsh15/Vita_Auto/releases/latest).
2. Under **Assets**, download the file ending in **`-quiet.zip`**.
3. Unzip it. You need two files from it:
   - `vita_auto.vpk`: the app
   - `vita_auto_usb.skprx`: the plugin

Leave the third one, `vita_auto_usb_client.suprx`, where it is. The app already contains
it.

## Step 2: Copy the files to the Vita

1. Connect the Vita to the computer with its USB cable.
2. On the Vita, open **VitaShell** and press **SELECT**.
   - **It says a USB connection is open:** the memory card shows up on the computer like
     a USB stick.
   - **It shows an address starting with `ftp://`:** press **Circle**, press **START** to
     open VitaShell's settings, change **SELECT button** to **USB**, go back and press
     **SELECT** again.
3. On the computer, open that drive, then its `data` folder, and copy both files into it.
4. Eject the drive on the computer, then press **Circle** on the Vita.

**You should see** both files in VitaShell under `ux0:` > `data`.

## Step 3: Install the app

1. Open the Vita's **Settings** > **HENkaku Settings** and turn on **Enable Unsafe
   Homebrew**. The app will not work without it.
2. In VitaShell, go to `ux0:` > `data`, highlight `vita_auto.vpk` and press **Cross**.
3. Confirm the install, and confirm again when it warns about extended permissions.

**You should see** a Vita Auto bubble on the home screen.

Only doing method A? Skip to [method A](#method-a-phone-hotspot).

## Step 4: Install the plugin (methods B, C and D)

The plugin has to be in the right folder **and** on a list the Vita reads when it starts.

**Copy it into place**

1. In VitaShell, go to `ux0:` > `data` and highlight `vita_auto_usb.skprx`.
2. Press **Triangle** and choose **Copy**.
3. Press **Circle** until you see the list of drives, then open `ur0:` > `tai`.
4. Press **Triangle** and choose **Paste**.

**Find the right list**

The list is a file called `config.txt`. Look for it in `ux0:` > `tai` first. If it is there,
use that one, because the Vita then ignores the other. If it is not, use the one in
`ur0:` > `tai`.

**Back it up:** highlight `config.txt`, press **Triangle**, choose **Copy**, then paste it
into `ux0:` > `data`.

**Add the plugin to the list**

1. Highlight `config.txt` and press **Cross** to open it.
2. Move to the line that says `*KERNEL`.
3. Press **Triangle** and choose **Insert empty line**.
4. Move to the new empty line, press **Cross** and type exactly:

   ```text
   ur0:tai/vita_auto_usb.skprx
   ```

5. Press **Circle** to leave the file, and **Cross** when it asks to save.

It should now look like this. Your other lines will differ; leave them alone.

```text
*KERNEL
ur0:tai/vita_auto_usb.skprx
```

**Restart the Vita:** hold the power button and choose **Power Off**, then turn it on. If
you have to run h-encore after every restart, run it again now.

**You should see** `SQUARE: CHANGE` beside **MODE** when you open Vita Auto. If it is
missing, the plugin did not load: check the spelling of the line, that it is under
`*KERNEL`, and that you edited the right `config.txt`.

> **Vita will not start properly?** Turn it off, then hold **L** while turning it on. That
> skips all plugins, so you can open VitaShell and take the line out again.

## Method A: Phone hotspot

**Once, on the phone: turn on Android Auto's developer menu**

1. Open the phone's **Settings**, search for **Android Auto** and open it.
2. Scroll to the bottom and tap **Version**. More version details appear.
3. Tap those details 10 times, then tap **OK** when it asks about development settings.

**Once: connect the Vita to the phone's hotspot**

1. On the phone, open the hotspot settings. Set the band to **2.4 GHz** (some phones call
   it **Extend compatibility**) and the security to **WPA2**. The Vita cannot see 5 GHz.
2. Turn the hotspot on.
3. On the Vita, open **Settings** > **Network** > **Wi-Fi Settings**, choose the phone's
   hotspot and enter its password.

**Every time**

1. Phone: turn on the hotspot.
2. Phone: open Android Auto's settings, tap the **three dots** at the top right and choose
   **Start head unit server**. A notification shows it is running.
3. Vita: check it is on the hotspot, then open **Vita Auto**.
4. Unlock the phone and accept anything it asks.

**You should see** WAITING FOR PHONE, then CONNECTING, then Android Auto.

## Method B: Wireless without a hotspot

Experimental. Your phone's hotspot stays **off** and you do not need the developer menu. The
phone finds the Vita over Bluetooth, like it would a car, then moves to Wi-Fi by itself.

**Once: pair them**

1. On the phone, open the Bluetooth settings and leave that screen open.
2. On the Vita, open **Settings** > **Devices** > **Bluetooth Devices** and choose the phone.
3. Accept the code on both.
4. If the phone's Android Auto settings have a **Wireless Android Auto** switch, turn it on.

Now choose where you are using it.

**In the car: the Vita makes its own Wi-Fi**

1. Phone: turn the hotspot **off**, or the Vita may join it.
2. Vita: in **Settings** > **Network** > **Wi-Fi Settings**, turn Wi-Fi **on** but do **not**
   join a network.
3. Open **Vita Auto** and unlock the phone. Give it a minute. The phone gets the network name
   and password over Bluetooth, so there is nothing to type.
4. If nothing happens, tap **Vita Auto** in the phone's Bluetooth list.

**At home: both use your router**

1. Vita: join your home Wi-Fi in **Settings**. It must be a 2.4 GHz network.
2. Open **Vita Auto** once, then close it. This creates its settings file.
3. In VitaShell, open `ux0:` > `data` > `vita_auto` > `vita_auto_settings.txt`. Put your Wi-Fi
   password straight after `wifi_password=`, press **Circle**, then **Cross** to save. The
   Vita cannot read the password back, so the app has to be told.
4. Open **Vita Auto** and unlock the phone.

**You should see** messages starting with BLUETOOTH, then CONNECTING, then Android Auto.

**When you finish,** press **START + SELECT**, wait for DISCONNECTED, then press **Circle**.
Starting another app while the Vita's own network is up can crash the Vita.

More detail: [wireless.md](wireless.md).

## Method C: USB cable

The Vita cannot power a phone, so the phone and the Vita both need 5 V from a charger. A
plain cable between them does not work.

**What to get:** an adapter with **two USB-A sockets joined together and a lead for a
charger**, where the charger feeds **both** sockets.

```text
                 USB charger (5 V, 2 A or more)
                        |
          +-------------+-------------+
          |                           |
  Vita <- Vita's own cable      phone's own cable -> Phone
          |                           |
          +------- data lines --------+
```

Many "OTG Y-cables" send the charger's power only to the phone. Android Auto works with
those, but the Vita's battery keeps draining. See
[Keep the Vita charged](#keep-the-vita-charged).

**Every time**

1. Plug the charger lead in.
2. Plug in the Vita, then open **Vita Auto**.
3. Unlock the phone and plug it in.
4. Accept anything the phone asks.

Before you unplug or press HOME, press **START + SELECT** and wait for DISCONNECTED.

## Method D: iPhone

CarPlay works over wireless only. It does not use a cable or the iPhone's hotspot.

**Check these first.** Without both, CarPlay will not start, and this project cannot supply
them or help you get them:

- **Two identity files,** `identity.pk8` and `certificate.p7b`. The iPhone uses them to check
  that it is talking to a CarPlay accessory.
- **A Bluetooth patch that lets the Vita pair with an iPhone.** A normal Vita refuses.

**Once: copy your identity files**

1. Connect the Vita to the computer with VitaShell, as in step 2.
2. Open the drive's `data` folder, then `vita_auto`. If there is no `vita_auto` folder, open
   the app once first.
3. Make a folder called `carplay` in it and copy both files in.

**You should see** both files in VitaShell under `ux0:` > `data` > `vita_auto` > `carplay`.
Keep them private and never attach them to a bug report.

**Once: pair the iPhone**

1. iPhone: open **Settings** > **Bluetooth** and leave that screen open.
2. Vita: open **Settings** > **Devices** > **Bluetooth Devices** and choose the iPhone.
3. Accept the code on both.

**Every time**

1. iPhone: turn **Personal Hotspot** off. Leave Bluetooth and Wi-Fi on.
2. Vita: in the car, turn Wi-Fi on but do not join a network. At home, join your router and
   set `wifi_password=`. Both work as in [method B](#method-b-wireless-without-a-hotspot).
3. Open **Vita Auto**. **MODE** must be **AUTO** or **WI-FI**, not **USB**.
4. Unlock the iPhone and accept anything it asks. If nothing happens after a minute, tap
   **Vita Auto** in its Bluetooth list.

**You should see** CARPLAY: WAITING FOR YOUR IPHONE, then the CarPlay home screen.

**When you finish,** press **START + SELECT** and wait for DISCONNECTED, as in method B.

Picture, touch and sound work in testing. The microphone has not been tried on a Vita yet, so
do not count on Siri or calls. More detail: [carplay.md](carplay.md).

## Keep the Vita charged

- **Methods A, B and D:** use the Vita's normal charger. The port is free.
- **Method C:** the cable must bring 5 V to the Vita as well as to the phone.

Vita Auto does not control charging. Test the cable without the app or the phone:

1. In the Vita's **Settings** > **System**, turn on **USB Power Supply**.
2. Restart the Vita and do **not** open Vita Auto. Version 0.2.2 leaves USB charging off
   after it closes, which would spoil the test.
3. Plug in the charger, the cable and the Vita. Leave the phone out.
4. Look at the battery symbol at the top right.

If it is not charging but the same charger works plugged straight into the Vita, the cable
is the problem. Use a different cable, or method A or B.

## Sound and buttons

Sound comes out of the Vita. For the car's speakers, run a 3.5 mm cable from the Vita's
headphone socket to the car's AUX socket. If the phone is already connected to the car,
press **Triangle** on the waiting screen to set **MUSIC + NAV** to **PHONE**. On an iPhone
that moves all sound to the phone, not only music and directions.

| Button | What it does |
| --- | --- |
| Touch screen | Tap and swipe as usual |
| Cross / Circle | Select / back |
| Square | Voice assistant (Android Auto only) |
| Triangle | Play or pause |
| L / R | Previous / next track |
| D-pad, sticks | Move around the screen |
| START + SELECT | Disconnect |

## If something goes wrong

| You see | Try this |
| --- | --- |
| The app closes or will not install | Turn on **Enable Unsafe Homebrew** (step 3), then install it again. |
| No `SQUARE: CHANGE` beside MODE | The plugin is not loaded. Go through step 4 again and restart. |
| JOIN YOUR PHONE'S HOTSPOT IN VITA SETTINGS | The Vita is not on Wi-Fi. Join the hotspot, then press **Cross**. |
| Stuck on WAITING FOR PHONE, method A | Start the head unit server again. It stops when the phone restarts. |
| The Vita cannot find the hotspot | Set the hotspot to 2.4 GHz and WPA2. |
| Stuck on WAITING FOR PHONE, method C | Unlock the phone, check the charger is on, and try a cable you know carries data. |
| UNPLUG AND REPLUG YOUR PHONE | Do exactly that, then press **Cross**. |
| JOIN WI-FI ON THE VITA, method B | Turn on Wi-Fi on the Vita, then close and open the app. |
| PHONE CANNOT FIND THE WI-FI, method B | The Vita is on the phone's own hotspot. Disconnect the Vita from it and try again. |
| THE VITA'S WI-FI HOTSPOT WOULD NOT START | Restart the Vita. |
| The Vita will not pair with the iPhone | It needs the Bluetooth patch from [method D](#method-d-iphone). |
| CarPlay never appears | Check both identity files are in the `carplay` folder with those exact names. |
| COULD NOT START CARPLAY | Check the Vita's Wi-Fi is on, then press **Cross**. |
| RESTART REQUIRED | Restart the Vita. |

## Updating

Do steps 1 to 4 again with the new files. Install the app over the old one, replace the old
plugin in `ur0:tai`, and restart. The line in `config.txt` stays as it is. The app and the
plugin must come from the same release.

## Ask for help

[Open an issue](https://github.com/Gavwalsh15/Vita_Auto/issues/new/choose) with:

- your Vita model (1000 or 2000) and firmware
- your phone and its Android or iOS version
- which method (A, B, C or D) and which step you got stuck on
- the exact words or error number on the screen
- the log file, `ux0:data/vita_auto/vita_auto.log`
