#pragma once

#include "SnakeGame.h"

#include <utility>

namespace snake {

class SnakeGameTestAccess
{
public:
    static void setState(SnakeGame &game, GameSnapshot state)
    {
        game.m_state = std::move(state);
        game.m_pendingDirection.reset();
    }

    static bool hitsBody(const SnakeGame &game, Cell target, bool grows)
    {
        return game.hitsBody(target, grows);
    }
};

} // namespace snake
