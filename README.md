# Draftling Phone OS by Ironylabs

A distraction-free writing and reading firmware for the **LilyGO T-Deck MAX** (ESP32-S3, 3.1" e-ink screen,
keyboard, microSD card). Write Markdown documents, read EPUB books, keep an agenda, and manage your files from
any phone or computer over Wi-Fi, on a device with no social media and no notifications.

It brings the ideas of [Draftling](https://github.com/clackups/draftling), the Markdown writerdeck, to the
T-Deck MAX, built on [Phone OS](https://github.com/paulwilke/Phone-OS) and using its interface: the tiles,
the status bar, the soft keys and its e-ink driver.

Free and open source (MIT). Not for sale.

**Install it from your browser:** [max.mcore.one/draftling.html](https://max.mcore.one/draftling.html), the web
flasher. Plug the T-Deck MAX into a computer with Chrome or Edge, choose Draftling Phone OS, click Install. No
toolchain needed.

## Screenshots

Click a picture to see it full size.

<table>
  <tr>
    <td align="center" valign="top" width="25%"><a href="https://github.com/user-attachments/assets/71cb328c-9bde-41eb-a14a-9cd4f784581c"><img src="https://github.com/user-attachments/assets/71cb328c-9bde-41eb-a14a-9cd4f784581c" width="200" alt="Draftling Phone OS on the T-Deck MAX"></a></td>
    <td align="center" valign="top" width="25%"><a href="https://github.com/user-attachments/assets/547e725e-54b1-4941-b930-fea4c1d9f477"><img src="https://github.com/user-attachments/assets/547e725e-54b1-4941-b930-fea4c1d9f477" width="200" alt="Draftling Phone OS on the T-Deck MAX"></a></td>
    <td align="center" valign="top" width="25%"><a href="https://github.com/user-attachments/assets/fe3d9eda-8be2-4b43-b641-6e85f3132f15"><img src="https://github.com/user-attachments/assets/fe3d9eda-8be2-4b43-b641-6e85f3132f15" width="200" alt="Draftling Phone OS on the T-Deck MAX"></a></td>
    <td align="center" valign="top" width="25%"><a href="https://github.com/user-attachments/assets/a7f829e8-35f8-4fe7-a0fc-a45e69d5d1a7"><img src="https://github.com/user-attachments/assets/a7f829e8-35f8-4fe7-a0fc-a45e69d5d1a7" width="200" alt="Draftling Phone OS on the T-Deck MAX"></a></td>
  </tr>
  <tr>
    <td align="center" valign="top" width="25%"><a href="https://github.com/user-attachments/assets/a0898ddf-da5c-4a34-95bd-c874f7112b9c"><img src="https://github.com/user-attachments/assets/a0898ddf-da5c-4a34-95bd-c874f7112b9c" width="200" alt="Draftling Phone OS on the T-Deck MAX"></a></td>
    <td align="center" valign="top" width="25%"><a href="https://github.com/user-attachments/assets/75a71282-d962-458f-95ee-59e1adf048a7"><img src="https://github.com/user-attachments/assets/75a71282-d962-458f-95ee-59e1adf048a7" width="200" alt="Draftling Phone OS on the T-Deck MAX"></a></td>
    <td align="center" valign="top" width="25%"><a href="https://github.com/user-attachments/assets/9da738dc-fdec-4609-992f-38d7155a5021"><img src="https://github.com/user-attachments/assets/9da738dc-fdec-4609-992f-38d7155a5021" width="200" alt="Draftling Phone OS web page"></a></td>
    <td align="center" valign="top" width="25%"><a href="https://github.com/user-attachments/assets/8f0ebf2d-8a77-471e-8ff5-5c7b6efbe129"><img src="https://github.com/user-attachments/assets/8f0ebf2d-8a77-471e-8ff5-5c7b6efbe129" width="200" alt="The web page on a phone"></a></td>
  </tr>
</table>

## Features

**The full list of functions, app by app, is in [docs/FEATURES.md](docs/FEATURES.md).** A summary:

**On the device**

| Tile | What it does |
|---|---|
| **Write** | Projects and Markdown documents on the SD card, in Draftling's folder layout. The editor styles Markdown as you type (headings, bold, italic, lists, quotes, code) and shows the markup on the cursor's line. Saves 3 seconds after you stop typing, when you leave, and with Save. Saving is safe against a pulled card or power loss |
| **Books** | Reads EPUB, TXT and Markdown books from `/books`. Chapters laid out in pages, a table of contents, and your place in every book is remembered |
| **Agenda** | The next 14 days from calendar files in `/calendar`: `.ics` exports from Google, iCloud or Outlook, or simple text lists you can write on the device. Recurring events, countdown reminders, birthdays with age, banners for what is on now |
| **Wi-Fi** | A hotspot (`draftling`) or your home network, with the file manager at `http://draftling.local`. Stays on while charging |
| **Clock** | Time from the mobile network, a GPS fix, or the internet while on Wi-Fi |
| **Memo** | Voice memos to the SD card. **Not working yet**: recording and playback make no sound (see below) |

Also: switching off to deep sleep (a key or the side button wakes it), formatting an unreadable SD card on the
device after two confirmations, and the interface in English, German, French, Czech and Slovak.

**In the browser** (any phone, tablet or computer on the same Wi-Fi, no app needed)

- **Files**: upload, download, rename, delete, new folders, for files of any size.
- **Preview**: pictures in grayscale, text and Markdown in the e-ink style, and **PDFs page by page**
  (PDF.js, built into the firmware, so it works offline on the hotspot). Your last page is remembered.
- **Write**: edit the device's documents in the browser with a live preview, in sans, serif or typewriter
  font. Documents written in the browser appear on the device, and the other way round.
- **Settings**: Wi-Fi networks (up to 4), time zone, and the rest of Phone OS's settings.
- The whole page has the device's black-and-white e-ink look.
## Screenshots
<img width="864" height="1872" alt="Screenshot_20261206_205252_Chrome" src="https://github.com/user-attachments/assets/8f0ebf2d-8a77-471e-8ff5-5c7b6efbe129" />
<img width="561" height="510" alt="Capture" src="https://github.com/user-attachments/assets/9da738dc-fdec-4609-992f-38d7155a5021" />
<img width="2400" height="2386" alt="20261206_204617" src="https://github.com/user-attachments/assets/75a71282-d962-458f-95ee-59e1adf048a7" />
<img width="2400" height="2194" alt="20261206_204603" src="https://github.com/user-attachments/assets/a0898ddf-da5c-4a34-95bd-c874f7112b9c" />
<img width="3000" height="2734" alt="20261206_204548" src="https://github.com/user-attachments/assets/a7f829e8-35f8-4fe7-a0fc-a45e69d5d1a7" />
<img width="2400" height="3200" alt="20261206_204429" src="https://github.com/user-attachments/assets/fe3d9eda-8be2-4b43-b641-6e85f3132f15" />
<img width="2400" height="3200" alt="20261206_204413" src="https://github.com/user-attachments/assets/547e725e-54b1-4941-b930-fea4c1d9f477" />
<img width="2400" height="3200" alt="20261206_204404" src="https://github.com/user-attachments/assets/71cb328c-9bde-41eb-a14a-9cd4f784581c" />

## What you need

- A **LilyGO T-Deck MAX**.
- A **microSD card** formatted **FAT32** with an **MBR** partition table (not exFAT, not GPT).
  On Windows: File Explorer for cards up to 32 GB; Rufus or guiformat for larger ones.
- A computer with [PlatformIO Core](https://docs.platformio.org/page/core/installation.html) and Python 3.11 or newer.
- Optional: a SIM card (network time, Phone OS's phone functions).

## Build and flash

**The easy way:** the web flasher at [max.mcore.one/draftling.html](https://max.mcore.one/draftling.html)
installs the latest release image from desktop Chrome or Edge over USB.

**From source:**

```bash
git clone https://github.com/hasmeni/draftling-phoneos-tdeckmax.git
cd draftling-phoneos-tdeckmax
pio run -e device                 # build
pio run -e device -t upload       # flash over USB
```

Before flashing, set your serial port in `platformio.ini` (`upload_port` and `monitor_port`, `COM33` here),
or remove both lines to let PlatformIO find the device.

On Windows, `scripts\_build_and_check.ps1` runs the whole chain: it fetches the EPUB and PDF code, generates the
strings, the web page and the assets, runs the layer and translation checks, and builds. The first build needs
internet.

Notes for this board:
- The image uses **DIO** flash mode. The T-Deck MAX unit this was built on does not start a QIO image.
- To go back to LilyGO's firmware, flash `MCore-MAX-USA.bin` (or `-EU`) at `0x0` with LilyGO's Spark tool
  or `esptool write-flash 0x0 MCore-MAX-USA.bin`.
- **Ready-made images** are on the [Releases](https://github.com/hasmeni/draftling-phoneos-tdeckmax/releases)
  page: flash the `-merged.bin` at `0x0` with LilyGO's Spark tool or esptool. They are built with
  `pio run -e release`, which leaves out the motion sensor: its support needs a Bosch firmware image whose
  redistribution terms are not verified ([THIRD_PARTY.md](THIRD_PARTY.md)). A build of your own with
  `pio run -e device` includes it. Images are made with `scripts\make_release.ps1 -Version x.y.z`.

## First start

1. Put the SD card in **while the device is off and unplugged**. The card is only looked for at start-up.
2. Switch on. The start picture says "by Ironylabs".
3. Open **Wi-Fi** (page 2) and choose **Access point**. The screen shows the hotspot's password and the
   **web page password** (made by the device on a new card and kept in `/config/secrets.toml`).
4. Join `draftling` from your phone and open `http://192.168.4.1`.
5. In **Settings**, add your home Wi-Fi and your time zone (for example `America/New_York`), then restart.
   From then on, choose **Home network** on the device and open `http://draftling.local`.

## Using it

**Writer keys**

| Key | In the editor |
|---|---|
| letters, Alt/Sym + key | typed at the cursor |
| Enter | new line; continues a list (`- `, `2. `, `> `) |
| Backspace | delete before the cursor |
| `$` / mic | cursor up / down |
| Shift + `$` / Shift + mic | cursor left / right |
| tap on the text | puts the cursor there |
| Close / Save | save and leave / save now |

**Reader:** mic, Enter or a tap on the right half turns forward; `$` or a tap on the left half turns back;
Contents lists the chapters. A PDF can be converted to EPUB with [Calibre](https://calibre-ebook.com/) to read it on
the device, or read in the browser's preview.

**Agenda lists** (`/calendar/*.txt`), one event per line:

```
2026-12-24 Christmas Eve
2026-12-24 18:00-20:00 Dinner
2026-12-27..2026-12-30 Ski trip
2026-12-31 Party | agenda-countdown:7
1990-03-05 yearly Ada (1990)
```

**The card:**

```
/MyDrafts/draft-1.md     one folder per project
/books/                  EPUB, TXT and MD books; reading.pos keeps your place
/calendar/               .ics files and .txt event lists
/memos/                  voice memos
/config/  /lang/         settings, passwords, translations
```

Names may use letters, digits, `.`, `_` and `-` (no spaces), at most 64 characters per path.

## Status

Every feature above has been tested on a T-Deck MAX, except the voice memos.

- **Voice memos:** nothing is heard. It is not yet known whether the microphone, the speaker or both fail.
- **Host tests** (`pio test -e native`) were not run for the variant's changes, and the home screen's
  reference pictures are out of date because of the new tiles.
- A keyboard key waking the device from switch-off is not confirmed; the side button works.

Details, design notes and the open points: [DRAFTLING_VARIANT.md](DRAFTLING_VARIANT.md).

Ideas for later: sending PDFs to the device as books, a Wi-Fi setup screen on the device, word count and a
daily goal, snapshots and a trash folder, weather.

## Credits and licences

- **[Phone OS](https://github.com/paulwilke/Phone-OS)** by Paul Wilke and the Phone OS contributors: the base
  of this firmware (MIT). Its original README is kept in [docs/PHONE_OS_README.md](docs/PHONE_OS_README.md).
- **[Draftling](https://github.com/clackups/draftling)** by clackups: the Markdown parser and the EPUB reader (MIT).
- **[PDF.js](https://github.com/mozilla/pdf.js)** by Mozilla: the PDF preview (Apache-2.0).
- **Espressif**: the ES8311 codec settings (Apache-2.0). **LilyGO**: the board's pin map (MIT).
- The display fonts are Adobe's Helvetica bitmap fonts under their own permission notice: Copyright 1984-1989,
  1994 Adobe Systems Incorporated. Copyright 1988, 1994 Digital Equipment Corporation. Helvetica is a trademark of
  Linotype-Hell AG and/or its subsidiaries.

The repository is under the MIT licence ([LICENSE](LICENSE)). Everything from other projects, with its licence,
is listed in [THIRD_PARTY.md](THIRD_PARTY.md); how the variant keeps clear of code it may not use is in
[LICENSING_NOTES.md](LICENSING_NOTES.md).

Not affiliated with LilyGO, Phone OS or Draftling.
