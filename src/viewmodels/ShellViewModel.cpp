#include "ShellViewModel.h"
#include "ApplicationInstanceProvider.h"

#include <QDebug>
#include <QScopedValueRollback>
#include <stdexcept>
#include <utility>

namespace snake {

ShellViewModel::ShellViewModel(std::unique_ptr<HomeViewModel> home)
    : m_home(home.get())
{
    if (!addItem(std::move(home)))
        throw std::invalid_argument("主界面需要可接管的首页");
    activateItem(m_home);
}

void ShellViewModel::windowDeactivated()
{
    if (isActive() && m_game && activeItem() == m_game)
        m_game->pauseForWindowInactive();
}

void ShellViewModel::startGame()
{
    if (activeItem() != m_home || !m_home->canStartGame() || m_game || m_starting)
        return;

    const QScopedValueRollback<bool> starting(m_starting, true);
    std::unique_ptr<GameViewModel> candidate;
    try {
        candidate = IoC::Create<GameViewModel>();
        if (candidate)
            candidate->initialize();
    } catch (...) {
        qWarning("游戏页面创建或初始化失败");
        return;
    }

    auto *game = candidate.get();
    if (!addItem(std::move(candidate))) {
        qWarning("游戏页面为空或无法接管");
        return;
    }

    m_game = game;

    if (!game->beginSession()) {
        showHomeAndCloseGame(game);
        return;
    }

    try {
        activateItem(game);
        if (activeItem() == game && game->isActive())
            return;
    } catch (...) {
        // 激活钩子抛出时，按下方流程回滚。
    }

    qWarning("游戏页面激活失败");
    game->cancelOpening();
    showHomeAndCloseGame(game);
}

void ShellViewModel::returnFromGame(GameViewModel *game)
{
    if (game && activeItem() == game && m_game == game)
        showHomeAndCloseGame(game);
}

void ShellViewModel::showHomeAndCloseGame(GameViewModel *game)
{
    if (activeItem() != m_home || !m_home->isActive())
        activateItem(m_home);
    closeItem(game);
    m_game.clear();
}

} // namespace snake
