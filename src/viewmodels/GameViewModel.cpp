#include "GameViewModel.h"
#include "ApplicationInstanceProvider.h"
#include "GameSessionService.h"
#include "ShellViewModel.h"

#include <CaliburnMicroQt/IWindowManager.h>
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
    return isActive() && !m_windows->busy();
}

bool GameViewModel::canPauseGame() const
{
    return canInteract() && m_session.state() == SessionState::Running;
}

bool GameViewModel::canResumeGame() const
{
    return canInteract() && m_session.state() == SessionState::Paused;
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
}

void GameViewModel::goHome()
{
    if (!canLeaveFinishedGame())
        return;

    auto *shell = qobject_cast<ShellViewModel *>(parentViewModel());
    if (shell && m_session.returnHome())
        shell->returnFromGame(this);
}

void GameViewModel::cancelOpening()
{
    if (m_session.state() == SessionState::Running)
        m_session.pause(PauseReason::Confirmation);
    m_session.returnHome();
}

} // namespace snake
