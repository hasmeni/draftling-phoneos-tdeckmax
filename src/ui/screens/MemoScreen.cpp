#include "ui/screens/MemoScreen.h"

#include <algorithm>
#include <cstdio>
#include <string_view>

#include "ui/Fonts.h"
#include "ui/PageTitle.h"
#include "ui/Text.h"

namespace ui {

namespace {

std::string clock(uint32_t seconds) {
  char buf[16];
  std::snprintf(buf, sizeof(buf), "%u:%02u", (unsigned)(seconds / 60), (unsigned)(seconds % 60));
  return buf;
}

// "memo-20261206-1530.wav" reads "12/06 15:30"; any other name reads as it is, without ".wav".
std::string label(const MemoEntry& m) {
  std::string n = m.name.size() > 4 ? m.name.substr(0, m.name.size() - 4) : m.name;
  if (n.size() >= 18 && n.compare(0, 5, "memo-") == 0 && n[13] == '-')
    n = n.substr(9, 2) + "/" + n.substr(11, 2) + " " + n.substr(14, 2) + ":" + n.substr(16, 2) + n.substr(18);
  return n + "  " + clock(m.seconds);
}

const char* keyOf(Memos::Result r) {
  switch (r) {
    case Memos::Result::NoAudio: return "memo.no-audio";
    case Memos::Result::NoCard: return "writer.no-card";
    case Memos::Result::CardFull: return "memo.card-full";
    case Memos::Result::Failed: return "writer.failed";
    case Memos::Result::Ok: break;
  }
  return "";
}

}  // namespace

bool MemoScreen::active() const { return context().app.memos().state() != Memos::State::Idle; }

bool MemoScreen::preventsAutoLock() const { return active(); }

void MemoScreen::onEnter() {
  stale_ = true;
  noteKey_.clear();
  list_.resetSelection();
}

void MemoScreen::onLeave() { app().memos().stop(); }

void MemoScreen::rebuild() {
  if (!stale_ && !noCard_) return;
  stale_ = false;
  noCard_ = !app().memos().list(memos_);
  std::vector<ListItem> items;
  if (!noCard_) {
    items.push_back({t().get("memo.new"), false});
    for (const MemoEntry& m : memos_) items.push_back({label(m), true});
  }
  list_.setItems(std::move(items));
}

Rect MemoScreen::listArea(const Rect& area) {
  int top = pageTitleHeight(area, t().get("memo.title"));
  if (!noteKey_.empty()) top += font(FontSize::Small).lineHeight() + 2;
  return {area.x, area.y + top, area.w, area.h - top};
}

void MemoScreen::startRecording() {
  // The name tells when: memo-YYYYMMDD-HHMM, or memo-N while the time is not known yet.
  const AppCore::State::WallClock w = app().wallClockOf(state().epochUtc);
  char stem[32];
  if (w.known)
    std::snprintf(stem, sizeof(stem), "memo-%04d%02d%02d-%02d%02d", w.year, w.month, w.day, w.minuteOfDay / 60,
                  w.minuteOfDay % 60);
  else
    std::snprintf(stem, sizeof(stem), "memo-%u", (unsigned)memos_.size() + 1);
  const Memos::Result r = app().memos().startRecording(stem);
  noteKey_ = r == Memos::Result::Ok ? std::string() : keyOf(r);
  stale_ = true;
}

void MemoScreen::draw(Display& display, const Rect& area) {
  Memos& memos = app().memos();
  const Font& small = font(FontSize::Small);
  const Font& body = font(FontSize::Text);
  const Font& large = font(FontSize::Large);

  if (memos.state() != Memos::State::Idle) {
    wasActive_ = true;
    const bool rec = memos.state() == Memos::State::Recording;
    int y = area.y + drawPageTitle(display, area, t().get(rec ? "memo.recording" : "memo.playing"));
    y += 8;
    text::draw(display, small, area.x + 6, y, text::ellipsize(small, memos.current(), area.w - 12));
    y += small.lineHeight() + 12;
    std::string time = clock(memos.elapsedSeconds());
    if (!rec) time += " / " + clock(memos.totalSeconds());
    text::drawCentered(display, large, area, y, time);
    y += large.lineHeight() + 16;
    // The level meter: an outlined bar filled to the loudest sound of the last tenth of a second.
    const Rect bar{area.x + 16, y, area.w - 32, 18};
    display.outlineRect(bar, true);
    const int fill = (bar.w - 4) * std::min(100, memos.level() * 3) / 100;   // speech rarely passes a third
    if (fill > 0) display.fillRect({bar.x + 2, bar.y + 2, fill, bar.h - 4}, true);
    y += bar.h + 12;
    for (std::string_view line : text::wrap(small, t().get(rec ? "memo.hint-recording" : "memo.hint-playing"), area.w - 16)) {
      if (y + small.lineHeight() > area.bottom()) break;
      text::draw(display, small, area.x + 8, y, line);
      y += small.lineHeight();
    }
    return;
  }

  // A memo that ended by itself (played to the end, the card full) leaves the list stale.
  if (wasActive_) {
    wasActive_ = false;
    stale_ = true;
  }
  rebuild();
  int y = area.y + drawPageTitle(display, area, t().get("memo.title"));
  if (memos.cutShort() && noteKey_.empty()) noteKey_ = "memo.cut-short";
  if (!noteKey_.empty()) {
    text::draw(display, small, area.x + 4, y, text::ellipsize(small, t().get(noteKey_.c_str()), area.w - 8));
    y += small.lineHeight() + 2;
  }
  if (noCard_ || !memos.available()) {
    int ty = y + 8;
    for (std::string_view line : text::wrap(body, t().get(noCard_ ? "writer.no-card" : "memo.no-audio"), area.w - 16)) {
      text::draw(display, body, area.x + 8, ty, line);
      ty += body.lineHeight();
    }
    return;
  }
  list_.draw(display, listArea(area));
}

SoftKeys MemoScreen::keys() {
  SoftKeys keys;
  if (active()) {
    keys.action = t().get("key.stop");
    return keys;
  }
  keys.back = t().get("key.back");
  if (noCard_ || !app().memos().available()) return keys;
  keys.scroll = list_.count() > 1;
  keys.action = t().get(list_.selected() == 0 ? "key.record" : "key.play");
  return keys;
}

std::vector<Rect> MemoScreen::targets(const Rect& area) {
  if (active() || noCard_) return {};
  rebuild();
  return list_.targets(listArea(area));
}

bool MemoScreen::onInput(const Input& input, const Rect& area) {
  Memos& memos = app().memos();
  if (memos.state() != Memos::State::Idle) {
    if (input.isKey(Key::Select) || input.isKey(Key::Back)) {
      memos.stop();
      noteKey_ = memos.cutShort() ? "memo.cut-short" : "memo.saved";
      if (memos.state() == Memos::State::Idle && !memos.cutShort() && memos.totalSeconds() == 0) noteKey_.clear();
      stale_ = true;
      return true;
    }
    return input.kind != Input::Kind::Touch;   // every other key is taken and ignored while sound runs
  }
  if (input.isKey(Key::Back)) {
    nav().back();
    return true;
  }
  rebuild();
  if (noCard_ || !memos.available()) return false;
  bool chosen = false;
  const bool used = list_.handle(input, listArea(area), &chosen);
  if (chosen) {
    noteKey_.clear();
    const size_t row = list_.selected();
    if (row == 0) {
      startRecording();
    } else if (row - 1 < memos_.size()) {
      const Memos::Result r = memos.startPlayback(memos_[row - 1].name);
      if (r != Memos::Result::Ok) noteKey_ = keyOf(r);
    }
  }
  return used;
}

}  // namespace ui
