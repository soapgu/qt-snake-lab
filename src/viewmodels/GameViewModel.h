#pragma once

#include "BoardViewModel.h"
#include "GameSessionTypes.h"
#include "GameStatusViewModel.h"

#include <CaliburnMicroQt/Conductor.h>
#include <QString>
#include <memory>

class IWindowManager;

namespace snake {

class GameSessionService;
class ShellViewModel;

class GameViewModel final : public Conductor<ScreenViewModel>::Collection::OneActive
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("由应用装配层创建")
    Q_PROPERTY(snake::BoardViewModel *board READ board CONSTANT)
    Q_PROPERTY(snake::GameStatusViewModel *status READ status CONSTANT)
    Q_PROPERTY(QString statusText READ statusText NOTIFY statusTextChanged)
    Q_PROPERTY(bool canGoHome READ canGoHome NOTIFY canGoHomeChanged)

public:
    GameViewModel(GameSessionService &session, std::shared_ptr<IWindowManager> windows,
                  std::unique_ptr<BoardViewModel> board, std::unique_ptr<GameStatusViewModel> status);

    BoardViewModel *board() const { return m_board; }
    GameStatusViewModel *status() const { return m_status; }

    bool beginSession();
    QString statusText() const;
    bool canGoHome() const;
    Q_INVOKABLE void goHome();

signals:
    void statusTextChanged();
    void canGoHomeChanged();

private:
    friend class ShellViewModel;
    void cancelOpening();

    GameSessionService &m_session;
    std::shared_ptr<IWindowManager> m_windows;
    BoardViewModel *m_board;
    GameStatusViewModel *m_status;
    SessionState m_state;
};

} // namespace snake
