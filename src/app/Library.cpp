#include "Library.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>

#include "SafePath.h"

namespace {

std::string lower(std::string s) {
  for (char& c : s) c = (char)std::tolower((unsigned char)c);
  return s;
}

}  // namespace

bool Library::isBook(const std::string& name) {
  return safepath::endsWith(name.c_str(), ".epub") || safepath::endsWith(name.c_str(), ".txt") ||
         safepath::endsWith(name.c_str(), ".md");
}

bool Library::list(std::vector<BookEntry>& out) {
  out.clear();
  if (!store_) return false;
  std::vector<FileEntry> files;
  if (!store_->list(kFolder, files)) {
    std::vector<FileEntry> root;
    if (!store_->list("/", root)) return false;
    // A readable card without the folder: make it, so the file manager shows where books go.
    store_->makeDirectory(kFolder);
    return true;
  }
  for (const FileEntry& f : files) {
    if (f.isDir || !isBook(f.name)) continue;
    BookEntry b;
    b.name = f.name;
    b.size = f.size;
    b.epub = safepath::endsWith(f.name.c_str(), ".epub");
    out.push_back(b);
  }
  std::sort(out.begin(), out.end(), [](const BookEntry& a, const BookEntry& b) { return lower(a.name) < lower(b.name); });
  return true;
}

bool Library::readText(const std::string& path, std::string& why) {
  text_.clear();
  partStarts_.clear();
  const int64_t size = store_->fileSize(path);
  if (size < 0) {
    why = "reader.failed";
    return false;
  }
  if ((uint64_t)size > kMaxText) {
    why = "reader.too-large";
    return false;
  }
  text_.reserve((size_t)size);
  std::string chunk;
  while (text_.size() < (size_t)size) {
    if (!store_->readAt(path, text_.size(), chunk, 16 * 1024) || chunk.empty()) {
      text_.clear();
      why = "reader.failed";
      return false;
    }
    text_ += chunk;
  }
  text_.erase(std::remove(text_.begin(), text_.end(), '\r'), text_.end());
  // Parts of about kTextPart bytes, each ending at a line end (or wherever a part has none).
  size_t at = 0;
  while (at < text_.size()) {
    partStarts_.push_back(at);
    size_t end = std::min(text_.size(), at + kTextPart);
    if (end < text_.size()) {
      const size_t nl = text_.rfind('\n', end);
      if (nl != std::string::npos && nl > at) end = nl + 1;
    }
    at = end;
  }
  if (partStarts_.empty()) partStarts_.push_back(0);
  return true;
}

bool Library::open(const std::string& name, std::string& why) {
  close();
  if (!store_) {
    why = "writer.no-card";
    return false;
  }
  const std::string path = std::string(kFolder) + "/" + name;
  if (!safepath::valid(path.c_str())) {
    why = "reader.failed";
    return false;
  }
  isEpub_ = safepath::endsWith(name.c_str(), ".epub");
  if (isEpub_) {
    if (!epub_) {
      why = "reader.no-epub";
      return false;
    }
    if (!epub_->open(path, why)) return false;
    chapters_ = epub_->chapterCount();
    if (chapters_ <= 0) {
      epub_->close();
      why = "reader.empty";
      return false;
    }
  } else {
    if (!readText(path, why)) return false;
    chapters_ = (int)partStarts_.size();
  }
  name_ = name;
  open_ = true;
  loadPosition();
  return true;
}

void Library::close() {
  if (!open_) return;
  savePosition();
  if (isEpub_ && epub_) epub_->close();
  text_.clear();
  text_.shrink_to_fit();
  partStarts_.clear();
  open_ = false;
  chapters_ = 0;
}

std::string Library::title() {
  if (!open_) return std::string();
  if (isEpub_) {
    const std::string t = epub_->title();
    if (!t.empty()) return t;
  }
  const size_t dot = name_.rfind('.');
  return dot == std::string::npos ? name_ : name_.substr(0, dot);
}

std::string Library::chapterTitle(int chapter) {
  if (!open_ || chapter < 0 || chapter >= chapters_) return std::string();
  return isEpub_ ? epub_->chapterTitle(chapter) : std::string();
}

bool Library::chapterText(int chapter, std::string& out, std::string& why) {
  out.clear();
  if (!open_ || chapter < 0 || chapter >= chapters_) {
    why = "reader.failed";
    return false;
  }
  if (isEpub_) return epub_->chapterText(chapter, out, why);
  const size_t start = partStarts_[(size_t)chapter];
  const size_t end = (size_t)chapter + 1 < partStarts_.size() ? partStarts_[(size_t)chapter + 1] : text_.size();
  out.assign(text_, start, end - start);
  return true;
}

void Library::loadPosition() {
  savedChapter_ = 0;
  savedOffset_ = 0;
  std::string text;
  if (!store_->read(kPositions, text, 32 * 1024)) return;
  size_t pos = 0;
  while (pos < text.size()) {
    size_t end = text.find('\n', pos);
    if (end == std::string::npos) end = text.size();
    const std::string line = text.substr(pos, end - pos);
    pos = end + 1;
    const size_t a = line.find(' ');
    const size_t b = a == std::string::npos ? std::string::npos : line.find(' ', a + 1);
    if (b == std::string::npos) continue;
    if (!safepath::sameFile(line.substr(b + 1).c_str(), name_.c_str())) continue;
    const int chapter = std::atoi(line.substr(0, a).c_str());
    const long offset = std::atol(line.substr(a + 1, b - a - 1).c_str());
    if (chapter >= 0 && chapter < chapters_ && offset >= 0) {
      savedChapter_ = chapter;
      savedOffset_ = (uint32_t)offset;
    }
    return;
  }
}

void Library::savePosition() {
  std::string text, out;
  store_->read(kPositions, text, 32 * 1024);
  out = std::to_string(savedChapter_) + " " + std::to_string(savedOffset_) + " " + name_ + "\n";
  // The other books' lines stay, the newest first; a list of more than 200 books forgets the oldest.
  size_t pos = 0;
  int kept = 0;
  while (pos < text.size() && kept < 200) {
    size_t end = text.find('\n', pos);
    if (end == std::string::npos) end = text.size();
    const std::string line = text.substr(pos, end - pos);
    pos = end + 1;
    const size_t a = line.find(' ');
    const size_t b = a == std::string::npos ? std::string::npos : line.find(' ', a + 1);
    if (b == std::string::npos || safepath::sameFile(line.substr(b + 1).c_str(), name_.c_str())) continue;
    out += line + "\n";
    ++kept;
  }
  store_->write(kPositions, out);
}
