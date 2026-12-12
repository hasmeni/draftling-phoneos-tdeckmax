# To do

Open work on this firmware, roughly in order. Details of the finished parts are in
[DEVELOPMENT_NOTES.md](DEVELOPMENT_NOTES.md).

## Now

- [x] **New name: Inkdeck**, with a logo on the start, switch-off and lock screens (2026-12-12).
- [x] **GitHub repository** at `https://github.com/hasmeni/inkdeck`; links in the README, the release notes and
      the web flasher's `inkdeck.html` point there. GitHub redirects the old addresses.
- [ ] The project folder on the PC is still named `Draftling-PhoneOS-TDeckMax`; rename it when nothing is open in it
      (the web flasher's `make_zip.ps1` looks for it by that name).

## Fixes

- [x] **Voice memos** work (0.1.1, verified 2026-12-12): the two I2S data pins were swapped in
      `device/Esp32Audio.h`; LilyGO's macros are named the wrong way round.
- [ ] **Confirm a keyboard key wakes the device** from switch-off (the side button works).
- [ ] **SD card inserted while running** is not noticed: the card is only looked for at start-up.
- [ ] **Wi-Fi screen without a web password** should say why ("no card") instead of leaving the line out.
- [ ] **Host tests** (`pio test -e native`) not run for the variant's changes; the home screen's reference
      pictures are out of date because of the new tiles.
- [ ] **GitHub Actions**: Phone OS's tests in `.github/` fail on the changed screens. Trim to a device build check.

## Writing

- [ ] Word count and a daily goal in the editor header, with a streak.
- [ ] Snapshots: keep the last 5 versions of a document before each save.
- [ ] Trash folder: deleting moves files to `/trash` instead of erasing them.
- [ ] Journal: one key opens today's entry.
- [ ] Templates for new documents from `/templates`.
- [ ] Search across all documents.
- [ ] Undo; rename and delete documents on the device.
- [ ] Focus mode; a writing timer.
- [ ] Faster typing refresh: a refresh policy of its own for the editor.
- [ ] Warning when the device and the web page edit the same document.
- [ ] Fountain formatting; Git sync (from Draftling).

## Reading

- [ ] **PDF to EPUB in the web page**: a Convert button in the PDF preview. PDF.js (already in the firmware) reads the
      text with positions and sizes; the browser rebuilds paragraphs (joins lines and hyphenated words), headings
      (larger or bold text), chapters (the PDF's outline, else headings, else every 10 pages), drops repeated
      headers, footers and page numbers, packs an EPUB with a contents list, title and author, and saves it to
      `/books` (and offers a download). About 20 KB of page code, no firmware change. Limits: scanned PDFs have no
      text; two-column layouts, tables and footnotes come out rough; pictures left out at first.
- [ ] Later: page pictures of a PDF for scans and diagrams (a page-picture book and a viewer on the device).
- [ ] Bookmarks and highlights, saved as Markdown.

## Device

- [ ] Wi-Fi setup screen on the device: scan, pick a network, type the password.
- [ ] Weather (Open-Meteo) next to the agenda.

## Web page and sharing

- [ ] Download a whole project as a ZIP.
- [ ] WebDAV, to open the card as a network drive.
- [ ] Send a note as SMS through the modem.

## More ideas (2026-12-12, not chosen yet)

Top picks: QR code on the Wi-Fi screen, task lists linked to the agenda, outline jump, reader font size, PIN lock.

- [ ] Writing: outline jump (list a document's headings), typewriter mode, task lists (`- [ ]` checkboxes, a Tasks
      tile, dated tasks in the Agenda), wiki links `[[note]]` and `#tags`, quick note from the lock screen, document
      stats, export as HTML / one Markdown file / EPUB from the web page, spell check from a word list on the card.
- [ ] Reading: reader font size and line spacing, read later (save a web article to `/books` from the web page),
      dictionary lookup, reading stats.
- [ ] Device and privacy: QR code on the Wi-Fi screen, PIN lock, an encrypted private folder, a sleep timer setting,
      an inverted (night) screen, a keyboard help page.
- [ ] Web page: drag-and-drop upload, a live copy of the device's screen, search across all documents.
- [ ] Sharing and backup: back up documents to a WebDAV folder (Nextcloud, NAS) on Wi-Fi, send a document by email.

## Releases

- [ ] GitHub release v0.1.1 with the images from `release/` (`scripts\make_release.ps1 -Version 0.1.1`).
- [ ] Web flasher: `make_zip.ps1` (default 0.1.1) and redeploy.
- [ ] One version setting for the release script, the web flasher's manifest and its pages.

## Rename checklist

Where the product name appears today:

- Start picture: `kProjectName` / `kBrandLine` in `device/main.cpp`
- Web page title (`web.title` in `lang/web/*.toml`, `FALLBACK` in `scripts/gen_web.py`)
- Hotspot name `draftling` (`config/schema.toml`), hostname and mDNS `draftling.local` (`device/Esp32WifiRadio.h`)
  and the strings that mention it
- `README.md`, `docs/FEATURES.md`, `DEVELOPMENT_NOTES.md`, `docs/RELEASE_NOTES_TEMPLATE.md`
- Release file names in `scripts/make_release.ps1`
- GitHub repository name (GitHub redirects the old address)
- Web flasher: `draftling.html`, `manifest-draftling.json`, `flash.html`, `index.html`, `wiki.html`, `make_zip.ps1`,
  and the URL `max.mcore.one/draftling.html`
- Credits stay: "inspired by Draftling", with links to Draftling and Phone OS
