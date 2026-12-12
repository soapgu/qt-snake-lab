#pragma once

#include "GameSessionTypes.h"

#include <CaliburnMicroQt/ScreenViewModel.h>
#include <QString>

namespace snake {

class GameSessionService;
class GameViewModel;

class PauseViewModel final : public ScreenViewModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("由应用装配层创建")
    Q_PROPERTY(QString pauseText READ pauseText CONSTANT)

public:
    explicit PauseViewModel(GameSessionService &session);

    QString pauseText() const;
    Q_INVOKABLE void resumeGame();
    Q_INVOKABLE void restartGame();
    Q_INVOKABLE void goHome();

private:
    GameViewModel *activeGame() const;
    const PauseReason m_reason;
};

} // namespace snake
