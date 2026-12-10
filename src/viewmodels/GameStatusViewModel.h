#pragma once

#include "GameTypes.h"

#include <CaliburnMicroQt/ViewModelBase.h>
#include <QString>

namespace snake {

class GameSessionService;
class SettingsService;

class GameStatusViewModel final : public ViewModelBase
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("由应用装配层创建")
    Q_PROPERTY(int score READ score NOTIFY scoreChanged)
    Q_PROPERTY(int bestScore READ bestScore NOTIFY bestScoreChanged)
    Q_PROPERTY(int snakeLength READ snakeLength NOTIFY snakeLengthChanged)
    Q_PROPERTY(int intervalMs READ intervalMs NOTIFY difficultyChanged)
    Q_PROPERTY(int difficulty READ difficulty NOTIFY difficultyChanged)
    Q_PROPERTY(QString difficultyName READ difficultyName NOTIFY difficultyChanged)

public:
    GameStatusViewModel(GameSessionService &session, SettingsService &settings);

    int score() const { return m_score; }
    int bestScore() const { return m_bestScore; }
    int snakeLength() const { return m_snakeLength; }
    int intervalMs() const;
    int difficulty() const;
    QString difficultyName() const;

signals:
    void scoreChanged();
    void bestScoreChanged();
    void snakeLengthChanged();
    void difficultyChanged();

private:
    void refresh();

    GameSessionService &m_session;
    SettingsService &m_settings;
    Difficulty m_difficulty;
    int m_score = 0;
    int m_bestScore = 0;
    int m_snakeLength = 0;
};

} // namespace snake
