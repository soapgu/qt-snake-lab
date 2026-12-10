#pragma once

#include "GameTypes.h"

#include <algorithm>
#include <cstddef>
#include <vector>

namespace snake::test {

inline Direction directionTo(Cell from, Cell to)
{
    if (from.x != to.x)
        return from.x < to.x ? Direction::Right : Direction::Left;
    return from.y < to.y ? Direction::Down : Direction::Up;
}

inline std::vector<Cell> boardCycle()
{
    const int width = GameSnapshot::boardWidth;
    const int height = GameSnapshot::boardHeight;
    std::vector<Cell> cycle{{0, 0}};
    // 每行走满其余列，最后经第零列回到起点。
    for (int y = 0; y < height; ++y) {
        for (int column = 1; column < width; ++column) {
            const int x = y % 2 == 0 ? column : width - column;
            cycle.push_back({x, y});
        }
    }
    for (int y = height - 1; y > 0; --y)
        cycle.push_back({0, y});

    const auto tail = std::find(cycle.begin(), cycle.end(), Cell{8, 10});
    std::rotate(cycle.begin(), tail, cycle.end());
    return cycle;
}

inline std::size_t freeIndex(const std::vector<Cell> &cycle, std::size_t targetIndex)
{
    const auto linearIndex = [](Cell cell) { return cell.y * GameSnapshot::boardWidth + cell.x; };
    const int target = linearIndex(cycle[targetIndex]);
    const auto occupiedBeforeTarget = std::count_if(
        cycle.begin(), cycle.begin() + targetIndex,
        [=](Cell cell) { return linearIndex(cell) < target; });
    return static_cast<std::size_t>(target - occupiedBeforeTarget);
}

} // namespace snake::test
