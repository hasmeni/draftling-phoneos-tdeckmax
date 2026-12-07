#pragma once

// The writer's editor (Draftling variant): one document of the SD card, edited as Markdown in the manner of
// Draftling. Every line is drawn styled, with its markup hidden — headings large and bold, **bold**,
// *italic* (underlined: the panel has no slanted font), ~~struck~~, `code`, bullets, numbered lists, quotes,
// code blocks and rules — except **the line holding the cursor, which shows its markup** so it can be edited.
// A .txt or .fountain document is shown as it is typed, with no styling at all.
//
// Keys (board/KeyboardDecoder.h):
//   letters, digits, symbols   typed at the cursor
//   Enter                      a new line; in a list the next item ("- ", "2. "), and Enter on an empty item
//                              ends the list
//   Backspace                  deletes the character before the cursor
//   $ / mic                    cursor up / down a row (the column is kept over several rows)
//   Shift + $ / Shift + mic    cursor left / right
//   tap on the text            puts the cursor there
//   soft key Close             saves and goes back to the list; soft key Save saves now
//   Home key                   saves (as every way of leaving does) and goes home
//
// **Saving.** The document is written whole through the card's safe write (app/Documents.h): a save that
// fails leaves the old file intact and the page says "not saved"; the text stays in memory and the next save
// tries again. It is saved three seconds after the last change, when the page is left for any reason, and
// with the soft key. The header says "unsaved" while there are changes that are not on the card.
//
// A document that could not be read (no card, too large, the card failed) is not edited: the page says why
// and takes no text, so nothing can be saved over the document on the card.
//
// The page does not lock by itself while it is shown: a writer thinks longer than the two minutes of the
// auto-lock, and unlocking goes to the home screen.

#include <cstdint>
#include <string>
#include <vector>

#include "ui/AppScreen.h"
#include "ui/Fonts.h"

namespace ui {

class EditorScreen : public AppScreen {
public:
  using AppScreen::AppScreen;

  void onEnter() override;
  void onLeave() override;
  bool preventsAutoLock() const override { return true; }

  const std::string& text() const { return text_; }
  size_t cursor() const { return cursor_; }
  bool dirty() const { return dirty_; }

  static constexpr uint32_t kAutosaveSeconds = 3;

protected:
  void draw(Display& display, const Rect& area) override;
  SoftKeys keys() override;
  bool onInput(const Input& input, const Rect& area) override;
  std::vector<Rect> targets(const Rect& area) override;

private:
  enum Style : uint8_t { kBold = 1, kItalic = 2, kCode = 4, kStrike = 8 };
  enum class Deco : uint8_t { None, Bullet, Quote, Rule, Fence, Code };

  struct Cell {
    uint32_t cp;
    uint32_t pos;   // byte offset of the character in the document
    int16_t x;      // from the start of the row's text
    uint8_t w;
    uint8_t style;
  };
  struct Row {
    std::vector<Cell> cells;
    FontSize font = FontSize::Text;
    int height = 0;
    int indent = 0;
    Deco deco = Deco::None;
    bool firstOfLine = true;
    bool lastOfLine = true;
    size_t lineStart = 0;
    int index = 0;      // the row's number within its line
    size_t start = 0;   // the first byte the row stands for
    size_t end = 0;     // the first byte of the next row, or the end of the line
  };
  struct Shown {
    Row row;
    int y;
  };

  void load();
  bool save();
  void edited();

  // The document's lines.
  size_t lineStartOf(size_t pos) const;
  size_t lineEndOf(size_t pos) const;
  bool inCodeBlockAt(size_t lineStart) const;
  bool fenceLine(size_t lineStart) const;

  // The rows of one line, `raw` with every character and no styling (the cursor's line), else styled.
  void layoutLine(size_t lineStart, bool raw, bool inCode, std::vector<Row>& out) const;
  void layoutCells(const Row& base, const char* text, size_t len, size_t offset, const uint8_t* styles,
                   const uint8_t* hidden, std::vector<Row>& out) const;
  void drawRow(Display& display, const Row& row, int x0, int y, int cursorX) const;
  bool rawLine(size_t lineStart) const { return plain_ || lineStart == lineStartOf(cursor_); }
  int cursorRowIn(const std::vector<Row>& rows) const;
  int xOfCursor(const Row& row) const;
  size_t posAtX(const Row& row, int x) const;

  void scrollToCursor(int height);
  void moveVertical(int dir);
  void moveSideways(int dir);
  void insert(const std::string& s);
  void backspace();
  void newline();

  std::string project_, name_;
  std::string text_;
  size_t cursor_ = 0;
  bool loaded_ = false;
  bool plain_ = false;            // .txt and .fountain: no styling
  std::string problemKey_;        // why the document is not edited; empty when it is
  bool dirty_ = false;
  bool saveFailed_ = false;
  uint32_t lastEditSecond_ = 0;
  int stickyX_ = -1;              // the column kept over several vertical moves
  uint32_t version_ = 0;          // counts changes of the text, for the cache below
  mutable size_t codeCacheLine_ = 0;
  mutable bool codeCacheValue_ = false;
  mutable uint32_t codeCacheVersion_ = UINT32_MAX;

  size_t topLine_ = 0;            // the first line on show, and its first row on show
  int topRow_ = 0;
  int textWidth_ = kScreenWidth - 8;
  Rect textArea_;
  std::vector<Shown> shown_;      // the rows as they were drawn last, for taps
};

}  // namespace ui
