#pragma once

// The writer's start (Draftling variant): the projects on the SD card, then the documents of the project
// chosen. Draftling's layout: one folder per project in the root of the card (app/Documents.h).
//
//   Projects   every project folder, then "+ New project". A card without any shows Draftling's
//              "MyDrafts", which becomes a folder with its first document.
//   Documents  the documents of the project, then "+ New document". Choosing one opens the editor.
//   Name       a new project or document: the name is typed (letters, digits, - and _), Enter creates it,
//              and Enter on an empty name takes the one offered (draft-1, draft-2, ...). A document gets
//              ".md" unless the name ends in .txt or .fountain.
//
//   Format     only while the card cannot be read, and only on a device that can format (AppCore::canFormatCard):
//              the soft key Format, a warning that everything on the card is erased, Erase, a last question,
//              Erase again. Any other key leaves without touching the card. The card is then FAT32 with an MBR
//              table and the list is read again. Never done without the two confirmations.
//
// Back goes up one step: from a name to its list, from the documents to the projects, from the projects
// to the home screen. Without a card the page says so and offers nothing; the card is asked again every
// time the page is drawn, so a card pushed in while it is shown appears.

#include <string>
#include <vector>

#include "ui/AppScreen.h"
#include "ui/ListView.h"

namespace ui {

class WriterScreen : public AppScreen {
public:
  using AppScreen::AppScreen;

  enum class Mode { Projects, Documents, NameProject, NameDocument, Format };
  Mode mode() const { return mode_; }

  void onEnter() override;
  void onTick() override;
  // The format blocks the device for a while; the page must not lock away in the middle of it.
  bool preventsAutoLock() const override { return formatting_; }

protected:
  void draw(Display& display, const Rect& area) override;
  SoftKeys keys() override;
  bool onInput(const Input& input, const Rect& area) override;
  std::vector<Rect> targets(const Rect& area) override;

private:
  void rebuild();
  Rect listArea(const Rect& area);
  std::string title();
  void choose(size_t row);
  void confirmName();
  void openDocument(const std::string& name);
  // Names on the FAT card are the same without regard to case.
  static bool safeEqual(const std::string& a, const std::string& b);

  Mode mode_ = Mode::Projects;
  bool noCard_ = false;
  bool stale_ = true;              // the list is to be read from the card again
  int formatStep_ = 0;             // 1: the warning, 2: the last question
  bool formatting_ = false;        // confirmed twice; formats at the next tick once its page is drawn
  bool formatDrawn_ = false;
  std::string project_;            // the project whose documents are shown
  std::vector<std::string> rows_;  // the names shown; the last row is "new"
  std::string typed_;              // the name being typed
  std::string problemKey_;         // a catalog key said under the title once, after a refused name or a failed create
  ListView list_;
};

}  // namespace ui
