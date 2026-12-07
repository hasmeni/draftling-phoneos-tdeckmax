#pragma once

// Capability (Draftling variant): an EPUB book on the card, opened and read one chapter at a time. A chapter
// comes as the Markdown the reader draws (headings, emphasis, lists, quotes, rules, code; an image is a line of
// its own, "![alt](path)"). The device implements it with Draftling's EPUB code (lib/draftling_epub);
// plain-text books need no capability and are read through the ConfigStore (app/Library.h).

#include <string>

class BookReader {
public:
  virtual ~BookReader() = default;

  // Opens the book at a card path ("/books/story.epub"); a book already open is closed first. False, with a
  // short reason in English, when it is not a readable EPUB (DRM, damaged, too large).
  virtual bool open(const std::string& path, std::string& why) = 0;
  virtual void close() = 0;

  // The title from the book, empty when it has none.
  virtual std::string title() = 0;
  virtual int chapterCount() = 0;
  // The chapter's title from the table of contents; empty when it does not name it.
  virtual std::string chapterTitle(int chapter) = 0;
  // The chapter as Markdown. False, with a reason, when it cannot be read.
  virtual bool chapterText(int chapter, std::string& out, std::string& why) = 0;
};
