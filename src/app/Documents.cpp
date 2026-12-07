#include "Documents.h"

#include <algorithm>
#include <cctype>

#include "SafePath.h"

namespace {

bool nameChar(char c) {
  return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '-' || c == '_';
}

std::string lower(std::string s) {
  for (char& c : s) c = (char)std::tolower((unsigned char)c);
  return s;
}

bool lessNoCase(const std::string& a, const std::string& b) { return lower(a) < lower(b); }

// The phone's own folders and the hidden ones; never a project.
bool reservedFolder(const std::string& name) {
  if (name.empty() || name[0] == '.') return true;
  const std::string n = lower(name);
  // The device's own folders of this variant too: memos, calendars, books.
  return n == "config" || n == "lang" || n == "lost.dir" || n == "trash" || n == "trashes" || n == "memos" ||
         n == "calendar" || n == "books";
}

}  // namespace

bool Documents::validProjectName(const std::string& name) {
  if (name.empty() || name.size() > kMaxProjectName) return false;
  for (char c : name)
    if (!nameChar(c)) return false;
  return !reservedFolder(name);
}

bool Documents::isDocument(const std::string& name) {
  return safepath::endsWith(name.c_str(), ".md") || safepath::endsWith(name.c_str(), ".txt") ||
         safepath::endsWith(name.c_str(), ".fountain");
}

bool Documents::validDocumentName(const std::string& name) {
  if (name.empty() || name.size() > kMaxDocumentName || !isDocument(name) || name[0] == '.') return false;
  const size_t dot = name.rfind('.');
  if (dot == 0) return false;
  for (size_t i = 0; i < dot; ++i)
    if (!nameChar(name[i]) && name[i] != '.') return false;
  return safepath::valid(("/" + name).c_str());
}

std::string Documents::withEnding(const std::string& typed) { return isDocument(typed) ? typed : typed + ".md"; }

Documents::Result Documents::listProjects(std::vector<std::string>& out) {
  out.clear();
  if (!store_) return Result::NoCard;
  std::vector<FileEntry> root;
  if (!store_->list("/", root)) return Result::NoCard;
  for (const FileEntry& e : root)
    if (e.isDir && validProjectName(e.name)) out.push_back(e.name);
  std::sort(out.begin(), out.end(), lessNoCase);
  return Result::Ok;
}

Documents::Result Documents::listDocuments(const std::string& project, std::vector<FileEntry>& out) {
  out.clear();
  if (!store_) return Result::NoCard;
  if (!validProjectName(project)) return Result::BadName;
  if (!store_->list("/" + project, out)) {
    // No folder yet (the default project before its first document), or no card at all.
    std::vector<FileEntry> root;
    return store_->list("/", root) ? Result::Ok : Result::NoCard;
  }
  out.erase(std::remove_if(out.begin(), out.end(), [](const FileEntry& e) { return e.isDir || !validDocumentName(e.name); }),
            out.end());
  std::sort(out.begin(), out.end(), [](const FileEntry& a, const FileEntry& b) { return lessNoCase(a.name, b.name); });
  return Result::Ok;
}

Documents::Result Documents::load(const std::string& project, const std::string& name, std::string& out) {
  out.clear();
  if (!store_) return Result::NoCard;
  if (!validProjectName(project) || !validDocumentName(name)) return Result::BadName;
  const std::string path = pathOf(project, name);
  const int64_t size = store_->fileSize(path);
  if (size < 0) return absent(project, name);
  if ((uint64_t)size > kMaxDocumentBytes) return Result::TooLarge;
  if (!store_->read(path, out, kMaxDocumentBytes)) return Result::Failed;
  if (out.size() != (size_t)size) {   // the card failed in the middle: never edit half a document
    out.clear();
    return Result::Failed;
  }
  return Result::Ok;
}

Documents::Result Documents::save(const std::string& project, const std::string& name, std::string_view text) {
  if (!store_) return Result::NoCard;
  if (!validProjectName(project) || !validDocumentName(name)) return Result::BadName;
  if (text.size() > kMaxDocumentBytes) return Result::TooLarge;
  return store_->write(pathOf(project, name), text) ? Result::Ok : Result::Failed;
}

Documents::Result Documents::create(const std::string& project, const std::string& name) {
  if (!store_) return Result::NoCard;
  if (!validProjectName(project) || !validDocumentName(name)) return Result::BadName;
  if (store_->fileSize(pathOf(project, name)) >= 0) return Result::Exists;
  // Only a file that is certainly not there is created: an empty save over a document whose size could not
  // be read for a moment would wipe it.
  const Result r = absent(project, name);
  if (r != Result::Missing) return r == Result::Failed ? Result::Exists : r;
  return save(project, name, std::string_view());
}

// "No such file" is also what a card says that is out or fails for a moment. A document counts as missing only
// when the card answers and the project's folder (or the root, for a project without a folder yet) does not
// list it; otherwise the editor would take a passing failure for an empty document and save over the real one.
Documents::Result Documents::absent(const std::string& project, const std::string& name) {
  std::vector<FileEntry> root;
  if (!store_->list("/", root)) return Result::NoCard;
  std::vector<FileEntry> entries;
  if (!store_->list("/" + project, entries)) {
    for (const FileEntry& e : root)
      if (e.isDir && safepath::sameFile(e.name.c_str(), project.c_str())) return Result::Failed;   // there, but not readable
    return Result::Missing;   // no folder: the project has no documents yet
  }
  for (const FileEntry& e : entries)
    if (safepath::sameFile(e.name.c_str(), name.c_str())) return Result::Failed;   // listed, so its size should have been read
  return Result::Missing;
}

std::string Documents::freeDocumentName(const std::string& project) {
  std::vector<FileEntry> docs;
  listDocuments(project, docs);
  for (int n = 1; n < 1000; ++n) {
    const std::string candidate = "draft-" + std::to_string(n) + ".md";
    bool taken = false;
    for (const FileEntry& e : docs)
      if (safepath::sameFile(e.name.c_str(), candidate.c_str())) taken = true;
    if (!taken) return candidate;
  }
  return "draft.md";
}
