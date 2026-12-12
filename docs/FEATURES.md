# Functions

Everything Inkdeck does, app by app. Back to the [README](../README.md).

Marks: **(variant)** was added by Inkdeck; **(Phone OS)** comes from [Phone OS](https://github.com/paulwilke/Phone-OS)
unchanged and has not been tested again in Inkdeck.

- [Home screen](#home-screen)
- [Write](#write-variant)
- [Books](#books-variant)
- [Agenda](#agenda-variant)
- [Memo](#memo-variant)
- [Wi-Fi](#wi-fi)
- [Clock](#clock)
- [Phone functions](#phone-functions-phone-os)
- [Device tiles](#device-tiles-phone-os)
- [Power and sleep](#power-and-sleep)
- [SD card](#sd-card)
- [Web page](#web-page)
- [Languages](#languages)

---

## Home screen

- Pages of 9 tiles (3 x 3). The tiles that do not fit on page one move to the front of page two.
- Page one starts with **Write, Memo, Books, Agenda**, then the phone tiles that are set up, **Light** and **Power**.
- Page two: Network, GPS, Clock, Settings, **Wi-Fi** (always shown), Motion, Tests, Status, as switched on in the settings.
- Up/Down (`$`/mic) moves the selection, Enter or a tap opens a tile, the dots turn the page.
- **Lock** (soft key): locks the device. It also locks by itself after 2 minutes without a key.
- The three keys under the screen work everywhere: Home, Inbox, Compose.
- The start picture shows the Inkdeck logo (ink drops over a dot-matrix INKDECK and a circuit trace), the board,
  the version and "by Ironylabs". The same picture stays on the screen while the device is switched off or asleep,
  and the lock screen shows a small logo at its foot.

## Write (variant)

Projects and documents on the SD card, in [Draftling](https://github.com/clackups/draftling)'s layout: one folder per
project, the documents inside it.

**Lists**
- Projects, then the documents of a project. A card without projects shows `MyDrafts`.
- **+ New project** (up to 20 characters) and **+ New document** (up to 36 characters). Enter with no name makes
  `draft-1.md`, `draft-2.md`, and so on. A name without an ending gets `.md`.
- `.txt` and `.fountain` files open as plain text without styling.

**Editor**
- Markdown styled as you type: headings 1 and 2 large and bold, headings 3 and 4 bold, **bold**, *italic*
  (dotted underline), ~~strikethrough~~, bullet and numbered lists, quotes, code blocks, horizontal rules.
- The line with the cursor shows its markup; every other line shows only the styled text.
- Enter continues a list (`- `, `2. `, `> `); Enter on an empty list item ends the list.
- Cursor: `$`/mic up and down, Shift + `$`/Shift + mic left and right, a tap on the text puts the cursor there.
- Header: `project/name`, then `unsaved` while changes are not on the card, or `NOT SAVED` after a failed save.
- Saves 3 seconds after the last key, when you leave (Close, Home key, an incoming call), and with **Save**.
- Safe saving: the text goes to a temporary file, is checked, and only then replaces the old one. A save cut off by a
  pulled card or power loss is cleaned up at the next start.
- Windows line ends are read; documents are saved with `\n`.
- Documents up to 512 KB open; larger ones are listed but not opened.
- The editor does not auto-lock.

## Books (variant)

- Reads **EPUB**, **TXT** and **MD** files from `/books` (the folder is made the first time you open the tile).
- Books listed by name. Enter or a tap opens a book where you left it.
- Chapters laid out in pages, with the editor's Markdown styles. Pictures in a book show as `[image]`.
- Text files are cut into parts of about 24 KB at line ends, so a long novel in one `.txt` file still turns quickly.
- **Turning pages:** mic, Enter, Space or a tap on the right half: forward (into the next chapter at the end);
  `$` or a tap on the left half: back.
- The top line shows the title, the chapter and the page (`3/12 · 5/9`). The last page says "The end".
- **Contents** (soft key): the chapters by title; Enter jumps to one.
- Your place in each book is kept in `/books/reading.pos` (up to 200 books).
- Text files up to 4 MB. PDFs are not read on the device: convert them to EPUB with Calibre, or read them in the
  web page's preview.

## Agenda (variant)

- The next **14 days** from the files in `/calendar` (made the first time you open the tile).
- **Day headings**: "Today · Mon 12/08", "Tomorrow · Tue 12/09", then the weekday and date.
- Under each day: all-day events, then timed events with their hours (`14:00-15:00 Meeting`), then reminders.
- **Banners**: events marked as banners show framed at the top while they are on, with their text.
- **Refresh** (soft key) reads the files again. mic/`$` or a tap on the lower/upper half scrolls.
- A note at the bottom counts the lines of the text lists that were not understood.
- Without a known date the page says so instead of guessing.

**Calendar files**
- `.ics`: exports or saved subscriptions from Google, iCloud, Outlook. Supports times in UTC and local time,
  all-day and multi-day events, durations, cancelled events, moved and excluded dates, and repeating events
  (daily, weekly on chosen days, monthly on a date or "2nd Monday" / "last Friday", yearly, with interval, count
  and end date). A large file is read up to 4 MB.
- `.txt` / `.md` lists, one event per line, writable on the device:
  ```
  2026-12-24 Christmas Eve
  2026-12-24 18:00 Dinner
  2026-12-24 18:00-20:00 Dinner at grandma's
  2026-12-27..2026-12-30 Ski trip
  1990-03-05 yearly Ada (1990)
  # a comment
  ```
  Also `daily`, `weekly`, `monthly` before the title, and `- ` or `* ` at the start.
- **Options** in an event's description (or after ` | ` on a list line):
  - `agenda-countdown:N`: "(in X d)" reminders on the N days before.
  - `agenda-banner`: show as a banner while it is on.
  - `agenda-title:TEXT`: show another title.
  - `agenda-hide`: do not show it.
- A repeating event whose title ends in a year in brackets shows the age: `Ada (1990)` becomes `Ada (36)`.
- The same event in two calendars is shown once.

## Memo (variant)

- Records voice memos to `/memos` as WAV files and plays them back, with a level bar while recording.
- **Not working yet:** recording and playback make no sound on the test device. It is not yet known whether the
  microphone, the speaker or both fail ([DEVELOPMENT_NOTES.md](../DEVELOPMENT_NOTES.md#open-voice-memos-make-no-sound-2026-12-06)).

## Wi-Fi

- Three choices: **Home network**, **Access point**, **Off**. (Phone OS, with variant changes.)
- **Home network**: up to 4 saved networks, tried in order until one connects. Added from the web page's settings
  or in `/config/secrets.toml`. Networks with a sign-in page (hotels, airports) do not work.
- **Access point**: the device's own network, named `inkdeck`, with its password on the screen.
- The screen shows the network, the hotspot password, the page's address, `http://inkdeck.local` on a home
  network **(variant)**, and the **web page password (variant)**.
- **Web page password (variant)**: made by the device on a card that has none (8 characters, no look-alike letters)
  and saved in `/config/secrets.toml`.
- **mDNS (variant)**: the page answers at `http://inkdeck.local` on a home network.
- Wi-Fi switches off by itself after the idle time; **it stays on while charging (variant)**.
- The Wi-Fi tile is always shown **(variant)**.

## Clock

- Time, weekday and date in large type. (Phone OS)
- Time sources: the mobile network (with a SIM), a GPS fix, and **the internet (variant)**: while on a home
  network the device asks `pool.ntp.org` at once and every hour.
- Time zone: the named zone in the settings (for example `America/New_York`, `Europe/Berlin`), with summer time;
  otherwise the network's, otherwise UTC.

## Phone functions (Phone OS)

Phone OS's functions, unchanged. They need a SIM card and contacts in `/config/contacts.toml`; their tiles appear only
when they are set up.

- **Phone**: calls to the people in the contact book; volume during a call.
- **Text**: SMS to contacts, with templates.
- **Inbox**: messages and call history; a badge counts the new ones.
- **SOS**: sends the position by SMS to the chosen person, with a warning and a countdown.
- **Only contacts** can call or write; others are refused.
- **School time**: hours in which calls are blocked.
- **Light**: the front light on and off.

## Device tiles (Phone OS)

- **Network**: operator, signal, SIM state, mobile data on or off.
- **GPS**: position, satellites, accuracy.
- **Settings**: language, message vibration, how visible remote queries are.
- **Motion**: the motion sensor's readings.
- **Tests**: a self-test of keys, touch, vibration and screen.
- **Status**: firmware, hardware, battery, problems found at start, restart. Shown on every device **(variant)**.

## Power and sleep

- **Power** tile: switch off with a question.
- **Switching off (variant)**: deep sleep with the battery connected. A key or the side button starts the device
  again. (Phone OS cut the battery off, and only USB brought it back.)
- The low-battery guard still disconnects the battery to protect it.
- Battery percentage and charging in the status bar.

## SD card

- **FAT32** with an **MBR** partition table. exFAT and GPT cards are not read.
- **Format on the device (variant)**: when the Write tile says the card cannot be read, **Format** offers to format
  it as FAT32. A warning and a last question each need **Erase**; any other key leaves the card untouched. Never
  automatic. Takes up to a minute or two on a large card.
- Folders the device uses: `/<project>/` for documents, `/books`, `/calendar`, `/memos`, `/config`, `/lang`, and
  Phone OS's logs. `/config`, `/lang`, `/books`, `/calendar` and `/memos` never show as writing projects.
- Names: letters, digits, `.`, `_`, `-`; no spaces; at most 64 characters per path, 40 per name.
- The card is looked for at start-up only: change it with the device off and unplugged.

## Web page

Open `http://192.168.4.1` on the hotspot or `http://inkdeck.local` on a home network, and log in with the web page
password from the device's Wi-Fi screen. No app, no internet needed. The whole page has the device's black-and-white
e-ink look **(variant)**.

**Status** (Phone OS): Wi-Fi mode, address, firmware, time; restart; switch Wi-Fi off or keep it on longer.

**Write (variant)**
- Choose a project and a document, or make new ones (the same name rules as the device).
- Edit in the browser; saves 3 seconds after the last key and with **Save**. Large documents are saved in pieces and
  replace the old one only when complete.
- **Preview**: the Markdown as the device styles it.
- Font: sans-serif, serif or typewriter (kept in the browser).
- The same files as the device's Write tile: what you write on one shows on the other.

**Files**
- Browse folders, **upload** (several files at once, any size, in pieces), **download**, **rename**, **delete**,
  **new folder** (variant: upload in pieces, download in 32 KB pieces, rename, new folder).
- Edit small text files in place (Phone OS).
- Hide or remove the leftovers a Mac puts on a card (Phone OS).
- Names are cleaned to what the card allows.
- **Preview (variant)**:
  - Pictures (jpg, png, gif, bmp, webp, up to 12 MB) in grayscale on paper colour.
  - Text (txt, csv, log, ics, toml, json and more) in the Write tab's font; Markdown styled; the first 1 MB of a
    longer file.
  - **PDF** (up to 40 MB) page by page with PDF.js from the firmware: Previous/Next, a tap on the left/right half,
    the arrow keys, Larger/Smaller. The last page you saw is kept per file in the browser. Scripts in PDFs are not
    run. The viewer loads once and the browser keeps it for 30 days.
  - Other files: name, size and type, with Download.

**Settings, Contacts, Passwords** (Phone OS): every setting of `settings.toml`, the contact book, the Wi-Fi networks,
the hotspot and the web password, with checks before saving.

**Log** (Phone OS): the device's log, refresh, the whole log, clear.

**Backup** (Phone OS): download the configuration as a ZIP and restore it.

**Language**: the page in the device's language or the one you choose.

## Languages

- The device and the web page in **English, German, French, Czech and Slovak**. Every new text of the variant is in
  all five.
- More languages can be added as text files in `/lang` on the card (Phone OS).
