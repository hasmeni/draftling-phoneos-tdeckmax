#pragma once

// The reader's books (Draftling variant): EPUB and plain-text files in /books on the card. A book is read one
// chapter at a time: an EPUB's chapters come from the BookReader capability, a text file is cut into parts of
// about kTextPart bytes at line ends, so a long novel in one .txt file is still quick to page through.
//
// Where each book was left is kept in /books/reading.pos, one line per book: "<chapter> <byte offset> <name>".
// It is written when a book is closed (the page is left in any way), through the card's safe write.
//
// PDF is not read: a PDF is pictures of pages, not text that can flow to a 240-pixel screen. Converted to EPUB on
// a computer (Calibre: "Convert books"), it reads like any other book.

#include <cstdint>
#include <string>
#include <vector>

#include "../hal/BookReader.h"
#include "../hal/ConfigStore.h"

struct BookEntry {
  std::string name;   // file name in /books
  uint64_t size = 0;
  bool epub = false;
};

class Library {
public:
  static constexpr const char* kFolder = "/books";
  static constexpr const char* kPositions = "/books/reading.pos";
  static constexpr size_t kTextPart = 24 * 1024;
  static constexpr size_t kMaxText = 4 * 1024 * 1024;

  void attach(BookReader* epub, ConfigStore* store) {
    epub_ = epub;
    store_ = store;
  }

  // The books in /books, sorted by name without regard to case. False when the card cannot be read; a card
  // without the folder is an empty library.
  bool list(std::vector<BookEntry>& out);

  // Opens a book; false with a reason (in English, from the EPUB code, or a catalog key "reader.*").
  bool open(const std::string& name, std::string& why);
  void close();
  bool isOpen() const { return open_; }

  const std::string& name() const { return name_; }
  std::string title();
  int chapterCount() const { return chapters_; }
  std::string chapterTitle(int chapter);
  bool chapterText(int chapter, std::string& out, std::string& why);

  // Where the open book was left, and where it is now (saved by close()).
  int savedChapter() const { return savedChapter_; }
  uint32_t savedOffset() const { return savedOffset_; }
  void setPosition(int chapter, uint32_t offset) {
    savedChapter_ = chapter;
    savedOffset_ = offset;
  }

  static bool isBook(const std::string& name);

private:
  bool readText(const std::string& path, std::string& why);
  void loadPosition();
  void savePosition();

  BookReader* epub_ = nullptr;
  ConfigStore* store_ = nullptr;
  bool open_ = false;
  bool isEpub_ = false;
  std::string name_;
  int chapters_ = 0;
  std::string text_;                 // a text book, whole
  std::vector<size_t> partStarts_;   // byte offsets of its parts
  int savedChapter_ = 0;
  uint32_t savedOffset_ = 0;
};
