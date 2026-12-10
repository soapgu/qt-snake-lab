#include "GameStatusViewModel.h"
#include "GameSessionService.h"
#include "SettingsService.h"

namespace snake {

GameStatusViewModel::GameStatusViewModel(GameSessionService &session, SettingsService &settings)
    : m_session(session), m_settings(settings), m_difficulty(session.difficulty())
{
    connect(&m_session, &GameSessionService::snapshotChanged, this, &GameStatusViewModel::refresh);
    connect(&m_settings, &SettingsService::selectedDifficultyChanged, this, [this] {
        if (m_session.state() == SessionState::Ready)
            refresh();
    });
    connect(&m_settings, &SettingsService::highScoreChanged, this, [this](Difficulty difficulty) {
        if (difficulty == m_session.difficulty())
            setAndNotify(m_bestScore, m_settings.highScore(difficulty), &GameStatusViewModel::bestScoreChanged);
    });
    refresh();
}

int GameStatusViewModel::intervalMs() const
{
    return difficultyIntervalMs(m_difficulty);
}

int GameStatusViewModel::difficulty() const
{
    return static_cast<int>(*difficultyIndex(m_difficulty));
}

QString GameStatusViewModel::difficultyName() const
{
    switch (m_difficulty) {
    case Difficulty::Easy: return tr("简单");
    case Difficulty::Normal: return tr("普通");
    case Difficulty::Hard: return tr("困难");
    }
    return {};
}

void GameStatusViewModel::refresh()
{
    const auto snapshot = m_session.snapshot();
    const auto difficulty = m_session.difficulty();
    const int length = static_cast<int>(snapshot.snake.size());
    const int bestScore = m_settings.highScore(difficulty);
    const bool changedDifficulty = m_difficulty != difficulty;
    const bool changedScore = m_score != snapshot.score;
    const bool changedLength = m_snakeLength != length;
    const bool changedBest = m_bestScore != bestScore;
    m_difficulty = difficulty;
    m_score = snapshot.score;
    m_snakeLength = length;
    m_bestScore = bestScore;

    if (changedDifficulty) emit difficultyChanged();
    if (changedScore) emit scoreChanged();
    if (changedLength) emit snakeLengthChanged();
    if (changedBest) emit bestScoreChanged();
}

} // namespace snake
