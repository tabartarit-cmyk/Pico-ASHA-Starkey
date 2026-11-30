# Pico ASHA – Starkey G Series AI fork

This repository is an **experimental fork** of the original
[Pico-ASHA](https://github.com/shermp/Pico-ASHA) project by shermp. It adapts the firmware and the
control GUI so that a **Raspberry Pi Pico 2 W** can stream the audio of a computer (or of a
smartphone plugged in through USB) to **Starkey G Series AI 16 hearing aids** (the French
"100 % Santé" model), which the original project could pair with but could not stream to.

Pico ASHA implements Android's Audio Streaming for Hearing Aids (ASHA) protocol: the Pico appears
to the computer as a USB sound card (speakers), encodes the sound to G.722 and sends it to the
hearing aids over Bluetooth Low Energy.

> ## ⚠️ Disclaimer
>
> This contribution is experimental. The original author wrote:
> **"It should be safe, but I cannot guarantee it will not mess up your hearing aids!"**
> This fork changes the audio path, the volume handling and the stream start/stop logic, so the
> same warning applies, and it cannot be guaranteed that it has no effect on your devices. Use it at
> your own risk, keep the volume low when testing, and do not use it with devices you cannot
> afford to put at risk.

## How this fork was made

The author is **not a programmer**. The changes below were made with the help of **Anthropic's Claude**,
which made it possible to evolve the project until it worked in a satisfactory way on the tested hardware.
Expect rough edges, and please review the code before trusting it.

## Tested hardware

| Item | Details |
| --- | --- |
| Microcontroller | Raspberry Pi **Pico 2 W** (the default board in `CMakeLists.txt` is now `pico2_w`) |
| Hearing aids | Starkey **G Series AI 16**, RIC 312, receiver matrix **M** ("100 % Santé" model) |
| Hearing aid firmware | Starkey firmware version **8.5.0.8.0** |
| Audio sources | Computer (Windows), or Android smartphone (tested: Samsung Galaxy A13 4G) through USB-OTG |

Original status table: *Starkey Arc AI – Can pair, but not open L2CAP CoC connection*.
With this fork, the G Series AI 16 pairs, opens the audio channel and streams in the tests carried out.
Other models, and the L and P matrices, have **not** been tested here; for those, refer to the original project.

### Use with a smartphone

Connected to the Pico by USB, the Samsung Galaxy A13 4G sends its audio (music, videos) to the
hearing aids, so one can listen without disturbing other people nearby. Phone calls are not
routed this way: only media audio goes through the USB-OTG connection.

## What changed compared with the original project

The comparison below is between `Pico-ASHA-main` (original) and this fork.

### 1. Audio path (firmware)

- **Only one USB format is offered to the computer: 16 kHz, 16-bit, stereo.** This is the native
  rate of the ASHA G.722 codec, so the computer does the sample-rate conversion itself.
  The original offered several rates (16/48 kHz in UAC 2, 44.1/48 kHz in UAC 1) and downsampled
  on the Pico. As a result `asha_fir.c/.h` (the FIR downsampling filter), `util.cpp/.hpp`,
  `asha_audio_coefficients.h` and `g722_decode.cc` are no longer part of the build, and the
  encoding-statistics build options were removed.
- **Silences no longer stop the stream.** When the PC pauses its sound (seeking in a video, end of
  a track, switching player), the original ended the ASHA stream (ACP Stop), and the hearing aids
  dropped out. The fork keeps the stream alive and encodes silence during these gaps; only a
  long gap counts as "audio stopped".
- **Better stream start/stop with two hearing aids.** The sound used to arrive in one ear and be
  cut (ACP Stop) when the second ear connected. Changes include: both aids are started together
  on the same audio packet, one aid waits for the other, the stop confirmation has a grace period
  and time-outs (some aids never send the ASP notification), the volume is re-sent once the
  stream is running (some aids ignore the one in the start command and stay silent), and an aid
  stuck in a start/stop state gets a fresh BLE link.
- **Left/right synchronisation check.** The time offset between the two aids is measured at stream
  start and during silences, and the stream is restarted automatically if the offset stays too
  large (`PICO_ASHA_SYNC_MAX_OFFSET_US`, default 25 ms).
- **Optional MFI battery service.** The Starkey aids expose an optional MFI service; its battery
  level is read if present and ignored otherwise.

### 2. Bluetooth / Starkey compatibility

- A minimal **GATT server** (GAP, GATT and Device Information) was added
  (`gatt_server.cpp/.hpp`), because the Starkey aids query the central (the Pico) with ATT
  requests. The PnP ID can be overridden at build time (`PICO_ASHA_PNP_VENDOR_SOURCE`,
  `_VENDOR_ID`, `_PRODUCT_ID`).
- Pairing was found to persist even after the hearing aids have been switched off for several hours.
- `att_db_util.c` is added to the build automatically if the Pico SDK does not already include it.

### 3. Volume handling

- The volume range announced to the operating system is **fixed** (−46.1 dB to 0 dB).
  **Min Volume** and **Max Volume** now only define the level actually sent to the hearing aids at
  the bottom and top of the host's volume slider.
- The minimum can go down to **−90 dB** (240 ASHA steps of 0.375 dB). The hearing aids cannot go
  below −47.6 dB themselves, so below a configurable threshold (**Digital Attenuation Below**,
  default −127 steps ≈ −47.6 dB) the volume sent to the aids stays fixed and the PCM signal is
  **attenuated digitally** before encoding, like a software volume control.
- When muted, the signal is also silenced digitally so that queued audio is not released at the
  wrong level when un-muting.
- Defaults for a new Pico: UAC 2, Min Volume −240, Max Volume 0, Digital Attenuation Below −127.
- The settings are stored in flash and survive a restart (the watchdog scratch-register encoding
  was extended accordingly).

### 4. BOOTSEL button

The BOOTSEL button of the Pico can now be used once the firmware is running
(`asha_button.cpp/.hpp`):

| Action | Result |
| --- | --- |
| One short press | ACP Stop, then the audio stream restarts immediately (reconnects the aids if they were disconnected) |
| Two short presses | Disconnects the hearing aids |
| Long press (≥ 2 s) | Erases the pairings and starts a new pairing |

### 5. Control protocol (`include/asha_comms.hpp`)

New commands and fields: `AudioRestart`, extended `USBInfo` (min/max volume range down to −23,040
and the digital-attenuation threshold packed into the UAC version field, backward compatible with
older clients), a new `PAMFIServiceNotFound` status, and `PhoneInfo` / `PhonePairing` /
`PhoneForget` / `PhoneSettings` definitions. The phone-related messages are reserved for a
possible Bluetooth audio input and are **not implemented** in this fork's firmware.

### 6. Control GUI (`PicoASHAGui`)

- Runs **without a terminal window** on Windows. A **Debug Mode** checkbox (remembered between
  launches) shows the commands, the HCI logging and a small terminal log window.
- **Language menu** with the interface translated into 15 languages (see below), plus automatic
  detection of the computer's language. Right-to-left languages mirror the whole interface.
- New volume fields: **Min Volume**, **Max Volume**, **Digital Attenuation Below** and two
  experimental derived fields (see next section).
- Serial-link handling moved to a separate module (`seriallink.cpp/.h`), and an HCI-log file chooser.
- Language support lives in `gui/i18n.cpp/.h`, with one JSON file per language in
  `gui/translations/`. To add a language, add a file there (see `gui/translations/README.md`).

### 7. Build and documentation

- `PICO_BOARD` defaults to `pico2_w`; `-Werror` is no longer used so that a new compiler warning
  does not stop the build.
- The website pages (`guide`, `download`, `development`) and the GitHub workflow were updated.

## Audio settings and the Starkey technical documentation

### Why "Digital Attenuation Below" exists

With these hearing aids, the sound already starts at a fairly high level at the lowest ASHA volume
(-47.6 dB, the aids' own floor). It was therefore impossible to get a very low level, such as
background music. Below a configurable threshold, the volume sent to the aids is kept fixed and a
**software processing** attenuates the audio signal itself. The result is a regular progression of
the sound between 0 % and 100 % on the Windows 11 volume slider, instead of a slider that is
"too loud" over most of its range.

### The two experimental fields

The two "**AUDIO SETTING EXPERIMENTAL**" fields in the GUI reuse the vocabulary of the Starkey
data sheet (*SPEC3108-00-EN-ST, G Series AI, RIC 312, International version*). They are
**derived values**: changing one moves the volume setting it depends on.

| GUI field | Definition | Starkey data-sheet row |
| --- | --- | --- |
| Maximum Output Level (dB SPL) | Digital Attenuation Below − Min Volume (0 or more) | **Peak OSPL90 (dB SPL)** |
| Reference Test Gain (dB) | Max Volume − Digital Attenuation Below (0 or more) | **Reference Test Gain (dB)** |

For the G Series AI 16 with receiver matrix **M** (column **M**, ANSI/IEC 2cc coupler), the values
read in the data sheet and entered in the GUI are:

- **Maximum Output Level = 117** (row *Peak OSPL90 (dB SPL)*, column *M*)
- **Reference Test Gain = 36** (row *Reference Test Gain (dB)*, column *M*)

The row headers, the column header and the two values at their intersections are highlighted in red:

![Starkey RIC 312 technical data, column M highlighted](docs/starkey-spec-ric312-table.png)

*Source: Starkey Laboratories, SPEC3108-00-EN-ST (7/25). © Starkey Laboratories, Inc. Reproduced
as a short extract, with highlighting added, only to document the values used.*

If your hearing aids use another matrix, read the values in your own column: L gives 107 / 24
and P gives 120 / 39.

Other points taken from the data sheet:

- **Frequency range < 100 – 7700/7800 Hz**: a 16 kHz stream (G.722, about 7 kHz audio bandwidth)
  loses nothing the aids could reproduce, which is why only 16 kHz is offered over USB.
- The data sheet also lists a processing **latency of 4.3 ms** (page 3), a useful reference when
  judging audio delay.

> **Note / known limitation:** the GUI labels say "dB", but the values entered in these two fields
> are expressed in **ASHA steps of 0.375 dB**, like Min/Max Volume. They are therefore not
> absolute dB SPL values: they are a way to size the volume range using the data sheet as a guide,
> not a calibrated acoustic output.

## Translations

The GUI translations (Arabic, German, Spanish, French, Hebrew, Italian, Japanese, Korean, Dutch,
Polish, Portuguese, Russian, Turkish, Ukrainian, Chinese) have been produced with AI assistance
and **have not been checked by native speakers**. If you find a translation error, please
**report it** (open an issue or a pull request on `gui/translations/<code>.json`). Keep the
`%1`, `%2`, `%3` markers, the `;;` separators and the `\n` line breaks when correcting a text, and
check with `python3 tools/i18n_tool.py check`.

## Known limitations

- Tested only on Pico 2 W and Starkey G Series AI 16 (matrix M); other hearing aids are untested here.
- Only the BLE/ASHA path is used; MFI and Bluetooth Classic variants are not part of this fork.
- Smartphone Bluetooth audio input (A2DP) is not implemented; only USB is supported.
- Experimental volume/synchronisation behaviour; results may vary with other aids.

## Licence

Unless otherwise noted in the file, the source code in this repository is licensed under the
BSD 3-clause licence, however any binaries must be provided under a more restrictive licence, see
below.

Pico-ASHA uses [BTstack by BlueKitchen](https://github.com/bluekitchen/btstack), which in general
has a non-commercial free licence available. Raspberry Pi have provided a
[commercial licence](https://github.com/raspberrypi/pico-sdk/blob/master/src/rp2_common/pico_btstack/LICENSE.RP)
if using BTstack on official Raspberry Pi Pico W or WH. If Pico-ASHA is implemented on any other
device, then the terms of the original BlueKitchen BTstack licence MUST be adhered to.

## Credits

- Original project: [shermp/Pico-ASHA](https://github.com/shermp/Pico-ASHA)
- Fork adaptation for Starkey G Series AI 16: developed with Anthropic's Claude.

---

## Original project README

The text below is the unmodified README of the original [Pico-ASHA](https://github.com/shermp/Pico-ASHA) project by shermp (headings demoted one level). Its device status table describes the original project, not this fork.

### Pico ASHA

Pico ASHA is an attempt to implement Android's Audio Streaming for Hearing Aids (ASHA) protocol on a Raspberry Pi Pico W microcontroller.

Visit the [website](https://shermp.github.io/Pico-ASHA) for documentation.

#### Status

**This project is in Beta.** Currently, it is possible to discover and stream audio to several hearing aid models, see the device status table below for details.

##### Device Status

| Device | Status |
| --- | --- |
| Audio Service R S 7.6 | Working |
| Cochlear Baha 6 Max | Working |
| Cochlear Nucleus 7 | Working |
| Cochlear Nucleus 8 | Working |
| MED-EL SONNET 3 | Working |
| Oticon More 2 | Working |
| Philips HearLink 9030 | Working |
| Philips HearLink 9050 | Working |
| Signia 5AX | Working |
| Signia Pure Charge&Go T 7AX | Working |
| Sonic Radiant SE 60 | Working |
| Starkey Arc AI | Can Pair, but not open L2CAP CoC Connection |
| Widex Moment 220 | Working |

**It should be safe, but I cannot guarantee it will not mess up your hearing aids!**

#### Licence

Unless otherwise noted in the file, the source code in this repository is licenced under the BSD 3-clause licence, however any binaries must be provided on a more restrictive licence, see below.

Pico-ASHA uses [BTstack by BlueKitchen](https://github.com/bluekitchen/btstack), which in general has a non-commercial free licence available. Raspberry Pi have provided a [commercial licence](https://github.com/raspberrypi/pico-sdk/blob/master/src/rp2_common/pico_btstack/LICENSE.RP) if using BTstack on official Raspberry Pi Pico W or WH. If Pico-ASHA is implemented on any other device, then the terms of the original BlueKitchen BTstack licence MUST be adhered to.
