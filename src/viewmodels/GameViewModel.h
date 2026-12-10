#pragma once

#include "BoardViewModel.h"
#include "GameStatusViewModel.h"

#include <CaliburnMicroQt/Conductor.h>
#include <memory>

class IWindowManager;

namespace snake {

class GameSessionService;
class ShellViewModel;

#ifdef Q_MOC_RUN
class GameViewModel final : public ConductorSingleItem
#else
class GameViewModel final : public Conductor<ScreenViewModel>
#endif
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("由应用装配层创建")
    Q_PROPERTY(snake::BoardViewModel *board READ board CONSTANT)
    Q_PROPERTY(snake::GameStatusViewModel *status READ status CONSTANT)
    Q_PROPERTY(bool canPauseGame READ canPauseGame NOTIFY operationsChanged)
    Q_PROPERTY(bool canResumeGame READ canResumeGame NOTIFY operationsChanged)

public:
    GameViewModel(GameSessionService &session, std::shared_ptr<IWindowManager> windows,
                  std::unique_ptr<BoardViewModel> board, std::unique_ptr<GameStatusViewModel> status);

    BoardViewModel *board() const { return m_board; }
    GameStatusViewModel *status() const { return m_status; }

    bool beginSession();
    bool canPauseGame() const;
    bool canResumeGame() const;
    Q_INVOKABLE void pauseGame();
    Q_INVOKABLE void resumeGame();
    Q_INVOKABLE void restartGame();
    Q_INVOKABLE void goHome();

signals:
    void operationsChanged();

private:
    friend class ShellViewModel;
    void cancelOpening();
    bool canInteract() const;
    bool canLeaveFinishedGame() const;

    GameSessionService &m_session;
    std::shared_ptr<IWindowManager> m_windows;
    BoardViewModel *m_board;
    GameStatusViewModel *m_status;
};

} // namespace snake
