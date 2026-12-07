#pragma once

// The BookReader capability on the device (Draftling variant): Draftling's EPUB code (lib/draftling_epub, MIT,
// copied by scripts/import_epub.py) over the C library's files. The Arduino SD library mounts the card at /sd,
// so a card path "/books/x.epub" is the file "/sd/books/x.epub". It is used from the main loop only, which is
// also the only user of the card's SPI bus.

#include <esp_heap_caps.h>

#include <string>

#include <hal/BookReader.h>
#include <ui/Fonts.h>

#include "epub.h"

class Esp32EpubReader : public BookReader {
public:
  // A chapter is converted into a buffer this large; a longer one is cut short with a note by the converter.
  static constexpr size_t kChapterCap = 1024 * 1024;

  Esp32EpubReader() {
    // Characters the panel's font lacks become ASCII look-alikes (dashes, quotes, ellipsis...).
    epub_set_glyph_check([](uint32_t cp) { return ui::font(ui::FontSize::Text).find(cp) != nullptr; });
  }
  ~Esp32EpubReader() override { close(); }

  bool open(const std::string& path, std::string& why) override {
    close();
    const char* reason = nullptr;
    book_ = epub_open(("/sd" + path).c_str(), &reason);
    if (!book_) why = reason ? reason : "Cannot open the book";
    return book_ != nullptr;
  }
  void close() override {
    if (book_) epub_close(book_);
    book_ = nullptr;
  }
  std::string title() override {
    const char* t = book_ ? epub_title(book_) : nullptr;
    return t ? t : "";
  }
  int chapterCount() override { return book_ ? epub_chapter_count(book_) : 0; }
  std::string chapterTitle(int chapter) override {
    const char* t = book_ ? epub_chapter_title(book_, chapter) : nullptr;
    return t ? t : "";
  }
  bool chapterText(int chapter, std::string& out, std::string& why) override {
    out.clear();
    if (!book_) {
      why = "No book is open";
      return false;
    }
    char* buf = (char*)heap_caps_malloc(kChapterCap, MALLOC_CAP_SPIRAM);
    if (!buf) {
      why = "Out of memory";
      return false;
    }
    const char* reason = nullptr;
    const long n = epub_chapter_markdown(book_, chapter, buf, kChapterCap, &reason);
    if (n < 0) {
      why = reason ? reason : "Cannot read the chapter";
    } else {
      out.assign(buf, (size_t)n);
    }
    heap_caps_free(buf);
    return n >= 0;
  }

private:
  epub_book_t* book_ = nullptr;
};
