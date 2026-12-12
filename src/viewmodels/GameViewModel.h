#pragma once

#include "BoardViewModel.h"
#include "GameStatusViewModel.h"

#include <CaliburnMicroQt/Conductor.h>
#include <CaliburnMicroQt/DialogResult.h>
#include <QPointer>
#include <memory>

class ConfirmActionViewModel;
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
    Q_PROPERTY(bool canRequestConfirmation READ canRequestConfirmation NOTIFY operationsChanged)
    Q_PROPERTY(bool interactionBlocked READ interactionBlocked NOTIFY operationsChanged)

public:
    GameViewModel(GameSessionService &session, std::shared_ptr<IWindowManager> windows,
                  std::unique_ptr<BoardViewModel> board, std::unique_ptr<GameStatusViewModel> status);

    BoardViewModel *board() const { return m_board; }
    GameStatusViewModel *status() const { return m_status; }

    bool beginSession();
    bool canPauseGame() const;
    bool canResumeGame() const;
    bool canRequestConfirmation() const;
    bool interactionBlocked() const;
    Q_INVOKABLE void pauseGame();
    Q_INVOKABLE void resumeGame();
    Q_INVOKABLE void restartGame();
    Q_INVOKABLE void goHome();

signals:
    void operationsChanged();

protected:
    void onDeactivate(bool close) override;

private:
    enum class ConfirmOperation { Restart, ReturnHome };
    friend class ShellViewModel;
    void cancelOpening();
    void pauseForWindowInactive();
    bool canInteract() const;
    bool canLeaveFinishedGame() const;
    void requestConfirmation(ConfirmOperation operation);
    void finishConfirmation(ConfirmOperation operation, DialogResult result);
    void failConfirmation();
    void setConfirmationPending(bool pending);
    void returnHome();

    GameSessionService &m_session;
    std::shared_ptr<IWindowManager> m_windows;
    BoardViewModel *m_board;
    GameStatusViewModel *m_status;
    QPointer<ConfirmActionViewModel> m_confirmation;
    bool m_confirmationPending = false;
};

} // namespace snake
