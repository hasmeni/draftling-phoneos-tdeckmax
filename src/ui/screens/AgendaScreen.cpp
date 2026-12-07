#include "ui/screens/AgendaScreen.h"

#include <algorithm>
#include <string_view>

#include "app/Calendar.h"
#include "ui/PageTitle.h"
#include "ui/Text.h"
#include "ui/Wording.h"

namespace ui {

namespace {

constexpr int kMargin = 4;
constexpr int kItemIndent = 6;
constexpr int kBannerIndent = 8;

}  // namespace

void AgendaScreen::onEnter() { reload(); }

void AgendaScreen::reload() {
  const AppCore::State& st = state();
  timeKnown_ = st.wall.known && st.epochUtc != 0;
  view_ = agenda::View();
  if (timeKnown_) view_ = app().agenda().build(st.epochUtc, app().tzOffsetMinutes());
  loaded_ = true;
  laidOutWidth_ = 0;
  top_ = 0;
}

// "Today · Mon 12/08", "Tomorrow · Tue 12/09", "Wed 12/10".
std::string AgendaScreen::dayHeading(int64_t day) {
  static const char* const kDays[7] = {"weekday.mon", "weekday.tue", "weekday.wed", "weekday.thu",
                                       "weekday.fri", "weekday.sat", "weekday.sun"};
  const calendar::Civil c = calendar::civilFromDays(day);
  const std::string weekday = t().get(kDays[((calendar::weekday(day) % 7) + 7) % 7]);
  const std::string date = t().get("status.date", {{"weekday", weekday.c_str()}, {"month", c.month}, {"day", c.day}});
  if (day == view_.today) return t().get("agenda.today") + " \xC2\xB7 " + date;
  if (day == view_.today + 1) return t().get("agenda.tomorrow") + " \xC2\xB7 " + date;
  return date;
}

// Wraps `text` into lines of the page; rows after the first start `hangingIndent` further in.
void AgendaScreen::add(Look look, const std::string& text, int width, int indent, int hangingIndent) {
  const Font& f = font(look == Look::Banner || look == Look::Note ? FontSize::Small : FontSize::Text);
  const int room = std::max(40, width - indent - hangingIndent);
  bool first = true;
  for (std::string_view row : text::wrap(f, text, room)) {
    lines_.push_back({std::string(row), look, first ? indent : indent + hangingIndent});
    first = false;
  }
  if (first) lines_.push_back({std::string(), look, indent});
}

void AgendaScreen::layout(int width) {
  lines_.clear();
  laidOutWidth_ = width;
  if (!timeKnown_) {
    add(Look::Item, t().get("agenda.no-time"), width);
    return;
  }
  if (!view_.card) {
    add(Look::Item, t().get("writer.no-card"), width);
    return;
  }
  if (view_.files == 0) {
    add(Look::Item, t().get("agenda.no-files"), width);
    return;
  }
  for (const agenda::Banner& b : view_.banners) {
    add(Look::BannerTitle, b.title, width, kBannerIndent);
    for (const std::string& paragraph : b.body) add(Look::Banner, paragraph, width, kBannerIndent);
    lines_.push_back({std::string(), Look::Gap, 0});
  }
  if (view_.items.empty()) add(Look::Item, t().get("agenda.nothing"), width);
  int64_t day = INT64_MIN;
  const Font& body = font(FontSize::Text);
  for (const agenda::Item& item : view_.items) {
    if (item.day != day) {
      day = item.day;
      add(Look::Heading, dayHeading(day), width);
    }
    if (item.countdownDays > 0) {
      add(Look::Item, t().get("agenda.countdown", {{"title", item.title.c_str()}, {"n", item.countdownDays}}), width,
          kItemIndent, 8);
      continue;
    }
    if (item.startMinute < 0) {
      add(Look::Item, item.title, width, kItemIndent, 8);
      continue;
    }
    std::string when = wording::clockTime(item.startMinute);
    if (item.endMinute >= 0 && item.endMinute != item.startMinute) when += "-" + wording::clockTime(item.endMinute);
    when += "  ";
    add(Look::Item, when + item.title, width, kItemIndent, text::width(body, when));
  }
  if (view_.notUnderstood > 0) {
    lines_.push_back({std::string(), Look::Gap, 0});
    add(Look::Note, t().get("agenda.not-understood", {{"n", view_.notUnderstood}}), width);
  }
}

void AgendaScreen::draw(Display& display, const Rect& area) {
  if (!loaded_) reload();
  int y = area.y + drawPageTitle(display, area, t().get("agenda.title"));
  const int width = area.w - 2 * kMargin;
  if (laidOutWidth_ != width) layout(width);
  if (top_ >= lines_.size()) top_ = lines_.empty() ? 0 : lines_.size() - 1;

  const Font& body = font(FontSize::Text);
  const Font& small = font(FontSize::Small);
  size_t shown = 0;
  for (size_t i = top_; i < lines_.size(); ++i) {
    const Line& line = lines_[i];
    const Font& f = (line.look == Look::Banner || line.look == Look::Note) ? small : body;
    const int gapAbove = (line.look == Look::Heading && i != top_) ? 4 : 0;
    const int height = line.look == Look::Gap ? 4 : f.lineHeight();
    if (y + gapAbove + height > area.bottom()) break;
    y += gapAbove;
    const int x = area.x + kMargin + line.indent;
    switch (line.look) {
      case Look::Heading:
        text::draw(display, body, x, y, line.text);
        text::draw(display, body, x + 1, y, line.text);   // bold: drawn twice, as in the editor
        display.fillRect({area.x + kMargin, y + height - 1, width, 1}, true);
        break;
      case Look::BannerTitle:
        display.fillRect({area.x + kMargin, y, 3, height}, true);
        text::draw(display, body, x, y, line.text);
        text::draw(display, body, x + 1, y, line.text);
        break;
      case Look::Banner:
        display.fillRect({area.x + kMargin, y, 3, height}, true);
        text::draw(display, small, x, y, line.text);
        break;
      case Look::Gap: break;
      default: text::draw(display, f, x, y, line.text); break;
    }
    y += height;
    ++shown;
  }
  visible_ = std::max<size_t>(1, shown);
}

SoftKeys AgendaScreen::keys() {
  SoftKeys keys;
  keys.back = t().get("key.back");
  keys.action = t().get("key.refresh");
  keys.scroll = lines_.size() > visible_;
  return keys;
}

void AgendaScreen::scroll(int direction) {
  const size_t step = visible_ > 2 ? visible_ - 1 : 1;
  if (direction > 0) {
    if (top_ + visible_ < lines_.size()) top_ += step;
  } else {
    top_ = top_ > step ? top_ - step : 0;
  }
}

bool AgendaScreen::onInput(const Input& input, const Rect& area) {
  if (input.isKey(Key::Back)) {
    nav().back();
    return true;
  }
  if (input.isKey(Key::Select) && input.softKey) {
    reload();
    return true;
  }
  if (input.kind == Input::Kind::Touch) {
    if (!area.contains(input.x, input.y)) return false;
    scroll(input.y >= area.y + area.h / 2 ? 1 : -1);
    return true;
  }
  if (input.isKey(Key::Down) || input.isKey(Key::Right) || input.isKey(Key::Select)) {
    scroll(1);
    return true;
  }
  if (input.isKey(Key::Up) || input.isKey(Key::Left)) {
    scroll(-1);
    return true;
  }
  return false;
}

}  // namespace ui
