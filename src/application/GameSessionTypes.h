#pragma once

#include "GameTypes.h"

namespace snake {

enum class SessionState { Ready, Running, Paused, GameOver, Won };
enum class PauseReason { None, User, WindowInactive, Confirmation };

constexpr int difficultyIntervalMs(Difficulty difficulty)
{
    switch (difficulty) {
    case Difficulty::Easy: return 240;
    case Difficulty::Normal: return 160;
    case Difficulty::Hard: return 100;
    }
    return 160;
}

} // namespace snake
