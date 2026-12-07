#pragma once

// The agenda (Draftling variant): the next days of the calendars on the SD card. Written from scratch for this
// firmware from the iCalendar standard (RFC 5545) and the feature list the owner asked for. No source, template,
// layout, text or test of any other dashboard project was read into or copied into this file
// (LICENSING_NOTES.md). The description tokens below use this firmware's own prefix `agenda-`.
//
// Sources, all in the card's folder /calendar:
//   * *.ics      iCalendar files: an export of Google, iCloud or Outlook, or a subscription saved as a file.
//                VEVENT with DTSTART, DTEND or DURATION, SUMMARY, DESCRIPTION, STATUS:CANCELLED, EXDATE,
//                RECURRENCE-ID (a moved instance replaces its master's), and RRULE with FREQ DAILY, WEEKLY
//                (BYDAY), MONTHLY (same day, or BYDAY with an ordinal such as 2MO or -1FR), YEARLY, INTERVAL,
//                COUNT and UNTIL. Times in UTC ("Z") are shown in the device's zone; times with a TZID or
//                without a zone are taken as the device's wall time.
//   * *.txt, *.md  event lists, one event per line, so that the writer can edit them:
//                  2026-12-24 Christmas Eve
//                  2026-12-24 18:00 Dinner at grandma's
//                  2026-12-24 18:00-20:00 Dinner | timeframe-countdown:7
//                  2026-12-27..2026-12-30 Ski trip
//                  1990-03-05 yearly Ada (1990)
//                A leading "- " or "* " is allowed; lines starting with "#" are comments; what follows " | " is the
//                event's description, one line per part, where the tokens below go.
//
// Description tokens (each on a line of its own): `agenda-hide` hides the event, `agenda-title:TEXT` replaces the
// title shown, `agenda-banner` shows the event as a banner while it is active (the rest of the description is its
// text), `agenda-countdown:N` adds "(in X d)" reminders on the N days before it. A recurring event whose title ends
// with a year in brackets, "Ada (1990)", shows the age: "Ada (36)".
//
// Everything here is plain C++ on the ConfigStore; the screen is ui/screens/AgendaScreen.h.

#include <cstdint>
#include <string>
#include <vector>

#include "../hal/ConfigStore.h"

namespace agenda {

struct Item {
  int64_t day = 0;         // local days since 1970-01-01
  int startMinute = -1;    // minute of the day; -1: all day
  int endMinute = -1;      // -1: not known or all day
  std::string title;
  int countdownDays = 0;   // > 0: a reminder this many days before the event itself
};

// A local day as the page writes it.
struct Date {
  int year = 0;
  int month = 0;     // 1..12
  int day = 0;       // 1..31
  int weekday = 0;   // 0 = Monday .. 6 = Sunday
};

struct Banner {
  std::string title;
  std::vector<std::string> body;   // paragraphs
};

struct View {
  bool card = false;        // the card could be read
  int files = 0;            // calendar files found
  int notUnderstood = 0;    // lines of the event lists that were not understood
  int64_t today = 0;        // local day of "now"
  int nowMinute = 0;
  std::vector<Item> items;  // sorted by day, all-day first, then by time
  std::vector<Banner> banners;
};

}  // namespace agenda

class Agenda {
public:
  static constexpr const char* kFolder = "/calendar";
  static constexpr int kDays = 14;
  // A larger file is read only this far: a full Google export of many years can be megabytes.
  static constexpr uint64_t kMaxFileBytes = 4ull * 1024 * 1024;

  void attach(ConfigStore* store) { store_ = store; }

  // The `days` days from today on, for the time `nowUtc` in a zone `offsetMinutes` east of UTC. Reads every file of
  // /calendar; on a large calendar this takes seconds.
  agenda::View build(uint32_t nowUtc, int offsetMinutes, int days = kDays);

  // The date of a local day count (Item::day, View::today), for the page's headings: the interface has no
  // calendar of its own (scripts/check_layers.py).
  static agenda::Date dateOf(int64_t day);

private:
  ConfigStore* store_ = nullptr;
};
