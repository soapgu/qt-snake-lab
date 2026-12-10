#pragma once

#include "GameSessionTypes.h"
#include "SnakeGame.h"

#include <QObject>

namespace snake {

class ITickSource;
class SettingsService;

class GameSessionService : public QObject
{
    Q_OBJECT

public:
    GameSessionService(SettingsService &settings, ITickSource &clock,
                       SnakeGame game = SnakeGame{});
    ~GameSessionService() override;

    SessionState state() const;
    GameSnapshot snapshot() const;
    Difficulty difficulty() const;
    int intervalMs() const;
    EndReason endReason() const;
    PauseReason pauseReason() const;

    bool start();
    bool selectDifficulty(Difficulty difficulty);
    bool requestDirection(Direction direction);
    bool pause(PauseReason reason);
    bool resume();
    bool restart();
    bool returnHome();

signals:
    void stateChanged();
    void snapshotChanged();
    void paused();
    void finished();

private:
    bool beginGame();
    bool canLeaveGame() const;
    void onTimeout();

    SettingsService &m_settings;
    ITickSource &m_clock;
    SnakeGame m_game;
    SessionState m_state = SessionState::Ready;
    Difficulty m_gameDifficulty = Difficulty::Normal;
    PauseReason m_pauseReason = PauseReason::None;
    EndReason m_endReason = EndReason::None;
    bool m_settled = false;
};

} // namespace snake
