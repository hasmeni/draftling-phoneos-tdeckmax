#include "Agenda.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <map>
#include <set>

#include "Calendar.h"
#include "SafePath.h"

namespace {

constexpr int kGuard = 5000;  // occurrences looked at per event, at most
constexpr size_t kMaxTitle = 200;
constexpr size_t kMaxDescription = 4096;
constexpr size_t kMaxLine = 8192;
constexpr int kMaxCountdown = 999;
constexpr int kMaxSpanDays = 62;

// ---- helpers -----------------------------------------------------------------------------------------------

std::string trim(const std::string& s) {
  size_t a = 0, b = s.size();
  while (a < b && std::isspace((unsigned char)s[a])) ++a;
  while (b > a && std::isspace((unsigned char)s[b - 1])) --b;
  return s.substr(a, b - a);
}

std::string upper(std::string s) {
  for (char& c : s) c = (char)std::toupper((unsigned char)c);
  return s;
}

bool startsWithNoCase(const std::string& s, const char* prefix) {
  for (size_t i = 0; prefix[i]; ++i)
    if (i >= s.size() || std::tolower((unsigned char)s[i]) != std::tolower((unsigned char)prefix[i])) return false;
  return true;
}

bool digitsAt(const std::string& s, size_t at, size_t n, int& out) {
  if (at + n > s.size()) return false;
  int v = 0;
  for (size_t i = at; i < at + n; ++i) {
    if (s[i] < '0' || s[i] > '9') return false;
    v = v * 10 + (s[i] - '0');
  }
  out = v;
  return true;
}

bool validDate(int y, int m, int d) {
  if (m < 1 || m > 12 || d < 1 || d > 31) return false;
  const calendar::Civil c = calendar::civilFromDays(calendar::daysFromCivil(y, (unsigned)m, (unsigned)d));
  return c.year == y && c.month == m && c.day == d;
}

int64_t floorDiv(int64_t a, int64_t b) { return a / b - (((a % b) != 0 && ((a < 0) != (b < 0))) ? 1 : 0); }

// ---- dates and rules (RFC 5545) ----------------------------------------------------------------------------

struct Stamp {
  bool set = false, dateOnly = false, utc = false;
  int y = 0, mo = 0, d = 0, h = 0, mi = 0, s = 0;
};

// YYYYMMDD, YYYYMMDDTHHMMSS or YYYYMMDDTHHMMSSZ.
bool parseStamp(const std::string& raw, bool dateParam, Stamp& out) {
  const std::string v = trim(raw);
  Stamp st;
  if (!digitsAt(v, 0, 4, st.y) || !digitsAt(v, 4, 2, st.mo) || !digitsAt(v, 6, 2, st.d)) return false;
  if (!validDate(st.y, st.mo, st.d)) return false;
  st.set = true;
  if (dateParam || v.size() == 8) {
    st.dateOnly = true;
    out = st;
    return true;
  }
  if (v.size() < 15 || (v[8] != 'T' && v[8] != 't')) return false;
  if (!digitsAt(v, 9, 2, st.h) || !digitsAt(v, 11, 2, st.mi) || !digitsAt(v, 13, 2, st.s)) return false;
  if (st.h > 23 || st.mi > 59) return false;
  st.utc = v.size() > 15 && (v[15] == 'Z' || v[15] == 'z');
  out = st;
  return true;
}

struct LocalStamp {
  int64_t day = 0;
  int minute = -1;  // -1: a date without a time
};

LocalStamp toLocal(const Stamp& s, int offsetMinutes) {
  const int64_t days = calendar::daysFromCivil(s.y, (unsigned)s.mo, (unsigned)s.d);
  if (s.dateOnly) return {days, -1};
  if (s.utc) {
    const int64_t epoch = days * 86400 + s.h * 3600 + s.mi * 60 + s.s;
    const calendar::LocalTime lt = calendar::toLocal(epoch, offsetMinutes);
    return {lt.days, lt.minuteOfDay};
  }
  return {days, s.h * 60 + s.mi};  // TZID or floating: taken as the device's wall time
}

enum class Freq : uint8_t { None, Daily, Weekly, Monthly, Yearly };

struct Rule {
  Freq freq = Freq::None;
  int interval = 1;
  int count = 0;
  Stamp until;
  uint8_t weekMask = 0;  // bit 0 = Monday ... bit 6 = Sunday
  int ordinal = 0;       // MONTHLY with BYDAY=2MO: 2, -1FR: -1
  int ordinalWeekday = -1;
};

int weekdayCode(const std::string& two) {
  static const char* const kCodes[7] = {"MO", "TU", "WE", "TH", "FR", "SA", "SU"};
  for (int i = 0; i < 7; ++i)
    if (two == kCodes[i]) return i;
  return -1;
}

// Calls `f` for each part of `s` between the separators.
template <typename F>
void split(const std::string& s, char sep, F&& f) {
  size_t p = 0;
  while (true) {
    size_t e = s.find(sep, p);
    if (e == std::string::npos) e = s.size();
    f(s.substr(p, e - p));
    if (e == s.size()) break;
    p = e + 1;
  }
}

void parseRule(const std::string& value, Rule& r) {
  split(value, ';', [&](const std::string& part) {
    const size_t eq = part.find('=');
    if (eq == std::string::npos) return;
    const std::string key = upper(trim(part.substr(0, eq)));
    const std::string val = upper(trim(part.substr(eq + 1)));
    if (key == "FREQ") {
      r.freq = val == "DAILY" ? Freq::Daily : val == "WEEKLY" ? Freq::Weekly : val == "MONTHLY" ? Freq::Monthly
             : val == "YEARLY" ? Freq::Yearly : Freq::None;
    } else if (key == "INTERVAL") {
      r.interval = std::max(1, std::min(1000, std::atoi(val.c_str())));
    } else if (key == "COUNT") {
      r.count = std::max(0, std::min(100000, std::atoi(val.c_str())));
    } else if (key == "UNTIL") {
      parseStamp(val, false, r.until);
    } else if (key == "BYDAY") {
      split(val, ',', [&](const std::string& raw) {
        const std::string day = trim(raw);
        if (day.size() < 2) return;
        const int wd = weekdayCode(day.substr(day.size() - 2));
        if (wd < 0) return;
        const std::string prefix = day.substr(0, day.size() - 2);
        if (!prefix.empty() && prefix != "+") {
          r.ordinal = std::atoi(prefix.c_str());
          r.ordinalWeekday = wd;
        }
        r.weekMask |= (uint8_t)(1u << wd);
      });
    }
  });
}

// P[nW][nD][T[nH][nM][nS]] in minutes; -1 when it is not one.
int parseDuration(const std::string& raw) {
  std::string v = upper(trim(raw));
  if (!v.empty() && (v[0] == '+' || v[0] == '-')) v.erase(0, 1);
  if (v.empty() || v[0] != 'P') return -1;
  long total = 0, number = 0;
  bool time = false, any = false;
  for (size_t i = 1; i < v.size(); ++i) {
    const char c = v[i];
    if (c >= '0' && c <= '9') {
      number = number * 10 + (c - '0');
      if (number > 1000000) return -1;
      continue;
    }
    if (c == 'T') {
      time = true;
      continue;
    }
    if (c == 'W') total += number * 7 * 1440;
    else if (c == 'D') total += number * 1440;
    else if (c == 'H' && time) total += number * 60;
    else if (c == 'M' && time) total += number;
    else if (c == 'S' && time) total += number / 60;
    else return -1;
    number = 0;
    any = true;
  }
  return any ? (int)std::min<long>(total, 366L * 1440) : -1;
}

// ---- descriptions ------------------------------------------------------------------------------------------

std::string unescapeText(const std::string& v) {
  std::string out;
  out.reserve(v.size());
  for (size_t i = 0; i < v.size(); ++i) {
    if (v[i] == '\\' && i + 1 < v.size()) {
      const char n = v[++i];
      out += (n == 'n' || n == 'N') ? '\n' : n;
    } else {
      out += v[i];
    }
  }
  return out;
}

// Line breaks and blocks of an HTML description become new lines, other tags go, a few entities are decoded.
std::string plainFromHtml(const std::string& s) {
  if (s.find('<') == std::string::npos && s.find('&') == std::string::npos) return s;
  static const struct { const char* entity; const char* text; } kEntities[] = {
      {"&amp;", "&"}, {"&lt;", "<"}, {"&gt;", ">"}, {"&quot;", "\""}, {"&#39;", "'"}, {"&apos;", "'"}, {"&nbsp;", " "}};
  std::string out;
  for (size_t i = 0; i < s.size(); ++i) {
    if (s[i] == '<') {
      const size_t close = s.find('>', i);
      if (close == std::string::npos) break;
      std::string tag = upper(s.substr(i + 1, close - i - 1));
      if (!tag.empty() && tag[0] == '/') tag.erase(0, 1);
      const std::string name = tag.substr(0, tag.find_first_of(" /"));
      if (name == "BR" || name == "P" || name == "DIV" || name == "LI" || name == "TR") out += '\n';
      i = close;
      continue;
    }
    if (s[i] == '&') {
      bool done = false;
      for (const auto& e : kEntities) {
        const size_t n = std::char_traits<char>::length(e.entity);
        if (s.compare(i, n, e.entity) == 0) {
          out += e.text;
          i += n - 1;
          done = true;
          break;
        }
      }
      if (done) continue;
    }
    out += s[i];
  }
  return out;
}

struct Tokens {
  bool hide = false;
  bool banner = false;
  int countdown = 0;
  std::string title;
  std::vector<std::string> body;
};

Tokens readTokens(const std::string& description) {
  Tokens t;
  split(plainFromHtml(description), '\n', [&](const std::string& raw) {
    const std::string line = trim(raw);
    if (line.empty()) return;
    if (startsWithNoCase(line, "agenda-hide")) {
      t.hide = true;
    } else if (startsWithNoCase(line, "agenda-banner")) {
      t.banner = true;
    } else if (startsWithNoCase(line, "agenda-title:")) {
      if (t.title.empty()) t.title = trim(line.substr(13));
    } else if (startsWithNoCase(line, "agenda-countdown:")) {
      if (t.countdown == 0) t.countdown = std::max(0, std::min(kMaxCountdown, std::atoi(line.c_str() + 17)));
    } else {
      t.body.push_back(line);
    }
  });
  return t;
}

// ---- events ------------------------------------------------------------------------------------------------

struct Raw {
  std::string uid, summary, description;
  Stamp start, end, recurrenceId;
  int durationMinutes = -1;
  Rule rule;
  std::vector<Stamp> exdates;
  bool cancelled = false;
};

struct Event {
  std::string uid;
  std::string title;
  int64_t startDay = 0;
  int startMinute = -1;  // -1: all day
  int64_t endDay = 0;    // all day: the first day after it; timed: the day of the end
  int endMinute = -1;
  Rule rule;
  bool hasUntil = false;
  int64_t untilDay = 0;
  std::vector<int64_t> exdays;
  bool banner = false;
  std::vector<std::string> body;
  int countdown = 0;
};

struct Collector {
  int offset = 0;
  int64_t from = 0, to = 0;  // the window, [from, to)
  std::vector<Event> events;
  std::map<std::string, std::set<int64_t>> moved;  // uid -> days whose instance a RECURRENCE-ID replaced
  int notUnderstood = 0;

