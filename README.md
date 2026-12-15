# AAPlugin: Android Auto for BMW CIC HIGH

Native HMI plugin that runs **wired Android Auto** on the screen of a BMW with a
**CIC HIGH** head unit (SuperH SH4, QNX 6.3.2). No extra hardware: it uses the CIC's
own video DSP (TI DM642) for decoding, the car's audio path and the iDrive controller.

> [Versión en español](README.es.md)

## Status

| Feature | Status |
|---|---|
| AA connection over USB (AOA + TLS) | ✅ |
| Video on screen (800x480 → 960x480 centred) | ✅ |
| AA audio (music, navigation, system) through the car speakers | ✅ (AAC decoded on the DSP) |
| iDrive: rotary, push, 4 directions, back | ✅ |
| Leave / return to AA (MENU, Back, AA exit icon) | ✅ |
| Phone calls | via the car's Bluetooth (HFP), as usual |
| Microphone / Assistant / voice search | ❌ not implemented |
| Full screen 1280x480 | ❌ DSP limit (see [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md)) |

Known issues: occasional short audio cuts or video freezes when the DSP is at 100%
(maps with a lot of movement), and about 0.5 s of latency.

## Compatibility

* **Only CIC HIGH with CIC software version C1A or C16A.** The plugin calls internal HmiMain
  functions at fixed addresses; before using them it compares their code against
  signatures. Known HmiMain builds (`src/plugin/iba_profiles.h`):
  * 9283417A, tested on an E9x (the addresses in the source are for this build);
  * `CIC_L6_1107_Release B1107-501-1121A Build 11`, tested on an E60 LCI;
  * `CIC_L6_1103_Release B1103-500-1048A Build 43` (CIC software C16A, E9x LCI): tested
    in the car with the release 1.0 binary patched to these addresses; the skip-key
    addresses and the profile built from source are not tested yet.

  If your HmiMain is another build, the plugin touches nothing and shows
  "HmiMain distinto: no compatible"; see [Other HmiMain builds](#other-hmimain-builds).
* DSP image `dvd_dm642.bin` of 2363004 bytes (the one shipped with that firmware).
  The installer checks the exact bytes before patching.
* NBT / EVO / CIC MID are not supported.

## Using it in the car

**Multimedia → Android Auto** shows a page with:

* **Connect**: starts AA. Plug the phone into the USB port;
  AA appears after a few seconds. The iDrive rotary, push and directions go to the
  phone. **MENU** or **Back** return to the car UI without closing AA;
  pressing *Connect* again brings AA back. **Disconnect** ends the session.
* **Zoom Mode**, **Switch Audio** (BT audio / AA audio), **Autoconnect**.
* **Logging**: enables or disables logging. **By default nothing is written
  anywhere.** With logging on, files go to `/mnt/hbdebug/aap/logs/`; the next time the
  installer runs from the stick, they are copied to it (`AALOGS/`) and deleted from the CIC.
* **Connect CarPlay** / **Disconnect CarPlay**: wired CarPlay, experimental and
  optional; see [CarPlay (experimental)](#carplay-experimental).
* A status line describing what is happening.

Status texts follow the language set on the CIC (read from the HMI when the page
opens and on every button press): English, Spanish, German, French, Italian, Dutch
and Portuguese; any other language uses English. Button labels (fixed in the XML)
stay in English. Language detection needs the MMI proxy addresses of the HmiMain
build: known for E9x (9283417A); on other profiles the texts stay in English until
those addresses are added.

## Installation

1. Build it (see below) or download a release; you get a `usb/` folder.
2. Copy **the contents** of `usb/` to the root of a FAT32 USB stick:
   `copie_scr.sh` and the `AAP/` folder.
3. Add **your own Android Auto head-unit certificate** (PEM) to the stick root as
   `AAHU.CRT` and `AAHU.KEY`. **It is not part of this project**; without it the
   phone rejects the connection.
4. With the car on, plug in the stick and **restart the CIC**. The CIC only runs
   `copie_scr.sh` while booting; a stick inserted later is ignored.
   (TODO: the header of `installer/copie_scr.plain.sh` says the opposite: the stick is
   run when plugged in *after* the CIC has fully started. If nothing happens one way,
   try the other, and check for `AAINSTALL.TXT` on the stick.)
5. The installer copies only what changed and **reboots the CIC by itself** only if
   it installed something. It leaves `AAINSTALL.TXT` on the stick.
6. Remove the stick (the car has a single USB port, needed for the phone).

What gets installed:

| Where | Files |
|---|---|
| Flash `/mnt/EFS_RO/Hmi/data/ro/Plugins/AAP/` | `AAPlugin.so`, `AAPlugin.xml`, `AAPlugin.manifest` |
| Disk `/mnt/hbdebug/aap/` | `libcicaa.so`, `cicaalive`, `dspload`, `hu.crt`, `hu.key`, `dvd_dm642_aa.bin` |

* `dvd_dm642_aa.bin` is **generated in the car** from its own DSP image (no BMW
  firmware is distributed, and it is not part of the build output). The original
  image in flash is never modified: the plugin swaps it in RAM only, and every CIC
  reboot restores the original.
* If the old development plugin is found (`Plugins/CMD` with `CicMenuDemo.so`), it
  is copied to the stick (`AALEGACY/`) and removed.

The ready-made `AAPlugin-<version>-usb.zip` from the GitHub Releases page contains
the same `usb/` content.

To update, repeat the steps with the new version. To uninstall, delete
`Plugins/AAP` (remounting the flash read-write) and `/mnt/hbdebug/aap` (this also
removes CarPlay: `cic_carplay`, the MFi files and the iPhone pairing).

## Building

### 1. Get the source (with mbed TLS)

mbed TLS 3.6.7 (Apache-2.0) is included as a git submodule in
`third_party/mbedtls`, so the only thing you need to get on your own is the QNX
toolchain. Clone with submodules:

```bash
git clone --recursive https://github.com/josemalm32/bmw-cic-androidauto.git
cd bmw-cic-androidauto
```

If you already cloned without `--recursive`, or downloaded a zip of the code:

```bash
git submodule update --init third_party/mbedtls
```

(A GitHub "Download ZIP" does not include submodules. In that case download
mbed TLS 3.6.7 from <https://github.com/Mbed-TLS/mbedtls/releases/tag/mbedtls-3.6.7>
and extract it so that `third_party/mbedtls/library/ssl_tls.c` exists.)

`build.py` applies our small patch in `patches/` (UTCTime with timezone in
head-unit certificates) to a copy in `out/build/`; the submodule is never modified.

### 2. QNX toolchain

* You need **QNX Momentics Development Suite 6.3.x for Windows**, under your own
  license from QNX (BlackBerry QNX). This project does not include or distribute it.
* During installation select the **SDK** and **GPL** components, including the SH
  target. The default location is `C:\QNX630`; otherwise set `QNX_HOST` and
  `QNX_TARGET`.
* Check: `ntosh-gcc-3.3.5 --version` must print `3.3.5 (qnx-nto)` and
  `target/qnx6/shle/lib/libc.so.2` must exist.

You also need Python 3.8 or newer.

### 3. Build

```bash
python tools/build.py
```

Environment variables (optional):

| Variable | Default |
|---|---|
| `QNX_HOST` | `C:/QNX630/host/win32/x86` |
| `QNX_TARGET` | `C:/QNX630/target/qnx6` |
| `MBEDTLS_DIR` | `third_party/mbedtls` |

The result is `out/usb/` (ready for the stick), `out/AAPlugin-<version>-usb.zip`
(the same plus license files) and the binaries in `out/build/`.
The car's libraries (`libCoreFramework`, `libAppFramework`, `libdspipc`...) are not
needed: `build.py` generates link-only stubs from the symbol lists in `tools/`.

#### Including your certificate in the build

If the `certs/` folder (create it next to `tools/`) contains one `*.crt` and one
`*.key` (PEM), `build.py` copies them to the stick root as `AAHU.CRT` / `AAHU.KEY`,
so both `out/usb/` and the zip are ready to use with no manual step. If either is
missing the build still works and just reminds you to add them by hand.
`certs/` is in `.gitignore`, **but `certs/AAHU.CRT` and `certs/AAHU.KEY` are already
tracked in this repository** (since commit 9c6a433), so `.gitignore` does not apply to
them; never add your own key to git. **A zip built this way contains your private
key: do not publish it** (for example as a GitHub release). The same applies to the
CarPlay MFi files (`certs/*.p7b` + `certs/*.pk8`, see below).

## CarPlay (experimental)

> **Experimental.** Wired CarPlay on the same AAPlugin page, through a separate
> receiver program, `cic_carplay`. **Video and iDrive only: no CarPlay audio or
> microphone in this build** (the receiver is always started with audio off; calls and
> music stay on the car's Bluetooth). Tested so far with an iPhone 15 Pro Max on iOS 27.
> `cic_carplay` is GPL-3.0-only, ported from
> [nbt-android-auto](https://github.com/JayJay3071/nbt-android-auto) (Valentin Radu's
> nbt_carplay). **Based on LIVI by Lasse Heitgres (https://github.com/f-io/LIVI)**;
> protocol reference [xcertplay](https://github.com/shilapi/xcertplay). See
> [NOTICE.md](NOTICE.md), "GPLv3 parts (cic_carplay)".

### 1. What you need

* Everything from [Building](#building) (QNX 6.3 SH4 toolchain, Python 3.8+, the
  mbed TLS submodule).
* **lwIP 2.2.1** and **Monocypher 4.0.2** (step 2).
* **An Apple MFi accessory certificate (`.p7b`, PKCS#7) and its private key (`.pk8`,
  PKCS#8). Not provided by this project.** The CIC has no reachable Apple
  authentication chip, so `cic_carplay` signs in software with these files. They are
  Apple-confidential MFi credentials: only use credentials you are entitled to use,
  and never commit or publish them.
  * certificate: DER or PEM, at most 1280 bytes;
  * key: **unencrypted** PKCS#8, DER or PEM, RSA (behaves as an ACP 2.0 chip) or
    EC P-256 (ACP 3.0).

### 2. Get lwIP and Monocypher

Put both in one folder (any path; here `carplay-deps/` next to the repo) so that
`carplay-deps/lwip/src/core/init.c` and `carplay-deps/monocypher/src/monocypher.c` exist:

```bash
git clone --branch STABLE-2_2_1_RELEASE --depth 1 https://git.savannah.nongnu.org/git/lwip.git carplay-deps/lwip
```

```bash
git clone --branch 4.0.2 --depth 1 https://github.com/LoupVaillant/Monocypher.git carplay-deps/monocypher
```

(These tags are commits `77dcd25a` and `0d85f98c`.) There is no environment
variable for this folder: pass it with `--carplay-deps`.

### 3. Build

```bash
python tools/build.py --carplay-deps carplay-deps
```

This builds the normal Android Auto payload **plus** `out/build/cic_carplay`, and
puts it in `out/usb/AAP/`. The zip also gets `CIC_CARPLAY-LICENSE-GPL-3.0.txt` and
the CarPlay notes in `AAPLUGIN-INSTALL.txt`.
`--carplay-only` (together with `--carplay-deps`) only compiles `cic_carplay` and
does **not** stage `out/usb/`: use it to check that the receiver builds.

### 4. Add the MFi files

Either copy them to the **stick root** yourself as `MFI.P7B` and `MFI.PK8`, or put
exactly one `*.p7b` and one `*.pk8` in `certs/` before building; `build.py` then copies
them to `out/usb/` (and into the zip, **which must then never be published**). Both are
needed: with only one, the installer installs neither and writes a warning to
`AAINSTALL.TXT`. They are installed as `/mnt/hbdebug/aap/carplay/mfi.p7b` and
`mfi.pk8` (mode 600).

### 5. Install

Exactly as in [Installation](#installation). `AAINSTALL.TXT` should list
`INSTALLED /mnt/hbdebug/aap/cic_carplay` and the two `mfi.*` files.

### 6. Use it

1. If Android Auto is running, press **Disconnect** first (otherwise the page says
   "Disconnect Android Auto first").
2. **Multimedia → Android Auto → Connect CarPlay**. Status: "Connect the iPhone via USB...".
3. Plug the iPhone into the car's USB port. The first time, accept **Trust This
   Computer?** on the phone. The pairing keys are created once (this takes 12–24 s on
   the CIC) and kept in `/mnt/hbdebug/aap/carplay/`.
4. "Waiting for CarPlay video..." and then CarPlay appears. Rotary, push, directions
   and back go to the phone. **MENU** returns to the car UI; **Connect CarPlay** brings
   CarPlay back. The current Zoom Mode sets the size the phone draws.
5. **Disconnect CarPlay**, or unplugging the phone, ends the session ("CarPlay
   disconnected" / "CarPlay ended"). Autoconnect does not start Android Auto by
   itself after a CarPlay session; press **Connect** for that.

### 7. Logs and checks

Turn **Logging** on before **Connect CarPlay**. The receiver writes
`/mnt/hbdebug/aap/logs/carplay.log` (video: `cicaalive.log`, plugin: `plugin.log`),
copied to `AALOGS/` on the stick at the next install run. A good session logs
`nbt_carplay: <W>x<H> at 30 fps, state in ...` and ends with `nbt_carplay: over`.

Over telnet, with the phone unplugged and nothing connected:

* `/mnt/hbdebug/aap/cic_carplay --probe-usb`, then plug in the iPhone: expect
  `usb probe: multiplexor and NCM endpoints opened`.
* `/mnt/hbdebug/aap/cic_carplay --probe-acp`: with the MFi files installed it signs a
  test digest.

### 8. Troubleshooting

| Symptom | Cause / fix |
|---|---|
| "cic_carplay missing (install)" | built without `--carplay-deps`; rebuild and reinstall |
| "Disconnect Android Auto first" | an AA session is running; press **Disconnect** |
| "Closing previous video, wait a few seconds" | the previous session is still closing; press again after a few seconds |
| "CarPlay ended" at once, `mfi:` errors in `carplay.log` | `MFI.P7B` / `MFI.PK8` missing, only one installed, wrong format, encrypted key or certificate over 1280 bytes |
| `random: no random device, using timing jitter` | normal on the CIC (it has no `/dev/urandom`); the seed is kept in `carplay/random.seed` |
| Phone no longer trusts the car | delete `/mnt/hbdebug/aap/carplay/pair-*` (keep `mfi.*`) and pair again |
| No sound from CarPlay | expected: CarPlay audio is not enabled in this build |

### 9. Remove CarPlay only

Over telnet: `rm -f /mnt/hbdebug/aap/cic_carplay` and `rm -rf /mnt/hbdebug/aap/carplay`
(this deletes your MFi key and the pairing). A later install from a stick that still
has `AAP/cic_carplay` or `MFI.*` puts them back.

Bench-only tools (host tests, `carplay-bench.sh`): [docs/CARPLAY_BENCH.md](docs/CARPLAY_BENCH.md).

## Layout

```
src/common/aap_paths.h        paths, switches and defaults (margins, geometry)
src/plugin/                   HMI plugin (C++): UI, iDrive, native video route, start-up
src/plugin/iba_profiles.h     address tables for HmiMain builds other than 9283417A
src/libcicaa/                 Android Auto protocol (USB/AOA, TLS, channels) -> shm rings
src/cicaalive/                process feeding the DM642 DSP (H.264 + AAC) over dspipc
src/dspload/                  DSP image patch/load, file compare, reboot
installer/copie_scr.plain.sh  installer (build.py encodes it to copie_scr.sh)
tools/build.py                builds everything and stages the USB stick
patches/                      our patch to mbed TLS (applied to a copy at build time)
third_party/mbedtls           mbed TLS 3.6.7 (git submodule)
tools/encdec_sh.py            copie_scr.sh encoding expected by the CIC
tools/hmi_profile.py          finds the plugin's addresses in another HmiMain build
docs/ARCHITECTURE.md          how it works inside (Spanish original: ARQUITECTURA.md)
docs/FINDINGS.md              contributor findings (Spanish original: HALLAZGOS.md)
docs/CARPLAY_BENCH.md         CarPlay bench and developer notes
```

## Optional settings

Put any of these files in the root of the install stick: the installer copies them
to `/mnt/hbdebug/aap/` (no reboot; used from the next AA start). A file whose first
word is `default` removes that setting. The plugin itself never creates them.

* `geom.txt`: `sx sy sw sh dx dy dw dh`, video crop and on-screen rectangle. When
  present it replaces the built-in geometry of the Zoom Mode button (Normal
  `0 0 720 360 256 0 960 480`, Fullscreen `0 0 720 360 0 0 960 480`, Stretched
  `0 0 720 360 0 0 1280 480`).
* `keymap.txt`: lines `cic_key android_key` (e.g. `12 22`).
* `video.txt`: `margin_w margin_h [dpi]` asked from the phone (default `80 120 140`).
  Android Auto draws its UI in a (800 - margin_w) x (480 - margin_h) area of the
  800x480 stream. Without `video.txt` that area sits in the top-left corner; with it
  the phone centres it, so change `geom.txt` to match. Lower dpi = smaller UI, more fits.
  Margins above `600 320` or dpi outside 60-400 are ignored (defaults kept).
* `driver.txt`: `right` for right-hand drive (the Android Auto rail goes to the right);
  default left.
* `gps.txt`: `off` stops sending the CIC position to the phone (it then uses its own
  GPS). Default on: navigation follows the car's dead-reckoning position.
* `vlead_ms.txt`: video lead in ms (default 50; higher = fewer freezes, more latency).
  **Experimental:** `nopts` or `pts-1` sends video without timestamps once the DSP clock
  runs, so each frame is shown as soon as it is decoded (lowest latency, never skipped).
  Tuning from car tests: 150 ms stalls more (the DSP drops frames, `avSync: skip frame`,
  mostly on large frames when its load hits 100 %); 500 ms is smoother but laggier;
  300 ms is the default compromise. Try 250-400 for your phone.
  An optional second word `dbg100` (e.g. `300 dbg100`) raises the DSP debug level to
  100 for the first 8 s of the clock (diagnostics only, needs logs ON).

### Full screen with the right proportions

The CIC screen is 1280x480 (8:3) but the default AA area is 720x360 (2:1), shown
960x480. To fill the screen without stretching, ask the phone for an 8:3
area and scale it up. On an E60 LCI the CIC video scaler only accepts a source up to
about 600 px wide (640 is cut off on the right; 600 and below fill the screen), so:

* `video.txt`: `200 256 96` (600x224 area; dpi 96 so the AA rail and cards fit);
  With `video.txt` the phone centres its UI area, so `geom.txt` must crop it;
* `geom.txt`: `100 128 600 224 0 0 1280 480`.

It is softer (about 2.1x upscale) and lists show fewer rows, but it is edge to edge
with round icons staying round. Over telnet you can try `geom.txt` values live:
`echo "100 128 600 224 0 0 1280 480" > /mnt/hbdebug/aap/geom.txt`, then reconnect.

## Other HmiMain builds

Other builds of the C1A software contain the same HmiMain code moved by a few KB.
To support one:

1. Get its HmiMain. It is not a file on the running CIC: it lives in the second boot
   image (`memifs2 -o 0x00740000` in `/etc/starter.cfg`). Over telnet, copy the raw
   flash (read only): `cp /dev/fs0 /fs/usb0/fs0.img`. Never copy anything *to*
   `/dev/fs0*`.
2. `python tools/hmi_profile.py --extract fs0.img HmiMain` (a dump of the partition
   `/dev/fs0p2` works too)
3. `python tools/hmi_profile.py HmiMain --name "E.. ..."`: it finds the 47 code
   fingerprints (masking literal-pool addresses), resolves repeated ones with the
   shift of their neighbours, moves the data addresses by the measured data shift and
   checks every vtable by its C++ type name. It refuses to print an incomplete table.
4. Add the output to `src/plugin/iba_profiles.h`, rename its `kXlat_X` / `kSigFix_X`
   tables (e.g. `kXlatE61`, `kSigFixE61`) and add a line to `kIbaProfiles`.

If step 3 reports a fingerprint as not found or ambiguous, or a data address it cannot
check, the build is more than a shifted copy (another CIC software version). Find those
addresses by hand (disassembly, memory dump of the running HmiMain) and give each one
with `--pin 0xOLD=0xNEW`: the tool then completes the table, takes the vtables from
their symbols where the data did not move by one shift, and marks the pinned lines.
It also warns about fingerprints it took by their position; check those lines too.

At run time the plugin uses the first profile whose fingerprints all match; with
logs ON, `plugin.log` shows `HmiMain profile ...`.

Another CIC software version is more than a shift. In C16A the code moved in blocks
by different amounts (27 KB to 165 KB) and one of the 47 functions has different
code, so its fingerprint is not in that HmiMain. The C16A profile was first mapped by
hand; `hmi_profile.py` now reproduces it with three `--pin` values (`0x08d6ebbc`,
`0x08d6ed6c`, `0x091fda28`). Its `SigFix` table holds the bytes of that function in C16A.

## License

[PolyForm Noncommercial 1.0.0](LICENSE.md): free to use, study, modify and share for
any **noncommercial** purpose. Selling it, selling it pre-installed, or including it
in a paid product or service requires written permission from
[josemalm32](https://github.com/josemalm32). See [NOTICE.md](NOTICE.md) (includes
mbed TLS, Apache-2.0).

**Exception: the CarPlay receiver** (`src/carplay/`, `cic_carplay`) is **GPL-3.0-only**
(`src/carplay/LICENSE-GPL-3.0.txt`), © Valentin Radu, the nbt-android-auto
contributors and the CIC port's authors. Based on LIVI by Lasse Heitgres
(https://github.com/f-io/LIVI). It is statically linked with lwIP (BSD-3-Clause) and
Monocypher (CC0-1.0 / BSD-2-Clause). See NOTICE.md, "GPLv3 parts (cic_carplay)",
including its open licensing item.

## Disclaimer

Experimental project, not affiliated with BMW or Google. It modifies the CIC flash
(plugins folder) and uses undocumented internal functions. Use at your own risk and
never operate the screen while driving.
