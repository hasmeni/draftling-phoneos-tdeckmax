# Inkdeck: development notes

**The product is called Inkdeck** (renamed 2026-12-12 at the Draftling author's request: Inkdeck is a different
product, which uses Draftling's code with his agreement). The project started as a variant of Draftling, which is why
some notes below still say "variant"; "Draftling" means the original project and its code.

Inspired by [Draftling](https://github.com/clackups/draftling) (the distraction-free Markdown writerdeck), for the
LilyGO T-Deck MAX, built on [Phone OS](https://github.com/paulwilke/Phone-OS) and using
its interface: the tiles, the status bar, the soft keys and its e-ink driver. Phone OS's phone functions
(calls, SMS, GPS, Wi-Fi page) stay as they were; the writer is added as the first tile of the home screen.

Started as a copy of `() addons to include/Phone-OS-main`; the originals and MCore MAX are not touched.

## What is new

| Part | Where | What it does |
|---|---|---|
| Markdown parser | `src/ui/MdParser.*` | Draftling's `md_parser` (MIT, unchanged logic), made plain C++17 |
| Documents | `src/app/Documents.*` | projects and documents on the SD card, in Draftling's layout, through Phone OS's safe card store |
| Writer list | `src/ui/screens/WriterScreen.*` | projects, documents, new project, new document |
| Editor | `src/ui/screens/EditorScreen.*` | Draftling-style WYSIWYG Markdown editing; the cursor's line shows its markup |
| Keys | `src/board/KeyboardDecoder.cpp`, `src/ui/Input.h` | Shift + `$` / Shift + mic move the cursor left / right; soft-key taps are told apart from the keyboard |
| Home tile | `src/ui/screens/HomeScreen.cpp` | "Write" first on page one |
| Card format | `src/board/SdCard.*`, `src/board/SdVolume.h`, `device/Esp32SdVolume.h`, `WriterScreen` | Format an unreadable card as FAT32/MBR after two confirmations |
| Switch off | `device/main.cpp` `powerOff()`, `device/Sleep.h` `deepSleepUntilKey`, `BoardPower::switchOffConsumers` | Deep sleep with the battery connected; a key or the side switch starts the device again (Phone OS disconnected the battery, and only USB brought it back). The low-battery guard still disconnects the battery |
| Wi-Fi file manager | `src/web/WebApi.cpp` (`/api/file-part`, `/api/mkdir`, `/api/rename`), `scripts/gen_web.py`, `src/boot/Runtime.cpp` (`ensureWebPassword`), `device/Esp32WifiRadio.h` (mDNS) | Upload and download in pieces, folders, rename; a web password made on a fresh card and shown on the Wi-Fi screen; `http://draftling.local`; hotspot name `draftling`; Wi-Fi tile shown by default |
| Wi-Fi on the charger | `src/app/AppCore.cpp` `poll()` | No auto-off while USB power is connected; the idle time starts when the cable is pulled. On battery about 190 to 230 mA with Wi-Fi on (estimate: about 6 to 7 h), against about 62 mA without |
| Reader | `src/app/Library.*`, `src/hal/BookReader.h`, `device/Esp32EpubReader.h`, `lib/draftling_epub/` (Draftling's EPUB code, imported by `scripts/import_epub.py`), `src/ui/screens/ReaderScreen.*` | Books tile: EPUB, TXT and MD files in `/books`; chapters laid out in pages with the Markdown styles; contents; the place in each book kept in `/books/reading.pos`. PDF: convert to EPUB on a computer (Calibre) |
| Agenda | `src/app/Agenda.*`, `src/ui/screens/AgendaScreen.*` | Agenda tile: the next 14 days of the `.ics` files and `.txt` event lists in `/calendar` (made on first use); banners of events on now, day headings, times, countdown reminders. Read on opening and with Refresh |
| Internet time | `device/main.cpp` `offerInternetTime()`, `src/board/TimeSync.*` (`Source::Internet`) | SNTP (pool.ntp.org) while Wi-Fi is joined to a network, every hour; trusted like the satellites. Without a SIM or GPS fix it is how the device learns the date. Zone: `[time] timezone` in settings.toml (web page, Settings, advanced; for example `America/New_York`), else the network's, else UTC |
| File previews and PDF | `scripts/gen_web.py` (`PREVIEW_JS`), `scripts/import_pdfjs.py`, `web/pdfjs/`, `device/FlashAssets.h`, `src/web/WebApi.cpp` (`/pdfjs/`), `src/web/Http.cpp` (`cacheSeconds`) | Preview button in the Files tab: pictures in grey on paper colour, text and Markdown in the writer's font, PDFs page by page with PDF.js 3.11.174 from the firmware (gzip, cached 30 days by the browser; scripts in PDFs off), an info card for other files. Files come down in 32 KB pieces (was 12 KB). The last PDF page seen is kept per file in the browser |
| Branding | `device/main.cpp` (`kBrandLine`) | "by Ironylabs" under the version on the start-up picture |
| Build | `platformio.ini` | **DIO** flash (this unit does not boot QIO), 16 MB partitions, COM33 |

## Using it

1. Put a **FAT32** card (MBR, not GPT) in the device. Without a card the writer says so and offers nothing.
2. Home screen, tile **Write**. Choose a project (a card with none shows Draftling's `MyDrafts`), or
   **+ New project**.
3. Choose a document, or **+ New document**: type a name (letters, digits, `-`, `_`); Enter with no name
   creates `draft-1.md`, `draft-2.md`, ... A name without an ending gets `.md`; `.txt` and `.fountain`
   are opened as plain text without styling.
4. Write. The keys:

| Key | In the editor |
|---|---|
| letters, Alt/Sym + key | typed at the cursor |
| Enter | new line; in a list the next item (`- `, `2. `, `> `); Enter on an empty item ends the list |
| Backspace | delete the character before the cursor |
| `$` / mic | cursor up / down a row |
| Shift + `$` / Shift + mic | cursor left / right |
| tap on the text | puts the cursor there |
| soft key **Close** | save, back to the list (stays if the card refuses the save) |
| soft key **Save** | save now |
| Home key (under the screen) | save, home |

The header shows `project/name`, and `unsaved` while there are changes not yet on the card, or `NOT SAVED`
after a save failed. The editor does not auto-lock.

## The SD card

**Format:** FAT32 with an MBR partition table. exFAT and GPT cards are not read. On Windows: File Explorer
(Format, FAT32) for cards up to 32 GB; Rufus (MBR, "FAT32 (Large)") or guiformat for larger ones.

**Formatting on the device:** when the writer says the card cannot be read, the soft key **Format** offers to
format it. A warning (everything on the card is erased) and a last question each need **Erase**; any other key
leaves the card untouched. The card becomes FAT32 with an MBR table (FatFs `f_mkfs` of the framework,
`device/Esp32SdVolume.h`), and is mounted again. This takes up to a minute or two on a large card, during which
the device does not answer. The device never formats a card on its own. A card that is readable is not offered
the format (format it on a computer if needed).

```
/MyDrafts/draft-1.md        one folder per project, Draftling's layout
/MyDrafts/notes.md
/Novel/chapter-01.md
/config/  /lang/            Phone OS's own (never listed as projects)
/system.log, /messages.log  Phone OS's logs
```

- **Saving is safe against a pulled card or a power loss**: the text is written to `<name>.tmp`, checked
  to be complete, and only then replaces the old file (`src/board/SdConfigStore.cpp`); at the next start
  `recover()` finishes or removes what an interrupted save left.
- It saves 3 seconds after the last change, whenever the editor is left (Close, Home key, an incoming
  call), and with the Save key.
- Names: Phone OS's path check allows only letters, digits and `. _ -` and at most 64 bytes per path.
  A Draftling project whose folder name has a **space is not listed**. Project names here are at most
  20 characters, document names at most 36.
- A document larger than **512 KB** is listed but not opened (it would be cut, and the next save would
  write the cut text back).
- Windows line ends (`\r\n`) are read; the document is saved with `\n`.
- The files can also be managed from a computer through Phone OS's web page (Wi-Fi tile) and over the
  USB console (`scripts/deviceconfig.py`), since they are files of the same card.

## Build and flash

```powershell
cd Draftling-PhoneOS-TDeckMax
pio run -e device                 # build (about 3 minutes from clean)
pio run -e device -t upload       # flash over COM33
pio device monitor                # the USB console (115200); opening it resets the device
```

`scripts/add_writer_strings.py` added the writer's strings to `lang/*.toml`; after changing a catalog run
`python scripts/gen_device_assets.py` (it embeds them in `device/ShippedAssets.h`).

**Restore MCore MAX**: flash `MCore-MAX-USA.bin` or `MCore-MAX-EU.bin` at `0x0` with the LilyGo Spark tool
(or `esptool write-flash 0x0 MCore-MAX-USA.bin`), as before. The full flash read before the first flash of
this firmware, if it was made, is `backup/tdeckmax-full-before-draftling.bin` (16 MB, write it at `0x0` to
get the device back exactly, MeshCore identity included).

## What is verified

Using Phone OS's three words: *compiled*, *host-tested*, *verified on the device*.

- Compiled for the device (`pio run -e device`). `scripts/check_layers.py` and `scripts/check_i18n.py`
  (also `--usage`) pass.
- **Not host-tested**: this Windows machine has no host C++ compiler, so `pio test -e native` was not run.
  Golden pictures of the home screen (`test/golden/`) will differ because of the new tile, and the screen
  and keyboard tests do not cover the writer yet.
- On the device: see the session notes in this folder for what was seen after flashing.

## Fixed in 0.1.1: voice memos made no sound (2026-12-06 to 2026-12-12)

Seen on the device in 0.1.0: a memo was recorded and played back, and nothing was heard, either way.

**Cause:** the two I2S data pins were swapped in `device/Esp32Audio.h`. LilyGO's `TDeckMaxBoard.h` defines
`BOARD_ES8311_ASDOUT 40` and `BOARD_ES8311_DSDIN 17`, which is the reverse of the schematic's nets (`I2S_DSDIN` on
GPIO 40, `I2S_ASDOUT` on GPIO 17) and of the codec's datasheet (ASDOUT is the codec's output, DSDIN its input).
LilyGO's own examples call `setPins(mclk, sck, ws, data_out = 40, data_in = 17)`. Inkdeck had sent on 17 and listened
on 40. The full analysis is `VOICE_MEMO_ANALYSIS_2026-12-12_1215.md`, one level up.

**Why it looked as if it worked:** the codec answered over I2C, and the processor makes the audio clock itself, so
memos had the right length (about 32 KB a second) while they held only silence. File size is no proof that the
microphone works.

**Fix:** send on GPIO 40 (to the codec's DSDIN, the speaker) and listen on GPIO 17 (from its ASDOUT, the
microphone). Recording and playback verified on the device on 2026-12-12.

## Known limits and ideas

- The partial refresh of the panel takes about half a second, and every tenth change is a full refresh
  (Phone OS's policy, `src/ui/RefreshPolicy.h`): while typing fast, keys are taken in batches, one picture
  per batch. A writer-specific policy (fewer full refreshes while the editor is open) would help.
- No undo, no search, no rename or delete of documents on the device (use the web page), no Git sync, no
  Fountain formatting (Draftling has them; they are not ported).

- Inline styles use what the panel's fonts have: bold is drawn twice a pixel apart, italic is underlined
  with dots, headings 1 and 2 use the large bold font.