  // Keeps an event that can show in the window, so a long history costs no memory.
  void add(Event e, const Tokens& tokens) {
    if (tokens.hide) return;
    if (!tokens.title.empty()) e.title = tokens.title;
    if (e.title.empty()) return;
    if (e.title.size() > kMaxTitle) e.title.resize(kMaxTitle);
    e.banner = tokens.banner;
    if (e.banner) e.body = tokens.body;
    e.countdown = tokens.countdown;
    if (e.startMinute < 0 && e.endDay <= e.startDay) e.endDay = e.startDay + 1;
    if (e.rule.freq == Freq::None) {
      const int64_t lastDay = e.startMinute < 0 ? e.endDay - 1 : e.endDay;
      if (lastDay < from || e.startDay >= to + e.countdown) return;
    } else if (e.hasUntil && e.untilDay < from - kMaxSpanDays) {
      return;
    }
    events.push_back(std::move(e));
  }

  void addRaw(const Raw& r) {
    if (!r.start.set || r.cancelled) return;
    Event e;
    e.uid = r.uid;
    e.title = trim(r.summary);
    const LocalStamp s = toLocal(r.start, offset);
    e.startDay = s.day;
    e.startMinute = s.minute;
    if (r.end.set) {
      const LocalStamp en = toLocal(r.end, offset);
      e.endDay = en.day;
      e.endMinute = s.minute < 0 ? -1 : (en.minute < 0 ? 0 : en.minute);
    } else if (r.durationMinutes >= 0) {
      if (s.minute < 0) {
        e.endDay = s.day + std::max(1, r.durationMinutes / 1440);
      } else {
        const int64_t t = s.day * 1440 + s.minute + r.durationMinutes;
        e.endDay = floorDiv(t, 1440);
        e.endMinute = (int)(t - e.endDay * 1440);
      }
    } else {
      e.endDay = s.minute < 0 ? s.day + 1 : s.day;
      e.endMinute = s.minute;
    }
    if (r.recurrenceId.set) {
      if (!r.uid.empty()) moved[r.uid].insert(toLocal(r.recurrenceId, offset).day);
    } else {
      e.rule = r.rule;
      if (r.rule.until.set) {
        e.hasUntil = true;
        e.untilDay = toLocal(r.rule.until, offset).day;
      }
      for (const Stamp& x : r.exdates) e.exdays.push_back(toLocal(x, offset).day);
    }
    add(std::move(e), readTokens(r.description));
  }
};

// ---- the iCalendar reader ----------------------------------------------------------------------------------

struct IcsReader {
  Collector& out;
  bool inEvent = false;
  int nested = 0;  // BEGIN:VALARM and the like inside an event
  Raw raw;
  std::string pending;

