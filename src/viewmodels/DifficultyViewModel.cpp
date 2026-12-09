#include "DifficultyViewModel.h"
#include "GameSessionService.h"
#include "SettingsService.h"

#include <CaliburnMicroQt/IWindowManager.h>
#include <stdexcept>
#include <utility>

namespace snake {

DifficultyViewModel::DifficultyViewModel(GameSessionService &session, SettingsService &settings,
                                         std::shared_ptr<IWindowManager> windows)
    : m_session(session), m_settings(settings), m_windows(std::move(windows)),
      m_selectedBestScore(settings.highScore(settings.selectedDifficulty()))
{
    if (!m_windows)
        throw std::invalid_argument("难度选择需要窗口服务");

    connect(&m_settings, &SettingsService::selectedDifficultyChanged, this, [this] {
        const int score = m_settings.highScore(m_settings.selectedDifficulty());
        const bool scoreChanged = score != m_selectedBestScore;
        m_selectedBestScore = score;
        emit selectedDifficultyChanged();
        if (scoreChanged)
            emit selectedBestScoreChanged();
    });
    connect(&m_settings, &SettingsService::highScoreChanged, this, [this](Difficulty difficulty) {
        const bool selected = difficulty == m_settings.selectedDifficulty();
        if (selected)
            m_selectedBestScore = m_settings.highScore(difficulty);
        switch (difficulty) {
        case Difficulty::Easy: emit easyBestScoreChanged(); break;
        case Difficulty::Normal: emit normalBestScoreChanged(); break;
        case Difficulty::Hard: emit hardBestScoreChanged(); break;
        }
        if (selected)
            emit selectedBestScoreChanged();
    });
    connect(&m_session, &GameSessionService::sessionChanged,
            this, &DifficultyViewModel::updateAvailability);
    connect(m_windows.get(), &IWindowManager::busyChanged,
            this, &DifficultyViewModel::updateAvailability);
}

int DifficultyViewModel::selectedDifficulty() const
{
    return static_cast<int>(*difficultyIndex(m_settings.selectedDifficulty()));
}

QString DifficultyViewModel::selectedDifficultyName() const
{
    switch (m_settings.selectedDifficulty()) {
    case Difficulty::Easy: return tr("简单");
    case Difficulty::Normal: return tr("普通");
    case Difficulty::Hard: return tr("困难");
    }
    return {};
}

int DifficultyViewModel::selectedIntervalMs() const
{
    return difficultyIntervalMs(m_settings.selectedDifficulty());
}

int DifficultyViewModel::easyBestScore() const { return m_settings.highScore(Difficulty::Easy); }
int DifficultyViewModel::normalBestScore() const { return m_settings.highScore(Difficulty::Normal); }
int DifficultyViewModel::hardBestScore() const { return m_settings.highScore(Difficulty::Hard); }

void DifficultyViewModel::setInteractionEnabled(bool enabled)
{
    m_interactionEnabled = enabled;
    updateAvailability();
}

void DifficultyViewModel::selectDifficulty(int index)
{
    if (!canSelectDifficulty() || index < 0 || static_cast<std::size_t>(index) >= difficulties.size())
        return;
    m_session.selectDifficulty(difficulties[static_cast<std::size_t>(index)]);
}

void DifficultyViewModel::updateAvailability()
{
    setAndNotify(m_canSelectDifficulty,
                 m_interactionEnabled && m_session.state() == SessionState::Ready && !m_windows->busy(),
                 &DifficultyViewModel::canSelectDifficultyChanged);
}

} // namespace snake
