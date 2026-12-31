# Beginner's guide: Android Auto on a PS Vita

Every step, from a hacked Vita to Android Auto on its screen. Do the parts in order and
do not skip the "You should see" checks: they tell you which step went wrong.

Set everything up at home or parked, never while driving.

## What you need

- **A hacked PS Vita on firmware 3.65.** Look in Settings > System > System Information
  for the firmware. If the Settings app has a **HENkaku Settings** entry, the Vita is
  hacked. If not, follow [vita.hacks.guide](https://vita.hacks.guide) first and come back.
- **VitaShell**, the file manager on the Vita. That same guide installs it.
- **An Android phone with Android Auto.** It is built into Android 10 and newer.
- **A computer** and the USB cable that connects the Vita to it.

An iPhone uses CarPlay instead, which needs extra files this project cannot give you: see
[carplay.md](carplay.md).

## Choose how to connect

| | A. Phone hotspot | B. Bluetooth | C. USB cable |
| --- | --- | --- | --- |
| Extra hardware | None | None | A powered cable (see part C) |
| Needs the plugin (step 4) | No | Yes | Yes |
| Each time you use it | Start two things on the phone | Open the app | Plug in, open the app |
| Phones | Any with Android Auto | Any with wireless Android Auto | Google, Samsung, Motorola, OnePlus, Xiaomi |
| Status | Works in testing | Works in testing; experimental | Works |

**Start with A.** It has the fewest things that can go wrong, and the Vita can stay on its
normal charger. Once it works, try B or C if you want to.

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

## Step 4: Install the plugin (methods B and C)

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

## Method B: Bluetooth

Experimental. The phone finds the Vita by itself, like it would a car.

**Once: pair them**

1. On the phone, open the Bluetooth settings and leave that screen open.
2. On the Vita, open **Settings** > **Devices** > **Bluetooth Devices** and choose the phone.
3. Accept the code on both.
4. If the phone's Android Auto settings have a **Wireless Android Auto** switch, turn it on.

**Every time, in the car**

1. Vita: turn Wi-Fi **on**, but do **not** join a network. The app makes its own network
   and gives the phone the password.
2. Open **Vita Auto** and unlock the phone. Give it a minute.
3. If nothing happens, tap **Vita Auto** in the phone's Bluetooth list.

**At home, on your own Wi-Fi:** the Vita uses the network it is already on, so it needs your
password. In VitaShell open `ux0:` > `data` > `vita_auto` > `vita_auto_settings.txt` and put
your Wi-Fi password after `wifi_password=`. That file appears after the app has been opened
once.

Always leave with **START + SELECT**, wait for DISCONNECTED, then press **Circle**.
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

## Keep the Vita charged

- **Methods A and B:** use the Vita's normal charger. The port is free.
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
press **Triangle** on the waiting screen to set **MUSIC + NAV** to **PHONE**.

| Button | In Android Auto |
| --- | --- |
| Touch screen | Tap and swipe as usual |
| Cross / Circle | Select / back |
| Square | Voice assistant |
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
| PHONE CANNOT FIND THE WI-FI, method B | The Vita is on the phone's own hotspot. Disconnect the Vita from it and try again. |
| THE VITA'S WI-FI HOTSPOT WOULD NOT START | Restart the Vita. |
| RESTART REQUIRED | Restart the Vita. |

## Updating

Do steps 1 to 4 again with the new files. Install the app over the old one, replace the old
plugin in `ur0:tai`, and restart. The line in `config.txt` stays as it is. The app and the
plugin must come from the same release.

## Ask for help

[Open an issue](https://github.com/Gavwalsh15/Vita_Auto/issues/new/choose) with:

- your Vita model (1000 or 2000) and firmware
- your phone and its Android version
- which method (A, B or C) and which step you got stuck on
- the exact words or error number on the screen
- the log file, `ux0:data/vita_auto/vita_auto.log`