  explicit IcsReader(Collector& c) : out(c) {}

  void physical(const std::string& line) {
    if (!line.empty() && (line[0] == ' ' || line[0] == '\t')) {  // a folded line continues the last one
      if (pending.size() < kMaxLine) pending.append(line, 1, std::string::npos);
      return;
    }
    flush();
    pending = line;
  }

  void flush() {
    if (!pending.empty()) logical(pending);
    pending.clear();
  }

  void logical(const std::string& line) {
    size_t colon = std::string::npos;  // NAME;PARAM="a:b":VALUE
    bool quoted = false;
    for (size_t i = 0; i < line.size(); ++i) {
      if (line[i] == '"') {
        quoted = !quoted;
      } else if (line[i] == ':' && !quoted) {
        colon = i;
        break;
      }
    }
    if (colon == std::string::npos) return;
    const std::string head = line.substr(0, colon);
    const std::string value = line.substr(colon + 1);
    const size_t semi = head.find(';');
    const std::string name = upper(head.substr(0, semi));
    const std::string params = semi == std::string::npos ? std::string() : upper(head.substr(semi + 1));
    const std::string v = upper(trim(value));

    if (name == "BEGIN") {
      if (v == "VEVENT" && !inEvent) {
        inEvent = true;
        nested = 0;
        raw = Raw();
      } else if (inEvent) {
        ++nested;
      }
      return;
    }
    if (name == "END") {
      if (!inEvent) return;
      if (nested > 0) {
        --nested;
        return;
      }
      if (v == "VEVENT") {
        out.addRaw(raw);
        inEvent = false;
      }
      return;
    }
    if (!inEvent || nested > 0) return;
    const bool dateParam =
        params.find("VALUE=DATE") != std::string::npos && params.find("VALUE=DATE-TIME") == std::string::npos;
    if (name == "SUMMARY") raw.summary = unescapeText(value);
    else if (name == "DESCRIPTION") raw.description = unescapeText(value.substr(0, kMaxDescription));
    else if (name == "UID") raw.uid = trim(value);
    else if (name == "DTSTART") parseStamp(value, dateParam, raw.start);
    else if (name == "DTEND") parseStamp(value, dateParam, raw.end);
    else if (name == "RECURRENCE-ID") parseStamp(value, dateParam, raw.recurrenceId);
    else if (name == "DURATION") raw.durationMinutes = parseDuration(value);
    else if (name == "RRULE") parseRule(value, raw.rule);
    else if (name == "STATUS") raw.cancelled = v == "CANCELLED";
    else if (name == "EXDATE") {
      split(value, ',', [&](const std::string& part) {
        Stamp x;
        if (parseStamp(part, dateParam, x)) raw.exdates.push_back(x);
      });
    }
  }
};

// ---- the event lists ---------------------------------------------------------------------------------------

// YYYY-MM-DD at `at`.
bool isoDate(const std::string& s, size_t at, int64_t& day) {
  int y, m, d;
  if (at + 10 > s.size() || !digitsAt(s, at, 4, y) || s[at + 4] != '-' || !digitsAt(s, at + 5, 2, m) ||
      s[at + 7] != '-' || !digitsAt(s, at + 8, 2, d) || !validDate(y, m, d))
    return false;
  day = calendar::daysFromCivil(y, (unsigned)m, (unsigned)d);
  return true;
}

// H:MM or HH:MM at `at`: the characters read, 0 when there is no time.
size_t clockAt(const std::string& s, size_t at, int& minute) {
  int h, m;
  if (at + 5 <= s.size() && digitsAt(s, at, 2, h) && s[at + 2] == ':' && digitsAt(s, at + 3, 2, m) && h < 24 && m < 60) {
    minute = h * 60 + m;
    return 5;
  }
  if (at + 4 <= s.size() && digitsAt(s, at, 1, h) && s[at + 1] == ':' && digitsAt(s, at + 2, 2, m) && m < 60) {
    minute = h * 60 + m;
    return 4;
  }
  return 0;
}

void listLine(const std::string& rawLine, Collector& out) {
  std::string line = trim(rawLine);
  if (line.empty() || line[0] == '#') return;
  if (line.size() > 2 && (line[0] == '-' || line[0] == '*') && line[1] == ' ') line = trim(line.substr(2));
  Event e;
  if (!isoDate(line, 0, e.startDay)) {
    ++out.notUnderstood;
    return;
  }
  size_t at = 10;
  e.endDay = e.startDay + 1;
  if (line.compare(at, 2, "..") == 0) {
    int64_t last = 0;
    if (!isoDate(line, at + 2, last) || last < e.startDay) {
      ++out.notUnderstood;
      return;
    }
    e.endDay = std::min<int64_t>(last + 1, e.startDay + kMaxSpanDays);
    at += 12;
  }
  while (at < line.size() && line[at] == ' ') ++at;
  int minute = 0;
  if (const size_t n = clockAt(line, at, minute)) {
    e.startMinute = minute;
    e.endDay = e.startDay;
    e.endMinute = minute;
    at += n;
    int endMinute = 0;
    if (at < line.size() && line[at] == '-') {
      if (const size_t m = clockAt(line, at + 1, endMinute)) {
        e.endMinute = endMinute;
        if (endMinute < minute) e.endDay = e.startDay + 1;
        at += 1 + m;
      }
    }
  }
  std::string rest = trim(line.substr(std::min(at, line.size())));
  static const struct { const char* word; Freq freq; } kWords[] = {
      {"daily ", Freq::Daily}, {"weekly ", Freq::Weekly}, {"monthly ", Freq::Monthly}, {"yearly ", Freq::Yearly}};
  for (const auto& w : kWords) {
    if (startsWithNoCase(rest, w.word)) {
      e.rule.freq = w.freq;
      rest = trim(rest.substr(std::char_traits<char>::length(w.word)));
      break;
    }
  }
  std::string description;
  const size_t bar = rest.find('|');
  if (bar != std::string::npos) {
    description = rest.substr(bar + 1);
    std::replace(description.begin(), description.end(), '|', '\n');
    rest = trim(rest.substr(0, bar));
  }
  e.title = rest;
  if (e.title.empty()) {
    ++out.notUnderstood;
    return;
  }
  out.add(std::move(e), readTokens(description));
}

// ---- reading files -----------------------------------------------------------------------------------------

template <typename F>
void forEachLine(ConfigStore& store, const std::string& path, F&& onLine) {
  const int64_t size = store.fileSize(path);
  if (size < 0) return;
  const uint64_t limit = std::min<uint64_t>((uint64_t)size, Agenda::kMaxFileBytes);
  std::string chunk, current;
  uint64_t offset = 0;
  while (offset < limit) {
    if (!store.readAt(path, offset, chunk, 16 * 1024) || chunk.empty()) break;
    offset += chunk.size();
    for (char c : chunk) {
      if (c == '\n') {
        if (!current.empty() && current.back() == '\r') current.pop_back();
        onLine(current);
        current.clear();
      } else if (current.size() < kMaxLine) {
        current += c;
      }
    }
  }
  if (!current.empty()) {
    if (current.back() == '\r') current.pop_back();
    onLine(current);
  }
}

// ---- expansion ---------------------------------------------------------------------------------------------

// The `ordinal`-th weekday `wd` (0 = Monday) of a month; negative counts from the end. False when there is none.
bool nthWeekday(int y, int m, int ordinal, int wd, int64_t& out) {
  if (ordinal > 0) {
    const int64_t first = calendar::daysFromCivil(y, (unsigned)m, 1);
    out = first + (wd - calendar::weekday(first) + 7) % 7 + (int64_t)(ordinal - 1) * 7;
  } else {
    const int ny = m == 12 ? y + 1 : y, nm = m == 12 ? 1 : m + 1;
    const int64_t last = calendar::daysFromCivil(ny, (unsigned)nm, 1) - 1;
    out = last - (calendar::weekday(last) - wd + 7) % 7 + (int64_t)(ordinal + 1) * 7;
  }
  return calendar::civilFromDays(out).month == m;
}

// The days in [lo, hi) on which the event starts.
void startDays(const Event& e, int64_t lo, int64_t hi, const std::set<int64_t>* moved, std::vector<int64_t>& out) {
  const int64_t d0 = e.startDay;
  const Rule& r = e.rule;
  if (r.freq == Freq::None) {
    if (d0 >= lo && d0 < hi) out.push_back(d0);
    return;
  }
  int produced = 0;
  // An occurrence on day d; false when the series has ended or the window is passed.
  auto take = [&](int64_t d) {
    if (e.hasUntil && d > e.untilDay) return false;
    if (r.count && produced >= r.count) return false;
    ++produced;
    if (d >= hi) return false;
    const bool excluded =
        std::find(e.exdays.begin(), e.exdays.end(), d) != e.exdays.end() || (moved && moved->count(d));
    if (d >= lo && !excluded) out.push_back(d);
    return true;
  };
  const int64_t interval = r.interval;
  int guard = 0;
  switch (r.freq) {
    case Freq::Daily: {
      // Without COUNT the occurrences before the window need not be counted, so the walk starts near it.
      const int64_t k = (!r.count && lo > d0) ? (lo - d0) / interval : 0;
      for (int64_t d = d0 + k * interval; guard++ < kGuard; d += interval)
        if (!take(d)) break;
      break;
    }
    case Freq::Weekly: {
      const uint8_t mask = r.weekMask ? r.weekMask : (uint8_t)(1u << calendar::weekday(d0));
      const int64_t w0 = d0 - calendar::weekday(d0);
      const int64_t step = 7 * interval;
      int64_t w = w0 + ((!r.count && lo > w0) ? (lo - w0) / step : 0) * step;
      bool go = true;
      for (; go && guard < kGuard; w += step, ++guard) {
        for (int i = 0; i < 7 && go; ++i) {
          if (!((mask >> i) & 1)) continue;
          const int64_t d = w + i;
          if (d < d0) continue;
          go = take(d);
        }
      }
      break;
    }
    case Freq::Monthly: {
      const calendar::Civil c0 = calendar::civilFromDays(d0);
      const int64_t m0 = (int64_t)c0.year * 12 + (c0.month - 1);
      int64_t k = 0;
      if (!r.count && lo > d0) {
        const calendar::Civil cl = calendar::civilFromDays(lo);
        k = std::max<int64_t>(0, ((int64_t)cl.year * 12 + cl.month - 1 - m0) / interval - 1);
      }
      for (; guard++ < kGuard; ++k) {
        const int64_t mi = m0 + k * interval;
        const int y = (int)floorDiv(mi, 12);
        const int m = (int)(mi - (int64_t)y * 12) + 1;
        int64_t d = 0;
        if (r.ordinal != 0 && r.ordinalWeekday >= 0) {
          if (!nthWeekday(y, m, r.ordinal, r.ordinalWeekday, d)) continue;
        } else {
          if (!validDate(y, m, c0.day)) continue;  // the 31st in a short month has no occurrence
          d = calendar::daysFromCivil(y, (unsigned)m, (unsigned)c0.day);
        }
        if (d < d0) continue;
        if (!take(d)) break;
      }
      break;
    }
    case Freq::Yearly: {
      const calendar::Civil c0 = calendar::civilFromDays(d0);
      int64_t k = 0;
      if (!r.count && lo > d0) k = std::max<int64_t>(0, (calendar::civilFromDays(lo).year - c0.year) / interval - 1);
      for (; guard++ < kGuard; ++k) {
        const int y = c0.year + (int)(k * interval);
        if (!validDate(y, c0.month, c0.day)) continue;  // 29 February
        if (!take(calendar::daysFromCivil(y, (unsigned)c0.month, (unsigned)c0.day))) break;
      }
      break;
    }
    case Freq::None: break;
  }
}

// "Ada (1990)" on a day of 2026 reads "Ada (36)".
std::string withAge(const std::string& title, int64_t day) {
  const size_t n = title.size();
  int year = 0;
  if (n < 6 || title[n - 1] != ')' || title[n - 6] != '(' || !digitsAt(title, n - 5, 4, year)) return title;
  const int age = calendar::civilFromDays(day).year - year;
  if (age < 0) return title;
  return title.substr(0, n - 6) + "(" + std::to_string(age) + ")";
}

}  // namespace

