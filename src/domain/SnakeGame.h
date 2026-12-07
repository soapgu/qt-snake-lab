#pragma once

#include "GameTypes.h"

#include <cstddef>
#include <functional>

namespace snake {

class SnakeGame
{
public:
    // 参数是可用空格数，返回值为该范围内的零基索引。
    using RandomIndex = std::function<std::size_t(std::size_t)>;

    SnakeGame();
    explicit SnakeGame(RandomIndex randomIndex);

    void initialize();
    void clear();
    bool requestDirection(Direction direction);
    StepResult step();
    GameSnapshot snapshot() const;

private:
    friend class SnakeGameTestAccess;

    bool isPlaying() const;
    bool hitsBody(Cell target, bool grows) const;
    std::optional<Cell> chooseFood(const GameSnapshot &state);

    RandomIndex m_randomIndex;
    GameSnapshot m_state;
    std::optional<Direction> m_pendingDirection;
};

} // namespace snake
