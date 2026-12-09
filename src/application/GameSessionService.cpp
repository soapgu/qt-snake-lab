#include "GameSessionService.h"
#include "ITickSource.h"
#include "SettingsService.h"

#include <QDebug>
#include <array>
#include <utility>

namespace snake {
namespace {

bool isPauseReason(PauseReason reason)
{
    return reason == PauseReason::User || reason == PauseReason::WindowInactive
        || reason == PauseReason::Confirmation;
}

} // namespace

GameSessionService::GameSessionService(SettingsService &settings, ITickSource &clock,
                                       SnakeGame game, QObject *parent)
    : QObject(parent), m_settings(settings), m_clock(clock), m_game(std::move(game))
{
    m_game.clear();
    connect(&m_clock, &ITickSource::timeout, this, &GameSessionService::onTimeout,
            Qt::DirectConnection);
}

GameSessionService::~GameSessionService()
{
    m_clock.disarm();
}

SessionState GameSessionService::state() const
{
    return m_state;
}

GameSnapshot GameSessionService::snapshot() const
{
    return m_game.snapshot();
}

Difficulty GameSessionService::difficulty() const
{
    return m_state == SessionState::Ready ? m_settings.selectedDifficulty() : m_gameDifficulty;
}

int GameSessionService::intervalMs() const
{
    constexpr std::array<int, difficulties.size()> intervals{240, 160, 100};
    return intervals[*difficultyIndex(difficulty())];
}

EndReason GameSessionService::endReason() const
{
    return m_endReason;
}

PauseReason GameSessionService::pauseReason() const
{
    return m_pauseReason;
}

bool GameSessionService::start()
{
    return m_state == SessionState::Ready && beginGame();
}

bool GameSessionService::selectDifficulty(Difficulty difficulty)
{
    if (m_state != SessionState::Ready)
        return false;

    const auto previous = m_settings.selectedDifficulty();
    if (!m_settings.setSelectedDifficulty(difficulty))
        return false;
    if (previous != m_settings.selectedDifficulty())
        emit sessionChanged();
    return true;
}

bool GameSessionService::requestDirection(Direction direction)
{
    return m_state == SessionState::Running && m_game.requestDirection(direction);
}

bool GameSessionService::pause(PauseReason reason)
{
    if (m_state != SessionState::Running || !isPauseReason(reason))
        return false;

    m_state = SessionState::Paused;
    m_pauseReason = reason;
    m_clock.disarm();
    emit sessionChanged();
    return true;
}

bool GameSessionService::resume()
{
    if (m_state != SessionState::Paused)
        return false;

    m_state = SessionState::Running;
    m_pauseReason = PauseReason::None;
    m_clock.arm(intervalMs());
    emit sessionChanged();
    return true;
}

bool GameSessionService::restart()
{
    return canLeaveGame() && beginGame();
}

bool GameSessionService::returnHome()
{
    if (!canLeaveGame())
        return false;

    m_clock.disarm();
    m_game.clear();
    m_state = SessionState::Ready;
    m_endReason = EndReason::None;
    m_pauseReason = PauseReason::None;
    m_settled = false;
    emit sessionChanged();
    return true;
}

bool GameSessionService::beginGame()
{
    try {
        m_game.initialize();
    } catch (...) {
        qWarning("游戏棋盘初始化失败");
        return false;
    }

    m_gameDifficulty = m_settings.selectedDifficulty();
    m_state = SessionState::Running;
    m_endReason = EndReason::None;
    m_pauseReason = PauseReason::None;
    m_settled = false;
    m_clock.arm(intervalMs());
    emit sessionChanged();
    return true;
}

bool GameSessionService::canLeaveGame() const
{
    return m_state == SessionState::Paused || m_state == SessionState::GameOver
        || m_state == SessionState::Won;
}

void GameSessionService::onTimeout()
{
    if (m_state != SessionState::Running || m_clock.armed())
        return;

    StepResult result;
    try {
        result = m_game.step();
    } catch (...) {
        qWarning("游戏棋盘推进失败，将在下一次计时后重试");
        m_clock.arm(intervalMs());
        return;
    }

    if (result.outcome == StepOutcome::Lost || result.outcome == StepOutcome::Won) {
        m_state = result.outcome == StepOutcome::Won ? SessionState::Won : SessionState::GameOver;
        m_endReason = result.endReason;
        m_clock.disarm();
        if (!m_settled) {
            m_settled = true;
            m_settings.recordScore(m_gameDifficulty, m_game.snapshot().score);
        }
    } else {
        m_clock.arm(intervalMs());
        if (result.outcome == StepOutcome::NoChange)
            return;
    }

    emit sessionChanged();
}

} // namespace snake