agenda::Date Agenda::dateOf(int64_t day) {
  const calendar::Civil c = calendar::civilFromDays(day);
  agenda::Date d;
  d.year = c.year;
  d.month = c.month;
  d.day = c.day;
  d.weekday = calendar::weekday(day);
  return d;
}

agenda::View Agenda::build(uint32_t nowUtc, int offsetMinutes, int days) {
  agenda::View view;
  const calendar::LocalTime now = calendar::toLocal((int64_t)nowUtc, offsetMinutes);
  view.today = now.days;
  view.nowMinute = now.minuteOfDay;
  if (!store_) return view;
  std::vector<FileEntry> files;
  if (!store_->list(kFolder, files)) {
    std::vector<FileEntry> root;
    view.card = store_->list("/", root);  // a card without the folder is a card without calendars
    if (view.card) store_->makeDirectory(kFolder);   // so that the file manager shows where they go
    return view;
  }
  view.card = true;
  std::sort(files.begin(), files.end(), [](const FileEntry& a, const FileEntry& b) { return a.name < b.name; });

  Collector c;
  c.offset = offsetMinutes;
  c.from = now.days;
  c.to = now.days + days;
  for (const FileEntry& f : files) {
    if (f.isDir) continue;
    const std::string path = std::string(kFolder) + "/" + f.name;
    if (safepath::endsWith(f.name.c_str(), ".ics")) {
      ++view.files;
      IcsReader reader(c);
      forEachLine(*store_, path, [&](const std::string& line) { reader.physical(line); });
      reader.flush();
    } else if (safepath::endsWith(f.name.c_str(), ".txt") || safepath::endsWith(f.name.c_str(), ".md")) {
      ++view.files;
      forEachLine(*store_, path, [&](const std::string& line) { listLine(line, c); });
    }
  }
  view.notUnderstood = c.notUnderstood;

  for (const Event& e : c.events) {
    const int span =
        e.startMinute < 0 ? (int)std::max<int64_t>(1, std::min<int64_t>(kMaxSpanDays, e.endDay - e.startDay)) : 1;
    const auto movedIt = (e.uid.empty() || e.rule.freq == Freq::None) ? c.moved.end() : c.moved.find(e.uid);
    std::vector<int64_t> starts;
    startDays(e, c.from - (span - 1), c.to + e.countdown, movedIt == c.moved.end() ? nullptr : &movedIt->second,
              starts);
    for (int64_t d : starts) {
      const std::string title = e.rule.freq == Freq::None ? e.title : withAge(e.title, d);
      for (int i = 0; i < span; ++i) {
        const int64_t day = d + i;
        if (day < c.from || day >= c.to) continue;
        agenda::Item item;
        item.day = day;
        item.startMinute = i == 0 ? e.startMinute : -1;
        item.endMinute = (i == 0 && e.startMinute >= 0 && e.endDay == e.startDay) ? e.endMinute : -1;
        item.title = title;
        view.items.push_back(std::move(item));
      }
      for (int k = 1; k <= e.countdown; ++k) {
        const int64_t day = d - k;
        if (day < c.from || day >= c.to) continue;
        agenda::Item item;
        item.day = day;
        item.title = title;
        item.countdownDays = k;
        view.items.push_back(std::move(item));
      }
      if (e.banner) {
        bool active;
        if (e.startMinute < 0) {
          active = now.days >= d && now.days < d + span;
        } else {
          const int64_t start = d * 1440 + e.startMinute;
          const int64_t length =
              std::max<int64_t>(1, (e.endDay - e.startDay) * 1440 + e.endMinute - e.startMinute);
          const int64_t at = now.days * 1440 + now.minuteOfDay;
          active = at >= start && at < start + length;
        }
        if (active) {
          bool seen = false;
          for (const agenda::Banner& b : view.banners) seen = seen || b.title == title;
          if (!seen) view.banners.push_back({title, e.body});
        }
      }
    }
  }

  std::sort(view.items.begin(), view.items.end(), [](const agenda::Item& a, const agenda::Item& b) {
    if (a.day != b.day) return a.day < b.day;
    const bool aAll = a.startMinute < 0, bAll = b.startMinute < 0;
    if (aAll != bAll) return aAll;
    if (a.startMinute != b.startMinute) return a.startMinute < b.startMinute;
    if (a.countdownDays != b.countdownDays) return a.countdownDays < b.countdownDays;
    return a.title < b.title;
  });
  // The same event in two calendars (a shared family calendar exported twice) is shown once.
  view.items.erase(std::unique(view.items.begin(), view.items.end(),
                               [](const agenda::Item& a, const agenda::Item& b) {
                                 return a.day == b.day && a.startMinute == b.startMinute && a.title == b.title &&
                                        a.countdownDays == b.countdownDays;
                               }),
                   view.items.end());
  return view;
}
