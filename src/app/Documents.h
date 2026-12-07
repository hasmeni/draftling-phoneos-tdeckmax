#pragma once

// The writer's documents on the SD card, in Draftling's layout: one folder per project in the root of the
// card (/<project>/), each holding its documents (*.md, *.txt, *.fountain). A card written by Draftling is
// read here, and the other way round, as long as the names follow the rules below.
//
// Everything goes through the ConfigStore, so the card's promises hold for documents too: **a save that
// fails (a full card, a card pulled out, a power loss) leaves the old document intact**, because the text
// goes to a scratch file first and replaces the old one only when it is complete (board/SdConfigStore.h).
//
// Names. The store accepts only paths of letters, digits and `. _ -` (app/SafePath.h), at most 64 bytes
// long. A Draftling project whose name has a space is therefore not listed; the device says nothing about
// it rather than offer a folder it cannot open. A project name here is 1 to 20 characters and a document
// name 1 to 36 (with its ending), so every path fits.
//
// The folders of the phone itself (/config, /lang) and hidden ones are never projects. A document larger
// than kMaxDocumentBytes is listed but not opened: the store would cut it on reading, and the next save
// would write the cut text over the whole one.

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "../hal/ConfigStore.h"

class Documents {
public:
  static constexpr size_t kMaxDocumentBytes = 512 * 1024;
  static constexpr size_t kMaxProjectName = 20;
  static constexpr size_t kMaxDocumentName = 36;
  // Draftling's first project, offered when the card has none yet.
  static constexpr const char* kDefaultProject = "MyDrafts";

  enum class Result : uint8_t { Ok, NoCard, Missing, TooLarge, Exists, BadName, Failed };

  void attach(ConfigStore* store) { store_ = store; }
  bool attached() const { return store_ != nullptr; }

  // The project folders, sorted without regard to case. NoCard when the card cannot be read.
  Result listProjects(std::vector<std::string>& out);
  // The documents of a project, sorted without regard to case. A project folder that does not exist yet is
  // an empty project (Ok), so the default project can be offered before anything was saved in it.
  Result listDocuments(const std::string& project, std::vector<FileEntry>& out);

  Result load(const std::string& project, const std::string& name, std::string& out);
  // Replaces the document, creating the project folder when it is missing.
  Result save(const std::string& project, const std::string& name, std::string_view text);
  // Creates an empty document; Exists when one of that name is there.
  Result create(const std::string& project, const std::string& name);

  // A project folder is created with its first document; until then it exists only in the list.
  static bool validProjectName(const std::string& name);
  // A document name with one of the three endings.
  static bool validDocumentName(const std::string& name);
  static bool isDocument(const std::string& name);
  // A typed name made into a document name: ".md" added when it has no ending of its own.
  static std::string withEnding(const std::string& typed);
  // A name the project does not have yet: draft-1.md, draft-2.md, ...
  std::string freeDocumentName(const std::string& project);

  static std::string pathOf(const std::string& project, const std::string& name) { return "/" + project + "/" + name; }

private:
  // Missing only when the card answers and does not list the document; NoCard or Failed otherwise.
  Result absent(const std::string& project, const std::string& name);

  ConfigStore* store_ = nullptr;
};
