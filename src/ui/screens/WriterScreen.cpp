#include "ui/screens/WriterScreen.h"

#include <string_view>

#include "ui/Fonts.h"
#include "ui/PageTitle.h"
#include "ui/Text.h"

namespace ui {

namespace {

bool nameChar(uint32_t c) {
  return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '-' || c == '_';
}

const char* problemOf(Documents::Result r) {
  switch (r) {
    case Documents::Result::NoCard: return "writer.no-card";
    case Documents::Result::Exists: return "writer.exists";
    case Documents::Result::BadName: return "writer.bad-name";
    case Documents::Result::TooLarge: return "writer.too-large";
    case Documents::Result::Missing:
    case Documents::Result::Failed: return "writer.failed";
    case Documents::Result::Ok: break;
  }
  return "";
}

}  // namespace

void WriterScreen::onEnter() {
  // Back from the editor lands on the list it was opened from; a name half typed is not kept.
  if (mode_ == Mode::NameProject) mode_ = Mode::Projects;
  if (mode_ == Mode::NameDocument) mode_ = Mode::Documents;
  if (mode_ == Mode::Format) mode_ = Mode::Projects;   // a confirmation is never left standing
  formatStep_ = 0;
  formatting_ = false;
  typed_.clear();
  problemKey_.clear();
  stale_ = true;   // the editor may have made a document, the web page may have changed the card
}

std::string WriterScreen::title() {
  switch (mode_) {
    case Mode::Projects: return t().get("writer.projects");
    case Mode::Documents: return project_;
    case Mode::NameProject: return t().get("writer.name-project");
    case Mode::NameDocument: return t().get("writer.name-document");
    case Mode::Format: return t().get("writer.format-title");
  }
  return std::string();
}

// The format runs one pass after the page that says "Formatting" is on the panel: it blocks the loop for up to a
// minute or two, and the person must see why the device does not answer.
void WriterScreen::onTick() {
  if (!formatting_ || !formatDrawn_) return;
  const bool ok = app().formatCard();
  formatting_ = false;
  formatDrawn_ = false;
  formatStep_ = 0;
  mode_ = Mode::Projects;
  stale_ = true;
  noCard_ = false;
  list_.resetSelection();
  problemKey_ = ok ? "writer.formatted" : "writer.format-failed";
}

// The card is listed when the page is entered, when the list changes (another mode, a new document), and while
// there is no card (once a frame, about once a second, so that a card pushed in appears); not at every key.
void WriterScreen::rebuild() {
  if (!stale_ && !noCard_) return;
  stale_ = false;
  Documents& docs = app().documents();
  rows_.clear();
  noCard_ = false;
  std::vector<ListItem> items;
  if (mode_ == Mode::Projects) {
    const Documents::Result r = docs.listProjects(rows_);
    if (r != Documents::Result::Ok) {
      noCard_ = true;
      list_.setItems({});
      return;
    }
    if (rows_.empty()) rows_.push_back(Documents::kDefaultProject);   // Draftling's first project
    for (const std::string& name : rows_) items.push_back({name, true});
    items.push_back({t().get("writer.new-project"), false});
  } else if (mode_ == Mode::Documents) {
    std::vector<FileEntry> entries;
    if (docs.listDocuments(project_, entries) != Documents::Result::Ok) {
      noCard_ = true;
      list_.setItems({});
      return;
    }
    for (const FileEntry& e : entries) {
      rows_.push_back(e.name);
      items.push_back({e.name, true});
    }
    items.push_back({t().get("writer.new-document"), false});
  }
  list_.setItems(std::move(items));
}

Rect WriterScreen::listArea(const Rect& area) {
  int top = pageTitleHeight(area, title());
  if (!problemKey_.empty()) top += font(FontSize::Small).lineHeight() + 2;
  return {area.x, area.y + top, area.w, area.h - top};
}

void WriterScreen::draw(Display& display, const Rect& area) {
  if (mode_ == Mode::Projects || mode_ == Mode::Documents) rebuild();
  const Font& small = font(FontSize::Small);
  const Font& body = font(FontSize::Text);
  int y = area.y + drawPageTitle(display, area, title());
  if (!problemKey_.empty()) {
    text::draw(display, small, area.x + 4, y, text::ellipsize(small, t().get(problemKey_.c_str()), area.w - 8));
    y += small.lineHeight() + 2;
  }

  if (mode_ == Mode::Format) {
    const char* key = formatting_ ? "writer.formatting" : formatStep_ == 1 ? "writer.format-warn" : "writer.format-confirm";
    const std::string words = t().get(key);
    int ty = y + 8;
    for (std::string_view line : text::wrap(body, words, area.w - 16)) {
      if (ty + body.lineHeight() > area.bottom()) break;
      text::draw(display, body, area.x + 8, ty, line);
      ty += body.lineHeight();
    }
    if (formatting_) formatDrawn_ = true;
    return;
  }

  if (mode_ == Mode::NameProject || mode_ == Mode::NameDocument) {
    // The name with a bar after it as the cursor, then what an empty name becomes and the rule for names.
    y += 6;
    text::draw(display, body, area.x + 6, y, text::ellipsize(body, typed_ + "_", area.w - 12));
    y += body.lineHeight() + 2;
    display.fillRect({area.x + 4, y, area.w - 8, 1}, true);
    y += 6;
    const std::string suggestion = mode_ == Mode::NameDocument ? app().documents().freeDocumentName(project_) : std::string();
    const std::string hint = mode_ == Mode::NameDocument
                                 ? t().get("writer.name-hint-document", {{"name", suggestion.c_str()}})
                                 : t().get("writer.name-hint-project");
    for (std::string_view line : text::wrap(small, hint, area.w - 12)) {
      if (y + small.lineHeight() > area.bottom()) break;
      text::draw(display, small, area.x + 6, y, line);
      y += small.lineHeight();
    }
    return;
  }

  if (noCard_) {
    const std::string none = t().get("writer.no-card");
    int ty = y + 8;
    for (std::string_view line : text::wrap(body, none, area.w - 16)) {
      text::draw(display, body, area.x + 8, ty, line);
      ty += body.lineHeight();
    }
    return;
  }
  list_.draw(display, listArea(area));
}

SoftKeys WriterScreen::keys() {
  SoftKeys keys;
  if (mode_ == Mode::NameProject || mode_ == Mode::NameDocument) {
    keys.back = t().get(typed_.empty() ? "key.back" : "key.delete");
    keys.action = t().get("key.create");
    return keys;
  }
  if (mode_ == Mode::Format) {
    if (formatting_) return keys;   // nothing answers while the card is formatted
    keys.back = t().get("key.back");
    keys.action = t().get("key.erase");
    return keys;
  }
  keys.back = t().get("key.back");
  if (noCard_) {
    if (app().canFormatCard()) keys.action = t().get("key.format");
    return keys;
  }
  keys.scroll = list_.count() > 1;
  keys.action = t().get("key.open");
  return keys;
}

std::vector<Rect> WriterScreen::targets(const Rect& area) {
  if (mode_ != Mode::Projects && mode_ != Mode::Documents) return {};
  rebuild();
  if (noCard_) return {};
  return list_.targets(listArea(area));
}

void WriterScreen::choose(size_t row) {
  problemKey_.clear();
  stale_ = true;
  if (row >= rows_.size()) {   // the last row: a new one
    mode_ = mode_ == Mode::Projects ? Mode::NameProject : Mode::NameDocument;
    typed_.clear();
    return;
  }
  if (mode_ == Mode::Projects) {
    project_ = rows_[row];
    mode_ = Mode::Documents;
    list_.resetSelection();
    return;
  }
  openDocument(rows_[row]);
}

void WriterScreen::openDocument(const std::string& name) {
  session().writerProject = project_;
  session().writerDocument = name;
  nav().open(screen::kEditor);
}

void WriterScreen::confirmName() {
  Documents& docs = app().documents();
  stale_ = true;
  if (mode_ == Mode::NameProject) {
    std::vector<std::string> projects;
    docs.listProjects(projects);
    std::string name = typed_;
    if (name.empty()) {
      name = Documents::kDefaultProject;
      for (int n = 2; n < 100; ++n) {
        bool taken = false;
        for (const std::string& p : projects) taken = taken || safeEqual(p, name);
        if (!taken) break;
        name = "Project-" + std::to_string(n);
      }
    }
    if (!Documents::validProjectName(name)) {
      problemKey_ = "writer.bad-name";
      return;
    }
    for (const std::string& p : projects)
      if (safeEqual(p, name)) {
        problemKey_ = "writer.exists";
        return;
      }
    // The folder is made with the project's first document.
    project_ = name;
    mode_ = Mode::Documents;
    typed_.clear();
    problemKey_.clear();
    list_.resetSelection();
    return;
  }
  const std::string name = typed_.empty() ? docs.freeDocumentName(project_) : Documents::withEnding(typed_);
  const Documents::Result r = docs.create(project_, name);
  if (r != Documents::Result::Ok) {
    problemKey_ = problemOf(r);
    return;
  }
  mode_ = Mode::Documents;
  typed_.clear();
  problemKey_.clear();
  openDocument(name);
}

bool WriterScreen::safeEqual(const std::string& a, const std::string& b) {
  if (a.size() != b.size()) return false;
  for (size_t i = 0; i < a.size(); ++i) {
    char x = a[i], y = b[i];
    if (x >= 'A' && x <= 'Z') x = (char)(x - 'A' + 'a');
    if (y >= 'A' && y <= 'Z') y = (char)(y - 'A' + 'a');
    if (x != y) return false;
  }
  return true;
}

bool WriterScreen::onInput(const Input& input, const Rect& area) {
  if (mode_ == Mode::Format) {
    if (formatting_) return true;
    // Two confirmations with Enter (or the soft key Erase); Back, or any other key, leaves without touching the card.
    if (input.isKey(Key::Select)) {
      if (formatStep_ == 1) {
        formatStep_ = 2;
      } else {
        formatting_ = true;
        formatDrawn_ = false;
      }
      return true;
    }
    mode_ = Mode::Projects;
    formatStep_ = 0;
    stale_ = true;
    return true;
  }

  if (mode_ == Mode::NameProject || mode_ == Mode::NameDocument) {
    if (input.kind == Input::Kind::Text) {
      const size_t limit = mode_ == Mode::NameProject ? Documents::kMaxProjectName : Documents::kMaxDocumentName - 3;
      const bool dotOk = mode_ == Mode::NameDocument && input.character == '.';
      if ((nameChar(input.character) || dotOk) && typed_.size() < limit) typed_ += (char)input.character;
      problemKey_.clear();
      return true;
    }
    if (input.isKey(Key::Back)) {
      if (typed_.empty()) {
        mode_ = mode_ == Mode::NameProject ? Mode::Projects : Mode::Documents;
        stale_ = true;
        problemKey_.clear();
      } else {
        typed_.pop_back();
      }
      return true;
    }
    if (input.isKey(Key::Select)) {
      confirmName();
      return true;
    }
    return false;
  }

  if (input.isKey(Key::Back)) {
    problemKey_.clear();
    stale_ = true;
    if (mode_ == Mode::Documents) {
      mode_ = Mode::Projects;
      list_.resetSelection();
    } else {
      nav().back();
    }
    return true;
  }
  rebuild();
  if (noCard_) {
    if (input.isKey(Key::Select) && app().canFormatCard()) {
      mode_ = Mode::Format;
      formatStep_ = 1;
      problemKey_.clear();
      return true;
    }
    return false;
  }
  bool chosen = false;
  const bool used = list_.handle(input, listArea(area), &chosen);
  if (chosen) choose(list_.selected());
  return used;
}

}  // namespace ui
