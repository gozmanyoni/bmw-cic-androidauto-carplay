# CarPlay and Android Auto for the BMW CIC

> **Free software, made by the community, for the community. You should never have to pay for it. If someone sold it to you,
> ask for your money back.**
> Get it free at https://github.com/gozmanyoni/bmw-cic-androidauto-carplay.

Apple CarPlay and Android Auto on the original screen of a BMW with the **CIC HIGH** head unit (Navigation Professional),
used with the iDrive controller and the car's own speakers. No extra screen or video box. They are two separate plugins,
[CarPlay](cpl/README.md) and [Android Auto](aa/README.md); you can install one or both.

This fork works mainly on CarPlay: a smoother full-screen picture, recovery when USB stops, and settings on the CIC's screen.

**Current CarPlay version: 2026.12.27.5** ([what changed](cpl/CHANGELOG.md)). It reconnects sooner after a USB hang and has a guard against restart loops. A test build with
the same USB code ran in one car for about a minute of pictures, with one USB hang: CarPlay was back by itself after 9.9 seconds. See [Tested on](#tested-on).

> [!CAUTION]
> **Unofficial software for a car's head unit, with no warranty and no guarantee of any kind.** It may not work, it may stop working, and it can
> leave you with a head unit that does not start properly. You install it **at your own risk**: nobody here is responsible for damage, repair
> costs, a lost warranty or anything else that follows. It has been tested in **one car**.
>
> **A restart loop is possible.** The CarPlay plugin is loaded each time the CIC starts. If it crashed the CIC's interface at that point, the CIC could
> restart over and over, or stay without a menu. CarPlay [switches itself off](cpl/README.md#the-loop-guard) after a few failed starts, but that has been tried only in an
> emulator and does not cover every case. We have not seen a loop in a car, but nobody can rule it out for yours. In the worst case the unit has to be repaired or reprogrammed.
>
> **Read [Before you install](#before-you-install) and the [FAQ](FAQ.md) first.** Set things up while parked, never while driving.

## Screenshots

Made in an **emulated CIC** on a computer, not photographed in a car. They show the plugin's own pages, not CarPlay itself.

| | |
|---|---|
| ![The CarPlay page with Open, Disconnect, Phones and Settings](cpl/docs/img/carplay.png) | ![The Settings page](cpl/docs/img/settings.png) |
| **CarPlay page.** The first button is Connect, and Open while an iPhone is connected. (The emulator has no iPhone: a test build was told that one is connected.) | **Settings** |
| ![The Picture page with Sharp, Balanced and Smooth](cpl/docs/img/picture.png) | ![The Advanced page](cpl/docs/img/advanced.png) |
| **Picture modes** | **Advanced settings** |
| ![The Phones page with three invented names](cpl/docs/img/phones.png) | ![The About page](cpl/docs/img/about.png) |
| **Phones** (invented names) | **About** |

## What it does

**CarPlay**

- By cable, or wireless with a [supported USB dongle](cpl/README.md#wireless).
- Music, calls and Siri through the car's audio; iDrive controller, steering-wheel keys and voice button.
- Sends the car's position to the iPhone, and can go dark with the car's lights or at night.
- Its pages follow the CIC's language: English, German, French, Italian, Spanish, Dutch, Portuguese, Polish, Russian.

**Android Auto:** by cable, with its own list of features and tested cars in [aa/README.md](aa/README.md).

Most of this comes from the [projects this is based on](#based-on).

### What this fork adds

- **Full-screen stretch.** A smaller, lighter picture fills the whole screen, using the CIC's own video and graphics chips.
- **Three picture modes** instead of a frame-rate number: Sharp, Balanced and Smooth.
- **Decoder work.** Faster preparation of each picture, and no more waiting for BMW's own video output, which takes only 25
  pictures a second (the latter on DSP image 2363004 only).
- **USB hang detection and recovery.** The CIC's USB can stop in the middle of a session. CarPlay notices, records what
  happened, switches the port off and on and connects again, at most 3 times in a row.
- **More settings on the CIC's screen**, kept in the car when you update. A change that needs a new session restarts CarPlay by itself.
- **A better Phones page:** an icon for each phone, and one press to switch to another.
- **Builds on macOS and Linux**, in Docker.

### Settings

- **Settings:** Picture, Auto-open, Dark mode, Advanced, About.
- **Advanced:** Driver's side, Send car position to iPhone, Disconnect delay, Show car warnings over CarPlay (off by
  default), Logging, Reconnect now.

The charging current for a wired iPhone is not in the menu. For troubleshooting it is `charge_ma` in `settings.txt`.
Details: [cpl/README.md](cpl/README.md).

## Picture modes

| Mode | Picture from the iPhone | At most, a second | What to expect |
|---|---|---|---|
| **Sharp** | 1280x480, the full screen size | 20 | The finest detail, the least fluid motion. In the car for about 7 seconds only: about 18.5 a second, too short to count as measured. |
| **Balanced** (default) | 800x320, stretched | 30 | Softer, more fluid. 25.5 to 30.1 in the car. |
| **Smooth** | 720x240, stretched | 30 | The softest and the lightest to decode, for the steadiest motion. Not seen in the car at 30 yet. |

On DSP images other than 2363004, Balanced and Smooth are limited to 25. If the stretch fails, the picture is shown small
and centred. [More about the modes](cpl/README.md#picture-modes).

## Tested on

This fork has been tested on **one unit**, with an iPhone. All sessions with logs were on a **USB cable**:

| | |
|---|---|
| Head unit | BMW CIC HIGH |
| CIC software | C1A |
| HmiMain build | `B1107-501-1123L` Build 32 (9283417A) |
| DSP image | 2363004 |

| Build | Picture | Result in the car |
|---|---|---|
| 2026.12.27.3 (test build: 2026.12.27.4 with newly scheduled loops in the DSP decoder) | Sharp, 25 offered | 2 sessions, 56 seconds of pictures: 22 pictures a second, no decode errors; 1 USB hang, CarPlay was back by itself after 9.9 seconds with the quick recovery. The second session ended when the iPhone was unplugged. |
| **2026.12.26.14** | Balanced, 40 offered | One session, about 70 seconds of pictures: 1 USB hang, CarPlay was back by itself after 13.4 seconds; no crash of the CIC's interface; the loop guard did not get in the way. Its switching off has been tried only in an emulator. |
| **2026.12.26.11** | Balanced, 40 offered | 2 sessions, 1.6 minutes of pictures with the one DSP decoder for every CIC: 33 to 37 pictures a second for most of it, no decode errors, no crash; 1 USB hang, CarPlay was back after about 23 seconds |
| **2026.12.25.2** | Balanced | 2 sessions, 2.4 minutes, new Settings menu: 26 to 29 pictures a second in motion, 0 USB hangs |
| **2026.12.25** | Balanced, Sharp | 3 sessions, 1.7 minutes: Connect, changing the picture mode and the driver's side worked, 0 USB hangs |
| r1226a | 800x320, 30 offered | One session of 4.3 minutes: 25.5 to 30.1 pictures a second, 0 USB hangs |
| r1224p, r1225b | 720x240, 50 offered | About 30 pictures a second shown; USB hangs |
| 2026.12.16, 2026.12.19 | 1280x480, 25 offered | 21 to 23 pictures a second in motion, at times 0.15 to 0.6 seconds late |

**Not proven yet:**

- A cure for the USB hangs: they still happen, once in the 1.6 minutes of 2026.12.26.11, once in the 70 seconds of 2026.12.26.14 and once in the 56 seconds of 2026.12.27.3. Each time CarPlay came back by itself.
- Sharp for longer than a few seconds, and Smooth at 30 pictures a second.
- That the first button reads Open while connected. Opening CarPlay again in a running session worked; the logs do not record the label.
- The fallback to a small picture: tried on a computer only, the car has not needed it.
- Wireless CarPlay with this fork's changes: every session with logs was by cable.
- Switching between two real iPhones.
- Android Auto as built from this fork.

### Other cars

The code also knows other CIC HIGH software versions, from 2009 to 2012. **None of these were tested by this fork:**

- CarPlay: the [list of HmiMain builds](cpl/README.md#supported-hmimain-builds), from bmw-cic-mmi. It marks
  1019C, 1048A, 1121A, 1123B and 1123S as tested in a car by that project's users; the others are supported in the code only.
- Android Auto: the [list in aa/README.md](aa/README.md#compatibility), from bmw-cic-androidauto, with the cars its users reported.

CIC MID (Navigation Business), CCC and NBT do not work. [How to tell which one you have](FAQ.md#which-head-units-work).

## Known limits

- **60 pictures a second is not realistic.** At full size the CIC's video chip decodes about 21 to 23 pictures a second in
  motion, and the estimate after much more work is 30 to 35. The screen refreshes 59.3 times a second, so below 60 the
  only even steps are 30 and 20. ([The measurements](cpl/docs/HARDWARE_LIMITS.md))
- **USB can still hang.** The cause is not known. If the recovery does not help, replug the iPhone or restart the CIC.
- **Wireless needs a dongle with the RTL8821CU chip.** Others do not work.
- **CarPlay and Android Auto run one after the other**, not at the same time.

## Before you install

If you cannot accept losing the radio, navigation and menus until the unit is repaired, do not install this.

**To keep the risk low:**

1. **Check your HmiMain build** against the [list](cpl/README.md#supported-hmimain-builds). Builds marked 🟡 have not been tried in a car by anyone. If yours is
   not listed, do not install; `CPLSET/findhmi.on` is an experiment for people who can repair their own unit.
2. **Make an uninstall stick too** (`cic_cpl-recovery.zip` of the same build, on a second FAT32 stick) and keep it in the car. It is hard to make once the menu is gone.
3. **Keep the power on.** Park, run the engine or connect a charger, wait until the CIC has fully started, and do not switch off or pull the stick
   until the CIC has restarted by itself.
4. **Leave Auto-open off** (it is off by default) until CarPlay has worked several times by hand.
5. **Try it parked:** restart the CIC once or twice, then open CarPlay, before you drive.

**If the CIC keeps restarting, or its menu does not come up:**

1. **Unplug everything** (iPhone, stick, dongle) and let the CIC restart up to six times. After 2 to 5 failed starts CarPlay switches itself off and the menu
   comes back without it. If the CIC stays on without a menu, restart it yourself each time, usually by holding the volume knob for about 30 seconds.
2. **Still no menu? Use the uninstall stick.** Plug it in about 40 seconds after the CIC starts, not earlier. If nothing happens within 15 seconds, pull it out
   and plug it in again. It cannot help if the CIC restarts sooner than about 50 seconds after its start.
3. If neither helps, the plugin has to be removed by someone with access to the unit, or the CIC reprogrammed. The installer does not
   change BMW's own HmiMain, DSP image or boot software.

Both have been tried only in an emulator: [the loop guard](cpl/README.md#the-loop-guard), [the uninstall stick](cpl/README.md#the-uninstall-stick-in-a-restart-loop).

## Install

You need a CIC HIGH with a supported HmiMain build, a FAT32 USB stick, and the coding below.

1. **Build the CarPlay stick** as described in [cpl/README.md](cpl/README.md#what-you-need). This fork has no ready-made download.
2. **Add your own MFi identity**, a folder `MFI/` with `certificate.p7b` and `identity.pk8`. CarPlay does not connect without it.
   It is **not provided by this project**; only use credentials you are entitled to, and never publish them.
3. Copy the contents of the built `usb/` folder to the root of the empty stick.
4. With the car on and the CIC **fully started**, plug the stick into the **glovebox** USB port. If anything changed, the CIC
   restarts once by itself.
5. Check `CPLINSTALL.TXT` on the stick, then remove the stick.
6. Open **Multimedia > Apple CarPlay**, press **Connect** and plug in the iPhone. Accept its prompts.

Android Auto has its own stick: [aa/README.md](aa/README.md#installation). [`com/instmenu/`](com/instmenu/README.md) is a
menu for one stick with both.

**Update:** the same way with the new version. Your settings, pairings and MFi identity stay.

**Uninstall:** put the contents of `cic_cpl-recovery.zip`, made by the same build, on a FAT32 stick (the uninstall stick) and plug it in once the CIC has fully started. It removes
CarPlay only and restarts the CIC. ([CarPlay](cpl/README.md#uninstalling), [Android Auto](aa/README.md#installation))

The installer does not change BMW's own HmiMain or DSP image in the flash.

### Required CIC coding

Code the CIC (`CIC` / `HU_CIC`, e.g. with NCS Expert on E-series or E-Sys / BimmerCode on F-series):

| Parameter | Value | Why |
|---|---|---|
| `REMOTE_HMI` | `aktiv` | Without it, installed plugins do not appear in Multimedia. |
| `SVS` | `aktiv` | Needed for voice and call audio and the microphone. |

Leave `MIC_OVER_MOST` as it matches your car's microphone: `aktiv` if it is connected through Combox/TCU/ULF over MOST,
`nicht_aktiv` if it is wired directly to the CIC.

## Help

Read the [FAQ](FAQ.md) first, then [CarPlay troubleshooting](cpl/README.md#troubleshooting). For a report, turn on
**Settings > Advanced > Logging** and collect [what the FAQ lists](FAQ.md#what-do-i-collect-for-a-problem-report).
This repository takes no issues at the moment, so there is no place here to send it yet; please do not send problems with this
fork to the projects it is based on. Never share `fs0.img` or your `MFI/` files:
they hold private data.

## For developers

| Path | What |
|---|---|
| [`cpl/`](cpl/README.md) | CPPlugin: Apple CarPlay |
| [`aa/`](aa/README.md) | AAPlugin: Android Auto |
| [`com/c64avc/`](com/c64avc/README.md) | H.264 decoder for the CIC's DM642 video chip |
| [`com/instmenu/`](com/instmenu/README.md) | Install menu for one stick with both plugins |
| `com/wireless/realtek/` | Realtek's RTL8821CU Wi-Fi and Bluetooth firmware |
| [`tools/build.sh`](cpl/README.md#building-the-stick) | Builds CarPlay with GCC only, in Docker. Android Auto still needs its own tools: [`aa/`](aa/README.md#building) |

Clone with `--recurse-submodules`, or run `git submodule update --init --recursive` after a plain clone.

## Based on

| Project | What came from it |
|---|---|
| [josemalm32/bmw-cic-androidauto](https://github.com/josemalm32/bmw-cic-androidauto) (AAPlugin) | Android Auto (`aa/`), and the groundwork for running plugins, video and audio on the CIC |
| [wdijahah/bmw-cic-mmi](https://github.com/wdijahah/bmw-cic-mmi) | The CarPlay port (`cpl/`), the video decoder (`com/c64avc/`), wireless, the install menu, and the first Settings, Phones and Dark mode pages by its contributors |

On GitHub this is a fork of the first. It also merges the second, and adds the work [listed above](#what-this-fork-adds).
Merged so far: Android Auto 1.1.3 and bmw-cic-mmi 2026.12.19 pre-release 2.

The CarPlay receiver is a C port of [DiPlay](https://github.com/shihabal3amri/DiPlay), which comes from
[xcertplay](https://github.com/shilapi/xcertplay). **Based on LIVI by Lasse Heitgres (https://github.com/f-io/LIVI).**

Third-party software: mbed TLS, lwIP, Monocypher, FAAD2, FFmpeg (AAC tables), Opus, playfair, UxPlay, rtw88 and Realtek's
RTL8821C firmware.

**Thank you** to everyone who wrote code, tested and sent logs: [the full list](cpl/README.md#credits), also on the CIC under
**Settings > About**.

## Licences

| Part | Licence |
|---|---|
| `cpl/` except `cpl/src/dsp/`, and `com/c64avc/` | GPL-3.0 ([cpl](cpl/LICENSE), [c64avc](com/c64avc/LICENSE)) |
| `aa/`, `cpl/src/dsp/`, `com/instmenu/` | PolyForm Noncommercial 1.0.0 ([aa](aa/LICENSE.md), [dsp](cpl/src/dsp/LICENSE.md), [instmenu](com/instmenu/LICENSE.md)): no selling, also not of devices or installation services with it |
| `com/wireless/realtek/` | [Realtek's firmware licence](com/wireless/realtek/LICENCE.rtlwifi-firmware.txt) |

Some CarPlay files under `cpl/src/plugin/` come from AAPlugin and are still PolyForm Noncommercial. Until that is settled,
build and use the CarPlay binaries **privately and noncommercially only**, and do not pass them on as GPL software.
[NOTICE](NOTICE) has the third-party licences and this open point (section 10).

Not affiliated with or endorsed by BMW or Apple. Their names and trademarks belong to them.
