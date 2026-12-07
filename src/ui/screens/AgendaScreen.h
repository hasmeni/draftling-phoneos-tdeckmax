#pragma once

// The agenda (Draftling variant): the next 14 days of the calendars in /calendar on the card (app/Agenda.h),
// day by day. Banners of events that are on now come first, framed. Each day has a heading ("Today", "Tomorrow",
// then the weekday and the date); under it the all-day events, then the timed ones with their hours, then the
// reminders of events still to come ("Holiday (in 3 d)").
//
// The calendars are read when the page opens and with the soft key Refresh, not at every frame: a large .ics
// takes seconds. Mic key, or a tap on the lower half: a screen further; $ key or a tap on the upper half: back.
// Without the time (no network, satellites or internet yet) the page says so instead of guessing a day.

#include <cstdint>
#include <string>
#include <vector>

#include "app/AppCore.h"
#include "ui/AppScreen.h"
#include "ui/Fonts.h"

namespace ui {

class AgendaScreen : public AppScreen {
public:
  using AppScreen::AppScreen;

  void onEnter() override;

protected:
  void draw(Display& display, const Rect& area) override;
  SoftKeys keys() override;
  bool onInput(const Input& input, const Rect& area) override;

private:
  enum class Look : uint8_t { Heading, Item, Banner, BannerTitle, Note, Gap };
  struct Line {
    std::string text;
    Look look = Look::Item;
    int indent = 0;
  };

  void reload();
  void layout(int width);
  void add(Look look, const std::string& text, int width, int indent = 0, int hangingIndent = 0);
  std::string dayHeading(int64_t day);
  void scroll(int direction);

  agenda::View view_;
  bool timeKnown_ = false;
  bool loaded_ = false;
  int laidOutWidth_ = 0;
  std::vector<Line> lines_;
  size_t top_ = 0;        // the first line shown
  size_t visible_ = 1;    // lines that fit, from the last frame
};

}  // namespace ui
