#include "ui.hpp"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <langinfo.h>

namespace snake {
namespace {

constexpr short kColorPairLcd = 1;
constexpr int kLcdForeground = 22; // #005f00, deep LCD green
constexpr int kLcdBackground = 194; // #d7ffd7, pale LCD green

constexpr int kHeaderRowOffset = 0;
constexpr int kArenaRowOffset = 2;
constexpr int kFooterRowOffset = kMinTerminalRows - 1;

// Rows inside the arena interior (0 is the first interior row).
constexpr int kTitleLogoRow = 1;
constexpr int kTitleSubtitleRow = 7;
constexpr int kTitleHighScoreRow = 9;
constexpr int kTitleActionRow = 11;
constexpr int kTitleTaglineRow = 13;

constexpr int kPausePanelWidth = 28;
constexpr int kEndPanelWidth = 34;

// 5 rows x 4 columns pixel font for the SNAKE logo.
const char *const kLogoFont[5][5] = {
    {".###", "#...", ".##.", "...#", "###."}, // S
    {"#..#", "##.#", "#.##", "#..#", "#..#"}, // N
    {".##.", "#..#", "####", "#..#", "#..#"}, // A
    {"#..#", "#.#.", "##..", "#.#.", "#..#"}, // K
    {"####", "#...", "###.", "#...", "####"}, // E
};

bool usesUtf8Locale() {
  const char *codeset = nl_langinfo(CODESET);
  if (!codeset)
    return false;

  std::string name(codeset);
  for (char &c : name)
    c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  return name.find("utf-8") != std::string::npos ||
         name.find("utf8") != std::string::npos;
}

} // namespace

// ---------------------------------------------------------------------------
// Setup
// ---------------------------------------------------------------------------

void Renderer::init() {
  utf8_ = usesUtf8Locale();

  if (has_colors()) {
    start_color();
    if (COLORS >= 256)
      init_pair(kColorPairLcd, kLcdForeground, kLcdBackground);
    else
      init_pair(kColorPairLcd, COLOR_BLACK, COLOR_GREEN);
    lcd_ = COLOR_PAIR(kColorPairLcd);
    bkgd(COLOR_PAIR(kColorPairLcd));
  } else {
    lcd_ = A_NORMAL;
    bkgd(' ' | A_NORMAL);
  }

  bold_ = lcd_ | A_BOLD;
  reverse_ = lcd_ | A_REVERSE;
}

Renderer::Layout Renderer::layoutFor(int rows, int cols) const {
  Layout layout;
  layout.x = std::max(0, (cols - kArenaColumns) / 2);
  layout.y = std::max(0, (rows - kMinTerminalRows) / 2);
  layout.arenaTop = layout.y + kArenaRowOffset;
  layout.innerLeft = layout.x + 1;
  layout.innerTop = layout.arenaTop + 1;
  layout.innerWidth = kGridWidth * 2;
  return layout;
}

// ---------------------------------------------------------------------------
// Entry points
// ---------------------------------------------------------------------------

void Renderer::render(const Game &game, int rows, int cols) const {
  erase();
  const Layout layout = layoutFor(rows, cols);

  if (game.state() == State::Title)
    drawTitleScreen(game, layout);
  else
    drawGameScreen(game, layout);

  refresh();
}

void Renderer::renderTooSmall(int rows, int cols) const {
  erase();

  char required[96];
  std::snprintf(required, sizeof(required), "NEED %dx%d  (NOW %dx%d)",
                kMinTerminalColumns, kMinTerminalRows, cols, rows);

  const char *lines[] = {"TERMINAL TOO SMALL", required,
                         "RESIZE OR PRESS Q TO QUIT"};
  const int startRow = std::max(0, rows / 2 - 1);

  for (int i = 0; i < 3 && startRow + i < rows; ++i) {
    const int length = static_cast<int>(std::strlen(lines[i]));
    const int x = std::max(0, (cols - length) / 2);
    const int maxLength = std::max(0, cols - x);
    const attr_t attr = (i == 0) ? bold_ : lcd_;
    attron(attr);
    mvaddnstr(startRow + i, x, lines[i], maxLength);
    attroff(attr);
  }

  refresh();
}

// ---------------------------------------------------------------------------
// Screens
// ---------------------------------------------------------------------------

void Renderer::drawTitleScreen(const Game &game, const Layout &layout) const {
  drawBorder(layout);
  drawLogo(layout);

  putCentered(layout.innerTop + kTitleSubtitleRow, layout.innerLeft,
              layout.innerWidth, "XENZIA CLASSIC", bold_);

  char highScore[48];
  std::snprintf(highScore, sizeof(highScore), "HIGH SCORE  %d",
                game.highScore());
  putCentered(layout.innerTop + kTitleHighScoreRow, layout.innerLeft,
              layout.innerWidth, highScore, bold_);

  putCentered(layout.innerTop + kTitleActionRow, layout.innerLeft,
              layout.innerWidth, "  ENTER  START GAME  ", reverse_);

  putCentered(layout.innerTop + kTitleTaglineRow, layout.innerLeft,
              layout.innerWidth, "EDGES WRAP  SPEED UP EACH FOOD", lcd_);

  drawFooter(game, layout);
}

void Renderer::drawGameScreen(const Game &game, const Layout &layout) const {
  drawHeader(game, layout);
  drawBorder(layout);
  drawPlayfield(game, layout);
  drawStatusOverlay(game, layout);
  drawFooter(game, layout);
}

// ---------------------------------------------------------------------------
// Drawing helpers
// ---------------------------------------------------------------------------

void Renderer::drawBorder(const Layout &layout) const {
  const char *horizontal = utf8_ ? "═" : "-";
  const char *vertical = utf8_ ? "║" : "|";
  const char *topLeft = utf8_ ? "╔" : "+";
  const char *topRight = utf8_ ? "╗" : "+";
  const char *bottomLeft = utf8_ ? "╚" : "+";
  const char *bottomRight = utf8_ ? "╝" : "+";

  const int bottom = layout.arenaTop + kArenaRows - 1;
  const int right = layout.x + kArenaColumns - 1;

  attron(lcd_);
  for (int x = 0; x < kArenaColumns; ++x) {
    mvaddstr(layout.arenaTop, layout.x + x, horizontal);
    mvaddstr(bottom, layout.x + x, horizontal);
  }
  for (int y = 1; y < kArenaRows - 1; ++y) {
    mvaddstr(layout.arenaTop + y, layout.x, vertical);
    mvaddstr(layout.arenaTop + y, right, vertical);
  }
  mvaddstr(layout.arenaTop, layout.x, topLeft);
  mvaddstr(layout.arenaTop, right, topRight);
  mvaddstr(bottom, layout.x, bottomLeft);
  mvaddstr(bottom, right, bottomRight);
  attroff(lcd_);
}

void Renderer::drawLogo(const Layout &layout) const {
  const char *pixel = utf8_ ? "██" : "##";
  constexpr int kLogoCellColumns = 24; // 5 letters * 4 cells + 4 gaps
  const int logoColumns = kLogoCellColumns * 2;
  const int startX = layout.innerLeft + (layout.innerWidth - logoColumns) / 2;
  const int startY = layout.innerTop + kTitleLogoRow;

  attron(bold_);
  for (int row = 0; row < 5; ++row) {
    int col = 0;
    for (int letter = 0; letter < 5; ++letter) {
      for (int c = 0; c < 4; ++c, ++col) {
        if (kLogoFont[letter][row][c] == '#')
          mvaddstr(startY + row, startX + col * 2, pixel);
      }
      if (letter < 4)
        ++col; // one empty cell between letters
    }
  }
  attroff(bold_);
}

void Renderer::drawHeader(const Game &game, const Layout &layout) const {
  char score[48];
  char highScore[48];
  std::snprintf(score, sizeof(score), "SCORE %d", game.score());
  std::snprintf(highScore, sizeof(highScore), "HI %d", game.highScore());

  const int row = layout.y + kHeaderRowOffset;
  putLeft(row, layout.x, score, bold_);
  putRight(row, layout.x + kArenaColumns - 1, highScore, bold_);
}

void Renderer::drawFooter(const Game &game, const Layout &layout) const {
  const char *hint = nullptr;
  switch (game.state()) {
  case State::Title:
  case State::Playing:
    hint = "WASD/ARROWS/2468 TURN  P PAUSE  Q QUIT";
    break;
  case State::Paused:
    hint = "P / SPACE  RESUME   Q  QUIT";
    break;
  case State::GameOver:
  case State::Win:
    hint = "ESC  MENU   Q  QUIT";
    break;
  }

  putCentered(layout.y + kFooterRowOffset, layout.x, kArenaColumns, hint, lcd_);
}

void Renderer::drawPlayfield(const Game &game, const Layout &layout) const {
  const char *bodyGlyph = utf8_ ? "██" : "##";
  const char *headGlyph = utf8_ ? "▓▓" : "@@";

  if (game.hasFood())
    drawCell(layout, game.food(), "()", bold_);

  const auto &body = game.snake();
  for (std::size_t i = body.size(); i > 0; --i) {
    const Cell &cell = body[i - 1];
    if (i - 1 == 0)
      drawCell(layout, cell, headGlyph, bold_);
    else
      drawCell(layout, cell, bodyGlyph, lcd_);
  }
}

void Renderer::drawStatusOverlay(const Game &game,
                                 const Layout &layout) const {
  switch (game.state()) {
  case State::Paused:
    drawOverlay(layout,
                {"", "P A U S E D", "", "P / SPACE  RESUME", ""},
                kPausePanelWidth);
    break;

  case State::GameOver: {
    char score[48];
    char highScore[48];
    std::snprintf(score, sizeof(score), "SCORE  %d", game.score());
    std::snprintf(highScore, sizeof(highScore), "HI  %d", game.highScore());
    drawOverlay(layout,
                {"", "GAME OVER", "", score,
                 game.isNewHighScore() ? "NEW HIGH SCORE!" : highScore, "",
                 "ENTER  PLAY AGAIN", ""},
                kEndPanelWidth);
    break;
  }

  case State::Win: {
    char score[48];
    std::snprintf(score, sizeof(score), "SCORE  %d", game.score());
    drawOverlay(layout,
                {"", "YOU WIN!", "", "PERFECT GAME", score,
                 game.isNewHighScore() ? "NEW HIGH SCORE!" : "", "",
                 "ENTER  PLAY AGAIN", ""},
                kEndPanelWidth);
    break;
  }

  default:
    break;
  }
}

void Renderer::drawOverlay(const Layout &layout,
                           const std::vector<std::string> &lines,
                           int width) const {
  const int height = static_cast<int>(lines.size());
  const int x = layout.x + (kArenaColumns - width) / 2;
  const int y = layout.arenaTop + (kArenaRows - height) / 2;
  const std::string blank(static_cast<std::size_t>(width), ' ');

  attron(reverse_);
  for (int i = 0; i < height; ++i)
    mvaddnstr(y + i, x, blank.c_str(), width);

  for (int i = 0; i < height; ++i) {
    if (lines[i].empty())
      continue;
    const int length = static_cast<int>(lines[i].size());
    const int textX = x + std::max(0, (width - length) / 2);
    mvaddnstr(y + i, textX, lines[i].c_str(),
              std::min(length, width - (textX - x)));
  }
  attroff(reverse_);
}

void Renderer::drawCell(const Layout &layout, const Cell &cell,
                        const char *glyph, attr_t attr) const {
  attron(attr);
  mvaddstr(layout.innerTop + cell.y, layout.innerLeft + cell.x * 2, glyph);
  attroff(attr);
}

void Renderer::putCentered(int row, int left, int width,
                           const std::string &text, attr_t attr) const {
  const int length = static_cast<int>(text.size());
  const int x = left + std::max(0, (width - length) / 2);
  attron(attr);
  mvaddnstr(row, x, text.c_str(), std::max(0, width));
  attroff(attr);
}

void Renderer::putLeft(int row, int x, const std::string &text,
                       attr_t attr) const {
  attron(attr);
  mvaddstr(row, x, text.c_str());
  attroff(attr);
}

void Renderer::putRight(int row, int rightX, const std::string &text,
                        attr_t attr) const {
  const int x = std::max(0, rightX - static_cast<int>(text.size()));
  putLeft(row, x, text, attr);
}

} // namespace snake
