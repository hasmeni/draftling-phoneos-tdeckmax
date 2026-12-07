#pragma once

// The Markdown line parser of Draftling (https://github.com/clackups/draftling,
// firmware/components/editor/md_parser.h), MIT licence, Copyright (c) 2025 clackups; see THIRD_PARTY.md.
// Taken over unchanged in what it does; only made plain C++17 for this tree (standard C++ headers, no
// extern "C"), and the Fountain line types, which this variant does not use, left out.
//
// One line in, its block type and its inline spans out. The writer's editor (ui/screens/EditorScreen.h)
// uses it to style every line except the one holding the cursor, which keeps its markup visible.

#include <cstddef>

namespace md {

enum LineType {
  MD_LINE_PARAGRAPH,
  MD_LINE_H1,
  MD_LINE_H2,
  MD_LINE_H3,
  MD_LINE_H4,
  MD_LINE_BULLET,
  MD_LINE_NUMBERED,
  MD_LINE_BLOCKQUOTE,
  MD_LINE_CODE_FENCE,
  MD_LINE_CODE_CONTENT,
  MD_LINE_HR,
  MD_LINE_EMPTY,
};

// An inline span. start/end delimit the styled text (the part between the markers), as byte offsets
// relative to LineInfo::content; markLen is the length of the opening marker immediately before start
// and of the identical closing marker immediately at end (2 for "**bold**", 1 for "`code`"). Spans may
// nest ("**a *b* c**" yields an outer bold span and an inner italic one), so a consumer ORs the flags
// of every span covering a character.
struct Span {
  size_t start;
  size_t end;
  size_t markLen;
  bool bold;
  bool italic;
  bool code;
  bool strikethrough;
};

constexpr int kMaxSpans = 32;

struct LineInfo {
  LineType type;
  const char* content;  // points into the line given to parseLine
  size_t contentLen;
  int indentLevel;
  Span spans[kMaxSpans];
  int spanCount;
};

void parseLine(const char* line, size_t len, LineInfo* info, bool inCodeBlock);
bool isCodeFence(const char* line, size_t len);

}  // namespace md
