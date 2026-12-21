// Nokia-style classic Snake for the terminal.
// Build with `make` (or see README.md).

#include <algorithm>
#include <chrono>
#include <clocale>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include <ncurses.h>
#include <unistd.h>

#include "game.hpp"
#include "ui.hpp"

namespace {

using snake::Direction;
using snake::Game;
using snake::Renderer;
using snake::State;

constexpr int kIdlePollMs = 100;
constexpr int kMaxInputWaitMs = 1000;

volatile std::sig_atomic_t gInterrupted = 0;

void handleSignal(int) { gInterrupted = 1; }

// ncurses draws into the terminal it was started from. If stdin/stdout are
// pipes or the terminal type is unusable, explain how to play instead of
// failing with a raw ncurses error.
bool hasInteractiveTerminal() {
  if (!isatty(STDIN_FILENO) || !isatty(STDOUT_FILENO)) {
    std::fprintf(stderr,
                 "snake must be played directly in your own terminal.\n"
                 "Open Terminal / iTerm2 (or your IDE terminal), cd to this "
                 "folder and run: ./snake\n");
    return false;
  }

  const char *term = std::getenv("TERM");
  if (!term || !*term || std::strcmp(term, "dumb") == 0) {
    std::fprintf(stderr,
                 "snake needs a real terminal (TERM is '%s').\n"
                 "Run ./snake from Terminal.app, iTerm2, or another terminal "
                 "emulator.\n",
                 term ? term : "");
    return false;
  }

  return true;
}

long long nowMs() {
  using namespace std::chrono;
  return duration_cast<milliseconds>(steady_clock::now().time_since_epoch())
      .count();
}

// ---------------------------------------------------------------------------
// Key mapping
// ---------------------------------------------------------------------------

bool directionForKey(int key, Direction &direction) {
  switch (key) {
  case KEY_UP:
  case 'w':
  case 'W':
  case '8':
    direction = Direction::Up;
    return true;
  case KEY_DOWN:
  case 's':
  case 'S':
  case '2':
    direction = Direction::Down;
    return true;
  case KEY_LEFT:
  case 'a':
  case 'A':
  case '4':
    direction = Direction::Left;
    return true;
  case KEY_RIGHT:
  case 'd':
  case 'D':
  case '6':
    direction = Direction::Right;
    return true;
  default:
    return false;
  }
}

bool isConfirmKey(int key) {
  return key == '\n' || key == '\r' || key == KEY_ENTER;
}

bool isPauseKey(int key) {
  return key == 'p' || key == 'P' || key == ' ' || key == '5';
}

bool isQuitKey(int key) { return key == 'q' || key == 'Q'; }

bool isBackKey(int key) { return key == 27; }

void registerArrowSequences() {
#ifdef NCURSES_VERSION
  // Accept both normal-mode CSI arrows and application-mode SS3 arrows.
  define_key("\033[A", KEY_UP);
  define_key("\033[B", KEY_DOWN);
  define_key("\033[C", KEY_RIGHT);
  define_key("\033[D", KEY_LEFT);
#endif
}

// ---------------------------------------------------------------------------
// Application loop
// ---------------------------------------------------------------------------

class App {
public:
  App() {
    initscr();
    cbreak();
    noecho();
    keypad(stdscr, TRUE);
    registerArrowSequences();
    curs_set(0);
    set_escdelay(25);

    renderer_.init();
    game_.loadHighScore();
  }

  ~App() {
    endwin();
    game_.saveHighScore();
  }

  int run() {
    long long nextTick = nowMs();

    while (running_ && !gInterrupted) {
      int rows = 0;
      int cols = 0;
      getmaxyx(stdscr, rows, cols);

      if (rows < snake::kMinTerminalRows || cols < snake::kMinTerminalColumns) {
        showTooSmall(rows, cols);
        continue;
      }
      restoreFromTooSmall(nextTick);

      if (game_.state() == State::Playing && nowMs() >= nextTick) {
        game_.tick();
        nextTick = nowMs() + game_.tickIntervalMs();
        needRender_ = true;
      }

      if (needRender_) {
        renderer_.render(game_, rows, cols);
        needRender_ = false;
      }

      timeout(inputWaitMs(nextTick));
      const int key = getch();
      if (key == ERR)
        continue;
      if (key == KEY_RESIZE) {
        needRender_ = true;
        continue;
      }

      const bool resetTickTimer = handleKey(key);
      if (resetTickTimer && game_.state() == State::Playing)
        nextTick = nowMs() + game_.tickIntervalMs();
      needRender_ = true;
    }

    return 0;
  }

private:
  void showTooSmall(int rows, int cols) {
    if (!tooSmallShown_ || rows != tooSmallRows_ || cols != tooSmallCols_) {
      renderer_.renderTooSmall(rows, cols);
      tooSmallShown_ = true;
      tooSmallRows_ = rows;
      tooSmallCols_ = cols;
    }

    timeout(kIdlePollMs);
    const int key = getch();
    if (isQuitKey(key) || isBackKey(key))
      running_ = false;
  }

  void restoreFromTooSmall(long long &nextTick) {
    if (!tooSmallShown_)
      return;

    tooSmallShown_ = false;
    needRender_ = true;
    if (game_.state() == State::Playing)
      nextTick = nowMs() + game_.tickIntervalMs();
  }

  int inputWaitMs(long long nextTick) const {
    if (game_.state() != State::Playing)
      return kIdlePollMs;

    const long long remaining = nextTick - nowMs();
    return static_cast<int>(std::max<long long>(
        0, std::min<long long>(remaining, kMaxInputWaitMs)));
  }

  // Returns true when the next movement tick should be delayed.
  bool handleKey(int key) {
    switch (game_.state()) {
    case State::Title:
      if (isConfirmKey(key)) {
        game_.start();
        return true;
      }
      if (isQuitKey(key) || isBackKey(key))
        running_ = false;
      return false;

    case State::Playing: {
      Direction direction;
      if (directionForKey(key, direction))
        game_.setDirection(direction);
      else if (isPauseKey(key))
        game_.pause();
      else if (isQuitKey(key))
        running_ = false;
      return false;
    }

    case State::Paused:
      if (isPauseKey(key) || isConfirmKey(key)) {
        game_.resume();
        return true;
      }
      if (isQuitKey(key) || isBackKey(key))
        running_ = false;
      return false;

    case State::GameOver:
    case State::Win:
      if (isConfirmKey(key) || key == 'r' || key == 'R') {
        game_.start();
        return true;
      }
      if (isBackKey(key))
        game_.returnToTitle();
      else if (isQuitKey(key))
        running_ = false;
      return false;
    }

    return false;
  }

  Game game_;
  Renderer renderer_;
  bool running_ = true;
  bool needRender_ = true;
  bool tooSmallShown_ = false;
  int tooSmallRows_ = -1;
  int tooSmallCols_ = -1;
};

} // namespace

int main() {
  if (!hasInteractiveTerminal())
    return 1;

  std::setlocale(LC_ALL, "");
  std::signal(SIGINT, handleSignal);
  std::signal(SIGTERM, handleSignal);
  return App().run();
}
