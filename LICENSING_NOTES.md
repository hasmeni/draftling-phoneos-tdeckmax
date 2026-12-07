# Licensing notes (Draftling Phone OS by Ironylabs)

Working notes, not legal advice.

**Decided by the owner (2026-12-06): the firmware is not for sale and is released as open source.** The
project's own code is under the MIT licence, the same as Phone OS and Draftling, so the whole tree stays under
one permissive licence. With that, the "Before a commercial release" list at the end does not apply.

## What is in the firmware and under which terms

| Part | Licence | What it asks of us |
|---|---|---|
| Phone OS (the base of this tree) | MIT | Keep the copyright notice and licence text (`LICENSE`) |
| Draftling Markdown parser (`src/ui/MdParser.*`) | MIT | Notice kept in `THIRD_PARTY.md` |
| Adobe Helvetica bitmap fonts | Adobe/DEC permission notice | Keep the notices (`assets/fonts/LICENSE-Adobe-Helvetica.txt`); do not use the Adobe or Digital names in advertising |
| APN table data (AOSP) | Apache-2.0 | Ship the licence text (`assets/licenses/LICENSE-Apache-2.0.txt`) |
| Arduino-ESP32 core | LGPL-2.1 (core), Apache-2.0 (ESP-IDF underneath) | Met by publishing the full source and build files with every binary |
| SensorLib, Arduino SD/FS/SPI/WiFi/Wire | MIT / LGPL-2.1 (the Arduino libraries) | As above |
| GxEPD2 | GPL-3.0 | **Not used** in this firmware (Phone OS has its own MIT display driver) |

## Timeframe (`() addons to include/ha-addon-main`)

PolyForm Noncommercial 1.0.0, "Copyright Timeframe LLC". Its code may be used, changed and shared only for
noncommercial purposes (personal, hobby, research, charities, schools).

A noncommercial open-source project may use Timeframe's code, but every copied part would stay under PolyForm
Noncommercial, which is not an open-source licence: the repository would be mixed, and nobody could reuse those
parts commercially. Decision for this firmware: **no Timeframe code is used**, so the tree stays MIT. The agenda (`src/app/Agenda.*`) is written from
scratch from the iCalendar standard (RFC 5545) and a list of features. Rules followed:

- No Ruby, ERB/HTML templates, CSS, images, test fixtures or text of Timeframe is copied or translated.
- Its description tokens are not copied: this firmware uses its own `agenda-` prefix.
- The name "Timeframe" is not used in the product, the interface or marketing.

General features (a calendar timeline, weather, banners, countdowns, ages) are ideas, which copyright does not
cover; the licence covers Timeframe's code and other expression.

## Services the planned features would call

| Service | Terms | Note |
|---|---|---|
| Open-Meteo (weather) | Free API for non-commercial use; data CC BY 4.0 | Fits this project. The weather screen names "Weather data by Open-Meteo.com" as its terms ask. Anyone who forks it commercially needs their own plan |
| Calendar subscription links (Google, iCloud, Outlook) | The user's own data, fetched by the user's device | No licence issue |

## Voice memos

- Recording format: PCM WAV, 16 kHz mono; no patent or licence cost.
- The ES8311 driver (`src/board/Es8311.cpp`) is written for this tree from the register settings of Espressif's
  Apache-2.0 driver; credited in `THIRD_PARTY.md`. Pin numbers come from LilyGO's MIT-licensed repository.

## Before a commercial release

1. Choose the weather provider (above).
2. Prepare the LGPL relinking material for the Arduino core, or move to plain ESP-IDF.
3. Keep `THIRD_PARTY.md` and the licence files in every firmware package and on the product page.
4. Check that "Draftling" and "Phone OS" may be used in the product name; MIT covers code, not names.
