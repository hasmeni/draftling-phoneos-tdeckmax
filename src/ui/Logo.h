#pragma once

// The Inkdeck logo: three ink drops falling onto the word INKDECK, set in square pixel dots like a dot-matrix
// display, with a circuit trace under it. Drawn from code (no bitmap file), black on white, so it is sharp at both
// sizes:
//   Large  on the start picture and on the picture left when the device switches off or sleeps (Splash.h),
//          205 px wide;
//   Small  at the foot of the lock screen, 123 px wide.

#include "ui/Display.h"

namespace ui {

enum class LogoSize { Large, Small };

// Draws the logo centred on `centerX` with its top at `top`. Returns its height in pixels.
int drawLogo(Display& display, int centerX, int top, LogoSize size);

// The height drawLogo() will use, for laying out a page before drawing.
int logoHeight(LogoSize size);

}  // namespace ui
