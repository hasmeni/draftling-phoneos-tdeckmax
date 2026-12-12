# To do

Open work on this firmware, roughly in order. Details of the finished parts are in
[DRAFTLING_VARIANT.md](DRAFTLING_VARIANT.md).

## Now

- [x] **New name: Inkdeck**, with a logo on the start, switch-off and lock screens (2026-12-12).
- [ ] **Rename the GitHub repository** to `inkdeck` (Settings, Repository name), then
      `git remote set-url origin https://github.com/hasmeni/inkdeck.git` and update the repository links in the
      README, the release notes and the web flasher's `inkdeck.html`. GitHub redirects the old address.
- [ ] The project folder on the PC is still named `Draftling-PhoneOS-TDeckMax`; rename it when nothing is open in it
      (the web flasher's `make_zip.ps1` looks for it by that name).

## Fixes

- [ ] **Voice memos make no sound.** Unknown whether the microphone, the speaker or both fail. Plan: a console
      diagnostic that reads back the ES8311 registers and tries the analog input, the second input and the PDM
      setting (register 0x14), and a test tone for the speaker (amplifier leg 6, audio select leg 10).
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

- [ ] Send a PDF to the device as a book: text extracted in the browser's preview (option 1), and later page
      pictures for scans and diagrams (option 2).
- [ ] Bookmarks and highlights, saved as Markdown.

## Device

- [ ] Wi-Fi setup screen on the device: scan, pick a network, type the password.
- [ ] Weather (Open-Meteo) next to the agenda.

## Web page and sharing

- [ ] Download a whole project as a ZIP.
- [ ] WebDAV, to open the card as a network drive.
- [ ] Send a note as SMS through the modem.

## Releases

- [ ] GitHub release v0.1.0 (pre-release) with the images from `release/`.
- [ ] One version setting for the release script, the web flasher's manifest and its pages.

## Rename checklist

Where the product name appears today:

- Start picture: `kProjectName` / `kBrandLine` in `device/main.cpp`
- Web page title (`web.title` in `lang/web/*.toml`, `FALLBACK` in `scripts/gen_web.py`)
- Hotspot name `draftling` (`config/schema.toml`), hostname and mDNS `draftling.local` (`device/Esp32WifiRadio.h`)
  and the strings that mention it
- `README.md`, `docs/FEATURES.md`, `DRAFTLING_VARIANT.md`, `docs/RELEASE_NOTES_TEMPLATE.md`
- Release file names in `scripts/make_release.ps1`
- GitHub repository name (GitHub redirects the old address)
- Web flasher: `draftling.html`, `manifest-draftling.json`, `flash.html`, `index.html`, `wiki.html`, `make_zip.ps1`,
  and the URL `max.mcore.one/draftling.html`
- Credits stay: "inspired by Draftling", with links to Draftling and Phone OS
