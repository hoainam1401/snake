#pragma once

#include <cstddef>
#include <deque>
#include <random>
#include <string>

namespace snake {

// Playfield dimensions in logical cells.
constexpr int kGridWidth = 26;
constexpr int kGridHeight = 15;

// Gameplay tuning: the snake gets faster after every ball it eats.
constexpr int kBaseTickMs = 185;
constexpr int kMinTickMs = 65;
constexpr int kSpeedUpPerFoodMs = 5;
constexpr int kScorePerFood = 10;

enum class State { Title, Playing, Paused, GameOver, Win };
enum class Direction { Up, Down, Left, Right };

struct Cell {
  Cell() = default;
  Cell(int px, int py) : x(px), y(py) {}
  int x = 0;
  int y = 0;
};

inline bool operator==(const Cell &a, const Cell &b) {
  return a.x == b.x && a.y == b.y;
}

// Pure game rules and state for classic Snake Xenzia:
//   - leaving one edge enters from the opposite edge (no deadly walls)
//   - eating a ball scores points, grows the snake and speeds it up
//   - only colliding with your own body ends the round
// This class does not know anything about ncurses or drawing.
class Game {
public:
  Game();

  // High-score persistence (~/.snake_highscore).
  void loadHighScore();
  void saveHighScore();

  // State transitions.
  void start();
  void pause();
  void resume();
  void returnToTitle();
  void setDirection(Direction direction);
  void tick();

  // Read-only state for the renderer.
  State state() const { return state_; }
  const std::deque<Cell> &snake() const { return snake_; }
  bool hasFood() const { return hasFood_; }
  Cell food() const { return food_; }
  int score() const { return score_; }
  int highScore() const { return highScore_; }
  int tickIntervalMs() const;
  bool isNewHighScore() const { return newHighScore_; }

private:
  static std::string highScorePath();
  static bool isOpposite(Direction a, Direction b);

  bool isOnSnake(const Cell &cell) const;
  bool hitsBody(const Cell &cell, bool growing) const;
  Cell nextHead() const;
  void applyPendingDirection();
  void spawnFood();
  void updateHighScore();
  void finish(bool won);

  State state_ = State::Title;
  std::deque<Cell> snake_;
  Cell food_{};
  bool hasFood_ = false;
  Direction direction_ = Direction::Right;
  Direction pendingDirection_ = Direction::Right;
  bool hasPendingDirection_ = false;
  int score_ = 0;
  int highScore_ = 0;
  int foodsEaten_ = 0;
  bool highScoreDirty_ = false;
  bool newHighScore_ = false;
  std::mt19937 rng_;
};

} // namespace snake
