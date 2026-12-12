# Inkdeck v{version}

Writing and reading firmware for the **LilyGO T-Deck MAX** by Ironylabs, built on Phone OS and inspired by Draftling.
What it does: [README](https://github.com/hasmeni/inkdeck#readme) and the full list of
functions in [docs/FEATURES.md](https://github.com/hasmeni/inkdeck/blob/main/docs/FEATURES.md).

## Files

| File | What it is | Flash at |
|---|---|---|
| `{name}-merged.bin` | the whole image: bootloader, partition table and firmware. **Use this the first time**, and when coming from another firmware (MCore, Meshtastic, LilyGO's factory image) | `0x0` |
| `{name}.bin` | the firmware alone, to update a device that already runs Inkdeck | `0x10000` |
| `SHA256SUMS.txt` | checksums of the two images | |

## Flashing

**Easiest:** the web flasher at [max.mcore.one/inkdeck.html](https://max.mcore.one/inkdeck.html), from desktop
Chrome or Edge. No tools to install.

Connect the T-Deck MAX by USB. If the port does not appear, hold the **BOOT** button while plugging in.

**LilyGO Spark tool (Windows):** choose the port, the file `{name}-merged.bin`, address `0x0`, and flash.

**esptool** (Python, `pip install esptool`), replacing `COM3` with your port:

```
esptool --chip esp32s3 --port COM3 --baud 921600 write_flash 0x0 {name}-merged.bin
```

An update of a device that already runs this firmware:

```
esptool --chip esp32s3 --port COM3 --baud 921600 write_flash 0x10000 {name}.bin
```

Flashing keeps the SD card's files: documents, books, calendars and settings live on the card, not in the flash.

**Back to LilyGO's firmware:** flash `MCore-MAX-USA.bin` (or `-EU`) at `0x0` the same way.

## Before the first start

- A microSD card formatted **FAT32** with an **MBR** partition table. Put it in with the device **off and unplugged**.
- On the device: Wi-Fi tile (page 2), **Access point**. The screen shows the hotspot password and the web page
  password. Join `inkdeck` and open `http://192.168.4.1`.

## About this build

- **No motion sensor.** Release images leave out the motion sensor support, because it needs a firmware image from
  Bosch for the sensor chip whose redistribution terms are not verified. The Motion tile is missing; nothing else
  changes. Building from source with `pio run -e device` includes it for your own device.
- **New in 0.1.1: voice memos work.** Recording and playback were silent in 0.1.0 because two audio pins were
  swapped. Everything in the README has been tested on a T-Deck MAX.
- The image uses **DIO** flash mode, 16 MB.

## Source and licences

The firmware is built from the source code of this repository at this release's tag, under the MIT licence.
It contains:

- the Arduino core for the ESP32, **LGPL 2.1 or later**. Its source is at
  [espressif/arduino-esp32](https://github.com/espressif/arduino-esp32); this repository's source and
  `pio run -e release` let anyone build the firmware again with a changed core;
- ESP-IDF and Espressif's libraries (Apache-2.0); SensorLib (MIT) for the fuel gauge, with the Bosch Sensortec
  driver sources it carries (BSD-3-Clause: Copyright (c) Bosch Sensortec GmbH; redistribution in binary form
  with this notice, the conditions and the disclaimer of that licence, which travel in THIRD_PARTY.md);
- Phone OS (MIT), Draftling's Markdown parser and EPUB reader (MIT), PDF.js (Apache-2.0), the Adobe Helvetica
  bitmap fonts (their permission notice).

Every work with its licence and notice: [THIRD_PARTY.md](https://github.com/hasmeni/inkdeck/blob/main/THIRD_PARTY.md).

Free and open source; not for sale. Inkdeck is its own product, inspired by Draftling; not affiliated with or
endorsed by LilyGO, Phone OS or Draftling. Provided as is, without
warranty: flashing firmware is at your own risk.
