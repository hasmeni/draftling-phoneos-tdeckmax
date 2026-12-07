#include "ui/screens/ReaderScreen.h"

#include <algorithm>
#include <cctype>
#include <string_view>

#include "ui/MdParser.h"
#include "ui/PageTitle.h"
#include "ui/Text.h"

namespace ui {

namespace {

constexpr int kMargin = 4;
enum : uint8_t { kBold = 1, kItalic = 2, kStrike = 4 };
enum : uint8_t { kDecoNone, kDecoBullet, kDecoQuote, kDecoRule, kDecoCode };

std::string utf8(uint32_t c) {
  std::string s;
  if (c < 0x80) {
    s += (char)c;
  } else if (c < 0x800) {
    s += (char)(0xC0 | (c >> 6));
    s += (char)(0x80 | (c & 0x3F));
  } else if (c < 0x10000) {
    s += (char)(0xE0 | (c >> 12));
    s += (char)(0x80 | ((c >> 6) & 0x3F));
    s += (char)(0x80 | (c & 0x3F));
  } else {
    s += (char)(0xF0 | (c >> 18));
    s += (char)(0x80 | ((c >> 12) & 0x3F));
    s += (char)(0x80 | ((c >> 6) & 0x3F));
    s += (char)(0x80 | (c & 0x3F));
  }
  return s;
}

bool endsWithNoCase(const std::string& s, const char* suffix) {
  const size_t n = std::char_traits<char>::length(suffix);
  if (s.size() < n) return false;
  for (size_t i = 0; i < n; ++i)
    if (std::tolower((unsigned char)s[s.size() - n + i]) != suffix[i]) return false;
  return true;
}

size_t lineEndAt(const std::string& s, size_t pos) {
  const size_t p = s.find('\n', pos);
  return p == std::string::npos ? s.size() : p;
}

}  // namespace

// ---- the library -------------------------------------------------------------------------------------------

void ReaderScreen::onEnter() {
  mode_ = Mode::Library;
  stale_ = true;
  problem_.clear();
}

void ReaderScreen::onLeave() { closeBook(); }

void ReaderScreen::closeBook() {
  if (!app().library().isOpen()) return;
  if (!pages_.empty()) app().library().setPosition(chapter_, (uint32_t)pages_[page_].offset);
  app().library().close();
  text_.clear();
  text_.shrink_to_fit();
  pages_.clear();
}

std::string ReaderScreen::translate(const std::string& why) {
  if (why.compare(0, 7, "reader.") == 0 || why.compare(0, 7, "writer.") == 0) return t().get(why.c_str());
  return why;   // the EPUB code's own words
}

void ReaderScreen::rebuildLibrary() {
  if (!stale_ && !noCard_) return;
  stale_ = false;
  noCard_ = !app().library().list(books_);
  std::vector<ListItem> items;
  for (const BookEntry& b : books_) items.push_back({b.name, true});
  list_.setItems(std::move(items));
}

void ReaderScreen::openBook(const std::string& name) {
  std::string why;
  Library& lib = app().library();
  if (!lib.open(name, why)) {
    problem_ = translate(why);
    return;
  }
  problem_.clear();
  plain_ = !endsWithNoCase(name, ".md") && !endsWithNoCase(name, ".epub");   // a .txt book: as it is
  title_ = lib.title();
  if (loadChapter(lib.savedChapter(), lib.savedOffset())) mode_ = Mode::Page;
}

bool ReaderScreen::loadChapter(int chapter, uint32_t offset, bool atEnd) {
  std::string why;
  if (!app().library().chapterText(chapter, text_, why)) {
    problem_ = translate(why);
    closeBook();
    mode_ = Mode::Library;
    return false;
  }
  chapter_ = chapter;
  pages_.clear();
  page_ = 0;
  pagedHeight_ = 0;   // the pages are made at the next frame, for the height there is
  wantOffset_ = offset;
  wantLast_ = atEnd;
  return true;
}

// ---- layout ------------------------------------------------------------------------------------------------

void ReaderScreen::layoutCells(const Row& base, const char* s, size_t len, size_t offset, const uint8_t* styles,
                               const uint8_t* hidden, std::vector<Row>& out) const {
  const Font& f = font(base.font);
  const int maxWidth = std::max(20, textWidth_ - base.indent);
  Row row = base;
  row.height = f.lineHeight();
  row.cells.clear();
  row.start = offset;
  int x = 0;
  int lastSpace = -1;
  const std::string_view view(s, len);
  auto finish = [&](size_t nextStart) {
    out.push_back(row);
    row.cells.clear();
    row.firstOfLine = false;
    row.start = nextStart;
    x = 0;
    lastSpace = -1;
  };
  size_t i = 0;
  while (i < len) {
    const size_t at = i;
    uint32_t cp = text::decode(view, i);
    if (hidden && hidden[at]) continue;
    if (cp == '\t') cp = ' ';
    const uint8_t style = styles ? styles[at] : 0;
    const int w = f.glyph(cp).advance + ((style & kBold) ? 1 : 0);
    if (x + w > maxWidth && !row.cells.empty() && cp != ' ') {
      if (lastSpace >= 0 && lastSpace + 1 < (int)row.cells.size()) {
        std::vector<Cell> carry(row.cells.begin() + lastSpace + 1, row.cells.end());
        row.cells.resize((size_t)lastSpace + 1);
        finish(carry.front().pos);
        for (Cell c : carry) {
          c.x = (int16_t)x;
          x += c.w;
          row.cells.push_back(c);
        }
      } else {
        finish(offset + at);
      }
    }
    if (cp == ' ') {
      if (row.cells.empty() && !row.firstOfLine) continue;   // no space at the start of a wrapped row
      lastSpace = (int)row.cells.size();
    }
    row.cells.push_back({cp, (uint32_t)(offset + at), (int16_t)x, (uint8_t)w, style});
    x += w;
  }
  out.push_back(row);
}

void ReaderScreen::layoutLine(size_t lineStart, size_t lineEnd, bool inCode, std::vector<Row>& out) const {
  out.clear();
  const char* s = text_.data() + lineStart;
  const size_t len = lineEnd - lineStart;
  Row base;
  base.start = lineStart;
  base.height = font(FontSize::Text).lineHeight();
  if (plain_) {
    if (len == 0) {
      out.push_back(base);
      return;
    }
    layoutCells(base, s, len, lineStart, nullptr, nullptr, out);
    return;
  }
  md::LineInfo info;
  md::parseLine(s, len, &info, inCode);
  switch (info.type) {
    case md::MD_LINE_EMPTY:
      base.height /= 2;   // a paragraph break: half a line
      out.push_back(base);
      return;
    case md::MD_LINE_HR: base.deco = kDecoRule; out.push_back(base); return;
    case md::MD_LINE_CODE_FENCE: base.height /= 2; out.push_back(base); return;
    case md::MD_LINE_CODE_CONTENT:
      base.deco = kDecoCode;
      base.indent = 8;
      layoutCells(base, s, len, lineStart, nullptr, nullptr, out);
      return;
    default: break;
  }
  // An image of the book is a line of its own, "![alt](path)": it is shown as a word, not drawn.
  if (len >= 4 && s[0] == '!' && s[1] == '[' && s[len - 1] == ')') {
    static const char kImage[] = "[image]";
    layoutCells(base, kImage, sizeof(kImage) - 1, lineStart, nullptr, nullptr, out);
    for (Row& r : out) r.start = lineStart;
    return;
  }
  uint8_t lineStyle = 0;
  if (info.type == md::MD_LINE_H1 || info.type == md::MD_LINE_H2) base.font = FontSize::Tile;
  if (info.type == md::MD_LINE_H3 || info.type == md::MD_LINE_H4) lineStyle = kBold;
  base.indent = std::min(info.indentLevel, 3) * 12;
  if (info.type == md::MD_LINE_BULLET) {
    base.deco = kDecoBullet;
    base.indent += 14;
  }
  if (info.type == md::MD_LINE_BLOCKQUOTE) {
    base.deco = kDecoQuote;
    base.indent += 10;
  }
  size_t from = (size_t)(info.content - s);
  if (info.type == md::MD_LINE_NUMBERED) {
    from = 0;
    while (from < len && (s[from] == ' ' || s[from] == '\t')) ++from;
  }
  const size_t shift = (size_t)(info.content - s) - from;
  const size_t n = len - from;
  std::vector<uint8_t> styles(n, lineStyle), hidden(n, 0);
  for (int k = 0; k < info.spanCount; ++k) {
    const md::Span& sp = info.spans[k];
    uint8_t flags = 0;
    if (sp.bold) flags |= kBold;
    if (sp.italic) flags |= kItalic;
    if (sp.strikethrough) flags |= kStrike;
    for (size_t i = sp.start; i < sp.end && i + shift < n; ++i) styles[i + shift] |= flags;
    for (size_t i = sp.start - std::min(sp.start, sp.markLen); i < sp.start; ++i)
      if (i + shift < n) hidden[i + shift] = 1;
    for (size_t i = sp.end; i < sp.end + sp.markLen; ++i)
      if (i + shift < n) hidden[i + shift] = 1;
  }
  // A backslash before a punctuation mark only keeps it from being markup.
  for (size_t i = 0; i + 1 < n; ++i)
    if (s[from + i] == '\\' && std::ispunct((unsigned char)s[from + i + 1])) hidden[i] = 1;
  layoutCells(base, s + from, n, lineStart + from, styles.data(), hidden.data(), out);
  out.front().start = lineStart;
}

// The pages of the chapter for `height` pixels: where each starts, and whether it starts inside a code block.
void ReaderScreen::paginate(int height) {
  pages_.clear();
  pages_.push_back({0, false});
  bool inCode = false;
  int y = 0;
  std::vector<Row> rows;
  size_t ls = 0;
  while (ls <= text_.size()) {
    const size_t le = lineEndAt(text_, ls);
    layoutLine(ls, le, inCode, rows);
    for (const Row& r : rows) {
      if (y > 0 && y + r.height > height) {
        pages_.push_back({r.start, inCode});
        y = 0;
      }
      if (y == 0 && r.cells.empty() && r.deco == kDecoNone && pages_.size() > 1) continue;   // no gap at a page top
      y += r.height;
    }
    if (!plain_ && md::isCodeFence(text_.data() + ls, le - ls)) inCode = !inCode;
    if (le >= text_.size()) break;
    ls = le + 1;
  }
  pagedHeight_ = height;
  page_ = 0;
  if (wantLast_) {
    page_ = pages_.size() - 1;
  } else {
    for (size_t p = 0; p < pages_.size(); ++p)
      if (pages_[p].offset <= wantOffset_) page_ = p;
  }
  wantLast_ = false;
}

void ReaderScreen::drawRow(Display& display, const Row& row, int x0, int y) const {
  const Font& f = font(row.font);
  const int x = x0 + row.indent;
  switch (row.deco) {
    case kDecoBullet:
      if (row.firstOfLine) display.fillRect({x - 10, y + f.lineHeight() / 2 - 2, 5, 5}, true);
      break;
    case kDecoQuote: display.fillRect({x0 + 1, y, 2, row.height}, true); break;
    case kDecoRule: display.fillRect({x0 + 20, y + row.height / 2, textWidth_ - 40, 1}, true); break;
    case kDecoCode:
      for (int dy = 0; dy < row.height; dy += 4) display.fillRect({x0 + 2, y + dy, 1, 2}, true);
      break;
    default: break;
  }
  for (const Cell& c : row.cells) {
    const int cx = x + c.x;
    if (c.cp != ' ') {
      const std::string s = utf8(c.cp);
      text::draw(display, f, cx, y, s);
      if (c.style & kBold) text::draw(display, f, cx + 1, y, s);
    }
    if (c.style & kItalic)
      for (int px = 0; px < c.w; px += 2) display.setPixel(cx + px, y + f.ascent + 2, true);
    if (c.style & kStrike) display.fillRect({cx, y + f.ascent - f.capHeight / 2, c.w, 1}, true);
  }
}

// ---- the screen --------------------------------------------------------------------------------------------

void ReaderScreen::draw(Display& display, const Rect& area) {
  const Font& small = font(FontSize::Small);
  const Font& body = font(FontSize::Text);

  if (mode_ == Mode::Page) {
    textWidth_ = area.w - 2 * kMargin;
    const int pages = std::max<int>(1, (int)pages_.size());
    const std::string where =
        t().get("reader.position", {{"chapter", chapter_ + 1}, {"chapters", app().library().chapterCount()},
                                    {"page", (int)page_ + 1}, {"pages", pagedHeight_ ? pages : 0}});
    const int whereWidth = text::drawRight(display, small, area.right() - kMargin, area.y, where);
    text::draw(display, small, area.x + kMargin, area.y,
               text::ellipsize(small, title_, area.w - 2 * kMargin - whereWidth - 6));
    int y = area.y + small.lineHeight() + 2;
    display.fillRect({area.x, y, area.w, 1}, true);
    y += 3;
    pageArea_ = {area.x, y, area.w, area.bottom() - y};
    if (pagedHeight_ != pageArea_.h || pages_.empty()) paginate(pageArea_.h);

    const PageStart start = pages_[page_];
    const size_t limit = page_ + 1 < pages_.size() ? pages_[page_ + 1].offset : text_.size() + 1;
    bool inCode = start.inCode;
    size_t ls = start.offset == 0 ? 0 : text_.rfind('\n', start.offset - 1);
    ls = (start.offset == 0 || ls == std::string::npos) ? 0 : ls + 1;
    int ry = pageArea_.y;
    std::vector<Row> rows;
    bool firstRow = true;
    while (ls <= text_.size()) {
      const size_t le = lineEndAt(text_, ls);
      layoutLine(ls, le, inCode, rows);
      for (const Row& r : rows) {
        if (r.start < start.offset) continue;   // the rows of the line that belong to the page before
        if (r.start >= limit && !firstRow) break;
        if (ry + r.height > pageArea_.bottom()) break;
        if (firstRow && r.cells.empty() && r.deco == kDecoNone && page_ > 0) continue;
        drawRow(display, r, area.x + kMargin, ry);
        ry += r.height;
        firstRow = false;
      }
      if (!plain_ && md::isCodeFence(text_.data() + ls, le - ls)) inCode = !inCode;
      if (le >= text_.size() || le + 1 >= limit || ry >= pageArea_.bottom()) break;
      ls = le + 1;
    }
    // The last page of the last chapter says so, so that a missing next page is not taken for a fault.
    if (page_ + 1 == pages_.size() && chapter_ + 1 >= app().library().chapterCount()) {
      const std::string end = t().get("reader.end");
      if (ry + body.lineHeight() + 6 <= pageArea_.bottom())
        text::drawCentered(display, small, pageArea_, ry + 6, end);
    }
    return;
  }

  if (mode_ == Mode::Contents) {
    int y = area.y + drawPageTitle(display, area, t().get("reader.contents"));
    list_.draw(display, {area.x, y, area.w, area.bottom() - y});
    return;
  }

  rebuildLibrary();
  int y = area.y + drawPageTitle(display, area, t().get("reader.title"));
  if (!problem_.empty()) {
    for (std::string_view line : text::wrap(small, problem_, area.w - 8)) {
      text::draw(display, small, area.x + 4, y, line);
      y += small.lineHeight();
    }
    y += 2;
  }
  if (noCard_ || books_.empty()) {
    int ty = y + 6;
    for (std::string_view line : text::wrap(body, t().get(noCard_ ? "writer.no-card" : "reader.empty-library"), area.w - 16)) {
      if (ty + body.lineHeight() > area.bottom()) break;
      text::draw(display, body, area.x + 8, ty, line);
      ty += body.lineHeight();
    }
    return;
  }
  list_.draw(display, {area.x, y, area.w, area.bottom() - y});
}

SoftKeys ReaderScreen::keys() {
  SoftKeys keys;
  keys.back = t().get("key.back");
  if (mode_ == Mode::Page) {
    keys.action = t().get("key.contents");
    return keys;
  }
  if (mode_ == Mode::Library && (noCard_ || books_.empty())) return keys;
  keys.scroll = list_.count() > 1;
  keys.action = t().get("key.open");
  return keys;
}

std::vector<Rect> ReaderScreen::targets(const Rect& area) {
  if (mode_ == Mode::Page) {
    if (pageArea_.empty()) return {};
    const int half = pageArea_.w / 2;
    return {{pageArea_.x, pageArea_.y, half, pageArea_.h}, {pageArea_.x + half, pageArea_.y, pageArea_.w - half, pageArea_.h}};
  }
  if (mode_ == Mode::Library) {
    rebuildLibrary();
    if (noCard_ || books_.empty()) return {};
  }
  const int top = pageTitleHeight(area, t().get(mode_ == Mode::Contents ? "reader.contents" : "reader.title"));
  return list_.targets({area.x, area.y + top, area.w, area.h - top});
}

void ReaderScreen::nextPage() {
  if (page_ + 1 < pages_.size()) {
    ++page_;
  } else if (chapter_ + 1 < app().library().chapterCount()) {
    loadChapter(chapter_ + 1, 0);
  }
  if (!pages_.empty()) app().library().setPosition(chapter_, (uint32_t)pages_[page_].offset);
}

void ReaderScreen::previousPage() {
  if (page_ > 0) {
    --page_;
  } else if (chapter_ > 0) {
    loadChapter(chapter_ - 1, 0, true);
  }
  if (!pages_.empty()) app().library().setPosition(chapter_, (uint32_t)pages_[page_].offset);
}

bool ReaderScreen::onInput(const Input& input, const Rect& area) {
  if (mode_ == Mode::Page) {
    if (input.kind == Input::Kind::Touch) {
      if (!pageArea_.contains(input.x, input.y)) return false;
      if (input.x >= pageArea_.x + pageArea_.w / 2) nextPage();
      else previousPage();
      return true;
    }
    if (input.isKey(Key::Back)) {
      closeBook();
      mode_ = Mode::Library;
      stale_ = true;
      return true;
    }
    if (input.isKey(Key::Select) && input.softKey) {
      std::vector<ListItem> items;
      for (int c = 0; c < app().library().chapterCount(); ++c) {
        std::string name = app().library().chapterTitle(c);
        if (name.empty()) name = t().get("reader.chapter-n", {{"n", c + 1}});
        items.push_back({name, true});
      }
      list_.setItems(std::move(items));
      list_.select((size_t)chapter_);
      mode_ = Mode::Contents;
      return true;
    }
    if (input.isKey(Key::Down) || input.isKey(Key::Select) || input.isKey(Key::Right) ||
        (input.kind == Input::Kind::Text && input.character == ' ')) {
      nextPage();
      return true;
    }
    if (input.isKey(Key::Up) || input.isKey(Key::Left)) {
      previousPage();
      return true;
    }
    return input.kind == Input::Kind::Text;   // other letters do nothing on a page
  }

  const int top = pageTitleHeight(area, t().get(mode_ == Mode::Contents ? "reader.contents" : "reader.title"));
  const Rect listRect{area.x, area.y + top, area.w, area.h - top};

  if (mode_ == Mode::Contents) {
    if (input.isKey(Key::Back)) {
      mode_ = Mode::Page;
      return true;
    }
    bool chosen = false;
    const bool used = list_.handle(input, listRect, &chosen);
    if (chosen && loadChapter((int)list_.selected(), 0)) {
      mode_ = Mode::Page;
      app().library().setPosition(chapter_, 0);
    }
    return used;
  }

  if (input.isKey(Key::Back)) {
    nav().back();
    return true;
  }
  rebuildLibrary();
  if (noCard_ || books_.empty()) return false;
  bool chosen = false;
  const bool used = list_.handle(input, listRect, &chosen);
  if (chosen && list_.selected() < books_.size()) openBook(books_[list_.selected()].name);
  return used;
}

}  // namespace ui
