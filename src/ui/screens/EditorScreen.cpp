#include "ui/screens/EditorScreen.h"

#include <algorithm>
#include <cstdlib>
#include <string_view>

#include "ui/MdParser.h"
#include "ui/Text.h"

namespace ui {

namespace {

constexpr int kMargin = 4;
constexpr int kHeaderGap = 2;
// A cursor further than this below the top of the view places the view anew around the cursor instead of
// laying out every line in between.
constexpr size_t kScanLimit = 16 * 1024;

void appendUtf8(std::string& out, uint32_t c) {
  if (c < 0x80) {
    out += static_cast<char>(c);
  } else if (c < 0x800) {
    out += static_cast<char>(0xC0 | (c >> 6));
    out += static_cast<char>(0x80 | (c & 0x3F));
  } else if (c < 0x10000) {
    out += static_cast<char>(0xE0 | (c >> 12));
    out += static_cast<char>(0x80 | ((c >> 6) & 0x3F));
    out += static_cast<char>(0x80 | (c & 0x3F));
  } else {
    out += static_cast<char>(0xF0 | (c >> 18));
    out += static_cast<char>(0x80 | ((c >> 12) & 0x3F));
    out += static_cast<char>(0x80 | ((c >> 6) & 0x3F));
    out += static_cast<char>(0x80 | (c & 0x3F));
  }
}

std::string utf8(uint32_t c) {
  std::string s;
  appendUtf8(s, c);
  return s;
}

bool endsWithNoCase(const std::string& s, const char* suffix) {
  const size_t n = std::char_traits<char>::length(suffix);
  if (s.size() < n) return false;
  for (size_t i = 0; i < n; ++i) {
    char a = s[s.size() - n + i], b = suffix[i];
    if (a >= 'A' && a <= 'Z') a = (char)(a - 'A' + 'a');
    if (a != b) return false;
  }
  return true;
}

}  // namespace

// ---- the document ------------------------------------------------------------------------------------------

void EditorScreen::onEnter() {
  const bool same = loaded_ && project_ == session().writerProject && name_ == session().writerDocument;
  // A save that failed: the text in memory is newer than the card's, so it is not read again.
  if (same && dirty_) return;
  // Another document, while the last one has changes the card refused: one more try, and when that fails too
  // the last one stays open (saying "not saved") rather than be replaced and lost.
  if (loaded_ && dirty_ && !same && !save()) {
    session().writerProject = project_;
    session().writerDocument = name_;
    return;
  }
  project_ = session().writerProject;
  name_ = session().writerDocument;
  load();
}

void EditorScreen::onLeave() {
  if (dirty_) save();
}

void EditorScreen::load() {
  text_.clear();
  cursor_ = 0;
  dirty_ = false;
  saveFailed_ = false;
  problemKey_.clear();
  stickyX_ = -1;
  topLine_ = 0;
  topRow_ = 0;
  shown_.clear();
  plain_ = !endsWithNoCase(name_, ".md");
  loaded_ = true;
  ++version_;
  switch (app().documents().load(project_, name_, text_)) {
    case Documents::Result::Ok: break;
    case Documents::Result::Missing: break;   // not on the card (yet): the first save makes it
    case Documents::Result::NoCard: problemKey_ = "writer.no-card"; break;
    case Documents::Result::TooLarge: problemKey_ = "writer.too-large"; break;
    default: problemKey_ = "writer.failed"; break;
  }
  if (!problemKey_.empty()) {
    text_.clear();
    return;
  }
  // Line ends of another system: the panel has no glyph for a carriage return. They go at the first save.
  text_.erase(std::remove(text_.begin(), text_.end(), '\r'), text_.end());
  // Writing goes on where it stopped: at the end. The view follows at the first frame (scrollToCursor).
  cursor_ = text_.size();
  topLine_ = 0;
  topRow_ = 0;
}

bool EditorScreen::save() {
  if (!loaded_ || !problemKey_.empty()) return false;
  saveFailed_ = app().documents().save(project_, name_, text_) != Documents::Result::Ok;
  if (!saveFailed_) dirty_ = false;
  else lastEditSecond_ = state().uptimeSeconds;   // the autosave tries again in three seconds, not every frame
  return !saveFailed_;
}

void EditorScreen::edited() {
  dirty_ = true;
  ++version_;
  lastEditSecond_ = state().uptimeSeconds;
}

size_t EditorScreen::lineStartOf(size_t pos) const {
  if (pos == 0) return 0;
  const size_t p = text_.rfind('\n', std::min(pos, text_.size()) - 1);
  return p == std::string::npos ? 0 : p + 1;
}

size_t EditorScreen::lineEndOf(size_t pos) const {
  const size_t p = text_.find('\n', pos);
  return p == std::string::npos ? text_.size() : p;
}

bool EditorScreen::fenceLine(size_t lineStart) const {
  if (plain_) return false;
  const size_t end = lineEndOf(lineStart);
  return md::isCodeFence(text_.data() + lineStart, end - lineStart);
}

// Whether a line lies inside a ``` block: the fences before it are counted, from the last answer onwards when the
// text has not changed since (a frame asks for the top of the view more than once).
bool EditorScreen::inCodeBlockAt(size_t lineStart) const {
  if (plain_) return false;
  bool in = false;
  size_t p = 0;
  if (codeCacheVersion_ == version_ && codeCacheLine_ <= lineStart) {
    in = codeCacheValue_;
    p = codeCacheLine_;
  }
  while (p < lineStart) {
    if (fenceLine(p)) in = !in;
    p = lineEndOf(p) + 1;
  }
  codeCacheLine_ = lineStart;
  codeCacheValue_ = in;
  codeCacheVersion_ = version_;
  return in;
}

// ---- layout ------------------------------------------------------------------------------------------------

void EditorScreen::layoutCells(const Row& base, const char* text, size_t len, size_t offset, const uint8_t* styles,
                               const uint8_t* hidden, std::vector<Row>& out) const {
  const Font& f = font(base.font);
  const int maxWidth = std::max(20, textWidth_ - base.indent);
  Row row = base;
  row.height = f.lineHeight();
  row.cells.clear();
  int x = 0;
  int lastSpace = -1;
  const std::string_view view(text, len);

  // Ends the row before `nextStart` and starts the next one.
  auto finishRow = [&](size_t nextStart) {
    row.end = nextStart;
    row.lastOfLine = false;
    out.push_back(row);
    row.cells.clear();
    row.index += 1;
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
    const uint8_t style = styles ? styles[at] : 0;
    if (cp == '\t') cp = ' ';
    const int w = f.glyph(cp).advance + ((style & kBold) ? 1 : 0);
    if (x + w > maxWidth && !row.cells.empty() && cp != ' ') {
      if (lastSpace >= 0 && lastSpace + 1 < (int)row.cells.size()) {
        // The word after the last space goes to the next row whole.
        std::vector<Cell> carry(row.cells.begin() + lastSpace + 1, row.cells.end());
        row.cells.resize(lastSpace + 1);
        finishRow(carry.front().pos);
        for (Cell c : carry) {
          c.x = (int16_t)x;
          x += c.w;
          row.cells.push_back(c);
        }
      } else {
        finishRow(offset + at);   // a word longer than a row is broken where it is
      }
    }
    if (cp == ' ') lastSpace = (int)row.cells.size();
    row.cells.push_back({cp, (uint32_t)(offset + at), (int16_t)x, (uint8_t)w, style});
    x += w;   // a space at the end of a row may hang over the edge; it draws nothing
  }
  row.end = base.end;
  row.lastOfLine = true;
  out.push_back(row);
}

void EditorScreen::layoutLine(size_t lineStart, bool raw, bool inCode, std::vector<Row>& out) const {
  out.clear();
  const size_t lineEnd = lineEndOf(lineStart);
  const char* s = text_.data() + lineStart;
  const size_t len = lineEnd - lineStart;
  Row base;
  base.lineStart = lineStart;
  base.start = lineStart;
  base.end = lineEnd;
  base.height = font(FontSize::Text).lineHeight();
  if (raw) {
    layoutCells(base, s, len, lineStart, nullptr, nullptr, out);
    return;
  }

  md::LineInfo info;
  md::parseLine(s, len, &info, inCode);
  switch (info.type) {
    case md::MD_LINE_EMPTY: out.push_back(base); return;
    case md::MD_LINE_HR: base.deco = Deco::Rule; out.push_back(base); return;
    case md::MD_LINE_CODE_FENCE: base.deco = Deco::Fence; out.push_back(base); return;
    case md::MD_LINE_CODE_CONTENT:
      base.deco = Deco::Code;
      base.indent = 10;
      layoutCells(base, s, len, lineStart, nullptr, nullptr, out);
      return;
    default: break;
  }

  uint8_t lineStyle = 0;
  if (info.type == md::MD_LINE_H1 || info.type == md::MD_LINE_H2) base.font = FontSize::Tile;
  if (info.type == md::MD_LINE_H3 || info.type == md::MD_LINE_H4) lineStyle = kBold;
  base.indent = info.indentLevel * 12;
  if (info.type == md::MD_LINE_BULLET) {
    base.deco = Deco::Bullet;
    base.indent += 14;
  }
  if (info.type == md::MD_LINE_BLOCKQUOTE) {
    base.deco = Deco::Quote;
    base.indent += 10;
  }

  // What is shown: the content, and for a numbered item its number as well.
  size_t shownFrom = (size_t)(info.content - s);
  if (info.type == md::MD_LINE_NUMBERED) {
    shownFrom = 0;
    while (shownFrom < len && s[shownFrom] == ' ') ++shownFrom;
  }
  const size_t shift = (size_t)(info.content - s) - shownFrom;   // spans are relative to the content
  const size_t shownLen = len - shownFrom;
  std::vector<uint8_t> styles(shownLen, lineStyle);
  std::vector<uint8_t> hidden(shownLen, 0);
  for (int k = 0; k < info.spanCount; ++k) {
    const md::Span& sp = info.spans[k];
    uint8_t flags = 0;
    if (sp.bold) flags |= kBold;
    if (sp.italic) flags |= kItalic;
    if (sp.code) flags |= kCode;
    if (sp.strikethrough) flags |= kStrike;
    for (size_t i = sp.start; i < sp.end && i + shift < shownLen; ++i) styles[i + shift] |= flags;
    for (size_t i = sp.start - std::min(sp.start, sp.markLen); i < sp.start; ++i)
      if (i + shift < shownLen) hidden[i + shift] = 1;
    for (size_t i = sp.end; i < sp.end + sp.markLen; ++i)
      if (i + shift < shownLen) hidden[i + shift] = 1;
  }
  layoutCells(base, s + shownFrom, shownLen, lineStart + shownFrom, styles.data(), hidden.data(), out);
}

int EditorScreen::cursorRowIn(const std::vector<Row>& rows) const {
  for (int r = (int)rows.size() - 1; r > 0; --r)
    if (cursor_ >= rows[r].start) return r;
  return 0;
}

int EditorScreen::xOfCursor(const Row& row) const {
  for (const Cell& c : row.cells)
    if (c.pos >= cursor_) return c.x;
  return row.cells.empty() ? 0 : row.cells.back().x + row.cells.back().w;
}

size_t EditorScreen::posAtX(const Row& row, int x) const {
  for (const Cell& c : row.cells)
    if (x < c.x + c.w / 2) return c.pos;
  if (row.lastOfLine) return row.end;
  return row.cells.empty() ? row.start : row.cells.back().pos;
}

// Puts the first line and row on show so that the cursor's row is inside `height` pixels: unchanged when it
// is already, moved by the fewest rows when the cursor went just past an edge, and placed anew (the cursor's
// row at the bottom) when the cursor is far away.
void EditorScreen::scrollToCursor(int height) {
  const size_t cursorLine = lineStartOf(cursor_);
  topLine_ = lineStartOf(std::min(topLine_, text_.size()));   // an edit may have moved the top into a line
  std::vector<Row> rows;
  layoutLine(cursorLine, true, false, rows);
  const int cursorRow = cursorRowIn(rows);
  if (cursorLine < topLine_ || (cursorLine == topLine_ && cursorRow < topRow_)) {
    topLine_ = cursorLine;
    topRow_ = cursorRow;
    return;
  }

  if (cursorLine - topLine_ <= kScanLimit) {
    struct Mark {
      size_t line;
      int row;
      int height;
    };
    std::vector<Mark> marks;
    bool inCode = inCodeBlockAt(topLine_);
    size_t ls = topLine_;
    std::vector<Row> lineRows;
    while (ls <= text_.size()) {
      const int from = ls == topLine_ ? topRow_ : 0;
      if (ls == cursorLine) {
        for (int r = std::min(from, cursorRow); r <= cursorRow; ++r) marks.push_back({ls, r, rows[r].height});
        break;
      }
      layoutLine(ls, rawLine(ls), inCode, lineRows);
      for (int r = from; r < (int)lineRows.size(); ++r) marks.push_back({ls, r, lineRows[r].height});
      if (fenceLine(ls)) inCode = !inCode;
      ls = lineEndOf(ls) + 1;
    }
    int sum = 0;
    for (const Mark& m : marks) sum += m.height;
    size_t first = 0;
    while (sum > height && first + 1 < marks.size()) {
      sum -= marks[first].height;
      ++first;
    }
    if (!marks.empty()) {
      topLine_ = marks[first].line;
      topRow_ = marks[first].row;
    }
    return;
  }

  // Far away: the cursor's row at the bottom, and before it what fits.
  int sum = 0;
  int r = cursorRow;
  for (; r >= 0; --r) {
    if (r != cursorRow && sum + rows[r].height > height) break;
    sum += rows[r].height;
  }
  topLine_ = cursorLine;
  if (r >= 0) {
    topRow_ = r + 1;
    return;
  }
  topRow_ = 0;
  size_t ls = cursorLine;
  std::vector<Row> lineRows;
  while (ls > 0) {
    const size_t prev = lineStartOf(ls - 1);
    layoutLine(prev, rawLine(prev), inCodeBlockAt(prev), lineRows);
    int k = (int)lineRows.size() - 1;
    for (; k >= 0; --k) {
      if (sum + lineRows[k].height > height) break;
      sum += lineRows[k].height;
    }
    if (k >= 0) {
      if (k + 1 < (int)lineRows.size()) {
        topLine_ = prev;
        topRow_ = k + 1;
      }
      return;
    }
    topLine_ = prev;
    topRow_ = 0;
    ls = prev;
  }
}

// ---- editing -----------------------------------------------------------------------------------------------

void EditorScreen::insert(const std::string& s) {
  if (text_.size() + s.size() > Documents::kMaxDocumentBytes) return;
  text_.insert(cursor_, s);
  cursor_ += s.size();
  stickyX_ = -1;
  edited();
}

void EditorScreen::backspace() {
  stickyX_ = -1;
  if (cursor_ == 0) return;
  size_t p = cursor_;
  do {
    --p;
  } while (p > 0 && (static_cast<unsigned char>(text_[p]) & 0xC0) == 0x80);
  text_.erase(p, cursor_ - p);
  cursor_ = p;
  edited();
}

void EditorScreen::moveSideways(int dir) {
  stickyX_ = -1;
  if (dir < 0) {
    if (cursor_ == 0) return;
    do {
      --cursor_;
    } while (cursor_ > 0 && (static_cast<unsigned char>(text_[cursor_]) & 0xC0) == 0x80);
    return;
  }
  if (cursor_ >= text_.size()) return;
  ++cursor_;
  while (cursor_ < text_.size() && (static_cast<unsigned char>(text_[cursor_]) & 0xC0) == 0x80) ++cursor_;
}

// The cursor's line becomes the line the cursor goes to, which is shown raw: the column is looked for in the
// raw rows of that line.
void EditorScreen::moveVertical(int dir) {
  const size_t ls = lineStartOf(cursor_);
  std::vector<Row> rows;
  layoutLine(ls, true, false, rows);
  const int r = cursorRowIn(rows);
  const int x = stickyX_ >= 0 ? stickyX_ : xOfCursor(rows[r]);
  if (dir < 0) {
    if (r > 0) {
      cursor_ = posAtX(rows[r - 1], x);
    } else if (ls == 0) {
      cursor_ = 0;
    } else {
      std::vector<Row> prev;
      layoutLine(lineStartOf(ls - 1), true, false, prev);
      cursor_ = posAtX(prev.back(), x);
    }
  } else {
    if (r + 1 < (int)rows.size()) {
      cursor_ = posAtX(rows[r + 1], x);
    } else {
      const size_t le = lineEndOf(ls);
      if (le >= text_.size()) {
        cursor_ = text_.size();
      } else {
        std::vector<Row> next;
        layoutLine(le + 1, true, false, next);
        cursor_ = posAtX(next.front(), x);
      }
    }
  }
  stickyX_ = x;
}

// Enter: a line break, and in a list or a quote the next item; Enter on an empty item ends the list.
void EditorScreen::newline() {
  if (!plain_) {
    const size_t ls = lineStartOf(cursor_);
    const size_t le = lineEndOf(cursor_);
    const std::string_view line(text_.data() + ls, le - ls);
    size_t sp = 0;
    while (sp < line.size() && line[sp] == ' ') ++sp;
    std::string marker;
    size_t markerLen = 0;
    if (sp + 1 < line.size() && (line[sp] == '-' || line[sp] == '*' || line[sp] == '+' || line[sp] == '>') && line[sp + 1] == ' ') {
      marker = std::string(line.substr(sp, 2));
      markerLen = 2;
    } else {
      size_t d = sp;
      while (d < line.size() && line[d] >= '0' && line[d] <= '9') ++d;
      if (d > sp && d - sp < 9 && d + 1 < line.size() && line[d] == '.' && line[d + 1] == ' ') {
        const long n = std::strtol(std::string(line.substr(sp, d - sp)).c_str(), nullptr, 10);
        marker = std::to_string(n + 1) + ". ";
        markerLen = d - sp + 2;
      }
    }
    if (!marker.empty() && cursor_ == le && line.size() == sp + markerLen) {
      // An empty item: the list ends here, the marker goes.
      text_.erase(ls, le - ls);
      cursor_ = ls;
      stickyX_ = -1;
      edited();
      return;
    }
    if (!marker.empty() && cursor_ >= ls + sp + markerLen) {
      insert("\n" + std::string(sp, ' ') + marker);
      return;
    }
  }
  insert("\n");
}

// ---- the screen --------------------------------------------------------------------------------------------

void EditorScreen::drawRow(Display& display, const Row& row, int x0, int y, int cursorX) const {
  const Font& f = font(row.font);
  const int x = x0 + row.indent;
  switch (row.deco) {
    case Deco::Bullet:
      if (row.firstOfLine) display.fillRect({x - 10, y + f.lineHeight() / 2 - 2, 5, 5}, true);
      break;
    case Deco::Quote: display.fillRect({x0 + 1, y, 2, row.height}, true); break;
    case Deco::Rule: display.fillRect({x0, y + row.height / 2, textWidth_, 1}, true); break;
    case Deco::Fence:
      for (int dx = 0; dx < textWidth_; dx += 8) display.fillRect({x0 + dx, y + row.height / 2, 4, 1}, true);
      break;
    case Deco::Code:
      for (int dy = 0; dy < row.height; dy += 4) display.fillRect({x0 + 3, y + dy, 1, 2}, true);
      break;
    case Deco::None: break;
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
  if (cursorX >= 0) {
    const int cx = std::min(x + cursorX, x0 + textWidth_ - 2);
    display.fillRect({cx, y + 1, 2, row.height - 2}, true);
  }
}

void EditorScreen::draw(Display& display, const Rect& area) {
  // Three seconds after the last change the document goes to the card.
  if (dirty_ && problemKey_.empty() && state().uptimeSeconds - lastEditSecond_ >= kAutosaveSeconds) save();

  const Font& small = font(FontSize::Small);
  const Font& body = font(FontSize::Text);
  const std::string right = saveFailed_ ? t().get("writer.not-saved") : dirty_ ? t().get("writer.unsaved") : std::string();
  const int rightWidth = right.empty() ? 0 : text::drawRight(display, small, area.right() - kMargin, area.y, right);
  const std::string where = project_ + "/" + name_;
  text::draw(display, small, area.x + kMargin, area.y,
             text::ellipsize(small, where, area.w - 2 * kMargin - rightWidth - (rightWidth ? 6 : 0)));
  int y = area.y + small.lineHeight() + kHeaderGap;
  display.fillRect({area.x, y, area.w, 1}, true);
  y += 1 + kHeaderGap;
  textArea_ = {area.x, y, area.w, area.bottom() - y};
  textWidth_ = area.w - 2 * kMargin;
  shown_.clear();

  if (!problemKey_.empty()) {
    const std::string why = t().get(problemKey_.c_str());
    int ty = textArea_.y + 8;
    for (std::string_view line : text::wrap(body, why, area.w - 16)) {
      text::draw(display, body, area.x + 8, ty, line);
      ty += body.lineHeight();
    }
    return;
  }

  scrollToCursor(textArea_.h);
  const size_t cursorLine = lineStartOf(cursor_);
  size_t ls = topLine_;
  bool inCode = inCodeBlockAt(ls);
  int ry = textArea_.y;
  bool first = true;
  std::vector<Row> rows;
  while (ry < textArea_.bottom()) {
    const bool raw = rawLine(ls);
    layoutLine(ls, raw, inCode, rows);
    const int cursorRow = ls == cursorLine ? cursorRowIn(rows) : -1;
    for (int r = first ? std::min(topRow_, (int)rows.size() - 1) : 0; r < (int)rows.size(); ++r) {
      if (ry + rows[r].height > textArea_.bottom()) {
        ry = textArea_.bottom();
        break;
      }
      drawRow(display, rows[r], area.x + kMargin, ry, r == cursorRow ? xOfCursor(rows[r]) : -1);
      shown_.push_back({rows[r], ry});
      ry += rows[r].height;
    }
    first = false;
    if (fenceLine(ls)) inCode = !inCode;
    const size_t le = lineEndOf(ls);
    if (le >= text_.size()) break;
    ls = le + 1;
  }
}

SoftKeys EditorScreen::keys() {
  SoftKeys keys;
  keys.back = t().get("key.close");
  if (problemKey_.empty()) keys.action = t().get("key.save");
  return keys;
}

std::vector<Rect> EditorScreen::targets(const Rect& area) {
  (void)area;
  if (!problemKey_.empty() || textArea_.empty()) return {};
  return {textArea_};
}

bool EditorScreen::onInput(const Input& input, const Rect& area) {
  if (input.kind == Input::Kind::Touch) {
    if (!problemKey_.empty()) return false;
    for (const Shown& s : shown_) {
      if (input.y >= s.y && input.y < s.y + s.row.height) {
        cursor_ = posAtX(s.row, input.x - (area.x + kMargin + s.row.indent));
        stickyX_ = -1;
        return true;
      }
    }
    return false;
  }
  // The soft keys: Close saves and goes back (it stays when the card refuses, so the text is not left behind),
  // Save saves. Without a document there is only Close.
  if (input.isKey(Key::Back) && (input.softKey || !problemKey_.empty())) {
    if (dirty_ && !save()) return true;
    nav().back();
    return true;
  }
  if (input.isKey(Key::Select) && input.softKey) {
    save();
    return true;
  }
  if (!problemKey_.empty()) return false;

  if (input.kind == Input::Kind::Text) {
    uint32_t c = input.character;
    if (c == '\t') c = ' ';
    // Only what the panel can draw; anything else is not taken, as on the compose page.
    if (c >= 0x20 && c != 0x7F && font(FontSize::Text).find(c) != nullptr) insert(utf8(c));
    return true;
  }
  if (input.kind != Input::Kind::Key) return false;
  switch (input.key) {
    case Key::Back: backspace(); return true;
    case Key::Select: newline(); return true;
    case Key::Up: moveVertical(-1); return true;
    case Key::Down: moveVertical(1); return true;
    case Key::Left: moveSideways(-1); return true;
    case Key::Right: moveSideways(1); return true;
    default: return false;
  }
}

}  // namespace ui
