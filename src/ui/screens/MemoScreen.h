#pragma once

// Voice memos (Draftling variant): the memos on the card, newest first, under "+ New memo".
//
//   + New memo   Enter starts recording: the elapsed time and a level meter (it moves when the microphone hears
//                something). Enter, Back or the soft key Stop ends it and saves it.
//   a memo       Enter plays it through the speaker, with its time and the level; Enter or Back stops.
//
// Leaving the page in any way (the Home key, a call, the lock) stops what runs and saves a recording. While a memo
// records or plays the page does not lock by itself.

#include <string>
#include <vector>

#include "ui/AppScreen.h"
#include "ui/ListView.h"

namespace ui {

class MemoScreen : public AppScreen {
public:
  using AppScreen::AppScreen;

  void onEnter() override;
  void onLeave() override;
  bool preventsAutoLock() const override;

protected:
  void draw(Display& display, const Rect& area) override;
  SoftKeys keys() override;
  bool onInput(const Input& input, const Rect& area) override;
  std::vector<Rect> targets(const Rect& area) override;

private:
  void rebuild();
  Rect listArea(const Rect& area);
  void startRecording();
  bool active() const;

  std::vector<MemoEntry> memos_;
  bool noCard_ = false;
  bool stale_ = true;
  bool wasActive_ = false;
  std::string noteKey_;   // a catalog key said under the title once
  ListView list_;
};

}  // namespace ui
