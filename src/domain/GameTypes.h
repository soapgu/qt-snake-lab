#pragma once

#include <optional>
#include <vector>

namespace snake {

struct Cell
{
    int x;
    int y;

    constexpr bool operator==(const Cell &other) const noexcept
    {
        return x == other.x && y == other.y;
    }

    constexpr bool operator!=(const Cell &other) const noexcept
    {
        return !(*this == other);
    }
};

enum class Direction { Up, Down, Left, Right };
enum class Difficulty { Easy, Normal, Hard };
enum class EndReason { None, WallCollision, SelfCollision, BoardFilled };
enum class StepOutcome { NoChange, Moved, Ate, Lost, Won };

struct GameSnapshot
{
    static constexpr int boardWidth = 20;
    static constexpr int boardHeight = 20;

    int width = boardWidth;
    int height = boardHeight;
    std::vector<Cell> snake;
    Direction direction = Direction::Right;
    std::optional<Cell> food;
    int score = 0;
    EndReason endReason = EndReason::None;
};

struct StepResult
{
    StepOutcome outcome;
    EndReason endReason;
};

} // namespace snake
