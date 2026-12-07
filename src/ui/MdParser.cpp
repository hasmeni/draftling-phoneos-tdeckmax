// The Markdown line parser of Draftling (firmware/components/editor/md_parser.cpp), MIT licence,
// Copyright (c) 2025 clackups; see ui/MdParser.h and THIRD_PARTY.md. The logic is unchanged.

#include "ui/MdParser.h"

#include <cstring>

namespace md {

namespace {

int skipSpaces(const char* s, int len) {
  int i = 0;
  while (i < len && (s[i] == ' ' || s[i] == '\t')) i++;
  return i;
}

int countChar(const char* s, int len, char c) {
  int n = 0;
  while (n < len && s[n] == c) n++;
  return n;
}

bool isHrLine(const char* s, int len) {
  int sp = skipSpaces(s, len);
  if (sp >= len) return false;
  char c = s[sp];
  if (c != '-' && c != '*' && c != '_') return false;
  int count = 0;
  for (int i = sp; i < len; i++) {
    if (s[i] == c) count++;
    else if (s[i] != ' ') return false;
  }
  return count >= 3;
}

bool isWs(char c) { return c == ' ' || c == '\t'; }

// Word character for the "_" intraword rule. Any non-ASCII byte counts as a word character.
bool isWord(char c) {
  unsigned char u = (unsigned char)c;
  return u >= 0x80 || (u >= '0' && u <= '9') || (u >= 'a' && u <= 'z') || (u >= 'A' && u <= 'Z');
}

int runLen(const char* s, int i, int to, char c) {
  int n = 0;
  while (i + n < to && s[i + n] == c) n++;
  return n;
}

// The closing run of exactly n backticks for a code span opened at `from`, or -1.
int findCodeClose(const char* s, int from, int to, int n) {
  int j = from;
  while (j < to) {
    if (s[j] == '`') {
      int m = runLen(s, j, to, '`');
      if (m == n) return j;
      j += m;
    } else {
      j++;
    }
  }
  return -1;
}

void addSpan(LineInfo* info, int start, int end, int mark, bool bold, bool italic, bool code, bool strike) {
  Span* sp = &info->spans[info->spanCount++];
  sp->start = (size_t)start;
  sp->end = (size_t)end;
  sp->markLen = (size_t)mark;
  sp->bold = bold;
  sp->italic = italic;
  sp->code = code;
  sp->strikethrough = strike;
}

// `code`, *italic* / _italic_, **bold** / __bold__, ***both*** and ~~strike~~, with a simplified
// subset of the CommonMark delimiter rules (see Draftling's md_parser.cpp for the reasons).
void parseRange(const char* s, int from, int to, LineInfo* info) {
  int i = from;
  while (i < to && info->spanCount < kMaxSpans) {
    char c = s[i];
    if (c == '\\' && i + 1 < to) {
      i += 2;
      continue;
    }
    if (c == '`') {
      int n = runLen(s, i, to, '`');
      int close = findCodeClose(s, i + n, to, n);
      if (close > i + n) {
        addSpan(info, i + n, close, n, false, false, true, false);
        i = close + n;
      } else {
        i += n;
      }
      continue;
    }
    if (c != '*' && c != '_' && c != '~') {
      i++;
      continue;
    }

    int n = runLen(s, i, to, c);
    bool opener = (c == '~') ? (n == 2) : (n <= 3);
    if (opener && (i + n >= to || isWs(s[i + n]))) opener = false;
    if (opener && c == '_' && i > 0 && isWord(s[i - 1])) opener = false;
    if (!opener) {
      i += n;
      continue;
    }

    int close = -1;
    int j = i + n;
    while (j < to) {
      if (s[j] == '\\') {
        j += 2;
        continue;
      }
      if (s[j] == '`') {
        int m = runLen(s, j, to, '`');
        int cc = findCodeClose(s, j + m, to, m);
        j = (cc > 0) ? cc + m : j + m;
        continue;
      }
      if (s[j] == c) {
        int m = runLen(s, j, to, c);
        if (m == n && !isWs(s[j - 1]) && (c != '_' || j + m >= to || !isWord(s[j + m]))) {
          close = j;
          break;
        }
        j += m;
        continue;
      }
      j++;
    }
    if (close < 0) {
      i += n;
      continue;
    }

    bool strike = (c == '~');
    bool bold = !strike && n >= 2;
    bool italic = !strike && n != 2;
    addSpan(info, i + n, close, n, bold, italic, false, strike);
    parseRange(s, i + n, close, info);
    i = close + n;
  }
}

void parseInlineSpans(const char* s, int len, LineInfo* info) {
  info->spanCount = 0;
  parseRange(s, 0, len, info);
}

}  // namespace

bool isCodeFence(const char* line, size_t len) {
  int sp = skipSpaces(line, (int)len);
  if (sp + 2 >= (int)len) return false;
  return line[sp] == '`' && line[sp + 1] == '`' && line[sp + 2] == '`';
}

void parseLine(const char* line, size_t len, LineInfo* info, bool inCodeBlock) {
  std::memset(info, 0, sizeof(*info));
  info->content = line;
  info->contentLen = len;

  int sp = skipSpaces(line, (int)len);
  info->indentLevel = sp / 4;

  if (sp >= (int)len) {
    info->type = MD_LINE_EMPTY;
    return;
  }

  if (isCodeFence(line, len)) {
    info->type = MD_LINE_CODE_FENCE;
    info->content = line + sp + 3;
    info->contentLen = len - sp - 3;
    return;
  }

  if (inCodeBlock) {
    info->type = MD_LINE_CODE_CONTENT;
    return;
  }

  const char* p = line + sp;
  int rem = (int)len - sp;

  int hashes = countChar(p, rem, '#');
  if (hashes >= 1 && hashes <= 4 && hashes < rem && p[hashes] == ' ') {
    info->type = (LineType)(MD_LINE_H1 + hashes - 1);
    info->content = p + hashes + 1;
    info->contentLen = rem - hashes - 1;
    parseInlineSpans(info->content, (int)info->contentLen, info);
    return;
  }

  if (isHrLine(line, (int)len)) {
    info->type = MD_LINE_HR;
    return;
  }

  if (rem >= 2 && (p[0] == '-' || p[0] == '*' || p[0] == '+') && p[1] == ' ') {
    info->type = MD_LINE_BULLET;
    info->content = p + 2;
    info->contentLen = rem - 2;
    parseInlineSpans(info->content, (int)info->contentLen, info);
    return;
  }

  int d = 0;
  while (d < rem && p[d] >= '0' && p[d] <= '9') d++;
  if (d > 0 && d + 1 < rem && p[d] == '.' && p[d + 1] == ' ') {
    info->type = MD_LINE_NUMBERED;
    info->content = p + d + 2;
    info->contentLen = rem - d - 2;
    parseInlineSpans(info->content, (int)info->contentLen, info);
    return;
  }

  if (rem >= 2 && p[0] == '>' && p[1] == ' ') {
    info->type = MD_LINE_BLOCKQUOTE;
    info->content = p + 2;
    info->contentLen = rem - 2;
    parseInlineSpans(info->content, (int)info->contentLen, info);
    return;
  }

  info->type = MD_LINE_PARAGRAPH;
  info->content = p;
  info->contentLen = rem;
  parseInlineSpans(info->content, (int)info->contentLen, info);
}

}  // namespace md
