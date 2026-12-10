#pragma once

#include "GameTypes.h"

#include <CaliburnMicroQt/ScreenViewModel.h>
#include <QString>

namespace snake {

class GameSessionService;
class SettingsService;

class ResultViewModel final : public ScreenViewModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("由应用装配层创建")
    Q_PROPERTY(bool won READ won CONSTANT)
    Q_PROPERTY(QString resultText READ resultText CONSTANT)
    Q_PROPERTY(int score READ score CONSTANT)
    Q_PROPERTY(int bestScore READ bestScore CONSTANT)

public:
    ResultViewModel(GameSessionService &session, SettingsService &settings);

    bool won() const { return m_endReason == EndReason::BoardFilled; }
    QString resultText() const;
    int score() const { return m_score; }
    int bestScore() const { return m_bestScore; }

    Q_INVOKABLE void restartGame();
    Q_INVOKABLE void goHome();

private:
    const EndReason m_endReason;
    const int m_score;
    const int m_bestScore;
};

} // namespace snake
