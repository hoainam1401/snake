#pragma once

#include <ncurses.h>

#include <string>
#include <vector>

#include "game.hpp"

namespace snake {

// Terminal layout: each logical cell is drawn two columns wide so cells look
// roughly square.
constexpr int kArenaColumns = kGridWidth * 2 + 2; // border included
constexpr int kArenaRows = kGridHeight + 2;
constexpr int kMinTerminalColumns = kArenaColumns;
constexpr int kMinTerminalRows = kArenaRows + 3; // header + arena + footer

// Draws the whole game UI with ncurses.
class Renderer {
public:
  Renderer() = default;

  // Must be called after initscr().
  void init();

  void render(const Game &game, int rows, int cols) const;
  void renderTooSmall(int rows, int cols) const;

private:
  struct Layout {
    int x = 0;
    int y = 0;
    int arenaTop = 0;
    int innerLeft = 0;
    int innerTop = 0;
    int innerWidth = 0;
  };

  Layout layoutFor(int rows, int cols) const;

  void drawTitleScreen(const Game &game, const Layout &layout) const;
  void drawGameScreen(const Game &game, const Layout &layout) const;
  void drawBorder(const Layout &layout) const;
  void drawLogo(const Layout &layout) const;
  void drawHeader(const Game &game, const Layout &layout) const;
  void drawFooter(const Game &game, const Layout &layout) const;
  void drawPlayfield(const Game &game, const Layout &layout) const;
  void drawStatusOverlay(const Game &game, const Layout &layout) const;
  void drawOverlay(const Layout &layout,
                   const std::vector<std::string> &lines, int width) const;
  void drawCell(const Layout &layout, const Cell &cell, const char *glyph,
                attr_t attr) const;

  void putCentered(int row, int left, int width, const std::string &text,
                   attr_t attr) const;
  void putLeft(int row, int x, const std::string &text, attr_t attr) const;
  void putRight(int row, int rightX, const std::string &text,
                attr_t attr) const;

  bool utf8_ = false;
  attr_t lcd_ = A_NORMAL;
  attr_t bold_ = A_BOLD;
  attr_t reverse_ = A_REVERSE;
};

} // namespace snake
