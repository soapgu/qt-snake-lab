#include "HomeViewModel.h"
#include "GameSessionService.h"
#include "ShellViewModel.h"

#include <CaliburnMicroQt/IWindowManager.h>
#include <stdexcept>
#include <utility>

namespace snake {

HomeViewModel::HomeViewModel(GameSessionService &session, std::shared_ptr<IWindowManager> windows,
                             std::unique_ptr<DifficultyViewModel> difficulty)
    : m_session(session), m_windows(std::move(windows)), m_difficulty(difficulty.get())
{
    if (!m_windows || !m_difficulty || m_difficulty->parent() || m_difficulty->thread() != thread())
        throw std::invalid_argument("首页需要窗口服务和可接管的难度模型");

    m_difficulty->setParent(this);
    difficulty.release();

    connect(this, &ScreenViewModel::isActiveChanged, this, &HomeViewModel::updateCanStartGame);
    connect(&m_session, &GameSessionService::sessionChanged, this, &HomeViewModel::updateCanStartGame);
    connect(m_windows.get(), &IWindowManager::busyChanged, this, &HomeViewModel::updateCanStartGame);
}

bool HomeViewModel::canStartGame() const
{
    return m_canStartGame;
}

void HomeViewModel::startGame()
{
    if (auto *shell = qobject_cast<ShellViewModel *>(parentViewModel()))
        shell->startGame();
}

void HomeViewModel::updateCanStartGame()
{
    setAndNotify(m_canStartGame, isActive() && m_session.state() == SessionState::Ready && !m_windows->busy(),
                 &HomeViewModel::canStartGameChanged);
}

void HomeViewModel::onActivate()
{
    m_difficulty->setInteractionEnabled(true);
}

void HomeViewModel::onDeactivate(bool)
{
    m_difficulty->setInteractionEnabled(false);
}

} // namespace snake
