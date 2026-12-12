#include "ui/Logo.h"

#include <algorithm>
#include <cmath>

namespace ui {

namespace {

// The word in a 5 x 7 grid per letter; '#' is a dot.
constexpr int kCols = 5;
constexpr int kRows = 7;
const char* const kLetters[] = {
    // I
    "#####"
    "..#.."
    "..#.."
    "..#.."
    "..#.."
    "..#.."
    "#####",
    // N
    "#...#"
    "##..#"
    "##..#"
    "#.#.#"
    "#..##"
    "#..##"
    "#...#",
    // K
    "#...#"
    "#..#."
    "#.#.."
    "##..."
    "#.#.."
    "#..#."
    "#...#",
    // D
    "####."
    "#...#"
    "#...#"
    "#...#"
    "#...#"
    "#...#"
    "####.",
    // E
    "#####"
    "#...."
    "#...."
    "####."
    "#...."
    "#...."
    "#####",
    // C
    ".####"
    "#...."
    "#...."
    "#...."
    "#...."
    "#...."
    ".####",
};
// INKDECK: indexes into kLetters.
constexpr int kWord[] = {0, 1, 2, 3, 4, 5, 2};
constexpr int kWordLength = sizeof(kWord) / sizeof(kWord[0]);

struct Metrics {
  int cell;      // grid step of the letters
  int dot;       // the square drawn in each cell (cell - gap)
  int bigDrop;   // radius of the middle drop
  float k;       // scale of the drops' places
};

Metrics metrics(LogoSize size) {
  if (size == LogoSize::Large) return {5, 4, 13, 1.0f};
  return {3, 2, 8, 0.6f};
}

int wordWidth(const Metrics& m) { return kWordLength * kCols * m.cell + (kWordLength - 1) * m.cell; }
int dropsHeight(const Metrics& m) { return 3 * m.bigDrop + 4; }
int traceHeight(const Metrics& m) { return m.cell * 4; }

// A drop with its tip at (cx, tipY): a point that widens into a circle of radius r, centre 2r below the tip.
// A white sliver on the upper left is the shine.
void drop(Display& d, int cx, int tipY, int r) {
  const int cy = tipY + 2 * r;
  for (int y = tipY; y < cy; ++y) {
    const float t = (float)(y - tipY) / (float)(2 * r);
    const int w = (int)std::lround(r * t * (2.0f - t));
    d.fillRect({cx - w, y, 2 * w + 1, 1}, true);
  }
  for (int y = cy; y <= cy + r; ++y) {
    const int dy = y - cy;
    const int w = (int)std::lround(std::sqrt((float)(r * r - dy * dy)));
    d.fillRect({cx - w, y, 2 * w + 1, 1}, true);
  }
  if (r >= 5) {
    const int sw = r >= 10 ? 3 : 2;
    d.fillRect({cx - r / 2 - sw / 2, cy - r / 3, sw, r / 2 + 1}, false);
  }
}

void word(Display& d, int left, int top, const Metrics& m) {
  for (int i = 0; i < kWordLength; ++i) {
    const char* glyph = kLetters[kWord[i]];
    const int x0 = left + i * (kCols + 1) * m.cell;
    for (int row = 0; row < kRows; ++row)
      for (int col = 0; col < kCols; ++col)
        if (glyph[row * kCols + col] == '#') d.fillRect({x0 + col * m.cell, top + row * m.cell, m.dot, m.dot}, true);
  }
}

// A circuit trace under the word: a line with square pads at both ends, a pad a third in, and a branch at two
// thirds that drops to a filled via.
void trace(Display& d, int left, int top, int width, const Metrics& m) {
  const int pad = m.cell + 1;
  const int y = top + pad / 2;
  d.fillRect({left + pad, y, width - 2 * pad, m.cell >= 5 ? 2 : 1}, true);
  d.outlineRect({left, top, pad, pad}, true);
  d.outlineRect({left + width - pad, top, pad, pad}, true);
  d.outlineRect({left + width / 3 - pad / 2, top, pad, pad}, true);
  const int bx = left + 2 * width / 3;
  d.fillRect({bx, y, m.cell >= 5 ? 2 : 1, traceHeight(m) - pad}, true);
  d.fillRect({bx - pad / 2 + 1, top + traceHeight(m) - pad, pad, pad}, true);
}

}  // namespace

int logoHeight(LogoSize size) {
  const Metrics m = metrics(size);
  return dropsHeight(m) + m.cell * 2 + kRows * m.cell + m.cell * 2 + traceHeight(m);
}

int drawLogo(Display& display, int centerX, int top, LogoSize size) {
  const Metrics m = metrics(size);
  // Three drops falling, staggered: a small one on the left, the big one in the middle, a middle-sized one on the
  // right, their tips at different heights so they read as falling.
  const int big = m.bigDrop;
  const int small = std::max(3, (int)std::lround(5 * m.k));
  const int medium = std::max(4, (int)std::lround(7 * m.k));
  drop(display, centerX - (int)std::lround(44 * m.k), top + 3 * big + 4 - 3 * small - (int)std::lround(4 * m.k), small);
  drop(display, centerX, top, big);
  drop(display, centerX + (int)std::lround(42 * m.k), top + (int)std::lround(10 * m.k), medium);

  const int width = wordWidth(m);
  const int left = centerX - width / 2;
  int y = top + dropsHeight(m) + m.cell * 2;
  word(display, left, y, m);
  y += kRows * m.cell + m.cell * 2;
  trace(display, left, y, width, m);
  return logoHeight(size);
}

}  // namespace ui
