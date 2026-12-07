#pragma once

// The reader (Draftling variant): the books in /books on the card (EPUB, TXT, MD), and one book a page at a time.
//
//   Library   the books by name; Enter (or a tap) opens one where it was left.
//   Page      the chapter laid out in pages: Markdown styled as in the editor (headings large, bold, italic
//             underlined, lists, quotes, code, rules; an image is shown as "[image]"), plain text as it is.
//             Mic key, Enter or a tap on the right half: next page (at a chapter's end the next chapter); $ key or
//             a tap on the left half: the page before. Soft key Contents: the chapters. Back: the library.
//   Contents  the chapters by their titles; Enter goes to the start of one.
//
// The line at the top says the chapter and the page in it. Where the book was left is saved when the page is
// left (app/Library.h). Each turn is a partial refresh of the panel (about half a second), every tenth a full
// one, as everywhere on the device.

#include <cstdint>
#include <string>
#include <vector>

#include "ui/AppScreen.h"
#include "ui/Fonts.h"
#include "ui/ListView.h"

namespace ui {

class ReaderScreen : public AppScreen {
public:
  using AppScreen::AppScreen;

  enum class Mode { Library, Page, Contents };

  void onEnter() override;
  void onLeave() override;

protected:
  void draw(Display& display, const Rect& area) override;
  SoftKeys keys() override;
  bool onInput(const Input& input, const Rect& area) override;
  std::vector<Rect> targets(const Rect& area) override;

private:
  struct Cell {
    uint32_t cp;
    uint32_t pos;   // byte offset in the chapter
    int16_t x;
    uint8_t w;
    uint8_t style;
  };
  struct Row {
    std::vector<Cell> cells;
    FontSize font = FontSize::Text;
    int indent = 0;
    int height = 0;
    uint8_t deco = 0;
    bool firstOfLine = true;
    size_t start = 0;   // byte offset in the chapter of the row's first character
  };
  struct PageStart {
    size_t offset;
    bool inCode;
  };

  void rebuildLibrary();
  void openBook(const std::string& name);
  bool loadChapter(int chapter, uint32_t offset, bool atEnd = false);
  void paginate(int height);
  void layoutLine(size_t lineStart, size_t lineEnd, bool inCode, std::vector<Row>& out) const;
  void layoutCells(const Row& base, const char* s, size_t len, size_t offset, const uint8_t* styles,
                   const uint8_t* hidden, std::vector<Row>& out) const;
  void drawRow(Display& display, const Row& row, int x0, int y) const;
  void nextPage();
  void previousPage();
  void closeBook();
  std::string translate(const std::string& why);

  Mode mode_ = Mode::Library;
  std::vector<BookEntry> books_;
  bool noCard_ = false;
  bool stale_ = true;
  std::string problem_;
  ListView list_;

  int chapter_ = 0;
  bool plain_ = false;               // a .txt book: shown as it is, no Markdown
  std::string title_;
  std::string text_;                 // the chapter
  std::vector<PageStart> pages_;
  size_t page_ = 0;
  int pagedHeight_ = 0;              // the height the pages were made for
  uint32_t wantOffset_ = 0;          // after a new pagination, the page that holds this offset
  bool wantLast_ = false;            // ... or the last page (a step back from the next chapter)
  int textWidth_ = kScreenWidth - 8;
  Rect pageArea_;
};

}  // namespace ui
