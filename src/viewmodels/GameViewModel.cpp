#include "GameViewModel.h"
#include "GameSessionService.h"
#include "ShellViewModel.h"

#include <CaliburnMicroQt/IWindowManager.h>
#include <stdexcept>
#include <utility>

namespace snake {

GameViewModel::GameViewModel(GameSessionService &session, std::shared_ptr<IWindowManager> windows,
                             std::unique_ptr<BoardViewModel> board, std::unique_ptr<GameStatusViewModel> status)
    : m_session(session), m_windows(std::move(windows)), m_board(board.get()), m_status(status.get()),
      m_state(session.state())
{
    if (!m_windows || !m_board || !m_status || m_board->parent() || m_status->parent()
        || m_board->thread() != thread() || m_status->thread() != thread())
        throw std::invalid_argument("游戏页需要窗口服务和可接管的棋盘、局内状态模型");

    m_board->setParent(this);
    board.release();
    m_status->setParent(this);
    status.release();

    connect(&m_session, &GameSessionService::sessionChanged, this, [this] {
        if (setAndNotify(m_state, m_session.state(), &GameViewModel::statusTextChanged))
            emit canGoHomeChanged();
    });
    connect(this, &ScreenViewModel::isActiveChanged, this, [this] {
        m_board->setInteractionEnabled(isActive());
        emit canGoHomeChanged();
    });
    connect(m_windows.get(), &IWindowManager::busyChanged, this, &GameViewModel::canGoHomeChanged);
}

bool GameViewModel::beginSession()
{
    return isInitialized() && !m_windows->busy() && m_session.start();
}

QString GameViewModel::statusText() const
{
    switch (m_state) {
    case SessionState::Ready: return tr("准备开始");
    case SessionState::Running: return tr("游戏进行中");
    case SessionState::Paused: return tr("游戏已暂停");
    case SessionState::GameOver: return tr("本局结束");
    case SessionState::Won: return tr("胜利");
    }
    return {};
}

bool GameViewModel::canGoHome() const
{
    return isActive() && !m_windows->busy()
        && (m_state == SessionState::GameOver || m_state == SessionState::Won);
}

void GameViewModel::goHome()
{
    if (!canGoHome())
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
