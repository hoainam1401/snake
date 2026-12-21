#include "game.hpp"

#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <vector>

namespace snake {

Game::Game() {
  std::random_device rd;
  std::seed_seq seed{rd(), rd(), rd(), rd()};
  rng_.seed(seed);
}

// ---------------------------------------------------------------------------
// High-score persistence
// ---------------------------------------------------------------------------

std::string Game::highScorePath() {
  const char *home = std::getenv("HOME");
  if (!home || !*home)
    return std::string();
  return std::string(home) + "/.snake_highscore";
}

void Game::loadHighScore() {
  const std::string path = highScorePath();
  if (path.empty())
    return;

  std::ifstream in(path);
  int value = 0;
  if (in >> value && value >= 0)
    highScore_ = value;
}

void Game::saveHighScore() {
  if (!highScoreDirty_)
    return;

  const std::string path = highScorePath();
  if (path.empty())
    return;

  std::ofstream out(path, std::ios::trunc);
  if (out) {
    out << highScore_ << '\n';
    highScoreDirty_ = false;
  }
}

// ---------------------------------------------------------------------------
// State transitions
// ---------------------------------------------------------------------------

void Game::start() {
  state_ = State::Playing;
  score_ = 0;
  foodsEaten_ = 0;
  newHighScore_ = false;
  snake_.clear();

  const int centerX = kGridWidth / 2;
  const int centerY = kGridHeight / 2;
  snake_.push_back(Cell(centerX, centerY));
  snake_.push_back(Cell(centerX - 1, centerY));
  snake_.push_back(Cell(centerX - 2, centerY));

  direction_ = Direction::Right;
  pendingDirection_ = direction_;
  hasPendingDirection_ = false;
  spawnFood();
}

void Game::pause() {
  if (state_ == State::Playing)
    state_ = State::Paused;
}

void Game::resume() {
  if (state_ == State::Paused)
    state_ = State::Playing;
}

void Game::returnToTitle() { state_ = State::Title; }

void Game::setDirection(Direction direction) {
  if (state_ != State::Playing)
    return;

  // The current direction stays fixed until the next tick. Any accepted turn
  // is therefore perpendicular to it, which also prevents rapid key presses
  // from reversing the snake into itself within a single tick.
  if (direction == direction_ || isOpposite(direction, direction_))
    return;

  pendingDirection_ = direction;
  hasPendingDirection_ = true;
}

void Game::tick() {
  if (state_ != State::Playing)
    return;

  applyPendingDirection();

  const Cell next = nextHead();
  const bool eating = hasFood_ && next == food_;

  // Classic Snake Xenzia wraps at the edges, so only the snake's own body is
  // deadly. When not growing, the tail cell moves away this tick and is safe.
  if (hitsBody(next, eating)) {
    finish(false);
    return;
  }

  snake_.push_front(next);
  if (!eating) {
    snake_.pop_back();
    return;
  }

  score_ += kScorePerFood;
  ++foodsEaten_;
  updateHighScore();
  spawnFood();
  if (!hasFood_)
    finish(true); // the snake fills the whole board
}

int Game::tickIntervalMs() const {
  // Every ball makes the snake a little faster, down to kMinTickMs.
  const int interval = kBaseTickMs - foodsEaten_ * kSpeedUpPerFoodMs;
  return std::max(kMinTickMs, interval);
}

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------

bool Game::isOpposite(Direction a, Direction b) {
  return (a == Direction::Up && b == Direction::Down) ||
         (a == Direction::Down && b == Direction::Up) ||
         (a == Direction::Left && b == Direction::Right) ||
         (a == Direction::Right && b == Direction::Left);
}

bool Game::isOnSnake(const Cell &cell) const {
  for (const Cell &segment : snake_) {
    if (segment == cell)
      return true;
  }
  return false;
}

bool Game::hitsBody(const Cell &cell, bool growing) const {
  const std::size_t checked = snake_.size() - (growing ? 0 : 1);
  for (std::size_t i = 0; i < checked; ++i) {
    if (snake_[i] == cell)
      return true;
  }
  return false;
}

Cell Game::nextHead() const {
  Cell next = snake_.front();
  switch (direction_) {
  case Direction::Up:
    --next.y;
    break;
  case Direction::Down:
    ++next.y;
    break;
  case Direction::Left:
    --next.x;
    break;
  case Direction::Right:
    ++next.x;
    break;
  }

  // Wrap around the edges instead of hitting a wall.
  if (next.x < 0)
    next.x = kGridWidth - 1;
  else if (next.x >= kGridWidth)
    next.x = 0;
  if (next.y < 0)
    next.y = kGridHeight - 1;
  else if (next.y >= kGridHeight)
    next.y = 0;

  return next;
}

void Game::applyPendingDirection() {
  if (!hasPendingDirection_)
    return;
  direction_ = pendingDirection_;
  hasPendingDirection_ = false;
}

void Game::spawnFood() {
  std::vector<Cell> freeCells;
  freeCells.reserve(static_cast<std::size_t>(kGridWidth * kGridHeight));
  for (int y = 0; y < kGridHeight; ++y) {
    for (int x = 0; x < kGridWidth; ++x) {
      const Cell cell(x, y);
      if (!isOnSnake(cell))
        freeCells.push_back(cell);
    }
  }

  if (freeCells.empty()) {
    hasFood_ = false;
    return;
  }

  food_ = freeCells[rng_() % freeCells.size()];
  hasFood_ = true;
}

void Game::updateHighScore() {
  if (score_ <= highScore_)
    return;
  highScore_ = score_;
  highScoreDirty_ = true;
  newHighScore_ = true;
}

void Game::finish(bool won) {
  state_ = won ? State::Win : State::GameOver;
  hasPendingDirection_ = false;
  saveHighScore();
}

} // namespace snake
