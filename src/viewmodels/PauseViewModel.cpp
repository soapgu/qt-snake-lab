#include "PauseViewModel.h"
#include "GameSessionService.h"
#include "GameViewModel.h"

namespace snake {

PauseViewModel::PauseViewModel(GameSessionService &session) : m_reason(session.pauseReason())
{
}

QString PauseViewModel::pauseText() const
{
    switch (m_reason) {
    case PauseReason::WindowInactive: return tr("窗口已失焦");
    case PauseReason::Confirmation:
    case PauseReason::User:
    case PauseReason::None: return tr("游戏已暂停");
    }
    return {};
}

GameViewModel *PauseViewModel::activeGame() const
{
    return isActive() ? qobject_cast<GameViewModel *>(parentViewModel()) : nullptr;
}

void PauseViewModel::resumeGame()
{
    if (auto *game = activeGame())
        game->resumeGame();
}

void PauseViewModel::restartGame()
{
    if (auto *game = activeGame())
        game->restartGame();
}

void PauseViewModel::goHome()
{
    if (auto *game = activeGame())
        game->goHome();
}

} // namespace snake
