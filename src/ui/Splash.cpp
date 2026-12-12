#include "ui/Splash.h"

#include "ui/Fonts.h"
#include "ui/Logo.h"
#include "ui/Text.h"

namespace ui {

// Inkdeck: the logo stands for the name (it spells it), so `name` is not written out; the board, the version and the
// line follow under it. The same picture is left on the panel when the device switches off or sleeps.
void drawSplash(Display& display, const std::string& name, const std::string& board, const std::string& version,
                const std::string& line) {
  (void)name;
  const Rect screen{0, 0, kScreenWidth, kScreenHeight};
  const Font& body = font(FontSize::Text);
  const Font& small = font(FontSize::Small);
  int y = 36;
  y += drawLogo(display, kScreenWidth / 2, y, LogoSize::Large);
  y += 18;
  text::drawCentered(display, body, screen, y, board);
  y += body.lineHeight() + 4;
  text::drawCentered(display, small, screen, y, version);
  if (line.empty()) return;
  y += small.lineHeight() + 26;
  for (std::string_view part : text::wrap(body, line, kScreenWidth - 24)) {
    text::drawCentered(display, body, screen, y, part);
    y += body.lineHeight();
  }
}

}  // namespace ui
