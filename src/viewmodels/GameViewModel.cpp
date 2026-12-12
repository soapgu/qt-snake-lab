#include "GameViewModel.h"
#include "ApplicationInstanceProvider.h"
#include "GameSessionService.h"
#include "ShellViewModel.h"

#include <CaliburnMicroQt/ConfirmActionViewModel.h>
#include <CaliburnMicroQt/IWindowManager.h>
#include <QDebug>
#include <stdexcept>
#include <utility>

namespace snake {

GameViewModel::GameViewModel(GameSessionService &session, std::shared_ptr<IWindowManager> windows,
                             std::unique_ptr<BoardViewModel> board, std::unique_ptr<GameStatusViewModel> status)
    : m_session(session), m_windows(std::move(windows)), m_board(board.get()), m_status(status.get())
{
    if (!m_windows || !m_board || !m_status || m_board->parent() || m_status->parent()
        || m_board->thread() != thread() || m_status->thread() != thread())
        throw std::invalid_argument("游戏页需要窗口服务和可接管的棋盘、局内状态模型");

    m_board->setParent(this);
    board.release();
    m_status->setParent(this);
    status.release();

    connect(&m_session, &GameSessionService::paused, this, [this] {
        if (isActive())
            activateItem(IoC::Create<PauseViewModel>());
    });
    connect(&m_session, &GameSessionService::finished, this, [this] {
        if (isActive())
            activateItem(IoC::Create<ResultViewModel>());
    });
    connect(&m_session, &GameSessionService::stateChanged, this, [this] {
        const auto state = m_session.state();
        if (activeItem() && (state == SessionState::Running || state == SessionState::Ready))
            activateItem(nullptr);
        emit operationsChanged();
    });
    connect(this, &ScreenViewModel::isActiveChanged, this, [this] {
        m_board->setInteractionEnabled(isActive());
        emit operationsChanged();
    });
    connect(m_windows.get(), &IWindowManager::busyChanged, this, &GameViewModel::operationsChanged);
}

bool GameViewModel::beginSession()
{
    return isInitialized() && !m_windows->busy() && m_session.start();
}

bool GameViewModel::canInteract() const
{
    return isActive() && !interactionBlocked();
}

bool GameViewModel::canPauseGame() const
{
    return canInteract() && m_session.state() == SessionState::Running;
}

bool GameViewModel::canResumeGame() const
{
    return canInteract() && m_session.state() == SessionState::Paused;
}

bool GameViewModel::interactionBlocked() const
{
    return m_confirmationPending || m_windows->busy();
}

bool GameViewModel::canRequestConfirmation() const
{
    const auto state = m_session.state();
    return canInteract() && (state == SessionState::Running || state == SessionState::Paused);
}

bool GameViewModel::canLeaveFinishedGame() const
{
    const auto state = m_session.state();
    return canInteract() && (state == SessionState::GameOver || state == SessionState::Won);
}

void GameViewModel::pauseGame()
{
    if (canPauseGame())
        m_session.pause(PauseReason::User);
}

void GameViewModel::resumeGame()
{
    if (canResumeGame())
        m_session.resume();
}

void GameViewModel::restartGame()
{
    if (canLeaveFinishedGame())
        m_session.restart();
    else if (canRequestConfirmation())
        requestConfirmation(ConfirmOperation::Restart);
}

void GameViewModel::goHome()
{
    if (canLeaveFinishedGame())
        returnHome();
    else if (canRequestConfirmation())
        requestConfirmation(ConfirmOperation::ReturnHome);
}

void GameViewModel::returnHome()
{
    auto *shell = qobject_cast<ShellViewModel *>(parentViewModel());
    if (shell && m_session.returnHome())
        shell->returnFromGame(this);
}

void GameViewModel::requestConfirmation(ConfirmOperation operation)
{
    setConfirmationPending(true);
    try {
        if (m_session.state() == SessionState::Running)
            m_session.pause(PauseReason::Confirmation);

        const bool restart = operation == ConfirmOperation::Restart;
        const auto title = restart ? tr("重新开始？") : tr("返回首页？");
        auto dialog = std::make_unique<ConfirmActionViewModel>(ConfirmationRequest{
            title, tr("本局进度不会保留。"), restart ? tr("重新开始") : tr("返回首页"), tr("取消")});
        m_confirmation = dialog.get();
        m_windows->showDialogAsync(std::move(dialog), this, DialogOptions{title, {}})
            .then(this, [this, operation](DialogResult result) {
                finishConfirmation(operation, result);
            })
            .onFailed(this, [this] { failConfirmation(); })
            .onCanceled(this, [this, operation] {
                finishConfirmation(operation, std::nullopt);
            });
    } catch (...) {
        failConfirmation();
    }
}

void GameViewModel::finishConfirmation(ConfirmOperation operation, DialogResult result)
{
    m_confirmation.clear();
    if (result.value_or(false) && isActive() && m_session.state() == SessionState::Paused) {
        if (operation == ConfirmOperation::ReturnHome) {
            setConfirmationPending(false);
            returnHome();
            return;
        }
        m_session.restart();
    }
    setConfirmationPending(false);
}

void GameViewModel::failConfirmation()
{
    qWarning("游戏确认窗口操作失败");
    m_confirmation.clear();
    setConfirmationPending(false);
}

void GameViewModel::setConfirmationPending(bool pending)
{
    m_confirmationPending = pending;
    m_board->setInteractionEnabled(isActive() && !pending);
    emit operationsChanged();
}

void GameViewModel::onDeactivate(bool close)
{
    if (m_confirmation)
        m_confirmation->tryClose();
    Conductor<ScreenViewModel>::onDeactivate(close);
}

void GameViewModel::pauseForWindowInactive()
{
    if (canPauseGame())
        m_session.pause(PauseReason::WindowInactive);
}

void GameViewModel::cancelOpening()
{
    if (m_session.state() == SessionState::Running)
        m_session.pause(PauseReason::Confirmation);
    m_session.returnHome();
}

} // namespace snake
