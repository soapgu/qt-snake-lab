#pragma once

#include "GameTypes.h"

#include <array>
#include <cstddef>
#include <optional>

namespace snake {

inline constexpr std::array<Difficulty, 3> difficulties{
    Difficulty::Easy, Difficulty::Normal, Difficulty::Hard
};

constexpr std::optional<std::size_t> difficultyIndex(Difficulty difficulty)
{
    for (std::size_t index = 0; index < difficulties.size(); ++index) {
        if (difficulties[index] == difficulty)
            return index;
    }
    return std::nullopt;
}

struct SettingsRecord
{
    Difficulty selectedDifficulty = Difficulty::Normal;
    std::array<int, difficulties.size()> highScores{};
};

struct SettingsLoadResult
{
    std::optional<Difficulty> selectedDifficulty;
    std::array<std::optional<int>, difficulties.size()> highScores{};
    bool success = true;
};

} // namespace snake
